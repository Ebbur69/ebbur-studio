"""Puzzle levels: falling pairs, chain-reaction atoms and picture logic. engine/puzzle.h plays them.
The pieces are ordinary tiles of the project with a "bit", so they can be redrawn. The board itself is drawn on the map:
stones and gems that lie there are there from the start, and in picture logic the map is the answer."""
import math

KINDS = ("pairs", "atoms", "picture")
STYLES = ("plain", "build", "edge", "rush", "careful")                      # how the computer plays falling gems: the order of duel.h
EXTRAS = ("warn", "fair", "clear", "moods", "hint", "endless", "helpers")   # extra rules, a bit each (duel.h, helpers.h)
ALONE = ("fair", "clear", "hint", "endless", "helpers")                     # those that do something without an opponent
JOBS = ("sweep", "paint", "break")                                          # what the helpers do: the order of helpers.h
HELPER_X = (1, 3, 15)                                                       # where they stand, beside the board
COLORS = ["#000000", "#000024", "#ffffff", "#920024", "#ff4949", "#006d24", "#49db49", "#0024b6", "#49b6ff", "#b66d00", "#ffdb24",
          "#6d24b6", "#db6dff", "#49496d", "#9292b6", "#242449"]
LINE, WHITE, GREY, PALE, WELL = 1, 2, 13, 14, 15
HUES = {"red": 3, "green": 5, "blue": 7, "yellow": 9, "purple": 11}         # the dark one, the light one comes after
BITS = ["well", "gem1", "gem2", "gem3", "gem4", "gem5", "stone", "pop", "cell", "me1", "me2", "me3", "foe1", "foe2", "foe3",
        "full", "cross", "cursor"]                                          # the order of the engine
TEN = ["ffefffff"] + ["ffeffeff"] * 5 + ["ffefffff", "eeeeeeee"]           # f = letter, e = behind it
EXTRA = ["frame", "paint1", "paint2", "paint3", "paint4", "paint5", "paint6"]
NAMES = dict(zip(BITS + EXTRA, ["Puzzle: empty", "Puzzle: red gem", "Puzzle: green gem", "Puzzle: blue gem", "Puzzle: yellow gem", "Puzzle: purple gem",
    "Puzzle: stone", "Puzzle: burst", "Puzzle: cell", "Puzzle: my atom", "Puzzle: my 2 atoms", "Puzzle: my 3 atoms", "Puzzle: rival's atom",
    "Puzzle: rival's 2 atoms", "Puzzle: rival's 3 atoms", "Puzzle: filled", "Puzzle: crossed out", "Puzzle: cursor", "Puzzle: frame",
    "Puzzle: red paint", "Puzzle: green paint", "Puzzle: blue paint", "Puzzle: yellow paint", "Puzzle: purple paint", "Puzzle: white paint"]))


# ------------------------------------------------------------------ the pictures
def _flat(points):
    """The distance inwards from the sides of a shape with corners, and which way the nearest side looks."""
    sides = []
    for (ax, ay), (bx, by) in zip(points, points[1:] + points[:1]):
        n = math.hypot(bx - ax, by - ay)
        sides.append((ax, ay, (by - ay) / n, (ax - bx) / n))
    return lambda x, y: min((-(x - ax) * nx - (y - ay) * ny, nx, ny) for ax, ay, nx, ny in sides)


def _regular(n, r, turn=0.0, squash=1.0):
    return [(8 + r * math.sin(2 * math.pi * (i + turn) / n), 8 - r * squash * math.cos(2 * math.pi * (i + turn) / n)) for i in range(n)]


SHAPES = {"gem1": [(5, .8), (11, .8), (15.2, 5), (15.2, 11), (11, 15.2), (5, 15.2), (.8, 11), (.8, 5)],
          "gem2": [(1.6, 1.6), (14.4, 1.6), (14.4, 14.4), (1.6, 14.4)],
          "gem3": [(8, .3), (15.7, 8), (8, 15.7), (.3, 8)],
          "gem4": [(5.6, 1.2), (10.4, 1.2), (15.7, 14.6), (.3, 14.6)],
          "gem5": [(4, 1.4), (12, 1.4), (15.6, 6), (8, 15.6), (.4, 6)],
          "stone": [(4, 1.4), (11, 1), (15, 5), (14.6, 12), (11, 14.8), (4, 14.6), (1, 11), (1.4, 5)]}


