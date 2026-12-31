# Power-ups of the game's own: a thing of the kind "power" that gives "own". What it does is chosen on the thing itself.
# The engine's side is ownpower.h; the lists follow the order of its OP_ and END_.
GUARDS = [("shield", 1), ("safe", 2), ("ram", 4), ("magnet", 8)]
ENDS = ["time", "hit", "level"]
SKILLS = {"doublejump": 0x0008, "shoots": 0x0010, "jet": 0x2000, "walljump": 0x4000}


def is_own(o):
    return o.get("kind") == "power" and o.get("gift") == "own"


def _num(v, default, lo, hi):
    try:
        return max(lo, min(hi, float(v)))
    except (TypeError, ValueError):
        return default


def look_of(o, count):
    """The other picture of the hero, 255 = none."""
    v = o.get("look")
    return v if is_own(o) and isinstance(v, int) and not isinstance(v, bool) and 0 <= v < min(count, 255) else 255


def looks(objects, count):
    return {look_of(o, count) for o in objects} - {255}


def things_in(here, objects):
    """Which of the game's own power-ups can be had in a level, also those that a shop there sells."""
    sold = {w.get("obj") for k in here if objects[k].get("kind") == "shop" for w in objects[k].get("wares") or []}
    return [k for k in sorted(set(here) | {v for v in sold if isinstance(v, int) and 0 <= v < len(objects)}) if is_own(objects[k])]


class Powers:
    def __init__(self, sprite_count, notes):
        self.count, self.notes, self.rows = sprite_count, notes, []

    def flags(self, o, shoots):
        """The abilities, as the flags of the thing."""
        return sum(v for k, v in SKILLS.items() if o.get(k) and (k != "shoots" or shoots))

    def add(self, o, flags, name):
        """The number of the power in the table."""
        part = [_num(o.get(k), 100, lo, hi) for k, lo, hi in (("runs", 25, 250), ("leaps", 25, 180), ("weighs", 20, 200))]
        guard = sum(v for k, v in GUARDS if o.get(k))
        look, heal = look_of(o, self.count), int(_num(o.get("heals"), 0, 0, 99))
        ends = ENDS.index(o["until"]) if o.get("until") in ENDS else 0
        if not (guard or flags or look != 255 or any(v != 100 for v in part)):
            ends = 3                                # nothing that lasts
            if not heal:
                self.notes.append('The power-up "%s" does nothing yet. Choose what it gives on the Objects tab.' % name)
        row = "{%d,%d,%d,%d,%d,%d,%d,%d}" % (*(round(v * 2.56) for v in part), guard, ends, look, heal,
                                             round(_num(o.get("rate"), 0.3, 0.05, 4) * 60))
        if row not in self.rows:
            self.rows.append(row)
        n = self.rows.index(row)
        if n > 254:
            self.notes.append('There are too many different power-ups, so "%s" works as the first one.' % name)
            return 0
        return n

    def done(self):
        return "const OwnPower g_powers[] = {%s};\n" % ",".join(self.rows[:255] or ["{0}"])
