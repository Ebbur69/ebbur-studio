"""The thin rings of the twelve plain looks, built into the ground: rock around the upper half, and below it
a dark wall and two posts that a runner passes in front of."""
import math


def _outside(tiles, rows):
    """The points of the ring's picture that are see-through and lie outside the ring, which is a circle."""
    w, h = len(rows[0]) * 16, len(rows) * 16
    clear = lambda x, y: rows[y // 16][x // 16] is not None and tiles[rows[y // 16][x // 16]]["px"][y % 16 * 16 + x % 16] == "0"
    full = [(x, y) for x in range(w) for y in range(h) if rows[y // 16][x // 16] is not None and not clear(x, y)]
    x0, x1, y0 = min(c[0] for c in full), max(c[0] for c in full) + 1, min(c[1] for c in full)
    r = (x1 - x0) / 2                            # its lowest part is below the picture
    far = lambda x, y: math.hypot(x + 0.5 - x0 - r, y + 0.5 - y0 - r) > r - 4
    return {(x, y) for x in range(w) for y in range(h) if clear(x, y) and far(x, y)}


def joined(theme):
    """What the rock goes on into without an edge."""
    return getattr(theme, "ringtiles", {}).get("rock", ())


def _add(kit, tile):
    for i, t in enumerate(kit.tiles):
        if t["px"] == tile["px"] and t.get("mask") == tile.get("mask") and t["type"] == tile["type"] and t["pal"] == tile["pal"]:
            return i
    kit.tiles.append(tile)
    return len(kit.tiles) - 1


def _dark(kit, rock):
    """A quiet wall in the darkest colours of the look."""
    row = kit.palettes[rock["pal"]]
    light = lambda c: sum(int(row[c][i:i + 2], 16) * n for i, n in ((1, 3), (3, 6), (5, 1)))
    used = sorted({int(q, 16) for q in kit.walls[rock["wall"]] if q != "0"}, key=light)
    black, dim = "%x" % used[0], "%x" % used[min(1, len(used) - 1)]
    rows = [(dim * 7 + black) * 2 if y % 8 != 7 else black * 16 for y in range(16)]
    rows = [r[4:] + r[:4] if y // 8 else r for y, r in enumerate(rows)]
    return "".join(rows)


def build_in(course, lx, ly, rows, side, w):
    """side: from this row on the ring is open to the sides."""
    kit, role = course.kit, course.t.role
    rock, tiles, theme = kit.tiles[role["g15"]], kit.tiles, course.t
    wide, high = len(rows[0]), len(rows)
    made = getattr(theme, "ringtiles", None)
    if made is None:                             # the same for every loop of the course
        out, dark = _outside(tiles, rows), _dark(kit, rock)
        plain = _add(kit, dict(rock, name=rock["name"].split(":")[0] + ": Loop wall", type="empty", px=dark, mask=None, role="Loop wall"))
        for key in ("mask", "wall"):
            if tiles[plain].get(key, 0) is None or key == "wall":
                tiles[plain].pop(key, None)
        post = _add(kit, dict(tiles[role["g5"]], name=rock["name"].split(":")[0] + ": Loop post", type="empty", role="Loop post"))
        made = {"plain": plain, "post": post}
        for j, r in enumerate(rows):
            for i, v in enumerate(r):
                if v is None:
                    continue
                t, spots = tiles[v], {(y * 16 + x) for y in range(16) for x in range(16) if (i * 16 + x, j * 16 + y) in out}
                if not spots:
                    made[i, j] = v
                elif j < side:
                    see = "".join("1" if n in spots else "0" for n in range(256))
                    px = "".join(rock["px"][n] if n in spots else q for n, q in enumerate(t["px"]))
                    made[i, j] = _add(kit, dict(t, name=t["name"] + " in the ground", px=px, outline=t["px"], mask=see, wall=rock["wall"], role=t["role"] + "~"))
                else:
                    px = "".join(dark[n] if n in spots else q for n, q in enumerate(t["px"]))
                    made[i, j] = _add(kit, dict(t, name=t["name"] + " by the wall", outline=t["px"], px=px, role=t["role"] + "~"))
        made["rock"] = {v for c, v in made.items() if not isinstance(c, tuple) or c[1] < side}
        theme.ringtiles = made
    for j in range(-2, high):
        for i in range(-2, wide + 2):
            c = lx + i, ly + j
            if not 0 <= c[0] < w or c[1] < 0:
                continue
            if (i, j) in made:
                course.tile[c] = made[i, j]
                continue
            r = rows[j] if 0 <= j else []
            inside = 0 <= i < wide and any(v is not None for v in r[:i]) and any(v is not None for v in r[i + 1:])
            if inside or c in course.solid or c in course.tile:
                continue
            if j < side:
                course.solid.add(c)
            else:
                course.tile[c] = made["post" if i in (-2, wide + 1) else "plain"]
