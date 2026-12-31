"""The knight template: a drill for a lance. Strike ahead, strike downwards, dig for treasure."""
import templates as T
from library import Course, Kit


DIG = {"d": "dirt", "g": "gemdirt", "t": "toolblock"}


def dig(c, dx, up, rows):
    """Blocks to dig, written from the top row down: d = plain, g = with a gem, t = with a coin."""
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch in DIG:
                c.put(DIG[ch], dx + x, up + len(rows) - 1 - y)
    return c


def hills(k):
    c = Course(k, "hills", h=22, floor=16, seed=5)
    c.flat(20).put("drillknight", 3).put("sign", 5, text="B strikes with the lance. A or C jumps. Blocks with a gear break: strike them!")
    c.scenery("Tree", 4).coins(9, 1, 3)
    dig(c, 15, 1, ["dgd", "tdt"])
    c.flat(14).put("hoplamp", 6).scenery("Bush", 3).coins(9, 1, 3)
    c.step(2).flat(12).put("sign", 2, text="Hold on to your helmet: press Down in the air to strike downwards. You bounce on what you hit, and break the blocks below.")
    c.scenery("Flower", 9)
    # a shaft with treasure in it
    c.step(2).flat(4).step(-2).flat(3)
    dig(c, 0, 1, ["dgd", "ggg"])
    c.step(2).flat(9).put("shieldbug", 6).scenery("Tree", 2).step(-2)
    c.flat(10).put("sign", 2, text="The beetle hides behind its shield. Strike it from behind, or from above.").put("shieldbug", 8)
    c.gap(9, True).island(4, 1, 1).put("lampbat", 2, 1).put("lampbat", 5, 2).coins(2, 5, 5)
    c.flat(12).put("checkpoint", 2).put("hoplamp", 8).scenery("Tree", 5)
    c.step(2).flat(8).put("frog", 5).coins(1, 1, 3).gap(3).flat(8).put("heart", 2).put("hoplamp", 6)
    dig(c.step(-2).flat(14), 4, 1, ["gdg", "dtd", "ddd"])
    c.scenery("Bush", 1).put("flag", 11)
    return c.finish()


def mine(k):
    c = Course(k, "grotto", h=26, floor=18, seed=8)
    c.flat(16).put("drillknight", 3).scenery("Little mushrooms", 6).coins(8, 1, 3).put("hoplamp", 13)
    c.step(2).flat(3).step(2).flat(4).step(-2).flat(4)
    dig(c, 0, 1, ["gddg", "dggd"])
    c.step(2).flat(8).put("shieldbug", 5).scenery("Glow crystals", 1)
    c.gap(12, True).island(4, 1, 1).island(8, 1, 1).put("lampbat", 2, 1).put("lampbat", 5, 1).put("lampbat", 8, 2).coins(3, 5, 6)
    c.flat(12).put("checkpoint", 2).put("spider", 8).scenery("Little mushrooms", 5)
    dig(c.step(-3).flat(12), 5, 1, ["dgd", "tgt", "ddd"])
    c.put("hoplamp", 10).step(-4).flat(4).put("moongate", 1, to=4)          # a treasure shaft with a secret way out
    dig(c, 0, 1, ["dggd", "dddd", "d  d", "d  d"])
    c.step(2).flat(10).put("shieldbug", 7).put("heart", 2).scenery("Glow crystals", 4)
    c.gap(4, True).flat(4).put("hoplamp", 2).gap(4, True).flat(12).put("shieldbug", 5).put("lampbat", 8, 4)
    dig(c.step(2).flat(14), 3, 1, ["gg", "dd", "dd"])
    c.scenery("Little mushrooms", 7).put("flag", 11)
    return c.finish()


