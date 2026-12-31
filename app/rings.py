"""The rings of loops, redrawn small from pictures by Ebbur69: temple, stone gate, bronze, roller coaster, girder and copper tower.

Every ring is a straight strip that speedshapes.py bends: 128 pixels long, the outside up. The strip knows roles and no colours:
1 outline, 2-6 the ground from dark to light, 7-10 what grows on it, 11-12 bright, 13-14 metal, 15 white. So a ring fits every look."""
import functools

NAMES = ("Temple", "Stone gate", "Bronze", "Roller coaster", "Girders", "Copper tower")
LONG, RING, GROWS = 128, 34, 6                                # length, thickness, and room above it for leaves
H = RING + GROWS


class Strip:
    def __init__(self):
        self.g = [[0] * LONG for _ in range(H)]

    def dot(self, x, y, v):
        if 0 <= y < H:
            self.g[y][int(x) % LONG] = v

    def box(self, x, y, w, h, v):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.dot(i, j, v)

    def bars(self, y, tones, x=0, w=LONG):
        """Rows from the top down, each in one colour."""
        for j, v in enumerate(tones):
            self.box(x, y + j, w, 1, v)

    def line(self, x, y, x2, y2, v, wide=1):
        n = max(abs(x2 - x), abs(y2 - y), 1)
        for k in range(n + 1):
            for t in range(wide):
                self.dot(round(x + (x2 - x) * k / n) + t, round(y + (y2 - y) * k / n), v)

    def art(self, x, y, rows, key):
        """A small picture: one letter for every pixel, a point is a hole."""
        for j, r in enumerate(rows):
            for i, c in enumerate(r):
                if c != ".":
                    self.dot(x + i, y + j, key[c])

    def plate(self, x, y, w, h, tones, bolts=()):
        """A plate with an outline, light at the top and at the left. tones: dark, middle, light."""
        a, b, c = tones
        self.box(x, y, w, h, 1)
        self.box(x + 1, y + 1, w - 2, h - 2, b)
        self.box(x + 1, y + 1, w - 2, 1, c)
        self.box(x + 1, y + 1, 1, h - 2, c)
        self.box(x + w - 2, y + 2, 1, h - 3, a)
        self.box(x + 2, y + h - 2, w - 3, 1, a)
        for i, j in bolts:
            self.box(x + i, y + j, 2, 2, 1)
            self.dot(x + i, y + j, 15)


GOLD, METAL, STONE = (3, 5, 6), (2, 13, 14), (3, 4, 5)
SPIRAL = ("aaaaaaa.", "a.....a.", "a.aaa.a.", "a.a.a.a.", "a.a...a.", "a.aaaaa.", "a.......")
MAZE = ("aaaaaaaaaaa", "a.........a", "a.aaaaaaa.a", "a.a.....a.a", "a.a.aaa.a.a", "a.a.a...a.a", "a.a.aaaaa.a", "a.a.......a")
SUN = ("..aaa..", ".a...a.", "a..a..a", "a.aaa.a", "a..a..a", ".a...a.", "..aaa..")
GEAR = ("....cc....", ".cc.bb.ca.", ".cbbbbbba.", "..bb11bb..", "cbb1221bba", "cbb1221bba", "..bb11bb..", ".cbbbbbba.", ".ba.bb.aa.", "....aa....")


def cross(s, x, y, w, h, light, dark):
    """A crossed pair of beams."""
    for a, b in ((x, x + w - 2), (x + w - 2, x)):
        s.line(a, y + 1, b, y + h, dark, 3)
    for a, b in ((x, x + w - 2), (x + w - 2, x)):
        s.line(a, y, b, y + h - 1, light, 2)


def arrow(s, x, y, v, edge):
    for k in range(9):
        s.box(x + min(k, 8 - k), y + k, 5, 1, edge)
        s.box(x + min(k, 8 - k), y + k, 3, 1, v)


