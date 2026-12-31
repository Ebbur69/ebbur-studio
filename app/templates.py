"""The games you can start from. Graphics come from library.py; sounds, music and levels are made here."""
import colorsys
import copy
import random

import island
import maze
from library import Kit, Course, paint, stamp, mask, data

# ------------------------------------------------------------------ sound
SOUNDS = [
    {"name": "Jump", "wave": "square", "start": 330, "end": 700, "length": 20, "volume": 11, "fade": True, "jump": 5, "wobble": 0},
    {"name": "Coin", "wave": "fm", "inst": "Chime", "tune": "0:4 5:4 12:24", "start": 988, "end": 988, "length": 12, "volume": 12, "fade": True, "jump": 0, "wobble": 0, "ring": 20, "swap": True},
    {"name": "Hurt", "wave": "fm", "inst": "Thud", "tune": "7:5 0:16", "start": 392, "end": 196, "length": 12, "volume": 14, "fade": True, "jump": 0, "wobble": 3, "ring": 14, "hiss": 9},
    {"name": "Defeat", "wave": "fm", "inst": "Boom", "tune": "12:4 0:14", "start": 330, "end": 140, "length": 12, "volume": 13, "fade": True, "jump": 0, "wobble": 0, "ring": 14, "hiss": 9},
    {"name": "Shoot", "wave": "square", "start": 1500, "end": 300, "length": 9, "volume": 9, "fade": True, "jump": 0, "wobble": 0},
    {"name": "Power up", "wave": "fm", "inst": "Glow", "tune": "0:7 4:7 7:7 12:7 16:7 19:20", "start": 523, "end": 523, "length": 12, "volume": 13, "fade": True, "jump": 0, "wobble": 0, "ring": 14},
    {"name": "Door", "wave": "both", "start": 180, "end": 90, "length": 22, "volume": 13, "fade": True, "jump": 0, "wobble": 0},
    {"name": "Select", "wave": "square", "start": 660, "end": 660, "length": 6, "volume": 9, "fade": True, "jump": 7, "wobble": 0},
    {"name": "Explosion", "wave": "fm", "inst": "Boom", "tune": "0:5 -3:34", "start": 120, "end": 60, "length": 12, "volume": 15, "fade": True, "jump": 0, "wobble": 2, "ring": 20, "hiss": 14},
    {"name": "Victory", "wave": "square", "start": 523, "end": 1046, "length": 40, "volume": 12, "fade": False, "jump": 12, "wobble": 0},
    {"name": "Spring", "wave": "fm", "inst": "Coil", "tune": "0:6 9:30", "start": 330, "end": 392, "length": 12, "volume": 14, "fade": True, "jump": 0, "wobble": 1, "ring": 14},
    {"name": "Bumper", "wave": "fm", "inst": "Bumper bell", "tune": "0:3 7:30", "start": 262, "end": 262, "length": 12, "volume": 14, "fade": True, "jump": 0, "wobble": 0, "ring": 14, "swap": True},
    {"name": "Spin charge", "wave": "fm", "inst": "Rev", "tune": "0:26 12:14", "start": 147, "end": 294, "length": 12, "volume": 13, "fade": True, "jump": 0, "wobble": 0, "ring": 14},
    {"name": "Dash", "wave": "fm", "inst": "Rev", "tune": "12:36", "start": 1046, "end": 262, "length": 12, "volume": 13, "fade": True, "jump": 0, "wobble": 0, "ring": 14, "hiss": 10},
    {"name": "Splash", "wave": "fm", "inst": "Thud", "tune": "0:30", "start": 110, "end": 70, "length": 12, "volume": 12, "fade": True, "jump": 0, "wobble": 0, "ring": 14, "hiss": 13},
    {"name": "Skid", "wave": "fm", "inst": "Squeal", "tune": "0:3 1:3 0:3 1:9", "start": 1175, "end": 1175, "length": 12, "volume": 14, "fade": True, "jump": 0, "wobble": 0, "ring": 6},
    {"name": "Coins lost", "wave": "fm", "inst": "Chime", "tune": "24:3 19:3 24:3 17:3 21:3 14:3 17:3 12:18", "start": 494, "end": 494, "length": 12, "volume": 13, "fade": True, "jump": 0, "wobble": 0, "ring": 14, "swap": True},
    {"name": "Star post", "wave": "fm", "inst": "Bumper bell", "tune": "0:8 12:28", "start": 587, "end": 587, "length": 12, "volume": 13, "fade": True, "jump": 0, "wobble": 0, "ring": 14},
    {"name": "Shield", "wave": "fm", "inst": "Glow", "tune": "0:10 7:34", "start": 294, "end": 330, "length": 12, "volume": 13, "fade": True, "jump": 0, "wobble": 0, "ring": 14},
    {"name": "Smash", "wave": "fm", "inst": "Boom", "tune": "5:3 0:16", "start": 196, "end": 98, "length": 12, "volume": 14, "fade": True, "jump": 0, "wobble": 0, "ring": 14, "hiss": 13},
]
NOTE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def track(text):
    """'C5' starts a note, '.' keeps it, '-' stops it."""
    out = []
    for t in text.split():
        out.append(0 if t == "." else 255 if t == "-" else
                   int(t[-1]) * 12 + NOTE[t[0]] + ("#" in t) - ("b" in t[1:]) + 1)
    return (out + [0] * 32)[:32]


def pat(lead, harm, bass, drums):
    d = [{"k": 1, "s": 2, "h": 4, "K": 5, "S": 6, "t": 8, "c": 16, "C": 17}.get(c, 0) for c in (drums * 4)[:32]]
    rows = zip(track(lead), track(harm), track(bass), d)
    return [v for r in rows for v in r]


def octaves(a, b, c, d):
    return " ".join("%s2 . %s3 ." % (n, n) * 1 + " %s2 . %s3 ." % (n, n) for n in (a, b, c, d))


def pump(*notes):
    """A rolling bass: eight steps for each note, jumping an octave."""
    return " ".join("%s2 %s2 %s3 %s2 %s2 %s3 %s2 %s3" % ((n,) * 8) for n in notes)


def arp(*chords):
    """Eight quick steps for each chord of three notes."""
    return " ".join("%s %s %s %s %s %s %s %s" % (a, b, c, b, a, b, c, b) for a, b, c in map(str.split, chords))


def song(name, tempo, inst, vol, patterns, order, loop=True, kit="studio", echo=False):
    return {"name": name, "tempo": tempo, "loop": loop, "inst": inst, "vol": vol, "patterns": patterns, "order": order, "kit": kit, "echo": echo}


BEAT = "k.h.s.h.k.hks.h."
SONGS = [
    song("Green hills", 132, ["Synth lead", "Piano", "Round bass"], [11, 8, 13], [
        pat("E5 . G5 . C6 . . B5 . A5 G5 . E5 . . . F5 . A5 . D6 . . C6 . B5 A5 . G5 . . .",
            "C5 . E5 . G5 . E5 . C5 . E5 . G5 . E5 . D5 . F5 . A5 . F5 . D5 . G5 . B5 . G5 .",
            octaves("C", "A", "F", "G"), BEAT),
        pat("E5 . G5 . C6 . . D6 . E6 D6 . C6 . . . A5 . C6 . B5 . A5 . G5 . . . . . - .",
            "C5 . E5 . G5 . E5 . A4 . C5 . E5 . C5 . F4 . A4 . C5 . A4 . G4 . B4 . D5 . B4 .",
            octaves("C", "A", "F", "G"), BEAT),
        pat("A5 . . G5 . . F5 . G5 . . F5 . . E5 . F5 . . E5 . . D5 . E5 . F5 . G5 . . .",
            "F4 . A4 . C5 . A4 . E4 . G4 . C5 . G4 . D4 . F4 . A4 . F4 . G4 . B4 . D5 . F5 .",
            octaves("F", "C", "D", "G"), "k.h.s.hkk.h.s.ss"),
    ], [0, 1, 0, 1, 2, 2], echo=True),
    song("Quiet journey", 96, ["Bell", "Strings", "Round bass"], [12, 9, 12], [
        pat("A5 . . . E5 . . . C6 . B5 . A5 . . . G5 . . . D5 . . . B5 . A5 . G5 . . .",
            "A4 . . . . . . . C5 . . . . . . . G4 . . . . . . . B4 . . . . . . .",
            "A2 . . . E3 . . . A2 . . . E3 . . . G2 . . . D3 . . . G2 . . . D3 . . .", "k...h...s...h..."),
        pat("F5 . . . A5 . . . C6 . D6 . C6 . . . B5 . . . G#5 . . . E5 . . . . . - .",
            "F4 . . . . . . . A4 . . . . . . . E4 . . . . . . . G#4 . . . . . . .",
            "F2 . . . C3 . . . F2 . . . C3 . . . E2 . . . B2 . . . E2 . . . G#2 . . .", "k...h...s...h.h."),
    ], [0, 0, 1, 1]),
    song("Star chase", 150, ["Brass", "Synth lead", "Slap bass"], [12, 8, 14], [
        pat("D5 . . D5 . . F5 . G5 . . F5 . . D5 . C5 . . C5 . . E5 . G5 . . . . . - .",
            "D4 A4 D5 A4 D4 A4 D5 A4 D4 A4 D5 A4 D4 A4 D5 A4 C4 G4 C5 G4 C4 G4 C5 G4 C4 G4 C5 G4 C4 G4 C5 G4",
            "D2 . D2 D3 . D2 D3 . D2 . D2 D3 . D2 D3 . C2 . C2 C3 . C2 C3 . C2 . C2 C3 . C2 C3 .", "K.h.S.hkK.hkS.hh"),
        pat("Bb5 . . A5 . . G5 . F5 . . G5 . . A5 . A5 . . G5 . . E5 . D5 . . . . . - .",
            "Bb3 F4 Bb4 F4 Bb3 F4 Bb4 F4 F4 C5 F5 C5 F4 C5 F5 C5 A3 E4 A4 E4 A3 E4 A4 E4 D4 A4 D5 A4 D4 A4 D5 A4",
            "Bb1 . Bb1 Bb2 . Bb1 Bb2 . F2 . F2 F3 . F2 F3 . A1 . A1 A2 . A1 A2 . D2 . D2 D3 . D2 D3 .", "K.h.S.hkK.hkSsss"),
    ], [0, 0, 1, 1], echo=True),
    song("Victory", 140, ["Brass", "Brass", "Slap bass"], [13, 9, 13], [
        pat("C5 . C5 C5 F5 . . . A5 . G5 . F5 . A5 . C6 . . . . . . . . . . . - . . .",
            "A4 . A4 A4 C5 . . . F5 . E5 . C5 . F5 . A5 . . . . . . . . . . . - . . .",
            "F2 . F2 F2 F2 . . . D2 . . . C2 . . . F2 . . . . . . . . . . . - . . .", "k.ssk...k...s.ss")],
         [0], False),
    song("Game over", 90, ["Piano", "Strings", "Round bass"], [12, 8, 12], [
        pat("E5 . . . D5 . . . C5 . . . B4 . . . A4 . . . . . . . . . . . - . . .",
            "C5 . . . . . . . A4 . . . G#4 . . . E4 . . . . . . . . . . . - . . .",
            "A2 . . . . . . . F2 . . . E2 . . . A1 . . . . . . . . . . . - . . .", "................................")],
         [0], False),
    song("Night drive", 126, ["Saw lead", "Poly synth", "Synth bass"], [11, 8, 14], [
        pat("A5 . . . . . G5 . A5 . . . C6 . . . B5 . . . . . G5 . D5 . . . E5 . . .",
            arp("A4 C5 E5", "F4 A4 C5", "G4 B4 D5", "E4 G4 B4"), pump("A", "F", "G", "E"), "C.h.s.h.k.hks.h.k.h.s.h.k.hks.hh"),
        pat("E5 . . . . . D5 . E5 . . . G5 . . . F5 . . . E5 . . . D5 . . . . . - .",
            arp("A4 C5 E5", "C5 E5 G5", "F4 A4 C5", "G4 B4 D5"), pump("A", "C", "F", "G"), "k.h.s.h.k.hks.h.k.h.s.h.k.htt.tt"),
        pat("C6 . . B5 . . A5 . . . G5 . A5 . . . D6 . . C6 . . B5 . . . C6 . B5 . G5 .",
            arp("F4 A4 C5", "F4 A4 C5", "G4 B4 D5", "E4 G#4 B4"), pump("F", "F", "G", "E"), "C.h.s.h.k.hks.h.k.h.s.h.k.hks.hh"),
    ], [0, 1, 0, 1, 2, 2, 0, 1], kit="deep", echo=True),
    song("Iron march", 156, ["Synth brass", "Distorted guitar", "Pop bass"], [12, 9, 14], [
        pat("E5 . . E5 . . G5 . . . F#5 . E5 . . . D5 . . D5 . . F#5 . . . E5 . D5 . B4 .",
            "E3 . E3 E3 . E3 . E3 E3 . E3 . G3 . F#3 . D3 . D3 D3 . D3 . D3 D3 . D3 . F#3 . E3 .",
            pump("E", "E", "D", "D"), "C.hks.h.k.hks.h.k.hks.h.k.hks.ss"),
        pat("C5 . . C5 . . E5 . . . D5 . C5 . . . B4 . . . D#5 . . . F#5 . . . . . - .",
            "C3 . C3 C3 . C3 . C3 C3 . C3 . E3 . D3 . B2 . B2 B2 . B2 . B2 B2 . B2 . D#3 . F#3 .",
            pump("C", "C", "B", "B"), "k.hks.h.k.hks.h.k.hks.h.tttttsss"),
    ], [0, 0, 1, 1, 0, 1], echo=True),
    song("Street heat", 104, ["Alto sax", "Clean guitar", "Slap bass"], [13, 8, 14], [
        pat("D5 . . F5 . . G5 . - . A5 . G5 . F5 . D5 . . C5 . . D5 . . . . . - . . .",
            "- . F4 . - . F4 F4 - . A4 . - . A4 . - . F4 . - . F4 F4 - . G4 . - . E4 .",
            "D2 . . D3 . D2 . C3 D2 . . F2 . F#2 G2 . D2 . . D3 . D2 . C3 A1 . C2 . C#2 . C2 .", "k.hhs.hk.kh.s.hhk.hhs.hk.kh.s.ss"),
        pat("A5 . . G5 . . F5 . - . G5 . F5 . D5 . F5 . . D5 . . C5 . . . D5 . - . . .",
            "- . A4 . - . A4 A4 - . D5 . - . C5 . - . Bb4 . - . Bb4 Bb4 - . A4 . - . E4 .",
            "G2 . . G3 . G2 . F3 G2 . . A2 . A2 A#2 . Bb2 . . Bb3 . Bb2 . A2 A2 . G2 . E2 . C#2 .", "k.hhs.hk.kh.s.hhk.hhs.hk.kh.s.tt"),
    ], [0, 0, 1, 0], kit="deep"),
    song("Deep cavern", 92, ["Crystal", "Choir", "Fretless bass"], [11, 9, 13], [
        pat("E5 . . . . . B4 . C5 . . . . . . . F5 . . . . . C5 . B4 . . . . . . .",
            "E4 . . . . . . . . . . . . . . . F4 . . . . . . . D#4 . . . . . . .",
            "E2 . . . . . E2 . . . B2 . . . . . F2 . . . . . F2 . B1 . . . D#2 . . .", "k.......s..k....k.......s.....h."),
        pat("G5 . . . . . F#5 . E5 . . . . . . . D5 . . . C5 . . . B4 . . . . . - .",
            "G4 . . . . . . . . . . . . . . . A4 . . . . . . . F#4 . . . . . . .",
            "E2 . . . . . G2 . . . B2 . . . . . A2 . . . . . C2 . B1 . . . F#2 . . .", "k.......s..k....k.......s...t.t."),
    ], [0, 1], kit="deep", echo=True),
    song("Snow day", 118, ["Glockenspiel", "String section", "Round bass"], [11, 9, 13], [
        pat("G5 . D5 . B4 . D5 . G5 . . . A5 . . . B5 . G5 . E5 . G5 . C6 . . . B5 . A5 .",
            "B4 . . . . . . . D5 . . . . . . . E5 . . . . . . . C5 . . . . . . .",
            octaves("G", "D", "E", "C"), "k.h.s.h.k.h.s.hh"),
        pat("B5 . . A5 . . G5 . D5 . . . E5 . . . C5 . E5 . G5 . A5 . F#5 . . . . . - .",
            "D5 . . . . . . . B4 . . . . . . . C5 . . . . . . . D5 . . . . . . .",
            octaves("G", "E", "C", "D"), "k.h.s.h.k.h.s.hh"),
    ], [0, 0, 1, 0], echo=True),
    song("Home game", 138, ["Trumpet", "Rock organ", "Pop bass"], [12, 8, 14], [
        pat("F5 . F5 F5 . . A5 . C6 . . . A5 . . . Bb5 . Bb5 Bb5 . . A5 . G5 . . . . . - .",
            "A4 . . . . . . . C5 . . . . . . . D5 . . . . . . . C5 . . . . . . .",
            octaves("F", "F", "Bb", "C"), "C.h.s.h.k.k.s.h."),
        pat("A5 . . G5 . . F5 . D5 . . . F5 . . . G5 . . F5 . . E5 . F5 . . . . . - .",
            "A4 . . . . . . . F4 . . . . . . . Bb4 . . . . . . . A4 . . . . . . .",
            octaves("F", "D", "G", "C"), "k.h.s.h.k.k.s.sst.t.s.h.k.k.ssss"),
    ], [0, 1, 0, 1]),
    song("Thinking cap", 108, ["Vibraphone", "Nylon guitar", "Upright bass"], [12, 8, 13], [
        pat("C5 . E5 . . G5 . E5 . . D5 . . . . . D5 . F5 . . A5 . F5 . . E5 . . . . .",
            "- . E4 . - . E4 . - . E4 . - . E4 . - . F4 . - . F4 . - . F4 . - . F4 .",
            "C2 . . . G2 . . . C2 . . . G2 . . . D2 . . . A2 . . . G2 . . . B2 . . .", "k...h.h.s...h.h."),
        pat("E5 . G5 . . C6 . B5 . . A5 . . . . . F5 . A5 . . G5 . D5 . . C5 . . . - .",
            "- . G4 . - . G4 . - . A4 . - . A4 . - . A4 . - . B4 . - . G4 . - . G4 .",
            "C2 . . . E2 . . . A2 . . . E2 . . . F2 . . . G2 . . . C2 . . . G2 . . .", "k...h.h.s...h.hh"),
    ], [0, 0, 1, 1], echo=True),
]


