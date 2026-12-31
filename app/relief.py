"""The walls of the big sets of ground: a fine grain, and large carved shapes that catch the light.

A wall is 128 x 128 pixels and goes on without a seam in every direction. Its colours are numbers:
1 the darkest line, 2-6 the ground from dark to light, 7-9 a second colour."""
import gzip
import json
import math
import os

SIZE = 128


def noise(x, y, s=0):
    n = (x * 374761393 + y * 668265263 + s * 1274126177) & 0xFFFFFFFF
    n = (n ^ n >> 13) * 1103515245 & 0xFFFFFFFF
    return (n ^ n >> 16) & 255


# ---- the grain: how much darker (-1, -2) or lighter (1) a pixel is ----

def _scales(x, y):
    y %= 16
    x = (x + (8 if y > 7 else 0)) % 16
    y %= 8
    edge = 5 + (x in (6, 7, 8, 9)) - (x in (0, 15)) * 2 - (x in (1, 14))
    return -1 if y == edge or x == 15 and y < 4 else 1 if y == 0 and 3 < x < 11 else 0


def _bricks(x, y):
    row = y // 8 % 2
    x = (x + row * 8) % 16
    y %= 8
    return -1 if y == 7 or x == 15 else 1 if y == 0 and x < 14 else 0


def _planks(x, y):
    n = x // 8 % 4
    x %= 8
    joint = (y + (0, 13, 22, 7)[n]) % 32
    return -1 if x == 7 or joint == 0 else 1 if x == 0 or joint == 1 else -1 if x == (3, 5, 2, 4)[n] and joint % 16 < 7 else 0


def _boards(x, y):
    return _planks(y, x)


