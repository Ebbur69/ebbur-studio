"""Pieces for platform games: poles to climb, posts with branches, hanging pipes, towers, windows, plants...

Each is a function (x, y) -> colour, drawn with the colours of the set it is in, so a piece always matches the ground.
2-6 is the ground dark to light, 7-9 its second colour, 10-12 the edge, 1 the line, 14 the dark behind, 15 white."""
import math

STONE, SECOND, EDGE = (2, 3, 4, 5, 6), (7, 7, 8, 9, 9), (10, 10, 11, 12, 15)


def rnd(x, y, k=0):
    n = (x * 374761 + y * 668265 + k * 9176 + 1013) & 0xffffff
    n = (n ^ n >> 9) * 1274 & 0xffffff
    return (n ^ n >> 7) % 1000 / 1000


def tone(ramp, v, x=0, y=0):
    """v 0..1 to a colour, with a checked edge between two of them."""
    v = max(0, min(.999, v)) * len(ramp)
    i = int(v)
    return ramp[min(len(ramp) - 1, i + (v - i > .72 and int(x + y) % 2))]


def tube(d, r, ramp, x=0, y=0):
    """Across a round thing: d from its middle, r its radius. Light from the left, a little light back from the right."""
    u = d / r
    if abs(u) > 1:
        return None
    if abs(d) > r - 1:
        return 1
    v = .95 - abs(u + .38) * .95
    if u > .72:
        v += .22
    return tone(ramp, v, x, y)


def ball(x, y, cx, cy, r, ramp, squash=1):
    dx, dy = x + .5 - cx, (y + .5 - cy) * squash
    q = math.hypot(dx, dy)
    if q >= r:
        return None
    if q > r - 1.1:
        return 1
    v = .62 - (dx * .5 + dy * .75) / r * .55
    if q > r - 2.6 and dy > r * .3:
        v += .15
    return 15 if math.hypot(dx + r * .36, dy + r * .42) < r * .16 and r > 5 else tone(ramp, v, x, y)


def first(*v):
    return next((q for q in v if q is not None), 0)


