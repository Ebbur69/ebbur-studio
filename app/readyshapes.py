"""Ready-made shapes of ground for fast levels: loops of other sizes, bowls, tunnels that bend. Drawn by speedshapes.py with the texture of the level.

Each is (group, shape, text). Add new ones at the end of their group. 16 pixels are one tile."""
import math


def add(kind, *pts, soft=False, r=None):
    return _step("add", kind, pts, soft, r)


def cut(kind, *pts, soft=False, r=None):
    return _step("cut", kind, pts, soft, r)


def ring(x, y, rx, ry, look=0):
    """look: which ring, a number in rings.NAMES."""
    return {"do": "loop", "pts": [[x, y]], "r": [rx, ry], **({"ring": look} if look else {}), "rock": True}


def _step(do, kind, pts, soft, r):
    s = {"do": do, "as": kind, "pts": [list(p) for p in pts]}
    if soft:
        s["soft"] = True
    if r:
        s["r"] = r if isinstance(r, list) else [r]
    return s


def shape(name, w, h, *steps, **more):
    return {"name": name, "w": w, "h": h, "steps": list(steps), **more}


def flipped(s, name):
    """The mirror image."""
    w = s["w"] * 16
    out = {**s, "name": name, "steps": [{**t, "pts": [[w - x, y] for x, y in t["pts"]]} for t in s["steps"]]}
    for k in ("coins", "pads"):
        if k in s:
            out[k] = [[s["w"] - 1 - x, y] for x, y in s[k]]
    return out


def floor(w, y):
    return add("ground", (-40, y), (w * 16 + 40, y))


def coins_round(x, y, r, n=8):
    return [[round((x + r * math.cos(math.tau * (k + .5) / n)) / 16 - .5), round((y + r * math.sin(math.tau * (k + .5) / n)) / 16 - .5)] for k in range(n)]


L, T, B = "Loops of all sizes", "Tunnels and pipes", "Bowls and bends"
small = shape("Small loop", 16, 13, floor(16, 176), ring(128, 112, 64, 64, 1), coins=coins_round(128, 112, 40, 4), pads=[[0, 11], [1, 11]])
big = shape("Big loop", 24, 21, floor(24, 304), ring(192, 176, 128, 128, 3), coins=coins_round(192, 176, 100), pads=[[0, 19], [1, 19], [2, 19]])
tall = shape("Tall loop", 22, 25, floor(22, 368), ring(176, 208, 104, 160, 2), coins=coins_round(176, 208, 74, 8), pads=[[0, 23], [1, 23], [2, 23], [19, 23], [20, 23], [21, 23]])
wide = shape("Wide loop", 26, 16, floor(26, 224), ring(208, 136, 136, 88, 4), pads=[[0, 14], [1, 14]])
row = shape("Three small loops", 45, 13, floor(45, 176), ring(120, 112, 64, 64, 4), ring(360, 112, 64, 64, 4), ring(600, 112, 64, 64, 4), pads=[[0, 11], [1, 11], [13, 11], [14, 11], [28, 11], [29, 11], [41, 11], [42, 11]])
cave = shape("Loop in a cave", 28, 24, floor(28, 16), cut("area", (-40, 264), (60, 264), (110, 236), (338, 236), (388, 264), (488, 264), (488, 352), (-40, 352)),
             cut("round", (224, 256), r=[120, 120]), floor(28, 352), ring(224, 256, 96, 96), pads=[[1, 22], [2, 22]])
drop = shape("Slope into a loop", 40, 21, add("ground", (-40, 96), (16, 96), (64, 116), (112, 168), (160, 226), (208, 274), (264, 298), (320, 304), (400, 304), (700, 304), soft=True), ring(456, 200, 104, 104, 5), pads=[[34, 19], [35, 19], [36, 19]])
bowl = shape("Half pipe", 20, 10, floor(20, 32), cut("round", (160, 32), r=[128, 112]), coins=[[6, 6], [9, 7], [10, 7], [13, 6]])
bowls = shape("Two bowls", 32, 9, floor(32, 32), cut("round", (128, 32), r=[104, 88]), cut("round", (384, 32), r=[104, 88]), coins=[[7, 5], [8, 5], [23, 5], [24, 5]])
humps = shape("Rolling humps", 48, 6, add("ground", *[(x * 64 - 64, 40 + (24 if x % 4 == 1 else -24 if x % 4 == 3 else 0)) for x in range(15)], soft=True))
hook = shape("Hook that turns you round", 18, 18, floor(18, 256), add("ground", (160, 0), (300, 0)), cut("round", (144, 144), r=[112, 112]), cut("area", (-20, -20), (144, -20), (144, 256), (-20, 256)),
             add("area", (64, 0), (180, 0), (180, 33), (144, 32), (64, 32)), pads=[[1, 16], [2, 16]])
