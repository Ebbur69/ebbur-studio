"""Fits the graphics of each level into the console: 64 colours and 1418 patterns at a time.

Every level loads only the tiles and sprites it uses, so a game can have many different places."""

HEART = ["0RR00RR0 RRRRRRRR RPRRRRRR RRRRRRRR 0RRRRRR0 00RRRR00 000RR000 00000000",
         "0WW00WW0 W00WW00W W000000W W000000W 0W0000W0 00W00W00 000WW000 00000000"]
import hashlib
from functools import lru_cache
from heapq import nsmallest
from operator import sub

BLACK, WHITE, RED, PINK, GOLD, GREEN = 0x000, 0xEEE, 0x22E, 0xAAE, 0x2AE, 0x4A2


def rgb(c):
    return (c >> 1 & 7, c >> 5 & 7, c >> 9 & 7)


@lru_cache(None)            # there are only 512 colours, and every level asks for the same ones
def distance(a, b):
    a, b = rgb(a), rgb(b)
    return 3 * (a[0] - b[0]) ** 2 + 6 * (a[1] - b[1]) ** 2 + (a[2] - b[2]) ** 2


class Palettes:
    """The four palettes of one level. items: {key: (row number, used colour numbers)}, the most important first."""

    def __init__(self, rows, items, shares=None, first=(), before=()):
        self.first = first          # keys whose colours matter most: the player
        self.before = before        # [(key, the numbers its colours had in an earlier level)], the biggest first
        self.shares = shares or {}  # key -> how much of the picture each colour number covers
        self.where = {}             # key -> (palette, None or the new number of each colour)
        self.lost = False
        used = {}
        for row, nums in items.values():
            used.setdefault(row, set()).update(nums)
        self.pal = [[0] * 16 for _ in range(4)]
        taken = [set() for _ in range(4)]
        fits = lambda r: all(n not in used[r] or rows[r][n] == c for n, c in ((14, BLACK), (15, WHITE)))
        first = next((r for r in used if fits(r)), None)
        if len(used) <= 4 and first is not None:
            order = [first] + [r for r in used if r != first]
            for i, r in enumerate(order):
                self.pal[i], taken[i] = list(rows[r]), set(used[r])
            for key, (row, _) in items.items():
                self.where[key] = (order.index(row), None)
        elif len(used) <= 3:        # the first palette is for texts only
            order = list(used)
            for i, r in enumerate(order):
                self.pal[i + 1], taken[i + 1] = list(rows[r]), set(used[r])
            for key, (row, _) in items.items():
                self.where[key] = (order.index(row) + 1, None)
        else:
            self._pack(rows, items, taken)
        p = self.pal[0]
        p[0], p[14], p[15] = 0, BLACK, WHITE
        for c in (RED, GOLD, PINK, GREEN):       # colours for the hearts, if there is room
            free = [n for n in range(1, 14) if n not in taken[0]]
            if free and min(distance(c, p[n]) for n in range(1, 16) if n == 14 or n == 15 or n in taken[0]) > 8:
                p[free[-1]] = c
                taken[0].add(free[-1])
        self.near = {ch: "%x" % min(range(1, 16), key=lambda n: distance(c, p[n]))
                     for ch, c in (("R", RED), ("P", PINK), ("W", WHITE), ("Y", GOLD), ("G", GREEN), ("O", 0x04A), ("D", 0x444))}

    def _pack(self, rows, items, taken):
        bins = [[BLACK, WHITE], [], [], []]
        need = {k: {rows[r][n] for n in nums if n} for k, (r, nums) in items.items()}
        home = {}
        for k in sorted(items, key=lambda k: (k != "road", -len(need[k]), str(k))):    # the road covers most of the picture
            best = [i for i in range(4) if len(set(bins[i]) | need[k]) <= 15]
            if best:
                i = min(best, key=lambda i: (len(need[k] - set(bins[i])), i == 0, i))
                bins[i] += sorted(need[k] - set(bins[i]))
            else:
                self.lost = True
                bins, home = self._share(rows, items)
                break
            home[k] = i
        for i, b in enumerate(bins):
            slots = self._slots(i, b, rows, items, home)
            for n, c in zip(slots, b):
                self.pal[i][n] = c
                taken[i].add(n)
        for k, (row, nums) in items.items():
            i = home[k]
            m = ["0"] * 16
            for n in nums:
                if n:
                    m[n] = "%x" % min(taken[i], key=lambda q: distance(rows[row][n], self.pal[i][q]))
            self.where[k] = (i, "".join(m))

    def _slots(self, i, colours, rows, items, home):
        """A number for every colour of one palette. A picture that gets the numbers it had in an earlier level
        does not have to be in the cartridge twice."""
        at = {} if i else {BLACK: 14, WHITE: 15}
        for key, m in self.before:
            if home.get(key) != i:
                continue
            row, nums = items[key]
            want = {}
            for n in nums:
                if n:
                    c = min(colours, key=lambda q: distance(rows[row][n], q))
                    if want.setdefault(c, int(m[n], 16)) != int(m[n], 16):
                        break
            else:
                new = {**at, **want}
                if all(want[c] == at.get(c, want[c]) for c in want) and len(set(new.values())) == len(new) and 0 not in new.values():
                    at = new
        free = [n for n in range(1, 16) if n not in at.values()]
        return [at[c] if c in at else free.pop(0) for c in colours]

    def _share(self, rows, items):
        """Too many colours: share the four palettes out so that what covers most of the picture loses least."""
        groups = {}                 # row -> {colour: how much it matters}
        for k, (r, nums) in items.items():
            part, much = self.shares.get(k), 5 if k in ("pic", "road") or k[0] == "t" else 4 if k in self.first else 1
            g = groups.setdefault(r, {})
            for n in nums:
                if n:
                    g[rows[r][n]] = max(g.get(rows[r][n], 0), much * (0.25 + 12 * part[n]) if part else much)
        order = sorted(groups, key=lambda r: -sum(groups[r].values()))
        order, rest = order[:8], order[8:]
        known = {}
        everyone = {BLACK, WHITE, RED, GOLD}.union(*groups.values())
        nearest = {}                                        # every other colour, the most like it first

        def closest(c, w):
            if c not in nearest:
                nearest[c] = sorted((distance(c, q), q) for q in everyone if q != c)
            return next(v for v in nearest[c] if v[1] in w)

        def squeeze(some, first):
            """The 15 colours that serve these groups best, and what is lost."""
            if (some, first) not in known:
                w = {}
                for r in some:
                    for c, m in groups[r].items():
                        w[c] = w.get(c, 0) + m
                fixed = {BLACK, WHITE} if first else set()
                for c in fixed:
                    w.setdefault(c, 0.5)
                for c in (RED, GOLD) if first else ():      # hearts and coins in the status bar
                    w.setdefault(c, 0.6)
                lost, by = 0, lambda c: closest(c, w)
                near = {c: by(c) for c in w if c not in fixed} if len(w) > 15 else {}       # the colour most like each one
                while len(w) > 15:
                    cost, c, to = min((w[c] * d, c, q) for c, (d, q) in near.items())
                    w[to] += w.pop(c)
                    lost += cost
                    del near[c]
                    near.update({k: by(k) for k, (_, q) in near.items() if q == c})
                known[some, first] = lost, sorted(w)
            return known[some, first]

        best = [float("inf"), None]

        def deal(i, bins):
            if i == len(order):
                for z in range(4):  # one of them also has the black and white of the texts
                    lost = sum(squeeze(tuple(b), j == z)[0] for j, b in enumerate(bins))
                    if lost < best[0]:
                        best[:] = lost, [list(bins[z])] + [list(b) for j, b in enumerate(bins) if j != z]
                return
            for b in bins:
                b.append(order[i])
                deal(i + 1, bins)
                b.pop()
                if not b:
                    break
        deal(0, [[], [], [], []])
        bins = best[1]
        for r in rest:
            min(enumerate(bins), key=lambda q: squeeze(tuple(q[1] + [r]), not q[0])[0] - squeeze(tuple(q[1]), not q[0])[0])[1].append(r)
        out = [squeeze(tuple(b), not i)[1] for i, b in enumerate(bins)]
        out[0] = [BLACK, WHITE] + [c for c in out[0] if c not in (BLACK, WHITE)]
        return out, {k: next(i for i, b in enumerate(bins) if r in b) for k, (r, _) in items.items()}

    def hud(self, others, icons=(), more=()):
        """Heart, empty heart, shadow and arrow, and the status bar's own pictures, as words."""
        out = []
        for icon in HEART:
            for r in icon.split():
                out.append(int("".join("e" if c == "0" else self.near[c] for c in r), 16))
        return out + [int(r, 16) for i in others for r in i.split()] + [
            int("".join("e" if c == "0" else self.near[c] for c in r), 16) for i in icons for r in i.split()] + [
            int("".join("e" if c is None else "%x" % min(range(1, 16), key=lambda n: distance(c, self.pal[0][n])) for c in r), 16) for i in more for r in i]


