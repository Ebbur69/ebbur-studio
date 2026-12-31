"""The game window.   player.py rom [title]          play
                      player.py rom --wav out secs   record the sound without a window"""
import ctypes as C
import ctypes.wintypes as W
import os
import sys
import time
import wave

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emulator import Emulator, IDS

KEYS = [(0x26, "up"), (0x28, "down"), (0x25, "left"), (0x27, "right"), (0x0D, "start"),
        (0x5A, "a"), (0x20, "a"), (0x58, "b"), (0x43, "c")]           # arrows, Enter, Z or Space, X, C
KEYS2 = [(0x57, "up"), (0x53, "down"), (0x41, "left"), (0x44, "right"), (0x54, "start"),
         (0x46, "a"), (0x47, "b"), (0x48, "c")]                          # player 2: W A S D, F, G, H, T
PAD = [(0x0001, "up"), (0x0002, "down"), (0x0004, "left"), (0x0008, "right"), (0x0010, "start"),
       (0x1000, "a"), (0x4000, "b"), (0x2000, "c"), (0x8000, "b")]     # Xbox style controller


def record(rom, out, seconds):
    e = Emulator(rom)
    e.run(int(seconds * e.fps))
    data = bytes(e.audio)
    data = data[e.rate * 4:]            # without the click when the console is switched on
    first = next((i for i in range(0, len(data) - 3, 4)
                  if abs(int.from_bytes(data[i:i + 2], "little", signed=True)) > 200), 0)
    with wave.open(out, "wb") as f:
        f.setnchannels(2)
        f.setsampwidth(2)
        f.setframerate(e.rate)
        f.writeframes(data[max(0, first - first % 4 - 400):])
    e.close()


class BitmapInfo(C.Structure):
    _fields_ = [("size", W.DWORD), ("w", W.LONG), ("h", W.LONG), ("planes", W.WORD), ("bits", W.WORD),
                ("comp", W.DWORD), ("isize", W.DWORD), ("xp", W.LONG), ("yp", W.LONG), ("used", W.DWORD),
                ("imp", W.DWORD), ("masks", W.DWORD * 3)]


class WaveFormat(C.Structure):
    _pack_ = 1
    _fields_ = [("tag", W.WORD), ("ch", W.WORD), ("rate", W.DWORD), ("bps", W.DWORD), ("align", W.WORD),
                ("bits", W.WORD), ("extra", W.WORD)]


class WaveHeader(C.Structure):
    _fields_ = [("data", C.c_void_p), ("len", W.DWORD), ("rec", W.DWORD), ("user", C.c_void_p),
                ("flags", W.DWORD), ("loops", W.DWORD), ("next", C.c_void_p), ("res", C.c_void_p)]


class Speaker:
    """A short queue of sound buffers. It also sets the pace of the game."""
    COUNT, AHEAD = 8, 4

    def __init__(self, rate):
        self.mm = mm = C.WinDLL("winmm")
        mm.waveOutOpen.argtypes = [C.c_void_p, W.UINT, C.c_void_p, C.c_void_p, C.c_void_p, W.DWORD]
        for f in (mm.waveOutPrepareHeader, mm.waveOutWrite, mm.waveOutUnprepareHeader):
            f.argtypes = [C.c_void_p, C.c_void_p, W.UINT]
        mm.waveOutReset.argtypes = mm.waveOutClose.argtypes = [C.c_void_p]
        self.h = C.c_void_p()
        fmt = WaveFormat(1, 2, rate, rate * 4, 4, 16, 0)
        self.ok = mm.waveOutOpen(C.byref(self.h), 0xFFFFFFFF, C.byref(fmt), None, None, 0) == 0
        self.slots, self.n = [], 0
        for _ in range(self.COUNT if self.ok else 0):
            buf, head = C.create_string_buffer(8192), WaveHeader()
            head.data, head.len = C.addressof(buf), 8192
            mm.waveOutPrepareHeader(self.h, C.byref(head), C.sizeof(head))
            head.flags |= 1
            self.slots.append((buf, head))

    def queued(self):
        return sum(1 for _, h in self.slots if h.flags & 16)

    def write(self, data):
        buf, head = self.slots[self.n]
        if head.flags & 16 or not data:
            return
        data = data[:8192]
        C.memmove(buf, data, len(data))
        head.len = len(data)
        if self.mm.waveOutWrite(self.h, C.byref(head), C.sizeof(head)):
            self.ok = False             # the sound device went away
        self.n = (self.n + 1) % self.COUNT

    def close(self):
        if self.h:
            self.mm.waveOutReset(self.h)
            self.mm.waveOutClose(self.h)


class Pad(C.Structure):
    _fields_ = [("packet", W.DWORD), ("buttons", W.WORD), ("lt", C.c_ubyte), ("rt", C.c_ubyte),
                ("lx", C.c_short), ("ly", C.c_short), ("rx", C.c_short), ("ry", C.c_short)]


