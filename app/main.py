"""Ebbur Studio: a small local web server plus the editor in its own window."""
import base64
import copy
import hashlib
import json
import os
import re
import secrets
import struct
import subprocess
import sys
import threading
import time
import traceback
import webbrowser
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import builder
import fullcolor
import blocks
import library
import layouts
import mine
import packs
import parts
import readyshapes
import speedshapes
import hud
import pcgame
import peek
import renew
import randomlevel
import templates
import texture
import toolchain as tc

ROOT = tc.ROOT
UI, PROJECTS, ROMS = (os.path.join(ROOT, *p) for p in (("app", "ui"), ("projects",), ("roms",)))
BACKUPS = os.path.join(PROJECTS, "backups")
TOKEN = secrets.token_hex(16)
MIME = {".html": "text/html", ".js": "text/javascript", ".css": "text/css", ".png": "image/png", ".svg": "image/svg+xml"}
building = threading.Lock()
saving = threading.Lock()
state = {"pages": 0, "left": time.time() + 60, "player": None, "watch": None, "rom": None}


def file_name(name):
    name = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "", str(name)).strip(" .")[:60]
    if re.fullmatch(r"(?i)(con|prn|aux|nul|com\d|lpt\d)(\..*)?", name):
        name = "_" + name
    return name or "My Game"


def project_path(name):
    return os.path.join(PROJECTS, file_name(name) + ".json")


def python(*args):
    exe = sys.executable
    windowed = os.path.join(os.path.dirname(exe), "pythonw.exe")
    return subprocess.Popen([windowed if os.path.exists(windowed) else exe] + list(args),
                            cwd=ROOT, creationflags=tc.NO_WINDOW)


# ------------------------------------------------------------------ actions, one per /api/<name>
def list_all(_):
    os.makedirs(PROJECTS, exist_ok=True)
    found = []
    for f in os.listdir(PROJECTS):
        if f.endswith(".json"):
            t = os.path.getmtime(os.path.join(PROJECTS, f))
            found.append({"file": f[:-5], "time": time.strftime("%Y-%m-%d %H:%M", time.localtime(t)), "t": t})
    return {"projects": sorted(found, key=lambda p: -p["t"]),
            "templates": [{"key": k, "label": l, "text": d} for k, l, d, _ in templates.TEMPLATES]}


def template(q):
    return {"project": templates.make(q["key"])}


def new(q):
    """A new project file that never replaces an old one."""
    p = q.get("project") or templates.make(q["key"])
    base = file_name(q.get("name") or p.get("title"))
    name, n = base, 2
    while os.path.exists(project_path(name)):
        name, n = "%s %d" % (base, n), n + 1
    if q.get("name"):
        p["title"] = q["name"]
    save({"file": name, "project": p})
    return {"file": name, "project": p}


def load(q):
    with open(project_path(q["file"]), encoding="utf-8") as f:
        p = json.load(f)
    return {"file": file_name(q["file"]), "project": p, "renewed": new_pictures(p)}


def new_pictures(p):
    """Ready-made plants and ornaments that have been drawn anew since the game was saved. The file changes at the next save, and keeps a backup."""
    try:
        q = copy.deepcopy(p)
        n = renew.renew(q)
    except (KeyError, IndexError, TypeError, ValueError, OSError):
        return 0                                # an odd file is opened as it is
    p.clear()
    p.update(q)
    return n


def put_in_place(tmp, path):
    """The finished file takes the old one's place. A virus scanner may hold a new file for a moment: try again then."""
    for wait in (0.05, 0.1, 0.2, 0.4, 0.8, 1.6, 0):
        try:
            return os.replace(tmp, path)
        except PermissionError:
            if not wait:
                raise
            time.sleep(wait)


def save(q):
    with saving:
        return save_now(q)