def temple(s):
    s.bars(6, (1, 6, 5, 5, 4, 3, 1))
    for x in range(0, LONG, 8):
        s.dot(x + 3, 9, 3), s.dot(x + 4, 9, 3), s.dot(x + 3, 8, 6)
    s.box(0, 13, LONG, 14, 4)
    s.bars(13, (3, 5))
    for y, at in ((20, 0), (26, 0)):
        s.box(0, y, LONG, 1, 3)
    for row, y, h in ((0, 14, 6), (1, 21, 5)):
        for x in range(row * 7, LONG, 14):
            s.box(x, y, 1, h, 3)
            s.box(x + 1, y, 1, h, 5)
        s.box(0, y, LONG, 1, 5)
    for x, art in ((27, SPIRAL), (91, SUN)):
        s.box(x - 3, 14, 14, 12, 3)
        s.box(x - 2, 15, 13, 11, 5)
        s.art(x, 17, art, {"a": 2})
    s.bars(27, (1, 6, 5, 2, 2, 2, 2, 5, 6, 4, 3, 2, 1))
    for x in range(LONG):
        k = abs(x % 8 - 4)
        s.dot(x, 30 + min(3, k), 6)
    for x in (0, 64):
        s.box(x - 4, 13, 8, 14, 3), s.box(x - 5, 13, 1, 14, 1), s.box(x + 4, 13, 1, 14, 1), s.box(x - 3, 13, 2, 14, 4)
        s.plate(x - 6, 6, 12, 8, METAL, ((3, 3), (7, 3)))
        s.plate(x - 6, 26, 12, 13, METAL, ((3, 3), (7, 3), (3, 8), (7, 8)))


def gate(s):
    s.bars(6, (1, 6, 6, 5, 5, 5, 4, 3, 1))
    for x in range(6, LONG, 11):
        s.box(x, 7, 1, 7, 3)
        s.dot(x + 1, 7, 5)
    s.bars(15, (2, 3, 4, 4, 4, 4, 4, 3, 1))
    for x in (18, 28, 82, 92):
        s.art(x, 16, SPIRAL, {"a": 2})
    s.bars(18, (14, 15, 14, 13, 1), 40, 14)
    s.bars(18, (14, 15, 14, 13, 1), 104, 14)
    for x in (43, 49, 107, 113):
        s.box(x, 17, 2, 7, 13)
    s.bars(24, (15, 14, 14, 13, 1))
    for x in range(4, LONG, 8):
        s.dot(x, 26, 1), s.dot(x, 25, 15)
    s.bars(29, (2, 3, 3, 3, 3, 3, 3, 3, 2, 4, 1))
    for x in (16, 23, 30, 80, 87, 94, 41, 48, 105, 112):
        for k in range(7):
            s.box(x + min(k, 6 - k), 30 + k, 3, 1, 6 if k < 4 else 5)
    for x in (0, 64):
        s.plate(x - 7, 14, 14, 11, METAL)
        cross(s, x - 5, 16, 10, 7, 14, 1)
        s.plate(x - 9, 5, 18, 11, GOLD, ((2, 2), (14, 2), (2, 7), (14, 7)))
        s.box(x - 3, 7, 6, 6, 1), s.box(x - 2, 8, 4, 4, 4), s.box(x - 2, 8, 2, 2, 6)
        s.plate(x - 8, 24, 16, 15, METAL)
        s.box(x - 5, 28, 10, 8, 1)
        for k in range(4):
            s.box(x - 4 + k, 29 + k, 8 - 2 * k, 1, 6 if k < 2 else 5)