def settings(title_song, colors):
    return {"gravity": 0.25, "maxFall": 6, "jumpCut": 1.5, "coyote": 6, "buffer": 6, "lives": 3, "smooth": True,
            "heroColors": True,
            "titleSong": title_song, "winSong": 3, "overSong": 4, "titleColors": colors,
            "winText": "Congratulations!\nThank you for playing.", "overText": "Better luck next time.",
            "sounds": {"jump": 0, "shoot": 4, "hurt": 2, "hit": 3, "door": 6, "select": 7, "goal": 9,
                       "spin": 12, "dash": 13, "splash": 14, "skid": 15, "lost": 16}}


CODE = """// Your own C code, if you want to. Leave "Use my code" off to ignore this page.
//
// Useful: player.x, player.y, player.vy (1/256 pixel), game.score, game.hp, game.lives, game.keys,
//   buttons() & BUTTON_A, show_message("..."), add_score(100), heal_player(1), hurt_player(1),
//   play_sound(SND_COIN), spawn(OBJ_COIN, x, y), go_to_level(1), win_game()
// Everything in SGDK also works: https://github.com/Stephane-D/SGDK

void on_level_start(u16 level)
{
}

void on_frame(void)         // 60 times per second
{
}

void on_hurt(void)
{
}

void on_pickup(Actor *a)    // a->obj tells which object it was
{
}

void on_collect(u8 obj)     // *purse(obj) = how many the player has now
{
}
"""


def finish(kit, title, levels, rules, sett, boom=True):
    if boom:
        sett["boom"] = kit.sprite("boom")
    return {"version": 1, "title": title, "author": "", "palettes": kit.palettes, "tiles": kit.tiles, "walls": kit.walls, "sprites": kit.sprites,
            "objects": kit.objects, "pictures": kit.pictures, "levels": levels, "rules": rules, "sounds": copy.deepcopy(SOUNDS),
            "songs": copy.deepcopy(SONGS), "settings": sett, "code": CODE, "codeEnabled": False}


def level(kit, name, mode, music, parsed, picture=None, sky="#000000", **k):
    d = {"name": name, "mode": mode, "sky": sky, "music": music, "parallax": "medium", "camera": "follow", "scroll": 1,
         "back": None}
    if picture:
        d["picture"] = kit.picture(picture)
        d["sky"] = data()["pictures"][picture].get("sky") or sky
    d.update(parsed)
    d.update(k)
    return d


def rule(when, do, obj=-1, n=0, level=-1):
    return {"when": when, "obj": obj, "n": n, "level": level, "repeat": False, "do": do}


def say(text):
    return {"act": "message", "text": text}


SIDE_THINGS = ("coin", "gem", "key", "heart", "flag", "spring", "sign", "door", "lift", "elevator", "power", "checkpoint")


# ------------------------------------------------------------------ seen from the side
def platformer():
    k = Kit()
    k.object("fox", shoots=True, needsweapon=True, shot="fireball", shotSpeed=4, rate=.3, range=8, pick=True)
    # two more to choose between: they walk like the rabbit here, each with something of its own
    k.object("pango", name="Pango", speed=2, jump=4.5, health=3, momentum=False, coinshield=False, doublejump=True, pick=True)
    k.object("shark", name="Turbo Shark", speed=2, jump=4.5, health=3, momentum=False, coinshield=False, pick=True)
    for i in ("opossum", "eagle", "wizard", "ghost") + SIDE_THINGS + ("frog", "ant", "gator"):
        k.object(i)

    c = Course(k, "meadow", seed=4)
    c.flat(18).put("fox", 3).put("sign", 6, text="Welcome! Run with the D-pad and jump with A or C. Jump on enemies to defeat "
                                                "them. Find the key to open the door at the end.")
    c.scenery("Tree", 8).coins(13, 1, 4)
    c.step(1).flat(9).put("opossum", 5).step(1).flat(7).coins(1, 4, 3).row("block", 1, 3, 3)
    c.gap(3).flat(14).put("frog", 9).scenery("House", 2).coins(9, 1, 3)
    c.hill(2).flat(8).put("ant", 5).coins(1, 1, 3).hill(-2)
    c.flat(8).put("spring", 3).row("plank", 5, 6, 5).put("power", 7, 7).coins(5, 7, 2)
    c.gap(5, True).island(1, 1, 3).flat(12).put("eagle", 5, 4).scenery("Bush", 2).put("checkpoint", 9).coins(3, 1, 4)
    c.step(2).flat(10).put("opossum", 4).put("frog", 8).scenery("Mushrooms", 6)
    c.gap(8).put("lift", 2, 0).coins(3, 3, 3).flat(12).row("ladder", 4, 5, 1, 5).row("plank", 5, 5, 6).put("key", 9, 6).put("eagle", 7, 7)
    c.scenery("Rock", 1).hill(-3).flat(12).put("ant", 3).put("ant", 8).scenery("Tree", 3).coins(4, 1, 4)
    c.gap(3).flat(16).row("block", 3, 8, 1, 5).put("door", 3, 1).put("heart", 6).scenery("Bush", 8).put("flag", 12)
    one = c.finish()

    c = Course(k, "jungle", h=24, floor=18, seed=9)
    c.flat(14).put("fox", 3).put("power", 6).scenery("Bush", 6).coins(8, 1, 4).step(2).flat(6).put("frog", 3)
    c.gap(4, True).island(1, 2, 2).coins(1, 3, 2).flat(10).put("gator", 5, 5).row("plank", 3, 4, 4).put("gem", 4, 5)
    c.hill(3).flat(9).put("opossum", 6).scenery("Rock", 2).steep(-3).flat(6).put("ant", 3)
    c.gap(9).island(1, 1, 2).island(4, 3, 2).put("gem", 4, 4).island(7, 1, 1).flat(10).put("checkpoint", 1).put("eagle", 6, 5)
    c.step(3).flat(8).put("frog", 4).put("spring", 6).step(6).flat(12).put("key", 9).put("opossum", 5).coins(3, 1, 3)
    c.step(-6).gap(10).put("elevator", 2, 2).put("lift", 6, 1).flat(12).put("ant", 4).put("gator", 8, 5).scenery("Bush", 9)
    c.flat(14).row("block", 3, 10, 1, 7).put("door", 3, 1).put("heart", 6).coins(7, 1, 2).put("flag", 11)
    two = c.finish()

    c = Course(k, "castle", h=22, floor=17, seed=3)
    c.flat(16).put("fox", 3).put("sign", 6, text="The key to the way out is high up in the castle. Climb ladders with up and down.").put("power", 9)
    c.scenery("Pillar", 10).coins(12, 1, 3)
    c.gap(5, True).put("lift", 1, 1).flat(14).put("wizard", 10).scenery("Pillar", 2).row("plank", 3, 4, 4).put("gem", 4, 5)
    c.step(2).flat(8).put("ghost", 6, 4).gap(3, True).flat(8).put("opossum", 5).coins(1, 4, 4)
    c.flat(18).put("checkpoint", 1).row("ladder", 5, 4, 1, 4).row("block", 6, 4, 9).row("ladder", 12, 8, 1, 4).row("block", 3, 8, 9)
    c.put("wizard", 11, 5).put("key", 4, 9).put("ghost", 8, 11).coins(6, 9, 4)
    c.step(-2).gap(6, True).island(2, 2, 2).put("eagle", 3, 5).flat(12).put("wizard", 8).scenery("Pillar", 2)
    c.flat(16).row("block", 3, 10, 1, 7).put("door", 3, 1).put("heart", 6).scenery("Pillar", 8).put("flag", 11)
    three = c.finish()
    return finish(k, "Rabbit Quest", [
        level(k, "Green Meadow", "platformer", 0, one, "meadow"),
        level(k, "Deep Jungle", "platformer", 1, two, "jungle"),
        level(k, "The Old Castle", "platformer", 8, three, "castle"),
    ], [
        rule("touch", [say("You found the fire power! Press B to throw fireballs.")], k.object("power")),
        rule("score", [{"act": "life", "n": 1}, {"act": "sound", "n": 5}], n=5000),
    ], settings(0, ["#ffff24", "#ff4900"]))