def recolor(rows, m):
    if not m:
        return rows
    t = str.maketrans("0123456789abcdef", m)
    return [r.translate(t) for r in rows]


known_alike = {}


def alike(uses, data, pal, count):
    """The answer of _alike, remembered: most levels are the same as when the game was checked last."""
    key = hashlib.sha256(repr((sorted((n, hw, c, data[n]) for (n, hw), c in uses.items()), pal, count)).encode()).digest()
    if key not in known_alike:
        while len(known_alike) >= 60:
            known_alike.pop(next(iter(known_alike)), None)
        known_alike[key] = _alike(uses, data, pal, count)
    return known_alike[key]


def _alike(uses, data, pal, count):
    """Leaves out patterns that look almost like another one, the least seen ones first.
    uses = {(pattern, palette): times on screen}. Gives {pattern: (the one to show instead, flips << 27)}."""
    owner, seen = {}, {}
    for (n, hw), c in uses.items():
        owner.setdefault(n, set()).add(hw)
        seen[n] = seen.get(n, 0) + c
    looks = {}
    for n, rows in owner.items():
        if n and len(rows) == 1:
            row = [[v * 36 for v in rgb(c)] for c in pal[next(iter(rows))]]
            row[0] = [-400] * 3                                 # a hole is nothing like a colour
            dots = [row[int(c, 16)] for r in data[n] for c in r]
            quarter = [[sum(dots[y * 8 + x][k] for y in range(b, b + 4) for x in range(a, a + 4)) / 16 for k in range(3)] for b in (0, 4) for a in (0, 4)]
            looks.setdefault(next(iter(rows)), []).append((sum(map(sum, quarter)), n, dots, quarter))
    turn = [(0, 1, 2, 3), (1, 0, 3, 2), (2, 3, 0, 1), (3, 2, 1, 0)]                     # as it is, mirrored, upside down, both
    spot = [[(7 - y if f & 2 else y) * 8 + (7 - x if f & 1 else x) for y in range(8) for x in range(8)] for f in range(4)]
    pairs, flat, turned = [], {}, {}

    @lru_cache(None)
    def flipped(m, f):
        d = flat[m]
        return [v for s in spot[f] for v in d[s * 3:s * 3 + 3]]

    for group in looks.values():
        group.sort(key=lambda q: q[:2])
        for _, n, dots, quarter in group:
            flat[n], turned[n] = [v for d in dots for v in d], [[v for a in t for v in quarter[a]] for t in turn]
        for i, (_, n, _, _) in enumerate(group):
            near = [(sum(map(abs, map(sub, turned[n][0], q))), f, m) for _, m, _, _ in group[i + 1:i + 60] for f, q in enumerate(turned[m])]
            for _, f, m in nsmallest(4, near):
                far = sum(map(abs, map(sub, flat[n], flipped(m, f))))
                a, b = (n, m) if seen[n] <= seen[m] else (m, n)
                pairs.append((far * (3 + min(seen[a], 40)), a, b, f))
    out, keep = {}, set()
    for _, a, b, f in sorted(pairs):
        if len(out) >= count:
            break
        if a not in out and b not in out and a not in keep:
            out[a] = b, f << 27
            keep.add(b)
    return out


def runs(numbers):
    """Sorted numbers as first, count, first, count ..."""
    out = []
    for n in numbers:
        if out and out[-2] + out[-1] == n:
            out[-1] += 1
        else:
            out += [n, 1]
    return out + [0, 0]


def behind_title(plane, data, high):
    """A level's background as the title shows it, where no ground hides its lower edge. The plane is high rows of
    patterns and then its last row over and over, down to row 32. A last row that isn't calm would become stripes,
    so the picture is moved down to the edge of the screen, and the calmest pattern of the sky fills the rows above.
    Returns the plane, and how many lines the picture was moved."""
    rows = [plane[y * 64:y * 64 + 64] for y in range(32)]
    gap = 28 - high
    move = 0 < gap <= 4 and any(len(set(data[v & 0xFFFF])) > 1 for v in rows[high - 1])
    if move:
        sky = max(rows[0], key=rows[0].count)
        rows = [[sky] * 64] * gap + rows[:high] + rows[high - 1:high] * 4
    return [v for r in rows[:32] for v in r], gap * 8 if move else 0