def bronze(s):
    s.bars(6, (1, 6, 6, 5, 5, 4, 3, 1))
    for x in range(5, LONG, 9):
        s.box(x, 8, 1, 5, 3)
    s.box(0, 14, LONG, 18, 3)
    s.bars(14, (2, 2))
    for x in (9, 25, 41, 73, 89, 105):
        s.box(x, 16, 14, 14, 4), s.box(x, 16, 14, 1, 5), s.box(x, 16, 1, 14, 5), s.box(x + 13, 16, 1, 14, 2), s.box(x, 29, 14, 1, 2)
        s.art(x + 2, 19, MAZE, {"a": 2})
    for x in (23, 39, 87, 103):
        s.bars(14, (14,) * 18, x, 1), s.bars(14, (13,) * 18, x + 1, 1)
    s.bars(32, (1, 6, 5, 5, 4, 3, 2, 1))
    for x in range(4, LONG, 8):
        s.dot(x, 34, 1), s.dot(x, 33, 15)
    for x in (0, 64):
        s.plate(x - 7, 5, 14, 35, GOLD)
        s.box(x - 4, 7, 1, 31, 4), s.box(x + 3, 7, 1, 31, 4)
        s.box(x - 6, 13, 12, 1, 3), s.box(x - 6, 31, 12, 1, 3), s.box(x - 6, 14, 12, 1, 6), s.box(x - 6, 32, 12, 1, 6)
        s.box(x - 3, 19, 6, 7, 1), s.box(x - 2, 20, 4, 5, 14), s.box(x - 2, 20, 2, 2, 15)


def coaster(s):
    s.bars(6, (1, 5, 4, 4, 3, 4, 3, 2, 1))
    s.bars(15, (1,) * 11)
    s.box(0, 20, LONG, 2, 13)
    s.art(16, 16, GEAR, {"1": 1, "2": 2, "a": 13, "b": 14, "c": 15})
    s.art(80, 16, GEAR, {"1": 1, "2": 2, "a": 4, "b": 5, "c": 6})
    for x in (38, 45):
        arrow(s, x, 16, 6, 4)
    cross(s, 102, 15, 18, 10, 4, 2)
    s.bars(26, (15, 14, 14, 13, 1))
    for x in range(LONG):
        s.bars(31, (4, 4, 3, 3, 2) if x % 8 < 5 else (1,) * 5, x, 1)
    s.bars(36, (5, 4, 2, 1))
    for x in (0, 32, 64, 96):
        s.box(x - 4, 9, 8, 18, 1), s.box(x - 3, 9, 6, 17, 4), s.box(x - 3, 9, 1, 17, 5), s.box(x + 2, 9, 1, 17, 3), s.box(x, 9, 1, 17, 3)
        w = 7 if x % 64 == 0 else 5
        s.plate(x - w, 5, 2 * w, 10, METAL, ((2, 4), (2 * w - 4, 4)))
        if w == 7:
            s.plate(x - w, 25, 2 * w, 7, METAL, ((3, 2), (9, 2)))


def girders(s):
    s.bars(6, (1, 6, 6, 5, 4, 4, 3, 1))
    s.bars(14, (1,) * 11)
    for x in range(0, LONG, 32):
        cross(s, x + 6, 14, 20, 10, 5, 2)
    s.bars(25, (1, 6, 5, 4, 4, 3, 1))
    for x in range(4, LONG, 8):
        s.dot(x, 10, 1), s.dot(x, 28, 1), s.dot(x, 9, 15), s.dot(x, 27, 15)
    for x in range(LONG):
        s.bars(32, (1, 1, 1) if x % 8 < 5 else (3, 3, 2), x, 1)
    s.bars(35, (1, 15, 14, 13, 1))
    for x in range(0, LONG, 32):
        s.plate(x - 5, 6, 10, 27, (3, 5, 6))
        for y in (9, 18, 27):
            s.box(x - 2, y, 4, 4, 1), s.box(x - 1, y + 1, 2, 2, 14), s.dot(x - 1, y + 1, 15)


