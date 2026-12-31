"""Ready-made blocks for levels seen from the side: ground, hills, caves, high roads... 8, 16 or 24 tiles wide, and they fit together.

Every block knows how high the ground is at its left and right side, so that the editor can put the next one level with it.
They are built from the tiles of a look by the same class that builds the levels of the templates."""
import library

ROW, DEEP, WIDE = 26, 16, 8                  # where the ground is on the left, how much there is below it


def _posts(c, width, gap, first=0):
    """Pillars below a thin road that is there already, down to the bottom."""
    for x in range(c.at + first, c.x, width + gap):
        for i in range(width):
            for y in range(c.floor, c.h):
                c.solid.add((x + i, y))


def _under(c, x, y, w, rows):
    """A hanging lump of ground, flat on top and with steps on its underside."""
    for j in range(rows):
        cut = max(0, j - 1) * 2 if w > 4 * rows else max(0, j - 1)
        for i in range(cut, w - cut):
            c.solid.add((x + i, y + j))


def _pit(c, n, deep, fill=None, up=1):
    c.step(-deep)
    m = c.mark()
    c.flat(n).step(deep)
    if fill:
        c.pool(m, deep - up, *fill)
    return c


WATER, HOT = ("water", "wtop"), ("hot", "hottop")


def flat(c): c.flat(8)
def flatcoins(c): c.flat(8).coins(1, 1, 3, 2)
def long(c): c.flat(16)
def pads(c): c.flat(8, boost=(2, 3, 4, 5))
def stepup(c): c.flat(4).step(2).flat(4)
def stepdown(c): c.flat(4).step(-2).flat(4)
def stairsup(c): c.flat(2).step(2).flat(2).step(2).flat(2).step(2).flat(2)
def stairsdown(c): c.flat(2).step(-2).flat(2).step(-2).flat(2).step(-2).flat(2)
def cliffdown(c): c.flat(4).step(-8).flat(4)
def softup(c): c.wave(1)
def softdown(c): c.wave(-1)
def gentleup(c): c.hill(4)
def gentledown(c): c.hill(-4)
def steepup(c): c.flat(1).steep(6).flat(1)
def steepdown(c): c.flat(1).steep(-6).flat(1)
def hilltop(c): c.wave(1).coins(5, 1, 2, 2).wave(-1)
def valley(c): c.wave(-1).wave(1)
def dip(c): c.flat(1).dip(1).flat(1)
def bigdown(c): c.wave(-3)
def bigup(c): c.wave(3)
def loop(c): c.flat(3, boost=(0, 1)).loop().flat(3)
def twoloops(c): c.flat(2, boost=(0, 1)).loop().flat(8).loop().flat(3)
def pipeup(c): c.flat(1).pipe(8).flat(1)
def pipedown(c): c.flat(1).pipe(-8).flat(1)
def jump(c): c.flat(2, boost=(0, 1)).ramp().gap(2)


def hole(c): c.flat(2).gap(4).flat(2)
def spikes(c): c.flat(2).gap(4, True).flat(2)
def bridge(c): c.flat(1).bridge(6).flat(1)
def longbridge(c): c.flat(2).bridge(12).flat(2)


def water(c): _pit(c.flat(2), 12, 4, WATER).flat(2)
def hot(c): _pit(c.flat(2), 12, 4, HOT).flat(2)


def posts(c, fill=WATER):
    m = c.mark()
    c.thick = 2
    c.flat(16)
    _posts(c, 2, 6, 3)
    c.thick = None
    c.pool(m, -6, *fill)


def postslope(c, fill=WATER):
    m = c.mark()
    c.thick = 3
    c.flat(4).wave(-1).flat(4)
    c.at = m[0]
    _posts(c, 2, 10, 1)
    c.thick = None
    c.pool(m, -8, *fill)


def stones(c, fill=WATER):
    m = c.mark()
    c.gap(16)
    for x in (2, 7, 12):
        c.island(x, 0, 3, 1)
        c.island(x + 1, -1, 1, 12)
    c.pool(m, -4, *fill)


def roof(c, x, w, up=6, rows=3, high=6):
    """Ground `up` tiles over the floor and more, `high` tiles thick."""
    for i in range(x, x + w):
        for y in range(c.floor - up - high, c.floor - up):
            c.solid.add((c.at + i, y))


