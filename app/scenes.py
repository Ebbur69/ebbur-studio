"""Full pages with pictures, menus of the maker's own and the rows of the title (scenes.h in the engine)."""
import levelgfx

MOVES = ["", "left", "right", "up", "down"]     # the order of MV_ in engine.h
PLACES = ["bottom", "middle", "top"]
ROWS = ["continue", "start", "scores", "options", "scene"]          # the order of R_ in engine.h
OPTIONS = ("difficulty", "lives", "sound")
NAMES = {"continue": "CONTINUE", "scores": "HIGH SCORES", "options": "OPTIONS"}
MENU_ROWS, TITLE_ROWS = 8, 8


def rows_of(menu):
    """The rows of a menu that can be shown."""
    return [r for r in menu.get("rows") or [] if str(r.get("text") or "").strip()][:MENU_ROWS]


def menu_acts(p):
    """All actions behind the rows of the menus."""
    return [a for m in p.get("menus") or [] for r in rows_of(m) for a in r.get("do") or []]


def title_rows(p):
    """The rows as (what, own name, pages), in order. Without a choice of the maker it is what the title always had."""
    st = p.get("settings") or {}
    own = (st.get("titleMenu") or {}).get("rows")
    if not own:
        return [("continue", "", 0), ("start", "", 0)] + ([("scores", "", 0)] if st.get("scores") else [])
    count, out = len(p.get("scenes") or []), []
    for r in own:
        what, n = r.get("do"), r.get("n")
        if what not in ROWS or what == "scores" and not st.get("scores"):
            continue
        if what == "scene" and not (isinstance(n, int) and 0 <= n < count):
            continue
        if what != "scene" and any(what == o[0] for o in out):
            continue
        out.append((what, r.get("text") or "", n if what == "scene" else 0))
    if not any(o[0] == "start" for o in out):
        out.insert(0, ("start", "", 0))
    return out[:TITLE_ROWS]