def fast():
    """Speed that builds up: long slopes into loops, a high road over a low one, springs, and lights and colours everywhere."""
    k = Kit()
    k.object("pango", super=True, pick=True)
    k.object("shark", pick=True)
    kiki = k.object("kiki")
    for i in ("ring", "gem", "rollbot", "kitebot", "bombot", "popbot", "bigspring", "bigdiag", "bigside", "bigsideleft", "starbumper", "podshield",
              "podstar", "podshoes", "podbox", "beacon", "goalsign", "hoverlift", "hoverswing", "hovercircle", "crumble", "cannon", "life", "sign",
              "clam", "speaker", "snail", "eel", "whale", "penguin", "snowbot", "deckgun", "glob", "podlife", "podring", "tube", "flipper", "fan",
              "crusher", "belt", "seesaw", "elevator", "castle", "squeeze", "furnace", "tempest", "croak", "capsule", "roadbomb",
              "digger", "tinpango", "ram", "potbot", "linkfly", "cook", "lampbat", "battery", "urchin", "icer", "drillworm", "zipper", "podcroak",
              "podcoil", "thrower", "ledge", "gondola", "log", "bullcar", "bullcalf"):
        k.object(i)
    k.object("vent", force=8, range=15)

    # the coast: from the top of the cliffs down through the loops, and over the sea
    c = Course(k, "coast", h=62, floor=15, seed=2, carve="out")
    c.coin, c.without = "ring", ("Crystals", "Window")
    c.flat(16).put("pango", 3).coins(10, 1, 3).scenery("Palm tree", 0).scenery("Pinwheel flower", 7).scenery("Striped bush", 11)
    c.wave(-2).coins(1, 2, 4, 3).flat(8, boost=(4, 5)).scenery("Shell", 0).loop().flat(3).loop(coins=False).flat(4)
    m = c.mark()                                                                            # the top of the jungle, with a green road through it
    c.flat(11).put("rollbot", 8).scenery("Palm tree", 1).gap(5).hang("Waterfall", 1).coins(1, 3, 3, 2).flat(6).put("podring", 3).wave(1)
    c.flat(14).put("ram", 10).scenery("Palm tree", 1).scenery("Striped bush", 6).gap(4).put("log", 1, 0).flat(11).scenery("Pinwheel flower", 1).put("bigdiag", 9)
    c.step(-16).flat(16).scenery("Palm tree", 5).put("beacon", 2).scenery("Striped bush", 10)
    with c.tunnel(m, 13, 8, -12):
        c.flat(13).put("podlife", 2).scenery("Shell", 7).flat(16).put("snail", 12).loop(coins=False).flat(18, boost=(12, 13)).scenery("Shell", 3).loop(coins=False).flat(8).coins(1, 1, 3)
    with c.road((m[0] + 61, m[1] - 4), 4):                                                  # treetops, reached from the jump
        c.flat(12).scenery("Palm tree", 1).coins(6, 1, 4).gap(5).flat(9).put("podshield", 5).scenery("Striped bush", 1).put("kitebot", 6, 4)
    c.wave(-1).flat(8, boost=(4, 5)).loop().flat(7).scenery("Pinwheel flower", 1).put("bigspring", 6).pipe(8)
    n = c.mark()                                                                            # cliffs in the sea, and a cave behind them
    c.flat(12).put("potbot", 9).scenery("Palm tree", 0).scenery("Shell", 7).put("beacon", 4)
    a = c.mark()
    c.gap(4).put("log", 1, 0).flat(5).put("urchin", 2).gap(4).put("log", 1, 0).flat(4).coins(0, 3, 3).gap(4).flat(5).gap(4).put("log", 1, 0)
    c.pool(a, -3)
    c.flat(9).put("linkfly", 5, 4).scenery("Pinwheel flower", 0).pipe(-9).flat(12, boost=(4, 5)).scenery("Shell", 1).put("podcoil", 10)
    o = c.mark()                                                                            # the last wood: over the holes or under them
    c.wave(1).flat(12).put("cook", 8).scenery("Palm tree", 1).gap(5).coins(1, 3, 3, 2).flat(15).scenery("Pinwheel flower", 1).put("zipper", 9).scenery("Striped bush", 4)
    c.gap(4).put("log", 1, 0).wave(1).flat(13).put("clam", 10).scenery("Palm tree", 2).scenery("Shell", 7).put("podcroak", 5)
    c.step(-17).flat(13).put("beacon", 7).scenery("Striped bush", 2)
    with c.tunnel(o, 11, 8, -14):
        c.flat(14).put("podshoes", 2).coins(6, 1, 4).scenery("Shell", 9).flat(20, boost=(14, 15)).put("battery", 8).loop(coins=False).flat(14).put("lampbat", 13, 5).flat(21).coins(4, 1, 4).scenery("Shell", 12)
    with c.over(o):
        c.island(22, 9, 7, 3).put("podstar", 25, 10).island(33, 11, 9, 3).coins(35, 12, 3).scenery("Striped bush", 38).put("hovercircle", 47, 7)
    c.wave(-1).flat(8, boost=(4, 5)).scenery("Shell", 0).loop(coins=False).flat(9).put("beacon", 3).scenery("Palm tree", 4)
    c.flat(36).put("castle", 18).put("capsule", 31).scenery("Palm tree", 1).scenery("Shell", 7).scenery("Pinwheel flower", 24)
    one = c.finish()

    # the harbour at night: metal, glass and a thousand lamps
    c = Course(k, "neon", h=76, floor=13, seed=7, carve="out")
    c.coin, c.without = "ring", ("Gear",)
    c.flat(16).put("pango", 3).coins(12, 1, 3).scenery("Star sign", 0).scenery("Lamp", 6).scenery("Bubble tank", 8)
    c.steep(-11).coins(2, 2, 3, 3).flat(10, boost=(4, 5)).scenery("Lamp", 6).loop().flat(4).scenery("Lamp", 1)
    m = c.mark()                                                                            # over the roofs, or down between the houses
    c.flat(13).put("rollbot", 9).scenery("Star sign", 1).gap(5).flat(9).scenery("Lamp", 3).put("bigspring", 7).step(4).flat(12).put("vent", 9).scenery("Bubble tank", 1).coins(5, 1, 3)
    c.gap(5).put("crumble", 1, 0).put("crumble", 3, 0).flat(14).put("bullcalf", 9).scenery("Star sign", 0).scenery("Lamp", 6)
    c.step(-18).flat(15).put("beacon", 3).scenery("Bubble tank", 6)
    with c.tunnel(m, 14, 9, -16):
        c.flat(16).put("podlife", 2).scenery("Lamp", 7).coins(9, 1, 3).flat(15).put("starbumper", 4, 4).put("starbumper", 10, 5).loop(coins=False).flat(3).loop(coins=False).flat(20).put("battery", 9).scenery("Lamp", 3)
    with c.tunnel(m, 28, 10, 6):                                                            # the deepest street, by a hole in the one above
        c.flat(12).put("podring", 2).put("podshield", 5).scenery("Lamp", 8).flat(26, boost=(18, 19)).coins(6, 1, 4).put("urchin", 13).loop(coins=False).flat(22).put("speaker", 10).scenery("Bubble tank", 2)
    with c.road((m[0] + 63, m[1] - 8), 3):
        c.flat(10).scenery("Star sign", 1).coins(5, 1, 3).gap(5).flat(9).put("podshoes", 5).scenery("Lamp", 2).gap(5).flat(8).put("kitebot", 5, 4).scenery("Lamp", 3)
    c.step(-14).flat(10, boost=(6, 7)).scenery("Lamp", 1).loop().flat(8).put("cook", 5)
    c.flat(8).scenery("Bubble tank", 1).put("bigspring", 7).pipe(8).flat(12).put("bombot", 9).scenery("Star sign", 0).put("beacon", 7)
    n = c.mark()                                                                            # the bumper hall and the way beneath it
    c.gap(9).put("crumble", 1, 0).put("crumble", 4, 0).put("crumble", 7, 0).coins(1, 2, 3, 3).flat(12).put("starbumper", 4, 5).put("starbumper", 8, 7).scenery("Lamp", 2)
    c.gap(5).flat(18).put("starbumper", 5, 5).put("starbumper", 12, 6).put("speaker", 9).scenery("Lamp", 15).coins(7, 1, 3, 2).step(4).flat(10).scenery("Star sign", 1).put("bigdiag", 8)
    c.step(-19).flat(14).scenery("Bubble tank", 3).put("beacon", 8)
    with c.tunnel(n, 15, 8, -12):
        c.flat(18).put("podstar", 2).scenery("Lamp", 6).coins(9, 1, 3).flat(14, boost=(8, 9)).loop(coins=False).flat(24).put("battery", 9).scenery("Bubble tank", 13)
    with c.road((n[0] + 60, n[1] - 9), 3):
        c.flat(11).scenery("Star sign", 1).coins(5, 1, 3).gap(5).flat(8).scenery("Lamp", 2).put("podring", 5)
    c.wave(-1).flat(9, boost=(5, 6)).loop(coins=False).flat(8).scenery("Lamp", 2).put("beacon", 5)
    c.flat(36).put("squeeze", 18, 1).put("capsule", 31).scenery("Lamp", 1).scenery("Bubble tank", 4)
    two = c.finish()

    # caverns that glow: in under a roof at once, rooms on three floors and water through them all
    c = Course(k, "grotto", h=80, floor=18, seed=3, carve="in")
    c.coin, c.without = "ring", ("Fern print", "Glow crystals", "Window")
    c.flat(18).put("pango", 3).coins(12, 1, 3).scenery("Giant mushroom", 5).scenery("Glow lamp", 15)
    c.wave(-1).flat(14).put("snail", 9).scenery("Little mushrooms", 2).put("lampbat", 12, 6)
    m = c.mark()                                                                            # floor on floor, and holes between them
    c.flat(11).scenery("Tall mushroom", 1).put("podring", 7).gap(5).put("ledge", 1, 0).flat(15).put("clam", 11).scenery("Glow lamp", 2).scenery("Little mushrooms", 6)
    c.gap(5).flat(12).put("bigdiag", 10).scenery("Giant mushroom", 2).step(-15).flat(12).put("beacon", 4).scenery("Little mushrooms", 7)
    with c.tunnel(m, 15, 9, -14):
        c.flat(15).put("podlife", 2).scenery("Little mushrooms", 6).coins(9, 1, 3).flat(16, boost=(10, 11)).loop(coins=False).flat(4).gap(5).flat(14).put("drillworm", 7).scenery("Glow lamp", 3)
    with c.tunnel(m, 30, 12, -4):                                                           # the bottom
        c.flat(14).put("podshield", 3).scenery("Tall mushroom", 7).flat(22, boost=(16, 17)).put("drillworm", 8).coins(11, 1, 4).loop(coins=False).flat(4).loop(coins=False).flat(9).scenery("Glow lamp", 2)
    with c.road((m[0] + 56, m[1] - 5), 3):
        c.flat(10).scenery("Tall mushroom", 2).coins(5, 1, 3).gap(5).flat(9).put("podshoes", 5).put("kitebot", 7, 4)
    c.step(-15).flat(9, boost=(5, 6)).scenery("Little mushrooms", 1).loop().flat(8).scenery("Glow lamp", 2)
    a = c.mark()                                                                            # a cold lake with stones and logs
    c.gap(5).put("log", 1, 0).flat(5).put("snail", 2).gap(5).put("log", 1, 0).flat(6).put("podstar", 3).gap(9).put("gondola", 3, 1).coins(3, 4, 3)
    c.pool(a, -3)
    c.flat(12).put("beacon", 3).scenery("Giant mushroom", 5).put("bigspring", 11).pipe(9)
    n = c.mark()
    c.flat(16).put("cook", 11).scenery("Glow lamp", 1).scenery("Tall mushroom", 5).gap(5).flat(14).put("popbot", 9).scenery("Little mushrooms", 2)
    c.gap(6).put("ledge", 2, 0).flat(12).put("urchin", 7).scenery("Glow lamp", 2).step(-14).flat(14).scenery("Giant mushroom", 3).put("beacon", 9)
    with c.tunnel(n, 14, 9, 2):
        c.flat(13).put("podbox", 2).scenery("Little mushrooms", 6).flat(15, boost=(9, 10)).loop(coins=False).flat(15).put("battery", 8).coins(3, 1, 3)
    c.wave(-1).flat(8, boost=(4, 5)).loop(coins=False).flat(8).put("beacon", 4)
    c.flat(36).put("digger", 18).put("capsule", 31).scenery("Glow lamp", 5).scenery("Little mushrooms", 24)
    cave = c.finish()

    # the copper works: a high gantry, a middle road and hot oil at the bottom
    c = Course(k, "works", h=74, floor=18, seed=11, carve="in")
    c.coin = "ring"
    c.flat(16).put("pango", 3).coins(10, 1, 3).scenery("Oil derrick", 0).scenery("Valve", 7).scenery("Oil drums", 11)
    c.wave(-1).flat(12).put("snail", 9).scenery("Flare stack", 1).scenery("Warning lamp", 6).wave(-1).flat(8, boost=(4, 5)).loop().flat(5)
    m = c.mark()                                                                            # the machine hall over the pipe cellar
    c.flat(12).put("podring", 3).scenery("Oil drums", 7).gap(5).put("crumble", 1, 0).put("crumble", 3, 0).flat(18).put("belt", 6, 0).put("belt", 9, 0).put("ram", 14).scenery("Valve", 1)
    c.gap(5).flat(13).scenery("Oil derrick", 2).put("bigdiag", 11).step(-15).flat(13).put("beacon", 3).scenery("Oil drums", 7)
    with c.tunnel(m, 15, 10, -14):
        c.flat(14).put("podlife", 2).scenery("Valve", 7).flat(26, boost=(20, 21)).put("crusher", 6, 9).put("crusher", 14, 9).coins(9, 1, 3).loop(coins=False).flat(17).put("battery", 8).scenery("Warning lamp", 3)
    with c.road((m[0] + 58, m[1] - 5), 3):
        c.flat(11).coins(4, 1, 4).scenery("Warning lamp", 1).gap(6).put("hoverlift", 2, 0).flat(10).put("podshield", 6).put("kitebot", 8, 4)
    a = c.mark()                                                                            # on pillars over the oil
    c.gap(11).put("gondola", 4, 1).put("eel", 1, -4).coins(4, 4, 3).flat(5).put("urchin", 2).gap(4).flat(4).gap(7).put("ledge", 2, 0).put("eel", 4, -4)
    c.flat(8).put("cook", 5).scenery("Oil drums", 1).gap(9).put("crumble", 1, 0).put("crumble", 4, 0).put("crumble", 7, 0).put("eel", 4, -4)
    c.pool(a, -3, "hot", "hottop")
    c.flat(13).put("beacon", 4).scenery("Oil derrick", 6).put("fan", 12).pipe(9)
    c.flat(38).put("bullcar", 25).scenery("Flare stack", 2).scenery("Oil drums", 33)              # halfway: the bull car blocks the road
    n = c.mark()                                                                            # the high gantry, and two floors below it
    c.flat(14).put("snail", 10).scenery("Flare stack", 3).scenery("Oil drums", 6).gap(5).flat(16).put("thrower", 11).scenery("Valve", 2).coins(6, 1, 3)
    c.gap(6).put("ledge", 2, 0).flat(13).put("podshoes", 4).put("bigdiag", 11).scenery("Warning lamp", 1).step(-15).flat(11).put("beacon", 3).scenery("Oil drums", 6)
    with c.tunnel(n, 15, 9, 2):
        c.flat(16, boost=(10, 11)).put("podstar", 2).scenery("Valve", 5).loop(coins=False).flat(3).loop(coins=False).flat(14).put("zipper", 12).scenery("Oil drums", 2)
    with c.tunnel(n, 29, 11, 6):
        c.flat(13).put("podring", 2).put("podlife", 5).scenery("Valve", 8).flat(24, boost=(18, 19)).put("crusher", 8, 10).coins(3, 1, 4).loop(coins=False).flat(15).scenery("Warning lamp", 2)
    c.step(-14).flat(10, boost=(5, 6)).loop(coins=False).flat(10).put("beacon", 3).scenery("Oil derrick", 5)
    c.flat(36).put("furnace", 18).put("capsule", 31).scenery("Valve", 1).scenery("Oil drums", 5).scenery("Warning lamp", 23)
    three = c.finish()

    # high above the sea of clouds, from ship to ship: whoever falls falls all the way
    c = Course(k, "sky", h=46, floor=24, seed=5)
    c.coin = "ring"
    c.thick = 5
    c.flat(18).put("pango", 3).coins(10, 1, 3).scenery("Pennant", 0).scenery("Wind sock", 7).scenery("Cargo", 14)
    c.gap(5).coins(1, 3, 2, 2).flat(20).put("deckgun", 15).scenery("Railing", 1).scenery("Propeller", 6).put("podring", 4)
    c.gap(9).put("hoverlift", 4, 1).coins(3, 5, 3).flat(16).put("whale", 11, 5).scenery("Pennant", 1).scenery("Cargo", 6)
    c.wave(2).coins(1, 3, 4, 3).flat(12, boost=(8, 9)).put("beacon", 2).scenery("Wind sock", 4).loop().flat(8).scenery("Railing", 2)
    c.gap(12).put("cannon", -2).coins(4, 7, 3, 2)
    c.flat(16).put("deckgun", 12).scenery("Propeller", 1).put("podshield", 8)
    c.gap(11).put("crumble", 1, 0).put("crumble", 4, 0).put("crumble", 7, 0).put("crumble", 9, 0).coins(1, 2, 3, 3)
    c.flat(14).put("beacon", 3).scenery("Pennant", 6).put("whale", 13, 5)
    c.wave(-2).coins(1, 2, 4, 3).flat(10, boost=(6, 7)).scenery("Cargo", 1).ramp().gap(6).coins(0, 5, 4)
    c.flat(20).scenery("Propeller", 2).scenery("Railing", 9).put("deckgun", 16).put("popbot", 8)
    c.gap(6).coins(1, 3, 3, 2).flat(9).put("beacon", 4).scenery("Wind sock", 6)
    m = c.mark()                                                                                          # the big ship: the hold, the deck and what hangs above
    c.wave(-3).coins(3, 3, 4, 3).flat(34).put("bullcalf", 9).put("cook", 24).put("podbox", 16).scenery("Cargo", 3).scenery("Cargo", 13).scenery("Cargo", 28)
    c.put("lampbat", 19, 5).put("vent", 30).wave(3)
    with c.road(m, 3):
        c.gap(9).put("bigdiag", -2).coins(2, 5, 3, 2).flat(18).put("deckgun", 13).scenery("Propeller", 2).scenery("Railing", 8)
        c.gap(5).flat(18).put("battery", 10).scenery("Pennant", 1).scenery("Railing", 6).put("bigspring", 15)
    with c.over(m):
        c.island(28, 5, 4, 2).island(35, 8, 4, 2).island(42, 11, 8, 2).put("podlife", 47, 12).coins(29, 6, 2).coins(36, 9, 2).put("linkfly", 44, 15)
        c.island(54, 8, 5, 2).coins(55, 9, 3)
    c.cave(m, 9, 24)
    c.thick = 5
    c.flat(12).scenery("Wind sock", 1).put("icer", 9, 4)
    c.gap(13).put("hovercircle", 6, 0).coins(4, 4, 3, 2).flat(12).put("podstar", 6).scenery("Wind sock", 1).scenery("Cargo", 8)
    c.gap(10).put("hoverlift", 2, 0).put("hoverlift", 7, 1).coins(1, 4, 4, 2)
    c.flat(14).put("whale", 9, 4).scenery("Pennant", 1).wave(1).flat(9, boost=(4, 5)).loop(coins=False).flat(8).scenery("Railing", 2)
    c.gap(5).flat(10).put("beacon", 4).scenery("Wind sock", 6)
    c.flat(34).put("tempest", 17, 4).put("capsule", 29).scenery("Propeller", 2).scenery("Cargo", 10).scenery("Pennant", 23)
    four = c.finish()

    # the peaks: from the top all the way down, over the snow or through the ice, floor after floor, and the baron at the end
    c = Course(k, "frost", h=71, floor=13, seed=9, carve="in")
    c.coin, c.without = "ring", ("Window",)
    c.flat(17).put("pango", 3).coins(10, 1, 3).scenery("Snowy pine", 0).scenery("Lantern", 7).scenery("Snow pile", 11)
    c.wave(-2).coins(2, 2, 5, 3).flat(8, boost=(4, 5)).loop().flat(4).scenery("Globe posts", 1)
    m = c.mark()                                                                            # the first deck, and the tunnel in it
    c.flat(11).put("penguin", 8).scenery("Snowy pine", 1).gap(5).put("crumble", 1, 0).put("crumble", 3, 0)
    c.flat(16).put("snowbot", 11).scenery("Ice spikes", 2).put("podring", 7).wave(1).coins(1, 2, 3, 3).flat(9).scenery("Snowy pine", 1).put("bigdiag", 7)
    c.step(-17).flat(18).scenery("Lantern", 6).scenery("Ice stalks", 11).put("beacon", 3)
    with c.tunnel(m, 14, 9, -13):                                                           # it has a dead end to the left, and a hole further down
        c.flat(12).put("podring", 2).scenery("Ice stalks", 6).flat(20).scenery("Globe posts", 4).gap(5).flat(17).put("urchin", 9).scenery("Ice spikes", 2).flat(8, boost=(3, 4))
    with c.tunnel(m, 31, 12, -39):                                                          # down there: loops one after the other
        c.flat(14).put("podlife", 2).scenery("Ice stalks", 6).loop(coins=False).flat(34, boost=(26, 27)).scenery("Globe posts", 4).loop(coins=False).flat(9).loop(coins=False).flat(14).put("penguin", 11)
    with c.road((m[0] + 51, m[1] - 4), 4):                                                  # the high road, reached from the jump
        c.flat(13).scenery("Snowy pine", 1).coins(6, 1, 4).wave(-1).flat(6).put("podlife", 3)
    n = c.mark()                                                                            # the second deck: a valley with ice below
    c.wave(-1).flat(8, boost=(3, 4)).loop(coins=False).flat(3).loop().flat(6).scenery("Globe posts", 2)
    c.gap(5).put("hoverlift", 2, 0).flat(15).put("penguin", 11).scenery("Snowy pine", 2).scenery("Snow pile", 7).put("bigspring", 13)
    c.step(-14).flat(12).put("beacon", 8).scenery("Lantern", 3)
    with c.tunnel(n, 17, 9, 1):
        c.flat(8).flat(29, boost=(1, 2)).scenery("Globe posts", 8).put("urchin", 17).coins(20, 1, 3).scenery("Ice stalks", 26).flat(9).put("podbox", 2).flat(16).put("snowbot", 8).scenery("Ice spikes", 2).scenery("Snow pile", 11)
    with c.road((n[0] + 60, n[1] - 5), 4):                                                    # snowy blocks in the air
        c.flat(11).scenery("Snowy pine", 1).coins(5, 1, 3).put("icer", 8, 4).gap(5).flat(9).scenery("Globe posts", 2).put("podstar", 6)
        c.gap(5).put("hoverlift", 2, 0).flat(12).scenery("Ice spikes", 3).coins(7, 1, 4)
    o = c.mark()                                                                            # the holes: over them on stones, or up on the rails
    c.gap(5).put("crumble", 1, 0).put("crumble", 3, 0).flat(7).scenery("Ice spikes", 1).put("urchin", 4).gap(6).put("hoverlift", 3, 0).flat(9).put("cook", 6).scenery("Globe posts", 1)
    c.wave(2).flat(14).put("seesaw", 9).scenery("Snowy pine", 1).put("podshoes", 5)
    n = c.mark()                                                                            # the last deck, with the longest tunnel
    c.flat(9).gap(5).flat(16).put("snowbot", 9).scenery("Ice spikes", 3).scenery("Lantern", 12).wave(-1).coins(1, 2, 3, 2)
    c.flat(12).put("penguin", 8).scenery("Snowy pine", 1).put("bigdiag", 10).step(-11)
    c.flat(20, boost=(12, 13)).scenery("Snow pile", 3).scenery("Globe posts", 8).loop(coins=False).flat(8).put("beacon", 3).scenery("Snowy pine", 4)
    with c.tunnel(o, 17, 12):                                                               # the cellar under the holes, and the way up from it
        c.flat(12).put("podshield", 8).scenery("Snow pile", 2).loop(coins=False).flat(17).put("penguin", 15).scenery("Ice spikes", 3).coins(8, 1, 3).wave(3)
    with c.tunnel(n, 14, 8, 6):
        c.flat(10).put("podshield", 2).coins(4, 1, 4).flat(14, boost=(6, 7)).scenery("Ice spikes", 1).coins(8, 1, 3).flat(26).put("ram", 14).scenery("Snow pile", 5)
    c.flat(38).put("tinpango", 19).coins(3, 1, 5, 2).put("capsule", 33).scenery("Snowy pine", 0).scenery("Ice spikes", 22)
    five = c.finish()

    # the baron's own engine, up in the clouds: short, hot, and he is at the end of it
    c = Course(k, "works", h=44, floor=16, seed=21)
    c.coin = "ring"
    c.flat(18).put("pango", 3).coins(9, 1, 5).put("podshield", 7).scenery("Valve", 1).scenery("Warning lamp", 14)
    a = c.mark()
    c.gap(5).flat(6).put("battery", 3).gap(6).put("ledge", 1, 0).flat(6).put("podring", 3).gap(8).put("gondola", 3, 1).flat(5)
    c.pool(a, -3, "hot", "hottop")
    m = c.mark()
    c.wave(-1).flat(26).put("crusher", 6, 9).put("ram", 14).put("crusher", 20, 9).coins(8, 1, 3).wave(-1)
    with c.over(m):
        c.island(5, 7, 36, 3)
    c.cave(m, 5, 4)
    c.flat(14).put("beacon", 4).put("podstar", 9).scenery("Oil derrick", 7)
    c.flat(40).put("croak", 20).coins(3, 1, 5, 2).put("capsule", 35).scenery("Warning lamp", 1).scenery("Oil drums", 25)
    six = c.finish()

    # a road of rings, seen from behind
    road, lefts = drive(k.theme("road"), 12, 520, 8, 6)
    h = road["h"]
    things = [k.thing("roller", lefts[-5] + 3, h - 5), k.thing("roadfinish", lefts[10] - 2, 10), k.thing("roadfinish", lefts[10] + 9, 10)]
    lane = (1, 3, 6, 4, 2, 5, 1, 6, 3)
    for n in range(17):                                      # rows of rings in one lane, and bombs in the others
        y = h - 40 - n * 26
        for i in range(3):
            things.append(k.thing("ring", lefts[y - i * 4] + lane[n % 9], y - i * 4))
        if n > 1:
            things.append(k.thing("roadbomb", lefts[y - 4] + (lane[n % 9] + 3) % 8, y - 4))
            if n % 3 == 0:
                things.append(k.thing("roadbomb", lefts[y - 14] + lane[(n + 1) % 9], y - 14))
        if n % 2:
            things.append(k.thing("roadpalm", lefts[y] + (-3 if n % 4 == 1 else 10), y))
    road["things"] = things

    sett = settings(0, ["#ffdb24", "#ff2492"])
    sett.update(font="racer", continues=3)
    sett.update(coinLives=True, chain=True, endBonus=True, coinName="RINGS", twoPlayers=True, follow=True, partner=kiki)
    heights, temple, night = two_roads(k)
    return finish(k, "Pango Dash", [
        level(k, "Palm Coast", "platformer", 0, one, "coast"),
        level(k, "Neon Harbour", "platformer", 6, two, "neon"),
        level(k, "Ring Road", "race", 5, road, "coast", need=25, parallax="fixed", camera="3d", road="beach", hills="small", bonus=True),
        heights,
        level(k, "Glow Caverns", "platformer", 8, cave, "grotto"),
        temple,
        level(k, "Copper Works", "platformer", 7, three, "works"),
        night,
        level(k, "Airship Decks", "platformer", 2, four, "sky"),
        level(k, "Frost Peaks", "platformer", 9, five, "frost"),
        level(k, "Croak's Engine", "platformer", 1, six, "sky"),
    ], [], sett)


