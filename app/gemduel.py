"""The template "Gem duel": a tournament of falling gems against six rivals, each with a way of playing of its own (engine/duel.h)."""
import puzzles
import templates as T
from library import Kit

#         the figure, what it is called, the place, the picture behind, the song, what it says, and how it plays
RIVALS = [("potbig", "Potty", "The Garden", "gardens", 11, "I have been planted here all day. Four gems that touch vanish. Will you play?",
           dict(rival=1, speed=2, colors=4)),
          ("turnipbig", "Coil", "The Meadow", "meadow", 1, "Boing! I pile my gems up against the walls. Nobody knows why!",
           dict(rival=1, speed=3, colors=4, style="edge")),
          ("cook", "Chef Clank", "The Kitchen", "foundry", 11, "Order up! No time to think, just drop them in the pot!",
           dict(rival=2, speed=3, colors=4, style="rush")),
          ("frog", "Old Croak", "The Grotto", "grotto", 8, "Slow and steady. I never let my board fill up, young one.",
           dict(rival=2, speed=3, colors=4, style="careful")),
          ("popbot", "Volt", "The Works", "works", 2, "CALCULATING. ONE GEM NOW, TWELVE STONES LATER.",
           dict(rival=2, speed=4, colors=4, style="build")),
          ("baronrun", "The Baron", "The Castle", "castle", 4, "So you beat my servants. Let me show you what a real chain looks like!",
           dict(rival=3, speed=5, colors=5, style="build"))]


def make():
    k = Kit()
    hero = k.object("fox", health=3)
    levels, rules = [], []
    for i, (who, name, place, picture, song, words, plays) in enumerate(RIVALS):
        q = dict(plays, kind="pairs", warn=True, fair=True, clear=True, moods=True)
        foe = k.object(who)
        k.objects[foe]["name"] = name
        bits = puzzles.add_to(k.palettes, k.tiles, puzzles.EXTRA)
        d = {"w": 20, "h": 13, "map": puzzles.empty({"puzzle": q}, bits), "things": [{"o": hero, "x": 9, "y": 11}, {"o": foe, "x": 18, "y": 11}]}
        levels.append(T.level(k, "%s: %s" % (place, name), "puzzle", song, d, picture, puzzle=q, parallax="fixed"))
        rules.append(dict(T.rule("start", [T.say("%s: %s" % (name, words))], level=i), first=True))
    return T.finish(k, "Gem Duel", levels, rules, dict(T.settings(1, ["#ffff92", "#db6dff"]), save=True))
