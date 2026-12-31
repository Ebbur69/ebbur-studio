"""Small ctypes wrapper around the Genesis Plus GX libretro core."""
import ctypes as C
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CORE = os.path.join(ROOT, "tools", "genesis_plus_gx_libretro.dll")

# libretro joypad ids. On this core: Genesis A=Y, B=B, C=A, Start=START.
IDS = {"up": 4, "down": 5, "left": 6, "right": 7, "start": 3, "a": 1, "b": 0, "c": 8}


class GameInfo(C.Structure):
    _fields_ = [("path", C.c_char_p), ("data", C.c_void_p), ("size", C.c_size_t), ("meta", C.c_char_p)]


class AvInfo(C.Structure):
    _fields_ = [("bw", C.c_uint), ("bh", C.c_uint), ("mw", C.c_uint), ("mh", C.c_uint),
                ("aspect", C.c_float), ("fps", C.c_double), ("rate", C.c_double)]


ENV_T = C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)
VIDEO_T = C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)
AUDIO_T = C.CFUNCTYPE(None, C.c_int16, C.c_int16)
BATCH_T = C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)
POLL_T = C.CFUNCTYPE(None)
STATE_T = C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)


class Emulator:
    def __init__(self, rom_path):
        self.lib = lib = C.CDLL(CORE)
        self.keys = set()           # player 1
        self.keys2 = set()          # player 2
        self.frame = None          # (bytes RGB565, width, height, pitch)
        self.audio = bytearray()
        self.dir = os.path.join(ROOT, "build").encode("utf-8")
        self._cb = [ENV_T(self._env), VIDEO_T(self._video), AUDIO_T(self._sample),
                    BATCH_T(self._batch), POLL_T(lambda: None), STATE_T(self._state)]
        for name, cb in zip(("environment", "video_refresh", "audio_sample", "audio_sample_batch",
                             "input_poll", "input_state"), self._cb):
            getattr(lib, "retro_set_" + name)(cb)
        lib.retro_load_game.restype = C.c_bool
        lib.retro_get_memory_data.restype = C.c_void_p
        lib.retro_get_memory_size.restype = C.c_size_t
        lib.retro_init()
        with open(rom_path, "rb") as f:
            data = f.read()
        self._rom = C.create_string_buffer(data, len(data))
        info = GameInfo(os.path.abspath(rom_path).encode("utf-8"), C.cast(self._rom, C.c_void_p), len(data), None)
        if not lib.retro_load_game(C.byref(info)):
            raise RuntimeError("The emulator could not open the ROM.")
        av = AvInfo()
        lib.retro_get_system_av_info(C.byref(av))
        self.fps, self.rate = av.fps, int(round(av.rate))

    def _env(self, cmd, data):
        cmd &= 0xFFFF
        if cmd == 10:                       # SET_PIXEL_FORMAT, 2 = RGB565
            return C.cast(data, C.POINTER(C.c_int))[0] == 2
        if cmd in (9, 31):                  # system / save directory
            C.cast(data, C.POINTER(C.c_char_p))[0] = self.dir
            return True
        if cmd == 17:                       # variables changed?
            C.cast(data, C.POINTER(C.c_bool))[0] = False
            return True
        return False

    def _video(self, data, w, h, pitch):
        if data:
            self.frame = (C.string_at(data, pitch * h), w, h, pitch)

    def _sample(self, l, r):
        self.audio += C.string_at((C.c_int16 * 2)(l, r), 4)

    def _batch(self, data, frames):
        self.audio += C.string_at(data, frames * 4)
        return frames

    def _state(self, port, device, index, ident):
        return 1 if ident in (self.keys2 if port else self.keys) and port < 2 else 0

    def save(self, path):
        """Keeps the cartridge's memory in a file, if the game has any."""
        p, n = self.lib.retro_get_memory_data(0), self.lib.retro_get_memory_size(0)
        raw = C.string_at(p, n) if p and n else b""
        if raw.strip(b"\0\xff"):
            with open(path, "wb") as f:
                f.write(raw)

    def restore(self, path):
        p, n = self.lib.retro_get_memory_data(0), self.lib.retro_get_memory_size(0)
        if p and os.path.exists(path):
            with open(path, "rb") as f:
                raw = f.read(65536)
            C.memmove(p, raw, min(len(raw), n or 65536))

    def run(self, frames=1, keys=""):
        """keys: names separated by spaces, held down for all the frames."""
        if keys is not None:
            self.keys = {IDS[k] for k in keys.split() if k[0] != "2"}
            self.keys2 = {IDS[k[1:]] for k in keys.split() if k[0] == "2"}
        for _ in range(frames):
            self.lib.retro_run()

    def ram(self):
        """The 64 KB of work RAM, in 68000 (big-endian) order."""
        p, n = self.lib.retro_get_memory_data(2), self.lib.retro_get_memory_size(2)
        raw = bytearray(C.string_at(p, n))
        raw[0::2], raw[1::2] = raw[1::2], raw[0::2]
        return bytes(raw)

    def save_png(self, path):
        from PIL import Image
        data, w, h, pitch = self.frame
        Image.frombuffer("RGB", (w, h), data, "raw", "BGR;16", pitch, 1).save(path)

    def close(self):
        self.lib.retro_unload_game()
        self.lib.retro_deinit()