def two_roads(k):
    """Two roads through every level: a fast one high up with more to collect, a slower one below with more trouble.
    Whoever falls from the high road lands on the low one, and they meet again at every checkpoint."""
    for i in ("bubbles", "spear", "fallspike", "button", "buttondoor", "bar", "waitlift", "warmech"):
        k.object(i)

    # hills: speed on top, tunnels through the hill below
    c = Course(k, "hills", h=34, floor=13, seed=11)
    c.coin = "ring"
    c.flat(18).put("pango", 3).put("sign", 7, text="Every level has two roads. The high one is fast and has more to collect. "
                                                 "Fall down and you go on along the low one.").coins(11, 1, 4)
    c.scenery("Tree", 0).scenery("Flower", 9).scenery("Bush", 14)
    c.wave(-2).coins(1, 2, 7, 2).flat(8, boost=(5, 6)).scenery("Bush", 0).loop().flat(5).scenery("Flower", 1).loop().flat(10).scenery("Tree", 2)
    c.scenery("Rock", 8)
    m = c.mark()
    c.wave(-3).flat(26).put("rollbot", 6).put("bigspring", 23).put("podring", 12).put("popbot", 17)       # the tunnel
    c.scenery("Flower", 3).scenery("Bush", 13)
    c.dip(1).flat(12).put("ram", 5).scenery("Rock", 8).wave(1).flat(12).put("rollbot", 5).scenery("Flower", 8).wave(2)
    with c.road(m, 3):                                                                                              # over it
        c.gap(13).put("bigdiag", -2).coins(2, 5, 5, 2).flat(18).scenery("Bush", 2).scenery("Tree", 8).put("podbox", 5).coins(9, 1, 4).put("rollbot", 15)
        c.gap(5).coins(0, 3, 3, 2).flat(12).scenery("Flower", 8).put("podshoes", 3)
        c.wave(1).flat(12).scenery("Tree", 4).gap(5).put("hovercircle", 2, 1)
        c.flat(8).put("kitebot", 4, 5).put("podshield", 3).scenery("Bush", 5)
    c.cave(m, 12, 8)
    c.flat(14).put("beacon", 4).scenery("Tree", 6).scenery("Flower", 12)
    m = c.mark()
    c.wave(-2).flat(20).put("rollbot", 14).put("gem", 8).scenery("Bush", 3).scenery("Tree", 11).scenery("Flower", 17)     # the valley
    c.wave(2)
    with c.over(m):
        c.island(3, 0, 5, 2).put("hoverswing", 12, -1).coins(9, 3, 3, 2).island(17, 0, 7, 2).put("gem", 20)
        c.put("crumble", 26, 0).put("crumble", 30, 0).put("hovercircle", 36, -1).coins(34, 3, 3, 2).island(41, 0, 8, 2).put("podstar", 44)
    c.flat(14).put("seesaw", 7).island(10, 8, 12, 2).coins(12, 9, 4, 2).scenery("Bush", 1).dip(2).flat(8, boost=(3, 4)).loop()
    c.wave(-1).flat(24).coins(3, 1, 5).scenery("Tree", 7).scenery("Flower", 14).scenery("Bush", 19).put("goalsign", 17)
    one = c.finish()

    # temple: dry above, flooded halls below
    c = Course(k, "ruins", h=29, floor=13, seed=12)
    c.coin = "ring"
    c.flat(18).put("pango", 3).put("sign", 7, text="Under water you must breathe. Find the air bubbles, or stay dry on the high road.").coins(10, 1, 4)
    c.scenery("Column", 0).scenery("Broken column", 9).scenery("Column", 15)
    c.wave(1).coins(1, 4, 3, 2).flat(10).put("rollbot", 6).scenery("Statue", 1).flat(9).put("beacon", 4).scenery("Broken column", 6)
    m = c.mark()
    c.wave(-3).flat(18).put("bubbles", 4).put("spear", 14).coins(6, 1, 4).scenery("Statue", 9).scenery("Seaweed", 1).scenery("Column", 16)
    c.dip(1).flat(16).put("bubbles", 5).put("popbot", 11).scenery("Seaweed", 8).scenery("Column", 14)
    c.flat(16).put("bubbles", 7).put("rollbot", 12).put("gem", 3).scenery("Seaweed", 1).scenery("Statue", 9).wave(3).pool(m, -5)
    with c.road(m, 3):
        c.gap(12).put("hoverswing", 5, 1).coins(3, 4, 4, 2).flat(16).coins(3, 1, 4, 2).scenery("Column", 1).scenery("Bush", 5).scenery("Column", 13)
        c.gap(6).put("waitlift", 1, 0).flat(12).put("crusher", 6, 7).island(5, 9, 4, 2).put("podbox", 10).scenery("Broken column", 1)
        c.gap(7).put("crumble", 1, 0).put("crumble", 4, 0).coins(1, 3, 3, 2).flat(16).put("podshield", 3).put("kitebot", 9, 6).coins(6, 1, 4).scenery("Statue", 5)
        c.scenery("Column", 13)
    c.cave(m, 12, 11)
    c.flat(10).put("beacon", 3).scenery("Bush", 6)
    hall = c.mark()
    c.flat(19).island(6, 9, 12, 2).put("button", 4).put("fallspike", 9, 7).put("buttondoor", 16)
    c.row("block", 16, 7, 1, 5).coins(6, 1, 3).scenery("Column", 1).cave(hall, 6, 1)
    c.wave(-2).flat(9, boost=(4, 5)).loop().flat(4).scenery("Broken column", 1)
    m = c.mark()
    c.wave(-2).flat(28).put("bubbles", 6).put("spear", 18).put("rollbot", 12).coins(20, 1, 4).scenery("Seaweed", 2).scenery("Statue", 15)
    c.wave(2).pool(m, -4)
    with c.road(m, 2):
        c.gap(10).put("hoverswing", 4, 1).coins(2, 4, 3, 2).flat(10).coins(2, 1, 3, 2).scenery("Bush", 4).gap(7).put("crumble", 1, 0).put("crumble", 4, 0)
        c.flat(8).put("gem", 4).scenery("Column", 1).gap(8).put("hovercircle", 4, 0).flat(6).coins(1, 1, 3)
    c.cave(m, 10, 11)
    c.flat(26).coins(3, 1, 5).put("goalsign", 18).scenery("Column", 1).scenery("Statue", 9).scenery("Column", 14).scenery("Bush", 21)
    two = c.finish()

    # foundry: machines above, melted metal below, and somebody waiting at the end
    c = Course(k, "foundry", h=30, floor=15, seed=13)
    c.coin = "ring"
    c.flat(18).put("pango", 3).put("sign", 7, text="Jump into the cannon and press jump to fire it. Mind the hot metal.").coins(10, 1, 4)
    c.scenery("Tank", 0).scenery("Lamp", 9).scenery("Tank", 14)
    c.flat(8, boost=(4, 5)).scenery("Barrels", 1).loop().flat(12).put("bombot", 8).scenery("Pipes", 1)
    m = c.mark()
    c.wave(-3).flat(34).put("belt", 6).put("belt", 8).put("rollbot", 14).put("spear", 25).put("podring", 18).scenery("Tank", 2).scenery("Barrels", 11)      # the hall
    c.scenery("Pipes", 15).scenery("Lamp", 22).scenery("Tank", 28).row("spikes", 21, 1, 2)
    c.gap(4).coins(0, 3, 2, 2).flat(8).put("bigspring", 6).scenery("Barrels", 1).gap(4).coins(0, 3, 2, 2).flat(8).put("bombot", 5).scenery("Lamp", 1)
    c.pool((c.x - 24, c.floor), -3, "hot", "hottop").wave(3)
    with c.road(m, 3):
        c.put("cannon", -3).gap(12).coins(2, 6, 5, 2).flat(20).put("podbox", 4).coins(7, 1, 4, 2).put("rollbot", 15).scenery("Lamp", 2).scenery("Tank", 9)
        c.gap(5).coins(0, 3, 3, 2).flat(14).put("crusher", 6, 7).island(5, 9, 4, 2).put("podshoes", 11).scenery("Pipes", 2)
        c.gap(5).put("waitlift", 1, 0).flat(20).put("rollbot", 6).coins(9, 1, 4, 2).scenery("Tank", 1).scenery("Lamp", 12).scenery("Barrels", 16)
    c.cave(m, 12, 11)
    c.flat(10).put("beacon", 3).scenery("Barrels", 6)
    m = c.mark()
    c.wave(-2).flat(26).put("tube", 4).put("rollbot", 11).put("bombot", 20).coins(13, 1, 4, 2).scenery("Tank", 7).scenery("Pipes", 14).scenery("Lamp", 23)
    c.wave(2)
    with c.road(m, 2):
        c.gap(9).coins(2, 4, 3, 2).flat(9).coins(2, 1, 3, 2).gap(5).flat(18).put("podshield", 6).coins(8, 1, 4).scenery("Tank", 13)
    c.things.append(k.thing("tube", m[0] + 26, m[1] + 4))
    c.things.append(k.thing("tube", m[0] + 26, m[1] - 2))
    c.cave(m, 9, 8)
    c.flat(8).put("beacon", 3)
    c.flat(26).put("fan", 4).put("crusher", 13, 5).put("rollbot", 20).island(7, 8, 16, 2).coins(8, 9, 6, 2).put("podstar", 21, 9).scenery("Tank", 8).scenery("Pipes", 14)
    c.flat(8, boost=(4, 5)).loop().flat(10).put("podring", 4).scenery("Barrels", 7)
    c.flat(32).put("warmech", 18).scenery("Lamp", 3).scenery("Tank", 11).scenery("Lamp", 24)                          # an open floor for the last fight
    c.row("block", 30, 14, 2, 14)
    three = c.finish()

    return [
        level(k, "Amber Heights", "platformer", 1, one, "hills"),
        level(k, "Sunken Temple", "platformer", 8, two, "ruins"),
        level(k, "Night Shift", "platformer", 6, three, "foundry"),
    ]


