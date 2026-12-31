"""The user's own library, kept for all their games, one file each: things and blocks in projects/my things, shapes of ground in projects/my shapes, a level's own rules in projects/my modes."""
import json
import os
import re
import secrets

import packs
import shapespec

MOST = 500


def folder(projects, name="my things"):
    return os.path.join(projects, name)


def path_of(projects, id, name="my things"):
    if not re.fullmatch(r"[0-9a-f]{12}", str(id)):
        raise ValueError("There is no such thing.")
    return os.path.join(folder(projects, name), id + ".json")


def _files(projects, name):
    at = folder(projects, name)
    for f in os.listdir(at) if os.path.isdir(at) else []:
        if re.fullmatch(r"[0-9a-f]{12}\.json", f):
            try:
                with open(os.path.join(at, f), encoding="utf-8") as g:
                    yield f[:-5], json.load(g)
            except (OSError, ValueError):
                pass                                # one broken file must not hide the others


def _write(projects, name, id, d):
    """Under a new number, or over the one that has the number already."""
    id = id or secrets.token_hex(6)
    path, at = path_of(projects, id, name), folder(projects, name)
    os.makedirs(at, exist_ok=True)
    if not os.path.exists(path) and len(os.listdir(at)) >= MOST:
        raise ValueError("There is room for %d of your own. Remove some first." % MOST)
    with open(path + ".tmp", "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(d, separators=(",", ":")))
    os.replace(path + ".tmp", path)
    return {"id": id}


def _remove(path):
    if os.path.exists(path):
        os.remove(path)
    return {}


def all_of(projects, _=None):
    found = [{"id": id, "name": str(d.get("name")), "kit": d["kit"]} for id, d in _files(projects, "my things") if isinstance(d, dict) and isinstance(d.get("kit"), dict)]
    return {"things": sorted(found, key=lambda d: d["name"].lower())}


def keep(projects, q):
    kit = q.get("kit")
    if not isinstance(kit, dict) or not all(isinstance(kit.get(k), list) for k in ("palettes", "sprites", "objects", "tiles")):
        raise ValueError("That is not a thing.")
    return _write(projects, "my things", q.get("id"), {"name": str(q.get("name"))[:60], "kit": kit})


def keep_pack(projects, q):
    """What somebody has picked from a pack, one file each. What is there already is not kept twice."""
    d, have, kept = packs.clean(q), {json.dumps(d["kit"], sort_keys=True) for _, d in _files(projects, "my things") if isinstance(d, dict) and "kit" in d}, 0
    for t in d["things"]:
        if json.dumps(t["kit"], sort_keys=True) not in have:
            _write(projects, "my things", None, t)
            kept += 1
    return {"kept": kept}


def remove(projects, q):
    return _remove(path_of(projects, q.get("id")))


def shapes(projects):
    found = []
    for id, d in _files(projects, "my shapes"):
        try:
            found.append({"id": id, "shape": shapespec.clean(d)})
        except ValueError:
            pass
    return sorted(found, key=lambda d: d["shape"]["name"].lower())


def keep_shape(projects, q):
    """Also for shapes that come from others: nothing but the shape itself is kept."""
    return _write(projects, "my shapes", q.get("id"), shapespec.clean(q.get("shape")))


def remove_shape(projects, q):
    return _remove(path_of(projects, q.get("id"), "my shapes"))


def _mode(q):
    """Only what belongs to a mode: a name, its rules (twists.py reads them with care) and the time."""
    if not isinstance(q, dict) or not isinstance(q.get("twist"), dict) or len(json.dumps(q["twist"])) > 4000:
        raise ValueError("That is not a game mode.")
    time = q.get("time")
    return {"name": str(q.get("name") or "My mode")[:38], "twist": q["twist"], "time": time if type(time) is int and 0 <= time <= 999 else 0,
            **({"thing": str(q["thing"])[:60]} if q.get("thing") else {})}


def modes(projects, _=None):
    found = []
    for id, d in _files(projects, "my modes"):
        try:
            found.append({"id": id, "mode": _mode(d)})
        except ValueError:
            pass
    return {"modes": sorted(found, key=lambda d: d["mode"]["name"].lower())}


def keep_mode(projects, q):
    return _write(projects, "my modes", q.get("id"), _mode(q.get("mode")))


def remove_mode(projects, q):
    return _remove(path_of(projects, q.get("id"), "my modes"))
