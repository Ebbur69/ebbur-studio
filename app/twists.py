"""A level's own rules: gravity, speed, jump, abilities, an aim to win it by, and whether it is a minigame. engine/minigame.h plays by them."""
FLAGS = {"mini": 1, "onehit": 2, "run": 4, "nojump": 8, "nohit": 16, "mirror": 32, "slip": 64}
AIMS = ["goal", "survive", "collect", "defeat", "score"]
ABILITIES = {"doublejump": 8, "walljump": 0x4000, "hook": 0x8000, "jet": 0x2000, "blimp": 0x80, "super": 0x1000}
NO_AIM = ("puzzle", "versus", "sport", "map")   # these are won in their own way


def _num(v, d, lo, hi):
    try:
        return min(hi, max(lo, float(v)))
    except (TypeError, ValueError):
        return d


def twist_of(l):
    t = l.get("twist")
    return t if isinstance(t, dict) else {}


def aim_of(l):
    q = twist_of(l).get("aim")
    q = q if isinstance(q, dict) else {}
    what = q.get("what")
    return (what if what in AIMS and l.get("mode") not in NO_AIM else "goal"), q


def own_aim(l):
    return aim_of(l)[0] != "goal"


def time_of(l):
    t = int(_num(l.get("time"), 0, 0, 999))
    return t or 30 if aim_of(l)[0] == "survive" else t


def _bits(names):
    return sum(v for k, v in ABILITIES.items() if k in (names or []))


class Twists:
    def __init__(self, p, objects, text_id, notes):
        self.objects, self.text_id, self.notes, self.rows = objects, text_id, notes, []
        self.gravity = _num((p.get("settings") or {}).get("gravity"), 0.25, 0.05, 1)

    def add(self, l, label):
        """The number of the level's own rules, 255 = it has none."""
        t, (what, q) = twist_of(l), aim_of(l)
        flags = sum(v for k, v in FLAGS.items() if t.get(k))
        part = {k: _num(t.get(k), 100, 10, 300) for k in ("gravity", "speed", "jump")}
        on, off = _bits(t.get("on")), _bits(t.get("off"))
        text = str(t.get("text") or "").strip()
        if not (flags or on or off or text or what != "goal" or any(v != 100 for v in part.values())):
            return 255
        obj, n = 255, int(_num(q.get("n"), 0, 0, 9999))
        if what == "collect":
            obj, n = self._what(q, l, label), max(1, n)
            if obj is None:
                what, obj, n = "goal", 255, 0
        elif what == "score":
            n = max(1, n)
        row = "{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d}" % (
            max(1, round(self.gravity * 2.56 * part["gravity"])), round(part["speed"] * 2.56), round(part["jump"] * 2.56),
            on, off & ~on, flags, AIMS.index(what), obj, n, self.text_id(text) if text else 0xFFFF)
        if row not in self.rows:
            self.rows.append(row)
        return self.rows.index(row)

    def _what(self, q, l, label):
        k = q.get("obj")
        if not isinstance(k, int) or k < 0:
            return 255                              # coins
        if k >= min(len(self.objects), 104) or self.objects[k].get("kind") != "collectible":
            self.notes.append("%s: what to collect does not exist, so the level is won at the goal." % label)
            return None
        return k if self.objects[k].get("own") else 255

    def done(self, levels):
        if levels and twist_of(levels[0]).get("mini"):
            self.notes.append("The first level is a minigame. The game begins there anyway, so put another level first.")
        return ["const Twist g_twists[] = {%s};\n" % ",".join(self.rows or ["{0}"])]