def caveroom(c):
    m = c.mark()
    c.flat(16).cave(m)
    roof(c, 0, 16)
    for i in range(6, 10):                       # the roof hangs lower in the middle
        c.solid.add((c.at + i, c.floor - 6))
    c.coins(3, 1, 5, 2)


def cavein(c):
    m = c.mark()
    c.flat(16).cave(m, 4)
    roof(c, 4, 12)
    c.hang("Hanging vine", 6, 6, 3)


def caveout(c):
    m = c.mark()
    c.flat(16).cave(m, 0, 4)
    roof(c, 0, 12)


def cavefloors(c):
    m = c.mark()
    c.flat(16).cave(m)
    roof(c, 0, 16, 10, high=4)
    c.island(3, 4, 4).island(9, 6, 4)
    c.coins(4, 5, 2, 1).coins(10, 7, 2, 1)


def cavewater(c):
    m = c.mark()
    _pit(c.flat(2), 12, 4, WATER).flat(2).cave(m)
    c.at = m[0]
    roof(c, 0, 16)
    c.island(5, 0, 2, 1).island(9, 0, 2, 1)


def tunnel(c):
    """Ground with a way through the middle of it, and ground on top of it all to run on."""
    m = c.mark()
    c.flat(8).cave(m)
    roof(c, 0, 8, 5, high=5)


def highstart(c):
    c.flat(16)
    _under(c, c.at + 6, c.floor - 9, 10, 1)
    for j in range(1, 4):
        for i in range(6 + j, 16):
            c.solid.add((c.at + i, c.floor - 9 + j - 1))
    c.row("plank", 2, 5, 3)


def highroad(c):
    c.flat(16)
    for i in range(16):
        for j in range(3):
            c.solid.add((c.at + i, c.floor - 9 + j))
    c.coins(4, 10, 4, 2)


def highhole(c):
    c.flat(16)
    for i in range(16):
        for j in range(3):
            if not 5 <= i <= 10:
                c.solid.add((c.at + i, c.floor - 9 + j))
    c.row("plank", 6, 5, 4)


def highend(c):
    c.flat(16)
    for j in range(3):
        for i in range(0, 10 - j):
            c.solid.add((c.at + i, c.floor - 9 + j))


def small(c): c.x = 8; _under(c, 1, c.floor, 6, 3)
def big(c): c.x = 16; _under(c, 1, c.floor, 14, 4)
def three(c):
    c.x = 16
    _under(c, 1, c.floor, 4, 2)
    _under(c, 6, c.floor - 3, 4, 2)
    _under(c, 11, c.floor - 6, 4, 2)


def planks(c): c.x = 8; c.row("plank", 1, 0, 6)
def wave(c): c.x = 24; c.x = 0; c.thick = 3; c.wave(1).flat(8).wave(-1)


def falls(c):
    c.flat(3).gap(3).flat(2)
    for y in range(c.floor, c.h):                # rock on both sides, the water between
        c.solid.add((2, y))
    c.at = 0
    c.hang("Waterfall", 3, 0, 0)
    for x in range(3, 6):
        c.tile[x, c.floor - 1] = 0
    c.row("plank", 3, 0, 3)


# group, name, builder, the block that is its mirror image, what it is for, does it hang in the air
def _set(c, name, x, up):
    """One of the platform pieces with its left column at x and its top row `up` above the ground."""
    for j, r in enumerate(c.t.stamps[name]):
        for i, t in enumerate(r):
            if t is not None:
                c.tile[c.at + x + i, c.floor - up + j] = t
    return c


def climbpole(c): _set(c.flat(8), "Climbing pole", 2, 8).island(3, 8, 5, 2).coins(4, 9, 3, 1)
def branchpost(c): _set(c.flat(8), "Branch post", 1, 9).coins(1, 9, 1).coins(5, 7, 1).coins(1, 5, 1)
def pipeisle(c): _set(c.gap(8).island(1, 0, 6, 1), "Hanging pipes", 1, -1).coins(2, 1, 3, 2)
def trunks(c): _set(_set(c.flat(16), "Lumpy trunk", 2, 8), "Lumpy trunk", 10, 8).island(1, 10, 14, 2).coins(3, 11, 5, 2)
def towerup(c): _set(_set(c.flat(8), "Round tower", 3, 8), "Climbing pole", 2, 8).coins(4, 9, 2)
def ringtower(c):
    c.flat(16)
    for x in (3, 6, 9):
        for up in (3, 6, 9):
            _set(c, "Ring window", x, up)
    c.island(2, 10, 11, 1).row("plank", 0, 3, 3).row("plank", 12, 6, 3).row("plank", 0, 8, 2).coins(4, 11, 4, 2)