def rungun():
    k = Kit()
    k.object("gunner")
    for i in ("cop", "drone", "turret", "crawler", "alienfly", "rhinoboss") + SIDE_THINGS:
        k.object(i)
    c = Course(k, "neoncity", h=20, floor=15, seed=5)
    c.flat(16).put("gunner", 3).put("sign", 6, text="Hold B to shoot. A or C jumps. Watch out for the bugs!").put("cop", 13)
    c.step(2).flat(9).put("drone", 5, 4).scenery("Banner", 1).gap(3).flat(10).put("cop", 6).row("plank", 2, 4, 5).put("gem", 4, 5)
    c.step(1).flat(8).put("turret", 6).gap(5, True).island(1, 2, 3).put("drone", 2, 5).flat(14).put("cop", 6).put("cop", 11).put("medkit", 3)
    c.step(-2).flat(10).put("checkpoint", 1).put("drone", 6, 5).scenery("Sign", 4).gap(8).put("lift", 2, 1).flat(12).put("turret", 9)
    c.row("plank", 2, 4, 5).put("starcoin", 3, 5).put("cop", 4, 5).step(2).flat(8).put("cop", 5).step(2).flat(8).put("turret", 6).put("drone", 3, 5)
    c.step(-3).flat(18).put("cop", 5).put("drone", 7, 4).put("cop", 10).put("flag", 15)
    one = c.finish()
    c = Course(k, "spacebase", h=20, floor=15, seed=6)
    c.flat(14).put("gunner", 3).put("crawler", 11).step(1).flat(8).put("alienfly", 5, 4).gap(4, True).island(1, 2, 2)
    c.flat(12).put("turret", 9).row("block", 3, 4, 5).put("crawler", 5, 5).put("gem", 3, 5).step(2).flat(7).put("alienfly", 4, 4)
    c.gap(9, True).put("lift", 1, 1).put("lift", 5, 3).flat(10).put("checkpoint", 1).put("crawler", 5).put("cop", 8)
    c.flat(12).row("ladder", 3, 5, 1, 5).row("block", 4, 5, 7).put("turret", 9, 6).put("energycell", 7, 6).put("crawler", 8)
    c.step(-3).flat(20).put("alienfly", 4, 4).put("cop", 8).put("extralife", 9, 4).put("alienfly", 11, 5).put("turret", 14).put("flag", 18)
    two = c.finish()
    c = Course(k, "spacebase", h=20, floor=15, seed=7)              # a level of its own, so that the boss gets all its colours
    c.flat(9).put("gunner", 3).put("extralife", 7, 3).step(1).flat(5).step(1).flat(5).step(-2).flat(34).put("rhinoboss", 15).put("flag", 31)
    three = c.finish()
    return finish(k, "Neon Strike", [
        level(k, "Neon City", "platformer", 2, one, "neoncity"),
        level(k, "Orbit Station", "platformer", 1, two, "lab"),
        level(k, "Rhino Gate", "platformer", 6, three, "factory"),
    ], [], settings(2, ["#ff6dff", "#4900db"]))