def save_now(q):
    p = q["project"]
    if not isinstance(p, dict) or not isinstance(p.get("levels"), list):
        raise builder.BuildError("That is not an Ebbur Studio project.")
    os.makedirs(BACKUPS, exist_ok=True)
    path, name = project_path(q["file"]), file_name(q["file"])
    if os.path.exists(path):                    # one backup every ten minutes, the newest 12 are kept
        old = sorted(f for f in os.listdir(BACKUPS) if re.fullmatch(re.escape(name) + r" \d{8}-\d{6}\.json", f))
        if not old or time.time() - os.path.getmtime(os.path.join(BACKUPS, old[-1])) > 600:
            with open(path, "rb") as f:
                data = f.read()
            with open(os.path.join(BACKUPS, name + time.strftime(" %Y%m%d-%H%M%S.json")), "wb") as f:
                f.write(data)
            for f in old[:-11]:
                os.remove(os.path.join(BACKUPS, f))
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        f.write(json.dumps(p, separators=(",", ":")))       # json.dump is many times slower
    put_in_place(tmp, path)
    return {"saved": time.strftime("%H:%M")}


def random_level(q):
    return randomlevel.make(q["kind"], q.get("theme"), q.get("hard", 2), q.get("seed"), q.get("floors", 3), q.get("battle"), bool(q.get("from")))


def play(q):
    with building:
        old = state["player"]
        if old and old.poll() is None:
            old.terminate()
            old.wait(5)
        info = builder.build(q["project"], q.get("level"))
        state["player"] = python(os.path.join(HERE, "player.py"), info["path"],
                                 builder.plain(q["project"].get("title")) or "My Game")
    return info


def watch(q):
    """Builds the game for the play window inside the editor. /watch then sends the pictures and the sound."""
    with building:
        stop_watching()
        info = builder.build(q["project"], q.get("level"), "play.bin")
        state["rom"] = (info["path"], json.dumps(peek.symbols(tc.run("nm", ["rom.out"]))))
    return info


def stop_watching():
    old = state["watch"]
    if old and old.poll() is None:
        old.kill()
        old.wait(5)
    state["watch"] = None


MARK = b"GENESIS-MAKER-PROJECT"                              # the program's first name: kept, so that older ROMs still open


def with_project(data, project):
    """The ROM with its project packed at the end, so that it can be opened here again."""
    pack = zlib.compress(json.dumps(project, separators=(",", ":")).encode("utf-8"), 9)
    data += MARK + len(pack).to_bytes(4, "big") + pack
    data = bytearray(data + b"\xff" * (-len(data) % 0x20000))
    if len(data) > 0x400000:
        raise builder.BuildError("The game is larger than the 4 MB a cartridge can hold.")
    data[0x1A4:0x1A8] = (len(data) - 1).to_bytes(4, "big")
    total = sum(memoryview(data)[512::2]) * 256 + sum(memoryview(data)[513::2])
    data[0x18E:0x190] = (total & 0xFFFF).to_bytes(2, "big")
    return bytes(data)


def open_file(q):
    """Opens a project file, or a ROM made here, from anywhere on the computer, as a new project."""
    data = base64.b64decode(q["data"])
    at = data.rfind(MARK)
    try:
        if at >= 0:
            at += len(MARK)
            size = int.from_bytes(data[at:at + 4], "big")
            data = zlib.decompressobj().decompress(data[at + 4:at + 4 + size], 50_000_000)
        p = json.loads(data.decode("utf-8"))
        if not all(isinstance(p[k], list) for k in ("palettes", "tiles", "sprites", "objects", "levels", "rules", "sounds", "songs")) \
                or not isinstance(p["settings"], dict) or not p["levels"] or not p["tiles"] or not p["sprites"]:
            raise ValueError
    except (ValueError, KeyError, TypeError, zlib.error):
        raise builder.BuildError("That file has no Ebbur Studio project in it. You can open project files (.json) and ROMs made with "
                                 "Build ROM in this program. Other games can't be turned into a project.")
    new_pictures(p)
    return new({"project": p})


