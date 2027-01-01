"""Turns a project (the JSON the editor saves) into data.c and builds the ROM."""
import math
import os
import re
import unicodedata
import zlib
from collections import Counter
from types import SimpleNamespace

from PIL import Image

import dress
import falls
import hud
import parts
import puzzles
import toolchain as tc
import twists
import ownpowers
from battles import BAR, Battle
from levelgfx import HEART, Palettes, alike, behind_title, recolor, rgb, runs
import road
import samples
import scenes
from instruments import BANK

TILE_BUDGET = 1398          # 8x8 patterns that fit in video memory next to planes and font
TAGS = ["Stand", "Walk", "Jump", "Attack", "Up", "Down", "Hurt", "Run", "Skid", "Push", "Edge", "Wait", "Look",
        "Fall", "Turn", "Charge", "Hang", "Gasp", "Lose", "Cheer", "Sleep",
        "Twirl", "Panic", "Climb", "Bored", "Fly", "Blimp", "Plunge", "Reach", "Swing", "Angry"]
SINGLE = ("player", "boss", "partner")     # never more than one of them in a level
TYPES = ["empty", "solid", "oneway", "hazard", "goal", "ladder", "ice", "boost", "slow", "slope", "loopl", "loopr", "grass", "ledge", "water"]
MODES = ["platformer", "topdown", "shooter", "shootup", "brawl", "race", "sport", "map", "puzzle"]
KINDS = ["player", "enemy_stand", "enemy_walk", "enemy_fly", "enemy_chase", "collectible", "key", "door",
         "heart", "life", "goal", "spring", "platform", "sign", "checkpoint", "weapon", "decoration",
         "car", "ball", "mate", "rival", "block", "spot",
         "boss", "enter", "bumper", "break", "spikes", "item", "shop",
         "fan", "cannon", "tube", "button", "crusher", "trap", "seesaw", "flipper", "bubbles", "bar", "power", "gate", "roller",
         "carry", "mount", "swap"]
STEPS = ["wait", "walk", "jump", "charge", "shoot", "fan", "rain", "spawn", "hover", "vanish", "bolt", "beam", "spin", "slam", "dig", "pull",
         "bombs", "ring", "dash", "chain", "drop", "quake", "own"]    # what a boss can do
TRIGS = ["start", "gone", "touch", "defeat", "score", "time", "keys", "end", "solved", "has", "count", "hit", "every", "number", "night", "day", "won", "lost", "cleared"]
TESTS = ["", "least", "below", "is"]                                    # what a rule can ask of one of the maker's own numbers
ACTS = ["message", "score", "heal", "hurt", "life", "key", "remove", "appear", "next", "goto", "win",
        "gameover", "sound", "music", "weapon", "give", "take", "coins", "pay", "ask", "answer", "wait", "walk", "look", "fade", "story", "shake", "spend", "battle", "join", "rest", "save",
        "scene", "menu", "title", "numset", "numadd", "numtake", "clock", "play"]
HOURS = ["morning", "evening", "night"]
LIGHTS = ["", "clock", "night", "evening"]                               # adventure.h
COLLECT_GIVES = ["", "heal", "life", "time", "key", "shield", "star", "shoes", "weapon", "tank", "ammo", "moreammo", "reserve"]
ITEM_POWERS = ["", "ball", "missile", "freeze", "strong", "suit", "raft"]      # what a thing for the bag can teach (engine/explore.h)
LOCKS = ["", "shot", "missile", "freeze", "item"]                      # what opens a door, instead of keys
DEPTHS = {"near": 12, "mid": 8, "far": 4, "sky": 2, "front": 24}      # sixteenths of the level's speed (deep.h)
COLLECT_DRIFT = ["", "bob", "magnet", "flee"]
PICKUPS = ("collectible", "key", "heart", "life", "weapon", "item", "power")      # what a shop can sell
WEATHER = ["none", "rain", "snow", "leaves", "storm"]
PARALLAX = ["fixed", "slow", "medium", "full"]
FLAGS = [("vertical", 1), ("stomp", 2), ("edges", 4), ("doublejump", 8), ("shoots", 16),
         ("needsweapon", 32), ("aim", 64), ("flies", 128), ("coinshield", 256), ("momentum", 512), ("lastboss", 1024), ("falls", 2048),
         ("super", 0x1000), ("walljump", 0x4000), ("hook", 0x8000), ("jet", 0x2000), ("blimp", 0x80)]
PLATFORM_MOVES = ["", "swing", "circle", "sink", "belt", "stepon", "bridge", "blink"]      # the order of the engine's gadgets.h
ENEMY_TRICKS = ["", "leap", "swoop", "burst", "guard", "charge", "up", "lob", "zap", "orbit", "flee", "behind"]
BOSS_SHOTS = ("shoot", "fan", "rain", "bolt", "beam", "spin", "slam", "bombs", "ring", "chain", "drop", "quake", "own")        # moves that need a picture for the shot
PIECES = ("burst", "orbit")               # tricks that use the shot picture without shooting
PICTURED = ("ball", "missile", "raft")            # powers with a picture of their own


OWN_GO = ["still", "to", "away", "across", "hop"]
OWN_AIM = ["player", "ahead", "up", "down", "any"]


def own_move(s):
    """The numbers of a move that the user has made: how it moves, and its shots."""
    if s["do"] != "own":
        return "0,0,0,0,0,0,0"
    pick = lambda k, names: names.index(s[k]) if s.get(k) in names else 0
    return "%d,%d,%d,%d,%d,%d,%d" % (pick("go", OWN_GO), num(s.get("pace"), 1, 0, 8) * 16, num(s.get("shots"), 3, 0, 8), pick("aim", OWN_AIM),
                                     num(s.get("spread"), 20, 0, 180) * 256 / 360, num(s.get("fast"), 2, .5, 8) * 16, 1 if s.get("falls") else 0)


def goal_waits(l, objects, text_id, notes, label):
    """What has to be done before the goal of a level opens: the kind of object, how many may be left, and the text that says so."""
    q = l.get("opens") or {}
    here = [t.get("o") for t in l.get("things") or [] if ref(t.get("o"), len(objects)) != 255]
    if q.get("what") == "foes":
        if any(objects[k].get("kind") == "boss" or str(objects[k].get("kind")).startswith("enemy") for k in here):
            return "254,0,%d" % text_id(q.get("text") or "Beat all the enemies first!")
    elif q.get("what") == "some" and ref(q.get("obj"), len(objects)) != 255:
        there, o = here.count(q["obj"]), objects[q["obj"]]
        want = int(num(q.get("n"), 0, 0, 99)) or there
        if want > there:
            notes.append('%s asks for %d of "%s" but has %d, so all of them are enough.' % (label, want, o.get("name"), there))
            want = there
        if want:
            foe = o.get("kind") == "boss" or str(o.get("kind")).startswith("enemy")
            return "%d,%d,%d" % (q["obj"], there - want, text_id(q.get("text") or "%s first: %s%s" % ("Beat" if foe else "Get", "%d x " % want if want > 1 else "", o.get("name"))))
    return "255,0,0"


def boss_steps(o, steps, name, notes):
    """The moves with "when" (0 always, 1 over half health, 2 under half) and "open" (it can be hurt) as numbers. It can always be beaten."""
    steps = [{**s, "when": {"over": 1, "under": 2, "near": 3, "far": 4}.get(s.get("when"), 0), "open": 1 if s.get("open") or not o.get("guarded") else 0} for s in steps]
    for half, text in ((1, "over"), (2, "under")):
        mine = [s for s in steps if s["when"] in (0, half, 3, 4)]
        if not mine:
            notes.append('"%s" has no move for %s half health, so it uses all of them.' % (name, text))
            for s in steps:
                s["when"] = 0
        elif not any(s["open"] for s in mine):
            notes.append('"%s" could never be hurt %s half health, so all its moves there leave it open. Tick a move.' % (name, text))
            for s in mine:
                s["open"] = 1
    return steps


def pictured(o):
    return o.get("kind") == "item" and o.get("gives") in PICTURED


def armed(o):
    return o.get("kind") == "player" and bool(o.get("longarms"))


POWERS = ["shield", "star", "shoes", "random", "own"]
HERO_TRICKS = {"blade": 1, "treasure": 2, "spinjump": 8, "pocket": 16, "longarms": 32}      # engine/blade.h, engine/tricks.h, engine/arms.h
MACHINES = ("fan", "cannon", "tube", "button", "crusher", "trap", "seesaw", "flipper", "bubbles", "bar", "gate", "roller")
BuildError = tc.BuildError


# shadow (3 patterns) and the arrow above the player in sports; 0 is see-through
HUD_SPRITES = ["00000000 00000000 000000e0 0000e0e0 000e0e0e 0000e0e0 000000e0 00000000",
               "0e0e0e0e e0e0e0e0 0e0e0e0e e0e0e0e0 0e0e0e0e e0e0e0e0 0e0e0e0e e0e0e0e0",
               "00000000 00000000 0e000000 e0e00000 0e0e0e00 e0e00000 0e000000 00000000",
               "eeeeeeee efffffe0 efffffe0 0efffe00 0efffe00 00efe000 00efe000 000e0000",
               "00000000 00000000 000ee000 00effe00 00effe00 000ee000 00000000 00000000",      # rope and hook
               "000eee00 00efffe0 0efeeef0 0efe0ee0 0efe0000 00efe000 000ee000 00000000"]
EMPTY = "00000000 " * 8
# pictures of the status bar (hud.py). Colours: R red, Y gold, O brown, G green, D grey, P pink, W white
ICONS = {
    "head": "00PPPP00 0PPPPPP0 PP0PP0PP PP0PP0PP PPPPPPPP P0PPPP0P 0P0000P0 00PPPP00",
    "ship": "000WW000 000WW000 00WRRW00 00WRRW00 0WWWWWW0 WWWWWWWW WW0WW0WW R000000R",
    "car": "00RRRR00 0RWWWWR0 0RW00WR0 RRRRRRRR RYRRRRYR RRRRRRRR DD0000DD DD0000DD",
    "coin": "00YYYY00 0YYWWYY0 YYWYYYOY YYWYYYOY YYWYYYOY YYWYYYOY 0YYOOYY0 00YYYY00",
    "ring": "00YYYY00 0YWYYYY0 YWY00YYY YY0000YO YY0000YO YYY00YYO 0YYYYYO0 00YOOO00",
    "key": "00YYY000 0Y000Y00 0Y000Y00 00YYY000 000Y0000 000YYY00 000Y0000 000YYY00",
    "clock": "00WWWW00 0W0RR0W0 W00R000W W00RRR0W W000000W W000000W 0W0000W0 00WWWW00",
    "full": "WWWWWWWW YYYYYYYY YYYYYYYY YYYYYYYY YYYYYYYY OOOOOOOO WWWWWWWW 00000000",
    "half": "WWWWWWWW YYYY0000 YYYY0000 YYYY0000 YYYY0000 OOOO0000 WWWWWWWW 00000000",
    "empty": "WWWWWWWW 00000000 00000000 00000000 00000000 00000000 WWWWWWWW 00000000",
    "mark": "000Y0000 000Y0000 YYYYYYY0 0YYYYY00 00YYY000 0YY0YY00 0Y000Y00 00000000"}
WEATHER_SPRITES = {"none": [EMPTY, EMPTY],
    "rain": ["00000f00 00000f00 00000f00 00000f00 0000f000 0000f000 0000f000 0000f000",
             "0000f000 000f0000 000f0000 000f0000 000f0000 00000000 00000000 00000000"],
    "snow": ["00000000 00000000 000f0000 00fff000 000f0000 00000000 00000000 00000000",
             "00000000 00ff0000 0ffff000 0ffff000 00ff0000 00000000 00000000 00000000"],
    "leaves": ["00000000 000000e0 0000efe0 000effe0 00effe00 0efee000 0ee00000 e0000000",
               "00000000 00000000 00eee000 0effffe0 eeeeeffe 00000ee0 00000000 00000000"]}
WEATHER_SPRITES["storm"] = ["0000000f 000000f0 000000f0 00000f00 00000f00 0000f000 0000f000 000f0000",
                            "000f0000 00f00000 00f00000 0f000000 0f000000 00000000 00000000 00000000"]


# ------------------------------------------------------------------ helpers
def room_at(level, mode):
    """The level's place on the map of rooms (one square = one screen, 20 x 13 tiles), or 255, 255."""
    r = level.get("room")
    if not isinstance(r, dict) or mode not in (MODES.index("platformer"), MODES.index("topdown")):
        return 255, 255
    return int(num(r.get("x"), 0, 0, 31)), int(num(r.get("y"), 0, 0, 31))