def blank():
    k = Kit()
    k.object("fox", shoots=True, needsweapon=True, shot="fireball", shotSpeed=4, rate=.3, range=8)
    for i in ("opossum", "eagle", "wizard", "ghost") + SIDE_THINGS + ("frog", "ant", "gator"):
        k.object(i)
    c = Course(k, "meadow", h=14, floor=11).flat(40).put("fox", 2)
    return finish(k, "My Game", [level(k, "Level 1", "platformer", 0, c.finish(), "meadow")], [], settings(0, ["#ffff24", "#ff4900"]))


# ------------------------------------------------------------------ shooters
def space():
    r = random.Random(12)
    k = Kit()
    for i in ("ship", "ufo1", "ufo2", "turret", "mine", "power", "heart", "battleship"):
        k.object(i)
    k.objects[k.object("ship")]["needsweapon"] = False
    k.objects[k.object("turret")].update(range=18, sound=8, stomp=False, health=2)
    t = k.theme("spacebase")
    w, h = 170, 13
    rows, floor, roof = [[" "] * w for _ in range(h)], 1, 1
    for x in range(w):
        if x % 8 == 0 and 30 < x < 140:
            floor = max(1, min(3, floor + r.choice([-1, 0, 1])))
            roof = max(1, min(3, roof + r.choice([-1, 0, 1])))
        if x >= 140:
            floor = roof = 1
        for i in range(floor):
            rows[h - 1 - i][x] = "#"
        for i in range(roof):
            rows[i][x] = "#"
    p = {"w": w, "h": h, "map": paint(t, ["".join(q) for q in rows])}
    free = lambda x, y: rows[y][x] == " "
    p["things"] = [k.thing("ship", 3, 6)]
    for x in range(22, 146, 6):
        kind = r.choice(["ufo1", "ufo1", "ufo2", "mine"])
        for i in range(3 if kind == "ufo1" else 1):
            y = r.randrange(5, 9)
            p["things"].append(k.thing(kind, x + i * 2, y))
    for x in range(36, 140, 15):
        p["things"].append(k.thing("turret", x, next(y for y in range(h - 1, 0, -1) if free(x, y))))
    p["things"] += [k.thing("power", 28, 6), k.thing("heart", 75, 6), k.thing("heart", 134, 6), k.thing("battleship", 164, 7)]
    return finish(k, "Star Chaser", [level(k, "The Asteroid Base", "shooter", 2, p, "space", scroll=0.75, parallax="slow")], [
        rule("end", [say("Warning! A huge enemy is blocking the way!")], level=0),
        rule("defeat", [{"act": "sound", "n": 8}, {"act": "win"}], k.object("battleship")),
    ], settings(2, ["#b6ffff", "#2449ff"]))


def shootup():
    r = random.Random(5)
    k = Kit()
    for i in ("jet", "ufo1", "ufo2", "ufo3", "mine", "power", "heart"):
        k.object(i)
    levels = []
    for n, (name, pic) in enumerate((("Deep Space", "space"), ("Over the Ocean", "ocean"))):
        w, h = 20, 170
        things = [k.thing("jet", 9, h - 3)]
        for y in range(h - 16, 10, -5):
            kind = r.choice(["ufo1", "ufo1", "ufo2", "ufo2", "ufo3", "mine"])
            x = r.randrange(3, 14)
            for i in range({"ufo1": 3, "ufo2": 2}.get(kind, 1)):
                things.append(k.thing(kind, min(17, x + i * 3), y - i))
        things += [k.thing("power", 9, h - 20), k.thing("heart", 6, 90), k.thing("heart", 12, 30)]
        levels.append(level(k, name, "shootup", 6, {"w": w, "h": h, "map": [0] * (w * h), "things": things}, pic, scroll=1,
                            parallax="fixed" if n else "slow"))
    return finish(k, "Sky Defender", levels, [], settings(2, ["#b6ffff", "#2449ff"]))


# ------------------------------------------------------------------ fighting
def brawl():
    k = Kit()
    for i in ("brawler", "punk", "heart", "coin", "barrel"):
        k.object(i)
    sneak = rival(k, "Sneak", "punk", .33, health=4, speed=1.1, points=300, trick="behind")
    heavy = rival(k, "Bruiser", "punk", .62, health=11, speed=.7, damage=2, points=500)
    chief = k.object("bigrhino", name="Big Vince", health=24, damage=2, points=3000)
    k.tiles.append({"name": "Invisible wall", "type": "solid", "px": "0" * 256, "pal": 0})
    wall = len(k.tiles) - 1
    levels = []
    for name, groups in (("Main Street", (14, 28, 42)), ("Downtown", (12, 22, 34, 46))):
        w, h = 60, 13
        things = [k.thing("brawler", 3, 10)]
        for g, x in enumerate(groups):
            for i in range(2 + (g > 0)):
                things.append(k.thing("punk", x + i * 3, (9, 11, 8)[i]))
        things += [k.thing("coin", 20, 9), k.thing("coin", 22, 9)]
        things += [k.thing("barrel", x, y) for x, y in ((9, 8), (32, 8), (33, 11))]
        for o, x, y in ((sneak, 31, 9), (heavy, 44, 10)) if name == "Main Street" else ((sneak, 14, 10), (heavy, 36, 9), (sneak, 47, 11), (chief, 54, 10)):
            things.append(dict(k.thing("bigrhino" if o == chief else "punk", x, y), o=o))
        levels.append(level(k, name, "brawl", 7, {"w": w, "h": h, "map": [wall] * (w * 6) + [0] * (w * (h - 6)), "things": things},
                            "street", parallax="full"))
    s = settings(7, ["#ffdb24", "#db0000"])
    s["sounds"]["shoot"] = 4
    return finish(k, "Street Justice", levels, [], s, boom=False)


def rival(k, name, sprite, tint, **props):
    """A fighter for the computer: the figure of a hero in clothes of another colour."""
    n = k.sprite(sprite)
    s = copy.deepcopy(k.sprites[n])
    row = []
    for i, c in enumerate(k.palettes[s["pal"]]):
        rgb = [int(c[j:j + 2], 16) for j in (1, 3, 5)]
        h, l, v = colorsys.rgb_to_hls(*(q / 255 for q in rgb))
        skin = .02 < h < .12 and v < .75 and l > .35                          # faces keep their colour
        row.append(c if i == 0 or skin or v < .12 else "#%02x%02x%02x" % tuple(round(q * 255) for q in colorsys.hls_to_rgb((h + tint) % 1, l, v)))
    s.update(name=name, pal=k.pal(row))
    s.pop("lib", None)
    k.sprites.append(s)
    k.objects.append(dict({"name": name, "kind": "enemy_chase", "sprite": len(k.sprites) - 1, "speed": 1.2, "jump": 3, "health": 8, "damage": 1,
                           "points": 1000, "range": 20, "rate": 1, "shot": -1, "shotSpeed": 3, "sound": -1, "keys": 1, "shoots": False}, **props))
    return len(k.objects) - 1


def versus():
    k = Kit()
    for i, name, shot in (("biggunner", "Flint", "tracer"), ("bigmarine", "Finn", "plasma"), ("bigdetective", "Corvin", "bullet")):
        k.object(i, name=name, pick=True, health=10, speed=1.6, jump=3, shoots=True, shot=shot, shotSpeed=4, rate=1.2, range=14)
    foes = [k.object("bigdrone", name="Stinger", shoots=True, shot="fireshot", shotSpeed=2.5, rate=2.6), k.object("bigcop", name="Slicer", health=9, speed=1.2, shoots=True, shot="slash", shotSpeed=2.8, rate=2.4),
            k.object("bigalienfly", name="Luna", health=10, speed=1.3, shoots=True, shot="soundring", shotSpeed=2.8, rate=2.2), k.object("bigturret", name="Dotty", health=11, speed=1.3, shoots=True, shot="tracer", shotSpeed=3.2, rate=2),
            k.object("bigtank", name="Shellshock", health=13, speed=1.2, shoots=True, shot="shell", shotSpeed=3.2, rate=1.8),
            k.object("bigrhino", name="Vince", health=15, speed=1.1, damage=2, shoots=True, shot="rhinoshot", shotSpeed=3.2, rate=2)]
    k.tiles.append({"name": "Invisible wall", "type": "solid", "px": "0" * 256, "pal": 0})
    wall, levels = len(k.tiles) - 1, []
    for n, (name, picture, song) in enumerate((("Back Street", "street", 7), ("Old Town", "town", 5), ("Dark Woods", "church", 6),
                                            ("Neon Heights", "neoncity", 7), ("The Factory", "factory", 6), ("Steel Works", "works", 7))):
        things = [k.thing("biggunner", 4, 10), {"o": foes[n], "x": 14, "y": 10}]
        levels.append(level(k, name, "brawl", song, {"w": 20, "h": 13, "map": [wall] * 120 + [0] * 140, "things": things},
                            picture, parallax="fixed", duel=True, time=60))
    s = settings(7, ["#ffdb24", "#db0000"])
    s.update(scores=True, winText="You beat them all!\nThe street is yours.")
    return finish(k, "Final Round", levels, [], s, boom=False)


# ------------------------------------------------------------------ a map with levels
def world():
    k = Kit()
    for i in ("faune", "mappoint", "fox") + SIDE_THINGS + ("opossum", "ant", "frog", "eagle", "ghost", "firedemon"):
        k.object(i)
    k.objects[k.object("firedemon")].update(health=6)
    t = k.theme("worldmap")
    rows = ["##############################",
            "####  ;  ####~~~~~~###   #####",
            "###       ###~~~~~~~#  T  ####",
            "###  1:::   ~~~~~~~~   3  ####",
            "##    ; :   ~~~~~~~~   :  o###",
            "#  h    :  ~~~~~~~~~   :   ###",
            "#   h   :  ~~~~~~~~  o :    ##",
            "#       :   ~~~~~~    ::  h ##",
            "#  P::::::::::2::::::::      #",
            "#  :    ;   ~~~~   ;  :  %%% #",
            "#  :  h     ~~~~~     :  %%% #",
            "##    o    ~~~~~~~    :::4   #",
            "##  ;     ~~~~~~~~      K  ###",
            "####    #~~~~~~~~~~##  ;  ####",
            "#########~~~~~~~~~~###########"]
    spots, things, clean = {}, [], []
    for y, q in enumerate(rows):
        for x, c in enumerate(q):
            if c in "1234P":
                spots[c] = (x, y)
        clean.append("".join(":" if c in "1234P" else c for c in q))
    m = paint(t, clean, {" ": "floor", "h": "hut", "T": "town", "K": "castle", ";": "grass2"})
    things.append(k.thing("faune", *spots["P"]))
    things += [k.thing("mappoint", *spots[str(i)], to=i) for i in range(1, 5)]
    top = {"w": 30, "h": 15, "map": m, "things": things}

    c = Course(k, "meadow", seed=11)
    c.flat(14).put("fox", 3).scenery("Tree", 6).coins(9, 1, 4).hill(2).flat(8).put("opossum", 5).coins(1, 1, 3).hill(-2)
    c.gap(3).flat(10).put("frog", 6).row("block", 2, 3, 3).coins(2, 4, 3).gap(5, True).island(1, 1, 3).coins(1, 2, 3).flat(9).put("ant", 5)
    c.step(2).flat(8).put("heart", 3).scenery("Bush", 5).step(-2).flat(14).coins(2, 1, 5).put("flag", 9)
    one = c.finish()
    c = Course(k, "graveyard", seed=5)
    c.flat(14).put("fox", 3).coins(8, 1, 4).step(1).flat(8).put("ghost", 5, 3).gap(4, True).flat(9).put("ant", 5).row("plank", 2, 4, 4).put("gem", 3, 5)
    c.gap(6, True).put("lift", 1, 0).flat(8).put("checkpoint", 1).put("ghost", 6, 4).step(2).flat(7).put("ant", 4).step(-1).flat(9).coins(1, 1, 5)
    c.gap(3).flat(14).put("ghost", 5, 3).put("flag", 10)
    two = c.finish()
    c = Course(k, "ice", seed=8)
    c.flat(14).put("fox", 3).coins(8, 1, 4).hill(3).flat(6).put("frog", 4).steep(-3).flat(6, boost=(2, 3)).gap(6).flat(8).put("ant", 5)
    c.step(2).flat(6).put("spring", 3).coins(2, 6, 3).step(4).flat(9).put("checkpoint", 2).put("eagle", 6, 4).hill(-3).coins(0, 4, 4)
    c.gap(4).island(1, 1, 2).flat(8).put("opossum", 4).step(-1).flat(13).put("heart", 3).put("flag", 9)
    three = c.finish()
    c = Course(k, "lava", seed=6)
    c.flat(12).put("fox", 3).coins(7, 1, 3).gap(4, True).flat(7).put("ant", 4).gap(5, True).island(1, 1, 3).flat(8).put("eagle", 4, 4)
    c.step(1).flat(6).put("heart", 2).put("checkpoint", 4).step(-1).flat(26).put("firedemon", 14).put("flag", 23)
    four = c.finish()
    s = settings(0, ["#b6ff49", "#0092db"])
    s.update(save=True, scores=True, titleMenu={"level": 1}, winText="The whole island is safe!\nThank you for playing.")
    return finish(k, "Island World", [
        level(k, "The Island", "map", 1, top, sky="#246d00", parallax="fixed"),
        level(k, "Green Coast", "platformer", 0, one, "meadow"),
        level(k, "Misty Graves", "platformer", 8, two, "graveyard"),
        level(k, "Frozen Peak", "platformer", 9, three, "ice"),
        level(k, "Demon's Den", "platformer", 6, four, "lava"),
    ], [], s)