def rom(q):
    os.makedirs(ROMS, exist_ok=True)
    with building:
        info = builder.build(q["project"], None, "export.bin")
        out = os.path.join(ROMS, file_name(q["project"].get("title")) + ".bin")
        with open(info["path"], "rb") as a, open(out, "wb") as b:
            b.write(with_project(a.read(), q["project"]))
    info["path"], info["size"] = out, os.path.getsize(out)
    return info


def pc(q):
    """The game as a Windows program. The project is not stored inside: this file is meant for players."""
    os.makedirs(ROMS, exist_ok=True)
    with building:
        full = fullcolor.Full() if (q["project"].get("settings") or {}).get("pcColors") else None
        info = builder.build(q["project"], None, "export.bin", full)
        out = os.path.join(ROMS, file_name(q["project"].get("title")) + ".exe")
        with open(info["path"], "rb") as f:
            pcgame.save(q["project"], f.read(), os.path.join(ROOT, "tools", "pcplayer.exe"), out, full.block() if full else b"")
    info["path"], info["size"] = out, os.path.getsize(out)
    return info


def show(q):
    os.makedirs(ROMS, exist_ok=True)
    os.startfile(ROMS if q.get("what") == "roms" else PROJECTS)
    return {}


checking = threading.Lock()


def check(q):
    """Sizes and warnings for the meters, without compiling."""
    with checking:                              # one at a time: several at once only make each other slow
        info = builder.generate(q["project"])[2]
        info["parts"] = parts.guess(info, info["texts"])
    return {k: info[k] for k in ("patterns", "patternLimit", "notes", "parts", "unused")}


def engine(q):
    """The engine's own source code, for the Code page."""
    return {"files": {n: builder.engine_text(n) for n in builder.ENGINE}}


def listen(q):
    """The real Genesis sound of one song or sound effect, as a WAV file."""
    p = copy.deepcopy(templates.make("blank"))
    level = p["levels"][0]
    level["things"] = [t for t in level["things"] if t["o"] == 0]
    p["rules"], p["codeEnabled"] = [], False
    if "song" in q:
        p["songs"], level["music"] = [q["song"]], 0
        s = q["song"]
        steps = 32 * max(1, len(s.get("order") or [0]))
        seconds = min(60, steps * 15 / max(30, float(s.get("tempo") or 120)) + 3)
    else:
        p["sounds"], level["music"] = [q["sound"]], -1
        p["settings"]["sounds"] = {}
        p["rules"] = [{"when": "time", "obj": -1, "n": 1, "level": -1, "repeat": False,
                       "do": [{"act": "sound", "obj": -1, "n": 0, "text": ""}]}]
        seconds = 6 + len(q["sound"].get("pcm") or "") * 3 // 4 / 16000
    for o in p["objects"]:
        o["sound"] = -1
    out = os.path.join(tc.BUILD, "preview.wav")
    with building:
        info = builder.build(p, 0, "preview.bin")
        if python(os.path.join(HERE, "player.py"), info["path"], "--wav", out, "%.1f" % seconds).wait(60):
            raise builder.BuildError("The sound could not be played.")
        with open(out, "rb") as f:
            return {"wav": base64.b64encode(f.read()).decode("ascii")}


def made_texture(q):
    """A theme made of a texture: how the editor lists it, and its tiles by role for a picture."""
    try:
        id = str(q.get("id"))[:700]
        texture.split(id)
        e = library.entry(id)
        if q.get("tiles"):
            e["tiles"] = {t["role"]: {k: t[k] for k in ("px", "mask", "drop") if t.get(k)} for t in library.data()["themes"][id]["tiles"]}
        return e
    except KeyError:
        raise builder.BuildError("There is no such texture.")


def part(q):
    try:
        return library.part(str(q.get("kind")), str(q.get("id")))
    except KeyError:
        raise builder.BuildError("That is not in the library.")


_index, indexing = [], threading.Lock()


