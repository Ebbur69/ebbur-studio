"""The loops of a shape (see speedshapes.py): the ring itself, and the rock it is cut out of or the posts that carry it."""
import math

import rings

SIDE, ROOF, WAIST, JOIN = 48, 48, 14, 56      # how thick the rock is beside and above the hole, and how much thinner halfway down; rocks closer than JOIN grow together


def rocks(spec, ground):
    """The rock around the loops that have one, together with the ground below: rows of 0 and 1, or None."""
    h, w = len(ground), len(ground[0])
    parts = sorted([max(0, s["pts"][0][0] - s["r"][0] - SIDE), min(w, s["pts"][0][0] + s["r"][0] + SIDE), max(0, (s["pts"][0][1] - s["r"][1] - ROOF) // 16 * 16), s["pts"][0][1]]
                   for s in spec["steps"] if s["do"] == "loop" and s.get("rock"))
    if not parts:
        return None
    for a, b in zip(parts, parts[1:]):
        if 0 < b[0] - a[1] < JOIN and a[2] == b[2]:
            a[1] = b[0] = (a[1] + b[0]) // 2
    ends = {p[k] for p in parts for k in (0, 1)} - {a[1] for a, b in zip(parts, parts[1:]) if a[1] == b[0]} - {0, w}
    out = [bytearray(1 if v else 0 for v in r) for r in ground]
    for x0, x1, top, mid in parts:
        for x in range(x0, x1):
            low = next((y for y in range(max(0, min(h, mid)), h) if ground[y][x]), h)
            deep = min(x - x0 if x0 in ends else 99, x1 - 1 - x if x1 in ends else 99)
            for y in range(top, low):
                if deep >= WAIST * min(1, max(0, (y - top - 36) / 20), max(0, (low - y - 10) / 34)):
                    out[y][x] = 1
    return out


def standing(rock, ground, types):
    """One can stand on top of the rock; the rest of it is only a picture, until the ring makes some of it firm."""
    for y in range(0, len(rock), 16):
        for x in range(0, len(rock[0]), 16):
            own = [(a, b) for b in range(y, min(len(rock), y + 16)) for a in range(x, x + 16) if rock[b][a] and not ground[b][a]]
            if own and not any(ground[y][x:x + 16]):
                top = sum(rock[y][x:x + 16]) > 7 and (not y or not any(rock[y - 1][x:x + 16]))
                types[x // 16, y // 16] = "oneway" if top else "empty"


def roles(look, colors):
    """The colours a ring uses. The big looks keep them in the same order; for the others they are found by how light they are."""
    if look.wall:
        return list(range(16))
    light = lambda v: sum(a * int(colors[v][i:i + 2], 16) for a, i in ((3, 1), (6, 3), (1, 5)))
    def ramp(cells, n):
        q = sorted({v for v in cells if v}, key=light) or [1]
        return [q[round(k * (len(q) - 1) / (n - 1))] for k in range(n)]
    body = ramp([int(c, 16) for c in look.fill] + [v for part in look.low for r in part for v in r], 6)
    top = ramp([v for part in look.top for r in part[:8] for v in r], 4)
    return [0] + body + top + [body[5], body[5], body[1], body[3], max(body + top, key=light)]


def ring(p, step, look, types, colors, ground):
    """Draws the ring of a loop (see rings.py) with its posts, and says from which side its tiles are firm."""
    (cx, cy), (rx, ry), kind = step["pts"][0], step["r"], step.get("ring", 0)
    wide, use, walls = rings.RING + rings.GROWS, roles(look, colors), bool(look.wall)
    bare, green = rings.strip(kind, False), rings.strip(kind, True)
    half = math.pi * (rx + ry) / 2
    fit = max(1, round(half / 64)) * 64 / half                                # whole parts from the top to the bottom
    x0, x1 = max(0, int(cx - rx - wide)), min(p.w, int(cx + rx + wide) + 1)
    hard = set()
    for y in range(max(0, int(cy - ry - wide)), min(p.h, int(cy + ry))):
        for x in range(x0, x1):
            dx, dy = x + .5 - cx, y + .5 - cy
            q, f = math.hypot(dx / rx, dy / ry), math.hypot(dx / rx / rx, dy / ry / ry)
            d = (q - 1) * q / f if f else -99
            if d < 0 and step.get("rock") and not ground[y][x]:
                p.put(x, y, 0)
            if not 0 <= d < wide or ground[y][x]:
                continue
            far = abs(math.atan2(dx / rx, -dy / ry)) / math.pi                 # 0 at the top, 1 at the bottom
            v = look.top[int(far * half) % 32 // 16][min(31, int(d))][int(far * half) % 16] if far > .88 and (walls or d < 16) else None
            if not v:
                v = use[(green if far < .55 else bare)[wide - 1 - int(d)][int(far * half * fit) % rings.LONG]]
            if v:
                p.put(x, y, v)
                hard.add((x, y))
                types[x // 16, y // 16] = "loopl" if x < cx else "loopr"
    if step.get("rock"):
        return
    mid = round((rx + rings.RING - 14) / 8) * 8
    for side in (-1, 1):                                                       # what carries it: only a picture, behind the ring
        for x in range(x0, x1):
            u = round((x + .5 - cx) * side + 7.5) - mid                        # 0-15 across the post, less towards the middle
            low = next((y for y in range(int(cy), p.h) if ground[y][x]), None)
            if u < -40 or u > 15 or low is None or low > cy + ry + 8:
                continue
            for y in range(int(cy), low):
                v = rings.post(u, y, low - 1 - y) if u >= 0 else rings.beam(y + u - int(cy + ry) + 46)
                if v and (x, y) not in hard:
                    p.put(x, y, use[v])
                    types.setdefault((x // 16, y // 16), "empty")