def stonebridge(c):
    c.flat(2).gap(12)
    for x in (0, 4, 8):
        _set(c, "Round-stone bridge", x, 0)
    c.flat(2)
def floaters(c):
    c.flat(2).gap(20)
    for x, up in ((1, 1), (6, 3), (11, 4), (16, 2)):
        _set(c, "Floating stone", x, up)
        c.coins(x + 1, up + 1, 1)
    c.flat(2)
def roots(c):
    c.flat(2).gap(12).island(0, 9, 12, 2)
    for x in (1, 5, 9):
        _set(c, "Hanging root", x, 7)
    c.flat(2)
def columns(c):
    c.flat(16)
    for x, n in ((2, 2), (5, 4), (8, 6), (11, 4), (14, 2)):
        t = c.t.stamps["Column"]
        for k in range(n):
            c.tile[c.at + x, c.floor - n + k] = t[k][0]
        c.coins(x, n + 1, 1)
def castlewall(c):
    c.flat(3).step(5).flat(10)
    for x in (0, 2, 4, 6, 8):
        _set(c, "Battlement", x, 1)
    for x in (1, 6):
        _set(c, "Arch window", x, -1)
    c.step(-5).flat(3)
def garden(c): _set(_set(_set(_set(c.flat(16), "Curly mushroom", 1, 4), "Spiky bush", 4, 2), "Curled fern", 8, 3), "Sleeping pod", 12, 3)
def grove(c): _set(_set(c.flat(16), "Leafy tree", 1, 8), "Curly mushroom", 11, 4)
def seabed(c): _set(_set(_set(c.flat(16), "Sea fingers", 1, 2), "Spiral shell", 6, 3), "Sea fingers", 12, 2)


