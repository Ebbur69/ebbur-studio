"""The shapes of the ground: every tile of a set drawn round a big picture (relief.py) and with an edge on top.

cap, under, side and rim give the colour of a point from how far in it is and how far along; the shapes are
just lines and circles, so any edge follows hills, pipes and loops."""
import math

import dress
import platshapes


def smooth(a):
    return a * a * (3 - 2 * a)


# ------------------------------------------------------------------ edges: d pixels in from the surface, s along it (they repeat after 32)
def _hang(s, tips):
    """Rounded tips that hang down. tips: (start, width, depth) -> how deep here, and how far across the tip (0..1)."""
    for a, w, d in tips:
        if a <= s < a + w:
            u = (s - a + .5) / w
            return d * (1 - abs(2 * u - 1) ** 2.4 * .45), u
    return 0, 0


GRASS = ((0, 9, 19), (9, 7, 14), (16, 6, 17), (22, 10, 20))
LONG = ((0, 5, 25), (5, 4, 18), (9, 7, 30), (16, 5, 21), (21, 6, 28), (27, 5, 16))
SNOW = ((0, 16, 18), (16, 7, 20), (23, 9, 15))
FRINGE = ((0, 16, 20), (16, 16, 20))


def _shade(d, deep):
    """The shadow that an edge throws on the wall under it."""
    return 1 if d < deep + 1 else 2 if d < deep + 5 else None


