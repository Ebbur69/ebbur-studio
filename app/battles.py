"""Turn-based battles: turns the project's team, creatures and moves into data for engine/battle.h."""

EFFECTS = ["", "heal", "poison", "sleep", "drain", "weaken", "boost"]
SLOTS = ["weapon", "armour", "charm"]                          # what each fighter can wear, one of each
TYPES = ["Plain", "Flame", "Water", "Leaf", "Stone", "Spark", "Shadow", "Light"]
STRONG = [[], [3], [1], [4], [5], [2], [7], [6]]                # what each type beats
BAR = ["DDDDDDDD WWWWWWWW %s WWWWWWWW DDDDDDDD" % " ".join(c * n + "D" * (8 - n) for c in "YYOO") for n in (0, 1, 2, 3, 4, 5, 6, 8)]


class Battle:
    def __init__(self, p, levels, num, ref, notes):
        b = p.get("battle") or {}
        self.b, self.num, self.ref = b, num, ref
        self.creatures, self.moves = (b.get("creatures") or [])[:120], (b.get("moves") or [])[:120]
        self.objects, self.sprites = p.get("objects") or [], p.get("sprites") or []
        self.troops, self.real = [], len(levels)
        acts = lambda r: [a for a in self.flat(r.get("do"))]
        rules = p.get("rules") or []
        self.team = self.pairs(b.get("team"))[:6]
        joins = [(ref(a.get("c"), len(self.creatures)), 1) for r in rules for a in acts(r) if a.get("act") == "join"]
        joins = [j for j in joins if j[0] != 255]
        self.on = bool(b.get("on") and self.creatures and (self.team or joins))
        if b.get("on") and not self.on:
            notes.append("Battles are on, but there is nobody in the team. Add someone on the Battles tab.")
        self.levels, self.where, self.wild = list(levels), {}, {}
        if not self.on:
            return
        ours = {c for c, _ in self.team + joins}
        for i, l in enumerate(levels):
            self.wild[i] = self.wild_list(l)
            if b.get("catch"):
                ours |= {w[0] for w in self.wild[i] if num(self.creatures[w[0]].get("catch"), 0, 0, 100)}
        while True:
            more = {ref(self.creatures[c].get("into"), len(self.creatures)) for c in ours if num(self.creatures[c].get("grow"), 0, 0, 50)} - {255} - ours
            if not more:
                break
            ours |= more
        for i, l in enumerate(levels):
            foes = {w[0] for w in self.wild[i]}
            for t in l.get("things") or []:
                o = ref(t.get("o"), len(self.objects))
                if o != 255:
                    foes |= {c for c, _ in self.troop(self.objects[o])}
            for r in rules:
                if ref(r.get("level"), len(levels)) in (255, i):
                    for a in acts(r):
                        if a.get("act") == "battle":
                            foes |= {c for c, _ in self.pairs(a.get("foes"))}
            if not foes or l.get("mode") in ("race", "map"):
                continue
            pics = [v for v in ((l.get("wild") or {}).get("picture"), b.get("picture"), l.get("picture")) if isinstance(v, int) and v >= 0]
            show = [ref(self.creatures[c].get("sprite"), len(self.sprites)) for c in sorted(ours) + sorted(foes)]
            self.where[i] = len(self.levels)
            self.levels.append({"name": "Battle", "mode": "topdown", "w": 20, "h": 13, "map": self.ground(p, l), "things": [], "sky": l.get("sky"),
                                "picture": pics[0] if pics else None, "arena": [n for n in dict.fromkeys(show) if n != 255]})

    def ground(self, p, l):
        """something to stand on: the floor that the level itself has most of, with tall grass behind it"""
        tiles, m, count = p.get("tiles") or [], l.get("map") or [], {}
        kinds = ("empty", "grass") if l.get("mode") == "topdown" else ("solid",)
        for t in m:
            if isinstance(t, int) and 0 < t < len(tiles) and tiles[t].get("type") in kinds:
                count[t] = count.get(t, 0) + 1
        floor = [t for t in count if tiles[t].get("type") != "grass"]
        if not floor:
            return []
        floor = max(floor, key=count.get)
        tall = [t for t in count if tiles[t].get("type") == "grass"]
        return [0] * 100 + [max(tall, key=count.get) if tall else floor] * 20 + [floor] * 140

    def flat(self, acts):
        for a in acts or []:
            yield a
            for q in a.get("answers") or []:
                yield from self.flat(q.get("do"))

    def pairs(self, items):
        out = [(self.ref(t.get("c"), len(self.creatures)), int(self.num(t.get("level"), 5, 1, 50))) for t in items or []]
        return [t for t in out if t[0] != 255]

    def troop(self, o):
        foe = str(o.get("kind")).startswith("enemy") or o.get("kind") == "boss"
        return self.pairs(o.get("troop"))[:3] if getattr(self, "on", False) and foe else []

    def wild_list(self, l):
        out = []
        for w in ((l.get("wild") or {}).get("list") or [])[:12]:
            c, lo = self.ref(w.get("c"), len(self.creatures)), int(self.num(w.get("lo"), 2, 1, 50))
            if c != 255:
                out.append((c, lo, max(lo, int(self.num(w.get("hi"), lo, 1, 50))), int(self.num(w.get("weight"), 10, 1, 100))))
        return out

    def add_troop(self, foes):
        """a battle started by a rule: where it begins in g_troops, and how many"""
        t = self.pairs(foes)[:3]
        self.troops += t
        return len(self.troops) - len(t), len(t)

    def level(self, i):
        """the end of a LevelDef"""
        l = self.levels[i]
        w = self.wild.get(i) if i in self.where else None
        s = l.get("wild") or {}
        n = self.num
        return "%d,%d,%d,%d,%d,%s" % (self.where.get(i, 255), n(s.get("chance"), 12, 1, 100), len(w or []), n(s.get("max"), 1, 1, 3),
                                      1 if s.get("everywhere") else 0, "wild%d" % i if w else "0")

    def wild_data(self, i):
        w = self.wild.get(i) if i in self.where else None
        return ["static const Wild wild%d[] = {%s};\n" % (i, ",".join("{%d,%d,%d,%d}" % x for x in w))] if w else []

    def combos(self):
        """moves that two or three do together: who, and which move"""
        out = []
        for c in self.b.get("combos") or []:
            who = [self.ref(w, len(self.creatures)) for w in (c.get("who") or [])[:3]]
            who, move = [w for w in who if w != 255], self.ref(c.get("m"), len(self.moves))
            if len(who) > 1 and move != 255:
                out.append(tuple((who + [255, 255])[:3] + [move]))
        return out[:40]

    def data(self, cstr, song):
        n, b, ref, out, cs = self.num, self.b, self.ref, [], []
        for i, c in enumerate(self.creatures if self.on else []):
            mv = sorted([(int(n(m.get("level"), 1, 1, 50)), ref(m.get("m"), len(self.moves))) for m in c.get("moves") or []], key=lambda m: m[0])
            mv = [m for m in mv if m[1] != 255][:16]
            if mv:
                out.append("static const u8 knows%d[] = {%s};\n" % (i, ",".join("%d,%d" % (m, at) for at, m in mv)))
            grow = int(n(c.get("grow"), 0, 0, 50))
            cs.append("{%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d}" % (
                cstr(str(c.get("name") or "Nobody")[:10].upper()), ref(c.get("sprite"), len(self.sprites)), n(c.get("type"), 0, 0, 7), n(c.get("hp"), 20, 1, 200),
                n(c.get("att"), 10, 1, 200), n(c.get("def"), 8, 1, 200), n(c.get("spd"), 8, 1, 200), n(c.get("tp"), 10, 0, 200),
                n(c.get("xp"), 10, 0, 250), n(c.get("coins"), 3, 0, 250), 0 if c.get("hero") else n(c.get("catch"), 0, 0, 100), grow,
                ref(c.get("into"), len(self.creatures)) if grow else 255, "knows%d" % i if mv else "0", len(mv), 1 if c.get("hero") else 0))
        out.append("const Creature g_creatures[] = {%s};\n" % (",\n".join(cs) or "{0}"))
        out.append("const FMove g_moves[] = {%s};\n" % (",\n".join("{%s,%d,%d,%d,%d,%d,%d}" % (
            cstr(str(m.get("name") or "Move")[:12].upper()), n(m.get("type"), 0, 0, 7), n(m.get("power"), 8, 0, 60), n(m.get("cost"), 3, 0, 99),
            n(m.get("rate"), 95, 1, 100), EFFECTS.index(m["effect"]) if m.get("effect") in EFFECTS else 0, 1 if m.get("all") else 0)
            for m in (self.moves if self.on else [])) or "{0}"))
        gear = [(ref(g.get("obj"), len(self.objects)), ref(g.get("who"), len(self.creatures)), n(g.get("att"), 0, 0, 100), n(g.get("def"), 0, 0, 100), SLOTS.index(g["slot"]) if g.get("slot") in SLOTS else 0)
                for g in b.get("gear") or []] if self.on else []
        gear = [g for g in gear if g[0] != 255][:40]
        out.append("const Gear g_gear[] = {%s};\n" % (",".join("{%d,%d,%d,%d,%d}" % g for g in gear) or "{0}"))
        out.append("const u8 g_troops[] = {%s};\n" % (",".join("%d,%d" % t for t in self.troops) or "0"))
        out.append("const u8 g_strong[8] = {%s};\n" % ",".join(str(sum(1 << t for t in s)) for s in STRONG))
        combos = self.combos() if self.on else []
        out.append("const Combo g_combos[] = {%s};\n" % (",".join("{{%d,%d,%d},%d}" % c for c in combos) or "{{0}}"))
        team = (self.team if self.on else []) + [(0, 0)] * 6
        out.append("const FightCfg g_fight = {%d,%d,%d,%d,%d,%d,%d,%d,{%s},%d,%d,%d,%d,%d};\n" % (
            self.on, n(b.get("front"), 2, 1, 3), song(b.get("song")) if self.on else 255, ref(b.get("healObj"), len(self.objects)), n(b.get("healBy"), 20, 1, 250),
            ref(b.get("netObj"), len(self.objects)), 1 if b.get("catch") else 0, len(self.team) if self.on else 0,
            ",".join("{%d,%d}" % t for t in team[:6]), len(gear), n(b.get("beside"), 1, 0, 2), 12 if b.get("rest") else 0,
            (1 if b.get("worn") else 0) + (2 if b.get("shopHelp") else 0), len(combos)))
        return out