def keep(k):
    c = Course(k, "foundry", h=24, floor=18, seed=2)
    c.flat(16).put("drillknight", 3).scenery("Tank", 6).coins(8, 1, 3).put("shieldbug", 13)
    c.step(2).flat(6).put("hoplamp", 4).gap(10, True).island(4, 1, 2).put("ghost", 3, 2).put("lampbat", 5, 1).coins(3, 5, 4)
    c.flat(10).put("shieldbug", 4).put("wizard", 8).scenery("Lamp", 1)
    c.step(2).flat(4).step(-2).flat(3)
    dig(c, 0, 1, ["tdt", "ggg"])
    c.step(2).flat(8).put("hoplamp", 5).step(-2).flat(10).put("heart", 3).put("checkpoint", 5).scenery("Barrels", 8)
    c.step(-2).flat(26).put("sign", 2, text="The Stove Baron burns the whole wood for his castle. His belly is hot, but his head is soft: strike from above!")
    c.put("stovebaron", 18).scenery("Windows", 9).scenery("Tank", 22)
    return c.finish()


def vault(k):
    c = Course(k, "grotto", h=22, floor=16, seed=4)
    c.flat(16).put("drillknight", 3).put("sign", 5, text="The Moon Vault! Jump up on the ram: it runs fast and leaps far. Down and jump gets you off.")
    c.put("ridgeram", 9).scenery("Glow crystals", 13).gap(5, True).coins(0, 4, 5, 1, "gem").flat(8).put("jar", 3).put("jar", 5)
    c.gap(7, True).coins(1, 5, 5, 1, "gem").flat(6).coins(1, 1, 4).step(3).flat(6).scenery("Little mushrooms", 2).coins(1, 1, 4, 1, "gem")
    c.step(-3).flat(6).put("jar", 3).gap(6, True).coins(0, 5, 6, 1, "gem").flat(16).put("heart", 3).scenery("Glow crystals", 6).put("flag", 11)
    return c.finish()


ROWS = ["##############################",
        "####   ;  #####     #####~~~~#",
        "###  h      ##  %%%%%###~~~~~#",
        "##  h 1      #  %2%%% ##~~K ~#",
        "##    :  ;       :      ~ 3 ~#",
        "# ;   :          :     ~  : ~#",
        "#     ::::::::::::::::::::: ~#",
        "#  h  :    ;     :    ~~~   ;#",
        "##    :  o    o  :   ~~~~  ###",
        "##  P::    #  o  4  ~~~~~  ###",
        "### ;   ######  ;   ~~~~~~~###",
        "#####  ##############~~~~~~###",
        "##############################"]


def land(k):
    """The map: the mine's secret way out opens the vault to the south."""
    spots, clean = {}, []
    for y, row in enumerate(ROWS):
        for x, ch in enumerate(row):
            if ch in "1234P":
                spots[ch] = (x, y)
        clean.append("".join(":" if ch in "1234P" else ch for ch in row))
    m = T.paint(k.theme("worldmap"), clean, {" ": "floor", "h": "hut", "K": "castle", ";": "grass2"})
    things = [k.thing("mapknight", *spots["P"])]
    things += [k.thing("mappoint" if i < 4 else "secretpoint", *spots[str(i)], to=i) for i in range(1, 5)]
    return {"w": len(ROWS[0]), "h": len(ROWS), "map": m, "things": things}


def make():
    k = Kit()
    k.object("drillknight")
    for i in ("shieldbug", "hoplamp", "dirt", "gemdirt", "toolblock", "lampbat", "stovebaron", "opossum") + T.SIDE_THINGS:
        k.object(i)
    for i in ("mapknight", "mappoint", "moongate", "secretpoint", "ridgeram", "jar"):
        k.object(i)
    levels = [T.level(k, "The Baron's Land", "map", 1, land(k), sky="#246d00", parallax="fixed"),
              T.level(k, "Windy Hills", "platformer", 0, hills(k), "hills"),
              T.level(k, "The Glowing Mine", "platformer", 1, mine(k), "grotto"),
              T.level(k, "The Baron's Foundry", "platformer", 8, keep(k), "foundry"),
              T.level(k, "The Moon Vault", "platformer", 1, vault(k), "grotto")]
    return T.finish(k, "Sir Drill", levels, [
        T.rule("score", [{"act": "life", "n": 1}, {"act": "sound", "n": 5}], n=5000),
    ], dict(T.settings(2, ["#ffffb6", "#ff6d00"]), save=True, scores=True, titleMenu={"level": 1}))
