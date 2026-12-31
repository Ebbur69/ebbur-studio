"""Plays a ROM for the editor window: pictures and sound go out on stdout, buttons come in on stdin.

Runs as its own program, so that a crash in the emulator never takes the editor with it.
   stream.py rom {"symbol": address, ...}
Out: u32 length, then u8 type 1, u8 number of the beaten level (0 = none), u16 width, u16 height, RGB565 rows, s16 stereo sound.
     The first message has type 0: u16 sound rate, u16 pictures per second * 100.
     In test mode each picture comes after a message of type 2: u8 0, then JSON (see peek.py) about that picture.
In:  4 bytes each time something changes: buttons of player 1, buttons of player 2, flags, command.
     Flags: 1 window is not in front, 2 test mode, 4 paused, 8 slow, 16 rewind.
     Commands: 1 next picture, 2 save the spot, 3 back to the spot.
"""
import collections
import ctypes
import json
import os
import queue
import struct
import sys
import threading
import time

from emulator import IDS, Emulator
from peek import Peek

NAMES = ("up", "down", "left", "right", "start", "a", "b", "c")
AWAY, TEST, PAUSE, SLOW, REWIND = 1, 2, 4, 8, 16
STEP, SAVE, BACK = 1, 2, 3
EVERY, SPOTS = 4, 300                   # rewind: a snapshot every 4 pictures, 20 seconds in all
state = {"in": (0, 0, 0), "open": True}
commands = queue.Queue()


def listen():
    while True:
        d = sys.stdin.buffer.read(4)
        if len(d) < 4:
            state["open"] = False
            return
        state["in"] = tuple(d[:3])
        if d[3]:
            commands.put(d[3])


def held(mask):
    return {IDS[n] for i, n in enumerate(NAMES) if mask >> i & 1}


def main(rom, names):
    out = sys.stdout.buffer
    e = Emulator(rom)
    with open(rom, "rb") as f:
        peek = Peek(f.read(), names)
    beaten = names.get("beatenLevel", 0)

    def send(data):
        out.write(struct.pack("<I", len(data)) + data)
        out.flush()

    send(struct.pack("<BBHH", 0, 0, e.rate, int(e.fps * 100)))
    threading.Thread(target=listen, daemon=True).start()
    lib = e.lib
    lib.retro_serialize_size.restype = ctypes.c_size_t
    lib.retro_serialize.argtypes = lib.retro_unserialize.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
    lib.retro_serialize.restype = lib.retro_unserialize.restype = ctypes.c_bool
    ram = lib.retro_get_memory_data(2)
    past, spot, count = collections.deque(maxlen=SPOTS), None, 0

    def snapshot():
        size = lib.retro_serialize_size()
        buf = ctypes.create_string_buffer(size)
        return (buf, e.frame) if lib.retro_serialize(buf, size) else None

    def go_back(shot):
        lib.retro_unserialize(shot[0], len(shot[0]))
        e.frame = shot[1]

    def show(test, sound):
        data, w, h, pitch = e.frame
        rows = data if pitch == w * 2 else b"".join(data[y * pitch:y * pitch + w * 2] for y in range(h))
        if test:
            send(b"\2\0" + peek.message(e.ram(), {"spot": bool(spot), "past": round(len(past) * EVERY / e.fps, 1)}))
        won = ctypes.c_ubyte.from_address(ram + (beaten & 0xFFFF ^ 1)).value if beaten else 0
        send(struct.pack("<BBHH", 1, won, w, h) + rows[:w * h * 2] + (bytes(e.audio) if sound else b""))

    ctypes.windll.winmm.timeBeginPeriod(1)
    step, due, before = 1 / e.fps, time.perf_counter(), False
    while state["open"]:
        one, two, flags = state["in"]
        test = bool(flags & TEST)
        try:
            command = commands.get_nowait() if test else 0
        except queue.Empty:
            command = 0
        if flags & AWAY:
            time.sleep(.02)
            due = time.perf_counter()
            continue
        if not test:
            past.clear()
        else:
            if not before:
                peek.level = None               # the window needs the map again
            moved = command == BACK and spot
            if command == SAVE:
                spot = snapshot()
            elif moved:
                go_back(spot)
                past.clear()
            elif flags & REWIND and past:
                go_back(past.pop())
                moved = True
            if moved or command == SAVE or (before and command != STEP and flags & (PAUSE | REWIND)):
                if e.frame and (moved or command == SAVE):
                    show(True, False)
                before = True
                time.sleep(step * (2 if moved else 1))
                due = time.perf_counter()
                continue
        before = test
        e.keys, e.keys2 = held(one), held(two)
        if test and e.frame and count % EVERY == 0:
            shot = snapshot()
            if shot:
                past.append(shot)
        count += 1
        e.audio.clear()
        e.run(1, None)
        if e.frame:
            show(test, not test or not flags & (SLOW | PAUSE))
        due += step * (4 if test and flags & SLOW else 1)
        now = time.perf_counter()
        if due > now:
            time.sleep(due - now)
        elif now - due > .2:
            due = now


if __name__ == "__main__":
    try:
        main(sys.argv[1], json.loads(sys.argv[2]))
    except OSError:
        pass
    os._exit(0)