lip = shape("Ski jump", 18, 10, add("ground", (-40, 16), (24, 16), (88, 60), (152, 100), (208, 104), (250, 84), (272, 64)), cut("area", (272, 0), (300, 0), (300, 300), (272, 300)))
lip["steps"][0]["soft"] = True
wave = shape("Sky slide", 28, 10, add("road", (-30, 40), (40, 40), (120, 96), (200, 120), (290, 72), (380, 40), (480, 40), soft=True, r=40), coins=[[10, 5], [12, 5], [14, 4]])
ess = shape("Drop and back under", 24, 22, floor(24, 304), add("ground", (216, 0), (420, 0)), cut("round", (216, 176), r=[128, 128]), cut("area", (-40, -20), (344, -20), (344, 176), (216, 176), (216, 304), (-40, 304)),
            add("area", (-40, 48), (222, 48), (222, 72), (190, 104), (150, 112), (-40, 112)))
island = shape("Round island", 16, 10, add("round", (128, 72), r=[120, 56]))
arch = shape("Natural arch", 28, 14, add("round", (224, 208), r=[176, 176]), cut("round", (224, 208), r=[120, 120]), cut("area", (-40, 120), (490, 120), (490, 208), (-40, 208)), add("ground", (-40, 208), (500, 208)),
             things=[["bigspring", 2, 12]], coins=[[13, 9], [14, 9]])

tunnel = lambda w, h, pts, wide=72: shape("", w, h, floor(w, 16), cut("road", *pts, soft=True, r=wide))
down = {**tunnel(28, 22, [(-60, 90), (40, 90), (120, 112), (300, 260), (380, 284), (520, 284)]), "name": "Tunnel down", "coins": [[8, 6], [10, 8], [12, 10], [14, 12]]}
swing = {**tunnel(36, 17, [(-60, 100), (40, 100), (140, 190), (230, 190), (330, 92), (420, 104), (520, 196), (640, 196)]), "name": "Winding tunnel"}
fork = shape("Tunnel in two ways", 40, 22, floor(40, 16), cut("road", (-60, 172), (60, 172), (170, 98), (320, 88), (470, 98), (580, 172), (700, 172), soft=True, r=72),
             cut("road", (40, 172), (170, 260), (320, 276), (470, 260), (600, 172), soft=True, r=72), coins=[[18, 6], [20, 6], [22, 6]])
shaft = shape("Zigzag shaft", 24, 34, floor(24, 16), cut("road", (-60, 84), (50, 84), (240, 108), (300, 160), (230, 212), (120, 246), (72, 306), (130, 368), (240, 404), (310, 448), (380, 476), (460, 476), soft=True, r=72))
hole = shape("Way down into a tunnel", 28, 18, floor(28, 32), cut("road", (150, 0), (170, 90), (240, 190), (330, 216), (520, 216), soft=True, r=72))
standard = shape("Loop", 20, 17, floor(20, 240), ring(160, 144, 96, 96), coins=coins_round(160, 144, 70, 8), pads=[[0, 14], [1, 14]])
pipe = shape("Rolling tunnel", 20, 26, floor(20, 16), cut("road", (-60, 72), (60, 72), (150, 84), (186, 136), (150, 186), (112, 236), (118, 300), (170, 342), (240, 348), (400, 348), soft=True, r=48),
             things=[["rollgate", 1, 4], ["rollgateleft", 18, 21]], coins=[[11, 8], [9, 12], [8, 17]])