# ------------------------------------------------------------------ racing and sports
def road(theme, seed, length=254, wide=8):
    r = random.Random(seed)
    w, left, goal = 24, 8, 8
    rows = [[" "] * w for _ in range(length)]
    aim, y = left, length - 1
    while y >= 0:
        if y > length - 14 or y < 14:
            aim = left
        elif left == aim and r.random() < .16:
            aim = r.randrange(2, w - wide - 1)
        if left != aim and y % 2:
            left += 1 if aim > left else -1
        for x in range(left, left + wide):
            rows[y][x] = ":"
        y -= 1
    lefts = [q.index(":") for q in rows]
    m = paint(theme, ["".join(q) for q in rows], {" ": "grass"})
    for y in range(length):
        x = lefts[y] + wide // 2
        if y % 3 == 0 and lefts[y] == lefts[max(0, y - 1)] == lefts[min(length - 1, y + 1)]:
            m[y * w + x] = theme.role["line"]
        for x in range(w):
            if rows[y][x] == " " and r.random() < .12:
                m[y * w + x] = theme.role["grass2"]
            if y == goal and rows[y][x] == ":":
                m[y * w + x] = theme.role["goal"]
    soft = [theme.role["grass"], theme.role["grass2"]]
    for y in range(3, length - 1, 3):
        for x in (r.randrange(0, 6), r.randrange(w - 7, w - 1)):
            spots = [(y - b) * w + x + a for a in (0, 1) for b in (0, 1)]
            clear = all(m[i] in soft for i in spots) and all(not lefts[y - b] - 2 < x + a < lefts[y - b] + wide + 1 for a in (0, 1) for b in (0, 1))
            if clear:
                if r.random() < .75:
                    stamp(theme, m, w, "Trees", x, y, None)
                else:
                    m[y * w + x] = theme.role["rock"]
    for y in range(length - 40, 30, -37):
        if lefts[y] == lefts[y + 1]:
            for x in (2, 3):
                m[y * w + lefts[y] + x] = theme.role["boost"]
    return {"w": w, "h": length, "map": m}, lefts


def race():
    k = Kit()
    for i in ("redcar", "taxi", "viper", "police", "pickup"):
        k.object(i)
    levels = []
    for name, theme, seed, need in (("Forest Road", "road", 3, 3), ("Snow Pass", "snowroad", 8, 2)):
        p, lefts = road(k.theme(theme), seed)
        h, x = p["h"], lefts[-1]
        p["things"] = [k.thing("redcar", x + 5, h - 3), k.thing("taxi", x + 2, h - 3), k.thing("viper", x + 2, h - 7),
                       k.thing("police", x + 5, h - 7), k.thing("pickup", x + 2, h - 11)]
        levels.append(level(k, name, "race", 2, p, sky="#246d00", need=need, parallax="fixed"))
    return finish(k, "Road Rivals", levels, [], settings(2, ["#ffff24", "#db2400"]), boom=False)


def drive(theme, seed, length=800, wide=8, turns=5, w=26):
    """A long road with soft curves, for racing in 3D. Also gives the left side of the road in each row."""
    r = random.Random(seed)
    x = aim = (w - wide) / 2
    v, lefts = 0, []
    for y in range(length):
        if y < 50 or y > length - 40:
            aim = (w - wide) / 2
        elif y % 42 == 0:
            aim = min(w - wide - 3, max(3, x + r.choice((-1, 1)) * r.uniform(1, turns)))
        v += (aim - x) * .012 - v * .2
        x += v
        lefts.append(round(x))
    lefts.reverse()
    rows = ["".join(":" if a <= i < a + wide else " " for i in range(w)) for a in lefts]
    m = paint(theme, rows, {" ": "grass"})
    for i in range(w):
        if rows[10][i] == ":":
            m[10 * w + i] = theme.role["goal"]
    return {"w": w, "h": length, "map": m}, lefts


def race3d():
    k = Kit()
    for i in ("racer", "coupeyellow", "coupeblue", "coupegreen"):
        k.object(i)
    levels = []
    for name, theme, look, hills, picture, seed, need, turns, side in (
            ("Coast Road", "road", "grass", "small", "ocean", 4, 3, 5, ("roadpalm", "roadtree", "roadboard")),
            ("Mountain Pass", "snowroad", "snow", "big", "ice", 9, 3, 6, ("roadsnowfir", "roadsnowfir", "roadsnowman")),
            ("Sunset City", "road", "night", "small", "sunset", 21, 2, 8, ("roadtower", "roadtower", "roadsign"))):
        p, lefts = drive(k.theme(theme), seed, 640 + 100 * len(levels), 8, turns)
        h, r = p["h"], random.Random(seed)
        things = [k.thing("racer", lefts[-5] + 5, h - 5)]
        for i, (car, x, y) in enumerate((("coupegreen", 1, 5), ("coupeblue", 5, 11), ("coupegreen", 1, 11), ("coupeyellow", 5, 17), ("coupeblue", 1, 17))):
            things.append(k.thing(car, lefts[h - y] + x, h - y))
        things += [k.thing("roadfinish", lefts[10] - 2, 10), k.thing("roadfinish", lefts[10] + 9, 10)]
        n = 74
        for i in range(n):
            y = 16 + (h - 24) * i // n
            left = i % 2
            things.append(k.thing(r.choice(side), lefts[y] - r.choice((2, 2, 3)) if left else lefts[y] + 8 + r.choice((1, 1, 2)), y))
        p["things"] = things
        levels.append(level(k, name, "race", 9 if look == "snow" else 5, p, picture, need=need, parallax="fixed", camera="3d", road=look, hills=hills))
    return finish(k, "Turbo Coast", levels, [], settings(5, ["#ffff24", "#ff4949"]), boom=False)


