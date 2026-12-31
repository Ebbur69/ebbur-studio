"""The "Random level" button: a whole level, finished and possible to beat, to play or to build on."""
import random

import maze
import templates
from library import Course, Kit, data, paint, stamp

FOES = {"meadow": "opossum frog ant eagle", "jungle": "frog ant opossum gator", "ice": "opossum slime eagle", "graveyard": "ghoul hellhound ghost",
        "canyon": "opossum ant eagle", "lava": "hellhound slime drone", "castle": "ghoul hellhound ghost", "temple": "ghoul slime gator",
        "cave": "slime ant ghost", "spacebase": "crawler slime drone", "neoncity": "cop crawler drone", "factory": "crawler cop drone",
        "coast": "rollbot popbot kitebot", "neon": "rollbot popbot bombot kitebot",
        "works": "snail rollbot bombot kitebot", "sky": "deckgun popbot whale", "frost": "penguin snowbot kitebot", "grotto": "snail popbot clam kitebot",
        "gardens": "bloomer turnip lampfly"}
PICTURES = {"spacebase": "space", "neoncity": "neoncity", "cave": "canyon", "temple": "jungle", "coast": "coast", "neon": "neon",
            "works": "works", "sky": "sky", "frost": "frost", "grotto": "grotto", "gardens": "gardens"}
SONGS = {"ice": 9, "cave": 8, "lava": 6, "castle": 6, "factory": 6, "neoncity": 7, "spacebase": 2, "graveyard": 8, "temple": 8, "coast": 0, "neon": 6,
         "works": 7, "sky": 2, "frost": 9, "grotto": 8, "gardens": 0}
DECOR = ("Tree", "Bush", "Rock", "Mushrooms", "Statue", "Stone", "Pillar", "Sign", "Banner",
         "Palm tree", "Pinwheel flower", "Striped bush", "Shell", "Star sign", "Bubble tank", "Speakers",
         "Oil derrick", "Oil drums", "Valve", "Flare stack", "Pennant", "Wind sock", "Cargo", "Railing", "Snowy pine", "Lantern", "Ice spikes",
         "Snow pile", "Giant mushroom", "Tall mushroom", "Little mushrooms", "Glow crystals", "Glow lamp")