BLOCKS = [
    ("Ground", "Flat", flat, "", "Eight tiles of flat ground."),
    ("Ground", "Flat with coins", flatcoins, "", ""),
    ("Ground", "Long flat", long, "", "Room to get up speed."),
    ("Ground", "Speed pads", pads, "", "Pads that push the player forward."),
    ("Ground", "Step up", stepup, "Step down", ""),
    ("Ground", "Step down", stepdown, "Step up", ""),
    ("Ground", "Stairs up", stairsup, "Stairs down", ""),
    ("Ground", "Stairs down", stairsdown, "Stairs up", ""),
    ("Ground", "Cliff down", cliffdown, "", "A drop of eight tiles. There is no way back up it."),
    ("Hills", "Soft hill up", softup, "Soft hill down", ""),
    ("Hills", "Soft hill down", softdown, "Soft hill up", ""),
    ("Hills", "Gentle slope up", gentleup, "Gentle slope down", ""),
    ("Hills", "Gentle slope down", gentledown, "Gentle slope up", ""),
    ("Hills", "Steep slope up", steepup, "Steep slope down", ""),
    ("Hills", "Steep slope down", steepdown, "Steep slope up", ""),
    ("Hills", "Hilltop", hilltop, "", ""),
    ("Hills", "Valley", valley, "", ""),
    ("Hills", "Little dip", dip, "", ""),
    ("Hills", "Big slope down", bigdown, "Big slope up", "Gives a lot of speed."),
    ("Hills", "Big slope up", bigup, "Big slope down", ""),
    ("Speed", "Loop with run-up", loop, "", "With speed pads in front of it."),
    ("Speed", "Two loops", twoloops, "", ""),
    ("Speed", "Quarter pipe up", pipeup, "Quarter pipe down", "Needs speed. Put a spring beside it for those who are too slow."),
    ("Speed", "Quarter pipe down", pipedown, "Quarter pipe up", ""),
    ("Speed", "Jump ramp", jump, "", ""),
    ("Holes and water", "Hole", hole, "", ""),
    ("Holes and water", "Spikes", spikes, "", ""),
    ("Holes and water", "Bridge", bridge, "", ""),
    ("Holes and water", "Long bridge", longbridge, "", ""),
    ("Holes and water", "Pool", water, "", ""),
    ("Holes and water", "Hot pool", hot, "", "Dangerous to fall into."),
    ("Holes and water", "Road on pillars", posts, "", "A thin road with water far below."),
    ("Holes and water", "Slope on pillars", postslope, "", ""),
    ("Holes and water", "Stepping stones", stones, "", ""),
    ("Holes and water", "Road over hot sea", lambda c: posts(c, HOT), "", ""),
    ("Holes and water", "Slope over hot sea", lambda c: postslope(c, HOT), "", ""),
    ("Holes and water", "Stones in hot sea", lambda c: stones(c, HOT), "", ""),
    ("Holes and water", "Waterfall", falls, "", "", "Waterfall"),
    ("Caves", "Way into a cave", cavein, "Way out of a cave", ""),
    ("Caves", "Cave room", caveroom, "", ""),
    ("Caves", "Cave with floors", cavefloors, "", ""),
    ("Caves", "Cave with water", cavewater, "", ""),
    ("Caves", "Tunnel", tunnel, "", "Two ways: through the ground and on top of it."),
    ("Caves", "Way out of a cave", caveout, "Way into a cave", ""),
    ("Two roads", "High road begins", highstart, "High road ends", "A second road over the first."),
    ("Two roads", "High road", highroad, "", ""),
    ("Two roads", "High road with a hole", highhole, "", "A way between the two roads."),
    ("Two roads", "High road ends", highend, "High road begins", ""),
    ("Climb and jump", "Pole to a ledge", climbpole, "", "Climb with up.", "Climbing pole"),
    ("Climb and jump", "Post with branches", branchpost, "", "Jump from branch to branch.", "Branch post"),
    ("Climb and jump", "Ledge on trunks", trunks, "", "", "Lumpy trunk"),
    ("Climb and jump", "Round tower", towerup, "", "", "Round tower", "Climbing pole"),
    ("Climb and jump", "Wall of round windows", ringtower, "", "", "Ring window"),
    ("Climb and jump", "Stone bridge", stonebridge, "", "", "Round-stone bridge"),
    ("Climb and jump", "Floating stones", floaters, "", "", "Floating stone"),
    ("Climb and jump", "Hanging roots", roots, "", "Jump from root to root.", "Hanging root"),
    ("Climb and jump", "Steps on columns", columns, "", "", "Column"),
    ("Climb and jump", "Castle wall", castlewall, "", "", "Battlement", "Arch window"),
    ("Climb and jump", "Garden", garden, "", "", "Curly mushroom"),
    ("Climb and jump", "Grove", grove, "", "", "Leafy tree"),
    ("Climb and jump", "Sea bed", seabed, "", "", "Sea fingers"),
    ("In the air", "Island with pipes", pipeisle, "", "", "Hanging pipes"),
    ("In the air", "Small island", small, "", ""),
    ("In the air", "Big island", big, "", ""),
    ("In the air", "Three islands", three, "", ""),
    ("In the air", "Planks", planks, "", ""),
    ("In the air", "Hanging hill", wave, "", "A thin road in the air."),
]


def make(theme):
    """All blocks for a look: {"blocks": [...], "tiles": the tiles they use}. Cells are numbers in that list, or -1 for nothing."""
    kit = library.Kit()
    kit.object("coin")
    base = kit.theme(theme)
    if "Hill up" not in base.stamps or "Loop" not in base.stamps:
        return {"blocks": [], "tiles": []}
    out, tiles, number = [], [], {}
    for n, (group, name, build, mirror, text, *needs) in enumerate(BLOCKS):
        if any(q not in base.stamps for q in needs):
            continue
        c = library.Course(kit, theme, ROW + DEEP, ROW, n + 1)
        try:
            build(c)
        except KeyError:                         # this look has no such tiles
            continue
        air = group == "In the air"
        if air:                                  # nothing below, whatever finish() thinks of the lowest rows
            c.h = ROW + DEEP
        l = c.finish(1)
        w, h = l["w"], l["h"]
        rows = [l["map"][y * w:y * w + w] for y in range(h)]
        full = [y for y in range(h) if any(rows[y])]
        top, low = full[0], full[-1] if air else h - 1
        cells = []
        for r in rows[top:low + 1]:
            for v in r:
                if v and v not in number:
                    number[v] = len(tiles)
                    tiles.append(kit.tiles[v])
                cells.append(number[v] if v else -1)
        out.append({"group": group, "name": name, "mirror": mirror, "text": text, "air": air, "w": w, "h": low + 1 - top, "cells": cells,
                    "inn": ROW - top, "out": (ROW if air else c.floor) - top, "coins": [[t["x"], t["y"] - top] for t in l["things"]]})
    return {"blocks": out, "tiles": tiles, "pal": kit.palettes[tiles[0]["pal"]], "walls": kit.walls}