def _chips(x, y):
    n = noise(x % 32 // 2, y % 32 // 2, 5)
    return -1 if n < 26 else 1 if n > 236 else 0


def _weave(x, y):
    a, b = x // 8 % 2, y // 8 % 2
    p, q = (x % 8, y % 8) if a ^ b else (y % 8, x % 8)
    return -1 if p == 7 or q in (0, 7) else 1 if q in (2, 3) and p < 6 else 0


def _rivets(x, y):
    x %= 32
    y %= 32
    if x == 31 or y == 31:
        return -1
    if x == 0 or y == 0:
        return 1
    a, b = min(x, 30 - x + 1), min(y, 30 - y + 1)
    return 1 if (a, b) in ((4, 4), (4, 5), (5, 4)) else -1 if (a, b) in ((5, 6), (6, 5), (6, 6)) else 0


def _chequer(x, y):
    return -1 if (x // 8 + y // 8) % 2 else 0


def _facets(x, y):
    row = y // 16 % 2
    x = (x + row * 8) % 16
    y %= 16
    d = abs(x - 7.5) + abs(y - 7.5)
    return -1 if 6.5 < d < 8 else (1 if x + y < 13 and d < 6 else -1 if d < 6 and x + y > 19 else 0)


def _cobbles(x, y):
    x %= 32
    y %= 32
    best = sorted((math.hypot((x - a + 16) % 32 - 16, (y - b + 16) % 32 - 16) - r, a, b) for a, b, r in
                  ((4, 5, 1), (15, 3, 2), (26, 7, 1), (9, 15, 2), (21, 16, 1), (31, 19, 1), (4, 26, 1), (15, 27, 1), (24, 27, 0)))
    if best[1][0] - best[0][0] < 1.6:
        return -1
    a, b = best[0][1:]
    d = (x - a + 16) % 32 - 16 + (y - b + 16) % 32 - 16
    return 1 if d < -4 else 0


def _ribs(x, y):
    return (1, 0, 0, 0, -1, -1, 0, 0)[x % 8]


def _smooth(x, y):
    return -1 if x % 16 == 5 and y % 16 == 3 or x % 16 == 12 and y % 16 == 10 else 0


def _tiles(x, y):
    x %= 16
    y %= 16
    return -1 if x == 15 or y == 15 else 1 if x == 0 or y == 0 else 0


def _leaves(x, y):
    row = y // 8 % 2
    x = (x + row * 8) % 16
    y %= 8
    d = abs(x - 7.5)
    return -1 if abs(d - (7 - y)) < 1 else 1 if d < 1 and y > 1 else 0


GRAINS = {"Scales": _scales, "Bricks": _bricks, "Planks": _planks, "Boards": _boards, "Stone chips": _chips, "Weave": _weave, "Riveted plates": _rivets,
          "Chequers": _chequer, "Facets": _facets, "Cobbles": _cobbles, "Ribs": _ribs, "Smooth": _smooth, "Square tiles": _tiles, "Leaves": _leaves}


# ---- the carved shapes: a height map, lit from the upper left ----

class Field:
    """tone[y][x] is the light on a pixel before the grain: 2-6, or 7-9 for the second colour."""

    def __init__(self, tone=4):
        self.t = [[tone] * SIZE for _ in range(SIZE)]
        self.plain = set()                       # pixels without grain

    def dot(self, x, y, v, plain=False):
        x, y = int(x) % SIZE, int(y) % SIZE
        self.t[y][x] = v
        (self.plain.add if plain else self.plain.discard)((x, y))

    def poly(self, points, face=4, light=6, dark=2, wide=6, sunk=False, line=True):
        """A block that stands out (or a hole, sunk) with slanting sides."""
        xs, ys = [p[0] for p in points], [p[1] for p in points]
        n = len(points)
        area = sum(points[i][0] * points[(i + 1) % n][1] - points[(i + 1) % n][0] * points[i][1] for i in range(n))
        sides = []
        for i in range(n):
            (a, b), (c, d) = points[i], points[(i + 1) % n]
            q = math.hypot(c - a, d - b)
            nx, ny = (d - b) / q, (a - c) / q     # points out
            if area < 0:
                nx, ny = -nx, -ny
            sides.append((a, b, c, d, nx, ny))
        for y in range(math.floor(min(ys)), math.ceil(max(ys))):
            for x in range(math.floor(min(xs)), math.ceil(max(xs))):
                px, py, inside = x + .5, y + .5, False
                for a, b, c, d, _, _ in sides:
                    if (b > py) != (d > py) and px < (c - a) * (py - b) / (d - b) + a:
                        inside = not inside
                if not inside:
                    continue
                best, side = 99, None
                for a, b, c, d, nx, ny in sides:
                    q = max(0, min(1, ((px - a) * (c - a) + (py - b) * (d - b)) / ((c - a) ** 2 + (d - b) ** 2)))
                    e = math.hypot(px - a - q * (c - a), py - b - q * (d - b))
                    if e < best - .01:
                        best, side = e, (nx, ny)
                if best >= wide:
                    self.dot(x, y, face)
                    continue
                s = -(side[0] * .8 + side[1] * .6) * (-1 if sunk else 1)
                v = light if s > .45 else dark if s < -.45 else min(6, face + 1) if s > 0 else max(1, face - 1)
                if line and best < 1 and s < .2:
                    v = 1
                self.dot(x, y, v, best < 1)

    def rect(self, x, y, w, h, cut=0, **k):
        c = cut
        self.poly([(x + c, y), (x + w - c, y), (x + w, y + c), (x + w, y + h - c), (x + w - c, y + h), (x + c, y + h), (x, y + h - c), (x, y + c)] if c
                  else [(x, y), (x + w, y), (x + w, y + h), (x, y + h)], **k)

    def disc(self, cx, cy, r, face=4, light=6, dark=2, wide=6, sunk=False):
        for y in range(cy - r, cy + r + 1):
            for x in range(cx - r, cx + r + 1):
                d = math.hypot(x - cx, y - cy)
                if d > r:
                    continue
                if d < r - wide:
                    self.dot(x, y, face)
                    continue
                s = -((x - cx) * .7 + (y - cy) * .7) / (d or 1) * (-1 if sunk else 1)
                self.dot(x, y, light if s > .4 else dark if s < -.4 else min(6, face + 1) if s > 0 else max(1, face - 1))


def cliffs():
    f = Field(3)
    f.poly([(6, 10), (22, 0), (32, 8), (30, 40), (36, 56), (36, 122), (4, 126), (4, 60), (10, 44)], face=5, wide=5)
    f.poly([(42, 30), (56, 22), (62, 30), (62, 62), (56, 72), (56, 126), (40, 126), (40, 60)], face=4, wide=5)
    f.poly([(62, 78), (74, 66), (92, 68), (92, 128), (64, 128)], face=5, wide=6)
    f.poly([(68, 6), (90, 0), (96, 10), (96, 50), (88, 60), (70, 58), (66, 40)], face=4, wide=5)
    f.poly([(100, 24), (116, 14), (126, 24), (124, 58), (130, 72), (130, 124), (100, 126), (98, 80), (104, 60)], face=5, wide=6)
    f.poly([(106, 84), (120, 80), (120, 112), (106, 116)], face=2, light=5, dark=2, wide=3, sunk=True)
    return f


def ledges():
    f = Field(3)
    f.rect(0, 2, 84, 24, 6, face=5)
    f.rect(92, 6, 32, 42, 6, face=4)
    f.poly([(6, 32), (52, 32), (66, 46), (84, 46), (84, 62), (18, 62), (6, 50)], face=4, wide=5)
    f.poly([(24, 72), (40, 60 + 8), (100, 68), (116, 84), (100, 100), (40, 100)], face=5, wide=6)
    f.poly([(44, 78), (92, 78), (100, 85), (92, 92), (44, 92), (36, 85)], face=2, light=5, dark=2, wide=3, sunk=True)
    f.rect(-20, 106, 60, 18, 5, face=4, wide=5)
    f.rect(46, 106, 56, 18, 5, face=5, wide=5)
    f.rect(94, 54, 34, 10, 2, face=5, wide=3)
    return f


def halls():
    f = Field(4)
    f.rect(2, 2, 60, 76, 0, face=4, wide=4)
    f.rect(12, 12, 40, 56, 0, face=2, light=5, dark=1, wide=4, sunk=True)
    f.rect(20, 24, 8, 36, 0, face=5, wide=2)
    f.rect(36, 24, 8, 36, 0, face=5, wide=2)
    f.rect(66, 2, 60, 28, 0, face=5, wide=5)
    f.rect(66, 34, 28, 44, 0, face=4, wide=5)
    f.rect(98, 34, 28, 60, 0, face=5, wide=5)
    f.rect(105, 44, 14, 14, 0, face=8, light=9, dark=7, wide=2, sunk=True)
    f.rect(105, 66, 14, 14, 0, face=8, light=9, dark=7, wide=2, sunk=True)
    f.rect(2, 82, 92, 12, 0, face=5, wide=3)
    f.rect(2, 98, 40, 28, 0, face=5, wide=5)
    f.rect(46, 98, 80, 28, 6, face=4, wide=5)
    f.rect(58, 107, 56, 10, 0, face=2, light=5, dark=1, wide=2, sunk=True)
    return f


def crystals():
    f = Field(2)
    def gem(cx, cy, a, b, tone):
        for y in range(cy - b, cy + b):
            for x in range(cx - a, cx + a):
                u, v = (x + .5 - cx) / a, (y + .5 - cy) / b
                q = max(abs(u) * .62 + abs(v), abs(u) * 1.0)
                if q > 1:
                    continue
                if q > .93:
                    f.dot(x, y, 1, True)
                elif v < -.38 + .25 * abs(u):
                    f.dot(x, y, 6 if u < .15 else 5)
                elif abs(u) < .34 and v < .45:
                    f.dot(x, y, tone + 1 if u < 0 else tone)
                else:
                    f.dot(x, y, tone if u < 0 and v < .3 else tone - 1 if v < .5 or u < 0 else 2)
    for cx, cy, a, b, t in ((32, 28, 32, 34, 4), (96, 34, 32, 32, 4), (64, 84, 33, 36, 4), (0, 90, 32, 35, 4), (64, 4, 14, 18, 3), (0, 48, 13, 16, 3), (32, 66, 12, 14, 3), (98, 72, 12, 15, 3)):
        gem(cx, cy, a, b, t)
    return f


def blocks():
    f = Field(3)
    for x, y, w, h, t, c in ((0, 0, 56, 40, 5, 0), (56, 0, 40, 24, 4, 0), (96, 0, 32, 56, 4, 0), (56, 24, 40, 48, 5, 0), (0, 40, 24, 56, 4, 0), (24, 40, 32, 32, 4, 0),
                             (96, 56, 32, 24, 5, 0), (24, 72, 56, 56, 5, 0), (80, 72, 16, 24, 4, 0), (80, 96, 48, 32, 4, 0), (96, 80, 32, 16, 5, 0), (0, 96, 24, 32, 5, 0)):
        f.rect(x, y, w, h, c, face=t, wide=4)
        if w > 36 and h > 36:
            f.rect(x + 10, y + 10, w - 20, h - 20, 0, face=t - 1, wide=3, sunk=True)
            f.rect(x + 16, y + 16, w - 32, h - 32, 0, face=t, wide=3)
    return f


def arches():
    f = Field(4)
    for cx, top, w, tone in ((32, 6, 24, 2), (96, 38, 24, 2)):
        for y in range(top, top + 84):
            for x in range(cx - w - 8, cx + w + 8):
                d = math.hypot(x + .5 - cx, min(0, y - top - w - 8))
                if d < w:
                    f.dot(x, y, 1 if d > w - 2 else tone if x - cx < w * .4 else 2)
                elif d < w + 8:
                    f.dot(x, y, 1 if d < w + 1 or d > w + 7 else 6 if x < cx or y < top + 6 else 5 if d < w + 4 else 3)
        f.rect(cx - 5, top + 34, 10, 50, 0, face=5, wide=3)
        f.rect(cx - 9, top + 28, 18, 7, 0, face=5, wide=2)
        f.rect(cx - 34, top + 82, 68, 12, 0, face=5, wide=4)
    f.disc(96, 14, 11, face=8, light=9, dark=7, wide=3)
    f.disc(32, 112, 10, face=8, light=9, dark=7, wide=3)
    return f


def wheels():
    f = Field(3)
    for x, y in ((0, 0), (64, 64)):
        f.rect(x + 1, y + 1, 62, 62, 8, face=4, wide=4)
        f.disc(x + 32, y + 32, 25, face=3, wide=4, sunk=True)
        f.disc(x + 32, y + 32, 18, face=5, wide=6)
        f.disc(x + 32, y + 32, 7, face=8, light=7, dark=9, wide=2, sunk=True)
    for x, y in ((64, 0), (0, 64)):
        f.rect(x + 1, y + 1, 62, 18, 4, face=5, wide=4)
        f.rect(x + 1, y + 22, 29, 40, 4, face=4, wide=4)
        f.rect(x + 33, y + 22, 30, 40, 4, face=5, wide=4)
        f.rect(x + 40, y + 30, 16, 24, 0, face=2, light=5, dark=1, wide=3, sunk=True)
    return f


def dunes():
    f = Field(4)
    for y in range(SIZE):
        for x in range(SIZE):
            u = x * math.tau / SIZE
            v = (y + 10 * math.sin(u) + 5 * math.sin(2 * u + 1)) % 64
            w = (y + 7 * math.sin(u + 2) + 4 * math.sin(3 * u)) % 128
            t = 6 if v < 5 else 5 if v < 18 else 4 if v < 36 else 3 if v < 52 else 2 if v < 62 else 1
            if 40 < w < 50:
                t = 9 if w < 42 else 8 if w < 47 else 7
            f.dot(x, y, t, t == 1)
    return f


def pipes():
    f = Field(2)
    def tube(x, y, w, h, down):
        for j in range(h):
            for i in range(w):
                p, n = (i, w) if down else (j, h)
                q = p / n
                f.dot(x + i, y + j, 1 if p in (0, n - 1) else 5 if q < .16 else 6 if q < .36 else 5 if q < .55 else 4 if q < .7 else 3 if q < .85 else 2)
    for x, w in ((6, 26), (40, 14), (74, 32)):
        tube(x, 0, w, 128, True)
    tube(0, 20, 128, 20, False)
    tube(0, 84, 128, 28, False)
    for x, w, y, h in ((6, 26, 20, 20), (40, 14, 84, 28), (74, 32, 20, 20), (74, 32, 84, 28)):
        f.rect(x - 4, y - 5, w + 8, h + 10, 3, face=4, wide=4)
        f.disc(x + w // 2, y + h // 2, min(w, h) // 2 - 1, face=8, light=9, dark=7, wide=3)
    return f


def boulders():
    f = Field(2)
    for cx, cy, a, b, t in ((30, 26, 33, 27, 5), (92, 20, 32, 24, 4), (60, 62, 30, 25, 4), (118, 62, 32, 24, 5), (28, 98, 32, 24, 4), (90, 100, 32, 27, 5), (0, 62, 9, 9, 3), (60, 118, 9, 8, 3), (62, 26, 6, 7, 3)):
        for y in range(cy - b, cy + b + 1):
            for x in range(cx - a, cx + a + 1):
                u, v = (x - cx) / a, (y - cy) / b
                q = abs(u) ** 2.6 + abs(v) ** 2.6
                if q <= 1:
                    s = u * .7 + v
                    f.dot(x, y, 1 if q > .9 else 6 if s < -.55 else t if s < .35 else t - 1 if s < .75 else 2, q > .9)
    return f


def steps():
    f = Field(3)
    for n in range(4):
        for k in range(4):
            x, y = n * 32 + k * 0, (n * 32 + k * 64) % 128
            if k < 2:
                f.rect(x, y, 32, 40, 0, face=5 if (n + k) % 2 else 4, wide=5)
                f.rect(x + 9, y + 14, 14, 16, 0, face=8, light=9, dark=7, wide=3, sunk=True)
                f.rect(x, y + 40, 32, 24, 0, face=4 if (n + k) % 2 else 3, wide=4)
    return f


def plain():
    f = Field(4)
    for y in range(SIZE):
        for x in range(SIZE):
            if math.sin(x * math.tau / 128) + math.sin((y + x) * math.tau / 64) * .7 > .75:
                f.dot(x, y, 5)
    return f


def studs():
    """Big pyramids, set in frames of different sizes."""
    f = Field(3)
    for y in range(4):
        for x in range(4):
            if (x > 1) == (y > 1):
                f.rect(x * 32 + 1, y * 32 + 1, 31, 31, 0, face=6, light=5, dark=2, wide=15)
    for x, y in ((64, 0), (0, 64)):
        f.rect(x + 1, y + 1, 62, 62, 0, face=4, wide=5)
        f.rect(x + 11, y + 11, 42, 42, 0, face=2, light=5, dark=1, wide=5, sunk=True)
        for i in (0, 1):
            for j in (0, 1):
                f.rect(x + 17 + i * 16, y + 17 + j * 16, 15, 15, 0, face=9, light=8, dark=7, wide=7)
    return f


def drums():
    """Great standing cylinders, held by bands."""
    f = Field(2)
    for x, w, bands in ((0, 40, (0, 72)), (44, 40, (36, 100)), (88, 36, (10, 82))):
        for i in range(w):
            u = (i + .5) / w
            v = (1 if u < .04 or u > .95 else 3 if u < .1 else 4 if u < .18 else 5 if u < .26 else 6 if u < .42 else 5 if u < .54 else 4 if u < .68 else 3 if u < .82 else 2)
            for y in range(SIZE):
                f.dot(x + i, y, v)
            for b in bands:
                for y in range(16):
                    q = 7 if u < .06 or u > .86 else 9 if .2 < u < .45 else 8
                    f.dot(x + i, b + y, 1 if y in (0, 15) else q if y not in (13, 14) else 7, y in (0, 15))
    return f


def panels():
    """The side of a machine: hatches, slits and rows of lamps."""
    f = Field(4)
    f.rect(2, 2, 76, 44, 4, face=4, wide=4)
    f.rect(9, 10, 62, 28, 0, face=2, light=5, dark=1, wide=3, sunk=True)
    for i in range(4):
        f.rect(14 + i * 14, 14, 10, 20, 2, face=8, light=9, dark=7, wide=2)
    f.rect(82, 2, 44, 80, 4, face=5, wide=4)
    for i in range(6):
        f.rect(90, 12 + i * 10, 28, 6, 0, face=1, light=4, dark=1, wide=2, sunk=True, line=False)
    f.rect(2, 50, 36, 32, 4, face=5, wide=4)
    f.disc(20, 66, 10, face=9, light=9, dark=7, wide=4)
    f.rect(42, 50, 36, 32, 0, face=3, wide=3)
    for i in range(3):
        f.rect(47, 55 + i * 8, 26, 5, 0, face=5, light=6, dark=2, wide=2)
    f.rect(2, 86, 124, 14, 0, face=3, wide=3)
    for i in range(8):
        f.disc(12 + i * 15, 93, 4, face=9, light=9, dark=7, wide=2)
    f.rect(2, 104, 60, 22, 4, face=4, wide=4)
    f.rect(66, 104, 60, 22, 4, face=5, wide=4)
    f.rect(76, 111, 40, 8, 0, face=2, light=5, dark=1, wide=2, sunk=True)
    return f


def bulges():
    """Soft rock that swells out, lit from above."""
    f = Field(2)
    for cx, cy, a, b in ((24, 18, 34, 24), (84, 8, 32, 22), (116, 44, 30, 26), (56, 46, 32, 24), (6, 66, 28, 26), (88, 82, 34, 26), (40, 88, 30, 24), (118, 112, 30, 22), (68, 118, 30, 18), (14, 110, 24, 20)):
        for y in range(-b, b + 1):
            for x in range(-a, a + 1):
                d = math.hypot(x / a, y / b)
                if d >= 1:
                    continue
                s = -(x / a * .5 + y / b * .85) + (1 - d) * .35 + ((x + y) % 2) * .06
                f.dot(cx + x, cy + y, 1 if d > .955 and s < .5 else 6 if s > .62 else 5 if s > .28 else 4 if s > -.05 else 3 if s > -.42 else 2)
    return f


def chevrons():
    """Broad bands that turn, one inside the other."""
    f = Field(3)
    for y in range(SIZE):
        for x in range(SIZE):
            q = (y + abs(x % 128 - 64)) % 64
            v = 1 if q in (0, 39) else 6 if q < 4 else 5 if q < 10 else 4 if q < 28 else 3 if q < 34 else 2 if q < 39 else 7 if q < 43 else 9 if q < 47 else 8 if q < 57 else 7 if q < 61 else 1
            f.dot(x, y, v, v == 1)
    for y in (0, 64):
        f.rect(56, y + 18, 16, 16, 3, face=9, light=9, dark=7, wide=4)
    return f


def girders():
    """An open frame of steel in front of the dark."""
    f = Field(1)
    for y in range(SIZE):
        for x in range(SIZE):
            if (x + y) % 4 == 0 or (x - y) % 4 == 0:
                f.dot(x, y, 2)
    for k in (0, 64):
        for d, tones in ((1, (6, 5, 4, 4, 3, 1)), (-1, (5, 4, 3, 3, 2, 1))):
            for i in range(64):
                for t, v in enumerate(tones):
                    f.dot(k + 6 + i, k // 1 * 0 + (i * d + t * 1) % 64 + 6, v, v == 1)
                    f.dot(k + 6 + i, (i * d + t) % 64 + 70, v, v == 1)
    for k in (0, 64):
        f.rect(k, 0, 14, 128, 0, face=5, wide=4)
        f.rect(0, k, 128, 14, 0, face=4, wide=4)
        for j in (0, 64):
            f.rect(k - 3, j - 3, 20, 20, 3, face=8, light=9, dark=7, wide=4)
    return f


class Twice(Field):
    """The right half is the left half again, 64 pixels lower: it looks just as big and takes half the room in video memory."""

    def dot(self, x, y, v, plain=False):
        super().dot(x, y, v, plain)
        super().dot(x + 64, y + 64, v, plain)


def crags():
    f = Twice(3)
    f.poly([(5, 12), (20, 0), (31, 7), (30, 42), (37, 58), (36, 116), (24, 124), (6, 120), (3, 62), (10, 46)], face=5, wide=6)
    f.poly([(40, 26), (52, 18), (62, 27), (61, 56), (54, 68), (44, 66), (38, 50)], face=4, wide=5)
    f.poly([(44, 76), (57, 74), (66, 88), (64, 124), (52, 136), (42, 126), (41, 90)], face=5, wide=5)
    f.poly([(14, 72), (26, 68), (27, 98), (15, 102)], face=2, light=5, dark=2, wide=3, sunk=True)
    f.poly([(47, 34), (54, 32), (55, 44), (48, 48)], face=8, light=9, dark=7, wide=2, sunk=True)
    return f


def _ball(f, cx, cy, a, b, t, p=2.6):
    for y in range(cy - b, cy + b + 1):
        for x in range(cx - a, cx + a + 1):
            u, v = (x - cx) / a, (y - cy) / b
            q = abs(u) ** p + abs(v) ** p
            if q <= 1:
                s = u * .7 + v
                f.dot(x, y, 1 if q > .9 else 6 if s < -.55 else t if s < .35 else t - 1 if s < .75 else 2, q > .9)


def rubble():
    f = Twice(2)
    for q in ((28, 26, 33, 27, 5), (58, 58, 17, 14, 4), (30, 88, 30, 25, 4), (4, 60, 12, 11, 3), (60, 112, 12, 11, 3), (62, 88, 6, 6, 3)):
        _ball(f, *q)
    return f


def gems():
    f = Twice(2)
    def gem(cx, cy, a, b, tone, base=0):
        for y in range(cy - b, cy + b):
            for x in range(cx - a, cx + a):
                u, v = (x + .5 - cx) / a, (y + .5 - cy) / b
                q = max(abs(u) * .62 + abs(v), abs(u))
                if q > 1:
                    continue
                n = (6 if u < .15 else 5) if v < -.38 + .25 * abs(u) else (tone + 1 if u < 0 else tone) if abs(u) < .34 and v < .45 else tone if u < 0 and v < .3 else tone - 1 if v < .5 or u < 0 else 2
                f.dot(x, y, 1 if q > .93 else min(9, n + 3) if base else n, q > .93)
    for g in ((32, 28, 32, 35, 4), (32, 92, 30, 32, 4), (0, 60, 13, 16, 3), (0, 122, 12, 15, 3), (62, 92, 9, 12, 4, 1)):
        gem(*g)
    return f


def consoles():
    f = Twice(4)
    f.rect(2, 2, 60, 60, 6, face=4, wide=5)
    f.rect(12, 12, 40, 40, 0, face=2, light=5, dark=1, wide=3, sunk=True)
    for i in range(3):
        f.rect(17 + i * 11, 18, 8, 28, 2, face=8, light=9, dark=7, wide=2)
    f.rect(2, 66, 60, 28, 0, face=5, wide=5)
    for i in range(4):
        f.disc(12 + i * 13, 80, 5, face=8, light=9, dark=7, wide=2)
    f.rect(2, 98, 60, 28, 6, face=3, wide=4)
    f.rect(12, 106, 40, 4, 0, face=1, light=4, dark=1, wide=1, sunk=True, line=False)
    f.rect(12, 115, 40, 4, 0, face=1, light=4, dark=1, wide=1, sunk=True, line=False)
    return f


RELIEFS = {"Cliffs": cliffs, "Ledges": ledges, "Halls": halls, "Crystals": crystals, "Blocks": blocks, "Arches": arches, "Wheels": wheels,
           "Dunes": dunes, "Pipes": pipes, "Boulders": boulders, "Steps": steps, "Studs": studs, "Drums": drums,
           "Panels": panels, "Bulges": bulges, "Chevrons": chevrons, "Girders": girders,
           "Crags": crags, "Rubble": rubble, "Gems": gems, "Consoles": consoles, "Plain": plain}
_fields, _walls = {}, {}


class Painted:
    """A wall that was drawn whole, with its own fine lines: walls.json.gz holds the digits."""
    def __init__(self, digits):
        self.t = [[int(c) for c in digits[y * SIZE:(y + 1) * SIZE]] for y in range(SIZE)]
        self.plain = ()


with gzip.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "walls.json.gz"), "rt", encoding="utf-8") as _f:
    PAINTED = json.load(_f)
RELIEFS.update({k: (lambda v=v: Painted(v)) for k, v in PAINTED.items()})


def wall(grain, relief):
    """The wall as one string of digits, row by row. grain: a name, or "@" and 16 x 16 digits that somebody drew."""
    key = grain, relief
    if key in _walls:
        return _walls[key]
    if grain == "Smooth" and relief in PAINTED:
        return PAINTED[relief]
    if relief not in _fields:
        _fields[relief] = RELIEFS[relief]()
    f, out = _fields[relief], []
    own = [int(c) for c in grain[1:]] if grain[0] == "@" else None
    if not own:
        g = [[GRAINS[grain](x, y) for x in range(32)] for y in range(32)]
    for y in range(SIZE):
        for x in range(SIZE):
            t = f.t[y][x]
            if own:
                c = own[y % 16 * 16 + x % 16]
                t = c if c > 6 or c < 2 or relief == "Plain" else max(1, min(6, c + t - 4)) if t < 7 else t
            elif t > 1 and (x, y) not in f.plain:
                d = g[y % 32][x % 32]
                t = max(7, min(9, t + min(0, d))) if t > 6 else max(1 if d < 0 else 2, min(6, t + (d if d < 0 or t < 5 else 0)))
            out.append(str(t))
    if isinstance(f, Twice):                     # the grain has to follow, or nothing is saved
        half = SIZE // 2
        for y in range(SIZE):
            for x in range(half):
                out[(y + half) % SIZE * SIZE + x + half] = out[y * SIZE + x]
    if len(_walls) > 60:
        _walls.clear()
    _walls[key] = "".join(out)
    return _walls[key]
