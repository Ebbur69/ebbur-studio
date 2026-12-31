"""The long arms template: throw your hands at what you want to have, hit, climb or swing round."""
import templates as T
from library import Course, Kit


def gardens(k):
    c = Course(k, "gardens", h=26, floor=19, seed=9)
    c.flat(18).put("lemur", 3).put("sign", 5, text="B throws your long arms where the arrows point. They fetch coins, and pull you to what they grab. A or C jumps.")
    c.scenery("Curled fern", 8).coins(10, 5, 4)
    c.flat(16).put("bloomer", 7).scenery("Tree", 2).scenery("Flower", 12).coins(11, 1, 3)
    c.step(2).flat(8).put("crate2", 3).put("crate2", 3, 2).put("turnip", 6).scenery("Bush", 1)
    # a wall that is too high to jump
    c.flat(5).put("sign", 1, text="Too high to jump? Hold B against the wall to hang there. Hold Up and let go: you fly up, and can grab it again.")
    c.step(8).flat(9).put("heart", 6).scenery("Curly mushroom", 3).put("bloomer", 7)
    c.step(-3).flat(8).put("sign", 1, text="Throw your arms at a star and keep B held: round you go. Let go of B when you are flying the way you want.").scenery("Flower", 5)
    c.gap(9, True).put("star", 3, 4).coins(6, 6, 3)
    c.flat(9).put("checkpoint", 2).put("turnip", 6).scenery("Tree", 4)
    c.gap(16, True).put("star", 3, 4).put("star", 10, 5).coins(5, 7, 3).coins(12, 7, 3).put("lampfly", 7, 8)
    c.step(-2).flat(14).put("bloomer", 5).put("bloomer", 10).scenery("Bush", 3).scenery("Leafy tree", 8)
    # keep B held until the hero spins at full speed, then let go
    c.flat(12).put("sign", 1, text="Spin until you go no faster, then let go: you are a comet! Steer with the arrows and ram whatever is in the way.")
    c.put("star", 5, 4)
    for y in range(1, 5):
        c.put("crate2", 10, y)
    c.flat(12).put("turnip", 2).put("bloomer", 5).put("turnip", 8).put("lampfly", 6, 5).coins(1, 4, 8).scenery("Curled fern", 10)
    c.gap(7, True).island(3, 2, 1).put("gem", 3, 3)
    c.flat(20).scenery("Tree", 3).scenery("Flower", 6).coins(4, 1, 5).put("flag", 14)
    return c.finish()


def lanterns(k):
    c = Course(k, "grotto", h=34, floor=27, seed=12)
    c.flat(16).put("lemur", 3).scenery("Giant mushroom", 6).put("lampfly", 11, 4).coins(8, 1, 3)
    c.step(5).flat(6).put("turnip", 4).step(6).flat(6).put("bloomer", 4).coins(1, 6, 4)
    c.gap(12, True).put("star", 3, 4).put("star", 8, 7).put("lampfly", 5, 9).coins(9, 9, 3)
    c.step(5).flat(9).put("checkpoint", 2).put("turnip", 6).scenery("Glow crystals", 4)
    c.gap(18, True).put("star", 3, 3).put("star", 9, 4).put("star", 15, 3).put("gem", 6, 7).put("gem", 12, 7).put("lampfly", 9, 8)
    c.step(-6).flat(12).put("bloomer", 4).put("bloomer", 8).put("heart", 10).scenery("Little mushrooms", 2)
    c.step(-6).flat(12).put("turnip", 4).put("crate2", 7).put("crate2", 7, 2).put("crate2", 8).put("lampfly", 9, 5).scenery("Glow crystals", 2)
    c.step(8).flat(6).put("checkpoint", 2).put("bloomer", 4)
    c.gap(8, True).put("star", 3, 4).coins(5, 6, 3)
    c.flat(18).scenery("Tall mushroom", 3).coins(4, 1, 5).put("flag", 12)
    return c.finish()


def make():
    k = Kit()
    for i in ("lemur", "bloomer", "turnip", "lampfly", "star", "crate2") + T.SIDE_THINGS:
        k.object(i)
    levels = [T.level(k, "Sunset Gardens", "platformer", 0, gardens(k), "gardens"),
              T.level(k, "The Lantern Grotto", "platformer", 8, lanterns(k), "grotto")]
    return T.finish(k, "Limbo's Long Arms", levels, [
        T.rule("score", [{"act": "life", "n": 1}, {"act": "sound", "n": 5}], n=5000),
    ], dict(T.settings(2, ["#ffdbff", "#db2492"]), save=True, scores=True))