def _gem(bit, dark, light):
    near = _flat(SHAPES[bit])
    out = []
    for y in range(16):
        for x in range(16):
            d, nx, ny = near(x + .5, y + .5)
            if d <= 0:
                v = WELL
            elif d < 1.1:
                v = LINE
            elif d < 3.3:                       # the cut sides: lit from the upper left
                lit = -nx * .6 - ny * .8
                v = WHITE if lit > .75 else light if lit > -.1 else dark
            elif d < 4.2:
                v = dark if -nx * .6 - ny * .8 > -.1 else light
            else:
                v = light
            out.append(v)
    return out


def _cell(edge=GREY):
    return [LINE if x == 15 or y == 15 else edge if x == 0 or y == 0 else WELL for y in range(16) for x in range(16)]


def _balls(at, dark, light):
    out = _cell()
    for cx, cy in at:
        r = 4.6 if len(at) == 1 else 3.5
        for y in range(16):
            for x in range(16):
                dx, dy = x + .5 - cx, y + .5 - cy
                d = math.hypot(dx, dy)
                if d > r:
                    continue
                shine = math.hypot(dx + r * .35, dy + r * .4)
                out[y * 16 + x] = LINE if d > r - .8 else WHITE if shine < r * .24 else dark if shine > r * .95 else light
    return out


def _block(dark, light, shine):
    return [LINE if x == 15 or y == 15 else shine if x == 0 or y == 0 else dark if x == 14 or y == 14 else light for y in range(16) for x in range(16)]


def _draw(bit):
    hues = list(HUES.values())
    if bit == "well":
        return [WELL] * 256
    if bit.startswith("gem"):
        q = hues[int(bit[3]) - 1]
        return _gem(bit, q, q + 1)
    if bit == "stone":
        return _gem(bit, GREY, PALE)
    if bit == "pop":
        out = []
        for y in range(16):
            for x in range(16):
                dx, dy = abs(x - 7.5), abs(y - 7.5)
                s = (dx + .6) * (dy + .6)
                ray = abs(dx - dy) < 1 and 3 < dx < 6
                out.append(WHITE if s < 5 else 10 if s < 9 or ray else WELL)
        return out
    if bit == "cell":
        return _cell()
    if bit[:2] == "me" or bit[:3] == "foe":
        q = HUES["blue" if bit[0] == "m" else "red"]
        return _balls([[(7.5, 7.5)], [(4.9, 4.9), (10.4, 10.4)], [(7.5, 4.6), (4.4, 10.6), (10.9, 10.6)]][int(bit[-1]) - 1], q, q + 1)
    if bit == "full":
        return _block(7, 8, WHITE)
    if bit == "cross":
        return [PALE if 4 <= x <= 11 and 4 <= y <= 11 and (x == y or x + y == 15) else v for y in range(16) for x in range(16) for v in [_cell()[y * 16 + x]]]
    if bit == "cursor":
        out = []
        for y in range(16):
            for x in range(16):
                a, b = min(x, 15 - x), min(y, 15 - y)
                out.append((WHITE if min(a, b) == 0 else 10 if min(a, b) == 1 else LINE) if min(a, b) < 3 and max(a, b) < 6 else 0)
        return out
    if bit == "frame":
        return [LINE if x == 15 or y == 15 else PALE if x == 0 or y == 0 else LINE if (x, y) in ((3, 3), (11, 3), (3, 11), (11, 11))
                else GREY for y in range(16) for x in range(16)]
    n = int(bit[-1]) - 1
    return _block(PALE, WHITE, WHITE) if n == 5 else _block(hues[n], hues[n] + 1, hues[n] + 1)


def tile(bit, pal=0):
    return {"name": NAMES[bit], "type": "solid" if bit == "frame" else "empty", "px": "".join("%x" % v for v in _draw(bit)), "pal": pal, "bit": bit}


def part():
    """All pieces the way the library gives its parts, for the editor."""
    return {"palettes": [list(COLORS)], "sprites": [], "pictures": [], "objects": [], "tiles": [tile(b) for b in BITS + EXTRA]}


def add_to(palettes, tiles, extra=()):
    """The pieces a project lacks are added. -> bit: number of the tile"""
    have = {}
    for i, t in enumerate(tiles):
        if t.get("bit"):
            have.setdefault(t["bit"], i)
    lacks = [b for b in BITS + list(extra) if b not in have]
    if lacks:
        if list(COLORS) not in palettes:
            palettes.append(list(COLORS))
        for b in lacks:
            have[b] = len(tiles)
            tiles.append(tile(b, palettes.index(list(COLORS))))
    return have


# ------------------------------------------------------------------ the board
def whole(v, low, high, normal):
    return max(low, min(high, int(v))) if isinstance(v, (int, float)) and not isinstance(v, bool) else normal