def check_rooms(levels, problems, notes):
    """Rooms may not lie on top of each other, and should be whole screens."""
    taken = {}
    for i, l in enumerate(levels):
        x, y = room_at(l, MODES.index(l["mode"]) if l.get("mode") in MODES else 0)
        if x == 255:
            continue
        w, h = int(num(l.get("w"), 20)), int(num(l.get("h"), 13))
        name = 'Room %d ("%s")' % (i + 1, l.get("name") or "")
        if w % 20 or h % 13:
            notes.append("%s should be a whole number of screens: 20, 40, 60... tiles wide and 13, 26, 39... tiles high." % name)
        if i > 63:
            notes.append("%s comes after level 64. The game can't remember what is taken there." % name)
        for cy in range(y, y + -(-h // 13)):
            for cx in range(x, x + -(-w // 20)):
                if cx > 31 or cy > 31:
                    problems.append("%s sticks out of the map. The map is 32 x 32 screens." % name)
                    break
                if (cx, cy) in taken:
                    problems.append("%s lies on top of room %d on the map. Move one of them." % (name, taken[cx, cy] + 1))
                    break
                taken[cx, cy] = i
            else:
                continue
            break


def genesis_color(hexcolor):
    """#rrggbb -> the console's 0000BBB0GGG0RRR0 word."""
    n = int(hexcolor.lstrip("#"), 16)
    c = [min(7, int(((n >> s) & 255) / 255 * 7 + 0.5)) for s in (16, 8, 0)]
    return c[0] << 1 | c[1] << 5 | c[2] << 9


def plain(text):
    text = str(text or "").replace("\u2019", "'").replace("\u2013", "-").replace("\u2014", "-")
    for a, b in (("ß", "ss"), ("æ", "ae"), ("ø", "o"), ("Æ", "AE"), ("Ø", "O")):
        text = text.replace(a, b)
    text = unicodedata.normalize("NFKD", text)
    return "".join(c for c in text if c == "\n" or 32 <= ord(c) < 127)


def every_act(acts):
    """All actions of a rule, also those behind the answers to a question."""
    for a in acts or []:
        yield a
        for q in a.get("answers") or [] if a.get("act") == "ask" else []:
            yield from every_act(q.get("do"))


def game_acts(p):
    """All actions of a game: those of the rules, and those behind the rows of the menus."""
    for r in p.get("rules") or []:
        yield from every_act(r.get("do"))
    yield from every_act(scenes.menu_acts(p))


def cstr(text):
    out = ""
    for c in text:
        out += {"\n": "\\n", "\f": "\\f", '"': '\\"', "\\": "\\\\", "?": "\\?"}.get(c, c)
    return '"%s"' % out


def wrap(text, width=34, per_page=4):
    """Word-wraps a message and splits it into pages."""
    rows = []
    for para in plain(text).split("\n"):
        row = ""
        for word in para.split():
            while len(word) > width:
                if row:
                    rows.append(row)
                    row = ""
                rows.append(word[:width])
                word = word[width:]
            if row and len(row) + 1 + len(word) > width:
                rows.append(row)
                row = word
            else:
                row = (row + " " + word).strip()
        rows.append(row)
    while rows and not rows[-1]:
        rows.pop()
    pages = ["\n".join(rows[i:i + per_page]) for i in range(0, len(rows), per_page)]
    return "\f".join(pages)


def array(ctype, name, values, fmt="%d", per=16):
    values = list(values) or [0]
    rows = [",".join(fmt % v for v in values[i:i + per]) for i in range(0, len(values), per)]
    return "const %s %s[] = {\n%s\n};\n" % (ctype, name, ",\n".join(rows))


def pattern(rows, x, y):
    return tuple(r[x:x + 8] for r in rows[y:y + 8])


def words(pat):
    return [int(r, 16) for r in pat]


def num(v, default=0, lo=None, hi=None):
    try:
        v = float(v)
        if math.isnan(v) or math.isinf(v):
            v = default
    except (TypeError, ValueError):
        v = default
    if lo is not None:
        v = max(lo, v)
    if hi is not None:
        v = min(hi, v)
    return v


def fx(v, limit=12):
    return int(round(num(v, 0, -limit, limit) * 256))


def ref(value, count):
    """An index into another list, 255 when missing."""
    v = int(num(value, -1))
    return v if 0 <= v < count else 255


def cname(prefix, text, used):
    s = re.sub(r"[^A-Z0-9]+", "_", plain(text).upper()).strip("_") or "X"
    s = prefix + s
    base, n = s, 2
    while s in used:
        s, n = "%s_%d" % (base, n), n + 1
    used.add(s)
    return s


# ------------------------------------------------------------------ graphics
class TileBank:
    """8x8 background patterns, shared between tiles and mirrored where possible.
    Numbers are pattern | console attributes << 16."""

    def __init__(self):
        self.data, self.index, self.falls = [], {}, {}
        self.add(("0" * 8,) * 8)

    def add(self, pat):
        for hf in (0, 1):
            for vf in (0, 1):
                p = tuple(r[::-1] for r in pat) if hf else pat
                p = p[::-1] if vf else p
                if p in self.index:
                    return self.index[p] | hf << 27 | vf << 28
        self.index[pat] = len(self.data)
        self.data.append(pat)
        return self.index[pat]


def grid(px, w, h):
    px = re.sub(r"[^0-9a-f]", "0", str(px or "").lower())[:w * h].ljust(w * h, "0")
    return [px[i * w:(i + 1) * w] for i in range(h)]


def collision_box(frames, w, h, own=None):
    """Tight box around what is drawn in the first frame, the same on both sides. own = box picked by the maker."""
    if own and len(own) == 4:
        x, y = int(num(own[0], 0, 0, w - 4)), int(num(own[1], 0, 0, h - 4))
        return x, y, int(num(own[2], w, 4, w - x)), int(num(own[3], h, 4, h - y))
    rows = frames[0]
    ys = [y for y in range(h) if rows[y].strip("0")]
    if not ys:
        return 0, 0, w, h
    left = min(len(r) - len(r.lstrip("0")) for r in rows if r.strip("0"))
    right = min(len(r) - len(r.rstrip("0")) for r in rows if r.strip("0"))
    side = min(min(left, right) + (1 if w >= 16 else 0), w // 2 - 2)
    top = ys[0]
    return side, top, w - 2 * side, ys[-1] - top + 1


def shape(px):
    """What is drawn in a 16 x 16 tile, one bit per pixel, and the angle of its edge (0..127, 64 = upright)."""
    solid = [[int(px[y][x] != "0") for x in range(16)] for y in range(16)]
    at = lambda x, y: solid[max(0, min(15, y))][max(0, min(15, x))]
    xx = yy = xy = 0
    for y in range(16):
        for x in range(16):
            gx = sum(at(x + 1, y + i) - at(x - 1, y + i) for i in (-1, 0, 1))
            gy = sum(at(x + i, y + 1) - at(x + i, y - 1) for i in (-1, 0, 1))
            xx, yy, xy = xx + gx * gx, yy + gy * gy, xy + gx * gy
    if xx + yy == 0:
        return [0xFFFF if solid[0][0] else 0] * 16, 0
    normal = 0.5 * math.atan2(2 * xy, xx - yy)          # direction across the edge
    along = normal + math.pi / 2
    return [int("".join(map(str, r)), 2) for r in solid], round(-along / math.pi * 128) % 128


def bigger(g):
    """Doubles a picture and keeps its diagonals smooth (Scale2x)."""
    h, w = len(g), len(g[0])
    at = lambda x, y: g[y][x] if 0 <= x < w and 0 <= y < h else "0"
    out = []
    for y in range(h):
        r1, r2 = [], []
        for x in range(w):
            p, a, b, c, d = at(x, y), at(x, y - 1), at(x + 1, y), at(x - 1, y), at(x, y + 1)
            r1 += [a if c == a and c != d and a != b else p, b if a == b and a != c and b != d else p]
            r2 += [c if d == c and d != b and c != a else p, d if b == d and b != a and d != c else p]
        out += [r1, r2]
    return out


def tilted(g, degrees, cx, cy):
    """A picture turned counterclockwise round a point."""
    h, w = len(g), len(g[0])
    big = bigger(bigger(g))
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    out = [["0"] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            dx, dy = x + 0.5 - cx, y + 0.5 - cy
            u, v = int((cx + dx * c - dy * s) * 4), int((cy + dx * s + dy * c) * 4)
            if 0 <= u < w * 4 and 0 <= v < h * 4:
                out[y][x] = big[v][u]
    return ["".join(q) for q in out]


def small_picture(sheet, pal):
    """The first picture of a sprite in 8x8 dots for the status bar: rows of colours, None = nothing."""
    f = sheet.frames[0]
    dots = [(x, y) for y, r in enumerate(f) for x, c in enumerate(r) if c != "0"]
    if not dots:
        return [[None] * 8] * 8
    x0, y0 = min(x for x, y in dots), min(y for x, y in dots)
    w, h = max(x for x, y in dots) - x0 + 1, max(y for x, y in dots) - y0 + 1
    n = max(w, h, 8)
    x0, y0 = x0 - (n - w) // 2, y0 - (n - h) // 2
    out = []
    for r in range(8):
        out.append([])
        for c in range(8):
            cell = [f[y][x] if 0 <= y < len(f) and 0 <= x < len(f[0]) else "0"
                    for y in range(y0 + r * n // 8, max(y0 + (r + 1) * n // 8, y0 + r * n // 8 + 1))
                    for x in range(x0 + c * n // 8, max(x0 + (c + 1) * n // 8, x0 + c * n // 8 + 1))]
            full = [pal[int(q, 16)] for q in cell if q != "0"]
            lit = [q for q in full if q & 0xCCC] or full
            out[-1].append(max(sorted(set(lit)), key=lit.count) if len(full) * 2 >= len(cell) else None)
    return out


class Sheet:
    """All pictures of one sprite, sorted by animation."""

    def __init__(self, s, runner):
        self.w, self.h = w, h = [int(num(s.get(k), 16, 8, 96)) // 8 * 8 for k in ("w", "h")]
        self.size, self.speed, self.rot, self.stream = w * h // 64, s.get("speed"), 0, False
        groups = [[] for _ in TAGS]
        for f in s.get("frames") or [{}]:
            tag = f.get("tag", "Stand")
            groups[TAGS.index(tag) if tag in TAGS else 0].append(grid(f.get("px"), w, h))
        if not groups[0]:
            groups[0] = [next(g for g in groups if g)[0]]
        self.start, self.length, self.frames = [], [], []
        for g in groups:
            self.start.append(len(self.frames))
            self.length.append(len(g))
            self.frames += g
        self.box = bx, by, bw, bh = collision_box(self.frames, w, h, s.get("box"))
        if runner:                              # tilted running for hills and loops
            self.rot = len(self.frames)
            self.frames = self.frames + [tilted(g, a, bx + bw / 2, by + bh / 2)
                                         for q in (groups[1] or groups[0], groups[TAGS.index("Run")])
                                         for a in (45, 90, 135) for g in q]
        if len(self.frames) > 254:
            raise BuildError('Sprite "%s" has too many frames.' % s.get("name", "?"))
        self.used = {int(c, 16) for f in self.frames for r in f for c in set(r)}

    def cut(self, f):
        return cut(f, self.w, self.h)


def cut(f, w, h):
    """The words of a picture: parts of at most 32 x 32 pixels, each stored column by column."""
    out = []
    for px in range(0, w, 32):
        for py in range(0, h, 32):
            for x in range(px, min(px + 32, w), 8):
                for y in range(py, min(py + 32, h), 8):
                    out += words(pattern(f, x, y))
    return out


FONTS = ("racer", "chunky", "tech")     # own letters: 8x8 at the top of the picture, 16x16 below


def letters(kind):
    """The letters of a game: two functions that say if a point is set, one for 8x8 and one for 16x16."""
    own = kind in FONTS
    img = Image.open(os.path.join(tc.HERE, "fonts", kind + ".png") if own else os.path.join(tc.HERE, "font.png")).convert("L")
    small = lambda c, x, y: bool(img.getpixel((c % 16 * 8 + x, c // 16 * 8 + y)))
    if own:
        return small, lambda c, x, y: bool(img.getpixel((c % 8 * 16 + x, 48 + c // 8 * 16 + y)))
    return small, lambda c, x, y: small(c, x // 2, y // 2)



def font_rows(kind):
    """The small letters for the editor: eight bytes each."""
    small = letters(kind)[0]
    return [sum(small(c, x, y) << 7 - x for x in range(8)) for c in range(96) for y in range(8)]


def hearts():
    return dict(zip(("heart", "gone"), HEART))


def big_letters(kind):
    """The 64 big letters for level cards, four patterns each, and two patterns for the band behind them."""
    big, out = letters(kind)[1], []
    for c in range(64):
        for tx, ty in ((0, 0), (8, 0), (0, 8), (8, 8)):
            out += [int("".join("%x" % (2 + (ty + y) // 2) if big(c, tx + x, ty + y) else "0" for x in range(8)), 16) for y in range(8)]
    return out + [0xAAAAAAAA] * 8 + [0xBBBBBBBB] * 4 + [0] * 4


def title_graphics(title, colors, kind=""):
    """The game's name in big letters with outline: (patterns, 4x40 map, palette)."""
    big = letters(kind)[1]
    text = plain(title).strip().upper() or "MY GAME"
    rows, row = [], ""
    for word in text.split():
        if row and len(row) + 1 + len(word) > 19:
            rows.append(row)
            row = word
        else:
            row = (row + " " + word).strip()
    rows = [r[:19] for r in (rows + [row])][:2]
    img = [[0] * 320 for _ in range(32)]
    top = 8 if len(rows) == 1 else 0
    for n, line in enumerate(rows):
        x0 = (320 - 16 * len(line)) // 2
        for i, ch in enumerate(line):
            c = ord(ch) - 32
            for y in range(16):
                for x in range(16):
                    if big(c, x, y):
                        img[top + n * 16 + y][x0 + i * 16 + x] = 2 + y // 2
    out = [r[:] for r in img]
    for y in range(32):
        for x in range(320):
            if not img[y][x]:
                near = [img[b][a] for a in range(max(0, x - 1), min(320, x + 2))
                        for b in range(max(0, y - 1), min(32, y + 2))]
                if any(near):
                    out[y][x] = 1
    lines = ["".join("%x" % v for v in r) for r in out]
    bank, index, tmap = [], {}, []
    for ty in range(4):
        r = []
        for tx in range(40):
            p = pattern(lines, tx * 8, ty * 8)
            if p not in index:
                index[p] = len(bank)
                bank.append(p)
            r.append(index[p])
        tmap.append(r)
    a, b = [[int(c.lstrip("#")[i:i + 2], 16) for i in (0, 2, 4)] for c in colors]
    pal = ["#000000", "#000000"]
    for i in range(8):
        pal.append("#" + "".join("%02x" % int(a[k] + (b[k] - a[k]) * i / 7) for k in range(3)))
    pal += ["#" + "".join("%02x" % int(v * k) for v in b) for k in (.45, .8)] + ["#000000"] * 2 + ["#000000", "#ffffff"]
    return bank, tmap, pal


# ------------------------------------------------------------------ sound
# algorithm, feedback, then 4 operators: detune, multiple, level (0 loud), attack, decay, sustain rate,
# sustain level (0 loud), release
INSTRUMENTS = {
    # for sound effects
    "Chime": (4, 3, [(0, 7, 38, 31, 14, 6, 3, 6), (0, 2, 8, 31, 11, 7, 2, 6),
                     (3, 5, 44, 31, 12, 6, 4, 6), (5, 4, 16, 31, 12, 8, 2, 6)]),
    "Coil": (0, 6, [(3, 3, 34, 31, 6, 2, 3, 6), (0, 1, 36, 31, 8, 3, 3, 6),
                    (5, 2, 30, 31, 7, 2, 2, 6), (0, 1, 4, 31, 5, 4, 1, 7)]),
    "Rev": (4, 6, [(0, 2, 24, 26, 2, 0, 1, 6), (3, 1, 8, 24, 2, 1, 1, 8),
                   (0, 5, 34, 28, 4, 0, 2, 6), (5, 2, 12, 24, 3, 1, 1, 8)]),
    "Boom": (4, 7, [(0, 0, 8, 31, 5, 2, 2, 5), (0, 0, 2, 31, 9, 6, 2, 5),
                    (6, 1, 12, 31, 7, 3, 2, 5), (2, 1, 6, 31, 10, 7, 2, 5)]),
    "Bumper bell": (5, 5, [(0, 3, 26, 31, 10, 4, 3, 7), (3, 1, 8, 31, 9, 6, 2, 7),
                           (7, 1, 9, 31, 9, 6, 2, 7), (0, 2, 18, 31, 12, 8, 3, 7)]),
    "Thud": (0, 5, [(0, 1, 30, 31, 16, 8, 6, 9), (0, 0, 26, 31, 15, 6, 5, 9),
                    (0, 1, 22, 31, 14, 6, 5, 9), (0, 0, 2, 31, 12, 9, 3, 9)]),
    "Squeal": (3, 7, [(1, 9, 32, 31, 2, 0, 1, 8), (5, 4, 38, 31, 3, 0, 1, 8),
                      (2, 6, 34, 31, 3, 0, 1, 8), (0, 3, 16, 28, 4, 2, 1, 9)]),
    "Glow": (6, 4, [(0, 2, 30, 18, 4, 1, 2, 5), (3, 1, 10, 16, 4, 2, 1, 6),
                    (0, 2, 16, 14, 4, 2, 1, 6), (5, 4, 24, 12, 5, 3, 2, 6)]),
    "Piano": (2, 5, [(3, 1, 28, 31, 12, 4, 3, 5), (0, 4, 45, 31, 14, 6, 4, 5),
                     (0, 2, 40, 31, 13, 5, 3, 5), (0, 1, 6, 31, 10, 5, 2, 7)]),
    "Synth lead": (4, 5, [(3, 1, 27, 31, 5, 0, 1, 7), (0, 1, 10, 28, 6, 0, 1, 8),
                          (5, 2, 32, 31, 5, 0, 1, 7), (0, 1, 12, 28, 6, 0, 1, 8)]),
    "Brass": (3, 6, [(0, 1, 26, 18, 6, 0, 1, 8), (0, 1, 38, 20, 7, 0, 1, 8),
                     (0, 1, 34, 19, 6, 0, 1, 8), (0, 1, 6, 22, 5, 0, 0, 9)]),
    "Bell": (4, 0, [(0, 7, 34, 31, 10, 6, 5, 4), (0, 2, 12, 31, 9, 6, 4, 4),
                    (3, 3, 42, 31, 10, 6, 5, 4), (0, 1, 10, 31, 8, 5, 4, 4)]),
    "Organ": (7, 0, [(0, 1, 16, 31, 0, 0, 0, 10), (0, 2, 18, 31, 0, 0, 0, 10),
                     (0, 4, 24, 31, 0, 0, 0, 10), (0, 1, 20, 31, 0, 0, 0, 10)]),
    "Strings": (4, 3, [(2, 1, 34, 14, 4, 0, 1, 6), (0, 1, 12, 13, 3, 0, 0, 6),
                       (6, 1, 36, 14, 4, 0, 1, 6), (3, 2, 16, 13, 3, 0, 0, 6)]),
    "Slap bass": (0, 5, [(0, 5, 36, 31, 16, 6, 4, 8), (0, 1, 34, 31, 14, 5, 3, 8),
                         (0, 1, 24, 31, 12, 4, 2, 8), (0, 1, 4, 31, 8, 4, 2, 9)]),
    "Round bass": (4, 3, [(0, 1, 30, 31, 9, 3, 2, 8), (0, 1, 7, 31, 7, 2, 1, 9),
                          (0, 2, 40, 31, 9, 3, 3, 8), (0, 1, 14, 31, 7, 2, 1, 9)]),
}


def patch(name, volume):
    """The register values for one instrument. volume 0..15."""
    cut = int((15 - num(volume, 12, 0, 15)) * 3)
    own = re.match(r"#([0-9a-fA-F]{50})$", str(name or ""))      # an instrument from a file: its register values
    if own or name in BANK:                    # register order: operators 1, 3, 2, 4
        regs = list(bytes.fromhex(own[1] if own else BANK[name]))
        for i in {4: [2, 3], 5: [1, 2, 3], 6: [1, 2, 3], 7: [0, 1, 2, 3]}.get(regs[0] & 7, [3]):
            regs[5 + i] = min(127, regs[5 + i] + cut)
        return regs
    alg, fb, ops = INSTRUMENTS.get(name) or INSTRUMENTS["Piano"]
    carriers = {0: [3], 1: [3], 2: [3], 3: [3], 4: [1, 3], 5: [1, 2, 3], 6: [1, 2, 3], 7: [0, 1, 2, 3]}[alg]
    regs = [[], [], [], [], [], []]
    for i in (0, 2, 1, 3):              # register order: operators 1, 3, 2, 4
        dt, mul, tl, ar, dr, sr, sl, rr = ops[i]
        if i in carriers:
            tl = min(127, tl + cut)
        for r, v in zip(regs, (dt << 4 | mul, tl, ar, dr, sr, sl << 4 | rr)):
            r.append(v)
    return [fb << 3 | alg] + sum(regs, [])


def fm_tune(s):
    """[(half notes up, frames)] from "0:4 5:4 12:26"; an empty tune is one long note."""
    out = []
    for w in str(s.get("tune") or "").replace(",", " ").split()[:16]:
        m = re.match(r"(-?\d+)(?::(\d+))?$", w)
        if m:
            out.append((max(-48, min(48, int(m[1]))), max(1, min(120, int(m[2] or 6)))))
    return out or [(0, int(num(s.get("length"), 12, 1, 120)))]


def fm_steps(s):
    """One (pitch, quieter, strike) entry per screen frame for a sound on the FM chip."""
    tune = fm_tune(s)
    n = min(240, sum(f for _, f in tune))
    f0, f1 = num(s.get("start"), 440, 60, 8000), num(s.get("end"), 440, 60, 8000)
    step, wob = num(s.get("jump"), 0, -24, 24), num(s.get("wobble"), 0, 0, 12)
    ring, one = int(num(s.get("ring"), 12, 0, 60)), len(tune) == 1
    out, i = [], 0
    for k, (up, frames) in enumerate(tune):
        for j in range(frames):
            if i >= n:
                break
            t = i / max(1, n - 1)
            f = f0 * (f1 / f0) ** t * 2 ** (up / 12)
            if one and t >= 0.35:
                f *= 2 ** (step / 12)
            if wob:
                f *= 2 ** (math.sin(i * 1.6) * wob / 12)
            cut = int(t * t * 40) if s.get("fade", True) else 0
            ctl = (1 if not j else 0) | (4 if s.get("swap") and not i else 0)
            out.append((fm_pitch(f), cut, ctl))
            i += 1
    p, cut, _ = out[-1]
    return out + [(p, cut, 0 if i else 2) for i in range(ring)]


def fm_pitch(f):
    block = 0
    n = 144 * f * 2 ** 21 / 7670454
    while n >= 1300 and block < 7:
        n /= 2
        block += 1
    return block << 11 | int(min(2047, n))


def sound_steps(s):
    """One (tone, attenuation, noise) entry per screen frame. The editor's preview uses the same maths."""
    n = int(num(s.get("length"), 12, 1, 120))
    f0, f1 = num(s.get("start"), 440, 60, 8000), num(s.get("end"), 440, 60, 8000)
    vol, wave = num(s.get("volume"), 12, 0, 15), s.get("wave", "square")
    if wave == "fm":                    # the noise that goes along with it
        vol, wave = num(s.get("hiss"), 0, 0, 15), "noise"
        n = min(120, sum(x for _, x in fm_tune(s))) if vol else 0
    jump, wob = num(s.get("jump"), 0, -24, 24), num(s.get("wobble"), 0, 0, 12)
    out = []
    for i in range(n):
        t = i / max(1, n - 1)
        f = f0 * (f1 / f0) ** t
        if t >= 0.35:
            f *= 2 ** (jump / 12)
        if wob:
            f *= 2 ** (math.sin(i * 1.6) * wob / 12)
        att = 15 - vol * ((1 - t * 0.9) if s.get("fade", True) else 1)
        att = int(min(15, max(0, round(att))))
        tone = 15 if wave == "noise" else att
        rate = 0 if f > 1500 else 1 if f > 500 else 2
        noise = rate << 4 | (15 if wave == "square" else att)
        out.append((int(min(1023, max(1, 111861 / f))), tone, noise))
    return out


# ------------------------------------------------------------------ data.c
def generate(p, start_level=None, full=None):
    """Returns (data.c, names.h, info). Raises BuildError with a message for the person making the game.
    full: a fullcolor.Full() that wants to know what everything looked like before it was fitted into 64 colours."""
    problems, notes = [], []
    tiles, sprites, objects = p.get("tiles") or [], p.get("sprites") or [], p.get("objects") or []
    bits = {}
    if any(l.get("mode") == "puzzle" for l in p.get("levels") or []):           # the pieces the project lacks
        tiles, p = list(tiles), dict(p, palettes=list(p.get("palettes") or [[]]))
        bits = puzzles.add_to(p["palettes"], tiles)
    levels, rules = p.get("levels") or [], p.get("rules") or []
    sounds, songs, st = p.get("sounds") or [], p.get("songs") or [], p.get("settings") or {}
    for what, items, limit in (("tiles", tiles, 16000), ("sprites", sprites, 250), ("objects", objects, 250),
                               ("levels", levels, 99), ("rules", rules, 250), ("sounds", sounds, 200),
                               ("songs", songs, 50)):
        if len(items) > limit:
            problems.append("There are %d %s. The most that fits is %d." % (len(items), what, limit))
    if not levels:
        problems.append("The game has no levels. Add one on the Levels tab.")
    if not tiles:
        problems.append("The game has no tiles. Add one on the Tiles tab.")
    if problems:
        raise BuildError("\n".join(problems))
    menu = st.get("titleMenu") or {}
    listen = any(r[0] == "options" for r in scenes.title_rows(p)) and "sound" in (menu["options"] if isinstance(menu.get("options"), list) else scenes.OPTIONS)
    sound = parts.Used(sounds, ref, listen or parts.wanted_by_code(p, "sound"))        # a sound test plays them all
    song = parts.Used(songs, ref, listen or parts.wanted_by_code(p, "song"))
    fights = Battle(p, levels, num, ref, notes)
    levels, real = fights.levels, len(levels)          # the hidden levels battles are drawn on come last

    # ground with a pattern bigger than a tile: every cell gets the part of the pattern that belongs there
    if p.get("walls") and any(t.get("mask") for t in tiles):
        made, levels = {}, list(levels)
        for i, l in enumerate(levels):
            l = levels[i] = dict(l)
            for layer, w in (("map", int(num(l.get("w"), 20, 1, 1000))), ("back", 32)):
                if l.get(layer):
                    l[layer], tiles = dress.level(tiles, p["walls"], l[layer], w, made)

    # the second player: a figure of their own, or the first one in other colours
    partner = 255
    if st.get("twoPlayers"):
        first = next((o for l in levels for t in l.get("things") or [] if ref(t.get("o"), len(objects)) != 255
                      for o in [objects[t["o"]]] if o.get("kind") == "player"), None)
        own = ref(st.get("partner"), len(objects))
        o = objects[own] if own != 255 and objects[own].get("kind") == "player" else first
        n = ref(o.get("sprite"), len(sprites)) if o else 255
        if n != 255 and len(objects) < 250 and len(sprites) < 250:
            s = dict(sprites[n])
            if o is first:
                pals = p.get("palettes") or [[]]
                row = s.get("pal") if isinstance(s.get("pal"), int) and 0 <= s["pal"] < len(pals) else 0
                p = dict(p, palettes=pals + [[c[0] + c[5:7] + c[3:5] + c[1:3] if len(c) == 7 else c for c in pals[row]]])
                s["pal"] = len(pals)
            partner = len(objects)
            sprites, objects = sprites + [s], objects + [dict(o, kind="partner", sprite=len(sprites), name="Player 2")]

    out = ['/* Made by Ebbur Studio. Do not edit: this file is written again on every build. */\n#include "engine.h"\n']
    texts = []

    def text_id(t):
        t = wrap(t)
        if not t:
            return 0xFFFF
        if t not in texts:
            texts.append(t)
        return texts.index(t)

    # palettes
    rows = [[genesis_color(c) for c in (list(r) + ["#000000"] * 16)[:16]] for r in (p.get("palettes") or [[]])[:250]]
    row_of = lambda v, d: v if isinstance(v, int) and 0 <= v < len(rows) else min(d, len(rows) - 1)

    # font: black background, white letters
    small = letters((p.get("settings") or {}).get("font"))[0]
    fw = []
    for c in range(96):
        for y in range(8):
            fw.append(int("".join("f" if small(c, x, y) else "e"
                                  for x in range(8)), 16))
    if bits:                                        # a narrow 10 for the numbers around a picture (puzzles.h)
        fw[64 * 8:65 * 8] = [int(r, 16) for r in puzzles.TEN]
    out.append(array("u32", "g_font", fw, "0x%08X", 8))
    out.append(array("u32", "g_clearFont", hud.clear(fw), "0x%08X", 8))

    # tiles that slopes and loops are made of
    shapes, which, known = [], [], {}
    for t in tiles:
        if t.get("type") in ("slope", "loopl", "loopr"):
            drawn = grid(t["type"] != "slope" and t.get("outline") or t.get("px"), 16, 16)    # outline: a ring with rock or a wall drawn round it
            outline = "".join("." if c == "0" else "#" for r in drawn for c in r)    # looks share their shapes
            if outline not in known:
                known[outline] = len(shapes)
                shapes.append(shape(drawn))
            which.append(known[outline])
        else:
            which.append(0)
    out.append(array("u8", "g_shapeAngle", [a for _, a in shapes] or [0]))
    out.append("const u16 g_shapes[][16] = {%s};\n" % ",\n".join(
        "{%s}" % ",".join("0x%04X" % v for v in m) for m, _ in shapes or [([0] * 16, 0)]))

    # sprites
    homeless = []                                       # rooms without a goal: enough that one of them has it
    placed = [{} for _ in levels]
    for q, l in zip(placed, levels):
        for t in l.get("things") or []:
            k = ref(t.get("o"), len(objects))
            if k != 255:
                q[k] = q.get(k, 0) + 1
    boom = ref(st.get("boom"), len(sprites))
    shots = {ref(o.get("shot"), len(sprites)) for o in objects if o.get("shoots") or o.get("kind") == "boss" or o.get("trick") in PIECES or pictured(o) or armed(o)} - {255}
    looks_too = ownpowers.looks(objects, len(sprites))              # what the hero can look like with a power-up
    sheets = [Sheet(s, any(o.get("kind") == "player" and o.get("momentum") and (n in looks_too or ref(o.get("sprite"), len(sprites)) == n)
                           for o in objects)) for n, s in enumerate(sprites or [{}])]
    if any(l.get("mode") == "topdown" for l in p.get("levels") or []):
        for n in [ref(o.get("sprite"), len(sprites)) for o in objects if o.get("kind") == "player"] + sorted(looks_too):
            if n != 255 and sheets[n].box[3] <= 24:
                bx, by, bw, bh = sheets[n].box          # seen from above only the feet take up room: fits in one-tile passages
                w, h = min(bw, 14), min(bh, 14)
                sheets[n].box = bx + (bw - w) // 2, by + bh - h, w, h
    sdefs = []
    duels = [bool(l.get("duel")) and l.get("mode") == "brawl" for l in levels]      # the rival of a duel is alone too
    rivals = [i for i, o in enumerate(objects) if str(o.get("kind")).startswith("enemy") and any(q.get(i) for q in placed)
              and all(d or not q.get(i) for d, q in zip(duels, placed))]
    for n, s in enumerate(sheets):
        users = [i for i, o in enumerate(objects) if ref(o.get("sprite"), len(sprites)) == n]
        s.stream = bool(users) and all(objects[i].get("kind") in SINGLE or i in rivals for i in users) and n not in shots and n != boom \
            and all(sum(q.get(i, 0) for i in users) <= 1 for q in placed)
        # moving decorations all show the same picture, so one is enough in video memory
        s.stream = s.stream or len(s.frames) > 1 and bool(users) and all(objects[i].get("kind") == "decoration" for i in users) and n not in shots \
            and n != boom and not any(l.get("mode") == "race" and any(q.get(i) for i in users) for l, q in zip(levels, placed))
        sdefs.append("{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,{%s},{%s},%d}" % (
            s.stream, len(s.frames), s.w, s.h, s.size, *s.box, int(num(s.speed, 8, 1, 60)),
            ",".join(map(str, s.start)), ",".join(map(str, s.length)), s.rot))
    out.append("const SpriteDef g_sprites[] = {\n%s\n};\n" % ",\n".join(sdefs))

    # objects
    gravity = num(st.get("gravity"), 0.25, 0.05, 1)
    own_kind = lambda v: v if ref(v, len(objects)) != 255 and v < 104 and objects[v].get("kind") == "collectible" and objects[v].get("own") else 255
    odefs, own_powers = [], ownpowers.Powers(len(sprites), notes)
    for o in objects:
        name = o.get("name", "?")
        kind = 0 if o.get("kind") == "partner" else KINDS.index(o["kind"]) if o.get("kind") in KINDS else 16
        sp = ref(o.get("sprite"), len(sprites))
        if sp == 255:
            problems.append('Object "%s" has no sprite. Pick one on the Objects tab.' % name)
            sp = 0
        shot = ref(o.get("shot"), len(sprites))
        is_boss = o.get("kind") == "boss"
        is_enemy, is_player = 1 <= kind <= 4, kind == 0
        steps = [s for s in o.get("steps") or [] if s.get("do") in STEPS][:16] if is_boss else []
        if steps:
            steps = boss_steps(o, steps, name, notes)
        shoots = bool(o.get("shoots") or any(s["do"] in BOSS_SHOTS for s in steps)) and shot != 255
        if o.get("shoots") and shot == 255 and (is_enemy or is_player or o.get("kind") == "mount" or ownpowers.is_own(o)):
            notes.append('"%s" is set to shoot but has no shot sprite.' % name)
        flags = sum(v for k, v in FLAGS if o.get(k) and (k != "shoots" or shoots))
        wares = fights.troop(o)
        if wares:
            out.append("static const Ware wares%d[] = {%s};\n" % (len(odefs), ",".join("{%d,0,%d}" % w for w in wares)))
        if o.get("kind") == "item":             # what the player can do with it
            flags = dict(FLAGS + [("weapon", 16)]).get(o.get("gives"), 0) if o.get("gives") in ("doublejump", "walljump", "hook", "weapon") else 0
            if len(odefs) >= 104:
                problems.append('"%s" is number %d in the list of objects. Things for the bag must be among the first 104.' % (name, len(odefs) + 1))
            if pictured(o) and shot == 255:
                notes.append('"%s" needs a picture of the %s. Pick one on the Objects tab.' % (name, o["gives"]))
        if o.get("kind") == "shop":
            wares = [(w["obj"], int(num(w.get("price"), 10, 0, 999))) for w in o.get("wares") or []
                     if ref(w.get("obj"), len(objects)) != 255 and objects[w["obj"]].get("kind") in PICKUPS][:10]
            if not wares:
                notes.append('The shop "%s" has nothing to sell. Add something on the Objects tab.' % name)
            else:
                out.append("static const Ware wares%d[] = {%s};\n" % (len(odefs), ",".join("{%d,%d,%d}" % (w[0], own_kind(o.get("money")), w[1]) for w in wares)))
        if any(s["do"] in BOSS_SHOTS for s in steps) and shot == 255:
            notes.append('"%s" is told to shoot but has no shot sprite.' % name)
        jump = -math.sqrt(2 * gravity * num(o.get("jump"), 3.5, 0.5, 12) * 16 + gravity * gravity) * 256
        reach = int(num(o.get("range"), 0, 0, 100) * 16)
        rate = int(num(o.get("rate"), 1, 0.05, 4.2) * 60) if shoots else 0
        speed = fx(o.get("speed", 1))
        if o.get("kind") == "spring":
            speed = max(-3800, min(3800, round(num(o.get("push"), 0, -14, 14) * 256)))
            if o.get("flat"):
                jump = 0
        elif o.get("kind") == "bumper":
            speed = round(num(o.get("power"), 7, 2, 14) * 256)
        elif o.get("kind") == "spikes":
            rate = int(num(o.get("rate"), 0, 0, 4.2) * 60)
        k, trick, plan = o.get("kind"), 0, 0
        hp = num(o.get("hits"), 1, 1, 8) if k == "bumper" and o.get("hits") else num(o.get("health"), 1, 1, 8 if is_player else 250)
        damage = num(o.get("damage"), 1, 0, 99)
        if k == "collectible":
            own = bool(o.get("own"))
            flags = 0x4000 * own + 0x8000 * (own and bool(o.get("show")))
            trick = COLLECT_GIVES.index(o["gives"]) if o.get("gives") in COLLECT_GIVES else 0
            damage = COLLECT_DRIFT.index(o["drift"]) if o.get("drift") in COLLECT_DRIFT else 0
            hp, rate = num(o.get("amount"), 1, 1, 99), int(num(o.get("every"), 1, 1, 250))
            if own and len(odefs) >= 104:
                problems.append('"%s" is number %d in the list of objects. Things with their own counter must be among the first 104.' % (name, len(odefs) + 1))
        drop = o.get("drop")
        if k == "item" and o.get("gives") in ITEM_POWERS:
            trick = ITEM_POWERS.index(o["gives"])
            hp = num(o.get("amount"), 5, 1, 99)
        elif k == "door":
            trick, drop = LOCKS.index(o["lock"]) if o.get("lock") in LOCKS and not o.get("byButton") else 0, None
            if trick == 4:
                drop = o.get("opener")
                if ref(drop, len(objects)) == 255 or objects[drop].get("kind") != "item":
                    notes.append('The door "%s" has no thing that opens it. Pick one on the Objects tab.' % name)
        turn = {"left": (-1, 0), "right": (1, 0), "up": (0, -1), "down": (0, 1)}.get(o.get("way"))
        if k == "platform":
            trick = PLATFORM_MOVES.index(o["moves"]) if o.get("moves") in PLATFORM_MOVES else 0
            jump = 0
            if trick in (1, 2):                 # the length of the chain, and how far around in each frame
                reach = max(reach, 16)
                jump = max(-3000, min(3000, speed * 40 // reach))
            elif trick == 3:
                reach = max(reach, 16)
            elif trick == 4 and o.get("way") == "left":
                speed = -speed
            elif trick == 7:
                rate = int(num(o.get("rate"), 1.5, .5, 4) * 60)
            elif trick == 6:
                reach = max(4, min(reach or 24, 40))
            elif trick == 5:
                dx, dy = turn or (0, -1)
                speed, flags, reach = speed * (dx + dy), flags | 1 if dy else flags & ~1, max(reach, 32)
        elif is_enemy and k != "boss" and o.get("trick") in ENEMY_TRICKS:
            trick = ENEMY_TRICKS.index(o["trick"])
            if trick in (1, 2, 3):
                rate = max(rate, 60) if trick == 1 else 30
                reach = max(reach, 48)
            if trick in (5, 8, 10):
                rate = max(40, min(150, int(num(o.get("rate"), 1.5, 0.05, 4.2) * 60))) if trick == 8 else 0
                reach = max(reach, 64) if trick != 8 else reach
            if ENEMY_TRICKS[trick] in PIECES:
                shot, rate = ref(o.get("shot"), len(sprites)), 0      # the pieces of the bomb; it does not shoot
        elif k == "spring":
            trick = 2 if o.get("board") else 1 if o.get("charge") else 0
        elif is_player and any(o.get(v) for v in HERO_TRICKS):
            trick = sum(n for v, n in HERO_TRICKS.items() if o.get(v))
            reach = int(num(o.get("reach"), 20, 8, 48))
            if armed(o):                        # engine/arms.h: the picture of the hands
                plan = (ref(o.get("shot"), len(sprites)) + 1) & 255
                hands = sprites[plan - 1] if plan else None
                if hands and (len(hands["frames"]) < 7 or hands["w"] != 16 or hands["h"] != 16):
                    plan = 0
                    notes.append('"%s" has long arms, but its picture of the hands is not seven frames of 16x16, so the arms are not seen.' % name)
        elif k == "carry":                      # engine/carry.h: how it is thrown, and what happens when it lands
            trick = {"breaks": 1, "slides": 2}.get(o.get("lands"), 0)
            speed, jump = round(num(o.get("force"), 4, 1, 8) * 256), -round(num(o.get("lift"), 2.5, 0, 6) * 256)
        elif k == "mount":
            reach = int(num(o.get("saddle"), 14, 0, 60))
        elif k in ("swap", "goal", "enter"):
            trick = 1 if o.get({"swap": "gone"}.get(k, "secret")) else 2 if k == "enter" and o.get("flat") else 0
        elif k == "break":
            trick = 1 if o.get("dig") else 0
        elif k == "bumper":
            trick = 1 if o.get("hits") else 0
        elif k == "decoration":
            trick = DEPTHS.get(o.get("depth"), 0)
            flags = (1 if o.get("passes") else 0) + (2 if o.get("bob") else 0)
            speed = round(num(o.get("speed"), 1, 0.1, 6) * 128) * (-2 if o.get("way") == "left" else 2) if o.get("passes") else 0
            trick = trick or (16 if flags else 0)
        elif k == "power":
            trick = POWERS.index(o["gift"]) if o.get("gift") in POWERS else 0
            rate = int(num(o.get("lasts"), 20, 1, 60))
            if ownpowers.is_own(o):
                flags = own_powers.flags(o, shoots)
                plan = own_powers.add(o, flags, name)
        elif k in MACHINES:
            dx, dy = turn or {"cannon": (1, -1), "crusher": (0, 1), "gate": (1, 0), "bar": (1, 0), "roller": (1, 0)}.get(k, (0, -1))
            flags, force = 1 if dy else 0, round(num(o.get("force"), 8, 1, 14) * 256)
            reach = int(num(o.get("range"), 0 if k in ("bar", "gate", "roller") else 6, 0, 60) * 16)
            rate = int(num(o.get("rate"), 1 if k == "crusher" else 0, 0, 4) * 60)
            jump = 0
            if k == "fan":
                speed = (dx + dy) * min(force, 1500)
            elif k == "cannon":
                a = math.radians(num(o.get("angle"), 45, -90, 270))
                speed, jump = round(math.cos(a) * force), -round(math.sin(a) * force)
            elif k == "crusher":
                f = min(force, 1800)
                speed, jump, rate, reach = dx * f, dy * f, max(rate, 1), max(reach, 16)
            elif k == "flipper":
                speed, jump = (-1 if o.get("way") == "left" else 1) * (force // 3), -min(force, 2800)
            elif k == "seesaw":
                jump = -min(force, 2600)
            elif k == "tube":
                speed = force
            elif k == "trap":
                trick, speed = 1 if o.get("slides") else 0, 512
                reach = max(reach, 16)
            elif k == "button":
                trick = 1 if o.get("whilePressed") else 2 if o.get("again") else 0
                if o.get("does") == "timed":
                    trick, rate = trick or 2, int(num(o.get("lasts"), 8, 2, 60))
                    trick |= 4
                elif o.get("does") == "flip":
                    trick |= 8
            else:                               # bars and gates
                speed = (dx + dy) * (256 if k in ("gate", "roller") else min(abs(speed), 1200))
        tool = 0                                # what breaking or pushing it takes: the thing + 1
        if k in ("break", "block") and o.get("opener") not in (None, "", -1):
            tool = ref(o.get("opener"), len(objects)) + 1
            if tool > 255 or objects[tool - 1].get("kind") != "item":
                notes.append('"%s" needs a thing for the bag to open the way, but none is picked.' % name)
                tool = 0
        if steps:
            out.append("static const BossStep steps%d[] = {%s};\n" % (len(odefs), ",".join("{%d,%d,%d,%d,%d,%s}" % (
                STEPS.index(s["do"]), ref(s.get("obj"), len(objects)) if s["do"] == "spawn" else
                int(num(s.get("every"), 0.5, 0.1, 4) * 60),
                s["when"], s["open"], int(num(s.get("time"), 2, 0.2, 20) * 60), own_move(s)) for s in steps)))
        odefs.append("{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%s,%s,%d,%d,%s,%d}" % (
            kind, sp, hp, damage,
            num(o.get("points"), 0, 0, 60000), flags, speed, max(-3000, int(jump)), reach,
            min(rate, 250), ref(o.get("other"), len(objects)) if k == "button" else shot if shoots and trick not in (5, 8, 10) or is_enemy and k != "boss" and o.get("trick") in PIECES or pictured(o) else 255, sound(o.get("sound")),
            tool if k in ("break", "block") else 0 if k == "door" and o.get("byButton") else num(o.get("keys"), 1, 0, 99), fx(o.get("shotSpeed", 4)), ref(drop, len(objects)), len(steps),
            "steps%d" % len(odefs) if steps else "0", cstr(plain(name)[:16]),
            "wares%d" % len(odefs) if wares else "0", len(wares), trick,
            ",".join(str(max(1, min(255, round(usual * num(o.get(key), 100, 10, 400) / 100)))) for key, usual in (("pickup", 12), ("brakes", 128), ("slows", 12), ("rolls", 6))),
            (1 if o.get("warns") else 0) | (2 if o.get("mixes") else 0) if is_boss else plan))
    out.append("const ObjDef g_objs[] = {\n%s\n};\nconst u8 g_objCount = %d;\n" % (
        ",\n".join(odefs) or "{0}", len(odefs)))

    shown = [i for i, o in enumerate(objects[:104]) if o.get("kind") == "collectible" and o.get("own") and o.get("show")]
    if len(shown) > 2:
        notes.append("Only two of your own things to collect fit in the status bar. The others are shown when the game is paused.")
    shown = shown[:2]
    out.append("const u8 g_own[2] = {%d,%d};\n" % tuple((shown + [255, 255])[:2]))
    heroes = [i for i, o in enumerate(objects) if o.get("kind") == "player" and o.get("pick")][:5]
    if len(heroes) == 1:
        notes.append('Only "%s" can be chosen. Mark two or more players to get a choice.' % objects[heroes[0]].get("name", "?"))
        heroes = []
    out.append("const u8 g_heroes[] = {%s};\nconst u8 g_heroCount = %d;\n" % (",".join(map(str, heroes)) or "0", len(heroes)))

    # levels
    ldefs, emitted = [], {}
    bank, sprite_words, sprite_at, most, numbered, drawn = TileBank(), [], {}, [], {}, set()
    tile_px = [grid(t.get("px"), 16, 16) for t in tiles]
    used_in = lambda g: {int(c, 16) for r in g for c in set(r)}
    pictures = p.get("pictures") or []

    def emit(ctype, name, values, fmt="%d", per=16):
        """The same table is only written once."""
        key = (ctype, tuple(values))
        if key not in emitted:
            emitted[key] = name
            out.append(array(ctype, name, values, fmt, per))
        return emitted[key]

    code = p.get("code") or "" if p.get("codeEnabled") else ""
    called, seen_names = set(), set()
    for i, o in enumerate(objects):
        if cname("OBJ_", o.get("name", ""), seen_names) in code:
            called.add(i)
    rules_of = twists.Twists(p, objects, text_id, notes)
    title_level = min(int(num((st.get("titleMenu") or {}).get("level"), 0, 0, 249)), len(levels) - 1)
    title_def = None
    raw = lambda v, d: (p.get("palettes") or [[]])[row_of(v, d)]
    for i, l in enumerate(levels):
        if full:
            full.level(l.get("sky") or "#000000")
        name = plain(l.get("name")) or "Level %d" % (i + 1)
        w, h = int(num(l.get("w"), 20, 1, 1000)), int(num(l.get("h"), 13, 1, 1000))
        label = 'Level %d ("%s")' % (i + 1, name)
        if w < 20 or h < 13:
            problems.append("%s is smaller than the screen. It must be at least 20 x 13 tiles." % label)
        if w * h > 30000 or w > 1000 or h > 1000:
            problems.append("%s is too big." % label)
        fit = lambda a, n: [v if isinstance(v, int) and 0 <= v < len(tiles) else 0 for v in (list(a or []) + [0] * n)[:n]]
        lmap, back = fit(l.get("map"), w * h), l.get("back")
        back = fit(back, 512) if back else []
        pic = pictures[l["picture"]] if isinstance(l.get("picture"), int) and 0 <= l["picture"] < len(pictures) else None
        pieces = [bits[b] for b in puzzles.BITS] if l.get("mode") == "puzzle" else []
        used = [0] + sorted(set(lmap + pieces) - {0})
        if len(used) > 1000:
            problems.append("%s uses %d different tiles. The most a level can use is 1000." % (label, len(used)))
            used = used[:1000]
        # what is seen in this level, and in which colours
        arena = l.get("arena")
        here = set() if arena is not None else set(placed[i]) | called | ({partner} - {255})
        if here & set(heroes):
            here |= set(heroes)
        if any(objects[k].get("treasure") for k in here):       # the coin that lies where the player was beaten
            here |= set([k for k, o in enumerate(objects) if o.get("kind") == "collectible" and not o.get("own")][:1])
        if any(objects[k].get("pocket") for k in here):         # what was saved in another level
            here |= {k for l in placed for k in l if objects[k].get("kind") in ("power", "heart")}
        while True:                             # and what those things leave behind or call in
            more = {ref(v, len(objects)) for k in here for v in [objects[k].get("drop"), objects[k].get("other")] +
                    [s.get("obj") for s in objects[k].get("steps") or [] if objects[k].get("kind") == "boss" and s.get("do") == "spawn"]} - {255}
            if more <= here:
                break
            here |= more
        learnt = [k for k, o in enumerate(objects) if pictured(o)] if l.get("mode") in ("platformer", "topdown") and here & set(heroes) else []
        show = [n for n in dict.fromkeys(
            [ref(objects[k].get("sprite"), len(sprites)) for k in sorted(here, key=lambda k: objects[k].get("kind") != "player")] +
            [ref(objects[k].get("shot"), len(sprites)) for k in sorted(here) if objects[k].get("shoots") or objects[k].get("kind") == "boss" or objects[k].get("trick") in PIECES or armed(objects[k])] +
            [ref(objects[k].get("shot"), len(sprites)) for k in learnt] +
            [n for k in ownpowers.things_in(here, objects) for n in (ownpowers.look_of(objects[k], len(sprites)), ref(objects[k].get("shot"), len(sprites)) if objects[k].get("shoots") else 255)] +
            [boom]) if n != 255] if arena is None else arena
        shares = {}
        looks, drive = {}, l.get("mode") == "race" and l.get("camera") == "3d"      # a road that disappears in the distance
        level_rows = rows + [[genesis_color(c) for c in ("#000000",) + road.STYLES.get(l.get("road"), road.STYLES["grass"])] + [0] * 8] if drive else rows
        if drive:
            looks["road"] = (len(rows), set(range(1, 8)))
        often = Counter(back + lmap + pieces * 6)
        for v in [] if drive else often:
            r = row_of(tiles[v].get("pal"), 0)
            seen = used_in(tile_px[v]) - {0}
            if seen:
                looks.setdefault(("t", r), (r, set()))[1].update(seen)
                part = shares.setdefault(("t", r), [0] * 16)
                for n in seen:
                    part[n] += often[v] * sum(row.count("%x" % n) for row in tile_px[v])
        if pic:
            pic_px = grid(pic.get("px"), int(num(pic.get("w"), 256, 8, 512)), int(num(pic.get("h"), 208, 8, 256)))
            looks["pic"] = (row_of(pic.get("pal"), 1), used_in(pic_px))
            shares["pic"] = [sum(row.count("%x" % n) for row in pic_px) for n in range(16)]
        for n in show:
            looks["s", n] = (row_of(sprites[n].get("pal"), 2), sheets[n].used)
        for part in shares.values():
            part[0] = 0
            whole = sum(part) or 1
            part[:] = [n / whole for n in part]
        colors = Palettes(level_rows, looks, shares, {("s", ref(objects[k].get("sprite"), len(sprites))) for k in here if objects[k].get("kind") == "player"} if st.get("heroColors") else (),
                          parts.before(numbered, looks, sheets, sprites))
        if colors.lost:
            notes.append("%s: a few colours were rounded to fit the console's 64." % label)
        # patterns
        def cells(v):
            hw, m = colors.where.get(("t", row_of(tiles[v].get("pal"), 0)), (0, None))
            g = recolor(tile_px[v], m)
            at = [bank.add(pattern(g, x, y)) for y in (0, 8) for x in (0, 8)]
            if full:
                for q, (x, y) in zip(at, ((0, 0), (8, 0), (0, 8), (8, 8))):
                    full.tile(q, hw, raw(tiles[v].get("pal"), 0), pattern(tile_px[v], x, y))
            return [q | hw << 29 | (1 << 31 if tiles[v].get("front") else 0) for q in at]
        meta = [[0] * 4 if drive else cells(v) for v in used]
        plane, fall, fall_n = [], 0, 0
        if pic:
            hw, m = colors.where["pic"]
            g = recolor(pic_px, m)
            pw, ph = len(g[0]) // 8, len(g) // 8
            one = [[bank.add(pattern(g, x * 8, y * 8)) | hw << 29 for x in range(pw)] for y in range(ph)]
            if full:
                for y in range(ph):
                    for x in range(pw):
                        full.tile(one[y][x], hw, raw(pic.get("pal"), 1), pattern(pic_px, x * 8, y * 8))
            moving = falls.patterns(pic_px, falls.boxes(pic, len(pic_px[0]), len(pic_px)))
            fall, fall_n, fall_at = falls.load(bank, moving, lambda p: recolor(p, m))
            if moving and not fall_n:
                notes.append("%s: the waterfalls stand still, because together they are too big." % label)
            for (y, x), n in fall_at.items():
                one[y][x] = fall + n | hw << 29
                for f in range(falls.FRAMES if full else 0):
                    full.tile(fall + f * fall_n + n, hw, raw(pic.get("pal"), 1), moving[y, x][f])
            plane = [one[0 if y > 29 and l.get("parallax") == PARALLAX[3] else min(y, ph - 1)][x % pw] for y in range(32) for x in range(64)]
        elif back:
            quad = {v: cells(v) for v in set(back)}
            plane = [quad[back[(y >> 1) * 32 + (x >> 1)]][(y & 1) * 2 + (x & 1)] for y in range(32) for x in range(64)]
        way = []
        if drive:
            hw, m = colors.where["road"]
            g = recolor(road.picture(), m)
            way = [bank.add(pattern(g, x, y)) | hw << 29 for y in range(0, 256, 8) for x in range(0, 512, 8)]
            if full:
                for n, q in enumerate(way):
                    full.tile(q, hw, ("#000000",) + tuple(road.STYLES.get(l.get("road"), road.STYLES["grass"])), pattern(road.picture(), n % 64 * 8, n // 64 * 8))
        bar = hud.choose(p, l, objects, sum(n != 255 for n in shown), arena is not None)
        if twists.aim_of(l)[0] in ("collect", "defeat", "score"):
            bar = hud.with_aim(bar)
        budget = TILE_BUDGET - (hud.CELLS if bar.bar == "own" else 0)
        def with_sprites(n):                    # what a level with n background patterns needs in all
            size = lambda k: sheets[k].size * (1 if sheets[k].stream else len(sheets[k].frames))
            whole = n + sum(map(size, show))
            if whole <= budget:
                return whole
            lead = {ref(o.get("sprite"), len(sprites)) for o in objects if o.get("kind") in ("player", "partner")}
            lead = {k for k in show if sheets[k].stream and k in lead}
            return max(budget, n + sum(map(size, lead)) + sum(sorted((sheets[k].size for k in show if k not in lead), reverse=True)[:2]) + 48)
        whole = plane
        many = len({0} | {v & 0xFFFF for m in meta for v in m} | {v & 0xFFFF for v in plane})
        over = 0 if drive else with_sprites(many) - budget
        if 0 < over < many * .55:              # too much detail: the least seen bits are shown as others that look like them
            uses, often = {}, {}
            for v in lmap:
                often[v] = often.get(v, 0) + 1
            for v, m in list(zip(used, meta)) + [(None, [v]) for v in plane]:
                for q in m:
                    uses[q & 0xFFFF, q >> 29 & 3] = uses.get((q & 0xFFFF, q >> 29 & 3), 0) + often.get(v, 1)
            uses = {k: n for k, n in uses.items() if not fall <= k[0] < fall + fall_n}
            swap = alike(uses, bank.data, colors.pal, over)
            change = lambda v: (v & ~0xFFFF ^ swap[v & 0xFFFF][1]) | swap[v & 0xFFFF][0] if v & 0xFFFF in swap else v
            meta, plane = [[change(v) for v in m] for m in meta], [change(v) for v in plane]
            notes.append("%s has more detail than fits in the video memory. %d small bits were replaced by others that look like them." % (label, len(swap)))
        load = sorted({0} | {v & 0xFFFF for m in meta for v in m} | {v & 0xFFFF for v in plane + way})
        local = {v: n for n, v in enumerate(load)}
        fixed = lambda v: v >> 16 | local[v & 0xFFFF]
        mapn = emit("u16", "map%d" % i, [used.index(v) if v in used else 0 for v in lmap], per=40)
        backn = emit("u16", "back%d" % i, [fixed(v) for v in plane], "0x%04X") if plane else "NULL"
        key = ("meta", tuple(fixed(v) for m in meta for v in m))
        if key not in emitted:
            emitted[key] = "meta%d" % i
            out.append("static const u16 meta%d[][4] = {%s};\n" % (i, ",".join("{%s}" % ",".join("0x%04X" % fixed(v) for v in m) for m in meta)))
        metan = emitted[key]
        typen = emit("u8", "types%d" % i, [TYPES.index(tiles[v]["type"]) if tiles[v].get("type") in TYPES else 0 for v in used])
        shapen = emit("u16", "shapes%d" % i, [which[v] for v in used])
        runn = emit("u16", "runs%d" % i, runs(load))
        if full:
            full.console(colors.pal)
        paln = emit("u16", "pal%d" % i, [c for r in colors.pal for c in r], "0x%03X")
        bar_words = colors.hud(HUD_SPRITES + WEATHER_SPRITES.get(l.get("weather"), WEATHER_SPRITES["none"]),
            BAR if arena is not None else [ICONS[k] for k in ({"arcade": "ship", "race": "car"}.get(bar.kind, "head"), "ring" if "RING" in plain(st.get("coinName") or "").upper() else "coin",
                                "key", "clock", "full", "half", "empty", "mark")],
            [small_picture(sheets[n], rows[row_of(sprites[n].get("pal"), 2)]) for n in (ref(objects[k].get("sprite"), len(sprites)) for k in shown) if n != 255])
        hudn = emit("u32", "hud%d" % i, bar_words, "0x%08X", 8)
        clearn = emit("u32", "hudClear%d" % i, hud.clear(bar_words), "0x%08X", 8) if bar.bar == "own" else "0"
        out.append("static const HudItem pieces%d[] = {%s};\n" % (i, ",".join("{%d,%d,%d,%d,%s}" % (list(hud.PIECES).index(what), x, y, w, cstr(t) if t else "0") for what, x, y, w, t in bar.pieces) or "{0}"))
        if i == title_level:
            title_pal = next((n for n in (3, 2, 1) if n not in {v >> 29 & 3 for v in plane}), 3)
            title_room = TILE_BUDGET - len(load)
        need, entries, mips = len(load), [], []
        driver = next((ref(objects[k].get("sprite"), len(sprites)) for k in placed[i] if objects[k].get("kind") == "player"), 255)

        def sizes_of(n, m, hw):
            sh, out_, at = sheets[n], [], 0
            for scale in road.SCALES:
                w_, h_, g = road.small(recolor(sh.frames[0], m), sh.w, sh.h, [[v * 36 for v in rgb(c)] for c in colors.pal[hw]], scale)
                sprite_words.extend(cut(g, w_, h_))
                out_.append((w_, h_, at))
                at += w_ * h_ >> 6
            return out_
        for n in show:
            hw, m = colors.where["s", n]
            if (n, m) not in sprite_at:
                cells_ = tuple(v for f in sheets[n].frames for v in sheets[n].cut(recolor(f, m)))
                if cells_ not in sprite_at:     # a copy of a figure, or one with the same colours, is already there
                    sprite_at[cells_] = len(sprite_words) // 8
                    sprite_words.extend(cells_)
                sprite_at[n, m] = sprite_at[cells_]
                drawn.add(n)
                if m:
                    numbered.setdefault(n, []).append(m)
            if full:
                full.figure(sprite_at[n, m], hw, raw(sprites[n].get("pal"), 2), [v for f in sheets[n].frames for v in sheets[n].cut(f)])
            if drive and n != driver:           # smaller and smaller versions
                far = n, m, tuple(colors.pal[hw])
                if far not in sprite_at:
                    sprite_at[far] = len(sprite_words) // 8, sizes_of(n, m, hw)
                at, list_ = sprite_at[far]
                entries.append("{%d,%d,%d}" % (n, hw, at))
                mips.append("{" + ",".join("{%d,%d,%d}" % v for v in list_) + "}")
                need += list_[-1][2] + (list_[-1][0] * list_[-1][1] >> 6)
                continue
            mips.append("{{0}}")
            entries.append((n, hw, sprite_at[n, m]))
            need += sheets[n].size * (1 if sheets[n].stream else len(sheets[n].frames))
        shared = set()
        if need > budget and not drive:    # all but the heroes share what is left, and are loaded when they are seen
            lead = {ref(o.get("sprite"), len(sprites)) for o in objects if o.get("kind") in ("player", "partner")}
            shared = {n for n in show if not (sheets[n].stream and n in lead)}
            big = sorted((sheets[n].size for n in shared), reverse=True)
            need -= sum(sheets[n].size * (1 if sheets[n].stream else len(sheets[n].frames)) for n in shared)
            need += big[0] + (big[1] if len(big) > 1 else 0) + 48      # the two biggest at once, and some small ones
            need = max(need, budget) if need <= budget else need
        entries = [e if isinstance(e, str) else "{%d,%d,%d,%d}" % (*e, e[0] in shared) for e in sorted(entries, key=lambda e: not isinstance(e, str) and e[0] in shared)]
        out.append("static const LevelSprite sprites%d[] = {%s};\n" % (i, ",".join(entries) or "{0}"))
        if drive:
            r = road.measure([tiles[v].get("type") for v in fit(l.get("map"), w * h)], w, h, l.get("hills"))
            out.append("static const Mip mips%d[][%d] = {%s};\n" % (i, len(road.SCALES), ",\n".join(mips) or "{{0}}"))
            out.append("static const Road road%d = {%s,%s,%s,%s,mips%d,%d,%d};\n" % (
                i, emit("u16", "way%d" % i, [fixed(v) for v in way], "0x%04X"), emit("u16", "lane%d" % i, r["lane"]),
                emit("s16", "curve%d" % i, r["curve"]), emit("s8", "hill%d" % i, r["hill"]), i, r["half"], r["pull"]))
        strips = (pic or {}).get("strips") or []
        strips = [(
            num(q[0], 256, 1, 256), num(q[1], 4, -64, 64), num(q[2] if len(q) > 2 else 0, 0, -64, 64),
            num(q[3] if len(q) > 3 and q[3] is not None else q[1], 4, -64, 64), 1 if len(q) > 4 and q[4] else 0) for q in strips[:16]]
        strip_text = lambda v: ",".join("{%d,%d,%d,%d,%d}" % q for q in v) or "{0}"
        out.append("static const Strip strips%d[] = {%s};\n" % (i, strip_text(strips)))
        most.append(need)
        if need > budget:
            problems.append("%s needs %d patterns of graphics but only %d fit in the console's video memory at a time. "
                            "Use fewer different tiles and objects in it, smaller sprites or fewer animation frames." % (label, need, budget))
        places, players = [], 0
        for t in l.get("things") or []:
            k = ref(t.get("o"), len(objects))
            if k == 255:
                continue
            kind = objects[k].get("kind")
            players += kind == "player"
            s = sprites[ref(objects[k].get("sprite"), len(sprites))] if ref(objects[k].get("sprite"), len(sprites)) != 255 else {}
            sw_, sh_ = num(s.get("w"), 16), num(s.get("h"), 16)
            x = int(num(t.get("x")) * 16 + 8 - sw_ / 2)
            y = int(num(t.get("y")) * 16 + 16 - sh_)
            item = "{%d,%d,%d,%d,%d}" % (max(0, x), max(0, y), k, (1 if t.get("hidden") else 0) | {"day": 2, "night": 4}.get(t.get("when"), 0),
                                         text_id(t.get("text")) if kind in ("sign", "shop") else
                                         int(t["to"]) if (kind == "enter" or kind == "goal" and objects[k].get("secret")) and ref(t.get("to"), real) != 255 else 0xFFFF)
            places.insert(0, item) if kind == "player" else places.append(item)
        if not players and arena is None:
            problems.append("%s has no player. Place one on the Levels tab." % label)
        if players > 1:
            notes.append("%s has %d players. Only one is used." % (label, players))
        if len(places) > 99:
            problems.append("%s has %d objects. The most a level can hold is 99." % (label, len(places)))
        has_goal = any(tiles[v].get("type") == "goal" for v in set(fit(l.get("map"), w * h))) or \
            any(objects[t["o"]].get("kind") == "goal" for t in l.get("things") or [] if ref(t.get("o"), len(objects)) != 255) or \
            any(r.get("level", -1) in (-1, i) and any(a.get("act") in ("next", "goto", "win") for a in every_act(r.get("do")))
                for r in rules) or any(a.get("act") in ("next", "goto", "win") for a in every_act(scenes.menu_acts(p)))
        mode = MODES.index(l["mode"]) if l.get("mode") in MODES else 0
        have = {objects[t["o"]].get("kind") for t in l.get("things") or [] if ref(t.get("o"), len(objects)) != 255}
        if mode == 6:
            has_goal = "ball" in have and any(tiles[v].get("type") == "goal" for v in set(fit(l.get("map"), w * h)))
            if not has_goal:
                notes.append("%s needs a ball, and goal tiles at the left and right side." % label)
                has_goal = True
        if "enter" in have or any(objects[k].get("lastboss") and objects[k].get("kind") == "boss" for k in placed[i]):
            has_goal = True
        if {"block", "spot"} <= have or mode in (2, 3) or mode == MODES.index("brawl") and any(str(k).startswith("enemy") for k in have):
            has_goal = True
        if twists.own_aim(l) or pieces:
            has_goal = True
        if not has_goal and room_at(l, mode)[0] != 255:
            has_goal = True
            homeless.append(i)
        if not has_goal and arena is None:
            notes.append("%s has no goal, so it can't be finished." % label)
        out.append("const Place places%d[] = {%s};\n" % (i, ",".join(places) or "{0}"))
        board = "0"
        if pieces:
            board, text = puzzles.board(bits, l, lmap, w, h, i, used, cstr(name[:30].upper()), problems, label)
            out.append(text)
        ldef = "{%s,%d,%d,%s,%s,%s,%s,%s,%s,%d,%s,%s,sprites%d,%s,%d,%d,places%d,%d,0x%03X,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d,%d,%d,pieces%d,%s,%s,%s,%d,%d,%s,%d,%d,%d}"
        told = [
            cstr(name[:38]), w, h, mapn, backn, metan, typen, shapen, runn, len(load), paln, hudn, i, "strips%d" % i, len(entries),
            len(strips), i, len(places),
            genesis_color(l.get("sky") or "#000000"), mode, song(l.get("music")),
            PARALLAX.index(l["parallax"]) if l.get("parallax") in PARALLAX else 2,
            1 if l.get("camera") == "screens" else 0, fx(l.get("scroll", 1)) if mode in (2, 3) else 0,
            max(1, min(99, int(num(l.get("need"), 3)))), twists.time_of(l),
            1 if l.get("duel") and l.get("mode") == "brawl" else 2 if l.get("bonus") and drive else 0, WEATHER.index(l["weather"]) if l.get("weather") in WEATHER else 0,
            "&road%d" % i if drive else "0", *room_at(l, mode), hud.HUDS.index(bar.bar), len(bar.pieces), i, clearn, fights.level(i), goal_waits(l, objects, text_id, notes, label), LIGHTS.index(l["light"]) if l.get("light") in LIGHTS else 0, rules_of.add(l, label), board,
            fall, local[fall] if fall_n else 0, fall_n]
        ldefs.append(ldef % tuple(told))
        if i == title_level and pic and len(levels) < 255:            # the title has room for all of the background, so it gets its own
            behind, down = behind_title(whole, bank.data, min(len(pic_px) // 8, 32))
            load = sorted({0} | {v & 0xFFFF for v in behind})
            local = {v: n for n, v in enumerate(load)}
            out.append("static const Strip titleStrips[] = {%s};\n" % strip_text(falls.title_strips(strips, down)))
            told[4], told[8], told[9] = emit("u16", "titleBack", [fixed(v) for v in behind], "0x%04X"), emit("u16", "titleRuns", runs(load)), len(load)
            told[13], told[-2] = "titleStrips", local.get(fall, 0)
            title_def, title_room = ldef % tuple(told), TILE_BUDGET - len(load)
        out += fights.wild_data(i)
    rooms = [i for i, l in enumerate(levels) if isinstance(l.get("room"), dict)]
    if homeless and len(homeless) == len(rooms):
        notes.append("None of the rooms has a goal or a last boss, so the game can't be finished.")
    check_rooms(levels, problems, notes)
    out += rules_of.done(levels)
    out.append(own_powers.done())
    if title_def:
        ldefs.append(title_def)
        title_was, title_level = title_level, len(ldefs) - 1
        if full:
            full.levels.append(full.levels[title_was])
    out.append("const LevelDef g_levels[] = {\n%s\n};\nconst u8 g_levelCount = %d;\n" % (",\n".join(ldefs), real))

    # full pages and the picture of the title
    def raw_text(t):
        if t and t not in texts:
            texts.append(t)
        return texts.index(t) if t else 0xFFFF
    gfx, tmap, tpal = title_graphics(p.get("title"), st.get("titleColors") or ["#ffff00", "#ff4900"], st.get("font"))
    if (st.get("titleMenu") or {}).get("logo") is False:
        gfx = []
    pages = scenes.Scenes(p, SimpleNamespace(bank=bank, emit=emit, rows=rows, row_of=row_of, grid=grid, pattern=pattern, num=num, plain=plain, cstr=cstr,
        wrap=wrap, text=raw_text, notes=notes, problems=problems, budget=TILE_BUDGET, color=genesis_color, song=song))
    out.append(pages.pages())
    title_table, title_pic, title_move, title_count, title_x, title_options = pages.title(len(gfx))
    if title_pic != 255:
        title_pal, title_room = 3, TILE_BUDGET
    menus = (p.get("menus") or [])[:250]
    menu_pics = [pages.screen(m.get("picture")) for m in menus]
    out.append(title_table + pages.tables())

    out.append(array("u32", "g_tiles", [w for t in bank.data for w in words(t)], "0x%08X", 8))
    out.append(array("u32", "g_spriteTiles", sprite_words or [0], "0x%08X", 8))
    if len(bank.data) > 65535 or len(sprite_words) // 8 > 65535:
        problems.append("There are too many graphics in the game.")

    # rules
    rdefs, adefs = [], []
    money = any(o.get("kind") == "shop" and own_kind(o.get("money")) == 255 for o in objects) or \
        any(a.get("act") in ("coins", "pay") for a in game_acts(p)) or any(o.get("treasure") and o.get("kind") == "player" for o in objects)

    def add_acts(acts, label, depth=0):
        for a in acts or []:
            act = a.get("act")
            if act not in ACTS or act == "answer":
                continue
            ao, an = ref(a.get("obj"), len(objects)), int(num(a.get("n"), 1, 0, 60000))
            if act in ("remove", "appear", "give", "take", "spend") and ao == 255:
                notes.append("%s: an action was skipped, no object is picked." % label)
                continue
            if act == "give" and objects[ao].get("kind") not in PICKUPS:
                notes.append('%s: "%s" can\'t be given to the player.' % (label, objects[ao].get("name", "?")))
                continue
            if act in ("message", "story"):
                an = text_id(a.get("text"))
                if an == 0xFFFF:
                    continue
            if act == "sound":
                an = sound(a.get("n"))
            if act == "music":
                an = song(a.get("n"))
            if act in ("goto", "play"):
                an = ref(a.get("n"), real)
                if an == 255:
                    notes.append("%s: the level it goes to does not exist." % label)
                    continue
            if act in ("scene", "menu"):
                an = ref(a.get("n"), len(p.get("scenes" if act == "scene" else "menus") or []))
                if an == 255 or act == "menu" and not scenes.rows_of(menus[an]):
                    notes.append("%s: an action was skipped, no %s." % (label, "pages are picked" if act == "scene" else "menu with rows is picked"))
                    continue
            if act in ("battle", "join") and not fights.on:
                continue
            if act == "battle":
                an, ao = fights.add_troop(a.get("foes"))
                if not ao:
                    continue
            if act == "join":
                (ao, an), = fights.pairs([a]) or [(255, 0)]
            if act in ("wait", "shake"):
                an = int(num(a.get("time"), 1, 0.1, 30) * 60)
            if act == "walk":
                an = (int(num(a.get("dx"), 0, -60, 60)) & 255) << 8 | int(num(a.get("dy"), 0, -60, 60)) & 255
            if act in ("numset", "numadd", "numtake"):
                ao = hud.whole(a.get("no"), 0, 7, 0)
            if act == "clock":
                an = HOURS.index(a.get("hour")) if a.get("hour") in HOURS else 0
            if act == "fade":
                an = 1 if a.get("n") else 0
            if act == "ask":
                answers = [q for q in a.get("answers") or [] if plain(q.get("text")).strip()][:6]
                an = text_id(a.get("text"))
                if an == 0xFFFF or not answers or depth > 3:
                    notes.append("%s: a question was skipped. It needs a text and at least one answer." % label)
                    continue
                adefs.append("{%d,%d,%d}" % (ACTS.index("ask"), len(answers), an))
                add_rows(answers, label, depth)
                continue
            adefs.append("{%d,%d,%d}" % (ACTS.index(act), ao, an))

    def add_rows(answers, label, depth=0):
        for q in answers:
            at = len(adefs)
            adefs.append("")
            add_acts(q.get("do"), label, depth + 1)
            adefs[at] = "{%d,%d,%d}" % (ACTS.index("answer"), len(adefs) - at - 1, text_id(plain(q["text"])[:32]))
    for n, r in enumerate(rules):
        label = "Rule %d" % (n + 1)
        trig = r.get("when")
        if trig not in TRIGS:
            continue
        ob = ref(r.get("obj"), len(objects))
        if trig in ("gone", "touch", "defeat", "has", "count", "hit") and ob == 255:
            notes.append("%s was skipped: no object is picked." % label)
            continue
        if trig in ("won", "lost"):
            ob = ref(r.get("n"), real)              # which minigame; none = any of them
        if trig == "number":
            ob = hud.whole(r.get("no"), 0, 7, 0)
        test = r.get("test") if isinstance(r.get("test"), dict) else {}
        first_act = len(adefs)
        add_acts(r.get("do"), label)
        rdefs.append("{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}" % (
            TRIGS.index(trig), ob if trig in ("gone", "touch", "defeat", "has", "count", "hit", "number", "won", "lost") else 255, ref(r.get("level"), real),
            2 if trig == "start" and r.get("first") else 1 if r.get("repeat") or trig == "every" else 0, ref(r.get("has"), len(objects)), ref(r.get("lacks"), len(objects)), int(num(r.get("n"), 0, trig == "every", 60000)), first_act, len(adefs) - first_act,
            TESTS.index(test.get("is")) if test.get("is") in TESTS else 0, hud.whole(test.get("no"), 0, 7, 0), int(num(test.get("n"), 0, 0, 60000))))
    own_nums = [q if isinstance(q, dict) else {} for q in (p.get("numbers") or [])[:8]]
    out.append("const u16 g_numStart[8] = {%s};\nconst u8 g_numLevel = %d;\n" % (
        ",".join(str(int(num(q.get("start"), 0, 0, 60000))) for q in own_nums) or "0", sum(1 << i for i, q in enumerate(own_nums) if q.get("level"))))
    out += fights.data(cstr, song)
    out.append("const Rule g_rules[] = {%s};\nconst u8 g_ruleCount = %d;\n" % (",\n".join(rdefs) or "{0}", len(rdefs)))
    mdefs = []
    for m, pic in zip(menus, menu_pics):
        at, list_ = len(adefs), scenes.rows_of(m)
        add_rows(list_, 'Menu "%s"' % plain(m.get("name")))
        mdefs.append("{%d,%d,%d,%d,%d}" % (pic, len(list_), 0 if m.get("leave") is False else 1, raw_text(wrap((m.get("text") or "")[:200], 36, 99)), at))
    out.append("const MenuDef g_menus[] = {%s};\nconst u8 g_menuCount = %d;\n" % (",".join(mdefs) or "{0}", len(mdefs)))
    pause = ref(st.get("pauseMenu"), len(menus))
    if pause != 255 and not scenes.rows_of(menus[pause]):
        pause = 255
    out.append("const RuleAct g_acts[] = {%s};\n" % (",".join(adefs) or "{0}"))
    out.append("const char *const g_texts[] = {%s};\n" % (",\n".join(cstr(t) for t in texts) or '""'))

    # sounds and songs
    snd = dict(st.get("sounds") or {})
    for k, old in (("spin", "jump"), ("dash", "shoot"), ("lost", "hurt")):
        snd.setdefault(k, snd.get(old))         # projects from before these had sounds of their own
    own_sounds = [sound(snd.get(k)) for k in ("jump", "shoot", "hurt", "hit", "door", "select", "goal", "spin", "dash", "splash", "skid", "lost")]
    end_songs = [song(st.get(k)) for k in ("titleSong", "winSong", "overSong")]
    refs, recs = [], []                 # recs: the recorded sounds, then the drum kits
    heard = 0                           # how much room they take
    for i, s in enumerate(sounds):
        if i not in sound.seen:         # keeps its number, but takes no room
            refs.append("{0,0,255,0,0,0}")
            continue
        rec = samples.recorded(s)
        steps = sound_steps(s) if not rec else [(0, 15, 15)]
        if s.get("wave") == "recorded" and not rec:
            notes.append('The sound "%s" has no recording yet.' % plain(s.get("name")))
            steps = [(0, 15, 15)]
        out.append("static const SfxStep sfx%d[] = {%s};\n" % (i, ",".join("{%d,%d,%d}" % x for x in steps) or "{0}"))
        fm = "0,0,0"
        if s.get("wave") == "fm":
            notes_ = fm_steps(s)
            out.append(array("u8", "sfxFm%d" % i, patch(s.get("inst"), s.get("volume"))))
            out.append("static const FmStep sfxN%d[] = {%s};\n" % (i, ",".join("{%d,%d,%d}" % x for x in notes_)))
            fm = "sfxFm%d,sfxN%d,%d" % (i, i, len(notes_))
        heard += len(steps) * 4 + 20 + (25 + len(notes_) * 4 if s.get("wave") == "fm" else 0)
        refs.append("{sfx%d,%d,%d,%s}" % (i, len(steps), len(recs) if rec else 255, fm))
        if rec:
            recs.append(rec)
    out.append("const Sfx g_sfx[] = {%s};\nconst u8 g_sfxCount = %d;\n" % (",".join(refs) or "{0}", len(refs)))
    refs, kits = [], {}
    for i, s in enumerate(songs):
        if i not in song.seen:
            refs.append("{0}")
            continue
        pats = s.get("patterns") or [[]]
        flat = []
        for q in pats:
            q = (list(q) + [0] * 128)[:128]
            flat += [int(num(v, 0, 0, 255)) if k % 4 == 3 or v == 255 else int(num(v, 0, 0, 96)) for k, v in enumerate(q)]
        heard += len(flat) + 150
        order = [v for v in s.get("order") or [0] if isinstance(v, int) and 0 <= v < len(pats)][:250] or [0]
        out.append(array("u8", "songpat%d" % i, flat, per=32))
        out.append(array("u8", "songord%d" % i, order))
        inst, vols = s.get("inst") or [], s.get("vol") or []
        for k, d in enumerate(("Synth lead", "Piano", "Round bass")):
            out.append(array("u8", "songins%d_%d" % (i, k), patch(inst[k] if k < len(inst) else d,
                                                                  vols[k] if k < len(vols) else 12), per=25))
        if s.get("echo"):
            out.append(array("u8", "songecho%d" % i, patch(inst[0] if inst else "Synth lead", num(vols[0] if vols else 12, 12, 0, 15) - 5), per=25))
        kit = s.get("kit")
        if kit in samples.KITS[1:] and kit not in kits:
            kits[kit] = len(recs)
            recs += [samples.pad(samples.drum(kit, hit)) for hit in samples.HITS]
        bpm = num(s.get("tempo"), 120, 30, 300)
        refs.append("{songpat%d,songord%d,%d,%d,%d,{songins%d_0,songins%d_1,songins%d_2},%s,%d}" % (
            i, i, len(order), 0 if s.get("loop") is False else 1, round(bpm * 4 / 3600 * 256), i, i, i, "songecho%d" % i if s.get("echo") else "0", kits.get(kit, 255)))
    out.append("const Song g_songs[] = {%s};\nconst u8 g_songCount = %d;\n" % (",\n".join(refs) or "{0}", len(refs)))
    if len(recs) > 250:
        problems.append("There are too many recorded sounds.")
    if sum(map(len, recs)) > 2500000:
        problems.append("The recorded sounds are too long together. Two and a half minutes is the most a cartridge can hold beside the game.")
    blob, at = b"".join(recs), 0        # goes into the ROM as it is, much faster than as C numbers
    if recs:
        out.append('asm(".section .rodata\\n.balign 256\\nrecdata: .incbin \\"samples.bin\\"\\n.previous\\n");\nextern const u8 recdata[];\n')
    refs = []
    for r in recs:
        refs.append("{recdata+%d,%d}" % (at, len(r)))
        at += len(r)
    out.append("const Sample g_samples[] = {%s};\nconst u8 g_sampleCount = %d;\n" % (",".join(refs) or "{0}", len(recs)))

    # title and settings
    out.append(array("u32", "g_big", big_letters(st.get("font")), "0x%08X", 8))
    if len(gfx) > title_room:
        problems.append("There is no room for the title screen's letters. Remove some tiles.")
    out.append(array("u32", "g_titleGfx", [w for t in gfx for w in words(t)] or [0], "0x%08X", 8))
    out.append("const u16 g_titleMap[4][40] = {%s};\n" % ",".join("{%s}" % ",".join(map(str, r)) for r in tmap))
    out.append("const u16 g_titlePal[16] = {%s};\n" % ",".join("0x%03X" % genesis_color(c) for c in tpal))
    author = plain(p.get("author")).strip()
    coin = plain(st.get("coinName") or "").strip().upper()[:5] or "COINS"
    end_text = lambda key, d: "\n".join(wrap(st.get(key) or d, 36, 99).split("\n")[:5])
    out.append("const GameCfg g_cfg = {%d,%d,%d,%d,%d,%d,0,%d,%d,%d,%d,%d,%d,%s,%s,%s,%s,%d,%d,%d,%d,%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d};\n" % (
        round(gravity * 256), fx(st.get("maxFall", 6), 14), round(num(st.get("jumpCut"), 1.5, 0.2, 12) * 256),
        num(st.get("coyote"), 6, 0, 30), num(st.get("buffer"), 6, 0, 30), num(st.get("lives"), 3, 1, 99),
        start_level or 0, 0 if start_level is None else 1, 0 if st.get("smooth") is False else 1,
        *end_songs,
        ",".join(map(str, own_sounds)),
        cstr("BY " + author[:36] if author else ""), cstr(end_text("winText", "Congratulations!")),
        cstr(end_text("overText", "Better luck next time.")), len(gfx), title_pal, boom, partner,
        (1 if st.get("save") or any(a.get("act") == "save" for a in game_acts(p)) else 0) | (2 if st.get("scores") else 0) | (4 if money else 0) |
        sum(v for k, v in (("drown", 8), ("coinLives", 16), ("chain", 32), ("endBonus", 64)) if st.get(k)) |
        (128 if st.get("twoPlayers") and st.get("follow") else 0),
        cstr(coin.ljust(5)), cstr((re.sub("S$", "", coin) + " BONUS").ljust(12)),
        zlib.crc32((plain(p.get("title")) + "|%d" % real).encode()) & 0xFFFF, num(st.get("continues"), 0, 0, 9),
        ref(st.get("intro"), pages.count), pause, title_pic, title_move, title_count, title_x, title_options, title_level,
        num(st.get("superCoins"), 50, 1, 999), num(st.get("lifeCoins"), 100, 5, 999), int(num(st.get("air"), 20, 6, 120) * 60),
        -round(num(st.get("bounce"), 900 / 256, 1, 12) * 256), int(num(st.get("safe"), 1.5, 0.3, 4) * 60), max(1, round(num(st.get("dayTime"), 240, 20, 1800) * 60 / 256))))
    if problems:
        raise BuildError("\n".join(problems))

    used, names = set(), ["/* Names you can use in your own code. */"]
    for prefix, items in (("OBJ_", objects), ("SND_", sounds), ("SONG_", songs), ("LEVEL_", levels[:real])):
        names += ["#define %s %d" % (cname(prefix, x.get("name", ""), used), i) for i, x in enumerate(items)]
    info = {"patterns": max(most), "levelPatterns": most, "patternLimit": TILE_BUDGET, "notes": notes, "samples": blob,
            "figures": len(sprite_words) * 4, "ground": len(bank.data) * 32, "heard": heard + len(blob),
            "unused": {"figures": [str(s.get("name") or "?") for n, s in enumerate(sprites) if n not in drawn], "sounds": sound.left(), "songs": song.left()}}
    info["texts"] = out
    return "".join(out), "\n".join(names) + "\n", info


def _write(name, text):
    path = os.path.join(tc.BUILD, name)
    data = text if isinstance(text, bytes) else text.encode("ascii", "replace")
    if os.path.exists(path):
        with open(path, "rb") as f:
            if f.read() == data:
                return
    with open(path, "wb") as f:
        f.write(data)


ENGINE = sorted(f for f in os.listdir(os.path.join(tc.ROOT, "engine")) if re.fullmatch(r"\w+\.[ch]", f))
OWN_NAME = r"[A-Za-z_][\w-]{0,38}\.[chs]"


def engine_text(name):
    with open(os.path.join(tc.ROOT, "engine", name), encoding="utf-8", newline="") as f:
        return f.read()


def _folder(name, files):
    """Makes build/<name> hold exactly these files. Objects are thrown away when a file is added or removed."""
    path = os.path.join(tc.BUILD, name)
    os.makedirs(path, exist_ok=True)
    have = {f for f in os.listdir(path) if not f.endswith(".o")}
    if have != set(files):
        for f in os.listdir(path):
            if f not in files:
                os.remove(os.path.join(path, f))
    for f, text in files.items():
        _write(name + "/" + f, text.encode("utf-8"))


def _engine_files(p):
    """The engine with this game's own changes, or nothing when it has none."""
    changed = {k: v for k, v in (p.get("engine") or {}).items() if k in ENGINE and isinstance(v, str)}
    if changed:
        _folder("eng", {n: changed.get(n) if n in changed else engine_text(n) for n in ENGINE})
    return changed


def _own_files(p):
    """Source files the user added to the game."""
    files = {}
    for f in p.get("files") or []:
        name = str(f.get("name") or "")
        if not re.fullmatch(OWN_NAME, name):
            raise BuildError("The file name %s can't be used. Use letters, numbers and _ and end with .c, .h or .s." % (plain(name) or "(empty)"))
        if name.lower() in {n.lower() for n in files}:
            raise BuildError("Two of your source files are called %s." % name)
        if name in ENGINE or name in ("names.h", "genesis.h"):
            raise BuildError("The engine already has a file called %s. Give yours another name." % name)
        files[name] = str(f.get("text") or "") + "\n"
    if files:
        _folder("mine", files)
    return files


def build(project, start_level=None, rom_name="game.bin", full=None):
    """Builds the ROM. Returns a dict with the path, sizes and notes."""
    os.makedirs(tc.BUILD, exist_ok=True)
    data, names, info = generate(project, start_level, full)
    _write("data.c", data)
    _write("names.h", names)
    _write("samples.bin", info.pop("samples"))
    del info["texts"]
    use = bool(project.get("codeEnabled"))
    eng, own = _engine_files(project if use else {}), _own_files(project if use else {})
    where, more = ("eng/", ["-Ieng"]) if eng else ("", [])
    folder = "eng/" if eng else "../engine/"
    heads = [folder + n for n in ENGINE if n.endswith(".h")]
    mine = ["mine/" + n for n in own if n.endswith(".h")]
    if own:
        more.append("-Imine")
    objs = [where + "engine.o", where + "sound.o", where + "data.o"]
    try:
        tc.compile_c(folder + "engine.c", objs[0], heads + (mine if eng else []), more, ["-fno-data-sections"])
        tc.compile_c(folder + "sound.c", objs[1], heads + (mine if eng else []), more)
        tc.compile_c("data.c", objs[2], heads + ["samples.bin"], more)
    except BuildError as e:
        if not eng:
            raise
        raise BuildError("The changed engine does not compile. Correct it, or press Restore the original in the Code page:\n\n" + clean_errors(str(e)))
    todo = [("mine/" + n, (where or "mine/") + n.replace(".", "_") + ".o") for n in own if not n.endswith(".h")]
    if use and (project.get("code") or "").strip():
        _write("user.c", ('#include "engine.h"\n#include "names.h"\n#line 1 "your code"\n' + project["code"] + "\n").encode("utf-8"))
        todo.append(("user.c", where + "user.o"))
    for src, obj in todo:
        try:
            warn = tc.compile_c(src, obj, heads + mine + ["names.h"], more)
        except BuildError as e:
            raise BuildError("There is a mistake in your code:\n\n" + clean_errors(str(e)))
        if warn:
            info["notes"].append("Your code: " + clean_errors(warn))
        objs.append(obj)
    try:
        path, used = tc.link(objs, tc.rom_header(plain(project.get("title")), plain(project.get("author"))), rom_name)
    except BuildError as e:
        text = clean_errors(str(e)) if use else str(e)
        if "multiple definition of `main'" in text:
            text = "One of your files has a main function. The engine already has one: rename yours and call it from on_frame or on_level_start.\n\n" + text
        raise BuildError(text)
    data = sum(map(int, tc.run("size", ["data.o"]).split("\n")[1].split()[:2]))
    info.update(path=path, used=used, size=os.path.getsize(path), parts=parts.table(info, used, data))
    return info


def clean_errors(text):
    keep = [l for l in text.replace("\r", "").split("\n") if l.strip() and "In file included" not in l]
    return re.sub(r"(?<![\w/])(?:eng|mine)/(?=[\w-]+\.[chs]\b)", "", "\n".join(keep[:40]))
