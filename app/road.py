"""The road seen from the driver's seat: tables and graphics for racing levels in 3D.

The level is the same map as in a race seen from above. Here the middle of its road is measured, and
turned into a line that bends (the curves), hills, one picture of a straight road and small versions
of everything that stands beside it."""
import math

from PIL import Image

ROW = 104                       # the line of the road where the player's car is
SCALES = [1, .74, .54, .39, .27, .17, .1]
OFF = ("solid", "hazard", "slow")
#         grass light, dark, edge light, dark, road light, dark, line
STYLES = {
    "grass": ("#249200", "#246d00", "#ffffff", "#db2424", "#6d6d6d", "#606060", "#ffffff"),
    "desert": ("#dbb66d", "#dbb649", "#ffffff", "#b66d24", "#92816d", "#80706d", "#ffffff"),
    "snow": ("#ffffff", "#dbdbff", "#4949db", "#ffffff", "#9292b6", "#80809f", "#ffff49"),
    "night": ("#002449", "#002424", "#ff49ff", "#4900b6", "#242449", "#242436", "#49dbff"),
    "city": ("#929292", "#808080", "#ffffff", "#494949", "#494949", "#404040", "#ffdb00"),
    "beach": ("#ffdb92", "#ffdb6d", "#ffffff", "#0092db", "#6d6d6d", "#606060", "#ffffff"),
    "lava": ("#492400", "#490000", "#ffb600", "#db2400", "#494949", "#404040", "#ffdb49"),
}
HILLS = {"none": 0, "small": 45, "big": 95}


def smooth(v, sigma):
    r = int(sigma * 3)
    k = [math.exp(-(i / sigma) ** 2 / 2) for i in range(-r, r + 1)]
    s, n = sum(k), len(v) - 1
    return [sum(a * v[min(n, max(0, y + i - r))] for i, a in enumerate(k)) / s for y in range(len(v))]


def measure(types, w, h, hills):
    """types: the kind of every tile. Tables for the engine, one entry for each row of the map."""
    mids, wide, last = [], [], w / 2
    for y in range(h - 1, -1, -1):              # from the start to the finish
        parts, x = [], 0
        while x < w:
            if types[y * w + x] in OFF:
                x += 1
                continue
            a = x
            while x < w and types[y * w + x] not in OFF:
                x += 1
            parts.append((a, x))
        if parts:                               # the part that goes on from the row before
            a, b = min(parts, key=lambda p: abs((p[0] + p[1]) / 2 - last))
            if b - a < w:
                last = (a + b) / 2
                wide.append(b - a)
        mids.append(last)
    mids.reverse()
    wide.sort()
    half = min(100, max(40, (wide[len(wide) // 2] if wide else 8) * 8))
    lane = smooth([m * 16 for m in mids], 3)
    bend = smooth([m * 16 for m in mids], 8)

    def far(e, y, dz):                          # how far the road has turned away, dz pixels ahead
        at = lambda p: e[min(h - 1, max(0, p))]
        r = y - dz // 16
        return at(r) - at(y) - (at(y - 1) - at(y)) * dz / 16

    top = max([abs(far(bend, y, dz)) * 4800 / (dz + 46) for y in range(h) for dz in (200, 400, 700, 1100)] or [0])
    k = min(60.0, 125 * 256 / top) if top > 1 else 0
    curve = [max(-32000, min(32000, round((v - w * 8) * k))) for v in bend]
    slope = lambda y: curve[max(0, min(h - 1, y - 1))] - curve[max(0, min(h - 1, y))]
    most = max(abs(slope(y - 2) - slope(y + 2)) for y in range(h))
    pull = min(4000, round(250 * 64 / most)) if most > 2 else 0
    a = HILLS.get(hills, 0)
    up = [round(a * min(1, (h - y) / 60) * (0.62 * math.sin((h - y) / 9.5) + 0.38 * math.sin((h - y) / 5.3 + 1))) for y in range(h)]
    return {"half": half, "lane": [round(v * 8) for v in lane], "curve": curve, "pull": pull, "hill": up}


def picture():
    """512 x 256: the road with light and dark parts swapped, one above the other, and an empty part."""
    out = []
    for dark, first in ((0, 1), (1, 25)):
        for i in range(first, 121):
            half = 160 * i / 120
            edge, line = max(1, half / 9), max(.5, half / 45)
            row = []
            for x in range(256):
                d = x + .5
                c = 6 if dark else 5
                if d > half:
                    c = 2 if dark else 1
                elif d > half - edge:
                    c = 4 if dark else 3
                elif not dark and i > 5 and abs(d - half / 3) < line:
                    c = 7
                row.append("%x" % c)
            out.append("".join(reversed(row)) + "".join(row))
    return out + ["0" * 512] * (256 - len(out))


def small(frame, w, h, colors, scale):
    """The picture at another size, as a sprite whose sides can be divided by 8. (w, h, rows)"""
    if scale == 1:
        return w, h, frame
    img = Image.new("RGBA", (w, h))
    img.putdata([(0, 0, 0, 0) if c == "0" else tuple(colors[int(c, 16)]) + (255,) for r in frame for c in r])
    nw, nh = max(2, round(w * scale)), max(2, round(h * scale))
    img = img.convert("RGBa").resize((nw, nh), Image.BOX).convert("RGBA")
    use = sorted({int(c, 16) for r in frame for c in r} - {0})
    known = {}

    def near(p):
        if p[3] < 110:
            return "0"
        if p not in known:
            known[p] = "%x" % min(use, key=lambda n: sum((a - b) ** 2 for a, b in zip(p, colors[n])))
        return known[p]
    px = list(img.getdata())
    bw, bh = (nw + 7) // 8 * 8, (nh + 7) // 8 * 8
    left = (bw - nw) // 2
    rows = ["0" * bw] * (bh - nh)
    for y in range(nh):
        rows.append("0" * left + "".join(near(p) for p in px[y * nw:y * nw + nw]) + "0" * (bw - nw - left))
    return bw, bh, rows