def whole_library(q):
    """Worked out once: a window that asks again while it is being made waits for the same answer."""
    with indexing:
        if not _index:
            _index.append({**library.index(), "sounds": templates.SOUNDS, "huds": {"ready": hud.READY, "pieces": hud.PIECES, "cells": hud.CELLS, "most": hud.MOST, "icons": builder.ICONS | builder.hearts(),
                       "fonts": {k: builder.font_rows(k) for k in ("",) + builder.FONTS}}})
    return _index[0]


def shown_shape(q):
    """A shape of ground with the texture that is asked for."""
    try:
        return speedshapes.shown(speedshapes.clean(q.get("shape")), str(q.get("theme"))[:700])
    except KeyError:
        raise builder.BuildError("This texture has no ground for shapes.")
    except ValueError as e:
        raise builder.BuildError(str(e))


def own_library(f):
    def answer(q):
        try:
            return f(PROJECTS, q)
        except (ValueError, OSError) as e:
            raise builder.BuildError(str(e))
    return answer


API = {"library": whole_library, "part": part, "blocks": lambda q: blocks.make(q["theme"]), "texture": made_texture, "list": list_all, "template": template, "new": new, "load": load, "save": save, "random": random_level, "layouts": lambda q: layouts.make(q["id"], q.get("theme")) if q.get("id") else layouts.names(), "play": play, "watch": watch, "rom": rom, "pc": pc,
       "show": show, "open": open_file, "check": check, "mine": own_library(mine.all_of), "keepmine": own_library(mine.keep), "dropmine": own_library(mine.remove), "checkpack": own_library(lambda at, q: packs.clean(q)), "keeppack": own_library(mine.keep_pack),
       "modes": own_library(mine.modes), "keepmode": own_library(mine.keep_mode), "dropmode": own_library(mine.remove_mode),
       "shape": shown_shape, "shapes": own_library(lambda at, q: {"ready": readyshapes.all_of(), "mine": mine.shapes(at)}), "keepshape": own_library(mine.keep_shape), "dropshape": own_library(mine.remove_shape),
       "engine": engine, "listen": listen}


