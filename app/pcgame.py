"""Saves a game as a Windows program: tools/pcplayer.exe + an icon + the ROM (see pcplayer/win.c for the layout)."""
import ctypes
import os
import shutil
import struct

import fullcolor
from builder import BuildError

MAGIC = b"GMPC0001"
SIDE = 48


def _picture(project):
    """The game's first player figure as a 48 x 48 list of colours (None = see-through)."""
    objects, sprites = project["objects"], project["sprites"]
    s = next((sprites[o["sprite"]] for o in objects if o.get("kind") == "player" and 0 <= (o.get("sprite") or 0) < len(sprites)), sprites[0])
    w, h, px = s["w"], s["h"], s["frames"][0]["px"]
    pal = [tuple(int(c[i:i + 2], 16) for i in (1, 3, 5)) for c in project["palettes"][s.get("pal", 0)]]
    used = [(i % w, i // w) for i, c in enumerate(px) if c != "0"]
    if not used:
        return None
    left, top = min(x for x, _ in used), min(y for _, y in used)
    wide, high = max(x for x, _ in used) - left + 1, max(y for _, y in used) - top + 1
    big = max(wide, high)
    zoom = max(1, SIDE // big) if big <= SIDE else SIDE / big
    x0, y0 = (SIDE - wide * zoom) / 2, (SIDE - high * zoom) / 2
    out = []
    for y in range(SIDE):
        for x in range(SIDE):
            u, v = int((x - x0) // zoom), int((y - y0) // zoom)
            c = px[(v + top) * w + u + left] if 0 <= u < wide and 0 <= v < high else "0"
            out.append(None if c == "0" else pal[int(c, 16)])
    return out


def _set_icon(path, picture):
    rows = b"".join(bytes((c[2], c[1], c[0], 255)) if c else b"\0\0\0\0"
                    for y in range(SIDE - 1, -1, -1) for c in picture[y * SIDE:(y + 1) * SIDE])
    mask = bytes((SIDE + 31) // 32 * 4 * SIDE)
    image = struct.pack("<IiiHHIIiiII", 40, SIDE, SIDE * 2, 1, 32, 0, len(rows) + len(mask), 0, 0, 0, 0) + rows + mask
    group = struct.pack("<HHH", 0, 1, 1) + struct.pack("<BBBBHHIH", SIDE, SIDE, 0, 0, 1, 32, len(image), 1)
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.BeginUpdateResourceW.restype = ctypes.c_void_p
    k.BeginUpdateResourceW.argtypes = [ctypes.c_wchar_p, ctypes.c_int]
    k.UpdateResourceW.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_ushort, ctypes.c_char_p, ctypes.c_uint]
    k.EndUpdateResourceW.argtypes = [ctypes.c_void_p, ctypes.c_int]
    job = k.BeginUpdateResourceW(path, 0)
    if job:
        ok = k.UpdateResourceW(job, 3, 1, 0, image, len(image)) and k.UpdateResourceW(job, 14, 1, 0, group, len(group))
        k.EndUpdateResourceW(job, 0 if ok else 1)


def flags(project):
    """What the maker chose under "Save as PC game". Projects from before that have no choice: 0."""
    st = project.get("settings") or {}
    return ({True: fullcolor.LIMITS, False: fullcolor.STRICT}.get(st.get("pcFree"), 0)) | (fullcolor.COLORS if st.get("pcColors") else 0)


def save(project, rom, player, out, colors=b""):
    """Writes the program `out` from the finished ROM (bytes). colors: Full.block(), when the game has full colours."""
    if not os.path.exists(player):
        raise BuildError("The file tools/pcplayer.exe is missing, so a PC game can't be made. Get Ebbur Studio again to bring it back.")
    title = (project.get("title") or "Game").encode("utf-8")[:120].decode("utf-8", "ignore").encode("utf-8")
    new = out + ".new.exe"
    try:
        shutil.copyfile(player, new)
        picture = _picture(project)
        if picture:
            _set_icon(new, picture)
        with open(new, "ab") as f:
            f.write(colors + rom + title.ljust(128, b"\0") + struct.pack("<II", flags(project), len(rom)) + MAGIC)
        os.replace(new, out)
    except PermissionError:
        raise BuildError("The PC game could not be written. If the game is running, close it and try again.")
    finally:
        if os.path.exists(new):
            os.remove(new)
