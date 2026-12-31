"""The explorer template: one large overgrown space station. New abilities open the way to new rooms.

Pictures drawn here (doors, tanks, the ball) are our own. A room is written as a list of strokes: (row, column, text).
"""
import templates as T
from library import Kit, data, paint, stamp

# ------------------------------------------------------------------ own pictures
PAL = ["#000000", "#000000", "#242424", "#494949", "#929292", "#ffffff", "#2449b6", "#6db6ff", "#b62424", "#ff926d",
       "#006d6d", "#92ffff", "#b66d00", "#ffdb24", "#006d24", "#6ddb49"]
CANISTER = ["......1111......", ".....155551.....", "....11111111....", "...1444444441...", "..145222222541..", "..142abbbba241..",
            "..142abbaaa241..", "..142abbaaa241..", "..142aaaaaa241..", "..142abbaaa241..", "..142abbaaa241..", "..142aaaaaa241..",
            "..143222222341..", "...1333333331...", "....11111111....", "................"]
ROCKET = [".......11.......", "......1551......", "......1541......", ".....1ba551.....", ".....1ba441.....", ".....1ba441.....",
          ".....155441.....", ".....154431.....", ".....154431.....", "....11544311....", "...1ba1431ba1...", "...1ba1431ba1...",
          "...1a114411a1...", "...11.1dc1.11...", "......1dd1......", ".......11......."]
ACROSS = ["................", "................", ".111............", ".1ba11111111....", "..1ba55555551...", "1111444444ab51..",
          "dcd14444444abb1.", "1111333333aab1..", "..1ba33333331...", ".1ba11111111....", ".111............", "................"] + ["." * 16] * 4


def draw(rows, a, b):
    """Rows of letters: a digit from 1 to 9 is a colour, a and b are the two colours of this picture."""
    swap = {".": "0", "a": a, "b": b}
    return "".join(swap.get(c, c) for r in rows for c in r)


def door(a, b):
    """A sliding door, three cells high."""
    out = []
    for y in range(48):
        k = y % 24
        edge = "1155555444433311" if y in (0, 47) else None
        row = "1" * 16 if y in (0, 23, 24, 47) else "1543%s3421" % ((a * 8) if k in (1, 22) else a + b * 5 + a * 2 if k in (2, 3) else
                                                               a * 3 + "11" + a * 3 if 9 <= k <= 14 else a + b + a * 6)
        out.append((edge or row).ljust(16, "1")[:16])
    return "".join(out)


def ball():
    """Four turns of a rolled up suit."""
    frames = []
    for turn in range(4):
        px = ""
        for y in range(16):
            for x in range(16):
                a, b = x - 7.5, y - 7.5
                r = a * a + b * b
                u, v = [(a, b), (b, -a), (-a, -b), (-b, a)][turn]
                px += ("0" if r > 56 else "1" if r > 42 else "5" if (a + 3) ** 2 + (b + 3) ** 2 < 3 else
                       "d" if abs(u) < 1.2 and v < 1 else "7" if r < 7 else "c" if v > 2 else "9" if a + b < 2 else "8")
        frames.append(px)
    return frames


def own(k, name, w, h, frames, box=None, speed=6):
    s = {"name": name, "pal": k.pal(PAL), "speed": speed, "w": w, "h": h, "frames": [{"px": p, "tag": "Stand"} for p in frames]}
    if box:
        s["box"] = box
    k.sprites.append(s)
    return len(k.sprites) - 1


# ------------------------------------------------------------------ the rooms
def room(k, theme, w, h, ways, strokes, stamps=(), marks=None):
    """w and h in screens. ways: "L0" = open to the left on the first screen, "l0" = only a low passage,
    ("U", x, x) and ("D", x, x) = open above and below."""
    t = k.theme(theme)
    W, H = w * 20, h * 13
    g = [["#" if x in (0, W - 1) or y == 0 or y >= H - 2 else " " for x in range(W)] for y in range(H)]
    things = []
    for way in ways:
        x, base = (0 if way[0] in "Ll" else W - 1), int(way[1]) * 13
        for y in range(8 if way[0] in "LR" else 10, 11):
            g[base + y][x] = " "
    for y, x, text in strokes:
        for i, c in enumerate(text):
            if c in marks:
                things.append(k.thing(marks[c], x + i, y))
            elif c != ".":
                g[y][x + i] = " " if c == "_" else c
    if not any(a["o"] == 0 for a in things):    # where a test of this room begins: the first free floor
        near = {(a["x"] + d, a["y"] + e) for a in things for d in (-1, 0, 1, 2) for e in (-1, 0, 1)}
        spots = ((x, y) for y in range(H - 3, 2, -1) for x in range(2, W - 2)
                 if g[y + 1][x] == "#" and all(g[y - b][x + a] == " " for a in (-1, 0, 1) for b in (0, 1, 2)) and (x, y) not in near)
        things.append(k.thing(marks["P"], *next(spots)))
    m = paint(t, ["".join(r) for r in g])
    for name, x, bottom in stamps:
        stamp(t, m, W, name, x, bottom)
    things.sort(key=lambda a: a["o"] != 0)
    return {"w": W, "h": H, "map": m, "things": things}