def copper(s):
    s.bars(6, (1, 6, 5, 4, 4, 4, 4, 3, 3, 1))
    for x in range(4, LONG, 8):
        s.box(x, 10, 2, 2, 2), s.dot(x, 10, 6)
    s.bars(16, (1,) * 11)
    for x in range(8, LONG, 16):
        if x % 64 != 56:
            cross(s, x + 1, 16, 14, 10, 3, 2)
            s.box(x, 16, 1, 11, 4)
    for x in (32, 96):
        s.plate(x - 5, 16, 10, 10, GOLD), s.box(x - 2, 19, 4, 4, 15), s.box(x - 1, 20, 2, 2, 2)
    s.bars(27, (13, 13, 1, 1, 1, 1, 1, 13, 14, 13, 4, 3, 1))
    for x in range(0, LONG, 8):
        s.box(x + 1, 30, 4, 3, 6), s.box(x + 1, 30, 4, 1, 5)
    for x in (0, 64):
        s.plate(x - 8, 5, 16, 35, STONE)
        s.box(x - 5, 7, 1, 31, 3), s.box(x + 4, 7, 1, 31, 3)
        s.box(x - 4, 17, 8, 9, 1), s.box(x - 3, 18, 6, 7, 5), s.box(x - 3, 18, 3, 3, 6), s.box(x + 1, 22, 2, 3, 3)
        for y in (9, 32):
            s.box(x - 1, y, 2, 2, 1), s.dot(x - 1, y, 6)


def leaves(s, x, w, hang):
    """Moss over the outside, with vines that hang down. hang: (place, length) of every vine."""
    for i in range(w):
        up = min(i, w - 1 - i)
        a = 6 - min(3, up // 2) + (i * 7 % 5 == 0) + (i % 3 == 0)
        b = 8 + min(1, up // 3) + (0, 2, 3, 1, 0, 1, 4, 2, 1, 0, 3, 5, 2)[(x + i) % 13] * min(up, 4) // 4
        for y in range(a, b + 1):
            s.dot(x + i, y, 1 if y == b else 10 if y == a and i % 3 else 9 if y < a + 3 and (i + y) % 4 else 7 if y > b - 3 else 8)
    for i, n in hang:
        for y in range(9, 9 + n):
            q = x + i + (0, 1, 1, 0, -1, -1)[y // 2 % 6]
            s.dot(q + 2, y, 1), s.dot(q - 1, y, 1)
            s.dot(q, y, 8 if y % 3 else 9), s.dot(q + 1, y, 7 if y % 4 else 9)
            if y % 4 == 1:
                s.dot(q - 1, y, 9), s.dot(q + 2, y, 8)
        s.dot(x + i, 9 + n, 1), s.dot(x + i + 1, 9 + n, 1)


DRAW = (temple, gate, bronze, coaster, girders, copper)
GROWTH = (((8, 30, ((8, 17), (15, 9), (22, 14))), (76, 20, ((9, 12),))), ((12, 36, ((10, 6), (24, 9))),), ((20, 16, ((6, 10),)),),
          ((10, 14, ((6, 8),)), (74, 18, ((5, 6), (12, 11)))), ((7, 20, ((6, 9), (14, 5))), (73, 16, ((6, 11),))), ((12, 30, ((8, 10), (18, 14))),))


@functools.lru_cache(None)
def strip(kind, green):
    """The rows of a ring from the outside in, the leaves above it included. Do not change them."""
    s = Strip()
    DRAW[kind](s)
    if green:
        for q in GROWTH[kind]:
            leaves(s, *q)
    return s.g


def post(x, y, foot):
    """A post beside a loop: 16 pixels wide, y down from the top of the drawing, foot = how far it still is to the ground."""
    if foot < 6:
        return 1 if foot in (0, 5) or x in (0, 15) else 14 if foot == 4 else 13
    if not 3 <= x <= 12:
        return 0
    if x in (3, 12):
        return 1
    if y % 32 < 8:
        return 1 if y % 32 in (0, 7) else 15 if y % 32 == 3 and x in (5, 9) else 14 if y % 32 == 1 else 13
    return (5, 4, 4, 3, 4, 3, 3, 2)[x - 4]


def beam(k):
    """A slanting beam, seen across."""
    return (1, 5, 4, 3, 2, 1)[k] if 0 <= k < 6 else 0