def field(theme, w=44, h=22, goal=5):
    """A pitch with lines. The goals are at the left and right edge."""
    t, top, bottom, mid = theme, 3, h - 3, h // 2
    L = set()

    def box(x0, y0, x1, y1):
        for x in range(x0, x1 + 1):
            L.update({(x, y0), (x, y1)})
        for y in range(y0, y1 + 1):
            L.update({(x0, y), (x1, y)})

    box(2, top, w - 3, bottom)
    box(2, mid - 5, 8, mid + 5)
    box(w - 9, mid - 5, w - 3, mid + 5)
    L.update((w // 2, y) for y in range(top, bottom + 1))
    m = []
    for y in range(h):
        for x in range(w):
            dark = x // 4 % 2
            if y < 2 or y == h - 1:
                r = "crowd"
            elif x in (0, w - 1):
                r = "goal" if abs(y - mid) <= goal // 2 else "block"
            elif (x, y) in L:
                r = "%s%d" % ("lm"[dark], mask(lambda a, b: int((a, b) in L), x, y))
            else:
                r = "floor2" if dark else "floor"
            m.append(t.role[r])
    return {"w": w, "h": h, "map": m}


def sports():
    k = Kit()
    for i in ("bluefoot", "bluemate", "redrival", "football", "puck", "basketball", "blueskater", "blueice", "redice"):
        k.object(i)
    levels = []
    for name, theme, ball, n in (("Soccer", "pitch", "football", 4), ("Ice Hockey", "rink", "puck", 3), ("Basketball", "court", "basketball", 3)):
        w, h = (44, 22) if n == 4 else (36, 20)
        p, mid = field(k.theme(theme), w, h), h // 2
        spots = [(2, mid), (12, mid - 4), (12, mid + 4), (17, mid - 6)][:n]
        hero, mate, rival = ("blueskater", "blueice", "redice") if theme == "rink" else ("bluefoot", "bluemate", "redrival")
        p["things"] = [k.thing(hero, w // 2 - 3, mid)] + [k.thing(mate, x, y) for x, y in spots] + \
                      [k.thing(rival, w - 1 - x, y) for x, y in spots] + [k.thing(rival, w // 2 + 3, mid), k.thing(ball, w // 2, mid)]
        levels.append(level(k, name, "sport", 10, p, sky="#246d00", need=3, time=120, parallax="fixed"))
    return finish(k, "Sports Day", levels, [], settings(10, ["#ffffff", "#2449db"]), boom=False)


# ------------------------------------------------------------------ puzzle
PUZZLES = [
    ("First Push", ["########", "#      #", "# P$ . #", "#      #", "########"]),
    ("Two Crates", ["#########", "#   #   #", "# $   . #", "# P # . #", "# $     #", "#   #   #", "#########"]),
    ("The Corner", ["#########", "#..     #", "### # $ #", "#   #   #", "#  $  P #", "#       #", "#########"]),
    ("Storage Room", ["##########", "#   ##   #", "# $    . #", "#  P#  . #", "# $ #  . #", "# $      #", "#   ##   #", "##########"]),
]


def puzzle():
    k = Kit()
    k.object("sokoban")
    k.object("crate")
    k.object("spot")
    t = k.theme("warehouse")
    levels = []
    for name, rows in PUZZLES:
        w, h = 20, 13
        ox, oy = (w - len(rows[0])) // 2, (h - len(rows)) // 2
        full = ["#" * w] * oy + ["#" * ox + q + "#" * (w - ox - len(q)) for q in rows]
        full += ["#" * w] * (h - len(full))
        near = lambda x, y: any(full[b][a] != "#" for b in range(max(0, y - 1), min(h, y + 2)) for a in range(max(0, x - 1), min(w, x + 2)))
        m = paint(t, ["".join("F" if c != "#" else "#" if near(x, y) else ";" for x, c in enumerate(q)) for y, q in enumerate(full)])
        things = []
        for kind, c in (("sokoban", "P"), ("spot", "."), ("crate", "$")):
            things += [k.thing(kind, x, y) for y in range(h) for x in range(w) if full[y][x] == c]
        levels.append(level(k, name, "topdown", 11, {"w": w, "h": h, "map": m, "things": things}, parallax="fixed"))
    return finish(k, "Crate Keeper", levels, [], settings(11, ["#ffdb6d", "#924900"]), boom=False)


# ------------------------------------------------------------------ adventure
VILLAGE = [
    "############################################",
    "############################################",
    "##                 ##          ##\"\"\"\"     ##",
    "##                 ##           \"\"\"     ##",
    "##   a      b      ##     t   s        c  ##",
    "##                  #                     ##",
    "##                          :::::::::     ##",
    "##                          :       :     ##",
    "##        P       ? m       :   ~~~ :   t ##",
    "##  :::::::::::::::::::::::::  ~~~~~:     ##",
    "##       :    ,           , :  ~~~~~:     ##",
    "##  t    :        t         :   ~~~ :   s ##",
    '##       :""""";            :       :     ##',
    '##   ,   :""""   ####  s    : ,     :  t  ##',
    '####     :"""  ########     :"""""; :     ##',
    '#####    :  s   ######      :"""""" :    ###',
    "###      :        ##        :::::::::    ###",
    "##   ;   :            \"\"\"\"\"\"    :        ###",
    '##       :     c     """"t      :  #########',
    "##  t    :            \"\"\"\"\"\"    :  #########",
    "##       ::::::::::     ;       :  ###  |###",
    "##   s           :              :       > ##",
    "##               :     ####     ::::::::  ##",
    "##    ;   t     k:    ######  t       h   ##",
    "##               :     ####   ,           ##",
    "############################################",
]
DUNGEON = [
    "####################################",
    "####################################",
    "##         ####          ###      ##",
    "##  P      ####   g      ###  *   ##",
    "##    ?                  ###      ##",
    "##         ####          ###      ##",
    "##   o     ####     o    ###      ##",
    "####  #########          ###      ##",
    "####  ##########  ##########      ##",
    "####  ##########  ##########  ######",
    "##          ####  ####        ######",
    "##  c   c   ####  ####    r   ######",
    "##          ####  ####        ######",
    "##     o                      ######",
    "##  g             ####        ######",
    "##          ####  ####  o   c ######",
    "##   ~~~    ####  ####        ######",
    "##  ~~~~~   ####  ##################",
    "##   ~~~  h ####  ##################",
    "##          ####          ##########",
    "################   r  k   ##########",
    "################          ##########",
    "####################################",
    "####################################",
]


def adventure():
    k = Kit()
    k.object("rpghero")
    for i in ("slime", "orc", "mage", "mole", "coin", "key", "heart", "door", "chest", "villager", "woman"):
        k.object(i)
    k.object("girl", kind="sign", sound=7)
    k.object("letter")
    life = k.object("life")
    k.object("ghost", health=2)
    k.object("sage")
    exit_ = k.object("flag", )
    k.objects[exit_].update(name="Way down")
    k.objects[k.object("rpghero")]["name"] = "Hero"
    marks = {"P": "rpghero", "s": "slime", "m": "mole", "c": "coin", "k": "key", "h": "heart", "|": "door", "g": "orc", "r": "mage",
             "*": "chest", "?": "sage", ">": "flag"}

    def make_level(theme, rows, texts, stamps):
        t = k.theme(theme)
        w, h = max(map(len, rows)), len(rows)
        rows = [q.ljust(w, "#") for q in rows]
        clean = ["".join(" " if c in marks or c in stamps else c for c in q) for q in rows]
        if theme == "village":                      # paths are two cells wide
            clean = ["".join(":" if c in ' ,;"' and any(clean[y - b][x - a] == ":" for a, b in ((0, 1), (1, 0), (1, 1)) if y >= b and x >= a)
                             else c for x, c in enumerate(q)) for y, q in enumerate(clean)]
        m = paint(t, clean, {" ": "floor", '"': "tallgrass"})
        things = []
        for y, q in enumerate(rows):
            for x, c in enumerate(q):
                if c in stamps:
                    stamp(t, m, w, stamps[c], x, y + len(t.stamps[stamps[c]]) - 1, None)
                elif c in marks:
                    things.append(k.thing(marks[c], x, y, **({"text": texts[c]} if c in texts else {})))
        things.sort(key=lambda a: a["o"] != 0)
        return {"w": w, "h": h, "map": m, "things": things}

    one = make_level("village", VILLAGE, {"?": "Hero! The treasure of our village was stolen and taken to the old dungeon. "
                                               "Otters took the key to the south. Swing your sword with A, B or C."},
                     {"a": "House", "b": "House", "t": "Tree"})
    one["things"] += [k.thing("woman", 14, 10, text="The dungeon gate is far to the east, behind the lake. The ferry at the lake goes to Moon Island. The stairs in the north lead down into the old well. It is a maze!"),
                      k.thing("girl", 33, 7), k.thing("shop", 13, 12, text="Good day, hero! Have a look at my wares."), k.thing("villager", 16, 10), k.thing("herb", 18, 6), k.thing("net", 18, 4), k.thing("net", 27, 14),
                      k.thing("letter", 5, 19)] + [k.thing("coin", x, y) for x, y in ((21, 11), (23, 14), (13, 16), (20, 19), (38, 13), (31, 19), (4, 13), (11, 5))]
    herb, net = k.object("herb"), k.object("net")
    k.objects[herb]["show"] = k.objects[net]["show"] = False
    k.objects[k.object("shop")]["wares"] = [{"obj": herb, "price": 3}, {"obj": net, "price": 4}, {"obj": k.object("heart"), "price": 5}, {"obj": life, "price": 20}]
    two = make_level("dungeon", DUNGEON, {"?": "It is dark down here. The lizards guard the treasure room. Find the wizards first."},
                     {"o": "Boulder"})
    two["things"] += [k.thing("door", 28, 9)]
    two["things"].append(k.thing("captain", 9, 3, text="My guards and I would like to see what your team can do!"))
    k.objects[k.object("mage")]["troop"] = [{"c": 7, "level": 6}, {"c": 6, "level": 4}]
    k.objects[k.object("orc")]["troop"] = [{"c": 6, "level": 4}]
    battle = {"on": True, "front": 2, "song": 6, "picture": k.picture("meadow"), "healObj": herb, "healBy": 25, "netObj": net, "catch": True, "gear": [],
              "moves": [{"name": n, "type": t, "power": q, "cost": c, "rate": r, "effect": e, "all": a} for n, t, q, c, r, e, a in (
                  ("Slash wave", 0, 9, 3, 95, "", True), ("Mend", 7, 18, 3, 100, "heal", False), ("Ember", 1, 11, 2, 95, "", False),
                  ("Fire ring", 1, 13, 6, 90, "", True), ("Bubble", 2, 11, 2, 95, "", False), ("Vine whip", 3, 11, 2, 95, "", False),
                  ("Lullaby", 3, 0, 4, 75, "sleep", False), ("Rock toss", 4, 13, 3, 85, "", False), ("Venom", 6, 7, 3, 90, "poison", False),
                  ("Soul sip", 6, 10, 4, 95, "drain", False), ("Growl", 0, 0, 1, 95, "weaken", False), ("Pep up", 0, 0, 2, 100, "boost", False))],
              "creatures": [{"name": n, "sprite": k.sprite(s), "type": t, "hp": hp, "att": at, "def": de, "spd": sp, "tp": tp, "xp": xp, "coins": co, "catch": ca,
                             "moves": [{"m": m, "level": l} for m, l in mv]} for n, s, t, hp, at, de, sp, tp, xp, co, ca, mv in (
                  ("Hero", "rpghero", 0, 28, 12, 10, 9, 10, 0, 0, 0, ((1, 1), (0, 6), (11, 9))),
                  ("Bunbun", "fox", 1, 22, 11, 8, 13, 14, 20, 5, 0, ((2, 1), (10, 3), (3, 8))),
                  ("Glibb", "slime", 2, 18, 8, 9, 6, 8, 9, 3, 60, ((4, 1), (11, 7))),
                  ("Drakey", "frog", 3, 20, 9, 8, 10, 10, 11, 3, 50, ((5, 1), (6, 5))),
                  ("Digby", "mole", 4, 24, 10, 12, 5, 8, 13, 4, 45, ((7, 3), (10, 1))),
                  ("Creepa", "spider", 6, 18, 11, 7, 12, 10, 14, 4, 40, ((8, 1), (9, 8))),
                  ("Lizard", "orc", 4, 20, 9, 8, 6, 6, 18, 7, 0, ((10, 1), (7, 5))),
                  ("Mage", "mage", 1, 24, 10, 8, 11, 20, 30, 12, 0, ((2, 1), (3, 7), (1, 5))),
                  ("Captain", "captain", 7, 22, 9, 9, 9, 12, 45, 25, 0, ((0, 1), (1, 1))))],
              "team": [{"c": 0, "level": 5}, {"c": 1, "level": 4}]}
    wild = {"chance": 14, "max": 2, "list": [{"c": 2, "lo": 2, "hi": 4, "weight": 40}, {"c": 3, "lo": 2, "hi": 4, "weight": 30},
                                             {"c": 4, "lo": 3, "hi": 5, "weight": 20}, {"c": 5, "lo": 4, "hi": 5, "weight": 10}]}
    three, more = island.make(k)
    one["things"].append(k.thing("doorway", 30, 10, to=2))
    stairs, well = maze.under(k, battle, random.Random(8))
    one["things"].append(stairs)
    quest = finish(k, "Treasure Quest", [
        level(k, "The Quiet Village", "topdown", 1, one, sky="#246d00", parallax="fixed", wild=wild),
        level(k, "The Old Dungeon", "topdown", 8, two, sky="#000000", parallax="fixed", wild={"picture": k.picture("grotto")}),
        level(k, "Moon Island", "topdown", 1, three, sky="#246d00", parallax="fixed", light="clock"),
    ] + well, more + [rule("touch", [{"act": "wait", "time": 1.2}, {"act": "win"}], k.object("chest"), level=1),
        dict(rule("start", [{"act": "story", "text": "For a hundred years a golden treasure kept the village safe.\n\nOne night it was gone.\n\nNow only one hero is left to bring it back."}], level=0), first=True),
        dict(rule("touch", [{"act": "ask", "text": "I lost a letter from my father somewhere in the south-west. Will you look for it?", "answers": [
            {"text": "Of course I will", "do": [say("Oh, thank you!")]}, {"text": "What will you give me?", "do": [say("All my pocket money. 20 coins!")]}, {"text": "Not now", "do": [say("Oh.")]}]}],
            k.object("girl")), lacks=k.object("letter"), repeat=True),
        dict(rule("touch", [say("You found my letter! Keep it for luck, and take these 20 coins."), {"act": "coins", "n": 20}, {"act": "score", "n": 500}],
            k.object("girl")), has=k.object("letter")),
        dict(rule("touch", [{"act": "battle", "foes": [{"c": 8, "level": 4}, {"c": 6, "level": 3}]}, {"act": "rest"}, say("Well fought! Rest a while. You are all healed.")],
            k.object("captain")), level=1),
        dict(rule("touch", [{"act": "rest"}, {"act": "save"}, say("Tall grass hides wild creatures. Buy nets in the shop to catch them. Your team is rested and your game is saved!")], k.object("villager")), repeat=True),
        rule("gone", [say("All lizards are gone. The dungeon falls silent."), {"act": "score", "n": 1000}], k.object("orc"), level=1)],
        settings(1, ["#b6ff49", "#009224"]))
    quest["settings"]["save"] = True
    quest["settings"]["titleMenu"] = {"picture": k.picture("meadow"), "move": "left", "rows": [
        {"do": "continue"}, {"do": "start"}, {"do": "options"}, {"do": "scene", "n": 0, "text": "How to play"}]}
    quest["scenes"] = [{"name": "How to play", "song": -1, "pages": [
        {"picture": k.picture("meadow"), "place": "middle", "text": "Walk with the arrows.\n\nA, B and C swing the sword.\n\nTalk to everyone you meet."},
        {"picture": k.picture("grotto"), "place": "middle", "text": "Creatures hide in the high grass.\n\nPress Start for a pause, and to see your team and your bag."}]}]
    quest["battle"] = battle
    return quest


def explorer():
    import explorer as one              # it uses this file
    return one.make()


def knight():
    import knight as one
    return one.make()


def minigames():
    import funfair as one
    return one.make()


def gemduel():
    import gemduel as one
    return one.make()


def gemgarden():
    import gemgarden as one
    return one.make()


def reach():
    import reach as one
    return one.make()


TEMPLATES = [
    ("platformer", "Platformer", "Run, jump, climb and collect. Three levels.", platformer),
    ("fast", "Fast runner", "Ten worlds from a sunny coast to a flying engine: loops, a high and a low road, flooded halls, machines, robots and bosses.", fast),
    ("rungun", "Run and gun", "Shoot your way through a neon city and a space station to the cyber rhino.", rungun),
    ("adventure", "Adventure", "A village, a dungeon, a sword and a lost treasure.", adventure),
    ("brawl", "Beat 'em up", "Clean up the streets with punches and combos.", brawl),
    ("versus", "Fighting", "One against one, best of three. A friend can join.", versus),
    ("space", "Side-scrolling shooter", "Fly through an asteroid base with a boss at the end.", space),
    ("shootup", "Vertical shooter", "Fly upwards and shoot everything that moves.", shootup),
    ("world", "Island world", "A map where you walk between levels, with saving.", world),
    ("race", "Racing", "Seen from above, against four other cars.", race),
    ("race3d", "3D racing", "Behind the wheel, with curves, hills and five other cars.", race3d),
    ("sports", "Sports", "Soccer, ice hockey and basketball.", sports),
    ("puzzle", "Puzzle", "Push the crates to the marked spots.", puzzle),
    ("blank", "Blank", "An empty level with everything a platformer needs.", blank),
    ("explorer", "Explorer", "One large overgrown station. New abilities open new rooms, and a map shows the way.", explorer),
    ("knight", "Knight", "A knight with a drill for a lance: strike, dig for treasure and bounce on what is below. Three levels on a map, a boss and a secret way to a vault.", knight),
    ("minigames", "Minigames", "A summer fair with six small games: falling gems, chain reactions, picture logic, a mad dash, a coin hunt and a cave to clear.", minigames),
    ("reach", "Long arms", "A lemur that throws its arms: grab coins, climb walls, headbutt enemies and swing round stars until you fly like a comet.", reach),
    ("gemduel", "Gem duel", "A tournament of falling gems against six rivals. Each one plays in its own way, and long chains bury them in stones.", gemduel),
    ("gemgarden", "Gem garden", "Falling gems for one player: marks that show a good place, three friends that help, and a garden that never ends.", gemgarden),
]


def make(key):
    return next(f for k, _, _, f in TEMPLATES if k == key)()
