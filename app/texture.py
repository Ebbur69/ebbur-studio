"""Textures that follow the shape of the ground.

A made set of tiles has a name like "tex:Bricks/Halls:grass:sand:green:leaf": the grain of the ground and
the big shapes carved in it, the top edge, the colours of the ground, its second colours and the colours
of the edge. relief.py draws the wall, 128 x 128 pixels, and shapes.py cuts hills, loops, pipes, sides
and undersides out of it."""
import relief
import shapes

# dark to light
RAMPS = {
    "grey": "242424 494949 6d6d6d 929292 dbdbdb", "steel": "242449 494992 6d6db6 9292db dbdbff", "purple": "490049 6d2492 9249db b66dff dbb6ff",
    "blue": "002449 0049b6 246dff 6d92ff b6dbff", "ice": "2449b6 4992db 6db6ff b6dbff ffffff", "teal": "004949 006d6d 249292 6ddbb6 b6ffdb",
    "leaf": "004900 006d24 24b624 92db49 dbff92", "moss": "242400 494900 6d6d24 929249 dbdb92", "sand": "6d4900 b66d24 db9249 ffdb6d ffffb6",
    "gold": "492400 926d00 dbb600 ffdb24 ffffb6", "orange": "6d2400 b64900 ff6d00 ffb649 ffdb92", "brown": "492400 6d4924 926d49 b6926d dbb692",
    "red": "490000 920000 db2424 ff6d6d ffb6b6", "pink": "6d0049 b62492 ff49b6 ff92db ffdbff", "white": "6d6d92 9292b6 b6b6db dbdbff ffffff",
}
CAPS = {
    "none": "None", "grass": "Grass", "long": "Long grass", "snow": "Snow", "slab": "Stone slab", "metal": "Metal plate", "check": "Chequers",
    "sand": "Sand", "bricks": "Row of bricks", "fringe": "Hanging fringe", "ornament": "Ornament", "neon": "Neon tube", "teeth": "Row of teeth",
    "hazard": "Warning stripes", "lamps": "Row of lamps", "boulders": "Stone wall",
    "jungle": "Jungle tufts and log pillars", "coral": "Coral knobs", "castle": "Castle ledge and corner stones",
}
# ready ones to start from: name: pattern, edge, colours, second colours, edge colours
SETS = {
    # one land in four times: the same shapes with other clothes on
    "Sunny coast": ("Bricks/Halls", "grass", "orange", "gold", "leaf"), "Sunny coast, long ago": ("Stone chips/Boulders", "long", "sand", "brown", "moss"),
    "Sunny coast, bright future": ("Square tiles/Arches", "slab", "gold", "teal", "leaf"), "Sunny coast, dark future": ("Riveted plates/Pipes", "teeth", "purple", "red", "orange"),
    "Ice cave": ("Facets/Crystals", "snow", "ice", "blue", "white"), "Ice cave, long ago": ("Cobbles/Boulders", "snow", "steel", "ice", "white"),
    "Ice cave, bright future": ("Smooth/Blocks", "ornament", "ice", "pink", "teal"), "Ice cave, dark future": ("Ribs/Pipes", "metal", "steel", "purple", "red"),
    "Desert": ("Stone chips/Cliffs", "sand", "sand", "orange", "gold"), "Desert, long ago": ("Boards/Steps", "long", "brown", "sand", "leaf"),
    "Desert, bright future": ("Square tiles/Halls", "ornament", "sand", "blue", "gold"), "Desert, dark future": ("Riveted plates/Dunes", "check", "red", "orange", "steel"),
    "Works": ("Riveted plates/Wheels", "metal", "steel", "gold", "orange"), "Works, long ago": ("Planks/Wheels", "slab", "brown", "gold", "grey"),
    "Works, bright future": ("Smooth/Pipes", "neon", "white", "blue", "teal"), "Works, dark future": ("Ribs/Blocks", "teeth", "moss", "red", "brown"),
    # more lands
    "Launch base": ("Riveted plates/Blocks", "check", "gold", "steel", "red"), "Water temple": ("Bricks/Arches", "slab", "teal", "blue", "ice"),
    "Stone garden": ("Bricks/Ledges", "long", "sand", "teal", "leaf"), "Deep boulders": ("Cobbles/Boulders", "grass", "moss", "teal", "leaf"),
    "Marble hall": ("Smooth/Halls", "ornament", "white", "gold", "purple"), "Dragon rock": ("Scales/Cliffs", "slab", "teal", "gold", "gold"),
    "Night city": ("Square tiles/Blocks", "neon", "purple", "blue", "pink"), "Chip city": ("Ribs/Halls", "metal", "blue", "pink", "ice"),
    "Log fort": ("Planks/Ledges", "grass", "brown", "sand", "leaf"), "Red canyon": ("Stone chips/Steps", "sand", "red", "orange", "sand"),
    "Old fort": ("Bricks/Blocks", "bricks", "red", "sand", "grey"), "Jungle wall": ("Leaves/Ledges", "long", "leaf", "moss", "moss"),
    "Crystal night": ("Facets/Crystals", "neon", "purple", "pink", "blue"), "Lava rock": ("Cobbles/Cliffs", "teeth", "red", "gold", "orange"),
    "Checkered hills": ("Chequers/Cliffs", "grass", "orange", "sand", "leaf"), "Blue hills": ("Chequers/Dunes", "grass", "blue", "ice", "leaf"),
    "Candy town": ("Smooth/Wheels", "fringe", "pink", "gold", "white"), "Gold vault": ("Square tiles/Steps", "ornament", "gold", "purple", "red"),
    "Woven camp": ("Weave/Blocks", "fringe", "sand", "red", "blue"), "Carnival": ("Chequers/Wheels", "bricks", "purple", "gold", "red"),
    "Reed village": ("Boards/Arches", "long", "moss", "red", "leaf"), "Moon court": ("Smooth/Arches", "ornament", "blue", "gold", "ice"),
    "Pyramid coast": ("Smooth/Studs", "boulders", "gold", "orange", "blue"), "Pyramid coast, long ago": ("Stone chips/Studs", "long", "sand", "brown", "teal"),
    "Pyramid coast, bright future": ("Square tiles/Studs", "ornament", "pink", "purple", "ice"), "Pyramid coast, dark future": ("Riveted plates/Studs", "check", "red", "purple", "steel"),
    "Pump station": ("Smooth/Drums", "hazard", "leaf", "gold", "orange"), "Pump station, long ago": ("Planks/Drums", "slab", "moss", "brown", "grey"),
    "Pump station, bright future": ("Smooth/Drums", "neon", "blue", "teal", "pink"), "Pump station, dark future": ("Ribs/Drums", "hazard", "purple", "gold", "red"),
    "Machine city": ("Smooth/Panels", "metal", "blue", "gold", "ice"), "Machine city, long ago": ("Bricks/Panels", "grass", "steel", "brown", "leaf"),
    "Machine city, bright future": ("Smooth/Panels", "lamps", "white", "teal", "pink"), "Machine city, dark future": ("Riveted plates/Panels", "teeth", "teal", "red", "brown"),
    "Quartz mine": ("Smooth/Bulges", "boulders", "leaf", "gold", "brown"), "Quartz mine, long ago": ("Leaves/Bulges", "long", "moss", "leaf", "gold"),
    "Quartz mine, bright future": ("Smooth/Bulges", "ornament", "pink", "ice", "gold"), "Quartz mine, dark future": ("Cobbles/Bulges", "hazard", "grey", "red", "brown"),
    "Light road": ("Square tiles/Chevrons", "lamps", "steel", "gold", "gold"), "Green chevrons": ("Smooth/Chevrons", "bricks", "moss", "leaf", "brown"),
    "Steel frame": ("Smooth/Girders", "hazard", "red", "steel", "grey"), "Night frame": ("Ribs/Girders", "lamps", "blue", "purple", "teal"),
    "Lilac dunes": ("Stone chips/Dunes", "sand", "pink", "purple", "purple"), "Step pyramid": ("Bricks/Steps", "teeth", "gold", "teal", "teal"),
    # painted walls
    "Mossy canyon": ("Smooth/Mossy crags", "grass", "brown", "leaf", "leaf"), "Mossy canyon, frozen": ("Smooth/Mossy crags", "snow", "steel", "ice", "white"),
    "Control hall": ("Smooth/Control hall", "lamps", "blue", "gold", "gold"), "Control hall, rusty": ("Smooth/Control hall", "hazard", "brown", "orange", "orange"),
    "Mossy boulders": ("Smooth/Mossy boulders", "long", "teal", "leaf", "leaf"), "Mossy boulders, autumn": ("Smooth/Mossy boulders", "grass", "brown", "orange", "gold"),
    "Switchboard": ("Smooth/Switchboard", "metal", "steel", "orange", "orange"), "Switchboard, night": ("Smooth/Switchboard", "neon", "purple", "teal", "pink"),
    "Carved rock": ("Smooth/Carved rock", "sand", "orange", "leaf", "gold"), "Carved rock, moonlit": ("Smooth/Carved rock", "grass", "purple", "teal", "teal"),
    "Machine blocks": ("Smooth/Machine blocks", "neon", "blue", "gold", "pink"), "Machine blocks, bright": ("Smooth/Machine blocks", "slab", "white", "blue", "teal"),
    "Cut glass": ("Smooth/Cut glass", "snow", "ice", "blue", "white"), "Cut glass, emerald": ("Smooth/Cut glass", "ornament", "teal", "leaf", "gold"),
    "Pipework": ("Smooth/Pipework", "hazard", "steel", "orange", "gold"), "Pipework, copper": ("Smooth/Pipework", "metal", "orange", "teal", "steel"),
    "Studded stone": ("Smooth/Studded stone", "grass", "orange", "leaf", "leaf"), "Studded stone, ruin": ("Smooth/Studded stone", "long", "moss", "teal", "leaf"),
    "Arcade": ("Smooth/Arcade", "castle", "blue", "gold", "ice"), "Arcade, sunset": ("Smooth/Arcade", "castle", "red", "gold", "orange"),
    "Steam drums": ("Smooth/Steam drums", "hazard", "teal", "pink", "gold"), "Steam drums, hot": ("Smooth/Steam drums", "teeth", "red", "gold", "steel"),
    "Great lenses": ("Smooth/Great lenses", "lamps", "steel", "orange", "gold"), "Great lenses, gold": ("Smooth/Great lenses", "ornament", "gold", "blue", "white"),
    "Standing rocks": ("Smooth/Standing rocks", "long", "brown", "leaf", "leaf"), "Standing rocks, desert": ("Smooth/Standing rocks", "sand", "sand", "brown", "gold"),
    "Stone reliefs": ("Smooth/Stone reliefs", "slab", "blue", "ice", "ice"), "Stone reliefs, golden": ("Smooth/Stone reliefs", "ornament", "gold", "red", "red"),
    "Hedges": ("Smooth/Hedges", "jungle", "leaf", "gold", "leaf"), "Hedges, blue": ("Smooth/Hedges", "jungle", "teal", "pink", "ice"),
    "Lattice": ("Smooth/Lattice", "metal", "steel", "orange", "orange"), "Lattice, night": ("Smooth/Lattice", "lamps", "purple", "gold", "teal"),
    # for climbing and jumping
    "Vine garden": ("Cobbles/Ledges", "jungle", "sand", "pink", "leaf"), "Vine garden, night": ("Cobbles/Ledges", "jungle", "purple", "ice", "teal"),
    "Vine garden, autumn": ("Planks/Ledges", "jungle", "brown", "red", "orange"), "Vine garden, frozen": ("Facets/Ledges", "jungle", "steel", "pink", "ice"),
    "Reef": ("Cobbles/Bulges", "coral", "gold", "purple", "pink"), "Reef, deep": ("Cobbles/Bulges", "coral", "blue", "gold", "teal"),
    "Reef, dead": ("Stone chips/Bulges", "coral", "grey", "sand", "white"), "Reef, glowing": ("Smooth/Bulges", "coral", "teal", "leaf", "gold"),
    "Seaside castle": ("Bricks/Blocks", "castle", "steel", "red", "sand"), "Seaside castle, dusk": ("Bricks/Halls", "castle", "purple", "orange", "pink"),
    "Seaside castle, ruin": ("Stone chips/Crags", "castle", "moss", "brown", "grey"), "Seaside castle, golden": ("Square tiles/Arches", "castle", "gold", "blue", "white"),
}
# names from before the big shapes
FORMER = {"Mixed bricks": "Bricks/Blocks", "Carved stone": "Bricks/Halls", "Ice crystals": "Facets/Crystals", "Riveted plate": "Riveted plates/Blocks", "Logs": "Planks/Ledges",
          "Scales": "Scales/Cliffs", "Cobbles": "Cobbles/Boulders", "Boulders": "Cobbles/Boulders", "Rock layers": "Stone chips/Cliffs", "Woven leaves": "Leaves/Ledges"}
