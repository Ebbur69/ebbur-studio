"""Shapes of ground drawn with lines, curves and rounds, and shown with any texture: tunnels, bowls, loops of every size.

A shape is {"name", "w", "h" (in tiles), "steps": [...], "coins", "things", "pads"}. Every step adds ground or cuts it away, in order:
  {"do": "add" or "cut", "as": "ground" (all below a line; cut: all above it), "area" (a closed form), "road" (a thick line) or "round",
   "pts": [[x, y], ...] in pixels, "soft": a smooth curve through the points, "r": [half the width, half the height] or [thickness]}
  {"do": "loop", "pts": [[x, y]], "r": [rx, ry]}: a ring to run around in, its middle and the size of the hole; "ring": how it looks (rings.NAMES),
   "rock": cut out of a rock that is one with the ground (else it stands free on posts)
The ready-made ones are in readyshapes.py; the user's own are kept by mine.py. They have no pictures of their own, so they fit every look."""
import hashlib
import json
import math

from PIL import Image, ImageDraw

MOST_W, MOST_H, MOST_CELLS, MOST_STEPS, MOST_POINTS = 60, 40, 1200, 80, 240
THINGS = ("spring", "bigspring", "springside", "springleft", "spikes", "rollgate", "rollgateleft")


def _num(v, low, high):
    if isinstance(v, bool) or not isinstance(v, (int, float)) or not low <= v <= high:
        raise ValueError("This shape has a number that is not possible.")
    return round(v)


def clean(q):
    """A shape from a file or from the window, with nothing in it but what belongs there."""
    if not isinstance(q, dict) or not isinstance(q.get("steps"), list):
        raise ValueError("That is not a shape.")
    w, h = _num(q.get("w"), 2, MOST_W), _num(q.get("h"), 2, MOST_H)
    if w * h > MOST_CELLS or len(q["steps"]) > MOST_STEPS:
        raise ValueError("The shape is too big: at most %d tiles and %d steps." % (MOST_CELLS, MOST_STEPS))
    steps = []
    for s in q["steps"]:
        if not isinstance(s, dict) or s.get("do") not in ("add", "cut", "loop") or not isinstance(s.get("pts"), list) or not 1 <= len(s["pts"]) <= MOST_POINTS:
            raise ValueError("That is not a shape.")
        pts = []
        for p in s["pts"]:
            if not isinstance(p, list) or len(p) != 2:
                raise ValueError("That is not a shape.")
            pts.append([_num(p[0], -400, 1400), _num(p[1], -400, 1100)])
        r = s.get("r") if isinstance(s.get("r"), list) else []
        t = {"do": s["do"], "pts": pts}
        if s["do"] != "loop":
            t["as"] = s.get("as")
            if t["as"] not in ("ground", "area", "road", "round") or len(pts) < {"ground": 2, "area": 3}.get(t["as"], 1):
                raise ValueError("That is not a shape.")
        if s["do"] == "loop" or t["as"] == "round":
            if len(r) != 2:
                raise ValueError("That is not a shape.")
            t["r"] = [_num(v, 40 if s["do"] == "loop" else 4, 160 if s["do"] == "loop" else 500) for v in r]
        elif t["as"] == "road":
            t["r"] = [_num(r[0] if r else 48, 8, 200)]
        if s.get("soft") and s["do"] != "loop":
            t["soft"] = True
        if s["do"] == "loop" and s.get("ring"):
            t["ring"] = _num(s["ring"], 0, 5)
        if s["do"] == "loop" and s.get("rock"):
            t["rock"] = True
        steps.append(t)
    out = {"name": " ".join(str(q.get("name") or "My shape").split())[:40], "w": w, "h": h, "steps": steps}
    spots = lambda k: [[_num(p[0], 0, w - 1), _num(p[1], 0, h - 1)] for p in (q.get(k) if isinstance(q.get(k), list) else [])[:40] if isinstance(p, list) and len(p) == 2]
    for k in ("coins", "pads"):
        if spots(k):
            out[k] = spots(k)
    things = [[t[0], _num(t[1], 0, w - 1), _num(t[2], 0, h - 1)] for t in (q.get("things") if isinstance(q.get("things"), list) else [])[:20]
              if isinstance(t, list) and len(t) == 3 and t[0] in THINGS]
    if things:
        out["things"] = things
    return out


def curve(pts):
    """A soft line through the points."""
    if len(pts) < 3:
        return pts
    q = [pts[0]] + pts + [pts[-1]]
    out = []
    for a, b, c, d in zip(q, q[1:], q[2:], q[3:]):
        for k in range(12):
            t = k / 12
            out.append([.5 * (2 * b[i] + (c[i] - a[i]) * t + (2 * a[i] - 5 * b[i] + 4 * c[i] - d[i]) * t * t + (3 * b[i] - a[i] - 3 * c[i] + d[i]) * t ** 3) for i in (0, 1)])
    return out + [pts[-1]]


def solid(spec, rows):
    """Where there is ground: rows of 0 and 1. It goes on below the drawing for as many rows as asked for."""
    w, h, z = spec["w"] * 16, spec["h"] * 16, 4
    im = Image.new("L", (w * z, h * z))
    d = ImageDraw.Draw(im)
    dot = lambda p, r, v: d.ellipse([(p[0] - r[0]) * z, (p[1] - r[1]) * z, (p[0] + r[0]) * z - 1, (p[1] + r[1]) * z - 1], v)
    for s in spec["steps"]:
        v, pts = (1 if s["do"] == "add" else 0), curve(s["pts"]) if s.get("soft") else s["pts"]
        if s["do"] == "loop" or s["as"] == "round":
            dot(pts[0], s["r"], v)
            continue
        if s["as"] == "road":
            r = s["r"][0] / 2
            for a, b in zip(pts, pts[1:]):
                n = math.hypot(b[0] - a[0], b[1] - a[1]) or 1
                x, y = (b[1] - a[1]) / n * r, (a[0] - b[0]) / n * r
                d.polygon([(p[0] * z, p[1] * z) for p in ((a[0] + x, a[1] + y), (b[0] + x, b[1] + y), (b[0] - x, b[1] - y), (a[0] - x, a[1] - y))], v)
            for p in pts:
                dot(p, (r, r), v)
            continue
        if s["as"] == "ground":
            end = h + 900 if v else -900
            pts = [[pts[0][0], end]] + pts + [[pts[-1][0], end]]
        d.polygon([(x * z, y * z) for x, y in pts], v)
    px = im.resize((w, h), Image.NEAREST).tobytes()
    out = [px[y * w:y * w + w] for y in range(h)]
    return out + [out[-1]] * rows


def mark(spec):
    return hashlib.sha1(json.dumps([spec["w"], spec["h"], spec["steps"]], separators=(",", ":")).encode()).hexdigest()[:8]
