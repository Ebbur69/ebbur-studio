"""Shapes of ground (see shapespec.py) shown with any texture: every edge gets the edge of the texture, however it bends."""
import json
import math

import dress
import library
import loops
import shapes
from shapespec import clean, mark, solid


def edges(g):
    """The edge of the ground as lines that have the ground at their right. Every point: (x, y, inward x, inward y, length so far)."""
    h, w = len(g), len(g[0])
    after, spot = {}, {}
    def crack(a, b, x, y):
        after.setdefault(a, []).append((b, (x, y)))
    for y, r in enumerate(g):
        up, low = g[y - 1] if y else None, g[y + 1] if y + 1 < h else r
        for x, v in enumerate(r):
            if v:
                if not up or not up[x]:
                    crack((x, y), (x + 1, y), x, y)
                if x + 1 < w and not r[x + 1]:
                    crack((x + 1, y), (x + 1, y + 1), x, y)
                if not low[x]:
                    crack((x + 1, y + 1), (x, y + 1), x, y)
                if x and not r[x - 1]:
                    crack((x, y + 1), (x, y), x, y)
    ends = {b for q in after.values() for b, _ in q}
    points = []
    for start in [a for a in after if a not in ends] + list(after):          # first the open ones, then the closed ones
        line, own, a = [start], [], start
        while after.get(a):
            b, cell = after[a].pop()
            line.append(b)
            own.append(cell)
            a = b
        if not own:
            continue
        n, closed, soft = len(line), a == start, []
        for i in range(n):
            m = 6 if closed else min(6, i, n - 1 - i)
            q = [line[(i + k) % (n - 1) if closed else i + k] for k in range(-m, m + 1)]
            soft.append((sum(p[0] for p in q) / len(q), sum(p[1] for p in q) / len(q)))
        far, total = [0], 0
        for p, q in zip(soft, soft[1:]):
            total += math.hypot(q[0] - p[0], q[1] - p[1])
            far.append(total)
        fit = max(32, round(total / 32) * 32) / (total or 1)                 # the grass goes round without a seam
        for i, cell in enumerate(own):
            p, q = soft[i], soft[i + 1]
            a, b = (soft[(i - 3) % (n - 1)], soft[(i + 4) % (n - 1)]) if closed else (soft[max(0, i - 3)], soft[min(n - 1, i + 4)])
            t = math.hypot(b[0] - a[0], b[1] - a[1]) or 1
            spot.setdefault(cell, []).append(len(points))
            points.append(((p[0] + q[0]) / 2, (p[1] + q[1]) / 2, (a[1] - b[1]) / t, (b[0] - a[0]) / t, (far[i] + far[i + 1]) / 2 * fit))
    return points, spot


def upright(points):
    """Which points are part of a cliff, and not of a road that bends up into a wall."""
    out, run = [False] * len(points), 0
    for i, q in enumerate(points + [(0, 0, 0, 1)]):
        if abs(q[3]) < .02:
            run += 1
            continue
        if run > 24:
            for k in range(max(0, i - run - 10), min(len(points), i + 10)):
                out[k] = True
        run = 0
    return out


def nearest(g, points, spot):
    """For every pixel of ground the number of the edge point it is closest to, or None."""
    h, w = len(g), len(g[0])
    best = [[None] * w for _ in range(h)]
    dist = [[1e9] * w for _ in range(h)]
    def look(x, y, i):
        d = (points[i][0] - x - .5) ** 2 + (points[i][1] - y - .5) ** 2
        if d < dist[y][x]:
            dist[y][x], best[y][x] = d, i
    for (x, y), q in spot.items():
        for i in q:
            look(x, y, i)
    for ys, xs, near in ((range(h), range(w), ((-1, 0), (0, -1), (-1, -1), (1, -1))), (range(h - 1, -1, -1), range(w - 1, -1, -1), ((1, 0), (0, 1), (1, 1), (-1, 1)))):
        for y in ys:
            for x in xs:
                if g[y][x]:
                    for a, b in near:
                        if 0 <= x + a < w and 0 <= y + b < h and best[y + b][x + a] is not None:
                            look(x, y, best[y + b][x + a])
    return best