class Gamepad:
    def __init__(self, number=0):
        self.number, self.retry = number, 0
        try:
            self.x = C.WinDLL("xinput1_4")
        except OSError:
            self.x = None

    def keys(self):
        if not self.x or time.time() < self.retry:
            return set()
        p = Pad()
        if self.x.XInputGetState(self.number, C.byref(p)):
            self.retry = time.time() + 2        # asking for a missing controller is slow
            return set()
        k = {n for bit, n in PAD if p.buttons & bit}
        k |= {n for on, n in ((p.lx < -12000, "left"), (p.lx > 12000, "right"),
                              (p.ly > 12000, "up"), (p.ly < -12000, "down")) if on}
        return k


def play(rom, title):
    import tkinter as tk
    try:
        C.WinDLL("shcore").SetProcessDpiAwareness(1)
    except (OSError, AttributeError):
        pass
    user, gdi = C.WinDLL("user32"), C.WinDLL("gdi32")
    user.GetDC.argtypes, user.GetDC.restype = [C.c_void_p], C.c_void_p
    user.ReleaseDC.argtypes = [C.c_void_p, C.c_void_p]
    gdi.StretchDIBits.argtypes = [C.c_void_p] + [C.c_int] * 8 + [C.c_char_p, C.c_void_p, W.UINT, W.DWORD]
    gdi.PatBlt.argtypes = [C.c_void_p] + [C.c_int] * 4 + [W.DWORD]

    e = Emulator(rom)
    memory = os.path.splitext(rom)[0] + ".srm"
    e.restore(memory)
    root = tk.Tk()
    root.title(title + "  -  Arrows: move   Z: A   X: B   C: C   Enter: Start   Player 2: WASD F G H   F11: full screen")
    scale = max(1, min((root.winfo_screenwidth() - 80) // 320, (root.winfo_screenheight() - 160) // 224, 4))
    w, h = 320 * scale, 224 * scale
    root.geometry("%dx%d+%d+%d" % (w, h, (root.winfo_screenwidth() - w) // 2,
                                   max(0, (root.winfo_screenheight() - h) // 2 - 40)))
    root.minsize(320, 224)
    root.configure(bg="black")
    view = tk.Frame(root, bg="", width=w, height=h)
    view.pack(fill="both", expand=True)
    state = {"open": True, "full": False, "clear": 3, "mute": False}

    def full(on):
        state["full"] = on
        root.attributes("-fullscreen", on)

    root.protocol("WM_DELETE_WINDOW", lambda: state.update(open=False))
    root.bind("<F11>", lambda _: full(not state["full"]))
    root.bind("<Escape>", lambda _: full(False) if state["full"] else state.update(open=False))
    root.bind("<F5>", lambda _: e.lib.retro_reset())
    root.bind("m", lambda _: state.update(mute=not state["mute"]))
    view.bind("<Configure>", lambda _: state.update(clear=3))
    root.attributes("-topmost", True)
    root.update()
    root.attributes("-topmost", False)
    root.focus_force()

    C.WinDLL("winmm").timeBeginPeriod(1)
    speaker, pad, pad2, hwnd = Speaker(e.rate), Gamepad(), Gamepad(1), view.winfo_id()
    bi = BitmapInfo(40, 0, 0, 1, 16, 3, 0, 0, 0, 0, 0, (W.DWORD * 3)(0xF800, 0x07E0, 0x001F))
    due = time.perf_counter()
    try:
        while state["open"]:
            root.update()
            if not state["open"]:
                break
            keys, keys2 = pad.keys(), pad2.keys()
            if root.focus_displayof():
                keys |= {n for code, n in KEYS if user.GetAsyncKeyState(code) & 0x8000}
                keys2 |= {n for code, n in KEYS2 if user.GetAsyncKeyState(code) & 0x8000}
            e.keys, e.keys2 = {IDS[k] for k in keys}, {IDS[k] for k in keys2}
            e.run(1, None)
            data, fw, fh, pitch = e.frame
            cw, ch = view.winfo_width(), view.winfo_height()
            s = min(cw / fw, ch / fh)
            s = int(s) if s >= 1 and not state["full"] else s
            dw, dh = int(fw * s), int(fh * s)
            x, y = (cw - dw) // 2, (ch - dh) // 2
            dc = user.GetDC(hwnd)
            if state["clear"]:
                state["clear"] -= 1
                gdi.PatBlt(dc, 0, 0, cw, ch, 0x42)
            bi.w, bi.h = pitch // 2, -fh
            gdi.StretchDIBits(dc, x, y, dw, dh, 0, 0, fw, fh, data, C.byref(bi), 0, 0x00CC0020)
            user.ReleaseDC(hwnd, dc)
            sound = bytes(e.audio)
            e.audio.clear()
            if speaker.ok:
                speaker.write(b"\0" * len(sound) if state["mute"] else sound)
                limit = time.perf_counter() + 0.1
                while speaker.queued() >= speaker.AHEAD and time.perf_counter() < limit:
                    time.sleep(0.001)
            else:
                due = max(due + 1 / e.fps, time.perf_counter() - 0.05)
                time.sleep(max(0, due - time.perf_counter()))
    except tk.TclError:
        pass                    # the window was closed in the middle of a frame
    e.save(memory)
    speaker.close()
    e.close()


if __name__ == "__main__":
    if "--wav" in sys.argv:
        record(sys.argv[1], sys.argv[3], float(sys.argv[4]))
    else:
        play(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "My Game")
