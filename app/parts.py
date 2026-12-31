"""Only what the game uses goes into the cartridge, and how much room each part takes."""
import re

NAMES = {"sound": r"play_sound|play_lifted|g_sfx|SND_", "song": r"play_music|g_songs|SONG_"}


class Used:
    """Turns a number from the project into a safe index, like ref in builder.py, and remembers that it was asked for."""

    def __init__(self, items, ref, everything=False):
        self.items, self.ref, self.seen = items, ref, set(range(len(items))) if everything else set()

    def __call__(self, value):
        n = self.ref(value, len(self.items))
        if n != 255:
            self.seen.add(n)
        return n

    def left(self):
        return [str(x.get("name") or "?") for i, x in enumerate(self.items) if i not in self.seen]


def wanted_by_code(p, what):
    """Own code can play any sound or song by its number, so then all of them stay."""
    if not p.get("codeEnabled"):
        return False
    own = "\n".join([str(p.get("code") or "")] + [str(f.get("text") or "") for f in p.get("files") or []])
    own = re.sub(r"/\*.*?\*/|//[^\n]*", " ", own, flags=re.S)
    return bool(p.get("engine")) or bool(re.search(NAMES[what], own))


def before(seen, looks, sheets, sprites):
    """What the figures of this level were numbered like in earlier levels, the biggest first."""
    out = [(k, m) for k in looks if k[0] == "s" for m in ["0123456789abcdef"] + seen.get(k[1], [])[::-1]]
    return sorted(out, key=lambda v: -sheets[v[0][1]].size * len(sheets[v[0][1]].frames))


PROGRAM = 445000            # the engine and the console's own library, the same for every game
WIDTH = {"u8": 1, "s8": 1, "u16": 2, "s16": 2, "u32": 4}


def guess(info, texts):
    """The size before anything is compiled, from the written tables."""
    data = info["figures"] + info["ground"] + info["heard"]
    for t in texts:
        if t.startswith(("const u32 g_tiles", "const u32 g_spriteTiles", "static const SfxStep", "const u8 songpat", "static const u32 g_spriteTiles")):
            continue
        kind = re.match(r"(?:static )?const (\w+) ", t)
        data += round((t.count(",") + 1) * WIDTH.get(kind.group(1) if kind else "", 1.4)) + (sum(map(len, re.findall(r'"([^"]*)"', t))) if '"' in t else 0)
    return table(info, data + PROGRAM, data)


def table(info, used, data):
    """[what, bytes] for the size meter. used: the whole game, data: everything but the program."""
    known = [["Figures", info.pop("figures")], ["Tiles and backgrounds", info.pop("ground")], ["Sounds and music", info.pop("heard")]]
    known.append(["Levels, rules and texts", max(0, data - sum(n for _, n in known))])
    return known + [["The engine and your code", max(0, used - data)]]