# ------------------------------------------------------------------ web server
class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *a):
        pass

    def allowed(self):
        """Only this computer's own editor window may talk to the server."""
        return self.headers.get("Host") == "127.0.0.1:%d" % self.server.server_port

    def reply(self, code, data, mime="application/json"):
        if not isinstance(data, bytes):
            data = json.dumps(data).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", mime + ("; charset=utf-8" if mime != "image/png" else ""))
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        path = self.path.split("?")[0]
        if not self.allowed():
            return self.reply(403, {"error": "Not allowed"})
        if path == "/alive" and self.path.endswith("?" + TOKEN):
            return self.alive()
        if path == "/watch" and self.path.endswith("?" + TOKEN) and state["rom"] \
                and self.headers.get("Origin") == "http://127.0.0.1:%d" % self.server.server_port:
            return self.watch()
        name = "index.html" if path == "/" else path[1:]
        full = os.path.join(UI, name)
        if not re.fullmatch(r"[\w-]+\.(html|js|css|png|svg)", name) or not os.path.exists(full):
            return self.reply(404, {"error": "Not found"})
        with open(full, "rb") as f:
            data = f.read()
        if name == "index.html":
            data = data.replace(b"%TOKEN%", TOKEN.encode())
        self.reply(200, data, MIME[os.path.splitext(name)[1]])

    def alive(self):
        """Stays open as long as the editor window does; the program ends soon after the last one closes."""
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Connection", "close")
        self.end_headers()
        state["pages"] += 1
        try:
            while True:
                self.wfile.write(b": hi\n\n")
                self.wfile.flush()
                time.sleep(2)
        except OSError:
            pass
        finally:
            state["pages"] -= 1
            state["left"] = time.time() + 6
            self.close_connection = True

    def watch(self):
        """A WebSocket: pictures and sound out, buttons in."""
        key = self.headers.get("Sec-WebSocket-Key", "") + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
        self.send_response(101)
        self.send_header("Upgrade", "websocket")
        self.send_header("Connection", "Upgrade")
        self.send_header("Sec-WebSocket-Accept", base64.b64encode(hashlib.sha1(key.encode()).digest()).decode())
        self.end_headers()
        self.close_connection = True
        with building:
            stop_watching()
            exe = os.path.join(os.path.dirname(sys.executable), "python.exe")
            game = state["watch"] = subprocess.Popen(
                [exe if os.path.exists(exe) else sys.executable, os.path.join(HERE, "stream.py")] + list(state["rom"]), cwd=ROOT,
                stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, creationflags=tc.NO_WINDOW)

        def buttons():
            try:
                while True:
                    head = self.rfile.read(2)
                    size = head[1] & 127 if len(head) == 2 else 127
                    if size > 125 or not head[1] & 128 or head[0] & 15 == 8:
                        break
                    mask = self.rfile.read(4)
                    data = bytes(b ^ mask[i & 3] for i, b in enumerate(self.rfile.read(size)))
                    if len(data) == 4:
                        game.stdin.write(data)
                        game.stdin.flush()
            except (OSError, ValueError, IndexError):
                pass
            game.kill()

        threading.Thread(target=buttons, daemon=True).start()
        try:
            while True:
                head = game.stdout.read(4)
                if len(head) < 4:
                    break
                size = int.from_bytes(head, "little")
                self.wfile.write((bytes((130, size)) if size < 126 else bytes((130, 126)) + struct.pack(">H", size) if size < 65536
                                  else bytes((130, 127)) + struct.pack(">Q", size)) + game.stdout.read(size))
        except OSError:
            pass
        finally:
            game.kill()
            game.wait(5)

    def do_POST(self):
        size = int(self.headers.get("Content-Length") or 0)
        if size > 60_000_000:
            self.close_connection = True
            return self.reply(413, {"error": "The project is too large."})
        body = self.rfile.read(size)
        action = API.get(self.path[5:]) if self.path.startswith("/api/") else None
        if not self.allowed() or self.headers.get("X-Token") != TOKEN:
            return self.reply(403, {"error": "This window belongs to an older session. Close it and start Ebbur Studio again."})
        if not action:
            return self.reply(404, {"error": "Not found"})
        try:
            self.reply(200, action(json.loads(body or b"{}")))
        except builder.BuildError as e:
            self.reply(400, {"error": str(e)})
        except ConnectionError:
            pass
        except Exception as e:
            with open(os.path.join(tc.BUILD, "error.log"), "a", encoding="utf-8") as f:
                f.write(time.strftime("%Y-%m-%d %H:%M:%S ") + self.path + "\n" + traceback.format_exc() + "\n")
            self.reply(500, {"error": "Something went wrong inside Ebbur Studio (%s: %s).\nDetails are in build/error.log."
                                      % (type(e).__name__, e)})


def open_window(url):
    for var in ("ProgramFiles(x86)", "ProgramFiles", "LocalAppData"):
        for exe in (r"Microsoft\Edge\Application\msedge.exe", r"Google\Chrome\Application\chrome.exe"):
            path = os.path.join(os.environ.get(var, ""), exe)
            if os.path.exists(path):
                subprocess.Popen([path, "--app=" + url, "--window-size=1400,900"])
                return
    webbrowser.open(url)


def main():
    sys.setswitchinterval(0.0005)       # the window gets its answers at once, also while a game is being checked
    threading.Thread(target=whole_library, args=(None,), daemon=True).start()     # ready when the editor asks for it
    os.makedirs(tc.BUILD, exist_ok=True)
    os.makedirs(PROJECTS, exist_ok=True)
    port = int(sys.argv[sys.argv.index("--port") + 1]) if "--port" in sys.argv else 0
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    server.daemon_threads = True
    threading.Thread(target=server.serve_forever, daemon=True).start()
    if "--no-window" not in sys.argv:
        open_window("http://127.0.0.1:%d/" % server.server_port)
    try:
        while state["pages"] or time.time() < state["left"] or building.locked() or "--no-window" in sys.argv:
            time.sleep(1)
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