def side(k, r, theme, hard, hero, fast):
    c = Course(k, theme, 26, 18, r.randrange(1 << 30))
    if theme in ("coast", "neon", "works", "sky", "frost", "grotto"):
        c.coin = "ring"
    foes = [f for f in FOES[theme].split() if f not in ("ghost",) or hard > 1]
    flying = [f for f in foes if f in ("eagle", "gator", "drone", "kitebot", "whale", "lampfly")]
    walking = [f for f in foes if f not in flying] or foes
    decor = [d for d in DECOR if d in c.t.stamps]
    plank = "plank" in c.t.role

    def foe(dx, up=1):
        c.put(r.choice(walking), dx, up)

    def field():
        n = r.randint(8, 13)
        c.flat(n).coins(3, 1, r.randint(2, 5))
        if decor:
            c.scenery(r.choice(decor), r.randint(1, max(1, n - 6)))
        if r.random() < .35 + hard * .15:
            foe(n - 3)

    def hole():
        c.gap(r.randint(2, 3) + (2 if fast else 0), hard > 1 and r.random() < .5)
        c.coins(0, 3, 2)
        c.flat(5)

    def bridge():
        c.bridge(r.randint(5, 8)).coins(1, 1, 4)
        c.flat(4)

    def hills():
        n = r.randint(1, 3)
        up = c.floor > 12
        c.hill(n if up else -n)
        c.coins(1, 2, 3)
        c.flat(r.randint(4, 7))
        if r.random() < .5:
            foe(3)

    def stairs():
        up = 1 if c.floor > 13 else -1
        for _ in range(r.randint(2, 4)):
            c.step(up).flat(3)
        c.coins(0, 1, 2)
        c.flat(4)

    def islands():
        n = r.randint(12, 16)
        c.flat(n)
        c.island(2, 3, 4).coins(2, 4, 4)
        c.island(8, 5, 4).coins(8, 6, 3, id="gem" if r.random() < .4 else None)
        if hard > 1:
            foe(9, 6)
        foe(n - 2)

    def treasure():
        c.flat(10).row("block", 3, 4, 4).coins(3, 5, 4)
        c.put(r.choice(("coinblock", "crackblock", "heartblock")), 5, 7)
        foe(8)

    def air():
        c.flat(10).coins(2, 3, 5)
        c.put(r.choice(flying or walking), 7, 4 if flying else 1)

    def spring():
        c.flat(9).put("spring", 3).coins(3, 5, 4, 1)
        c.island(5, 6, 4).put("gem", 7, 7)

    def loop():
        c.flat(8, boost=(3, 4)).loop().flat(6).coins(1, 1, 4)

    def waves():
        n = 1 if c.floor > 13 else -1
        c.wave(n).flat(3).wave(-n).flat(4)
        foe(2)

    def dips():
        c.dip(2).coins(1, 0, 3, 3)
        c.flat(5)

    def lift():
        if fast:
            return hole()
        c.gap(7).put("lift", 2, 1).coins(1, 3, 4)
        c.flat(5)

    c.flat(8).put(hero, 3)
    pieces = [field, field, hole, hills, islands, treasure, air, spring, stairs]
    pieces += [loop, loop, waves, waves, dips] if fast else ([lift] + ([bridge] if plank else []))
    n = {1: 9, 2: 13, 3: 17}[hard] + (4 if fast else 0)
    last = None
    for i in range(n):
        f = r.choice([q for q in pieces if q is not last])
        f()
        last = f
        if i == n // 2:
            c.flat(5).put("checkpoint", 2)
            c.put("heart", 3)
    c.flat(12).coins(1, 1, 5).put("flag", 8)
    p = c.finish()
    coins = [i for i, t in enumerate(p["things"]) if t["o"] == k.object(c.coin)]
    extra = len(p["things"]) - 90
    if extra > 0:                                           # a level holds 99 things
        drop = {coins[i * len(coins) // extra] for i in range(extra)}
        p["things"] = [t for i, t in enumerate(p["things"]) if i not in drop]
    pic = PICTURES.get(theme, theme if theme in data()["pictures"] else "sunset")
    return templates.level(k, "Random level", "platformer", 0 if not fast else 2, p, pic) | {"music": SONGS.get(theme, 2 if fast else 0)}


def rooms(k, r, theme, hard, hero):
    """Rooms with openings between them. The key is always on the near side of the locked door."""
    t = k.theme(theme)
    cols, lines, rw, rh = 3 + (hard > 1), 2 + (hard > 2), 11, 9
    w, h = cols * rw + 3, lines * rh + 3
    rows = [["#"] * w for _ in range(h)]
    where = lambda c: (2 + c[0] * rw, 2 + c[1] * rh)
    for a in range(cols):
        for b in range(lines):
            x, y = where((a, b))
            for j in range(y, y + rh - 2):
                for i in range(x, x + rw - 2):
                    rows[j][i] = " "
    start = (0, r.randrange(lines))
    seen, stack, far, parent = {start: 0}, [start], start, {}
    while stack:                                            # one way to every room
        c = stack[-1]
        near = [q for q in ((c[0] + 1, c[1]), (c[0] - 1, c[1]), (c[0], c[1] + 1), (c[0], c[1] - 1))
                if 0 <= q[0] < cols and 0 <= q[1] < lines and q not in seen]
        if not near:
            stack.pop()
            continue
        q = r.choice(near)
        seen[q], parent[q] = seen[c] + 1, c
        stack.append(q)
    leaves = [c for c in seen if c not in parent.values()] or [max(seen, key=seen.get)]
    goal = max(leaves, key=seen.get)
    lock = None
    for q, c in parent.items():
        (x, y), (u, v) = where(min(q, c)), where(max(q, c))
        width = 1 if q == goal else 2
        for i in range(width):
            for d in (2, 1):
                if u > x:
                    rows[y + 3 + i][u - d] = " "
                else:
                    rows[v - d][x + 4 + i] = " "
        if q == goal:
            lock = (u - 1, y + 3) if u > x else (x + 4, v - 1)
    things, free = [], {}
    for c in seen:
        x, y = where(c)
        cells = [(i, j) for i in range(x + 1, x + rw - 3) for j in range(y + 1, y + rh - 3) if abs(i - x - 4) > 1 and j != y + 3 and j != y + 4]
        r.shuffle(cells)
        free[c] = cells
        for _ in range(r.randint(0, 3)):
            i, j = cells.pop()
            rows[j][i] = "B" if theme == "dungeon" else "o"
    m = paint(t, ["".join(q) for q in rows], {" ": "floor"})
    x, y = where(start)
    things.append(k.thing(hero, x + 4, y + 3))
    x, y = where(goal)
    things += [k.thing("chest", x + 4, y + 4 if lock[1] < y else y + 3), k.thing("door", *lock)]
    side_ = [c for c in seen if c not in (start, goal)]
    keep = max(side_, key=lambda c: (c in leaves, r.random()))
    things.append(k.thing("key", *free[keep].pop()))
    foes = ["slime", "mole"] + (["orc"] if hard > 1 else []) + (["mage"] if hard > 2 else [])
    for c in seen:
        for _ in range(r.randint(2, 4)):
            things.append(k.thing("coin", *free[c].pop()))
        if c != start:
            for _ in range(r.randint(1, 1 + hard) if c != keep else hard):
                things.append(k.thing(r.choice(foes), *free[c].pop()))
    things.append(k.thing("heart", *free[r.choice(side_)].pop()))
    return templates.level(k, "Random level", "topdown", 8 if theme == "dungeon" else 1,
                           {"w": w, "h": h, "map": m, "things": things}, parallax="fixed")


def crates(k, r, hard):
    """The crates start on their places and are pulled away, so there is always a way back."""
    t = k.theme("warehouse")
    w, h = 20, 13
    count, iw, ih = hard + 1, 7 + hard, 5 + hard
    best = None
    for _ in range(60):
        ox, oy = (w - iw) // 2, (h - ih) // 2
        floor = {(x, y) for x in range(ox, ox + iw) for y in range(oy, oy + ih)}
        for _ in range(iw * ih // 9):
            floor.discard((r.randrange(ox + 1, ox + iw - 1), r.randrange(oy + 1, oy + ih - 1)))
        cells = sorted(floor)
        spots = r.sample(cells, count)
        box, me = list(spots), r.choice([c for c in cells if c not in spots])

        def reach():
            seen, todo = {me}, [me]
            while todo:
                x, y = todo.pop()
                for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                    if q in floor and q not in box and q not in seen:
                        seen.add(q)
                        todo.append(q)
            return seen

        for _ in range(40 * count):
            at, moves = reach(), []
            for i, (x, y) in enumerate(box):
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    a, b = (x + dx, y + dy), (x + 2 * dx, y + 2 * dy)
                    if a in at and b in floor and b not in box:
                        moves.append((i, a, b))
            if not moves:
                break
            i, box[i], me = r.choice(moves)
        if len(reach()) + count < len(floor):               # a corner nobody can get to looks like a mistake
            continue
        score = sum(min(abs(a - c) + abs(b - d) for c, d in spots) for a, b in box) - 5 * len(set(box) & set(spots))
        if best is None or score > best[0]:
            best = score, floor, spots, box, me
    if best is None:
        return crates(k, r, hard)
    _, floor, spots, box, me = best
    near = lambda x, y: any((a, b) in floor for a in (x - 1, x, x + 1) for b in (y - 1, y, y + 1))
    m = paint(t, ["".join("F" if (x, y) in floor else "#" if near(x, y) else ";" for x in range(w)) for y in range(h)])
    things = [k.thing("sokoban", *me)] + [k.thing("spot", *c) for c in spots] + [k.thing("crate", *c) for c in box]
    return templates.level(k, "Random level", "topdown", 11, {"w": w, "h": h, "map": m, "things": things}, parallax="fixed")


def space(k, r, theme, hard, hero):
    t = k.theme(theme)
    w, h = 100 + 40 * hard, 13
    rows, floor, roof = [[" "] * w for _ in range(h)], 1, 1
    for x in range(w):
        if x % 8 == 0:
            floor, roof = (max(1, min(3, q + r.choice((-1, 0, 1)))) if 24 < x < w - 24 else 1 for q in (floor, roof))
        for i in range(floor):
            rows[h - 1 - i][x] = "#"
        for i in range(roof):
            rows[i][x] = "#"
    p = {"w": w, "h": h, "map": paint(t, ["".join(q) for q in rows])}
    p["things"] = [k.thing(hero, 3, 6), k.thing("power", 26, 6), k.thing("heart", w // 2, 6)]
    k.objects[k.object("turret")].update(range=18, sound=8, stomp=False, health=2)
    for x in range(20, w - 22, 8 - hard):
        kind = r.choice(["ufo1", "ufo1", "ufo2", "alien", "mine"])
        for i in range(3 if kind == "ufo1" else 1):
            p["things"].append(k.thing(kind, x + i * 2, r.randrange(5, 9)))
    for x in range(36, w - 24, 22 - 4 * hard):
        p["things"].append(k.thing("turret", x, next(y for y in range(h - 1, 0, -1) if rows[y][x] == " ")))
    boss = r.choice(("battleship", "warship"))
    k.objects[k.object(boss)]["lastboss"] = True
    p["things"].append(k.thing(boss, w - 6, 7))
    return templates.level(k, "Random level", "shooter", 2, p, "space", scroll=0.75, parallax="slow")


def sky(k, r, hard, hero):
    w, h = 20, 110 + 40 * hard
    things = [k.thing(hero, 9, h - 3), k.thing("power", 9, h - 20)] + [k.thing("heart", r.randrange(4, 15), y) for y in range(h // 2, 20, -60)]
    for y in range(h - 14, 10, -(8 - hard)):
        kind = r.choice(["ufo1", "ufo1", "ufo2", "ufo2", "ufo3", "mine"])
        x = r.randrange(3, 14)
        for i in range({"ufo1": 3, "ufo2": 2}.get(kind, 1)):
            things.append(k.thing(kind, min(17, x + i * 3), y - i))
        if len(things) > 94:
            break
    return templates.level(k, "Random level", "shootup", 6, {"w": w, "h": h, "map": [0] * (w * h), "things": things},
                           r.choice(("space", "ocean", "alienworld")), scroll=1, parallax="slow")


def street(k, r, hard, hero):
    k.tiles.append({"name": "Invisible wall", "type": "solid", "px": "0" * 256, "pal": 0})
    wall, w, h = len(k.tiles) - 1, 40 + 14 * hard, 13
    things = [k.thing(hero, 3, 10), k.thing("heart", w // 2, 10)]
    for g, x in enumerate(range(13, w - 8, 12)):
        for i in range(min(3, 1 + r.randint(0, 1) + (hard > 1) * (g > 0))):
            things.append(k.thing("punk", x + i * 3, (9, 11, 8)[i]))
        things.append(k.thing("coin", x - 5, r.randrange(8, 12)))
    return templates.level(k, "Random level", "brawl", 7, {"w": w, "h": h, "map": [wall] * (w * 6) + [0] * (w * (h - 6)), "things": things},
                           r.choice(("street", "neoncity", "town")), parallax="full")


def race(k, r, theme, hard, hero):
    p, lefts = templates.road(k.theme(theme), r.randrange(1 << 30), 170 + 28 * hard)
    h, x = p["h"], lefts[-1]
    p["things"] = [k.thing(hero, x + 5, h - 3)] + [k.thing(c, x + dx, h - y) for c, dx, y in (("taxi", 2, 3), ("viper", 2, 7), ("police", 5, 7), ("pickup", 2, 11))]
    return templates.level(k, "Random level", "race", 2, p, sky="#246d00", need=4 - hard, parallax="fixed")


def race3d(k, r, theme, hard, hero):
    look, picture, side_ = r.choice((("snow", "ice", ("roadsnowfir", "roadsnowman")),) if theme == "snowroad" else (
        ("grass", "ocean", ("roadpalm", "roadtree", "roadboard")), ("night", "sunset", ("roadtower", "roadsign")),
        ("desert", "canyon", ("roaddead", "roadcliff")), ("beach", "ocean", ("roadpalm", "roadhouse"))))
    p, lefts = templates.drive(k.theme(theme), r.randrange(1 << 30), 500 + 110 * hard, 8, 3 + 2 * hard)
    h = p["h"]
    things = [k.thing(hero, lefts[-5] + 5, h - 5)]
    for car, x, y in (("coupegreen", 1, 5), ("coupeblue", 5, 11), ("coupegreen", 1, 11), ("coupeyellow", 5, 17), ("coupeblue", 1, 17)):
        things.append(k.thing(car, lefts[h - y] + x, h - y))
    things += [k.thing("roadfinish", lefts[10] - 2, 10), k.thing("roadfinish", lefts[10] + 9, 10)]
    for i in range(74):
        y = 16 + (h - 24) * i // 74
        things.append(k.thing(r.choice(side_), lefts[y] - r.choice((2, 2, 3)) if i % 2 else lefts[y] + 8 + r.choice((1, 1, 2)), y))
    p["things"] = things
    return templates.level(k, "Random level", "race", 9 if look == "snow" else 5, p, picture, need=4 - hard, parallax="fixed",
                           camera="3d", road=look, hills=r.choice(("small", "big")))


def match(k, r, theme, hard, hero):
    ball = {"pitch": "football", "rink": "puck", "court": "basketball"}[theme]
    w, h, n = r.choice(((44, 22, 4), (36, 20, 3)))
    p, mid = templates.field(k.theme(theme), w, h), h // 2
    spots = [(2, mid), (12, mid - 4), (12, mid + 4), (17, mid - 6)][:n]
    mate, rival = ("blueice", "redice") if theme == "rink" else ("bluemate", "redrival")
    p["things"] = [k.thing("blueskater" if theme == "rink" and hero == "bluefoot" else hero, w // 2 - 3, mid)] + [k.thing(mate, x, y) for x, y in spots] + \
                  [k.thing(rival, w - 1 - x, y) for x, y in spots] + ([k.thing(rival, w // 2 + 3, mid)] if hard > 1 else []) + [k.thing(ball, w // 2, mid)]
    return templates.level(k, "Random level", "sport", 10, p, sky="#246d00", need=1 + hard, time=60 + 30 * hard, parallax="fixed")


HEROES = {"platformer": "fox", "fast": "pango", "topdown": "rpghero", "maze": "rpghero", "puzzle": "sokoban", "shooter": "ship", "shootup": "jet",
          "brawl": "brawler", "race": "redcar", "race3d": "racer", "sport": "bluefoot"}
THEMES = {"platformer": list(FOES), "fast": list(FOES), "topdown": ["village", "dungeon"], "maze": ["dungeon"], "puzzle": ["warehouse"],
          "shooter": ["spacebase", "cave", "factory"], "shootup": [], "brawl": [], "race": ["road", "snowroad"],
          "race3d": ["road", "snowroad"], "sport": ["pitch", "rink", "court"]}


def make(kind, theme=None, hard=2, seed=None, floors=3, battle=None, out=False):
    """What the library's parts look like, plus "level" (a maze has "levels", one for each floor). The same seed gives the same level."""
    if kind not in HEROES:
        raise KeyError(kind)
    seed = random.randrange(1000000) if seed is None else int(seed)
    r, k, hard = random.Random(seed), Kit(), max(1, min(3, int(hard)))
    if theme not in THEMES[kind]:
        theme = r.choice(THEMES[kind]) if THEMES[kind] else None
    hero = HEROES[kind]
    k.object(hero)
    level = {"platformer": lambda: side(k, r, theme, hard, hero, False), "fast": lambda: side(k, r, theme, hard, hero, True),
             "topdown": lambda: rooms(k, r, theme, hard, hero), "maze": lambda: maze.make(k, r, theme, hard, hero, floors, battle, out), "puzzle": lambda: crates(k, r, hard),
             "shooter": lambda: space(k, r, theme, hard, hero), "shootup": lambda: sky(k, r, hard, hero),
             "brawl": lambda: street(k, r, hard, hero), "race": lambda: race(k, r, theme, hard, hero),
             "race3d": lambda: race3d(k, r, theme, hard, hero), "sport": lambda: match(k, r, theme, hard, hero)}[kind]()
    return {"palettes": k.palettes, "tiles": k.tiles, "walls": k.walls, "sprites": k.sprites, "objects": k.objects, "pictures": k.pictures,
            **({"levels": level} if kind == "maze" else {"level": level}), "seed": seed}