WATER = ("004992", "006ddb", "24b6ff")

# what grows on top
TUFTS = {"grass": ["0000000c00000000", "000c00bc00c00000", "00bc00bb0bc00c00", "00abc0ab0bb0bc00", "000ab0ab0ab0b000", "000aabaaabaaa000"],
         "grass2": ["00000000000c0000", "0000c00000bc0000", "00c0bc00c0bb00c0", "00bcab0bcab00bc0", "000baa0ba0ab0b00", "000aaabaaaaaa000"]}
GROWTH = {k: TUFTS for k in ("grass", "long", "fringe", "jungle")}
PEBBLES = {"grass": ["0000055000000000", "0000566500000000", "0003455300550000", "0003443305443000"],
           "grass2": ["0000000005500000", "0000000056650000", "0055000345543000", "0544300334433000"]}


def mix(a, b):
    return "".join("%02x" % ((int(a[i:i + 2], 16) + int(b[i:i + 2], 16)) // 2 // 36 * 36) for i in (0, 2, 4))


def split(id):
    p = id.split(":")
    if len(p) != 6 or p[0] != "tex" or p[2] not in CAPS or any(ramp(c) is None for c in p[3:]) or not parts(p[1]):
        raise KeyError(id)
    return p[1:]


def parts(p):
    """The grain and the big shapes of a pattern, or None."""
    if "/" not in p:
        p = p + "/Plain" if p[:1] == "@" else FORMER.get(p, "Bricks/Halls")
    grain, big = p.split("/", 1)
    ok = big in relief.RELIEFS and (grain in relief.GRAINS or grain[:1] == "@" and len(grain) == 257 and all(c in "0123456789" for c in grain[1:]))
    return (grain, big) if ok else None


def ramp(c):
    if c in RAMPS:
        return RAMPS[c].split()
    r = c.split("-")
    ok = len(r) == 5 and all(len(v) == 6 and all(q in "0123456789abcdef" for q in v) for v in r)
    return r if ok else None


def name(id):
    p, c, a, b, e = split(id)
    grain, big = parts(p)
    return next((n for n, s in SETS.items() if s == (p, c, a, b, e)), None) or (
        ("Own texture" if grain[0] == "@" else grain) + ", " + big.lower() + (", " + CAPS[c].lower() if c != "none" else "") + " (" + (a if a in RAMPS else "own colours") + ")")


def palette(a, b, e):
    a, b, e = ramp(a), ramp(b), ramp(e)
    line = mix(a[0], "000000")
    pal = ["#000000"] + ["#" + c for c in [line] + a + [b[1], b[2], b[4]] + [e[1], e[2], e[4]] + [WATER[1], line, "ffffff"]]
    for c in (mix(a[1], "000024"), mix(a[0], b[0]), "242449"):      # the wall behind: dark, but not as dark as the lines
        if c not in (line, "000000"):
            pal[14] = "#" + c
            break
    return pal


def make(id, roles=None):
    """The set of tiles as a theme of the library. roles: only these, for a quick picture."""
    pattern, edge, a, b, e = split(id)
    wall = relief.wall(*parts(pattern))
    tiles, stamps = shapes.shapes(edge, wall, roles)
    for role, rows in (GROWTH.get(edge) or PEBBLES).items():
        if roles is None or role in roles:
            tiles.append({"role": role, "type": "empty", "px": "0" * (256 - 16 * len(rows)) + "".join(rows)})
    return {"name": name(id), "credit": "", "pal": palette(a, b, e), "tiles": tiles, "stamps": stamps, "wall": wall}


_choices = None


def choices(show):
    """All that can be chosen, for the editor. show: the roles of the small pictures."""
    global _choices
    if _choices is None:
        def look(id):
            t = make(id, show)
            return {"name": t["name"], "pal": t["pal"], "wall": t["wall"], "show": [next(({k: q[k] for k in ("px", "mask", "drop") if k in q} for q in t["tiles"] if q["role"] == r), {"px": ""}) for r in show]}

        small = lambda v, n: "".join(v[y * 128 * 128 // n + x * 128 // n] for y in range(n) for x in range(n))
        _choices = {"grains": {k: "".join(relief.wall(k, "Plain")[y * 128:y * 128 + 32] for y in range(32)) for k in relief.GRAINS},
                    "reliefs": {k: small(relief.wall("Smooth", k), 64) for k in relief.RELIEFS}, "caps": CAPS,
                    "ramps": {k: ["#" + c for c in v.split()] for k, v in RAMPS.items()},
                    "sets": {i: look(i) for i in (":".join(("tex",) + s) for s in SETS.values())}}
    return _choices


class Themes(dict):
    """The themes of the library, and any made one by its name."""
    def __missing__(self, id):
        t = make(id)
        if len(self) > 200:                               # made ones are quick to make again
            for k in [k for k in self if k.startswith("tex:")]:
                del self[k]
        self[id] = t
        return t

    def built(self):
        return {k: v for k, v in self.items() if not k.startswith("tex:")}