def clean(l):
    """The settings of a puzzle level, with everything that is missing or impossible put right."""
    q = l.get("puzzle") or {}
    kind = q.get("kind") if q.get("kind") in KINDS else "pairs"
    rival = whole(q.get("rival"), 0, 3, 0) if kind == "pairs" else whole(q.get("rival"), 1, 3, 2) if kind == "atoms" else 0
    w = whole(q.get("w"), *{"pairs": (6, 6 if rival else 8, 6), "atoms": (4, 10, 8), "picture": (5, 10, 10)}[kind])
    h = 12 if kind == "pairs" else whole(q.get("h"), *{"atoms": (4, 9, 7), "picture": (5, 10, 10)}[kind])
    on = {k: q.get(k) is True and kind == "pairs" and (k not in ("endless", "helpers") if rival else k in ALONE) for k in EXTRAS}
    jobs = q.get("jobs") if isinstance(q.get("jobs"), list) else []
    return {"kind": kind, "w": w, "h": h, "rival": rival, "colors": whole(q.get("colors"), 3, 5, 4), "speed": whole(q.get("speed"), 1, 9, 3),
            "goal": 0 if rival or kind != "pairs" or on["endless"] else whole(q.get("goal"), 1, 999, 40), "strict": bool(q.get("strict")) and kind == "picture",
            "style": q["style"] if q.get("style") in STYLES and rival and kind == "pairs" else "plain",
            "jobs": [jobs[i] if i < len(jobs) and jobs[i] in JOBS else JOBS[i] for i in range(3)], **on}


def place(q):
    """Where the boards are: the left sides, and the top. The editor counts the same way (puzzle.js)."""
    if q["kind"] == "pairs":
        return ([1, 11] if q["rival"] else [9 - (q["w"] + 1 >> 1), 0]), 0
    if q["kind"] == "atoms":
        return [(20 - q["w"]) // 2, 0], 3 + (9 - q["h"]) // 2
    return [6 + (10 - q["w"]) // 2, 0], 3 + (10 - q["h"]) // 2


def empty(l, bits, picture=()):
    """The map of a puzzle level: board, frame and floor. picture: rows of 1-6 and dots, the answer of a picture puzzle."""
    q = clean(l)
    xs, top = place(q)
    m = [0] * 260
    m[240:] = [bits["frame"]] * 20
    for x0 in xs[:2 if q["kind"] == "pairs" and q["rival"] else 1]:
        for y in range(top - 1, top + q["h"] + 1):
            for x in range(x0 - 1, x0 + q["w"] + 1):
                if 0 <= y < 13 and 0 <= x < 20:
                    inside = 0 <= y - top < q["h"] and 0 <= x - x0 < q["w"]
                    c = picture[y - top][x - x0] if inside and picture else "."
                    m[y * 20 + x] = bits["frame" if not inside else "paint" + c if c != "." else "well" if q["kind"] == "pairs" else "cell"]
    return m


def board(bits, l, lmap, w, h, number, used, text, problems, label):
    """The puzzle of a level as text for the engine."""
    q = clean(l)
    xs, top = place(q)
    if w != 20 or h != 13:
        problems.append("%s is a puzzle, so it has to be exactly one screen: 20 x 13 tiles." % label)
        return "0", ""
    rows = [0] * q["h"]
    if q["kind"] == "atoms":
        there = {b[:-1] for b in BITS if b[:2] in ("me", "fo") and bits[b] in lmap}
        if len(there) == 1:
            problems.append("%s starts with atoms of one side only. Give the other side some too, or start with an empty board." % label)
    if q["kind"] == "picture":
        blank = {0, bits["cell"], bits["well"], bits["cross"]}
        rows = [sum(1 << x for x in range(q["w"]) if lmap[(top + y) * w + xs[0] + x] not in blank) for y in range(q["h"])]
        if not any(rows):
            problems.append("%s has no picture to find. Draw it on the board in the map." % label)
    out = "static const u16 pzRows%d[] = {%s};\nstatic const Puzzle puzzle%d = {%d,%d,%d,{%d,%d},%d,%d,%d,%d,%d,%d,%s,pzRows%d,{%s},%d,%d,%d};\n" % (
        number, ",".join(map(str, rows)), number, KINDS.index(q["kind"]), q["w"], q["h"], xs[0], xs[1], top, q["colors"], q["speed"], q["rival"],
        q["strict"], q["goal"], text, number, ",".join(str(used.index(bits[b])) for b in BITS),
        STYLES.index(q["style"]), sum(1 << i for i, k in enumerate(EXTRAS) if q[k]),
        sum(JOBS.index(k) + 1 << i * 2 for i, k in enumerate(q["jobs"])) if q["helpers"] else 0)
    return "&puzzle%d" % number, out
