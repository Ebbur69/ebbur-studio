"""The status bar: which one a level gets, and the ones without a black bar that are laid out piece by piece."""
from collections import namedtuple

# one for each kind of game (engine/hud.h); "own" is a list of pieces that lie right on the picture (engine/hudown.h)
HUDS = ["jump", "adventure", "arcade", "fight", "race", "sport", "map", "speed", "puzzle", "own"]
BARS = ("jump", "speed", "adventure", "arcade", "fight", "puzzle")
HUD_OF = {"platformer": "jump", "topdown": "adventure", "shooter": "arcade", "shootup": "arcade", "brawl": "fight", "race": "race", "sport": "sport", "map": "map", "puzzle": "arcade"}
# the pieces, in the order of the engine: smallest, usual and largest width in letters of 8x8 pixels
PIECES = {"text": (1, 5, 20), "score": (7, 7, 7), "coins": (4, 4, 4), "time": (5, 5, 5), "lives": (4, 4, 4), "hearts": (1, 3, 8), "bar": (3, 8, 14),
          "keys": (4, 4, 4), "name": (4, 16, 30), "best": (7, 7, 7), "own1": (4, 4, 4), "own2": (4, 4, 4), "boss": (6, 12, 14), "level": (2, 2, 2),
          "ammo": (3, 3, 3), "reserve": (3, 3, 3), "number": (1, 3, 5), "left": (9, 9, 9)}
CELLS, MOST = 72, 16                            # letters and pieces in one status bar


def piece(what, x, y, w=0, text=""):
    return {"what": what, "x": x, "y": y, "w": w or PIECES[what][1], **({"text": text} if text else {})}


READY = {
    "speed": [piece("text", 1, 1, text="SCORE"), piece("score", 7, 1), piece("text", 1, 2, 4, "TIME"), piece("time", 9, 2), piece("coins", 1, 3), piece("keys", 1, 4),
              piece("lives", 1, 26), piece("own1", 35, 1), piece("own2", 35, 2), piece("boss", 25, 26)],
    "jump": [piece("lives", 1, 1), piece("hearts", 1, 2, 6), piece("coins", 7, 1), piece("keys", 13, 1), piece("score", 32, 1), piece("time", 34, 2),
             piece("own1", 19, 1), piece("own2", 25, 1), piece("boss", 25, 26)],
    "arcade": [piece("score", 1, 1), piece("lives", 35, 1), piece("bar", 1, 26), piece("coins", 1, 2), piece("best", 16, 1), piece("own1", 34, 26), piece("boss", 14, 26)],
    "adventure": [piece("hearts", 1, 1, 8), piece("coins", 1, 2), piece("keys", 7, 2), piece("lives", 35, 1), piece("own1", 29, 1), piece("own2", 23, 1), piece("name", 9, 26, 30)],
    "fight": [piece("name", 1, 26, 14), piece("bar", 1, 1, 12), piece("score", 1, 2), piece("lives", 14, 1), piece("time", 18, 1), piece("boss", 25, 1), piece("own1", 35, 2)],
}
# added to those when the game has missiles or a reserve tank
MORE = {"speed": (7, 4), "jump": (1, 3), "adventure": (12, 2)}
Hud = namedtuple("Hud", "bar kind pieces cells")


def whole(v, low, high, usual):
    return max(low, min(high, int(v))) if isinstance(v, (int, float)) and not isinstance(v, bool) and v == v else usual


def tidy(pieces, own):
    """Only what the engine can show: known pieces inside the screen, and not too many."""
    out, cells = [], 0
    for q in pieces if isinstance(pieces, list) else []:
        what = q.get("what") if isinstance(q, dict) else None
        if what not in PIECES or what == "own1" and own < 1 or what == "own2" and own < 2:
            continue
        low, usual, high = PIECES[what]
        text = str(q.get("text") or "")[:20] if what == "text" else ""
        if what == "text" and not text.strip():
            continue
        w = len(text) if text else whole(q.get("w"), low, high, usual)
        if cells + w > CELLS or len(out) == MOST:
            continue
        cells += w
        if what == "number":                     # which of the maker's own numbers (engine/numbers.h)
            text = str(whole(q.get("no"), 0, 7, 0))
        out.append((what, whole(q.get("x"), 0, 40 - w, 1), whole(q.get("y"), 0, 27, 1), w, text))
    return out, cells


def with_aim(bar):
    """For a level that is won by collecting or beating so many: how many are left, in place of the game's own things."""
    if bar.bar != "own" or any(q[0] == "left" for q in bar.pieces):
        return bar
    spot = next(((q[1], q[2]) for q in bar.pieces if q[0] == "own1"), None) or {"speed": (30, 1), "jump": (19, 1), "arcade": (24, 1), "adventure": (25, 1), "fight": (31, 2)}.get(bar.kind, (19, 1))
    pieces = [q for q in bar.pieces if q[0] not in ("own1", "own2")][:MOST - 1]
    while sum(q[3] for q in pieces) > CELLS - 9:
        pieces.pop()
    pieces.append(("left", min(spot[0], 30), spot[1], 9, ""))
    return bar._replace(pieces=pieces, cells=sum(q[3] for q in pieces))


def suits(l, kinds, momentum):
    mode = l.get("mode")
    if mode == "platformer" and momentum:
        return "speed"
    if mode == "puzzle" and (l.get("puzzle") or {}).get("strict"):
        return "adventure"
    if mode == "topdown" and {"block", "spot"} <= kinds and not any(k.startswith("enemy") or k == "boss" for k in kinds):
        return "puzzle"
    return HUD_OF.get(mode, "jump")


def choose(p, l, objects, own, arena=False):
    """The status bar of a level: its own choice, or what suits the game. `own`: how many own things to collect are shown."""
    here = [objects[t["o"]] for t in l.get("things") or [] if isinstance(t.get("o"), int) and 0 <= t["o"] < len(objects)]
    kind = suits(l, {str(o.get("kind")) for o in here}, any(o.get("kind") == "player" and o.get("momentum") for o in here))
    mode, want = l.get("mode"), l.get("hud")
    if mode in ("race", "sport", "map") or arena or mode == "brawl" and l.get("duel"):
        return Hud(kind, kind, [], 0)
    if want in BARS:
        return Hud(want, want, [], 0)
    if want == "own":
        designs = p.get("huds") or []
        n = whole(l.get("hudNo"), -1, 99, 0)
        if 0 <= n < len(designs):
            return Hud("own", kind, *tidy(designs[n].get("pieces"), own))
    if kind in READY and (want in ("clear", "own") or mode == "platformer"):
        x, y = MORE.get(kind, (0, 0))
        gives = {str(o.get("gives")) for o in objects} if x else ()
        more = [piece(w, x + 4 * i, y) for i, (w, g) in enumerate((("ammo", "missile"), ("reserve", "reserve"))) if g in gives]
        return Hud("own", kind, *tidy(READY[kind] + more, own))
    return Hud(kind, kind, [], 0)


def outline(rows):
    """8x8 with "e" as background -> see-through, with a dark line around what is drawn."""
    ink = [[c not in "e0" for c in r] for r in rows]
    near = lambda x, y: any(ink[b][a] for b in range(max(y - 1, 0), min(y + 2, 8)) for a in range(max(x - 1, 0), min(x + 2, 8)))
    return [int("".join(c if ink[y][x] else "e" if near(x, y) else "0" for x, c in enumerate(r)), 16) for y, r in enumerate(rows)]


def clear(words):
    return [w for i in range(0, len(words), 8) for w in outline(["%08x" % v for v in words[i:i + 8]])]
