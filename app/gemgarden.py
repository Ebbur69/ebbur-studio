"""The template "Gem garden": falling gems for one player, with a hint, friends that help and an endless game (engine/helpers.h)."""
import puzzles
import templates as T
from library import Kit

FRIENDS = [("potbot", "Potty"), ("turnip", "Coil"), ("frog", "Old Croak")]
#          the name, the picture behind, the song, what is said first, and the rules
LEVELS = [("The First Bed", "gardens", 11, "Four gems of one colour that touch vanish. The blinking marks show a good place for the pair.",
           dict(goal=40, speed=1, colors=3, hint=True)),
          ("Helping Hands", "meadow", 1, "Your friends have come to help! When it says UP!, press up. Potty sweeps the floor, Coil paints, and Old Croak breaks what is on top.",
           dict(goal=80, speed=2, colors=4, hint=True, helpers=True)),
          ("The Endless Garden", "grotto", 8, "This one never ends. It gets faster, and stones begin to fall. How far can you get?",
           dict(endless=True, speed=2, colors=4, helpers=True))]


def make():
    k = Kit()
    hero = k.object("fox", health=3)
    friends = []
    for who, name in FRIENDS:
        friends.append(k.object(who))
        k.objects[friends[-1]]["name"] = name
    levels, rules = [], []
    for i, (name, picture, song, words, plays) in enumerate(LEVELS):
        q = dict(plays, kind="pairs", rival=0, w=6, fair=True, clear=True)
        bits = puzzles.add_to(k.palettes, k.tiles, puzzles.EXTRA)
        things = [{"o": hero, "x": 18, "y": 11}]
        if q.get("helpers"):
            things += [{"o": o, "x": x, "y": 11} for o, x in zip(friends, puzzles.HELPER_X)]
        d = {"w": 20, "h": 13, "map": puzzles.empty({"puzzle": q}, bits), "things": things}
        levels.append(T.level(k, name, "puzzle", song, d, picture, puzzle=q, parallax="fixed"))
        rules.append(dict(T.rule("start", [T.say(words)], level=i), first=True))
    return T.finish(k, "Gem Garden", levels, rules, dict(T.settings(11, ["#92ff92", "#ffdb49"]), save=True))