class Look:
    """The edges and the inside of a set of tiles, taken from its own ordinary pieces of ground."""

    def __init__(self, theme, walls):
        self.tiles = {}
        for t in theme:
            self.tiles.setdefault(t["role"], t)
        t = self.tiles
        self.wall = walls.get(t["g15"].get("wall"), "") if t["g15"].get("mask") else ""
        self.fill = self.wall or t["g15"]["px"]
        self.top = [self._part(r) + self._part(r, "drop") for r in ("g14", "g14b" if "g14b" in t else "g14")]
        self.low = [self._part(r) for r in ("g11", "g11b" if "g11b" in t else "g11")]
        self.left, self.right = self._part("g7"), self._part("g13")

    def _part(self, role, key="px"):
        """Rows of colours; None where the inside begins."""
        t = self.tiles[role]
        px, mask = t.get(key) or "0" * 256, t.get("mask") or "0" * 256
        if key == "drop":
            return [[int(c, 16) or None for c in px[y * 16:y * 16 + 16]] for y in range(16)]
        return [[None if mask[i] in "12" else int(px[i], 16) for i in range(y * 16, y * 16 + 16)] for y in range(16)]

    def at(self, x, y, d, s, nx, ny, straight):
        """The colour of the ground at x, y: d pixels in from the edge, s along it, (nx, ny) = the way in."""
        d, s = max(0, int(d + .5)), int(s) % 32
        if d > 31:
            return None
        if ny > .5 or ny > -.18 and not straight:
            return self.top[s // 16][d][s % 16] if d < 16 or self.wall else None
        if d > 15:
            return None
        if ny < -.5 or not straight:
            return self.low[s // 16][15 - d][s % 16]
        return self.left[y % 16][d] if nx > 0 else self.right[y % 16][15 - d]


def cover(p, look, g, over=None):
    """Draws the ground of g with its edges; over: ground that is there already and stays as it is."""
    points, spot = edges(g)
    best, straight, plain = nearest(g, points, spot), upright(points), look.tiles["g15"]["px"]
    for y, r in enumerate(g):
        for x, on in enumerate(r):
            if on and not (over and over[y][x]):
                i, v = best[y][x], None
                if i is not None:
                    q = points[i]
                    v = look.at(x, y, (x + .5 - q[0]) * q[2] + (y + .5 - q[1]) * q[3] - .5, q[4], q[2], q[3], straight[i])
                    v = 1 if v == 0 else v                                     # no holes between the blades of grass: the edge is where it was drawn
                p.put(x, y, v) if look.wall or v is not None else p.put(x, y, int(plain[y % 16 * 16 + x % 16], 16))


def make(spec, theme):
    """The shape as a block for the editor (see blocks.py), with the tiles it needs."""
    kit = library.Kit()
    kit.theme(theme)
    look = Look([t for t in kit.tiles if t.get("role")], kit.walls)
    low = 2 if any(solid(spec, 0)[-1]) else 0                                  # what stands on the ground goes on down
    g = solid(spec, low * 16)
    p = shapes.Piece(spec["w"], spec["h"] + low, look.wall or (look.tiles["g15"]["px"][:16] + "0" * 112) * 128)
    cover(p, look, g)
    types, colors = {}, kit.palettes[look.tiles["g15"]["pal"]]
    rocks = loops.rocks(spec, g)
    if rocks:
        cover(p, look, rocks, g)
        loops.standing(rocks, g, types)
    for s in spec["steps"]:
        if s["do"] == "loop":
            loops.ring(p, s, look, types, colors, g)
    return block(spec, p, look, types, g, low, colors, kit.walls)


def block(spec, p, look, types, g, low, pal, walls):
    w, h, code = spec["w"], spec["h"] + low, mark(spec)
    tiles, cells, base, known = [], [], {k: look.tiles["g15"].get(k) for k in ("theme", "pal", "wall") if look.tiles["g15"].get(k) is not None}, {}
    def use(t):
        k = json.dumps(t, sort_keys=True)
        if k not in known:
            known[k] = len(tiles)
            tiles.append(t)
        return known[k]
    pads = {tuple(q) for q in spec.get("pads", ())} if "boost" in look.tiles else ()
    for j in range(h):
        for i in range(w):
            px, mask = p.tile(i, j)
            if not px.strip("0"):
                cells.append(-1)
            elif (i, j) in pads and "0" not in px:
                cells.append(use(dict(look.tiles["boost"])))
            elif (mask == "1" * 256 if look.wall else px == look.tiles["g15"]["px"]) and (i, j) not in types:
                cells.append(use(dict(look.tiles["g15"])))
            else:
                t = {**base, "role": "Shape %s %d~" % (code, j * w + i), "type": types.get((i, j)) or ("slope" if "0" in px else "solid"), "px": px}
                if mask.strip("0"):
                    t["mask"] = mask
                cells.append(use(t))
    def road(x):
        """The lowest place in a column where one can come in."""
        for y in range(len(g) - 1, 0, -1):
            if g[y][x] and not g[y - 1][x] and not any(g[k][x] for k in range(max(0, y - 40), y)):
                return round(y / 16)
        return None
    inn, out = road(0), road(w * 16 - 1)
    top = next((y for y in range(h) if any(v >= 0 for v in cells[y * w:y * w + w])), 0)
    inn, out = [v if v is not None else o if o is not None else top for v, o in ((inn, out), (out, inn))]
    return {"name": spec["name"], "air": not low, "w": w, "h": h, "cells": cells, "inn": inn, "out": out, "coins": spec.get("coins", []), "things": spec.get("things", []),
            "tiles": tiles, "pal": pal, "walls": walls, "code": code, "shape": spec}


def shown(spec, theme):
    """The block, with how much of the picture memory it takes in the game (percent) and what may be wrong with it."""
    b = make(spec, theme)
    b["part"], b["notes"] = cost(b), []
    if all(v < 0 for v in b["cells"]):
        b["notes"].append("There is no ground yet.")
    g = solid(spec, 40)
    for s in spec["steps"]:
        if s["do"] == "loop":
            (x, y), (rx, ry) = s["pts"][0], s["r"]
            if not (rx < x < spec["w"] * 16 - rx) or y < ry:
                b["notes"].append("A loop sticks out of the drawing.")
            elif not g[min(len(g) - 1, y + ry + 4)][x] or g[y + ry - 4][x]:
                b["notes"].append("A loop must stand on the ground: put its lowest point level with it.")
    rings = sorted((s["pts"][0][0] - s["r"][0], s["pts"][0][0] + s["r"][0], s["pts"][0][1]) for s in spec["steps"] if s["do"] == "loop")
    if any(-32 < c[0] - a[1] < 96 and abs(a[2] - c[2]) < 160 for a, c in zip(rings, rings[1:])):
        b["notes"].append("Two loops stand too close: leave six tiles between them, or the player gets stuck.")
    if b["part"] > 60:
        b["notes"].append("This shape takes much picture memory. Keep the rest of the level simple, or make it smaller.")
    return b


def cost(b):
    """The game keeps every 8 x 8 picture once, also when it is turned."""
    import builder
    cells, tiles = dress.level([{"px": "0" * 256}] + b["tiles"], b["walls"], [v + 1 for v in b["cells"]], b["w"])
    seen = set()
    for v in set(cells):
        px = tiles[v]["px"]
        for at in (0, 8, 128, 136):
            q = [px[at + i * 16:at + i * 16 + 8] for i in range(8)]
            m = [r[::-1] for r in q]
            seen.add(min("".join(q), "".join(m), "".join(q[::-1]), "".join(m[::-1])))
    return round(len(seen) * 100 / builder.TILE_BUDGET)
