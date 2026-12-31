"""The template "Minigames": a summer fair where everybody has a small game to play. Three puzzles, and three levels with rules of their own."""
import hud
import puzzles
import templates as T
from library import Course, Kit

#        the one who has it, what they are called, the name of the game, what they say
FOLK = [("woman", "Gem dealer", "Falling Gems", "Four gems of the same colour vanish. Send me stones before I bury you!"),
        ("sage", "Atom sage", "Chain Reaction", "A full cell bursts and takes over its neighbours. Shall we play?"),
        ("girl", "Painter", "Hidden Picture", "The numbers tell how many cells in a row are filled. Can you find my picture?"),
        ("villager", "Runner", "Mad Dash", "Your feet run by themselves. All you can do is jump. One mistake and it is over!"),
        ("captain", "Coin keeper", "Moon Coins", "On the moon you jump high. Bring me 12 coins before the time is up."),
        ("mage", "Cave wizard", "Clear the Cave", "Creatures have moved into my cave. Chase out every one of them!")]
FAIR = ["########################",
        "########################",
        "##  a    t    b    t  ##",
        "##                    ##",
        "##                    ##",
        "##                    ##",
        "##                    ##",
        "##   1     2     3    ##",
        "##  :::::::::::::::   ##",
        "##  :::::::P:::::::   ##",
        "##   4     5     6 t  ##",
        "########################",
        "########################"]
PICTURE = ["..22......",                        # a fox-red apple with a leaf
           "...22.....",
           ".111.111..",
           "11111111..",
           "1611111111",
           "1611111111",
           "1111111111",
           ".11111111.",
           ".11111111.",
           "..11..11.."]


def fair(k, who):
    t = k.theme("village")
    marks = "P123456ab" + "t"
    m = T.paint(t, ["".join(":" if c == "P" else " " if c in marks else c for c in r) for r in FAIR], {" ": "floor"})
    things = []
    for y, row in enumerate(FAIR):
        for x, c in enumerate(row):
            if c in "abt":
                name = "Tree" if c == "t" else "House"
                T.stamp(t, m, len(row), name, x, y + len(t.stamps[name]) - 1, None)
            elif c in marks:
                things.append(k.thing("rpghero" if c == "P" else who[int(c) - 1], x, y))
    things.sort(key=lambda a: a["o"] != 0)
    return {"w": len(FAIR[0]), "h": len(FAIR), "map": m, "things": things}


def puzzle(k, name, kind, music, picture, x, rows=(), **settings):
    """One level with a puzzle; the hero stands beside it and watches."""
    q = dict(settings, kind=kind)
    bits = puzzles.add_to(k.palettes, k.tiles, puzzles.EXTRA)
    d = {"w": 20, "h": 13, "map": puzzles.empty({"puzzle": q}, bits, rows), "things": [k.thing("fox", x, 11)]}
    return T.level(k, name, "puzzle", music, d, picture, puzzle=q, twist={"mini": True}, parallax="fixed")


def dash(k):
    c = Course(k, "hills", h=20, floor=15, seed=11)
    c.flat(16).put("fox", 3).coins(10, 1, 3).scenery("Tree", 4)
    for n, (gap, up) in enumerate(((3, 0), (3, 1), (3, 1), (4, -1), (3, 1), (4, -2), (3, 0))):
        c.gap(gap, True)
        if up:
            c.step(up)
        c.flat(11).coins(4, 1 + n % 2, 3).scenery("Bush" if n % 2 else "Flower", 8)
    return c.flat(12).put("flag", 8).finish()


def moon(k):
    c = Course(k, "spacebase", h=22, floor=17, seed=4)
    c.flat(8).put("fox", 3).island(9, 5, 4).coins(9, 6, 4).flat(9).step(3).flat(7).coins(2, 5, 3).island(8, 8, 4).coins(8, 9, 4)
    c.step(-2).flat(10).coins(3, 7, 3).island(6, 11, 4).coins(6, 12, 4).gap(4, True).flat(8).coins(2, 2, 3)
    return c.finish()


def cave(k):
    c = Course(k, "grotto", h=20, floor=15, seed=9)
    c.flat(12).put("fox", 3).put("snail", 9).step(2).flat(8).put("snail", 5).island(1, 4, 4).coins(1, 5, 4)
    c.step(-2).flat(10).put("frog", 6).step(1).flat(7).put("snail", 4).step(1).flat(10).put("frog", 6)
    return c.finish()


def make():
    k = Kit()
    k.object("rpghero", health=3)
    k.objects[0]["name"] = "Hero"
    k.object("fox")
    for i in ("coin", "flag", "snail", "frog"):
        k.object(i)
    who = []
    for id, name, _, _ in FOLK:
        change = dict(shoots=False, health=1) if id == "mage" else {}
        k.objects[k.object(id, kind="sign", sound=7, **change)]["name"] = name
        who.append(id)
    names = [f[2] for f in FOLK]
    mini = dict(mini=True)
    levels = [T.level(k, "The Summer Fair", "topdown", 1, fair(k, who), sky="#246d00", parallax="fixed", hud="own", hudNo=0),
              puzzle(k, names[0], "pairs", 11, "sunset", 9, rival=1, colors=4, speed=2, warn=True, fair=True),
              puzzle(k, names[1], "atoms", 11, "neon", 1, rival=1, w=8, h=7),
              puzzle(k, names[2], "picture", 11, "meadow", 17, PICTURE, w=10, h=10),
              T.level(k, names[3], "platformer", 0, dash(k), "hills", time=60, twist=dict(mini, run=True, onehit=True, text="JUMP!")),
              T.level(k, names[4], "platformer", 2, moon(k), "space", time=60,
                      twist=dict(mini, gravity=45, text="GET 12 COINS", aim={"what": "collect", "obj": k.object("coin"), "n": 12})),
              T.level(k, names[5], "platformer", 8, cave(k), "grotto", time=60, twist=dict(mini, text="CHASE THEM OUT", aim={"what": "defeat", "n": 0}))]
    rules = [dict(T.rule("start", [T.say("Welcome to the summer fair! Everybody here has a game for you. Win all six to become the champion.")], level=0), first=True)]
    for i, (id, _, _, text) in enumerate(FOLK):
        play = {"text": "Let's play!", "do": [{"act": "play", "n": i + 1}]}
        rules.append(dict(T.rule("touch", [{"act": "ask", "text": text, "answers": [play, {"text": "Not now", "do": []}]}], k.object(id)), repeat=True))
        rules.append(T.rule("won", [{"act": "sound", "n": 9}, {"act": "numadd", "no": 0, "n": 1}, T.say("You won! That is one more star.")], n=i + 1))
    rules.append(dict(T.rule("lost", [T.say("So close! Come back and try again.")], n=-1), repeat=True))
    rules.append(dict(T.rule("number", [T.say("Six stars! You are the champion of the fair!"), {"act": "win"}], n=6), no=0))
    p = T.finish(k, "Summer Fair", levels, rules, dict(T.settings(1, ["#ffff92", "#ff6d49"]), save=True))
    p["huds"] = [{"name": "The fair", "pieces": [hud.piece("text", 1, 1, text="STARS"), dict(hud.piece("number", 7, 1, 1), no=0), hud.piece("text", 9, 1, 4, "OF 6"),
                                                 hud.piece("name", 9, 26, 30)]}]
    p["numbers"] = [{"name": "Stars", "start": 0}]
    return p
