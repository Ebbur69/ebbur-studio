"""Moon Island, the third place of the adventure template: tools that open the way, ledges, a raft, day and night."""
from library import paint, stamp

# # hedge, ~ water, : path, [_] ledge; b dry bush, O round rock, H house, t tree, S shrine
MAP = [
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~####################~~~~~~~~~~~~~~~~",
    "~~##   c    ##     c  ~~~~~~      ~~~~",
    "~~##  c c   ##         ~~~~~  S    ~~~",
    "~~##   c    ##     R   ~~~~        ~~~",
    "~~##  ,     ,          ~~~~    L   ~~~",
    "~~##      ; ##       c ~~~~  c   c ~~~",
    "~~##        ##  ,     ~~~~~~   c  ~~~~",
    "~~###[____]#######O######~~~~~~~~~~~~~",
    "~~##        ##   ;      ##~~~~~~~~~~~~",
    "~~##   G    ##         n ##~~~~~~~~~~~",
    "~~##        ##   H     t  ##~~~~~~~~~~",
    "~~########b###         ,  ##~~~~~~~~~~",
    "~~## t                    ##~~~~~~~~~~",
    "~~##           w         ;##~~~~~~~~~~",
    "~~##   s                 ###~~~~~~~~~~",
    "~~##  ,          i ::    ##~~~~~~~~~~~",
    "~~##         f     ::    ##~~~~~~~~~~~",
    "~~##    A          :: s ##~~~~~~~~~~~~",
    "~~### ;  n t       :: ###~~~~~~~~~~~~~",
    "~~~####            ::###~~~~~~~~~~~~~~",
    "~~~~~###,       P  ::##~~~~~~~~~~~~~~~",
    "~~~~~~~###        E ##~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
]
STAMPS = {"H": "House", "t": "Tree", "S": "Shrine"}


def say(text):
    return {"act": "message", "text": text}


def rule(obj, do, **k):
    return dict({"when": "touch", "obj": obj, "n": 0, "level": -1, "repeat": True, "do": do}, **k)


def objects(k):
    """The new things of the island. They come after the others, so that no number changes."""
    ferry = k.object("doorway")
    k.objects[ferry].update(name="Ferry", sprite=k.sprite("raft"))
    return {"P": ("rpghero", {}), "c": ("coin", {}), "L": ("life", {}), "A": ("axe", {}), "G": ("glove", {}), "R": ("raft", {}),
            "b": ("drybush", {}), "O": ("roundrock", {}), "s": ("slime", {"when": "day"}), "n": ("ghost", {"when": "night"}),
            "f": ("fireflies", {"when": "night"}), "i": ("sage", {}), "E": ("doorway", {"to": 0}),
            "w": ("woman", {"when": "day", "text": "Only birds live here by day. But when the moon comes up, the owl ghosts wake!"})}


def make(k):
    """The level and its rules, for templates.adventure()."""
    marks = objects(k)
    t, w = k.theme("village"), len(MAP[0])
    clean = ["".join(" " if c in marks or c in STAMPS else c for c in row) for row in MAP]
    m = paint(t, clean, {" ": "floor", "[": "ledgel", "_": "ledge", "]": "ledger"})
    things = []
    for y, row in enumerate(MAP):
        for x, c in enumerate(row):
            if c in STAMPS:
                stamp(t, m, w, STAMPS[c], x, y + len(t.stamps[STAMPS[c]]) - 1, None)
            elif c in marks:
                things.append(k.thing(marks[c][0], x, y, **marks[c][1]))
    things.sort(key=lambda a: k.objects[a["o"]]["kind"] != "player")
    axe, glove, raft = (k.object(i) for i in ("axe", "glove", "raft"))
    sage = k.object("sage")
    rules = [
        rule(k.object("drybush"), [say("The dry branches are as hard as wood. An axe would do it.")], lacks=axe, level=2),
        rule(k.object("roundrock"), [say("The rock is too heavy. If only you had stronger hands!")], lacks=glove, level=2),
        dict(rule(axe, [say("You found an axe! Walk into dry bushes to cut them down.")]), when="has", repeat=False),
        dict(rule(glove, [say("A strong glove! Now you can push round rocks.")]), when="has", repeat=False),
        dict(rule(raft, [say("A raft! Just walk out on the water.")]), when="has", repeat=False),
        rule(sage, [{"act": "ask", "text": "Welcome to my inn on Moon Island. Do you want to sleep?", "answers": [
            {"text": "Until the morning", "do": [{"act": "clock", "hour": "morning"}, {"act": "rest"}, say("Good morning! The sun is up.")]},
            {"text": "Until the evening", "do": [{"act": "clock", "hour": "evening"}, say("Good evening. Look out for ghosts!")]},
            {"text": "No, thank you", "do": []}]}], level=2),
        dict(rule(-1, [say("Night falls over the island...")]), when="night", level=2, repeat=False)]
    return {"w": w, "h": len(MAP), "map": m, "things": things}, rules
