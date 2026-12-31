"""Ready-made layouts for a new level: ground, obstacles, enemies and a goal, in the look the user picks.
Unlike a random level a layout is always the same, so it is easy to learn from and to build on."""
import random

import randomlevel
import templates
from layoutmaps import ARENA, ISLAND, LAKE, ROOMS, TRAIL, VILLAGE
from library import Course, Kit, paint, stamp
from randomlevel import DECOR, FOES

HILLS = ("coast", "neon", "works", "sky", "frost", "grotto", "hills", "ruins", "foundry", "gardens")
FLYING = ("opossum", "eagle", "gator", "drone", "kitebot", "whale", "ghost", "deckgun", "popbot", "clam", "turnip", "lampfly")


class Side(Course):
    """A course that knows which enemies and scenery go with its look."""

    def __init__(self, k, theme, h=20, floor=15):
        super().__init__(k, theme, h, floor, 7)
        foes = FOES.get(theme, "snail rollbot kitebot" if theme in HILLS else "opossum frog ant eagle").split()
        self.walk = [f for f in foes if f not in FLYING[1:]]
        self.fly = [f for f in foes if f in ("eagle", "gator", "drone", "kitebot", "whale", "ghost", "lampfly")] or ["eagle"]
        self.decor_ = [d for d in DECOR if d in self.t.stamps]
        self.n = self.m = 0

    def foe(self, dx, up=1):
        self.n += 1
        return self.put(self.walk[self.n % min(2, len(self.walk))], dx, up)

    def bird(self, dx, up=4):
        return self.put(self.fly[0], dx, up)

    def green(self, *spots):
        for dx in spots if self.decor_ else ():
            self.m += 1
            self.scenery(self.decor_[self.m % len(self.decor_)], dx)
        return self

    def end(self):
        self.flat(14).coins(2, 1, 4).green(1).put("flag", 10)
        return self.finish()


# ------------------------------------------------------------------ seen from the side
def first(k, t):
    c = Side(k, t)
    c.flat(16).put("fox", 3).green(5).coins(9, 1, 4)
    c.step(1).flat(9).foe(5).step(1).flat(9).row("block", 3, 3, 3).coins(3, 4, 3).step(-2)
    c.flat(8).coins(4, 1, 3).gap(2).coins(0, 3, 2).flat(12).foe(8).green(2)
    c.gap(3).coins(0, 3, 3).flat(8).put("heart", 3).put("checkpoint", 5)
    c.step(2).flat(8).foe(5).coins(1, 1, 3).step(-2).flat(10).put("spring", 3).coins(3, 5, 3, 1).green(6)
    return c.end()


def hills(k, t):
    c = Side(k, t, 24, 18)
    c.flat(12).put("fox", 3).coins(7, 1, 4).green(5)
    c.hill(3).flat(7).foe(4).coins(1, 1, 3).hill(-2).flat(5).coins(1, 1, 3)
    c.hill(4).flat(8).green(2).bird(5).hill(-3).flat(10).foe(3)
    c.gap(3).coins(0, 3, 3).flat(5).put("checkpoint", 2).hill(3).flat(6).foe(3).put("heart", 5)
    c.steep(-3).flat(6).coins(1, 1, 4).hill(2).flat(8).foe(5).green(1).hill(-4)
    return c.end()


def stones(k, t):
    c = Side(k, t, 20, 14)
    c.flat(11).put("fox", 3).coins(6, 1, 3).green(4)
    c.gap(14).island(2, 1, 4, 2).coins(2, 2, 4).island(8, 2, 4, 2).coins(8, 3, 4)
    c.flat(7).foe(4)
    c.gap(19).island(2, 1, 3, 2).island(7, 3, 4, 2).coins(7, 4, 4).island(13, 1, 4, 2).bird(10, 6)
    c.flat(8).put("checkpoint", 2).put("heart", 4).green(5)
    c.gap(11).put("lift", 4, 1).coins(3, 3, 5)
    c.flat(6).coins(1, 1, 3)
    c.gap(15).island(2, 2, 3, 2).put("gem", 3, 3).island(7, 1, 5, 2).foe(10, 2)
    return c.end()


def roads(k, t):
    """The high road has more coins, the low one more enemies."""
    c = Side(k, t, 24, 19)
    c.flat(14).put("fox", 3).green(5).coins(7, 1, 3)
    c.flat(64).island(0, 3, 4).island(6, 6, 12, 2).coins(8, 7, 8).island(21, 6, 10, 2).coins(22, 7, 6).island(34, 6, 13, 2)
    c.put("gem", 40, 7).bird(28, 9).put("heart", 45, 7).island(50, 6, 9, 2).coins(51, 7, 6)
    c.foe(12).foe(19).coins(24, 1, 4).foe(32).green(15, 36).foe(42).put("checkpoint", 47).row("block", 27, 3, 2).foe(56)
    return c.end()