def cap(kind, d, s):
    """A colour, or None where the wall begins. 10-12 dark to light, 15 white, 1 line, 2-6 ground."""
    if kind in platshapes.CAPS:
        return platshapes.cap(kind, d, s)
    s %= 32
    if d < 0:
        return 0
    if kind == "none":
        return 6 if d < 2 else 5 if d < 4 else 1 if d < 5 else 2 if d < 8 else None
    if kind in ("grass", "long"):
        deep, u = _hang(s, GRASS if kind == "grass" else LONG)
        if d >= deep:
            return _shade(d, deep)
        if d < 2:
            return 12
        if d < 4:
            return 12 if (s * 5 + d) % 7 < 4 else 11
        side = u + (d / deep - .5) * .35
        return 1 if u > .86 and d > 7 else 10 if side > .68 else 12 if side < .3 and d < deep * .75 else 11
    if kind == "snow":
        deep, u = _hang(s, SNOW)
        if d >= deep:
            return _shade(d, deep)
        if d < 4:
            return 15
        side = u + (d / deep - .5) * .7
        return 15 if side < .32 else 12 if side < .62 else 11 if side < .95 else 10
    if kind == "sand":
        a = 9 + 2.4 * math.sin(s * math.tau / 32)
        b = 19 + 3 * math.sin(s * math.tau / 32 + 2.2)
        if d < 2:
            return 12
        if d < a:
            return 11 if (s * 3 + int(d) * 5) % 13 else 12
        if d < a + 1.5:
            return 10
        if d < b:
            return 12 if d < a + 3 else 11 if (s + int(d) * 3) % 11 > 1 else 10
        return _shade(d, b)
    if kind == "slab":
        if d < 15:
            q = s % 32
            return 1 if q == 31 or d >= 14 else 12 if d < 2 or q < 2 else 10 if d >= 11 or q >= 29 else 11 if (q * 7 + int(d) * 11) % 29 else 10
        if d < 23:
            return 5 if d < 17 else 4 if d < 20 else 3 if d < 22 else 1
        return 2 if d < 27 else None
    if kind == "metal":
        q = s % 16
        if d < 11:
            r = (q - 7.5) ** 2 + (d - 6) ** 2
            return 15 if r < 2 else 1 if r < 6 else 12 if d < 2 else 10 if d >= 9 else 11
        if d < 13:
            return 1
        if d < 22:
            return 1 if d >= 21 else (12 if d < 15 else 11 if d < 19 else 10) if (s + int(d)) % 16 < 8 else (5 if d < 15 else 4 if d < 19 else 3)
        return 2 if d < 26 else None
    if kind == "check":
        if d < 3:
            return 12 if d < 2 else 1
        if d < 19:
            q, r = s % 8, (int(d) - 3) % 8
            lit = (s // 8 + (int(d) - 3) // 8) % 2
            return (15 if q < 1 or r < 1 else 12) if lit else (11 if q < 1 or r < 1 else 10)
        return 1 if d < 20 else 11 if d < 22 else 10 if d < 23 else 1 if d < 24 else 2 if d < 28 else None
    if kind == "bricks":
        if d < 24:
            k = int(d) // 12
            q, r = (s + k * 8) % 16, int(d) % 12
            return 1 if q == 15 or r == 11 else 12 if r < 2 or q < 2 else 10 if r > 8 or q > 12 else 11
        return 2 if d < 28 else None
    if kind == "fringe":
        if d < 5:
            return 12 if d < 2 else 11 if d < 4 else 1
        deep, u = _hang(s, FRINGE)
        if abs(u - .5) < .1 and d < 28 and d >= deep:
            return 12 if u < .5 else 10
        if d >= deep:
            return _shade(d, deep)
        ring = deep - d
        return 10 if ring < 2 else 12 if ring < 5 else 10 if ring < 7 else 11
    if kind == "ornament":
        if d < 4:
            return 12 if d < 2 else 11 if d < 3 else 1
        if d < 20:
            r = math.hypot(s % 16 - 7.5, d - 11.5)
            return 1 if r < 1.5 else 15 if r < 3 else 12 if r < 4.6 else 10 if r < 5.6 else 1 if r < 6.6 else 11 if d < 18 else 10
        return 1 if d < 21 else 12 if d < 23 else 10 if d < 25 else 1 if d < 26 else 2 if d < 29 else None
    if kind == "neon":
        if d < 2:
            return 1
        if d < 10:
            return (10, 11, 12, 15, 15, 12, 11, 10)[int(d) - 2]
        if d < 12:
            return 1
        if d < 21:
            q = s % 16
            return (15 if 5 <= q < 7 and d < 16 else 12) if 4 <= q < 12 and 13 <= d < 19 else 1 if 3 <= q < 13 else 3 if d < 13 else 2
        return 1 if d < 24 else None
    if kind == "hazard":
        if d < 7:
            q = (s // 4 + int(d) // 3) % 2
            return 1 if d >= 6 else (15 if d < 1 else 12) if q else 10
        if d < 18:
            q = (s + int(d)) % 16
            return 1 if d < 8 or d >= 17 else 1 if q in (0, 8) else (9 if d < 11 else 8) if q < 8 else 2
        return 6 if d < 20 else 4 if d < 23 else 1 if d < 24 else 2 if d < 27 else None
    if kind == "lamps":
        if d < 6:
            return 12 if d < 2 else 11 if d < 4 else 10 if d < 5 else 1
        if d < 22:
            r = math.hypot(s % 32 - 15.5, d - 13.5)
            if r < 7.5:
                return 15 if r < 2.6 else 9 if r < 4.4 else 8 if r < 6 else 1
            return 1 if d >= 21 or d < 7 or s % 32 in (0, 31) else 11 if s % 32 in (1, 2) else 2 if (s + int(d)) % 4 else 3
        return 11 if d < 24 else 10 if d < 26 else 1 if d < 27 else 2 if d < 30 else None
    if kind == "boulders":
        k = 0 if d < 14 else 1
        q, r, w = (s + k * 11) % 32, d - k * 14, (20, 14)[k]
        q, w = (q, w) if q < w else (q - w, 32 - w)
        if d < 27:
            c = min(q, w - 1 - q, r, 13 - r)
            if c < 1 or min(q, w - 1 - q) + min(r, 13 - r) < 3:
                return 0 if d < 1 else 1
            return 12 if r < 4 or q < 3 else 10 if r > 9 or q > w - 4 else 11
        return 1 if d < 28 else 2 if d < 31 else None
    if kind == "teeth":
        if d < 6:
            return 12 if d < 2 else 11 if d < 5 else 1
        q = s % 16
        deep = 6 + 18 * (1 - abs(q - 7.5) / 8)
        if d >= deep:
            return _shade(d, deep)
        return 1 if deep - d < 1.5 else 12 if q < 6 else 11 if q < 9 else 10
    return 6


def under(kind, e, s):
    """The lower edge of something with air under it, e pixels up."""
    if kind in platshapes.CAPS:
        return platshapes.under(kind, e, s)
    deep = 9 + (2, 0, 3, 1)[s // 4 % 4]
    if e < 1:
        return 1
    if e < 5:
        return 10 if kind in ("metal", "neon", "check") and s % 16 < 8 else 2
    if e < 7:
        return 4 if s % 16 not in (0, 1) else 1
    return 1 if e < deep - 1 else 2 if e < deep + 1 else None


def side(e, y, left, kind=""):
    """The wall's own frame at its left (lit) or right (dark) end: e pixels in."""
    if kind in platshapes.CAPS:
        return platshapes.side(kind, e, y, left)
    y %= 32
    if e < 1:
        return 1
    if e < 9:
        q = y % 16
        if q > 13:
            return 1 if q == 15 else 2
        a = (6, 6, 5, 5, 4, 4, 3, 3) if left else (2, 2, 3, 3, 4, 4, 4, 5)
        v = a[e - 1]
        return min(6, v + 1) if q < 2 else (8 if left else 7) if 3 <= e < 6 and 5 <= q < 9 and y < 16 else v
    return 1 if e < 10 else 2 if e < (12 if left else 13) else None


def rim(d, s, top):
    """The lining of a loop."""
    if d < 1:
        return 12
    if d < 9:
        q = abs(s % 16 - 8)                      # the same from both sides: a loop is one quarter four times
        return 1 if q > 7.2 else 12 if d < 3 else 10 if d >= 7 or q > 5.6 else 11
    return 1 if d < 10 else 2 if d < 13 and top else None


# ------------------------------------------------------------------ shapes
class Piece:
    """A picture of w x h tiles. Every pixel has a colour and a digit of the mask (see dress.py)."""

    def __init__(self, w, h, wall):
        self.w, self.h, self.wall = w * 16, h * 16, wall
        self.c = [[0] * self.w for _ in range(self.h + 16)]
        self.k = [[0] * self.w for _ in range(self.h + 16)]

    def put(self, x, y, v, k=0):
        if v is None:
            v, k = int(self.wall[y % 16 * 128 + x % 16]), 1
        self.c[y][x], self.k[y][x] = v, k

    def tile(self, i, j):
        """(px, mask, drop) of one of its tiles."""
        cells = [(x, y) for y in range(j * 16, j * 16 + 16) for x in range(i * 16, i * 16 + 16)]
        return "".join("%x" % self.c[y][x] for x, y in cells), "".join(str(self.k[y][x]) for x, y in cells)

    def drop(self, i):
        y0 = self.h
        return "".join("%x" % (self.c[y][x] if not self.k[y][x] else 0) for y in range(y0, y0 + 16) for x in range(i * 16, i * 16 + 16))


def surface(kind, wall, w, h, top, slope=None, s0=0):
    """Ground under a line: top(x) in pixels."""
    p = Piece(w, h, wall)
    for x in range(p.w):
        t = top(x + .5)
        lean = (top(x + 1) - top(x)) if slope is None else slope
        f = 1 / math.hypot(1, lean)
        for y in range(p.h + 16):
            d = y + .5 - t
            p.put(x, y, 0 if d < 0 else cap(kind, max(0, d * f - .5 * f), x + s0))
    return p


def flat(kind, wall, n, version):
    """An ordinary piece of ground. n: what is beside it (1 above, 2 right, 4 below, 8 left)."""
    p = Piece(1, 1, wall)
    for y in range(32):
        for x in range(16):
            v, k = None, 0
            if not n & 8:
                v = side(x, y + 16 * version, True, kind)
            if v is None and not n & 2:
                v = side(15 - x, y + 16 * version, False, kind)
            if v is not None:
                k = 3
            if not n & 4:
                u = under(kind, 15 - y, x + 16 * version) if y < 16 else None
                if u is not None:
                    v, k = u, 0
            if not n & 1:
                c = cap(kind, y, x + 16 * version)
                if c is not None and (n & 4 or y < 9 or v is None):
                    v, k = c, 0
                for on, e in ((n & 8, x), (n & 2, 15 - x)):          # a round corner
                    if not on and y < 6 and (6 - e) ** 2 + (6 - y) ** 2 > 40 and e < 6:
                        v, k = 0, 0
                    elif not on and e < 2 and 2 < y < 27 and c is not None:
                        v, k = 1 if e < 1 else 12 if n & 2 or not n & 8 and x < 8 else 10, 0
            if y > 15 and k:
                v, k = None, 0
            p.put(x, y, v, k)
    return p


def back(wall, n, roof=False, version=0):
    """The dark wall far behind. Where it ends it is ragged."""
    p = Piece(1, 1, wall)
    for y in range(16):
        for x in range(16):
            r = lambda q: 3 + (0, 2, 3, 1)[(q + version * 5) // 4 % 4]
            e = min([99] + [d - r(q) for on, d, q in ((n & 1, y, x), (n & 2, 15 - x, y), (n & 4, 15 - y, x), (n & 8, x, y)) if not on])
            if e < 0:
                p.put(x, y, 0)
            elif e < 2 or roof and y < 5 + (0, 2, 3, 1)[(x + version * 8) // 4 % 4]:
                p.put(x, y, 1)
            else:
                p.put(x, y, int(dress.dark(wall, x, y), 16), 2)
    return p


def road(kind, wall, w, h, top, thick=36):
    """A thin road that hangs free: an edge above, a dark belly under it."""
    p = Piece(w, h, wall)
    for x in range(p.w):
        t, lean = top(x + .5), top(x + 1) - top(x)
        f = 1 / math.hypot(1, lean)
        for y in range(p.h):
            d = (y + .5 - t) * f
            e = thick - d
            q = x % 32
            v = 0 if d < 0 or e < 0 else cap(kind, max(0, d - .5 * f), x) if e >= 7 or d < 1 else None
            if v is None:
                v = 1 if e < 1 or 7 <= e < 8 or q == 31 else 3 if e < 3 else 5 if e < 6 else 6
            p.put(x, y, v)
    return p


def run(w, rise, soft, down=0):
    """A line that goes up `rise` pixels in w, straight in the middle and rounded for `soft` pixels at each end."""
    m = rise / (w - soft)
    def y(x):
        a = m * x * x / 2 / soft if x < soft else m * (x - soft / 2) if x < w - soft else rise - m * (w - x) ** 2 / 2 / soft
        return down + rise - a
    return y


R, CX, CY = 96, 160, 128                                  # the loop: a round hole, twelve tiles across
SPRING, SWEEP = 128, 54                                   # where its posts begin, and how many degrees the road climbs at each side


def post(x, y):
    """The posts that carry a loop: 32 pixels wide, from a head at the top to a foot on the ground."""
    y -= SPRING
    if y < 14 or y >= 84:                                 # the head and the foot
        q = y if y < 14 else 95 - y
        e = min(x, 31 - x) - (0 if q < 9 else 2)
        return None if e < 0 else 1 if e == 0 or q in (0, 8, 13) else 12 if q < 3 else 10 if q >= 6 or x > 25 else 11
    e = min(x, 31 - x) - 4
    if e < 0:
        return None
    if e == 0 or (y - 14) % 16 == 15:
        return 1
    tone = (4, 5, 6, 6, 5, 5, 4, 4, 3, 3, 2)[(x - 5) // 2]
    return min(6, tone + 1) if (y - 14) % 16 == 0 else max(2, tone - 1) if (y - 14) % 16 == 14 else tone


def loop(kind, wall):
    """A heavy block that stands on the ground: a flat top, a post at each side, dark corners behind them
    and a round hole where the road itself sweeps up at both sides."""
    p = Piece(20, 14, wall)
    for y in range(p.h):
        for x in range(p.w):
            dx, dy = x + .5 - CX, y + .5 - CY
            d = math.hypot(dx, dy) - R
            if d < 0:
                continue
            low = abs(math.atan2(dx, -dy)) / math.pi      # 0 at the top of the hole, 1 at the bottom
            rise = (1 - low) * 180                        # degrees up from the bottom
            if rise < SWEEP:                              # the ground goes on up into the hole
                v = cap(kind, int(d), int((1 - low) * 304))
                if v is not None and (v or d < 6):
                    p.put(x, y, 1 if rise > SWEEP - 1 else v, 3)
                    continue
            else:
                deep = 9 + 7 * math.sin(math.pi * low) ** 2 * (.45 + .55 * low)  # the inside of the hole shows at the sides
                s = low * 304
                if d < deep + 3:
                    q = abs(s % 16 - 8)
                    if d < 1:
                        v = 12
                    elif d < 3:
                        v = 11
                    elif d < deep - 1:
                        v = 1 if q > 7.2 else 2 if d > deep - 3 or q > 6 else 3 if d > 7 else 4
                    elif d < deep:
                        v = 1
                    elif d < deep + 2:
                        v = 12 if low < .5 else 10
                    else:
                        v = 1
                    p.put(x, y, v)
                    continue
            if y < SPRING:
                p.put(x, y, None)
                continue
            m = min(x, p.w - 1 - x)                       # both sides are each other's mirror image
            v = post(x if x < 160 else x - p.w + 32, y) if m < 32 else None
            if v is None and m >= 28:
                q = y - SPRING                            # a beam from post to post, and the dark wall behind
                if m >= 32 and q < 9:
                    v = 1 if q in (0, 8) else 12 if q < 3 else 11 if q < 6 else 10
                else:
                    v = 1 if q < 14 else int(dress.dark(wall, m, y), 16)
            if v is not None:
                p.put(x, y, v, 3 if v == 14 else 0)
    for b in range(0, p.h, 8):                            # a mere sliver of the wall is a plain shadow: that saves video memory
        for a in range(0, p.w, 8):
            rest = [(x, y) for y in range(b, b + 8) for x in range(a, a + 8) if p.k[y][x] == 1]
            if len(rest) < 30:
                for x, y in rest:
                    p.put(x, y, 2)
    return p


def pipe(kind, wall):
    p = Piece(6, 6, wall)
    for y in range(p.h + 16):
        for x in range(p.w):
            r = math.hypot(x + .5, max(0, y + .5))
            d = r - 80
            if d < 0 or y >= p.h and d < 0:
                p.put(x, y, 0)
                continue
            s = math.atan2(max(0, y + .5), x + .5) / math.tau * 512
            p.put(x, y, cap(kind, int(d), int(s)))
    return p


def flip(p):
    q = Piece(p.w // 16, p.h // 16, p.wall)
    for y in range(p.h + 16):
        for x in range(p.w):
            v, k = p.c[y][p.w - 1 - x], p.k[y][p.w - 1 - x]
            q.put(x, y, None if k == 1 else v, k)
    return q


# ------------------------------------------------------------------ small things
def draw(w, h, f):
    p = Piece(w, h, "1" * 16384)
    for y in range(p.h):
        for x in range(p.w):
            p.put(x, y, f(x, y))
    return p


def bevel(x, y, w, h, tones, line=1, t=3):
    if x in (0, w - 1) or y in (0, h - 1):
        return line
    return tones[2] if x < t or y < t else tones[0] if x >= w - t or y >= h - t else tones[1]


EDGE, GROUND, SECOND = (10, 11, 12), (3, 4, 6), (7, 8, 9)


def _block(x, y):
    r = abs(x - 7.5) + abs(y - 7.5)
    return (12 if x + y < 15 else 10) if r < 4 else 1 if r < 5 else bevel(x, y, 16, 16, SECOND)


def _crate(x, y):
    if x in (0, 15) or y in (0, 15):
        return 1
    if x < 3 or y < 3 or x > 12 or y > 12:
        return 6 if x < 2 or y < 2 else 5 if x < 13 and y < 13 else 3
    return 1 if abs(x - y) == 2 else 5 if abs(x - y) < 2 else 3 if x > y else 2


def _boost(x, y):
    if y < 1 or y > 13:
        return 1 if y < 15 else 2
    if y < 3 or y > 11:
        return 12 if y < 3 else 10
    a = (x + abs(y - 7)) % 8
    return 15 if a < 3 else 11 if a < 4 else 1


def _plank(x, y):
    if y > 10:
        return (2 if y < 14 else 0) if x in (3, 4, 11, 12) else 0
    return 1 if x == 15 or y in (0, 10) else 6 if y < 3 or x < 1 else 5 if y < 6 else 3


def _ladder(x, y):
    if x in (2, 3, 4, 11, 12, 13):
        return 6 if x in (2, 11) else 4 if x in (3, 12) else 2
    return {4: 6, 5: 4, 6: 2, 12: 6, 13: 4, 14: 2}.get(y, 0) if 4 < x < 11 else 0


def _spikes(x, y):
    q = x % 8 - 3.5
    if abs(q) > (y - 1) / 3.9 and y < 14:
        return 0
    return 1 if y > 13 or abs(q) > (y - 1) / 3.9 - 1 and q > 0 else 15 if q < -.5 else 12 if q < 1 else 6


def _water(x, y):
    return 13


def _wtop(x, y):
    d = y - 1.5 - 1.5 * math.sin(x * math.tau / 16)
    return 0 if d < 0 else 15 if d < 2 else 12 if d < 0 else 13


def _hot(x, y, top=False):
    if top:
        d = y - 2 - 1.6 * math.sin(x * math.tau / 16)
        if d < 3:
            return 0 if d < 0 else 9
    return 9 if (x * 3 + y * 5) % 16 < 2 else 8 if (x + y * 2) % 16 < 9 else 7


def _window(x, y):
    if x in (0, 31) or y in (0, 31):
        return 1
    if min(x, y, 31 - x, 31 - y) < 5:
        return 6 if x < 2 or y < 2 else 5 if x < 5 and y < 27 or y < 5 else 3
    if min(x, y, 31 - x, 31 - y) < 7:
        return 1
    return 14 if (x + y) % 16 < 9 or y < 11 else 13 if y > 14 else 14


def _pillar(x, y):
    e = min(x, 31 - x)
    if y < 12 or y >= 52:
        q = y if y < 12 else 63 - y
        if e < (0 if q < 6 else 2):
            return 0
        return 1 if q in (0, 6, 11) or e == (0 if q < 6 else 2) else 12 if q < 3 else 11 if q < 6 else 10 if x > 20 else 11
    if e < 5:
        return 0
    f = (x - 5) % 7
    return 1 if e == 5 or f == 6 else 6 if f < 2 else 5 if f < 4 else 3


def _bush(x, y):
    best = None
    for cx, cy, r in ((14, 30, 13), (32, 20, 17), (51, 29, 14)):
        d = math.hypot(x + .5 - cx, y + .5 - cy)
        if d < r and (best is None or cy > best[1]):
            best = cx, cy, r, d
    if not best:
        return 0
    cx, cy, r, d = best
    leaf = ((x % 8) + (y % 6)) % 5
    lit = (cx - x + (cy - y) * 1.6) / r
    return 1 if d > r - 1.3 else 12 if lit > .75 and leaf else 11 if lit > -.15 and leaf > 0 else 10


def _pole(x, y):
    """A striped post with a ball on top."""
    r = math.hypot(x - 7.5, y - 8)
    if r < 8:
        return 1 if r > 6.7 else 15 if math.hypot(x - 5, y - 5) < 2 else 9 if x + y < 14 else 8 if x + y < 19 else 7
    if y < 15 or not 4 <= x < 12:
        return 0
    return 1 if x in (4, 11) else ((15, 12, 12, 12, 11, 11)[x - 5] if (y + x) % 16 < 8 else (6, 5, 5, 4, 3, 3)[x - 5])


def _drum(x, y):
    """A great tank with bands."""
    u = (x + .5) / 64
    edge = 2 if y < 2 or y > 61 else 0
    if x < edge or x > 63 - edge:
        return 0
    if y in (0, 63) or x in (edge, 63 - edge) or y in (12, 50):
        return 1
    band = y < 12 or y > 50 or 28 <= y < 36
    if y in (27, 36):
        return 1
    v = 2 if u < .08 or u > .9 else 3 if u < .15 or u > .76 else 4 if u < .22 or u > .6 else 5 if u < .28 or u > .46 else 6
    return {2: 10, 3: 10, 4: 11, 5: 11, 6: 12}[v] if band else 15 if .33 < u < .38 else v


def _truss(x, y):
    """A mast of steel: two posts and crossed bars."""
    if x < 6 or x > 25:
        q = x if x < 6 else x - 26
        return (1, 6, 5, 4, 3, 1)[q]
    b, k = y % 32, x - 6
    if b < 5:
        return (1, 6, 5, 3, 1)[b]
    for v, c in ((b - 5 - k * 1.35, 0), (b - 5 - (19 - k) * 1.35, 1)):
        if -2 < v < 2:
            return 1 if v > 1 else 5 - c if v > -1 else 6 - c
    return 0


def _panel(x, y):
    """A hatch full of lamps and slits."""
    if x in (0, 63) or y in (0, 47):
        return 1
    if x < 4 or y < 4 or x > 59 or y > 43:
        return 6 if x < 4 and y < 44 or y < 4 else 3
    if 8 <= x < 40 and 8 <= y < 28:
        a, b = (x - 8) % 8, (y - 8) % 10
        return 1 if a in (0, 7) or b in (0, 9) else 15 if a < 3 and b < 3 else 9 if ((x - 8) // 8 + (y - 8) // 10 * 3) % 4 else 13
    if 44 <= x < 56 and 8 <= y < 40:
        return 1 if (y - 8) % 6 < 2 else 6 if (y - 8) % 6 == 2 else 4
    if 8 <= x < 40 and 32 <= y < 40:
        return 1 if y in (32, 39) or x in (8, 39) else (12 if y < 35 else 11) if (x + y) % 12 < 6 else 1
    return 5 if (x * 7 + y * 3) % 41 else 4


def _room(x, y):
    """A room seen through a frame, to walk in front of."""
    e = min(x, 95 - x, y, 63 - y)
    if e < 8:
        return 1 if e in (0, 7) else 12 if e < 3 else 10 if x > 80 or y > 56 else 11
    if e < 10:
        return 1
    a, b = (x - 10) % 26, (y - 10) % 44
    if y > 44:
        return 13 if y == 45 else 14 if (x + y) % 8 else 13
    if 4 <= a < 22 and 6 <= b < 28:
        return 1 if a in (4, 21, 12) or b in (6, 27) else 8 if b < 14 else 7
    return 14


def _tall(x, y):
    """A tall plant with hanging leaves."""
    if y > 30:
        c = 31 + 3 * math.sin(y / 17)
        d = x - c
        w = 4 + (y % 10) / 4
        if abs(d) < w:
            return 1 if abs(d) > w - 1.2 or y % 10 == 9 else 9 if d < -1 else 8 if d < 2 else 7
    for cx, cy, dx, dy, n in ((31, 26, -1, .15, 30), (31, 26, 1, .15, 30), (31, 25, -1, -.55, 24), (31, 25, 1, -.55, 24), (31, 24, .1, -1, 20)):
        for t in range(0, n, 2):
            px, py = cx + dx * t, cy + dy * t + (t * t) / (n * 1.6) * (1 if abs(dx) > .5 else .1)
            r = 5.4 * math.sin(math.pi * min(1, (t + 5) / (n + 6)))
            q = math.hypot(x - px, (y - py) * 1.1)
            if q < r:
                return 1 if q > r - 1.1 and y > py else 12 if y < py - 1 else 11 if y < py + 2 else 10
    return 0


def _cone(x, y):
    """A tower of rings that gets thinner."""
    k = y // 12
    w = 6 + k * 2 + (2 if y % 12 > 8 else 0)
    d = x - 15.5
    if abs(d) > w or y > 63:
        return 0
    if abs(d) > w - 1 or y % 12 == 11:
        return 1
    return (12 if d < -w * .3 else 11 if d < w * .4 else 10) if y % 12 > 7 else 6 if d < -w * .3 else 5 if d < w * .2 else 3


THINGS = {"block": ("solid", _block), "crate": ("solid", _crate), "boost": ("boost", _boost), "plank": ("oneway", _plank), "ladder": ("ladder", _ladder),
          "spikes": ("hazard", _spikes), "wtop": ("slow", _wtop), "water": ("slow", _water), "hottop": ("hazard", lambda x, y: _hot(x, y, True)), "hot": ("hazard", _hot)}
STAMPS = {"Window": (2, 2, "solid", _window), "Pillar": (2, 4, "empty", _pillar), "Bush": (4, 2, "empty", _bush), "Striped post": (1, 4, "empty", _pole),
          "Tank": (4, 4, "solid", _drum), "Mast": (2, 4, "empty", _truss), "Hatch": (4, 3, "solid", _panel), "Room": (6, 4, "empty", _room),
          "Tall plant": (4, 6, "empty", _tall), "Ring tower": (2, 4, "empty", _cone)}


def shapes(kind, wall, roles=None):
    """Every tile of a set, and the bigger pieces made of them."""
    tiles, number, stamps = [], {}, {}

    def add(role, typ, p, i=0, j=0, drop=False):
        if role in number:
            return number[role]
        t = {"role": role, "type": typ, "px": "", "mask": ""}
        if p is not None:
            t["px"], t["mask"] = p.tile(i, j)
            if not t["mask"].strip("0"):
                del t["mask"]
            if drop and j == p.h // 16 - 1:
                d = p.drop(i)
                if d.strip("0"):
                    t["drop"] = d
        else:
            del t["mask"]
        number[role] = len(tiles)
        tiles.append(t)
        return number[role]

    want = lambda r: roles is None or r in roles
    for n in range(16):
        for v in range(1 if n & 11 == 11 else 2):
            r = "g%d" % n + " b"[v].strip()
            add(r, "solid", flat(kind, wall, n, v) if want(r) else None, drop=not n & 1)
    if roles is None or any(r[0] in "ud" for r in roles):
        lines = {"up": lambda x: 16 - x / 2, "dn": lambda x: x / 2}
        for k, f in lines.items():
            p = surface(kind, wall, 2, 2, f)
            for i in (0, 1):
                add("%s%d" % (k, i + 1), "slope", p, i, 0)
                add("%s%du" % (k, i + 1), "solid", p, i, 1, True)
        for k, f in (("su", lambda x: 16 - x), ("sd", lambda x: x)):
            p = surface(kind, wall, 1, 2, f)
            add(k, "slope", p)
            add(k + "u", "solid", p, 0, 1, True)

    same = {}                                    # equal tiles of the platform pieces are one

    def big(name, p, typ, drop=True, share=False):
        rows = []
        n = 1000 if name == "Loop" else 0                 # saved games hold an older loop, with numbers from 1
        for j in range(p.h // 16):
            row = []
            for i in range(p.w // 16):
                px, k = p.tile(i, j)
                if not px.strip("0"):
                    row.append(None)
                elif k == "1" * 256 and typ != "empty" and not (name == "Loop" and j > 7):
                    row.append(number["g15"])
                else:
                    n += 1
                    t = typ(i, j, px) if callable(typ) else typ
                    r = "%s %d" % (name, n)
                    row.append(same.setdefault((t, px, k), r) if share else r)
                    if row[-1] == r:
                        add(r, t, p, i, j, drop)
                    row[-1] = number[row[-1]]
            rows.append(row)
        stamps[name] = rows

    if roles is None:
        full = lambda i, j, px: "slope" if "0" in px else "solid"
        hill = surface(kind, wall, 8, 4, lambda x: 24 + 24 * math.cos(math.pi * min(1, max(0, x / 128))))
        big("Hill up", hill, full)
        big("Hill down", flip(hill), full)
        chute = surface(kind, wall, 8, 7, run(128, 96, 32))
        big("Chute up", chute, full)
        big("Chute down", flip(chute), full)
        big("Hump", surface(kind, wall, 8, 3, lambda x: 16 + 16 * math.cos(math.tau * x / 128)), full)
        bend = road(kind, wall, 8, 6, run(128, 48, 48))
        big("Road up", bend, "slope", False)
        big("Road down", flip(bend), "slope", False)
        big("Road", road(kind, wall, 4, 3, lambda x: 0), "slope", False)
        big("Dip", surface(kind, wall, 6, 2, lambda x: 7 * math.sin(math.pi * x / 96) ** 2), full)
        q = pipe(kind, wall)
        big("Pipe right", q, full)
        big("Pipe left", flip(q), full)
        big("Loop", loop(kind, wall), lambda i, j, px: "solid" if j < 8 and (i < 4 or i > 15) else "empty" if i < 3 or i > 16 else "loopl" if i < 10 else "loopr", False)
        rows = stamps["Loop"]                    # its sides and its top are ordinary ground, with an edge that fits
        rock = lambda i, j: 0 <= i < 20 and 0 <= j < 14 and rows[j][i] is not None
        stamps["Loop"] = [[v if v != number["g15"] else number["g%d" % (rock(i, j - 1) | rock(i + 1, j) << 1 | rock(i, j + 1) << 2 | rock(i - 1, j) << 3)]
                           for i, v in enumerate(r)] for j, r in enumerate(rows)]
        for n, (w, h, typ, f) in STAMPS.items():
            big(n, draw(w, h, f), typ)
        platshapes._isle[0] = kind
        for n, (w, h, typ, f) in platshapes.STAMPS.items():
            big(n, draw(w, h, f), typ, False, True)
    for r, (typ, f) in THINGS.items():
        if want(r):
            add(r, typ, draw(1, 1, f))
    for n in range(16):
        r = "k%d" % n
        if want(r):
            add(r, "empty", back(wall, n))
    for r, v in (("kt", 0), ("ktb", 1)):
        if want(r):
            add(r, "empty", back(wall, 15, True, v))
    return tiles, stamps