def wall(x, w, top, bottom):
    return [(y, x, "#" * w) for y in range(top, bottom + 1)]


CLIMB = [(34, 7, "===="), (31, 10, "===="), (28, 7, "===="), (26, 11, "==="), (21, 7, "===="), (18, 10, "===="), (15, 7, "===="), (13, 11, "===")]
LEDGES = [(y, x, "#####") for y in (11, 12, 24, 25) for x in (1, 14)]


HELP = [
    ("x-ball", "ROLLER\nPress DOWN on the ground to roll up, UP to stand. Low tunnels are open to you now."),
    ("x-missile", "MISSILES\nPress C to fire. They open red doors. M in the display counts them."),
    ("x-freeze", "FROST SHOT\nIt turns a creature to ice for a while. Stand on it to reach higher. It also opens the pale doors."),
    ("x-boots", "WINGED BOOTS\nJump once more in the air."),
    ("x-suit", "HEAT SUIT\nEverything hurts half as much, and the hot door in the east shaft lets you in."),
    ("x-strong", "STRONG SHOT\nYour shots do more damage."),
    ("x-tank", "ENERGY TANK\nYou can take one more hit."),
    ("x-reserve", "RESERVE TANK\nSpare hearts fill it. It saves you when your energy runs out."),
    ("x-more", "MISSILE TANK\nFive more missiles."),
    ("checkpoint", "SAVE STATION\nIt fills your energy and your missiles, and remembers how far you have come."),
]