def climb(k, t):
    c = Side(k, t, 64, 59)
    c.flat(24).put("fox", 3).green(6)
    at, way = (4, 10, 16), (1, 2, 1, 0)
    for i in range(16):
        x, up = at[way[i % 4]], 3 + 3 * i
        c.island(x, up, 6 if i in (5, 8, 11, 15) else 4)
        if i in (5, 11):
            c.foe(x + 3, up + 1)
        elif i == 8:
            c.put("checkpoint", x + 2, up + 1)
        elif i == 13:
            c.put("heart", x + 2, up + 1)
        elif i < 15:
            c.coins(x + 1, up + 1, 2)
    c.bird(6, 20).bird(14, 38).put("flag", at[way[15 % 4]] + 2, 49)
    return c.finish()


def cave(k, t):
    c = Side(k, t, 26, 18)
    m = c.mark()
    c.flat(12).put("fox", 3).coins(7, 1, 4)
    c.step(1).flat(6).foe(4).step(2).flat(8).coins(2, 1, 4).step(-2).flat(5)
    c.gap(3, True).coins(0, 3, 3).flat(9).foe(6).row("block", 3, 3, 3).put("gem", 4, 4)
    c.step(-2).flat(8).put("checkpoint", 3).put("heart", 5).step(-1).flat(9).foe(6)
    c.gap(8, True).island(2, 1, 4, 2).coins(2, 2, 4).flat(6).step(2).flat(7).bird(4, 4).step(2).flat(8).coins(2, 1, 4)
    c.flat(13).coins(1, 1, 4).put("flag", 9)
    ground = [min([y for y in range(c.h) if (x, y) in c.solid] or [c.floor]) for x in range(c.x)]
    if c.t.wall or "wtop" in c.t.role:
        c.cave(m)
    for x in range(c.x):                                    # the roof follows the ground, high enough to jump
        low = min(ground[max(0, x - 5):x + 6])
        for y in range(max(2, low - 7 - (x // 9 % 2))):
            c.solid.add((x, y))
    return c.finish()


def loops(k, t):
    c = Side(k, t, 28, 20)
    c.coin = "ring" if t in HILLS else "coin"
    c.flat(16, boost=(11, 12)).put("pango", 3).coins(6, 1, 4)
    c.loop().flat(10).coins(2, 1, 5).wave(1).flat(6).foe(4).wave(-1).flat(8).put("spring", 4).coins(4, 5, 4, 1)
    c.gap(4).flat(10, boost=(5, 6)).loop().flat(6).put("checkpoint", 3).dip(2).flat(8).foe(5)
    c.wave(1).flat(9, boost=(2, 3)).coins(3, 1, 4).gap(5).flat(8).wave(-1).flat(10, boost=(6, 7)).loop().flat(5)
    return c.end()


def boss(k, t):
    c = Side(k, t)
    c.flat(12).put("fox", 3).coins(7, 1, 3).green(5).step(1).flat(5).put("heart", 2).put("checkpoint", 3).step(-1)
    c.flat(28).island(5, 3, 4).island(18, 3, 4).put({"castle": "firedemon", "graveyard": "skull"}.get(t, "warmech"), 21)
    return c.finish()


# ------------------------------------------------------------------ seen from above
MARKS = {"P": "rpghero", "s": "slime", "m": "mole", "g": "orc", "c": "coin", "k": "key", "h": "heart", "|": "door", "*": "chest", "?": "villager", "$": "gem"}


def plan(text):
    def make(k, t):
        th, rows = k.theme(t), text.strip("\n").split("\n")
        w, h = max(map(len, rows)), len(rows)
        rows = [q.ljust(w, "#") for q in rows]
        clean = ["".join(" " if c in MARKS or c in "HT" else c for c in q) for q in rows]
        at = lambda x, y: 0 <= x < w and 0 <= y < h and clean[y][x] == ":"      # paths are two cells wide
        clean = ["".join(":" if c == " " and (at(x - 1, y) or at(x, y - 1) or at(x - 1, y - 1)) else c for x, c in enumerate(q)) for y, q in enumerate(clean)]
        m = paint(th, clean, {" ": "floor", "o": "block" if t == "dungeon" else "rock"})
        things = []
        for y, q in enumerate(rows):
            for x, c in enumerate(q):
                if c in "HT":
                    big = {"H": "House", "T": "Tree"} if t == "village" else {"H": "Statue", "T": "Boulder"}
                    if big[c] in th.stamps:
                        stamp(th, m, w, big[c], x, y + len(th.stamps[big[c]]) - 1, None)
                elif c in MARKS:
                    things.append(k.thing(MARKS[c], x, y, **({"text": "Hello! The treasure is in the south."} if c == "?" else {})))
        things.sort(key=lambda q: k.objects[q["o"]]["kind"] != "player")
        return {"w": w, "h": h, "map": m, "things": things}
    return make


# ------------------------------------------------------------------ shooters and fights
def waves(kinds, last=None, walls=False):
    """Flying to the right. kinds: one letter for each group, with ten tiles between them."""
    who = {"a": ("ufo1", [(0, 0), (2, 0), (4, 0)]), "v": ("ufo2", [(0, 0), (2, -2), (2, 2)]), "l": ("alien", [(0, -2), (0, 2)]),
           "o": ("mine", [(0, -3), (3, 0), (0, 3)]), "p": ("power", [(0, 0)]), "h": ("heart", [(0, 0)])}

    def make(k, t):
        w, h = 28 + 10 * len(kinds) + 16, 13
        rows = [[" "] * w for _ in range(h)]
        for x in range(w) if walls else ():
            up = 1 + (0 if x < 16 or x > w - 24 else (x // 10) % 3)
            low = 1 + (0 if x < 16 or x > w - 24 else (x // 10 + 1) % 3)
            for y in range(h):
                if y < up or y >= h - low:
                    rows[y][x] = "#"
        m = paint(k.theme(t), ["".join(q) for q in rows]) if walls else [0] * (w * h)
        things = [k.thing("ship", 3, 6)]
        for i, c in enumerate(kinds):
            mid = 6 + (0, -1, 1)[i % 3]
            things += [k.thing(who[c][0], 22 + 10 * i + dx, mid + dy) for dx, dy in who[c][1]]
        things = [q for q in things if rows[q["y"]][q["x"]] == " "]
        if last:
            things.append(k.thing(last, w - 6, 7))
        return {"w": w, "h": h, "map": m, "things": things}
    return make


def climbing(kinds, last=None):
    """The same, flying up."""
    who = {"a": ("ufo1", [(0, 0), (3, -1), (6, -2)]), "v": ("ufo2", [(0, 0), (-3, -2), (3, -2)]), "u": ("ufo3", [(0, 0)]),
           "o": ("mine", [(-5, 0), (0, -2), (5, 0)]), "p": ("power", [(0, 0)]), "h": ("heart", [(0, 0)])}

    def make(k, t):
        w, h = 20, 30 + 8 * len(kinds) + (12 if last else 0)
        things = [k.thing("jet", 9, h - 3)]
        for i, c in enumerate(kinds):
            mid = 9 + (0, -3, 3)[i % 3] * (c not in "ov") - 3 * (c == "a")
            things += [k.thing(who[c][0], mid + dx, h - 16 - 8 * i + dy) for dx, dy in who[c][1]]
        if last:
            things.append(k.thing(last, 9, 8))
        return {"w": w, "h": h, "map": [0] * (w * h), "things": things}
    return make


def street(groups, chief=False):
    def make(k, t):
        k.tiles.append({"name": "Invisible wall", "type": "solid", "px": "0" * 256, "pal": 0})
        wall, w, h = len(k.tiles) - 1, 16 + 14 * len(groups), 13
        things = [k.thing("brawler", 3, 10), k.thing("heart", w // 2 + 3, 10)]
        for g, n in enumerate(groups):
            x = 14 + 14 * g
            things += [k.thing("punk", x + i * 3, (9, 11, 8)[i]) for i in range(n)] + [k.thing("barrel", x - 5, 8), k.thing("coin", x + 7, 10)]
        if chief:
            things.append(k.thing("bigrhino", w - 6, 10))
        return {"w": w, "h": h, "map": [wall] * (w * 6) + [0] * (w * (h - 6)), "things": things}
    return make


# ------------------------------------------------------------------ world maps


def island(text):
    def make(k, t):
        rows, spots, things = text.strip("\n").split("\n"), {}, []
        for y, q in enumerate(rows):
            spots.update({c: (x, y) for x, c in enumerate(q) if c in "12345P"})
        clean = ["".join(":" if c in "12345P" else c for c in q) for q in rows]
        m = paint(k.theme(t), clean, {" ": "floor", "h": "hut", "T": "town", ";": "grass2"})
        things.append(k.thing("faune", *spots.pop("P")))
        things += [k.thing("mappoint", *spots[c], to=int(c) - 1) for c in sorted(spots)]
        return {"w": len(rows[0]), "h": len(rows), "map": m, "things": things}
    return make


def rolled(make, seed, *more):                              # what the random levels build, always from the same number
    return lambda k, t: make(k, random.Random(seed), t, *more)


ALL = [
    ("first", "platformer", "First steps", "Short and easy: a few steps, two gaps and a spring.", first),
    ("hills", "platformer", "Rolling hills", "Slopes up and down, with room to run.", hills),
    ("stones", "platformer", "Stepping stones", "Islands in the air and a lift. Mind the gaps.", stones),
    ("roads", "platformer", "Two roads", "A high road with coins and a low road with enemies.", roads),
    ("climb", "platformer", "The climb", "Straight up. The goal is at the top.", climb),
    ("cave", "platformer", "Cave", "A roof over the whole level, spikes in the holes.", cave),
    ("loops", "platformer", "Loops and speed", "For a fast runner: loops, waves and boosts.", loops),
    ("boss", "platformer", "Boss fight", "A short walk, then the boss.", boss),
    ("village", "topdown", "Village", "Houses, paths and a pond.", plan(VILLAGE)),
    ("lake", "topdown", "Island in the lake", "Walk around the water to the treasure.", plan(LAKE)),
    ("rooms", "topdown", "Rooms and a key", "Six rooms. The key opens the last one.", plan(ROOMS)),
    ("arena", "topdown", "Arena", "One big room, full of enemies.", plan(ARENA)),
    ("space", "shooter", "Open space", "Groups of enemies and a warship at the end.", waves("aavplvaohlvap", "battleship")),
    ("tunnel", "shooter", "Tunnel", "Rock above and below.", waves("aapvolhavolpva", "warship", True)),
    ("dash", "shooter", "Straight to the boss", "Power up, then the big one.", waves("aphp", "warship")),
    ("patrol", "shootup", "Patrol", "Enemies in calm rows.", climbing("aavpaavhuavpva")),
    ("mines", "shootup", "Mine field", "Steer between the mines.", climbing("opovohouovpov")),
    ("ace", "shootup", "Boss in the sky", "Four groups and a boss.", climbing("apvahp", "steelbird")),
    ("street", "brawl", "Main street", "Three groups, one after the other.", street((1, 2, 3))),
    ("walk", "brawl", "Long walk", "Six groups. Save your strength.", street((1, 2, 2, 3, 2, 3))),
    ("chief", "brawl", "The big boss", "Two groups, then the leader.", street((2, 2, 0), True)),
    ("gentle", "race", "Gentle road", "Few turns, seen from above.", rolled(randomlevel.race, 3, 1, "redcar")),
    ("winding", "race", "Winding road", "Longer, with more turns.", rolled(randomlevel.race, 12, 3, "redcar")),
    ("coast3d", "race", "3D road", "Seen from behind the car.", rolled(randomlevel.race3d, 4, 1, "racer")),
    ("long3d", "race", "Long 3D road", "Seen from behind, with many turns.", rolled(randomlevel.race3d, 9, 3, "racer")),
    ("small", "sport", "Small match", "Four on each side, on a small field.", rolled(randomlevel.match, 0, 2, "bluefoot")),
    ("full", "sport", "Full match", "Five on each side, on a big field.", rolled(randomlevel.match, 1, 2, "bluefoot")),
    ("island", "map", "Island", "Four places, across a bridge.", island(ISLAND)),
    ("trail", "map", "Trail", "Five places along a winding path.", island(TRAIL)),
]
LOOKS = {"platformer": "meadow", "topdown": "village", "shooter": "spacebase", "race": "road", "sport": "pitch", "map": "worldmap"}


def names():
    return [{"id": i, "mode": mode, "name": name, "about": about} for i, mode, name, about, _ in ALL]


def make(id, theme=None):
    """The parts and the level, the way randomlevel.make gives them."""
    _, mode, name, _, build = next(q for q in ALL if q[0] == id)
    k = Kit()
    p = build(k, theme or LOOKS.get(mode))
    if "mode" not in p:
        p = templates.level(k, name, mode, 0, p, {"shootup": "space"}.get(mode), **({"scroll": .75} if mode == "shooter" else {}),
                            parallax="fixed" if mode in ("topdown", "map") else "full" if mode == "brawl" else "medium")
    return {"palettes": k.palettes, "tiles": k.tiles, "walls": k.walls, "sprites": k.sprites, "objects": k.objects, "pictures": k.pictures, "level": p}
