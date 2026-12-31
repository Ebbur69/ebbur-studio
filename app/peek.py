"""Test mode: looks into the running game's memory and tells the editor window what is going on."""
import base64
import json
import struct

NAMES = ("beatenLevel", "actors", "game", "lv", "camX", "camY", "nextState", "climbing", "rolling", "spin", "ang", "gsp",
         "g_sprites", "g_shapes", "g_objs")
ACTOR, SPRITE, OBJECT = 48, 37, 36       # sizes of Actor, SpriteDef and ObjDef in engine.h
MOMENTUM = 0x200                        # ObjDef.flags
VIEW_W, VIEW_H, HUD_H = 320, 208, 16
FX, DECOR = 44, 16                      # kinds
PLATFORM, BRAWL = 0, 4
EMPTY, SOLID, ONEWAY, HAZARD, GOAL, LADDER, ICE, BOOST, SLOW, SLOPE = range(10)


def symbols(text):
    """nm's list -> {name: address} of the things we want to see."""
    found = {}
    for line in text.splitlines():
        p = line.split()
        if len(p) == 3 and p[2] in NAMES:
            found[p[2]] = int(p[0], 16)
    return found


class Peek:
    def __init__(self, rom, names):
        self.rom, self.at = rom, {k: v & 0xFFFF if v >= 0xE00000 else v for k, v in names.items()}
        self.ok = all(k in names for k in ("actors", "game", "lv", "camX", "camY", "nextState", "g_sprites", "g_shapes", "g_objs"))
        self.level = None

    def ground(self, lv):
        """The level's map and what each of its tiles does, for drawing the solid parts."""
        rom = self.rom
        w, h, tiles = struct.unpack_from(">HHI", rom, lv + 4)
        kinds, shapes = struct.unpack_from(">II", rom, lv + 20)
        platform = rom[lv + 60] == PLATFORM
        cells = rom[tiles:tiles + w * h]
        types, slopes = [], {}
        for m in range(max(cells) + 1 if cells else 0):
            t = rom[kinds + m]
            if t >= SLOPE:
                slopes[m] = struct.unpack_from(">16H", rom, self.at["g_shapes"] + 32 * struct.unpack_from(">H", rom, shapes + m * 2)[0])
                t = SLOPE
            elif t in (ICE, BOOST) and platform:
                t = SOLID
            types.append(t)
        return {"w": w, "h": h, "cells": base64.b64encode(cells).decode("ascii"), "types": types, "slopes": slopes}

    def look(self, ram):
        """What the test mode shows for this picture."""
        at, rom = self.at, self.rom
        lv = struct.unpack_from(">I", ram, at["lv"])[0] if self.ok else 0
        if not 0 < lv < len(rom) - 76 or ram[at["nextState"]]:
            return {"play": 0}
        small = lambda name: ram[at[name]] if name in at else 0
        word = lambda name: struct.unpack_from(">h", ram, at[name])[0] if name in at else 0
        cx, cy, road = word("camX"), word("camY"), struct.unpack_from(">I", rom, lv + 72)[0]
        game = struct.unpack_from(">IHHHHBBBB", ram, at["game"])
        boxes, a0 = [], at["actors"]
        for i in range(0 if road else 128):
            a = a0 + i * ACTOR
            on, hidden, obj, kind, sprite, hp, inv, dying = ram[a + 20:a + 28]
            if not on or hidden or dying or kind in (FX, DECOR):
                continue
            x, y = struct.unpack_from(">ii", ram, a)
            bx, by, bw, bh = struct.unpack_from(">bbBB", rom, at["g_sprites"] + sprite * SPRITE + 5)
            x, y = (x >> 8) + bx - cx, (y >> 8) + by - cy
            if rom[lv + 60] == BRAWL:                       # jumping there is height above the floor
                y -= struct.unpack_from(">i", ram, a + 38)[0] >> 8
            if x < VIEW_W and y < VIEW_H and x + bw > 0 and y + bh > 0:
                boxes.append([kind, x, y, bw, bh, hp, inv, i, obj])
        x, y, vx, vy = struct.unpack_from(">iihh", ram, a0)
        return {"play": 1, "lv": lv, "mode": rom[lv + 60], "road": bool(road), "fast": int(self.fast(ram, a0) and rom[lv + 60] == PLATFORM), "cam": [cx, cy], "x": x, "y": y, "vx": vx, "vy": vy,
                "gsp": word("gsp"), "ang": small("ang"), "roll": small("rolling"), "spin": small("spin"), "climb": small("climbing"),
                "ground": ram[a0 + 34], "inv": ram[a0 + 26], "dying": ram[a0 + 27], "hp": game[6], "frames": game[2], "boxes": boxes}

    def fast(self, ram, hero):
        return struct.unpack_from(">H", self.rom, self.at["g_objs"] + ram[hero + 22] * OBJECT + 6)[0] & MOMENTUM

    def message(self, ram, more):
        d = self.look(ram)
        d.update(more)
        if d["play"] and d["lv"] != self.level:
            self.level = d["lv"]
            d["map"] = self.ground(d["lv"])
        return json.dumps(d, separators=(",", ":")).encode("ascii")
