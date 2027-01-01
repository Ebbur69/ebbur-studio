"""Full colours for PC games. The ROM stays the one for the console. Beside it goes a list of what each 8 x 8 pattern
looked like before its colours were fitted into the console's 64, and pcplayer/full.h shows that instead."""
import struct

import toolchain as tc

LIMITS, COLORS, STRICT = 1, 2, 4        # bits of the flags at the end of the program (pcplayer/win.c)
PICTURE = 1 << 31                       # the pattern is in g_spriteTiles, not in g_tiles


def _rgb(c):
    try:
        return int(str(c).lstrip("#")[:6], 16)
    except ValueError:
        return 0


class Full:
    """Filled in by builder.generate()."""

    def __init__(self):
        self.pals, self.pats, self.levels = {}, {}, []

    def level(self, sky):
        self.now = {}
        self.levels.append([_rgb(sky), None, self.now])

    def console(self, pal):
        """The 64 colours that the level has on the console."""
        self.levels[-1][1] = [c for r in pal for c in r]

    def _put(self, key, colors, words):
        pal = tuple(_rgb(c) for c in (list(colors) + ["#000000"] * 16)[:16])
        self.now.setdefault(key, (self.pals.setdefault(pal, len(self.pals)), self.pats.setdefault(tuple(words), len(self.pats))))

    def tile(self, where, hw, colors, pat):
        """where: what TileBank.add() said, with the bits for a mirrored pattern."""
        if where >> 27 & 1:
            pat = tuple(r[::-1] for r in pat)
        if where >> 28 & 1:
            pat = pat[::-1]
        self._put((where & 0xFFFF, hw), colors, (int(r, 16) for r in pat))

    def figure(self, first, hw, colors, words):
        for k in range(0, len(words), 8):
            self._put((PICTURE | first + k // 8, hw), colors, words[k:k + 8])

    def block(self):
        """Everything the player needs, with the places of a few things in the ROM that was just built."""
        at, size = {}, {}
        for line in tc.run("nm", ["-S", "rom.out"]).splitlines():
            q = line.split()
            if len(q) == 4:
                at[q[3]], size[q[3]] = int(q[0], 16), int(q[1], 16)
        lost = [n for n in ("lv", "wet", "g_levels", "g_tiles", "g_spriteTiles") if n not in at]
        if lost:
            raise tc.BuildError("Full colours can't be used in this game, because its own engine code has no " + ", ".join(lost) + ".")
        out = [struct.pack("<11I", at["lv"] & 0xFFFF, at["wet"] & 0xFFFF, at["g_levels"], size["g_levels"] // len(self.levels),
                           at["g_tiles"], size["g_tiles"] // 32, at["g_spriteTiles"], size["g_spriteTiles"] // 32,
                           len(self.pals), len(self.pats), len(self.levels))]
        out += [struct.pack("<16I", *p) for p in self.pals]
        out += [struct.pack(">8I", *p) for p in self.pats]
        for sky, pal, seen in self.levels:
            out.append(struct.pack("<II64H", sky, len(seen), *pal))
            out += [struct.pack("<4I", k, hw, pal_, pat) for (k, hw), (pal_, pat) in seen.items()]
        data = b"".join(out)
        return data + struct.pack("<I", len(data))
