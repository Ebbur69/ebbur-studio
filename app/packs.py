"""Packs of graphics in a file: things, blocks and backgrounds with the name of whoever made them.
A pack may come from anybody, so only what belongs in one is let through."""
import re

import builder

MOST = 200                                          # things in one pack
LICENSES = ("Free for everything (CC0)", "Free if you name the maker (CC BY 4.0)", "Ask the maker first")
AWAY = {"lib", "mine", "code", "id"}


def _bad(why="This file is not a pack, or it is damaged."):
    raise ValueError(why)


def _line(v, most, other=""):
    return re.sub(r"[\x00-\x1f\x7f]+", " ", str(v if v is not None else "")).strip()[:most] or other


def _int(v, low, high):
    if isinstance(v, bool) or not isinstance(v, (int, float)) or not low <= v <= high or v != int(v):
        _bad()
    return int(v)


def _list(v, most):
    if not isinstance(v, list) or len(v) > most:
        _bad()
    return v


def _plain(v, deep=0):
    """Numbers, short texts, lists and tables of them: the choices of a thing."""
    if v is None or isinstance(v, bool):
        return v
    if isinstance(v, (int, float)):
        return v if abs(v) < 1e9 else _bad()        # also stops NaN and endless numbers
    if isinstance(v, str):
        return v[:2000]
    if deep > 6:
        _bad()
    if isinstance(v, list):
        return [_plain(x, deep + 1) for x in _list(v, 300)]
    if isinstance(v, dict) and len(v) < 200:
        return {k: _plain(x, deep + 1) for k, x in v.items() if re.fullmatch(r"[A-Za-z][A-Za-z0-9_]{0,30}", str(k)) and k not in AWAY}
    _bad()


def _dots(v, size):
    if not isinstance(v, str) or len(v) != size or not re.fullmatch(r"[0-9a-fA-F]*", v):
        _bad()
    return v.lower()


def credit(q):
    return {"pack": _line(q.get("pack"), 60, "Pack"), "author": _line(q.get("author"), 60, "Unknown"), "license": _line(q.get("license"), 120, LICENSES[2])}


def _signed(new, old, by):
    """What somebody made before keeps its own credit."""
    new["by"] = credit(old["by"]) if isinstance(old.get("by"), dict) else by
    return new


def _sprite(s, colors, by):
    w, h = _int(s.get("w"), 8, 128), _int(s.get("h"), 8, 128)
    if w % 8 or h % 8:
        _bad()
    frames = [{"tag": _line(f.get("tag"), 20, "Stand"), "px": _dots(f.get("px"), w * h)} for f in _list(s.get("frames"), 128)]
    rest = _plain({k: v for k, v in s.items() if k not in ("frames", "by")})
    return _signed({**rest, "name": _line(s.get("name"), 38, "Figure"), "w": w, "h": h, "pal": _int(s.get("pal"), 0, colors - 1), "frames": frames or _bad()}, s, by)


def _kit(kit, by):
    colors = [list(row) for row in _list(kit.get("palettes"), 60)]
    if not colors or any(len(r) != 16 or not all(re.fullmatch(r"#[0-9a-fA-F]{6}", str(c)) for c in r) for r in colors):
        _bad()
    new = {"palettes": colors, "sprites": [], "pictures": [], "objects": [], "tiles": []}
    if isinstance(kit.get("tile"), dict):
        t = kit["tile"]
        if t.get("type") not in builder.TYPES:
            _bad()
        new["tile"] = _signed({"name": _line(t.get("name"), 38, "Block"), "type": t["type"], "px": _dots(t.get("px"), 256), "pal": _int(t.get("pal"), 0, len(colors) - 1)}, t, by)
    elif isinstance(kit.get("back"), dict):
        p = kit["back"]
        w, h = _int(p.get("w"), 256, 512), _int(p.get("h"), 128, 256)
        if w not in (256, 512) or h % 8:
            _bad()
        strips = [[_int(s[0], 1, h)] + [_int(v or 0, -64, 64) for v in s[1:5]] for s in _list(p.get("strips") or [], 16) if isinstance(s, list) and len(s) > 1]
        new["back"] = _signed({"name": _line(p.get("name"), 38, "Background"), "w": w, "h": h, "px": _dots(p.get("px"), w * h), "pal": _int(p.get("pal"), 0, len(colors) - 1), "strips": strips}, p, by)
        water = [[_int(v, 0, 512) for v in q] for q in _list(p.get("falls") or [], 12) if isinstance(q, list) and len(q) == 4]
        if water:
            new["back"]["falls"] = water
        if re.fullmatch(r"#[0-9a-fA-F]{6}", str(p.get("sky"))):
            new["back"]["sky"] = p["sky"]
    else:
        new["sprites"] = [_sprite(s, len(colors), by) for s in _list(kit.get("sprites"), 60)]
        for o in _list(kit.get("objects"), 60):
            if o.get("kind") not in builder.KINDS + ["partner"]:
                _bad("This pack needs a newer Ebbur Studio.")
            q = _signed({**_plain({k: v for k, v in o.items() if k != "by"}), "name": _line(o.get("name"), 38, "Thing"), "sprite": _int(o.get("sprite"), 0, len(new["sprites"]) - 1), "sound": -1}, o, by)
            q["shot"] = _int(o.get("shot", -1), -1, len(new["sprites"]) - 1)
            new["objects"].append(q)
        if not new["objects"]:
            _bad()
        new["sounds"] = [{"o": _int(s.get("o"), 0, len(new["objects"]) - 1), "sound": _plain(s.get("sound"))} for s in _list(kit.get("sounds") or [], 60) if isinstance(s.get("sound"), dict)]
    return new


def clean(d):
    try:
        if not isinstance(d, dict) or d.get("app") not in ("Ebbur Studio", "Genesis Maker") or not isinstance(d.get("pack"), dict):
            _bad()
        head = d["pack"]
        by = credit({"pack": head.get("name"), "author": head.get("author"), "license": head.get("license")})
        things = [_kit(q["kit"], by) for q in _list(d.get("things"), MOST)]
    except (KeyError, TypeError, AttributeError, OverflowError, IndexError):
        _bad()
    if not things:
        _bad("There is nothing in this pack.")
    return {"pack": {"name": by["pack"], "author": by["author"], "license": by["license"], "note": _line(head.get("note"), 400)},
            "things": [{"name": (k.get("tile") or k.get("back") or (k["objects"] or [{}])[0])["name"], "kit": k} for k in things]}