bend = shape("Long slope down", 24, 14, add("ground", (-64, 40), (0, 40), (64, 52), (192, 104), (320, 156), (384, 168), (460, 168), soft=True), coins=[[6, 1], [10, 3], [14, 5]])
hill = shape("Big hill", 32, 11, add("ground", (-128, 152), (0, 152), (64, 140), (128, 88), (192, 36), (256, 24), (320, 36), (384, 88), (448, 140), (512, 152), (640, 152), soft=True), coins=[[12, 1], [15, 0], [18, 1]])
wall = shape("Run up the wall", 14, 22, floor(14, 304), add("area", (16, 208), (112, 208), (112, 32), (300, 32), (300, 400), (16, 400)), cut("round", (16, 208), r=[96, 96]), cut("area", (-20, -20), (112, -20), (112, 208), (-20, 208)),
             cut("area", (-20, 200), (16, 200), (16, 304), (-20, 304)), pads=[[0, 19], [1, 19]], coins=[[5, 4], [5, 7], [5, 10]])

H = "Hills and slopes"
flat = shape("Flat ground", 12, 5, add("ground", (-64, 32), (260, 32)))
mound = shape("Round hill", 20, 8, add("ground", (-96, 96), (0, 96), (48, 84), (104, 44), (160, 28), (216, 44), (272, 84), (320, 96), (416, 96), soft=True), coins=[[8, 0], [10, 0], [12, 0]])
rise = shape("Slope up", 14, 9, add("ground", (-96, 112), (0, 112), (48, 100), (176, 44), (224, 32), (320, 32), soft=True))
mesa = shape("Plateau", 20, 9, add("ground", (-64, 112), (32, 112), (32, 48), (288, 48), (288, 112), (400, 112)), coins=[[8, 1], [10, 1], [12, 1]])
stairs = shape("Stairs", 16, 10, add("ground", (-64, 128), (32, 128), (32, 96), (96, 96), (96, 64), (160, 64), (160, 32), (320, 32)))
valley = shape("Valley", 24, 9, add("ground", (-96, 32), (0, 32), (48, 44), (128, 92), (192, 104), (256, 92), (336, 44), (384, 32), (480, 32), soft=True), coins=[[10, 4], [12, 4], [14, 4]])
isle = shape("Flat island", 10, 4, add("area", (4, 12), (156, 12), (140, 40), (100, 56), (56, 56), (20, 40)))

READY = [
    (L, standard, "The usual size."), (L, small, "Needs less speed than the others."), (L, tall, "Needs a lot of speed."), (L, big, "Needs a lot of speed."), (L, wide, ""), (L, row, ""),
    (L, drop, "The slope gives the speed."), (L, cave, "Two ways: through the ground and on top of it."),
    (B, bowl, "Run up one side and jump out."), (B, bowls, ""), (B, humps, ""), (B, hill, ""), (B, bend, ""), (B, flipped(bend, "Long slope up"), ""), (B, hook, "Runs up, over and back above your head. Needs speed."),
    (B, flipped(hook, "Hook, the other way"), ""), (B, ess, "Fall off the ledge, round the bend and back below it."),
    (B, flipped(ess, "Drop, the other way"), ""), (B, lip, "Roll down it and fly."), (B, wall, "Speed takes you up onto the ledge."), (B, wave, "A thin road in the air."), (B, arch, "Run under it, or take the spring to the top."), (B, island, ""),
    (T, pipe, "Low and one way: the player rolls all the way down."), (T, down, ""), (T, flipped(down, "Tunnel up"), ""), (T, swing, ""), (T, fork, ""), (T, hole, ""),
    (T, flipped(hole, "Way up out of a tunnel"), ""), (T, shaft, "One way, downwards. Turn round in every bend."),
    (H, flat, "Stretch it to the length you want."), (H, mound, ""), (H, rise, ""), (H, flipped(rise, "Slope down"), ""), (H, mesa, "Jump up on it."), (H, stairs, ""), (H, flipped(stairs, "Stairs down"), ""),
    (H, valley, ""), (H, isle, "Floats in the air."),
]


def all_of():
    return [{"group": g, "shape": s, "text": t} for g, s, t in READY]
