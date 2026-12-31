"""Saved games keep copies of the ready-made pictures. When a plant or an ornament in the library has been drawn anew,
this puts the new picture where the old one stood. Tiles that the user has changed are left alone."""
import collections
import gzip
import hashlib
import json
import os

import library

HERE = os.path.dirname(os.path.abspath(__file__))
MOST_TILES, MOST_PALETTES = 16000, 250
_old = None


def mark(px):
    return hashlib.sha1(px.encode()).hexdigest()[:8]


def old_pieces():                       # {theme: [[name, rows of marks]]}
    global _old
    if _old is None:
        with gzip.open(os.path.join(HERE, "oldpieces.json.gz")) as f:
            _old = json.load(f)
    return _old


def renew(p):
    """Changes the project. Returns how many things were exchanged."""
    return sum(renew_theme(p, id, pieces) for id, pieces in old_pieces().items())


def renew_theme(p, id, pieces):
    tiles, theme = p["tiles"], library.data()["themes"].get(id)
    mine = [i for i, t in enumerate(tiles) if t.get("theme") == id]
    if not theme or not mine:
        return 0
    marks = {i: mark(tiles[i]["px"]) for i in mine}
    have, now = set(marks.values()), {mark(t["px"]) for t in theme["tiles"]}
    pieces = [(n, rows) for n, rows in pieces if n in theme["stamps"] and any(v and v not in now and v in have for r in rows for v in r)]
    if not pieces:
        return 0
    names = {n for n, _ in pieces}
    old = {i for i in mine if marks[i] not in now and any(marks[i] in r for _, rows in pieces for r in rows)}
    need = [v for n in names for r in theme["stamps"][n] for v in r if v is not None]
    if len(tiles) + len(set(need)) > MOST_TILES:
        return 0
    if theme["pal"] not in p["palettes"]:
        if len(p["palettes"]) >= MOST_PALETTES:
            return 0
        p["palettes"].append(list(theme["pal"]))
    pal, at = p["palettes"].index(theme["pal"]), {}
    for i in old:                       # it gives its name to the new one
        tiles[i]["role"] = tiles[i]["role"].rstrip("~") + "~"
    same, roles = {marks[i]: i for i in reversed(mine)}, {tiles[i]["role"]: i for i in reversed(mine)}
    for v in need:
        t = theme["tiles"][v]
        i = same.get(mark(t["px"]))
        if i is None or tiles[i]["type"] != t["type"]:
            i = roles.get(t["role"])    # changed by the user: stays
        if i is None:
            i = len(tiles)
            tiles.append({"name": theme["name"] + ": " + library.title(t["role"]), "type": t["type"], "px": t["px"], "pal": pal, "theme": id, "role": t["role"]})
            if theme.get("wall") and (t.get("mask") or t.get("drop")):
                tiles[i].update({k: t[k] for k in ("mask", "drop") if t.get(k)}, wall=id)
                p.setdefault("walls", {}).setdefault(id, theme["wall"])
        elif mark(tiles[i]["px"]) == mark(t["px"]):
            tiles[i]["role"] = t["role"]
        roles[t["role"]] = same[mark(t["px"])] = at[v] = i
    new = {n: [[None if v is None else at[v] for v in r] for r in theme["stamps"][n]] for n in names}
    n = 0
    for l in p["levels"]:
        for key in ("map", "back"):
            if l.get(key):
                n += exchange(l[key], l["w"], len(l[key]) // l["w"], pieces, new, marks, old)
    for s in p.get("stamps") or []:
        n += exchange(s["cells"], s["w"], s["h"], pieces, new, marks, old, -1)
    forget(p, old)
    return n


def exchange(m, w, h, pieces, new, marks, old, none=0):
    n = 0
    spots = collections.defaultdict(list)
    for i, v in enumerate(m):
        if v in old:
            spots[marks[v]].append(i)
    for name, rows in sorted(pieces, key=lambda q: -sum(v is not None for r in q[1] for v in r)):
        cells = [(x, y, v) for y, r in enumerate(rows) for x, v in enumerate(r) if v]
        ax, ay, av = min(cells, key=lambda c: len(spots.get(c[2], ())))
        for i in list(spots.get(av, ())):
            x0, y0 = i % w - ax, i // w - ay
            here = [(x0 + x, y0 + y, v) for x, y, v in cells if 0 <= x0 + x < w and 0 <= y0 + y < h]
            if not all(marks.get(m[y * w + x]) == v for x, y, v in here):
                continue
            for x, y, v in here:
                m[y * w + x] = none
                if y * w + x in spots[v]:
                    spots[v].remove(y * w + x)
            to = new[name]
            x1, y1 = x0 + (len(rows[0]) - len(to[0])) // 2, y0 + len(rows) - len(to)       # stands on the same ground
            for y, r in enumerate(to):
                for x, v in enumerate(r):
                    if v is not None and 0 <= x1 + x < w and 0 <= y1 + y < h and m[(y1 + y) * w + x1 + x] == none:
                        m[(y1 + y) * w + x1 + x] = v
            n += 1
    return n


def forget(p, old):
    """Takes old tiles that are no longer used out of the project."""
    lists = [l[k] for l in p["levels"] for k in ("map", "back") if l.get(k)] + [s["cells"] for s in p.get("stamps") or []]
    laid = [s[k] for l in p["levels"] for s in l.get("shapes") or [] for k in ("under", "put")]    # shapes the editor remembers: how many, tile, ...
    used = set().union(*lists, *(q[1::2] for q in laid))
    gone, to, keep = old - used, {}, []
    for i, t in enumerate(p["tiles"]):
        if i not in gone:
            to[i] = len(keep)
            keep.append(t)
    p["tiles"][:] = keep
    for m in lists:
        m[:] = [v if v < 0 else to.get(v, 0) for v in m]
    for q in laid:
        q[1::2] = [to.get(v, 0) for v in q[1::2]]