def make():
    k = Kit()
    k.object("marine", health=5, sound=-1)
    k.objects[0]["name"] = "Ranger"
    pics = {"ball": own(k, "Rolled up", 16, 16, ball(), [2, 3, 12, 13], 4)}
    pics["shot"] = own(k, "Missile", 16, 16, [draw(ACROSS, "8", "9")], [2, 4, 12, 5])
    for name, rows, a, b in (("tank", CANISTER, "e", "f"), ("reserve", CANISTER, "6", "7"), ("rocket", ROCKET, "8", "9")):
        pics[name] = own(k, name.capitalize(), 16, 16, [draw(rows, a, b)])
    for name, a, b in (("blue", "6", "7"), ("red", "8", "9"), ("ice", "a", "b"), ("gold", "c", "d")):
        pics[name] = own(k, name.capitalize() + " door", 16, 48, [door(a, b)])

    def new(id, name, kind, sprite, **props):
        k._object[id] = len(k.objects)
        k.objects.append(dict({"name": name, "kind": kind, "sprite": sprite, "speed": 1, "jump": 3.5, "health": 1, "damage": 1, "points": 0,
                               "range": 0, "rate": 1, "shot": -1, "shotSpeed": 3, "sound": 5, "keys": 1, "shoots": False}, **props))

    power = lambda id, name, sprite, gives, **props: new(id, name, "item", sprite, gives=gives, points=500, **props)
    power("x-ball", "Roller", pics["ball"], "ball", shot=pics["ball"])
    power("x-missile", "Missiles", pics["rocket"], "missile", shot=pics["shot"], amount=5, damage=3, shotSpeed=5, range=16)
    power("x-freeze", "Frost shot", k.sprite("iceshard"), "freeze")
    power("x-strong", "Strong shot", k.sprite("power"), "strong", damage=1)
    power("x-suit", "Heat suit", k.sprite("pshield"), "suit")
    power("x-boots", "Winged boots", k.sprite("boots"), "doublejump")
    for id, name, gives, amount, sprite in (("x-tank", "Energy tank", "tank", 1, "tank"), ("x-reserve", "Reserve tank", "reserve", 4, "reserve"),
                                            ("x-more", "Missile tank", "moreammo", 5, "rocket"), ("x-ammo", "Missile refill", "ammo", 2, "rocket")):
        new(id, name, "collectible", pics[sprite], own=True, gives=gives, amount=amount, points=0 if gives == "ammo" else 200, sound=1 if gives == "ammo" else 5)
    for id, name, sprite, lock in (("x-blue", "Blue door", "blue", "shot"), ("x-red", "Red door", "red", "missile"), ("x-ice", "Frost door", "ice", "freeze"),
                                   ("x-gold", "Hot door", "gold", "item")):
        new(id, name, "door", pics[sprite], lock=lock, sound=6)
    k.objects[k._object["x-gold"]]["opener"] = k._object["x-suit"]
    k.objects[k.object("checkpoint")]["name"] = "Save station"
    k.object("crawler", stomp=False, drop="heart"), k.object("alienfly", stomp=False, drop="x-ammo", health=2), k.object("glob", drop="x-ammo", health=2)
    k.object("turret", stomp=False, drop="heart"), k.object("drone", stomp=False, drop="x-ammo", health=3), k.object("spider", stomp=False)
    k.object("warmech", stomp=False, lastboss=False, health=16, drop="x-freeze"), k.object("titan", stomp=False, health=30, damage=2)
    k.sprites[k.objects[k.object("spider")]["sprite"]]["box"] = [8, 0, 24, 24]     # low as it is, shots have to reach it
    marks = {"P": "marine", "S": "checkpoint", "c": "crawler", "f": "alienfly", "g": "glob", "t": "turret", "d": "drone", "s": "spider",
             "h": "heart", "1": "x-ball", "2": "x-missile", "3": "x-boots", "4": "x-suit", "5": "x-strong", "a": "x-more", "e": "x-tank",
             "r": "x-reserve", "D": "x-blue", "M": "x-red", "I": "x-ice", "O": "x-gold", "X": "warmech", "Z": "titan"}
    levels = []

    def add(name, x, y, music, theme, w, h, ways, strokes, stamps=(), picture=None, **more):
        parsed = room(k, theme, w, h, ways.split(), strokes, stamps, marks)
        levels.append(T.level(k, name, "platformer", music, parsed, picture, room={"x": x, "y": y}, **more))

    add("Landing bay", 2, 2, 8, "spacebase", 2, 1, "R0", [
        (10, 4, "P"), (10, 22, "CC"), (9, 23, "C"), (8, 10, "===="), (3, 1, "#####"), (2, 2, "e"), (10, 15, "c"), (10, 31, "c"), (10, 36, "D")],
        picture="space")
    add("West shaft", 4, 1, 8, "grotto", 1, 3, "L0 L1 R0 R1 R2 l2", CLIMB + LEDGES + wall(1, 4, 33, 35) + [
        (10, 2, "I"), (10, 17, "D"), (23, 17, "D"), (36, 17, "M"), (20, 4, "f"), (30, 14, "f"), (36, 9, "s"), (10, 7, "P")],
        stamps=[("Hanging vine", 4, 15), ("Hanging vine", 16, 28), ("Curled fern", 14, 36), ("Glow crystals", 14, 10)], picture="grotto")
    add("Save room", 5, 1, 1, "spacebase", 1, 1, "L0 R0", [(10, 9, "S"), (10, 17, "M")], picture="lab")
    add("Star deck", 6, 1, 1, "spacebase", 2, 1, "L0", wall(12, 3, 5, 10) + wall(27, 3, 5, 10) + [
        (10, 17, "t"), (10, 21, "c"), (10, 24, "c"), (7, 19, "===="), (10, 33, "5"), (10, 36, "r"), (4, 28, "f")], picture="space")
    add("Greenhouse", 5, 2, 1, "jungle", 2, 1, "L0 R0", [
        (10, 8, "####"), (9, 10, "##"), (8, 14, "===="), (7, 15, "h"), (10, 13, "^^^^^^"), (10, 19, "###"), (10, 25, "g"), (10, 30, "####"),
        (9, 32, "##"), (6, 22, "f"), (10, 22, "s"), (10, 37, "D"), (8, 25, "===")],
        stamps=[("Bush", 4, 10), ("Bush", 22, 10), ("Mushrooms", 27, 10), ("Rock", 34, 10)], picture="alienworld")
    add("Seed vault", 7, 2, 1, "grotto", 1, 1, "L0", wall(12, 3, 1, 9) + [(10, 7, "B"), (9, 7, "1"), (10, 17, "e")],
        stamps=[("Hanging vine", 3, 3), ("Hanging vine", 10, 3)], picture="grotto")
    add("Armoury", 3, 3, 8, "spacebase", 1, 1, "r0", wall(16, 3, 1, 9) + [(10, 6, "BBB"), (9, 7, "2"), (10, 2, "a")], picture="lab")
    add("Machine hall", 5, 3, 5, "grotto", 3, 1, "L0 R0", [
        (10, 25, "t"), (10, 11, "##"), (9, 14, "##"), (10, 14, "##"), (10, 16, "^^^^^"), (8, 18, "==="), (9, 21, "##"), (10, 21, "##"), (10, 28, "c"),
        (7, 26, "===="), (4, 31, "===="), (3, 32, "a"), (10, 33, "d"), (10, 38, "###"), (9, 40, "#"), (10, 41, "^^^^^^"), (8, 43, "==="), (10, 47, "###"),
        (9, 47, "#"), (10, 53, "g"), (6, 47, "f"), (10, 57, "D")],
        stamps=[("Ring tower", 24, 10), ("Curly mushroom", 35, 10), ("Sleeping pod", 30, 10), ("Bush", 51, 10), ("Hanging vine", 9, 3), ("Hanging vine", 45, 3)],
        picture="lab")
    add("East shaft", 8, 3, 5, "works", 1, 3, "L0 R0 l1 R1 L2 R2", CLIMB + LEDGES + wall(1, 4, 20, 22) + [
        (10, 17, "M"), (23, 17, "D"), (36, 2, "I"), (36, 17, "O"), (17, 4, "f"), (30, 13, "f"), (36, 9, "c"), (10, 7, "P")],
        stamps=[("Hanging vine", 3, 28), ("Warning lamp", 14, 36)], picture="grotto")
    add("Guard post", 9, 3, 6, "works", 2, 1, "L0", [(8, 8, "===="), (8, 26, "===="), (10, 30, "X"), (5, 17, "======")], picture="lab")
    add("East save room", 9, 4, 1, "spacebase", 1, 1, "L0", [(10, 9, "S")], picture="lab")
    add("Air ducts", 6, 4, 8, "grotto", 2, 1, "r0", [(y, 1, "#" * 38) for y in range(1, 11)] + [(10, 24, "_" * 15)] + [(y, 16, "_" * 8) for y in range(4, 11)] + [
        (y, 16, "###") for y in (8, 9, 10)] + [(7, 2, "_" * 14), (6, 2, "___"), (5, 2, "___"), (7, 2, "e"), (7, 9, "a"), (10, 21, "s")], picture="grotto")
    add("Canopy", 2, 1, 1, "jungle", 2, 1, "R0", wall(16, 3, 6, 10) + [
        (8, 23, "f"), (7, 28, "f"), (10, 20, "s"), (10, 37, "P"), (10, 6, "###"), (9, 7, "3"), (10, 12, "g")],
        stamps=[("Bush", 20, 10), ("Mushrooms", 25, 10), ("Bush", 2, 10)], picture="alienworld")
    add("Root cellar", 6, 5, 8, "jungle", 2, 1, "R0", wall(22, 3, 5, 10) + [
        (10, 13, "^^^^^^^^^"), (9, 17, "=="), (10, 28, "c"), (6, 28, "f"), (10, 37, "P"), (10, 5, "###"), (9, 6, "4"), (10, 2, "a"), (10, 10, "t"), (10, 12, "#")],
        stamps=[("Bush", 26, 10), ("Mushrooms", 35, 10)], picture="grotto")
    add("Reactor core", 9, 5, 6, "works", 2, 1, "L0", [(8, 9, "===="), (8, 26, "===="), (5, 17, "======"), (10, 31, "Z")], picture="space")
    sett = T.settings(8, ["#b6ffb6", "#00926d"])
    sett["winText"] = "The reactor is quiet again.\nThe plants may keep the station."
    sett["save"] = True
    return T.finish(k, "Verdant Station", levels, [
        T.rule("start", [{"act": "story", "text": "A signal, after forty years.\n\nIt comes from Verdant, a garden among the stars.\n\n"
                                                "Something down in the reactor has woken up."},
                             T.say("Shoot the blue doors to open them. The pause screen shows the map.")], level=0)] + [
        T.rule("touch", [T.say(text)], k._object[id]) for id, text in HELP], sett)