def log(x, y, w=16, seg=24, ramp=STONE):
    """A round pillar of stacked stones."""
    k, q = y // seg, y % seg
    c = tube(x + .5 - w / 2, w / 2 - (q in (0, seg - 1)), ramp, x, y)
    if c is None:
        return 0
    return 1 if q == seg - 1 else c if c == 1 else min(ramp[-1], c + 1) if q < 2 and c != 15 else ramp[max(0, ramp.index(c) - 1)] if q > seg - 5 or rnd(x // 3, y // 2, k) > .9 else c


# ------------------------------------------------------------------ to climb and stand on
def pole(x, y):
    """Stacked segments with a ring between them."""
    q = y % 16
    ring = q < 4
    c = tube(x - 7.5, 6.5 if ring else 4.5 + (q in (4, 15)) * .6, EDGE if not ring else SECOND, x, y)
    return 0 if c is None else 1 if q in (3, 15) else c


def poletop(x, y):
    return first(ball(x, y, 8, 8, 7.5, SECOND), pole(x, y) if y > 12 else None)


def rope(x, y):
    """A root that hangs down, twisted."""
    c = 8 + 1.6 * math.sin(y * math.tau / 32)
    d = x + .5 - c
    if abs(d) > 3.5:
        return 0
    return 1 if abs(d) > 2.6 else tone(STONE, .35 + ((int(d + 8) + y // 2) % 4) * .2)


def branches(x, y):
    """A tall post, with branches to the left and right in turn. 5 x 10."""
    out = tube(x - 39.5, 7.5, STONE, x, y) if y > 4 else ball(x, y, 40, 7, 8, STONE)
    if out is not None and out != 1 and y > 6:
        q = (y + (x - 40) ** 2 // 24) % 16
        out = 1 if q == 15 else max(2, out - 1) if q > 11 else out
    for j, s in ((24, 1), (56, -1), (88, 1), (120, -1)):
        a = (x - 39.5) * s
        if 5 < a < 38:
            r = 5 - a / 11 + (1.5 if a < 9 else 0)
            d = y + .5 - j - 5
            if abs(d) < r + .6:
                return 1 if abs(d) > r - .5 else tone(STONE, .85 - (d + r) / (2 * r) * .8 - (.18 if int(a) % 11 == 0 else 0), x, y)
    return first(out)


def branchtype(i, j, px):
    return "empty" if i == 2 else "oneway" if j % 2 else "empty"


def bridge(x, y):
    """Round stones side by side on a rope. 4 x 1."""
    c = ball(x % 16, y, 8, 7.5, 7.9, EDGE)
    if c is not None:
        return 1 if (x % 16 - 8) ** 2 + (y - 9) ** 2 < 3 else c
    return 3 if 6 < y < 9 else 0


def rungs(x, y):
    """Iron rungs in a wall. 1 x 2."""
    q = y % 16
    if 3 <= x < 13 and 5 <= q < 9:
        return (9, 8, 7, 1)[q - 5]
    return 1 if x in (3, 12) and 9 <= q < 12 else 0


# ------------------------------------------------------------------ under and over the ground
def pipes(x, y):
    """Stone pipes that hang under a ledge. 6 x 3."""
    k, q = x // 12, x % 12
    end = (38, 20, 47, 27, 12, 42, 24, 34)[k]
    if y >= end or y >= end - 2 and q in (0, 11):
        return 0
    c = tube(q - 5.5, 6, STONE, x, y)
    if y >= end - 7:                             # the open end
        d = math.hypot((q - 5.5) / 5.6, (y - end + 3.6) / 3.4)
        return 1 if d < .55 else 0 if d > 1.05 and y > end - 4 else 6 if d < .85 else c
    return 1 if c is None else 1 if y < 2 else max(2, c - 2) if y < 7 and c > 1 else c


def scallops(x, y):
    """Round lumps under a ledge. 2 x 1."""
    q = x % 16
    return 0 if y > 14 else first(ball(q, y, 8, 2, 8 + (x // 16) * 2.4, STONE, .85))


def isle(x, y, w=48):
    """A small island: a cap and three stumps under it."""
    a = abs(x + .5 - w / 2) - w / 2
    if y < 5 and -a < (5 - y) * 1.1:
        return 0
    n, q = x // 16, x % 16
    end = (22, 30, 19, 26)[(n + w // 16) % 4]
    c = _isle_cap(x, y)
    if c is not None:
        return 1 if -a <= 1 else c
    t = tube(q - 7.5, 7.5, STONE, x, y)
    if t is None or y > end or y > end - 3 and q in (0, 1, 14, 15):
        return 0
    return 1 if y >= end - 1 else max(2, t - 1) if t > 1 and y > end - 5 else t


_isle = ["grass"]


def _isle_cap(x, y):
    import shapes
    c = shapes.cap(_isle[0], y, x)
    return c if c is not None and y < 24 else None


# ------------------------------------------------------------------ walls
def ring(x, y):
    """A round window right through a wall. 3 x 3, and they fit together."""
    dx, dy = x - 23.5, y - 23.5
    q = math.hypot(dx, dy)
    if q < 12:
        return 0
    if q < 20:
        if q < 13 or q >= 19:
            return 1
        a = math.degrees(math.atan2(dy, dx)) % 45
        v = .55 - (dx * .5 + dy * .8) / 20 * .55 * (1 if q > 16 else -1)
        return 1 if a < 3 else tone(EDGE, v, x, y)
    if min(x, y, 47 - x, 47 - y) < 1:
        return 1
    return 2 if 20 <= q < 22.5 and dy > 0 else 14


def lattice(x, y):
    """Crossed bars in front of the dark. 2 x 2."""
    a, b = (x + y) % 16, (x - y) % 16
    if a < 5:
        return (1, 9, 8, 7, 1)[a]
    return (1, 8, 8, 7, 1)[b] if b < 5 else 14


def holes(x, y):
    """A slab with ragged holes to see through. 5 x 6."""
    for cx, cy, rx, ry in ((26, 20, 17, 9), (54, 46, 19, 10), (24, 72, 15, 11)):
        a = math.atan2(y - cy, x - cx)
        q = math.hypot((x - cx) / rx, (y - cy) / ry) + .13 * math.sin(a * 5 + cx) + .07 * math.sin(a * 11)
        if q < 1:
            return 0
        if q < 1.12:
            return 1
        if q < 1.32:
            return 6 if y > cy + 2 else 2
    return None


def tower(x, y):
    """A round tower with a flat top, small windows and a door. 4 x 8."""
    d = x - 31.5
    if y < 14:
        r = 31.5 - (0 if y < 10 else (y - 9))
        c = tube(d, r, EDGE, x, y)
        if c is None:
            return 0
        return 1 if y in (0, 9) else 12 if y < 3 and c != 1 else c
    c = tube(d, 26.5, STONE, x, y)
    if c is None:
        return 0
    if y < 17:
        return 1 if y == 14 else 2
    u = math.asin(max(-1, min(1, d / 26.5))) / math.pi + .5
    for wx, wy in ((.32, 36), (.66, 36), (.5, 66)):
        a, b = (u - wx) * 60, y - wy
        if abs(a) < 5 and -5 - math.sqrt(max(0, 25 - a * a)) < b < 8:
            return 1 if abs(a) > 3.4 or b > 6 or b < -3 - math.sqrt(max(0, 20 - a * a)) else 14
    if y > 96:
        a, b = d, y - 112
        if abs(a) < 9 and b > -math.sqrt(81 - a * a):
            return 1 if abs(a) > 7 or b < 2 - math.sqrt(max(0, 81 - a * a)) else 14
    q, k = y % 12, y // 12
    if c > 1 and (q == 11 or int(u * 9 + (k % 2) * .5) != int((u + .017) * 9 + (k % 2) * .5)):
        return max(2, c - 2)
    return min(6, c + 1) if q == 0 and 1 < c else c


def battlement(x, y):
    """Teeth on the top of a wall. 2 x 1."""
    q = x % 16
    if not 1 <= q < 13:
        return 0 if y < 11 else 1 if y == 11 else (12, 11, 10, 1)[y - 12]
    if y < 1:
        return 1
    return 1 if q in (1, 12) and y < 11 else 12 if y < 3 or q == 2 else 10 if q > 9 or y > 12 else 11


def arch(x, y):
    """An arched window with the sky behind it. 3 x 4."""
    dx = x - 23.5
    b = math.hypot(dx, y - 23.5) if y < 24 else abs(dx)
    if y > 57:
        return 1 if y in (58, 63) or x in (0, 47) else 12 if y < 60 else 11
    if b < 14:
        return 1 if abs(dx) < 2 or 34 < y < 38 else 0
    if b < 22:
        if b < 15 or b >= 21:
            return 1
        a = math.degrees(math.atan2(23.5 - y, dx)) % 30 if y < 24 else (y - 24) % 11 * 3
        return 1 if a < 3 else 12 if dx < 0 and b > 18 or y < 8 else 10 if dx > 0 and b > 18 else 11
    return None


# ------------------------------------------------------------------ trunks
def coral(x, y):
    """A crooked trunk full of lumps, with a side branch. 4 x 8."""
    def limb(d, r, t):
        """Across a limb with a lumpy skin: d from its middle, t along it."""
        r += 1.3 * abs(math.sin(t * .38 + (d > 0) * 1.7))
        if abs(d) >= r:
            return None
        if abs(d) > r - 1.1:
            return 1
        v = .92 - abs(d / r + .36) * .85
        i, j = int((d + 40 + int(t / 7) % 2 * 4) // 8), int(t // 7)      # round knobs in the skin
        p, q = (d + 40 + j % 2 * 4) % 8 - 4, t % 7 - 3.5
        m = math.hypot(p, q)
        if rnd(i, j, 7) > .3 and m < 3.4:
            v += .2 if p + q < -1 else -.24 if p + q > 2 else .02
        return 14 if rnd(i, j, 9) > .86 and m < 1.8 else tone(STONE, v, x, y)
    mid = 30 + 7 * math.sin(y / 20)
    main = limb(x + .5 - mid, 10.5 + max(0, y - 108) * .28 + max(0, 14 - y) * .3, y)
    t = (x - 36) * .8 + (76 - y) * .6              # along the branch, and across it
    d = (x - 36) * .6 - (76 - y) * .8
    d += .012 * (t - 14) ** 2 - 2
    arm = limb(d, 6.2 - t * .05, t + 3) if -2 < t < 34 else None
    end = ball(x, y, 59, 50, 5, SECOND)
    return first(main, end, arm)


# ------------------------------------------------------------------ plants and ornaments
def shroom(x, y):
    """A mushroom on a curly stalk. 2 x 4."""
    if y < 20:
        dx, dy = x - 15.5, y - 17.5
        q = math.hypot(dx / 14, dy / 16)
        if q < 1 and y < 18:
            if q > .91 or y == 17:
                return 1
            if math.hypot(dx + 5, (y - 8) * 1.2) < 3 or math.hypot(dx - 5, (y - 11) * 1.2) < 2.2:
                return 15
            return tone(SECOND, .85 - (dx / 14 + dy / 16 + .8) * .55, x, y)
        if y < 18:
            return 0
    c = 15.5 + 5 * math.sin((y - 18) / 7.5) * min(1, (y - 18) / 12)
    d = x - c
    return 0 if abs(d) > 2.8 else 1 if abs(d) > 1.9 else 12 if d < .4 else 11


def spiky(x, y):
    """A round bush of leaves that point out. 3 x 2."""
    dx, dy = x - 23.5, y - 30
    a, q = math.atan2(dy, dx), math.hypot(dx, dy * .95)
    if dy > 2:
        return 0
    u = (a / math.pi * 13) % 1
    r = 13 + 15 * (1 - abs(2 * u - 1))
    if q >= r:
        return 0
    if q > r - 1.5 or q > 11 and (u < .06 or u > .94):
        return 1
    return 9 if q < 4 else 1 if q < 5 else 12 if u < .5 and q > 8 else 11 if q > 13 or u < .5 else 10


def pod(x, y):
    """A pod that sleeps on a stem between two leaves. 2 x 3."""
    c = ball(x, y, 16, 13, 12, SECOND, 1.05)
    if c is not None:
        return 1 if abs(x - 15.5 - 3 * math.sin(y / 5)) < 1 and y < 20 else c
    if y > 23:
        if abs(x - 15.5) < 2.6:
            return 1 if abs(x - 15.5) > 1.6 else 11
        for s in (-1, 1):
            a, b = (x - 15.5) * s, y - 40
            if 0 < a < 15 and abs(b + a * .55) < 4.6 * math.sin(math.pi * a / 15):
                return 12 if b + a * .55 < 0 else 10
    return 0


def fern(x, y):
    """A fern that curls up at its end. 2 x 3."""
    if y > 18:
        c = 11 + ((y - 47) / 29) ** 2 * 5
        d = x - c
        if abs(d) < 2.4:
            return 1 if abs(d) > 1.5 else 12 if d < 0 else 10
        q = (y - 18) % 7
        if abs(d) < 9 - abs(q - 3) * 2.2 and y < 45:
            return 12 if q < 3 else 10
        return 0
    dx, dy = x - 20.5, y - 12
    q, a = math.hypot(dx, dy), math.atan2(dy, dx) / math.tau
    if q > 11.5:
        return 0
    u = (q / 5.2 + a) % 1
    return 1 if u < .3 and q > 2 else 12 if u < .62 else 10 if u < .85 else 0 if q > 3 else 11


def turret(x, y):
    """A little tower with a pointed roof. 2 x 5."""
    d = x - 15.5
    if y < 30:
        w = 1 + y * .5
        if abs(d) > w:
            return 0
        return 1 if abs(d) > w - 1.2 or y == 29 else tone(EDGE, .95 - (d / w + 1) * .42 - (.2 if y % 8 == 7 else 0), x, y)
    c = tube(d, 11.5, STONE, x, y)
    if c is None:
        return 0
    if abs(d) < 4 and 40 < y < 53:
        return 1 if abs(d) > 2.8 or y in (41, 52) else 14
    return 1 if y == 30 else 2 if y < 33 else max(2, c - 1) if c > 1 and (y % 10 == 9 or (x + y // 10 * 6) % 12 == 0) else c


def spiral(x, y):
    """A big spiral shell. 3 x 3."""
    dx, dy = x - 23.5, y - 25
    q, a = math.hypot(dx, dy), math.atan2(dy, dx) / math.tau % 1
    r = 22.5
    if q > r:
        return 1 if y > 45 and 6 < x < 42 else 0
    t = 1 + q / 6.4 - a
    u = t % 1
    if q > r - 1.2 or u < .14 and q > 3:
        return 1
    v = .95 - abs(u - .45) * 1.1 - (dx + dy) / 90
    return 15 if .3 < u < .42 and dx < 0 and dy < 0 else tone(STONE if int(t) % 2 else SECOND, v, x, y)


def flowers(x, y):
    """Fingers in a tuft, like something under the sea. 3 x 2."""
    best = 0
    for n, (cx, h) in enumerate(((7, 18), (15, 26), (24, 30), (33, 25), (41, 17), (11, 12), (20, 17), (29, 16), (37, 12))):
        b = cx + (24 - cx) * max(0, y - 31 + h) / h * .55
        d = x + .5 - b
        if y < 31 - h:
            continue
        r = 3.6 + (.8 if y < 36 - h else 0)
        if abs(d) < r:
            best = 1 if abs(d) > r - 1 or y == 31 - h else 9 if y < 35 - h else tone(EDGE, .9 - (d + r) / (2 * r) * .7 - (31 - h - y) * -.012, x, y)
    return best


def crown(x, y):
    """A tree with a crown of leaves. 8 x 8."""
    best = None
    for n, (cx, cy, r) in enumerate(((22, 44, 19), (106, 44, 19), (42, 26, 23), (86, 26, 23), (64, 21, 21), (64, 46, 24), (38, 54, 16), (90, 54, 16))):
        a = math.atan2(y - cy, x - cx)
        rr = r + 1.6 * abs(math.sin(a * 6 + n)) - 1
        d = math.hypot(x - cx, y - cy)
        if d < rr:
            best = cx, cy, rr, d
    if best:
        cx, cy, r, d = best
        if d > r - 1.2:
            return 1
        j = y // 6
        i = (x + j % 2 * 4) // 8
        lx, ly = (x + j % 2 * 4) % 8 - 3.5, y % 6 - 2.5
        v = .66 - ((i * 8 - j % 2 * 4 + 4 - cx) * .4 + (j * 6 + 3 - cy) * .85) / r * .5 + rnd(i, j) * .14 - .07
        return tone((1, 10, 10, 11, 11, 12), v - (.22 if ly > 1.4 - abs(lx) * .5 else 0))
    if y > 52:
        t = max(0, (y - 104) / 24)
        c = tube(x - 63.5 - 3 * math.sin(y / 16), 8 + 13 * t * t, STONE, x, y)
        if c is not None:
            return max(2, c - 1) if c > 1 and (x + int(3 * math.sin(y / 9))) % 6 == 0 else 2 if y < 74 and c > 2 else c
    return 0


def lump(x, y):
    return first(ball(x, y, 16, 20, 14, STONE, 1.1), 1 if y == 31 and 4 < x < 28 else None)


# ------------------------------------------------------------------ edges for whole sets (see shapes.py)
def cap(kind, d, s):
    """The top edge, d in from the surface and s along it, repeating after 32. None where the wall begins."""
    if kind == "jungle":                         # thick tufts, one over the other
        for row, (c0, w, deep, up) in enumerate(((0, 16, 15, 0), (8, 16, 23, 8), (0, 32, 28, 12))):
            u = ((s - c0 + .5) % w) / w * 2 - 1
            e = deep - (deep - up) * .55 * abs(u) ** 2.2 + (1.5 if s // 16 else 0)
            if d < e:
                if d < 1 and not row:
                    return 1
                if e - d < 1.3:
                    return 1
                if d < 4 and not row:
                    return 12
                k = (abs(u) * 5 + d * .16) % 1.25
                return (10 if row else 1) if k < .22 and d > 5 else (12, 11, 10)[min(2, row + (e - d < 4) + (u > .55))]
        return 1 if d < 21 + 3 * math.sin(s * math.tau / 16) and d < 25 else None
    if kind == "coral":                          # knobs, two rows, with holes between
        if d < 1:
            return 1
        for cx, cy, r in ((4, 5, 5), (12, 6, 5.6), (20, 5, 5), (28, 6.5, 6), (8, 13, 5.6), (16, 14, 5.2), (24, 14, 5.8), (0, 14, 5)):
            c = ball((s - cx + 16) % 32, d, 16, cy, r, EDGE)
            if c is not None:
                return c
        return 1 if d < 15 else 2 if d < 18 else None
    if d < 1 or 11 <= d < 12:                    # castle: a ledge of light blocks, a thinner row below it
        return 1
    if d < 11:
        q = s % 16
        return 1 if q == 15 else 12 if d < 3 or q == 0 else 10 if d > 8 or q > 12 else 11
    if d < 18:
        q = (s + 4) % 8
        return 1 if q == 7 or d >= 17 else 6 if d < 13.5 else 4 if d < 15.5 else 3
    return 2 if d < 21 else None


def side(kind, e, y, left):
    if kind == "jungle":                         # a log of stacked stones
        if e >= 14:
            return 1 if e < 15 else 2 if e < 17 else None
        c = log(e if left else 13 - e, y % 32 + (0 if left else 8), 14, 16)
        return c if c else 1
    if kind == "coral":
        for cy, r in ((4, 7), (13, 5.5), (21, 7.5), (30, 6), (-2, 6), (36, 7)):
            c = ball(e if left else 12 - e, y % 32, 5 if left else 7, cy, r, STONE)
            if c is not None:
                return c if e else 1
        return 1 if e < 10 else None
    q, long = y % 16, y % 32 < 16                # castle: corner stones, long and short in turn
    w = 14 if long else 8
    if e < 1:
        return 1
    if e >= w:
        return 1 if e < w + 1 else None
    a = 6 if left else 4
    return 1 if q == 15 else a if q < 2 else 2 if q > 12 or e > w - 2 else a - 1 if e < 3 else a - 1 - (rnd(e // 2, y // 2, 3) > .8)


def under(kind, e, s):
    """The lower edge, e up from its bottom. 0 is air."""
    if kind == "jungle":
        k, q = s // 8, s % 8
        end = (0, 6, 2, 8)[k % 4]
        if e < end or e < end + 1 and q in (0, 7):
            return 0
        return 1 if e < end + 1 or q in (0, 7) and e < 14 else (6, 5, 4, 3, 2, 3)[q - 1] if e < 13 and 0 < q < 7 else 1 if e < 14 else None
    if kind == "coral":
        for cx, cy, r in ((5, 9, 8), (16, 7, 7), (26, 8.5, 8), (-6, 8.5, 8), (37, 9, 8)):
            c = ball(s % 32, 15 - e, cx, 15 - cy, r, STONE)
            if c is not None:
                return c if e < 13 else max(2, c - 1) if c > 1 else 1
        return 0 if e < 8 else 2 if e < 14 else None
    q = s % 16 - 7.5                             # castle: small arches
    if e < 7 and abs(q) < 4.6 and e < 1 + math.sqrt(max(0, 25 - q * q)):
        return 0
    if e < 8 and abs(q) < 6 and e < 2.4 + math.sqrt(max(0, 34 - q * q)):
        return 1
    return 1 if e < 1 or 12 <= e < 13 else 3 if e < 9 else 5 if e < 11 else 6 if e < 12 else 2 if e < 14 else None


CAPS = ("jungle", "coral", "castle")


# name: (w, h, type or function, drawing, what it is for)
STAMPS = {
    "Climbing pole": (1, 8, "ladder", lambda x, y: poletop(x, y) if y < 16 else pole(x, y)),
    "Branch post": (5, 9, branchtype, branches),
    "Hanging root": (1, 6, "ladder", rope),
    "Rungs": (1, 2, "ladder", rungs),
    "Round-stone bridge": (4, 1, "oneway", bridge),
    "Floating stone": (3, 2, lambda i, j, px: "oneway" if not j else "empty", isle),
    "Hanging pipes": (6, 3, "empty", pipes),
    "Lumps under a ledge": (2, 1, "empty", scallops),
    "Column": (1, 6, "solid", log),
    "Lumpy trunk": (4, 8, "empty", coral),
    "Round tower": (4, 8, "solid", tower),
    "Battlement": (2, 1, "solid", battlement),
    "Ring window": (3, 3, "empty", ring),
    "Arch window": (3, 4, "empty", arch),
    "Wall with holes": (5, 6, "empty", holes),
    "Lattice": (2, 2, "empty", lattice),
    "Curly mushroom": (2, 4, "empty", shroom),
    "Spiky bush": (3, 2, "empty", spiky),
    "Sleeping pod": (2, 3, "empty", pod),
    "Curled fern": (2, 3, "empty", fern),
    "Turret": (2, 5, "empty", turret),
    "Spiral shell": (3, 3, "empty", spiral),
    "Sea fingers": (3, 2, "empty", flowers),
    "Leafy tree": (8, 8, "empty", crown),
}