class Scenes:
    """Collects the pictures while the pages are written. All of them share the bank of patterns with the levels."""

    def __init__(self, p, b):
        self.p, self.b = p, b                   # b: what generate() lends: bank, emit, rows, row_of, grid, pattern, notes, budget ...
        self.screens, self.known = [], {}

    def screen(self, n, move="", fit="", room=0):
        """Number of the picture as a whole page; 255 = none. room = patterns that something else needs beside it."""
        b, pictures = self.b, self.p.get("pictures") or []
        if not isinstance(n, int) or not 0 <= n < len(pictures):
            return 255
        fit = "" if move in ("left", "right") else fit
        if (n, fit, room) in self.known:
            return self.known[n, fit, room]
        if len(self.screens) >= 250:
            b.problems.append("There are too many pages with pictures.")
            return 255
        pic = pictures[n]
        w, h = int(b.num(pic.get("w"), 256, 8, 512)), int(b.num(pic.get("h"), 208, 8, 256))
        px = b.grid(pic.get("px"), w, h)
        pal = list(b.rows[b.row_of(pic.get("pal"), 1)])
        pw, ph = w // 8, h // 8
        cells = [[b.bank.add(b.pattern(px, x * 8, y * 8)) for x in range(pw)] for y in range(ph)]
        empty = b.bank.add(("0" * 8,) * 8)
        if fit == "center":
            left, top = (40 - pw) // 2, max(0, (28 - ph) // 2)
            at = lambda x, y: cells[y - top][x - left] if 0 <= y - top < ph and 0 <= x - left < pw and x < 40 else empty
        else:
            at = lambda x, y: cells[min(y, ph - 1)][x % pw]
        plane = [at(x, y) for y in range(32) for x in range(64)]
        many, most = len({v & 0xFFFF for v in plane} | {0}), b.budget - room
        if many > most:
            uses = {}
            for v in plane:
                uses[v & 0xFFFF, 1] = uses.get((v & 0xFFFF, 1), 0) + 1
            swap = levelgfx.alike(uses, b.bank.data, [pal] * 4, many - most)
            plane = [(v & ~0xFFFF ^ swap[v & 0xFFFF][1]) | swap[v & 0xFFFF][0] if v & 0xFFFF in swap else v for v in plane]
            b.notes.append('The picture "%s" has more detail than fits on a page. %d small bits were replaced by others that look like them.' % (pic.get("name", "?"), len(swap)))
        load = sorted({0} | {v & 0xFFFF for v in plane})
        if len(load) > most:
            b.problems.append('The picture "%s" has too much detail for a page.' % pic.get("name", "?"))
        local = {v: i for i, v in enumerate(load)}
        i = len(self.screens)
        sky = 0 if fit == "center" and not any("0" in r for r in px) else b.color(pic.get("sky") or "#000000")
        self.screens.append("{%s,%s,%s,0x%03X,%d}" % (
            b.emit("u16", "scrRuns%d" % i, levelgfx.runs(load)),
            b.emit("u16", "scrMap%d" % i, [v >> 16 | 1 << 13 | local[v & 0xFFFF] for v in plane], "0x%04X"),
            b.emit("u16", "scrPal%d" % i, pal, "0x%03X"), sky, 28 if fit == "center" else min(ph, 32)))
        self.known[n, fit, room] = i
        return i

    def pages(self):
        """Writes the sets of pages, and gives the C text."""
        b, out, refs = self.b, [], []
        for i, s in enumerate((self.p.get("scenes") or [])[:250]):
            pages = []
            for g in (s.get("pages") or [])[:99]:
                pic, crawl = self.screen(g.get("picture"), g.get("move"), g.get("fit")), bool(g.get("crawl"))
                alone = pic == 255
                text = b.text(b.wrap(g.get("text") or "", 36, 999 if crawl else 12 if alone else 5))
                if alone and text == 0xFFFF:
                    continue
                place = PLACES.index(g["place"]) if g.get("place") in PLACES else 1 if alone else 0
                pages.append("{%d,%d,%d,%d,%d,%d}" % (pic, MOVES.index(g["move"]) if g.get("move") in MOVES else 0, place,
                                                      crawl and text != 0xFFFF, text, int(b.num(g.get("time"), 0, 0, 60) * 60)))
            if not pages:
                b.notes.append('The pages "%s" are empty.' % s.get("name", i + 1))
            out.append("static const ScenePage pages%d[] = {%s};\n" % (i, ",".join(pages) or "{0}"))
            refs.append("{pages%d,%d,%d}" % (i, len(pages), b.song(s.get("song"))))
        out.append("const SceneDef g_scenes[] = {%s};\nconst u8 g_sceneCount = %d;\n" % (",".join(refs) or "{0}", len(refs)))
        self.count = len(refs)
        return "".join(out)

    def title(self, letters):
        """What the settings say about the title: picture, movement, rows, where they start, options."""
        st = self.p.get("settings") or {}
        t = st.get("titleMenu") or {}
        rows = title_rows(self.p)
        clean = lambda s: self.b.plain(s).strip().upper()[:28]
        names = [clean(own) or NAMES.get(what) or "" for what, own, n in rows]
        names = [v or ("PAGES" if r[0] == "scene" else "") for v, r in zip(names, rows)]
        listed = ",".join("{%d,%d,%s}" % (ROWS.index(r[0]), r[2], self.b.cstr(v) if v else "0") for r, v in zip(rows, names))
        widest = max(len(v or "NEW GAME") for v in names)
        options = t.get("options") if isinstance(t.get("options"), list) else OPTIONS
        return ("const TitleRow g_titleRows[] = {%s};\n" % listed, self.screen(t.get("picture"), t.get("move"), "", letters),
                MOVES.index(t["move"]) if t.get("move") in MOVES else 0, len(rows),
                15 if widest <= 12 else (42 - widest) // 2, sum(1 << k for k, v in enumerate(OPTIONS) if v in options))

    def tables(self):
        return "const Screen g_screens[] = {%s};\n" % (",\n".join(self.screens) or "{0}")
