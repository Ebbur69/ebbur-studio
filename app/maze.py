"""A maze with several floors, seen from above. Stairs lead both ways, and the treasure lies on the last floor."""
import templates                                    # the two use each other
from library import paint


def grid(r, cols, lines, loops):
    """Ways between the cells: one way to every cell, and then some walls taken out so that not every wrong turn is a dead end."""
    cells, open_ = [(a, b) for b in range(lines) for a in range(cols)], set()
    beside = lambda c: [q for q in ((c[0] + 1, c[1]), (c[0] - 1, c[1]), (c[0], c[1] + 1), (c[0], c[1] - 1)) if q in all_]
    all_ = set(cells)
    seen, stack = {cells[0]}, [cells[0]]
    while stack:
        near = [q for q in beside(stack[-1]) if q not in seen]
        if not near:
            stack.pop()
            continue
        q = r.choice(near)
        open_.add(frozenset((stack[-1], q)))
        seen.add(q)
        stack.append(q)
    ways = lambda c: [q for q in beside(c) if frozenset((c, q)) in open_]
    ends = [c for c in cells if len(ways(c)) == 1]
    r.shuffle(ends)
    far = lambda c: _far(c, ways)
    first = ends[0]
    last = max(ends[1:], key=far(first).get)
    if ways(last)[0][1] > last[1]:                                # a door below the treasure would hide it
        return grid(r, cols, lines, loops)
    loops = min(loops, (len(ends) - 1) // 2)
    for c in ends[1:]:
        if loops and c != last and len(ways(c)) == 1:
            q = r.choice([q for q in beside(c) if q != last and q != first and q not in ways(c)] or [None])
            if q:
                open_.add(frozenset((c, q)))
                loops -= 1
    return ways, first, last, far(first)


def _far(c, ways):
    """How many steps it is to every cell."""
    out, todo = {c: 0}, [c]
    for c in todo:
        for q in ways(c):
            if q not in out:
                out[q] = out[c] + 1
                todo.append(q)
    return out


def floor(k, r, t, theme, hard, hero, n, floors, fights, out):
    """One floor. n = 0 is the first one, where the player begins. out: it can be left the way one came."""
    cols, lines = 6 + hard + r.randint(0, 1), 4 + hard
    ways, first, last, far = grid(r, cols, lines, hard)
    w, h = cols * 3 + 3, lines * 3 + 4
    where = lambda c: (2 + c[0] * 3, 2 + c[1] * 3)
    rows = [["#"] * w for _ in range(h)]
    bottom, lock = n == floors - 1, None
    for c in far:
        x, y = where(c)
        for i in (0, 1):
            for j in (0, 1):
                rows[y + j][x + i] = " "
            for q in ways(c):
                if q[0] > c[0]:
                    rows[y + i][x + 2] = " "
                elif q[1] > c[1]:
                    rows[y + 2][x + i] = " "
    things = []
    x, y = where(first)
    if n or out:
        things.append(k.thing("stairsup", x + .5, y + 1, to=n - 1 if n else -2))
        a, b = where(ways(first)[0])
        things.append(k.thing(hero, a, b + 1))
    else:
        things.append(k.thing(hero, x, y + 1))
    ends = [c for c in far if len(ways(c)) == 1 and c not in (first, last)]
    halls = [c for c in far if c not in ends and c not in (first, last)]
    r.shuffle(ends)
    r.shuffle(halls)
    x, y = where(last)
    if not bottom:
        things.append(k.thing("stairsdown", x + .5, y + 1, to=n + 1))
    else:
        q = ways(last)[0]
        things.append(k.thing("chest", x + (q[0] < last[0]), y + 1, **({"to": -2} if out else {})))
        if q[1] == last[1]:                                       # the way in is one step wide: that is where the door stands
            lock = (x + 2 if q[0] > last[0] else x - 1, y + 1)
            rows[y][lock[0]] = "#"
        else:
            lock = (x, y + 2 if q[1] > last[1] else y - 1)
            rows[lock[1]][x + 1] = "#"
        things.append(k.thing("door", *lock))
        keep = max(ends or halls, key=far.get)
        for l in (ends, halls):
            if keep in l:
                l.remove(keep)
        a, b = where(keep)
        things.append(k.thing("key", a, b + 1))
        a, b = where(q)                                           # somebody stands in front of the treasure
        boss = k.thing("mage" if hard > 2 else "orc", a, b + 1)
        if q in halls:
            halls.remove(q)
        things.append(boss)
    for i, c in enumerate(ends):                                  # something waits at the end of every wrong way
        a, b = where(c)
        if i == 0 and n % 2 == 0:
            things.append(k.thing("heart", a, b + 1))
        else:
            things += [k.thing("coin", a + p, b + s) for p, s in ((0, 0), (1, 0), (0, 1), (1, 1))]
    for c in halls[:cols]:
        a, b = where(c)
        things.append(k.thing("coin", a + r.randint(0, 1), b + r.randint(0, 1)))
    if not fights:
        foes = ["slime", "mole"] + (["orc"] if n or hard > 1 else []) + (["mage"] if n > 1 else [])
        for c in [c for c in halls[cols:] + halls[:cols] if far[c] > 2][:3 + hard * 2 + n]:
            a, b = where(c)
            things.append(k.thing(r.choice(foes), a, b + 1))
    if theme == "dungeon":
        for c in halls[cols:cols + 3]:                            # a fire in a corner, never in the way
            a, b = where(c)
            if not any(q[1] < c[1] for q in ways(c)) and not any(q[0] < c[0] for q in ways(c)):
                rows[b][a] = "B"
    return templates.level(k, "Maze, floor %d" % (n + 1), "topdown", 8 if theme == "dungeon" else 1,
                           {"w": w, "h": h, "map": paint(t, ["".join(q) for q in rows], {" ": "floor" if theme == "dungeon" else None}), "things": things}, parallax="fixed")


def wild(battle, n, floors, hard):
    """Who can turn up on this floor (numbers of the game's own creatures): the weak ones first, stronger further down."""
    all_ = battle["creatures"]
    mine = {t.get("c") for t in battle.get("team") or []}
    power = lambda i: sum(int(all_[i].get(q) or 0) for q in ("hp", "att", "def"))
    who = [i for i in range(len(all_)) if not all_[i].get("hero") and i not in mine]
    who = [i for i in who if all_[i].get("catch")] or who
    who.sort(key=power)
    level = max([int(t.get("level") or 5) for t in battle.get("team") or []] or [5])
    span = max(1, len(who) - 3)
    at = min(len(who) - 1, n * span // max(1, floors - 1)) if who else 0
    lo = max(1, min(48, level - 3 + hard + n * 2))
    return {"picture": battle.get("picture", -1), "chance": 5 + hard, "everywhere": True, "max": min(3, 1 + (n + hard) // 2),
            "list": [{"c": c, "lo": lo, "hi": lo + 2, "weight": 30 - 8 * i} for i, c in enumerate(who[max(0, min(at, len(who) - 3)):][:3])]}


def boss(battle, floors, hard):
    all_ = battle["creatures"]
    mine = {t.get("c") for t in battle.get("team") or []}
    who = [i for i in range(len(all_)) if i not in mine and not all_[i].get("hero")]
    if not who:
        return []
    strong = max(who, key=lambda i: (not all_[i].get("catch"), sum(int(all_[i].get(q) or 0) for q in ("hp", "att", "def"))))
    level = max([int(t.get("level") or 5) for t in battle.get("team") or []] or [5])
    return [{"c": strong, "level": min(50, level + hard + floors * 2)}]


def own(k, l, id, **change):
    """This level gets its own copy of an object of the catalog, so that those in the rest of the game stay as they are."""
    n = k.object(id)
    o = dict(k.objects[n], **change)
    o.pop("lib", None)
    k.objects.append(o)
    for t in l["things"]:
        if t["o"] == n:
            t["o"] = len(k.objects) - 1


def make(k, r, theme, hard, hero, floors, battle=None, out=False):
    """Levels that belong together; "to" counts from the first of them, and -2 is the level that leads here. With turn-based battles the creatures live here."""
    floors, t = max(2, min(8, int(floors))), k.theme(theme)
    fights = bool(battle and battle.get("on") and battle.get("creatures"))
    levels = [floor(k, r, t, theme, hard, hero, n, floors, fights, out) for n in range(floors)]
    if out:                                                       # the treasure does not end the game, it leads home
        own(k, levels[-1], "chest", name="Treasure of the maze", secret=True)
    if fights:
        for n, l in enumerate(levels):
            l["wild"] = wild(battle, n, floors, hard)
        troop = boss(battle, floors, hard)
        if troop:                                                 # its own kind of thing, so that the game's other enemies stay as they are
            own(k, levels[-1], "mage" if hard > 2 else "orc", name="Keeper of the maze", kind="enemy_stand", shoots=False, troop=troop)
    return levels


def under(k, battle, r):
    """The old well of the "Treasure Quest" template: two floors, and what its battles can do: things to wear, a move together, rest."""
    vest, staff, charm = k.object("chainvest"), k.object("staff"), k.object("charm")
    battle["creatures"][0]["hero"] = True
    battle.update(worn=True, shopHelp=True, rest=True, combos=[{"who": [0, 1], "m": 3}], gear=[
        {"obj": vest, "who": -1, "att": 0, "def": 4, "slot": "armour"}, {"obj": staff, "who": 1, "att": 4, "def": 0, "slot": "weapon"},
        {"obj": charm, "who": -1, "att": 2, "def": 2, "slot": "charm"}])
    k.objects[k.object("shop")]["wares"] += [{"obj": vest, "price": 15}, {"obj": staff, "price": 12}]
    levels = make(k, r, "dungeon", 1, "rpghero", 2, battle, True)
    first = 3
    for o in k.objects:
        if o["name"] == "Keeper of the maze":
            o["sprite"] = battle["creatures"][o["troop"][0]["c"]]["sprite"]
    for n, l in enumerate(levels):
        l["name"] = "Old Well, floor %d" % (n + 1)
        l["wild"].update(picture=k.picture("grotto"), chance=5, max=1 + n)
        for t in l["things"]:
            if "to" in t:
                t["to"] = 0 if t["to"] == -2 else first + t["to"]
    goal = next(t for t in levels[-1]["things"] if k.objects[t["o"]]["name"] == "Treasure of the maze")
    levels[-1]["things"].append({"o": charm, "x": goal["x"] - 1 if goal["x"] % 3 == 0 else goal["x"] + 1, "y": goal["y"] - 1})
    return k.thing("stairsdown", 24.5, 5, to=first), levels
