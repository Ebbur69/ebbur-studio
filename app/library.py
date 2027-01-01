"""The graphics that come with Ebbur Studio, and helpers that put them into a project.

library.json.gz holds sprites, tile themes and backgrounds. Who made what: see Credits in README.md."""
import contextlib
import copy
import gzip
import json
import math
import oldrings
import os
import puzzles
import random
import re

import texture

_data = None
NAMES = {"ledge": "Ledge", "ledgel": "Ledge, left end", "ledger": "Ledge, right end", "g": "Ground", "p": "Path", "w": "Water", "m": "Cliff", "l": "Line", "up1": "Hill up 1", "up2": "Hill up 2",
         "dn1": "Hill down 1", "dn2": "Hill down 2", "su": "Steep up", "sd": "Steep down", "block": "Block", "crate": "Crate",
         "spikes": "Spikes", "ladder": "Ladder", "plank": "Plank", "boost": "Speed pad", "floor": "Floor", "grass": "Grass",
         "grass2": "Grass 2", "rock": "Rock", "goal": "Goal", "spot": "Marked spot", "crowd": "Crowd", "line": "Middle line",
         "wtop": "Water surface", "water": "Water", "hottop": "Lava surface", "hot": "Lava", "d": "Deep ground", "k": "Back wall", "kt": "Back wall under a roof",
         "ktb": "Back wall under a roof 2"}


def data():
    global _data
    if _data is None:
        with gzip.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "library.json.gz")) as f:
            _data = json.load(f)
        _data["themes"] = texture.Themes(_data["themes"])
    return _data


# id: (name, kind, sprite, settings). Easy mode shows these as pictures.
CATALOG = {
    # players
    "fox": ("Rabbit", "player", "fox", dict(speed=1.75, jump=3.6, health=3)),
    "pango": ("Pango", "player", "pango", dict(speed=6, jump=6.5, health=1, momentum=True, coinshield=True)),
    "shark": ("Turbo Shark", "player", "shark", dict(speed=6, jump=6.5, health=1, momentum=True, coinshield=True, jet=True, blimp=True,
                                                   shoots=True, shot="missile", shotSpeed=5, rate=.5)),
    "squirrel": ("Dash", "player", "squirrel", dict(speed=6, jump=6.2, health=1, momentum=True, coinshield=True)),
    "gunner": ("Gecko gunner", "player", "gunner", dict(speed=1.75, jump=3.9, health=4, shoots=True, shot="tracer", shotSpeed=6, rate=.2, range=14)),
    "marine": ("Fishbowl trooper", "player", "marine", dict(speed=1.75, jump=3.9, health=4, shoots=True, shot="beam", shotSpeed=6, rate=.2, range=14)),
    "vampirehunter": ("Lynx hunter", "player", "vampirehunter", dict(speed=1.5, jump=3.6, health=5, shoots=True, shot="flame", shotSpeed=3, rate=.5, range=4)),
    "rpghero": ("Hero", "player", "rpghero", dict(speed=1.4, health=4, shoots=True, shot="sword", shotSpeed=2.5, rate=.35, range=1.4)),
    "faune": ("Lynx", "player", "faune", dict(speed=1.4, health=4, shoots=True, shot="sword", shotSpeed=2.5, rate=.35, range=1.4)),
    "ship": ("Ship", "player", "ship", dict(speed=2, health=4, shoots=True, shot="boltside", shotSpeed=6, rate=.2)),
    "jet": ("Jet", "player", "jet", dict(speed=2, health=4, shoots=True, shot="bolt", shotSpeed=6, rate=.2)),
    "brawler": ("Zebra kicker", "player", "brawler", dict(speed=1.5, jump=2.6, health=8)),
    "redcar": ("Red formula car", "player", "redcar", dict(speed=5)),
    "kiki": ("Kiki", "player", "kiki", dict(speed=6, jump=6.5, health=1, momentum=True)),
    "roller": ("Pango, from behind", "player", "roller", dict(speed=4)),
    "racer": ("Red racer, from behind", "player", "racer", dict(speed=5)),
    "racerblue": ("Blue racer, from behind", "player", "racerblue", dict(speed=5)),
    "bluefoot": ("Blue koala", "player", "bluefoot", dict(speed=1.6, shotSpeed=4.5)),
    "sokoban": ("Miner", "player", "miner", dict(speed=1, health=1)),
    # walking and flying enemies
    "opossum": ("Skunk", "enemy_walk", "opossum", dict(speed=.8, points=100, stomp=True, edges=True)),
    "ant": ("Horned beetle", "enemy_walk", "ant", dict(speed=.5, points=100, stomp=True, edges=True)),
    "frog": ("Little dragon", "enemy_walk", "frog", dict(speed=.6, points=150, stomp=True, edges=True)),
    "eagle": ("Owl", "enemy_fly", "eagle", dict(speed=.75, points=200, range=4, stomp=True)),
    "gator": ("Winged boar", "enemy_fly", "gator", dict(speed=.75, points=250, range=3, vertical=True, stomp=True)),
    "ghost": ("Owl ghost", "enemy_chase", "ghost", dict(speed=.5, points=300, range=7, flies=True)),
    "hellhound": ("Bramble hound", "enemy_walk", "hellhound", dict(speed=1.4, points=200, stomp=True, edges=True)),
    "drillknight": ("Drill knight", "player", "drillknight", dict(speed=1.75, jump=4.1, health=5, blade=True, reach=30, treasure=True)),
    "mapknight": ("Little drill knight", "player", "mapknight", dict(speed=1.4, health=5)),
    "shieldbug": ("Shield beetle", "enemy_walk", "shieldbug", dict(speed=.5, health=2, points=200, edges=True, trick="guard")),
    "hoplamp": ("Hopping lamp", "enemy_jump", "hoplamp", dict(speed=.5, jump=3, health=1, points=150)),
    "ghoul": ("Pumpkin ghoul", "enemy_walk", "ghoul", dict(speed=.4, health=2, points=200, stomp=True, edges=True)),
    "spider": ("Spider", "enemy_chase", "spider", dict(speed=.7, points=200, range=6, stomp=True)),
    "wizard": ("Toad wizard", "enemy_stand", "wizard", dict(health=3, points=500, shoots=True, shot="fireball", shotSpeed=1.75, rate=1.8, range=9, stomp=True)),
    "drone": ("Wasp drone", "enemy_fly", "drone", dict(speed=.8, points=200, range=4, stomp=True)),
    "turret": ("Ladybird turret", "enemy_stand", "turret", dict(health=3, points=400, shoots=True, aim=True, shot="ball", shotSpeed=1.75, rate=1.6, range=10, stomp=True)),
    "cop": ("Mantis robot", "enemy_walk", "cop", dict(speed=.6, health=2, points=300, shoots=True, shot="slash", shotSpeed=2.5, rate=1.8, range=9, edges=True, stomp=True)),
    "crawler": ("Crystal crawler", "enemy_walk", "crawler", dict(speed=.6, health=2, points=150, edges=True, stomp=True)),
    "alienfly": ("Cave moth", "enemy_fly", "alienfly", dict(speed=.9, points=200, range=4, stomp=True)),
    "rollbot": ("Roller robot", "enemy_walk", "rollbot", dict(speed=.9, points=100, edges=True, stomp=True, drop="crablet", sound=8)),
    "kitebot": ("Kite robot", "enemy_fly", "kitebot", dict(speed=1.1, points=200, range=5, stomp=True, drop="chick", sound=8)),
    "bombot": ("Kettle robot", "enemy_walk", "bombot", dict(trick="burst", speed=.5, range=3, points=150, shot="ball", edges=True, drop="mouse", sound=8)),
    "clam": ("Clam robot", "enemy_stand", "clam", dict(points=200, stomp=True, shoots=True, shot="ball", shotSpeed=2, rate=2, range=9, drop="crablet", sound=8)),
    "speaker": ("Speaker robot", "enemy_walk", "speaker", dict(speed=.7, points=200, edges=True, stomp=True, shoots=True, shot="ball", shotSpeed=2.2, rate=2, range=8, drop="mouse", sound=8)),
    "snail": ("Gear snail", "enemy_walk", "snail", dict(speed=.4, health=2, points=250, edges=True, stomp=True, drop="pup", sound=8)),
    "eel": ("Electric eel robot", "enemy_stand", "eel", dict(trick="leap", jump=7, rate=1.3, points=250, sound=8)),
    "whale": ("Airship whale", "enemy_fly", "whale", dict(speed=.7, points=250, range=5, stomp=True, drop="chick", sound=8)),
    "penguin": ("Rocket penguin", "enemy_walk", "penguin", dict(speed=1.8, points=200, edges=True, stomp=True, drop="pup", sound=8)),
    "snowbot": ("Snowplough robot", "enemy_walk", "snowbot", dict(speed=.6, health=2, points=250, edges=True, stomp=True, drop="pup", sound=8)),
    "deckgun": ("Deck gun", "enemy_stand", "deckgun", dict(points=200, stomp=True, shoots=True, aim=True, shot="ball", shotSpeed=1.9, rate=1.8, range=9, drop="chick", sound=8)),
    "glob": ("Leaping glob", "enemy_stand", "glob", dict(trick="leap", jump=6.5, rate=.8, sound=8)),
    "popbot": ("Spring robot", "enemy_stand", "popbot", dict(trick="leap", jump=5.5, rate=1, points=150, stomp=True, drop="chick", sound=8)),
    "ram": ("Ram car", "enemy_walk", "ram", dict(trick="charge", speed=3.2, range=8, points=200, edges=True, stomp=True, drop="mouse", sound=8)),
    "bullcalf": ("Bull calf", "enemy_walk", "bullcalf", dict(trick="charge", speed=3, range=8, points=200, edges=True, stomp=True, drop="mouse", sound=8)),
    "potbot": ("Flowerpot robot", "enemy_stand", "potbot", dict(trick="up", points=200, stomp=True, shoots=True, shot="ball", shotSpeed=3.5, rate=1.6, range=9, drop="chick", sound=8)),
    "linkfly": ("Link dragonfly", "enemy_fly", "linkfly", dict(speed=1.6, points=200, range=6, stomp=True, drop="chick", sound=8)),
    "cook": ("Dumpling cook", "enemy_stand", "cook", dict(trick="lob", health=2, points=300, stomp=True, shoots=True, shot="dumpling", rate=1.8, range=9, drop="pup", sound=8)),
    "lampbat": ("Lamp bat", "enemy_stand", "lampbat", dict(trick="swoop", speed=1.6, range=5, points=200, stomp=True, drop="mouse", sound=8)),
    "battery": ("Walking battery", "enemy_walk", "battery", dict(trick="zap", speed=.5, rate=1.8, points=250, edges=True, stomp=True, drop="mouse", sound=8)),
    "urchin": ("Spiky nut", "enemy_walk", "urchin", dict(trick="zap", speed=.6, rate=1.5, points=200, edges=True, stomp=True, drop="crablet", sound=8)),
    "icer": ("Ice eye", "enemy_fly", "icer", dict(trick="orbit", speed=.6, range=3, points=300, stomp=True, shot="iceshard", drop="chick", sound=8)),
    "drillworm": ("Drill worm", "enemy_stand", "drillworm", dict(trick="leap", jump=6.5, rate=1.2, points=200, drop="mouse", sound=8)),
    "zipper": ("Zip caterpillar", "enemy_walk", "zipper", dict(speed=1.2, points=150, edges=True, stomp=True, drop="pup", sound=8)),
    "podcroak": ("Bad pod", "enemy_stand", "podcroak", dict(trick="burst", range=3, shot="ball", points=10, sound=8)),
    "baronrun": ("Baron on foot", "enemy_walk", "baronrun", dict(trick="flee", speed=2.6, range=9, points=5000, damage=0, stomp=True, sound=8)),
    # drawn large, with eight feelings: rivals in the falling gems
    **{i: (n, "enemy_stand", i, dict(points=300, health=2, stomp=True, shoots=True, shot="ball", shotSpeed=3, rate=1.8, range=9, sound=8)) for i, n in (
        ("potbig", "Flowerpot robot, large"), ("potrivet", "Riveted flowerpot robot, large"), ("turnipbig", "Spring turnip, large"))},
    # little animals that get out of broken robots
    **{i: (n, "enemy_walk", i, dict(trick="flee", speed=v, range=5, damage=0)) for i, n, v in (
        ("crablet", "Little crab", 1.2), ("mouse", "Little mouse", 1.8), ("chick", "Little chick", 1.4), ("pup", "Little pup", 1.6))},
    # seen from above
    "slime": ("Pumpkin blob", "enemy_walk", "slime", dict(speed=.5, health=2, points=100, range=3)),
    "orc": ("Lizard", "enemy_chase", "orcsoldier", dict(speed=.7, health=3, points=300, range=6)),
    "mage": ("Mage", "enemy_stand", "redmage", dict(health=3, points=400, shoots=True, aim=True, shot="fireball", shotSpeed=1.75, rate=1.8, range=8)),
    "mole": ("Otter", "enemy_walk", "mole", dict(speed=.6, health=2, points=150, range=3)),
    # shooters
    "ufo1": ("Eye drone", "enemy_fly", "ufo1", dict(speed=1.2, points=100, sound=8)),
    "ufo2": ("Moth ship", "enemy_fly", "ufo2", dict(speed=1, health=2, points=200, shoots=True, shot="ball", shotSpeed=2.5, rate=1.5, sound=8)),
    "ufo3": ("Beetle ship", "enemy_walk", "ufo3", dict(speed=.6, health=6, points=500, shoots=True, aim=True, shot="ball", shotSpeed=2, rate=1.2, sound=8)),
    "alien": ("Living pod", "enemy_fly", "alien", dict(speed=1.5, points=200, sound=8)),
    "leapfrog": ("Leaping dragon", "enemy_stand", "frog", dict(trick="leap", jump=6, rate=1.2, points=150, stomp=True)),
    "hawk": ("Diving owl", "enemy_stand", "eagle", dict(trick="swoop", speed=1.5, range=5, points=200, stomp=True)),
    "bomber": ("Walking bomb", "enemy_walk", "mine", dict(trick="burst", speed=.5, range=3, points=150, shot="ball", edges=True, sound=8)),
    "guard": ("Guarding boar", "enemy_walk", "gator", dict(trick="guard", speed=.4, points=250, stomp=True, edges=True)),
    "mine": ("Space mine", "enemy_walk", "mine", dict(speed=.4, health=3, points=150, sound=8)),
    "tank": ("Snail tank", "enemy_stand", "tank", dict(health=4, points=400, shoots=True, aim=True, shot="shell", shotSpeed=1.75, rate=1.6, range=18, sound=8)),
    "battleship": ("Angler ship", "enemy_fly", "battleship", dict(speed=1.1, health=25, points=5000, vertical=True, range=3, shoots=True, aim=True,
                                                               shot="ball", shotSpeed=2.25, rate=.7, sound=8, damage=2)),
    "punk": ("Rhino bully", "enemy_chase", "punk", dict(speed=.9, health=5, points=200, range=20)),
    # other cars and players
    "taxi": ("Taxi", "car", "taxi", dict(speed=4.3)), "viper": ("Green hot rod", "car", "viper", dict(speed=4.6)),
    "police": ("Police car", "car", "police", dict(speed=4.8)), "pickup": ("Farm pickup", "car", "pickup", dict(speed=4)),
    # for 3D races
    "coupeyellow": ("Yellow buggy", "car", "coupeyellow", dict(speed=4.7)), "coupeblue": ("Blue van", "car", "coupeblue", dict(speed=4.5)),
    "coupewhite": ("White rally car", "car", "coupewhite", dict(speed=4.3)), "coupegreen": ("Green jeep", "car", "coupegreen", dict(speed=4)),
    **{i: (n, "decoration", i, {}) for i, n in (
        ("roadtree", "Maple tree"), ("roadpalm", "Palm trees"), ("roadfir", "Fir tree"), ("roadsnowfir", "Snowy fir tree"),
        ("roaddead", "Cactus"), ("roadsign", "Bend sign"), ("roadboard", "Ice cream billboard"), ("roadhouse", "Red barn"),
        ("roadtower", "City building"), ("roadcliff", "Rock towers"), ("roadsnowman", "Snow rabbit"), ("roadfence", "Road barrier"),
        ("roadfinish", "Finish"), ("bubbletank", "Bubbling tank"), ("starsign", "Star sign"), ("arrowsign", "Arrow sign"),
        ("glowlamp", "Glowing lamp"), ("watcheyes", "Watching eyes"))},
    # they live in the background
    "gull": ("Gull", "decoration", "gull", dict(depth="mid", passes=True, speed=.75, bob=True)),
    "flock": ("Flock of birds", "decoration", "flock", dict(depth="far", passes=True, speed=.4)),
    "smallcloud": ("Small cloud", "decoration", "smallcloud", dict(depth="far", passes=True, way="left", speed=.2)),
    "farbat": ("Fluttering bat", "decoration", "farbat", dict(depth="near", passes=True, way="left", speed=.9, bob=True)),
    "butterfly": ("Butterfly", "decoration", "butterfly", dict(passes=True, speed=.3, bob=True)),
    "fireflies": ("Fireflies", "decoration", "fireflies", {}),
    "bluemate": ("Blue team", "mate", "bluefoot", dict(speed=1.3, shotSpeed=4)),
    "redrival": ("Red team", "rival", "redfoot", dict(speed=1.3, shotSpeed=4)),
    "football": ("Football", "ball", "football", {}), "puck": ("Puck", "ball", "puck", {}), "basketball": ("Basketball", "ball", "basketball", {}),
    # things
    "coin": ("Coin", "collectible", "coin", dict(points=50, sound=1)), "gem": ("Gem", "collectible", "gem", dict(points=200, sound=1)),
    "cherry": ("Cherry", "collectible", "cherry", dict(points=100, sound=1)),
    "magnetcoin": ("Magnet coin", "collectible", "coin", dict(points=50, sound=1, drift="magnet")),
    "nut": ("Golden acorn", "collectible", "acorn", dict(points=100, sound=1, own=True, show=True, drift="bob")),
    "lifegem": ("Life gem", "collectible", "gem", dict(points=100, sound=1, own=True, show=True, every=5, gives="life", amount=1)),
    "shygem": ("Shy gem", "collectible", "gem", dict(points=500, sound=1, drift="flee")),
    "key": ("Key", "key", "key", dict(points=100, sound=5)), "heart": ("Heart", "heart", "heart", dict(sound=5)),
    "flag": ("Finish", "goal", "flag", dict(sound=9)), "chest": ("Treasure chest", "goal", "chest", dict(sound=9)),
    "spring": ("Spring", "spring", "spring", dict(jump=6.5, sound=10)), "sign": ("Sign", "sign", "sign", dict(sound=10)),
    "springside": ("Side spring", "spring", "springside", dict(push=10, flat=True, sound=10)),
    "springleft": ("Side spring, left", "spring", "springside", dict(push=-10, flat=True, sound=10)),
    "springdiag": ("Slanted spring", "spring", "springdiag", dict(push=7, jump=6.5, sound=10)),
    "bumper": ("Bumper", "bumper", "bumper", dict(power=7, points=10, sound=11)),
    # big and bright, for fast games
    "ring": ("Gold ring", "collectible", "ring", dict(points=50, sound=1)),
    "bigspring": ("Big spring", "spring", "bigspring", dict(jump=7.5, sound=10)),
    "bigside": ("Big side spring", "spring", "bigside", dict(push=10, flat=True, sound=10)),
    "bigsideleft": ("Big side spring, left", "spring", "bigside", dict(push=-10, flat=True, sound=10)),
    "bigdiag": ("Big slanted spring", "spring", "bigdiag", dict(push=7, jump=6.5, sound=10)),
    "starbumper": ("Star bumper", "bumper", "starbumper", dict(power=7, points=10, sound=11)),
    "podshield": ("Shield pod", "power", "podshield", dict(gift="shield", points=100, sound=18)),
    "podstar": ("Star pod", "power", "podstar", dict(gift="star", lasts=15, points=100, sound=5)),
    "podshoes": ("Speed pod", "power", "podshoes", dict(gift="shoes", lasts=20, points=100, sound=5)),
    "podbox": ("Surprise pod", "power", "podbox", dict(gift="random", lasts=15, points=100, sound=5)),
    "podlife": ("Extra life pod", "life", "podlife", dict(points=100, sound=5)),
    "podring": ("Ten ring pod", "collectible", "podring", dict(points=100, sound=5, keys=10)),
    "roadbomb": ("Bomb on the road", "spikes", "roadbomb", {}),
    "capsule": ("Rescue capsule", "goal", "capsule", dict(sound=9, shoots=True, shot="freebirds")),
    "beacon": ("Star post", "checkpoint", "beacon", dict(sound=17)),
    "goalsign": ("Goal sign", "goal", "goalsign", dict(sound=9)),
    "hoverlift": ("Hover lift", "platform", "hoverlift", dict(speed=.6, range=3)),
    "hoverswing": ("Swinging hover lift", "platform", "hoverlift", dict(moves="swing", speed=1, range=4)),
    "hovercircle": ("Circling hover lift", "platform", "hoverlift", dict(moves="circle", speed=1, range=3)),
    "barrel": ("Barrel", "break", "barrel", dict(points=50, sound=19, drop="heart")),
    "crackblock": ("Cracked block", "break", "crackblock", dict(points=50, sound=3)),
    "dirt": ("Gear block", "break", "dirt", dict(points=10, sound=3, dig=True)),
    "gemdirt": ("Crystal block", "break", "gemdirt", dict(points=50, sound=3, dig=True, drop="gem")),
    "toolblock": ("Tool block", "break", "toolblock", dict(points=20, sound=3, dig=True, drop="coin")),
    "coinblock": ("Coin block", "break", "crackblock", dict(points=50, sound=3, drop="coin")),
    "heartblock": ("Heart block", "break", "crackblock", dict(points=50, sound=3, drop="heart")),
    "spikes": ("Moving spikes", "spikes", "spikes", dict(rate=1.1)),
    "crumble": ("Loose planks", "platform", "crumble", dict(speed=0, falls=True)),
    # machines, powers and platforms with a trick
    "fan": ("Fan", "fan", "fanup", dict(way="up", force=6, range=7)), "fanside": ("Side fan", "fan", "fanside", dict(way="right", force=3, range=7)),
    "cannon": ("Cannon", "cannon", "cannon", dict(force=11, angle=45, rate=0, sound=13)),
    "tube": ("Tube opening", "tube", "tubeend", dict(force=7, sound=6)),
    "button": ("Button", "button", "button", dict(sound=6, drop="buttondoor")), "buttondoor": ("Door for a button", "door", "door", dict(byButton=True, sound=6)),
    "gate": ("One-way gate", "gate", "gate", dict(way="right", range=0)),
    "crusher": ("Crusher", "crusher", "crusher", dict(way="down", force=5, range=4, rate=1.2, sound=3)),
    "fallspike": ("Falling spike", "trap", "fallspike", dict(range=2, sound=6)), "spear": ("Sliding spears", "trap", "spear", dict(range=5, slides=True, sound=6)),
    "seesaw": ("Seesaw", "seesaw", "seesaw", dict(force=10, sound=10)), "flipper": ("Flipper", "flipper", "flipper", dict(way="right", force=10, sound=10)),
    "bubbles": ("Air bubbles", "bubbles", "bubbles", dict(sound=5)), "bar": ("Bar to hang from", "bar", "bar", dict(way="right", range=0, speed=1.5, sound=6)),
    "shield": ("Shield", "power", "pshield", dict(gift="shield", points=100, sound=18)), "star": ("Star power", "power", "pstar", dict(gift="star", lasts=15, points=100, sound=18)),
    "shoes": ("Speed shoes", "power", "pshoes", dict(gift="shoes", lasts=20, points=100, sound=5)),
    "surprise": ("Surprise box", "power", "pbox", dict(gift="random", lasts=15, points=100, sound=5)),
    "swing": ("Swinging lift", "platform", "lift", dict(moves="swing", speed=1, range=4)), "circle": ("Circling lift", "platform", "lift", dict(moves="circle", speed=1, range=3)),
    "sinklift": ("Sinking lift", "platform", "lift", dict(moves="sink", speed=.5, range=4)),
    "waitlift": ("Lift that waits for you", "platform", "lift", dict(moves="stepon", way="right", speed=1, range=10)),
    "belt": ("Conveyor belt", "platform", "belt", dict(moves="belt", way="right", speed=1)),
    "mappoint": ("Map point", "enter", "mappoint", dict(sound=6)),
    "doorway": ("Doorway", "enter", "door", dict(sound=6)),
    "podcoil": ("Spring pod", "spring", "podcoil", dict(jump=8.5, sound=10)),
    "thrower": ("Pipe thrower", "cannon", "thrower", dict(force=11, angle=45, rate=0, sound=13)),
    "ledge": ("Rusty ledge", "platform", "ledge", dict(speed=0, falls=True)),
    "gondola": ("Chain gondola", "platform", "gondola", dict(moves="swing", speed=1, range=5)),
    "plank": ("Bridge plank", "platform", "plank", dict(moves="bridge", range=1.5)),
    "blinkblock": ("Blinking block", "platform", "blinkblock", dict(moves="blink", rate=1.5)),
    "plunger": ("Plunger spring", "spring", "plunger", dict(jump=12, charge=True, sound=10)),
    "springboard": ("Springboard", "spring", "springboard", dict(jump=9, push=4, board=True, sound=10)),
    "springboardleft": ("Springboard, to the left", "spring", "springboard", dict(jump=9, push=-4, board=True, sound=10)),
    # things to carry and throw, an animal to ride, switch blocks and secret ways out
    "stone": ("Stone to carry", "carry", "stone", dict(sound=6)),
    "jar": ("Clay jar", "carry", "jar", dict(lands="breaks", damage=1, drop="coin", sound=13)),
    "spintop": ("Spinning top", "carry", "spintop", dict(lands="slides", damage=1, force=4, sound=13)),
    "ridgeram": ("Ridge ram to ride", "mount", "ridgeram", dict(speed=2.6, jump=7, saddle=21, sound=5)),
    "swapred": ("Red switch block", "swap", "swapred", dict()), "swapblue": ("Blue switch block", "swap", "swapblue", dict(gone=True)),
    "flipbutton": ("Flip button", "button", "flipbutton", dict(does="flip", again=True, sound=6)),
    "clockbutton": ("Clock button", "button", "clockbutton", dict(does="timed", lasts=8, drop="crackblock", other="coin", sound=6)),
    "moongate": ("Secret way out", "goal", "moongate", dict(secret=True, sound=9)),
    "secretpoint": ("Secret map point", "enter", "mappoint", dict(secret=True, sound=6)),
    "rollgate": ("Roll zone", "roller", "rollgate", dict(way="right")),
    "hitbumper": ("Three-hit bumper", "bumper", "hitbumper", dict(power=7, points=10, hits=3, sound=11)),
    "log": ("Floating log", "platform", "log", dict(moves="sink", speed=.5, range=3)),
    "vent": ("Wind vent", "fan", "vent", dict(way="up", force=7, range=10)),
    "rollgateleft": ("Roll zone, to the left", "roller", "rollgate", dict(way="left")),
    # bosses
    "squeeze": ("Lord Squeeze", "boss", "squeeze", dict(speed=.8, jump=6, health=6, points=1000, stomp=True, shot="spikestar", shotSpeed=2, sound=8,
                steps=[dict(do="walk", time=2.4), dict(do="wait", time=.7), dict(do="fan", time=1.4, every=.7), dict(do="slam", time=1.8)])),
    "castle": ("Sandcastle fort", "boss", "castle", dict(speed=.7, jump=4, health=5, points=1000, stomp=True, shot="ball", shotSpeed=1.8, sound=8,
               steps=[dict(do="walk", time=2.4), dict(do="shoot", time=1.2, every=.6), dict(do="wait", time=1)])),
    "tempest": ("Storm bell", "boss", "tempest", dict(flies=True, speed=1.1, jump=4, health=6, points=1000, stomp=True, shot="zap", shotSpeed=2, sound=8,
                steps=[dict(do="hover", time=2), dict(do="bolt", time=1.4, every=.45), dict(do="spin", time=2.6), dict(do="pull", time=1.6), dict(do="charge", time=1), dict(do="wait", time=1.2)])),
    "furnace": ("Old Furnace", "boss", "furnace", dict(speed=.6, jump=4, health=7, points=1000, stomp=True, shot="flame", shotSpeed=2, sound=8,
                steps=[dict(do="walk", time=2), dict(do="rain", time=1.8, every=.6), dict(do="wait", time=.8), dict(do="beam", time=1.8, every=.6), dict(do="charge", time=.8)])),
    "digger": ("Old Digger", "boss", "digger", dict(speed=.9, jump=5, health=6, points=1000, stomp=True, shot="spikestar", shotSpeed=2, sound=8,
               steps=[dict(do="walk", time=2.2), dict(do="rain", time=1.4, every=.7), dict(do="dig", time=2.8), dict(do="wait", time=1), dict(do="charge", time=.9), dict(do="wait", time=.8)])),
    "bullcar": ("Bull car", "boss", "bullcar", dict(speed=1.4, jump=6, health=5, points=1000, stomp=True, shot="missile", shotSpeed=2.5, sound=8,
                steps=[dict(do="walk", time=1.5), dict(do="wait", time=.5), dict(do="charge", time=1), dict(do="wait", time=.8), dict(do="slam", time=1.5), dict(do="shoot", time=1.6, every=.8), dict(do="wait", time=.7)])),
    "tinpango": ("Tin Pango", "boss", "tinpango", dict(speed=1.2, jump=6, health=6, points=1000, stomp=True, shot="spikestar", shotSpeed=2, sound=8,
                 steps=[dict(do="walk", time=1.6), dict(do="charge", time=.9), dict(do="wait", time=1), dict(do="jump", time=1.4), dict(do="shoot", time=1, every=.5), dict(do="wait", time=.8)])),
    "stovebaron": ("Stove Baron", "boss", "stovebaron", dict(speed=.9, jump=5, health=10, points=2000, shot="flame", shotSpeed=2, sound=8, lastboss=True,
        steps=[{"do": "walk", "time": 2}, {"do": "wait", "time": .6}, {"do": "slam", "time": 1.4}, {"do": "wait", "time": 1}, {"do": "charge", "time": .9},
               {"do": "wait", "time": 1}, {"do": "fan", "time": .8}, {"do": "jump", "time": 1.2}])),
    "croak": ("Baron Croak", "boss", "croak", dict(speed=1, jump=5, health=8, points=1000, stomp=True, drop="baronrun", shot="spikestar", shotSpeed=2, sound=8,
              steps=[dict(do="walk", time=2), dict(do="jump", time=1.5), dict(do="shoot", time=1.6, every=.6), dict(do="slam", time=1.8), dict(do="spin", time=2.4), dict(do="charge", time=1), dict(do="fan", time=1.4, every=.8), dict(do="wait", time=.8)])),
    "warmech": ("Samurai mech", "boss", "mech", dict(speed=.8, jump=4, health=12, points=5000, stomp=True, lastboss=True, shot="ball", shotSpeed=2, sound=8,
                steps=[dict(do="walk", time=2), dict(do="shoot", time=2, every=.6), dict(do="jump", time=1.5), dict(do="fan", time=1.5, every=.8)])),
    "titan": ("Cyclops walker", "boss", "biped", dict(speed=.7, jump=5, health=14, points=5000, stomp=True, lastboss=True, shot="ball", shotSpeed=2.2, sound=8,
              steps=[dict(do="walk", time=2), dict(do="jump", time=1.6), dict(do="jump", time=1.6), dict(do="fan", time=1.6, every=.8), dict(do="wait", time=.8)])),
    "firedemon": ("Raven lord", "boss", "demon", dict(speed=.9, health=10, points=5000, stomp=True, flies=True, lastboss=True, shot="fireball", shotSpeed=2, sound=8,
                  steps=[dict(do="hover", time=2), dict(do="jump", time=1.4), dict(do="fan", time=1.6, every=.8), dict(do="vanish", time=1), dict(do="rain", time=2, every=.4)])),
    "skull": ("Cat skull", "boss", "fireskull", dict(speed=1, health=8, points=5000, stomp=True, flies=True, lastboss=True, shot="fireball", shotSpeed=2, sound=8,
              steps=[dict(do="walk", time=2), dict(do="wait", time=.7), dict(do="charge", time=1), dict(do="rain", time=2.5, every=.35)])),
    "beast": ("Frost ram", "boss", "hellbeast", dict(speed=.9, jump=4.5, health=12, points=5000, stomp=True, lastboss=True, shot="ball", shotSpeed=2.2, sound=8,
              steps=[dict(do="walk", time=1.5), dict(do="charge", time=1.2), dict(do="shoot", time=1.5, every=.5), dict(do="jump", time=1.5)])),
    "angelboss": ("Sky serpent", "boss", "angel", dict(speed=1, health=10, points=5000, stomp=True, flies=True, lastboss=True, shot="ball", shotSpeed=2.2, sound=8,
                  steps=[dict(do="hover", time=2), dict(do="shoot", time=2, every=.5), dict(do="vanish", time=.8), dict(do="fan", time=1.6, every=.7)])),
    "warship": ("Angler warship", "boss", "battleship", dict(speed=1, health=30, points=10000, flies=True, lastboss=True, shot="ball", shotSpeed=2.5, sound=8,
                steps=[dict(do="hover", time=2), dict(do="fan", time=2, every=.7), dict(do="shoot", time=2, every=.35), dict(do="spawn", time=1.5, obj="ufo1"), dict(do="wait", time=.7)])),
    "steelbird": ("Fly raider", "boss", "steeleagle", dict(speed=1.1, health=30, points=10000, flies=True, lastboss=True, shot="ball", shotSpeed=2.5, sound=8,
                  steps=[dict(do="hover", time=2), dict(do="fan", time=2, every=.7), dict(do="charge", time=1.6), dict(do="shoot", time=2, every=.35)])),
    "bellbomber": ("Storm bell, bomber", "boss", "tempest", dict(flies=True, speed=1.1, jump=4, health=8, points=1500, stomp=True, shot="zap", shotSpeed=1.5, sound=8,
        steps=[dict(do="bombs", time=4, every=.5), dict(do="wait", time=1.4), dict(do="ring", time=1.5, every=.75), dict(do="hover", time=2), dict(do="bombs", time=3, every=.3, when="under")])),
    "diggerwreck": ("Old Digger, armoured", "boss", "digger", dict(speed=.9, jump=5, health=6, points=2000, stomp=True, guarded=True, shot="spikestar", shotSpeed=2, sound=8,
        steps=[dict(do="chain", time=3.5), dict(do="wait", time=2, open=True), dict(do="quake", time=2.5, every=.4), dict(do="wait", time=1.6, open=True),
               dict(do="drop", time=2.5, when="under"), dict(do="wait", time=2, open=True, when="under")])),
    "furnacehalves": ("Old Furnace, two halves", "boss", "furnace", dict(speed=.8, jump=4, health=8, points=2000, stomp=True, shot="flame", shotSpeed=2, sound=8,
        steps=[dict(do="walk", time=2.4, when="over"), dict(do="shoot", time=2, every=.7, when="over"), dict(do="wait", time=1.4), dict(do="dash", time=2.4, when="under"),
               dict(do="ring", time=1.4, every=.7, when="under"), dict(do="drop", time=2.4, when="under")])),
    "squeezehop": ("Lord Squeeze, fountain", "boss", "squeeze", dict(speed=.8, jump=6, health=7, points=1500, stomp=True, shot="spikestar", shotSpeed=2, sound=8,
        steps=[dict(do="own", time=3, every=.8, go="hop", pace=3, shots=4, aim="up", spread=20, fast=4, falls=True), dict(do="wait", time=1.4), dict(do="dash", time=2.4), dict(do="wait", time=1),
               dict(do="own", time=2.4, every=.9, go="away", pace=1, shots=3, aim="player", spread=15, fast=2, falls=False, when="under")])),
    "door": ("Door", "door", "door", dict(sound=6)), "lift": ("Lift", "platform", "lift", dict(speed=.6, range=3)),
    "elevator": ("Elevator", "platform", "lift", dict(speed=.6, range=3, vertical=True)),
    "life": ("Golden acorn", "life", "acorn", dict(points=100, sound=5)),
    "shop": ("Shop", "shop", "shop", dict(sound=5)),
    "sword_": ("Sword", "item", "sword", dict(points=200, sound=5, gives="weapon")),
    "boots": ("Winged boots", "item", "boots", dict(points=200, sound=5, gives="doublejump")),
    "claws": ("Pickaxe", "item", "pickaxe", dict(points=200, sound=5, gives="walljump")),
    "hookitem": ("Grappling hook", "item", "hook", dict(points=200, sound=5, gives="hook")),
    "herb": ("Herb", "collectible", "herb", dict(points=20, sound=5, own=True)), "net": ("Net", "collectible", "net", dict(points=20, sound=5, own=True)),
    "letter": ("Letter", "item", "letter", dict(points=100, sound=5)), "acorn_": ("Acorn", "item", "acorn", dict(points=100, sound=5)),
    "bomb": ("Bomb", "item", "bomb", dict(points=100, sound=5)),
    "power": ("Fire power", "weapon", "power", dict(points=200, sound=5)),
    "checkpoint": ("Checkpoint", "checkpoint", "lever", dict(sound=17)),
    "axe": ("Axe", "item", "axe", dict(points=200, sound=5)), "glove": ("Strong glove", "item", "glove", dict(points=200, sound=5)),
    "raft": ("Raft", "item", "raftitem", dict(points=200, sound=5, gives="raft", shot="raft")),
    "drybush": ("Dry bush", "break", "drybush", dict(sound=3, points=0, opener="axe")),
    "roundrock": ("Round rock", "block", "roundrock", dict(sound=19, opener="glove")),
    "crate": ("Crate", "block", "crate", dict(sound=19)), "spot": ("Marked spot", "spot", "spot", {}),
    "villager": ("Villager", "sign", "villager", dict(sound=7)), "woman": ("Woman", "sign", "woman", dict(sound=7)),
    "sage": ("Sage", "sign", "sage", dict(sound=7)), "captain": ("Captain", "sign", "captain", dict(sound=7)), "girl": ("Girl", "decoration", "girl", {}),
    "detective": ("Crow detective", "player", "detective", dict(speed=1.6, jump=3.9, health=4, shoots=True, shot="bullet", shotSpeed=6, rate=.3, range=14)),
    # large figures for fights
    **{i: (n, "player", i, dict(speed=1.6, jump=3, health=10)) for i, n in (
        ("biggunner", "Gecko fighter"), ("bigmarine", "Fishbowl fighter"), ("bigdetective", "Crow fighter"))},
    **{i: (n, "enemy_chase", i, dict(speed=1.1, jump=3, health=8, points=1000, range=20)) for i, n in (
        ("bigdrone", "Wasp fighter"), ("bigcop", "Mantis fighter"), ("bigtank", "Snail fighter"),
        ("bigturret", "Ladybird fighter"), ("bigalienfly", "Moth fighter"))},
    "medkit": ("First aid box", "collectible", "medkit", dict(points=100, sound=5, own=True, gives="heal", amount=4)),
    "energycell": ("Energy cell", "collectible", "energycell", dict(points=100, sound=5, own=True, gives="heal", amount=1)),
    "extralife": ("Gecko extra life", "collectible", "extralife", dict(points=100, sound=5, own=True, gives="life", amount=1)),
    "starcoin": ("Star coin", "collectible", "starcoin", dict(points=1000, sound=5, own=True)),
    "ammobox": ("Ammo crate", "weapon", "ammobox", dict(points=200, sound=5)),
    "gatling": ("Gatling gun", "enemy_stand", "gatling", dict(health=3, points=400, shoots=True, shot="tracer", shotSpeed=3, rate=1.4, range=10, sound=8)),
    "rhinoboss": ("Cyber rhino", "boss", "rhinoboss", dict(speed=1, jump=4.5, health=12, points=3000, stomp=True, shot="rhinoshot", shotSpeed=3, sound=8,
                  steps=[dict(do="walk", time=1.6), dict(do="shoot", time=1.6, every=.8), dict(do="wait", time=.8), dict(do="charge", time=1.1),
                         dict(do="wait", time=.9), dict(do="jump", time=1.2), dict(do="shoot", time=.8, every=.8), dict(do="wait", time=.6)])),
    "bigrhino": ("Rhino fighter", "enemy_chase", "rhinoboss", dict(speed=1, jump=3, health=12, points=1500, range=20)),
    # under water, and in shooters
    "puffer": ("Pufferfish", "enemy_fly", "fish", dict(trick="burst", speed=.5, range=3, points=150, shot="spikestar", sound=8)),
    "squid": ("Arrow squid", "enemy_fly", "dartfish", dict(trick="swoop", speed=1.8, range=7, points=200, stomp=True, sound=8)),
    "nautilus": ("Nautilus", "boss", "bigfish", dict(speed=.9, health=12, points=5000, stomp=True, flies=True, lastboss=True, shot="ball", shotSpeed=2, sound=8,
                 steps=[dict(do="hover", time=2), dict(do="ring", time=1.6, every=.8), dict(do="wait", time=.8), dict(do="pull", time=1.6), dict(do="dash", time=2),
                        dict(do="spawn", time=1.2, obj="squid"), dict(do="fan", time=1.6, every=.8), dict(do="wait", time=1), dict(do="ring", time=1.6, every=.4, when="under")])),
    # ice hockey
    "blueskater": ("Blue koala on skates", "player", "blueskater", dict(speed=1.6, shotSpeed=4.5)),
    "blueice": ("Blue ice team", "mate", "blueskater", dict(speed=1.3, shotSpeed=4)),
    "redice": ("Red ice team", "rival", "redskater", dict(speed=1.3, shotSpeed=4)),
    # stairs between the floors of a maze, and things to wear in turn-based battles
    "stairsdown": ("Stairs down", "enter", "stairsdown", dict(sound=6, flat=True)), "stairsup": ("Stairs up", "enter", "stairsup", dict(sound=6, flat=True)),
    "chainvest": ("Chain vest", "item", "chainvest", dict(points=100, sound=5)), "staff": ("Oak staff", "item", "staff", dict(points=100, sound=5)),
    "charm": ("Leaf charm", "item", "charm", dict(points=100, sound=5)),
    "lightleaf": ("Light leaf", "power", "charm", dict(gift="own", leaps=125, weighs=50, lasts=20, points=100, sound=18)),
    "flyboots": ("Flying boots", "power", "boots", dict(gift="own", jet=True, lasts=10, points=100, sound=18)),
    # long arms (engine/arms.h)
    "lemur": ("Limbo the lemur", "player", "lemur", dict(speed=1.75, jump=3.6, health=4, longarms=True, shot="longhands")),
    "star": ("Star to swing round", "bar", "starknob", dict(way="right", range=0, speed=1.5, sound=6)),
    "crate2": ("Crate to break", "break", "crate", dict(sound=3, points=50)),
    "bloomer": ("Grumpy bloom", "enemy_walk", "bloomer", dict(trick="zap", speed=.5, rate=1.8, points=200, edges=True, stomp=True, sound=8)),
    "turnip": ("Spring turnip", "enemy_stand", "turnip", dict(trick="leap", jump=5, rate=1.2, points=150, stomp=True, sound=8)),
    "lampfly": ("Lantern fly", "enemy_fly", "lampfly", dict(speed=1.1, points=200, range=5, stomp=True, sound=8)),
}


class Kit:
    """Collects the parts of one project."""

    def __init__(self):
        self.palettes, self.sprites, self.pictures, self.objects, self.walls = [], [], [], [], {}
        self.tiles = [{"name": "Empty", "type": "empty", "px": "0" * 256, "pal": 0}]
        self._sprite, self._object, self._theme, self._picture = {}, {}, {}, {}

    def pal(self, row):
        row = (list(row) + ["#000000"] * 16)[:16]
        if row not in self.palettes:
            self.palettes.append(row)
        return self.palettes.index(row)

    def sprite(self, id):
        if id not in self._sprite:
            s = data()["sprites"][id]
            self._sprite[id] = len(self.sprites)
            q = {"name": s["name"], "pal": self.pal(s["pal"]), "speed": s["speed"], "w": s["w"], "h": s["h"],
                 "frames": copy.deepcopy(s["frames"]), "lib": id}
            if s.get("box"):
                q["box"] = s["box"]
            self.sprites.append(q)
        return self._sprite[id]

    def object(self, id, **change):
        """The number of an object of the catalog, added when it is not there yet."""
        if id not in self._object:
            name, kind, sprite, props = CATALOG[id]
            o = {"name": name, "kind": kind, "sprite": self.sprite(sprite), "speed": 1, "jump": 3.5, "health": 1, "damage": 1,
                 "points": 0, "range": 0, "rate": 1, "shot": -1, "shotSpeed": 3, "sound": -1, "keys": 1, "shoots": False, "lib": id}
            o.update(props)
            o.update(change)
            if isinstance(o["shot"], str):
                o["shot"] = self.sprite(o["shot"])
            self._object[id] = len(self.objects)
            self.objects.append(o)
            for key in ("drop", "other", "opener"):
                if isinstance(o.get(key), str):
                    o[key] = self.object(o[key])
            o_steps = copy.deepcopy(o.get("steps") or [])
            for s in o_steps:
                if isinstance(s.get("obj"), str):
                    s["obj"] = self.object(s["obj"])
            if o_steps:
                o["steps"] = o_steps
        return self._object[id]

    def thing(self, id, x, y, **k):
        return dict({"o": self.object(id), "x": x, "y": y}, **k)

    def theme(self, id):
        if id not in self._theme:
            self._theme[id] = Theme(self, id)
        return self._theme[id]

    def picture(self, id):
        if id not in self._picture:
            p = data()["pictures"][id]
            self._picture[id] = len(self.pictures)
            self.pictures.append({"name": p["name"], "w": p["w"], "h": p["h"], "px": p["px"], "pal": self.pal(p["pal"]),
                                  "strips": p.get("strips") or [], "falls": p.get("falls") or [], "sky": p.get("sky"), "lib": id})
        return self._picture[id]


class Theme:
    """One set of tiles inside a kit. role -> tile number, with other versions of the same role in more."""

    def __init__(self, kit, id):
        t = data()["themes"][id]
        self.id, self.role, self.more, self.first = id, {}, {}, len(kit.tiles)
        pal = kit.pal(t["pal"])
        for i, r in enumerate(t["tiles"]):
            role, n = r["role"], self.first + i
            self.role[role] = n
            base = role[:-1] if role[-1:] in "bcdefgh" and role[:-1] in self.role and role[:-1][1:].isdigit() else role
            self.more.setdefault(base, []).append(n)
            kit.tiles.append({"name": "%s: %s" % (t["name"], title(role)), "type": r["type"], "px": r["px"], "pal": pal,
                              "theme": id, "role": role})
            if t.get("wall") and (r.get("mask") or r.get("drop")):       # a piece of a big wall: see dress.py
                kit.tiles[-1].update({k: r[k] for k in ("mask", "drop") if r.get(k)}, wall=id)
                kit.walls[id] = t["wall"]
        self.wall = bool(t.get("wall"))
        self.stamps = {k: [[None if v is None else self.first + v for v in row] for row in rows] for k, rows in t["stamps"].items()}

    def pick(self, role, x=0, y=0):
        """A tile for the role; roles with several versions take turns. Eight versions make one big picture, 4 x 2 tiles,
        and every other row of pictures is moved half a picture to the side."""
        m = self.more.get(role) or [self.role[role]]
        return m[(x + y // 2 * 2) % 4 + y % 2 * 4] if len(m) == 8 else m[(x + 3 * y) % len(m)]


DEEP = ("Fossil", "Crystals", "Carving", "Gear", "Windows", "Ore vein", "Old bones", "Fern print")      # solid pictures for inside the ground


def title(role):
    if role in NAMES:
        return NAMES[role]
    if role[-1:] == "u" and role[:-1] in NAMES:
        return NAMES[role[:-1]] + " (under)"
    head = re.sub(r"\d+[b-h]?$", "", role)
    return NAMES.get(head, head) + " " + role[len(head):] if head else role


def mask(at, x, y):
    """Which neighbours are of the same kind: 1 above, 2 right, 4 below, 8 left."""
    return at(x, y - 1) | at(x + 1, y) << 1 | at(x, y + 1) << 2 | at(x - 1, y) << 3


def paint(theme, rows, legend=None):
    """Letters to tiles. # ground, ~ water, : path, % cliff get their edges by themselves."""
    h, w = len(rows), max(map(len, rows))
    rows = [r.ljust(w) for r in rows]
    family = {"#": "g", "~": "w", ":": "p", "%": "m"}
    single = {" ": None, "=": "plank", "H": "ladder", "^": "spikes", "B": "block", "C": "crate", ",": "grass", ";": "grass2",
              "F": "floor", "o": "rock"}
    single.update(legend or {})
    out = []
    for y in range(h):
        for x in range(w):
            c = rows[y][x]
            if c in family:
                at = lambda a, b: int(rows[max(0, min(h - 1, b))][max(0, min(w - 1, a))] == c)
                out.append(theme.pick("%s%d" % (family[c], mask(at, x, y)), x, y))
            else:
                r = single.get(c, single[" "])
                out.append(theme.role.get(r, 0) if r else 0)
    return out


def stamp(theme, m, w, name, x, bottom, over=(0,)):
    """Draws a bigger picture with its lowest row on `bottom`; only on empty cells."""
    rows = theme.stamps.get(name)
    if not rows:
        return False
    for dy, row in enumerate(rows):
        for dx, t in enumerate(row):
            y, cx = bottom - len(rows) + 1 + dy, x + dx
            if t is not None and 0 <= cx < w and 0 <= y < len(m) // w and (over is None or m[y * w + cx] in over):
                m[y * w + cx] = t
    return True


class Course:
    """Builds a level seen from the side, piece by piece, from left to right."""

    coin = "coin"           # what coins() and loop() lay out

    def __init__(self, kit, theme, h=20, floor=15, seed=1, carve=None):
        self.kit, self.t, self.h, self.floor = kit, kit.theme(theme), h, floor
        self.solid, self.tile, self.decor, self.things = set(), {}, [], []
        self.x = self.at = 0
        self.pools, self.caves, self.thick, self.hung = [], [], None, []
        self.rings = []                          # the top left corner of every loop
        self.high, self.rail, self.thin, self.holes, self.deck = 0, set(), False, [], []
        self.without = ()                        # solid pictures this level does not use
        self.random = random.Random(seed)
        self.carve, self.seed = carve, seed      # "in": the whole level is ground with rooms cut out of it, "out": the same under an open sky
        self.big = self.t.wall or "g15h" in self.t.role         # ground with big patterns: thick masses, loops built into them

    def _column(self, top):
        for y in range(top - self.high, top):    # a tunnel is cut out of what is there
            self.solid.discard((self.x, y))
            self.tile.pop((self.x, y), None)
        if self.high:
            self.deck.append((self.x, top))
        if self.thin:
            self.rail |= {(self.x, y) for y in range(top, top + self.thick)}
        for y in range(top, min(self.h, top + (self.thick or self.h))):
            self.solid.add((self.x, y))
        self.x += 1

    def flat(self, n, boost=()):
        self.at = self.x
        for i in range(n):
            if i in boost:
                self.tile[self.x, self.floor] = "boost"
            self._column(self.floor)
        return self

    def _slope(self, roles, up):
        if up:
            self.floor -= 1
        for r in roles:
            self.tile[self.x, self.floor] = r
            self.tile[self.x, self.floor + 1] = r + "u"
            self._column(self.floor)
        if not up:
            self.floor += 1

    def hill(self, n):
        """A gentle slope, n tiles up or -n down."""
        self.at = self.x
        for _ in range(abs(n)):
            self._slope(("up1", "up2") if n > 0 else ("dn1", "dn2"), n > 0)
        return self

    def steep(self, n):
        self.at = self.x
        for _ in range(abs(n)):
            self._slope(("su",) if n > 0 else ("sd",), n > 0)
        return self

    def step(self, up):
        self.floor -= up
        return self

    def gap(self, n, spikes=False):
        self.at = self.x
        for _ in range(n):
            if spikes:
                self.tile[self.x, self.floor + 1] = "spikes"
                for y in range(self.floor + 2, self.h):
                    self.solid.add((self.x, y))
            elif self.high:                      # in a tunnel: a hole down to what is built below it later
                self.solid -= {(self.x, y) for y in range(self.floor - self.high, self.h)}
            self.x += 1
        return self

    def loop(self, coins=True):
        plain = self.t.role.get("g15")
        rows = self._loops()[1]
        w, h = len(rows[0]), len(rows)
        if plain is not None and self.kit.tiles[plain].get("mask"):  # the same piece of the pattern round every loop saves video memory
            self.flat((4 * ((self.floor - h) // 4 % 2) - self.x) % 8)
        self.flat(w)
        self.rings.append((self.at, self.floor - h))
        for dy, row in enumerate(rows):
            for dx, t in enumerate(row):
                if t == plain:                   # the rock around the ring
                    self.solid.add((self.at + dx, self.floor - h + dy))
                elif t is not None:
                    self.tile[self.at + dx, self.floor - h + dy] = t
        r = w / 2 - 2.6
        for k in range(8) if coins else ():      # a ring of coins inside the ring
            a = math.pi * (k + .5) / 4
            self.things.append(self.kit.thing(self.coin, round(self.at + w / 2 - .5 + r * math.cos(a)), round(self.floor - h / 2 + r * math.sin(a))))
        return self

    def _shape(self, name, top, wall=None):
        """One of the big curved pieces, with its top row on `top` and solid ground below. wall = (column, its top)"""
        self.at = self.x
        rows = self.t.stamps[name]
        for dx in range(len(rows[0])):
            first = next(i for i, r in enumerate(rows) if r[dx] is not None)
            for i in range(first, len(rows)):
                if rows[i][dx] not in (None, self.t.role.get("g15")):
                    self.tile[self.x, top + i] = rows[i][dx]
            self._column(wall[1] if wall and wall[0] == dx else top + first)
        return self

    def wave(self, n):
        """Soft S-shaped hills, three tiles high and eight long: n up or -n down."""
        x = self.x
        for _ in range(abs(n)):
            self._shape("Hill up" if n > 0 else "Hill down", self.floor - 3 if n > 0 else self.floor)
            self.floor += -3 if n > 0 else 3
        self.at = x
        return self

    def dip(self, n=1):
        x = self.x
        for _ in range(n):
            self._shape("Dip", self.floor)
        self.at = x
        return self

    def pipe(self, n):
        """A quarter pipe: from the floor up a wall to a ledge n (6 or more) tiles higher, or down from one with -n."""
        if n > 0:
            self._shape("Pipe right", self.floor - 5, (5, self.floor - n))
            self.floor -= n
        else:
            top, self.floor = self.floor, self.floor - n
            self._shape("Pipe left", self.floor - 5, (0, top))
        return self

    def bridge(self, n):
        self.gap(n)
        return self.row("plank", 0, 0, n)

    def ramp(self):
        """A short jump."""
        self.hill(1).steep(2)
        self.floor += 3
        return self

    def row(self, role, dx, up, n=1, down=1):
        """n tiles in a row, `up` tiles above the ground, seen from the start of the last piece."""
        for i in range(n):
            for k in range(down):
                self.tile[self.at + dx + i, self.floor - up + k] = role
        return self

    def island(self, dx, up, n, down=1):
        """Ground that hangs in the air."""
        for i in range(n):
            for k in range(down):
                self.solid.add((self.at + dx + i, self.floor - up + k))
        return self

    def put(self, id, dx, up=1, **k):
        self.things.append(self.kit.thing(id, self.at + dx, self.floor - up, **k))
        return self

    def coins(self, dx, up=1, n=3, gap=1, id=None):
        for i in range(n):
            self.put(id or self.coin, dx + i * gap, up)
        return self

    def mark(self):
        """Remembers this place, for a road above what comes next."""
        return self.x, self.floor

    @contextlib.contextmanager
    def over(self, mark):
        """Builds from a remembered place: with c.over(m): c.island(...)"""
        keep = self.at, self.floor
        self.at, self.floor = mark
        yield self
        self.at, self.floor = keep

    @contextlib.contextmanager
    def road(self, mark, thick=3):
        """A second road from a remembered place, `thick` tiles deep, with air below: flat, wave, gap, loop... all work on it.
        Build the low road first; the level goes on from the end of that one."""
        keep = self.x, self.at, self.floor
        (self.x, self.floor), self.at, self.thick = mark, mark[0], thick
        yield self
        self.x, self.at, self.floor = keep
        self.thick = None

    @contextlib.contextmanager
    def tunnel(self, mark, down=14, high=8, dx=0):
        """A road inside the ground, `down` tiles below a remembered place and dx tiles on, with `high` tiles of air cut out over it.
        Build the road on top first: its gaps become the ways in, and where it steps down to the same floor the tunnel comes out."""
        keep = self.x, self.at, self.floor
        self.x, self.floor, self.high = mark[0] + dx, mark[1] + down, high
        self.at, start = self.x, self.x
        yield self
        if not self.carve:
            self.caves.append((start, self.x))
        self.x, self.at, self.floor = keep
        self.high = 0

    @contextlib.contextmanager
    def rails(self, mark):
        """A thin road that hangs free in the air and stays thin."""
        with self.road(mark, 2):
            self.thin = True
            yield self
            self.thin = False

    def windows(self, dx, up, n=3, w=2, h=3):
        """Small holes in a row in thick ground, with the dark wall behind them."""
        for i in range(n):
            self.holes.append((self.at + dx + i * (w + 1), self.floor - up, w, h))
        return self

    def cave(self, mark, dx=0, end=0):
        """A dark wall behind everything that has a roof, from a remembered place to here (dx in from the start, end from the end)."""
        self.caves.append((mark[0] + dx, self.x - end))
        return self

    def pool(self, mark, up=0, role="water", top="wtop"):
        """Water (or "hot", "hottop") from a remembered place to here, with its surface `up` tiles above the ground there."""
        self.pools.append((mark[0], self.x, mark[1] - up, role, top))
        return self

    def _wet(self, tile, water, word=None, like=None):
        """The same tile with water, or the wall of a cave, behind it. like: works as that tile does."""
        tiles = self.kit.tiles
        a, b = tiles[tile], tiles[water]
        if like:
            a = dict(a, type=b["type"])
        word = word or b["name"].split(": ")[-1].lower()
        none = "0" * 256                         # mask: where the big pattern of the wall shows
        see, dark = a.get("mask") or none, b.get("mask") or none
        px = "".join(q if q != "0" or s != "0" else z for q, s, z in zip(a["px"], see, b["px"]))
        see = "".join(s if q != "0" or s != "0" else z for q, s, z in zip(a["px"], see, dark))
        if px == a["px"] and see == (a.get("mask") or none):
            return tile
        if see != none:
            a = dict(a, mask=see, wall=a.get("wall") or b.get("wall"))
        for i, t in enumerate(tiles):
            if t["px"] == px and (t.get("mask") or none) == see and t.get("drop") == a.get("drop") and t["type"] == a["type"] and t["pal"] == a["pal"]:
                return i
        tiles.append(dict(a, name=a["name"] + " in " + word, px=px, role=a["role"] + "~"))
        return len(tiles) - 1

    def scenery(self, name, dx):
        self.decor.append((name, self.at + dx, self.floor - 1))
        return self

    def hang(self, name, dx, up=0, n=0):
        """Scenery that hangs from a roof `up` tiles above the ground: a vine n tiles long, or a waterfall (n = 0) down to what is below.
        The first row is the top, the last the end, and the middle row goes on between them."""
        self.hung.append((name, self.at + dx, self.floor - up, n))
        return self

    def _loops(self):
        """The top left corner of every loop, and the ring itself: a loop in a block has 3 tiles more at its sides and one on top."""
        rows = self.t.stamps.get("Loop") or [[]]
        if len(rows[0]) != 20:
            return self.rings, rows
        rock, plain = self._rock(), self.t.role["g15"]
        return self.rings, [[plain if v in rock else v for v in r[3:17]] for r in rows[1:]]

    def _rock(self):
        """The tiles of a loop that are ordinary ground."""
        return {n for r, n in self.t.role.items() if r[0] == "g" and r[1:].isdigit()}

    def _masses(self, w):
        """Roads in the air become heavy blocks with stepped undersides, and loops get a frame of ground around them."""
        h, clear = self.h, 7
        tiles = {c for c, r in self.tile.items() if c not in self.solid}
        keep = {(x + i, y + j) for x, y in tiles for i in range(-1, 2) for j in range(-3, 4)}
        for t in self.things:
            keep |= {(t["x"] + i, t["y"] + j) for i in range(-2, 3) for j in range(-3, 3)}
        found, rows = self._loops()
        wide = len(rows[0])
        side = 6 if wide == 10 else next((j for j, r in enumerate(rows) if r[0] is None or self.kit.tiles[r[0]]["type"] != "solid"), 6)     # below this the ring is open to the sides
        ring = set()
        for lx, ly in found:                     # the loop itself, and the room inside it
            cells = {(lx + i, ly + j) for j, r in enumerate(rows) for i, t in enumerate(r) if t is not None}
            room = {(lx + i, ly + j) for j, r in enumerate(rows) for i in range(len(r))
                    if any(t is not None for t in r[:i + 1]) and any(t is not None for t in r[i:])}
            ring |= room
            keep -= {(lx + i, ly + j) for i in range(-3, wide + 3) for j in range(-3, side)}
            block = self.t.stamps["Loop"]
            if len(block[0]) == 20:              # the block around it
                rock = self._rock()
                for j, r in enumerate(block):
                    for i, t in enumerate(r):
                        c = lx + i - 3, ly + j - 1
                        if t is None or c in room or c in self.solid or c in self.tile or not 0 <= c[0] < w or c[1] < 0 or any(
                                a <= c[0] < a + 14 and b <= c[1] < b + 13 for a, b in found):
                            continue
                        if t in rock:
                            self.solid.add(c)
                        else:
                            self.tile[c] = t
                continue
            oldrings.build_in(self, lx, ly, rows, side, w)
        if self.carve:
            return self._carve(w, found, rows, ring, keep, side)
        lay = {}                                 # column -> [top, bottom] of every mass in it
        for x in range(w):
            ys = sorted(y for y in range(h) if (x, y) in self.solid)
            for y in ys:
                if x in lay and lay[x][-1][1] == y - 1:
                    lay[x][-1][1] = y
                else:
                    lay.setdefault(x, []).append([y, y])
        plan = {}
        for x in lay:
            for top, low in lay[x]:
                if low >= h - 1 or (x, low) in self.rail:
                    continue
                gone = lambda s: next((e for e in range(1, 9) if 0 <= x + s * e < w and
                                       not any((x + s * e, y) in self.solid for y in range(top - 2, low + 3))), 9)
                e = min(gone(-1), gone(1))       # how far to the nearest end
                goal = low
                floor = next((y for y in range(low + 1, h) if (x, y) in self.solid or (x, y) in ring), h + clear)
                while goal - top < 2 + e and goal + 1 < h and (x, goal + 1) not in ring and (x, goal + 1) not in keep and floor - goal - 1 > clear:
                    goal += 1
                plan[x, low] = goal
        for (x, low), goal in plan.items():      # steps two tiles wide, never lower than the neighbours allow
            pair = [g for (a, b), g in plan.items() if a // 2 == x // 2 and abs(b - low) < 4]
            for y in range(low + 1, min(pair) + 1):
                self.solid.add((x, y))

    def _carve(self, w, found, rows, ring, keep, side):
        """All that no road needs becomes ground: rooms with flat roofs in steps, shafts where the roads end, loops set into the rock."""
        h, solid = self.h, self.solid
        air = {c for c in keep | ring if c not in solid}
        high = lambda x, top: 9 + ((x // 7) * 7919 + (top // 6) * 104729 + self.seed * 31) % 5
        looped = {(lx + i, ly + len(rows)) for lx, ly in found for i in range(len(rows[0]))}
        tops = [(x, y) for x, y in solid if (x, y - 1) not in solid and 0 <= x < w]
        near = {}
        for x, y in tops:                        # one height for all the roof over seven columns
            near.setdefault(x // 7, []).append(y)
        jump = {}
        for t in self.things:
            if self.kit.objects[t["o"]].get("kind") in ("spring", "dspring"):
                jump[t["x"]] = t["y"]
        def clear(x, y, low=h):
            while y < low and (x, y) not in solid and self.tile.get((x, y)) is None:
                air.add((x, y))
                y += 1
        for x, y in tops:
            if (x, y) in looped:
                for i in range(1, 5):
                    air.add((x, y - i))
                continue
            top = min(q for q in near[x // 7] if abs(q - y) < 5) - high(x, y)
            if any(abs(x - a) < 9 and -3 < y - b < 9 for a, b in jump.items()):
                top = min(top, y - 21)
            for q in range(y - 1, max(-1, top - 1), -1):
                if (x, q) in solid:
                    break
                air.add((x, q))
            for side in (-1, 1):                 # a road that ends: a shaft beside it
                if not any((x + side, y + i) in solid for i in range(-3, 3)) and not any((x + side, y + i) in self.tile for i in range(-1, 2)):
                    for i in range(1, 8):
                        if (x + i * side, y - 2) in solid:
                            break
                        clear(x + i * side, max(0, top))
        for x, y in self.rail:
            clear(x, y + 1 if (x, y + 1) not in solid else h)
        if self.carve == "out":
            for x in range(w):
                for y in range(h):
                    if (x, y) in solid or (x, y) in self.tile:
                        break
                    air.add((x, y))
        frame = {(lx + i, ly + j) for lx, ly in found for i in range(-2, len(rows[0]) + 2) for j in range(-2, side)} - ring
        fill = {(x, y) for x in range(w) for y in range(h)} - air - set(self.tile)
        for _ in range(3):                       # nothing thinner than three tiles
            for dx, dy in ((0, 1), (1, 0)):
                gone = set()
                for x, y in fill - solid - frame:
                    n = 1
                    for d in (-1, 1):
                        k = 1
                        while k < 4 and ((x + d * k * dx, y + d * k * dy) in fill or not 0 <= x + d * k * dx < w or not 0 <= y + d * k * dy < h):
                            k += 1
                        n += k - 1
                    if n < 3:
                        gone.add((x, y))
                fill -= gone
        self.solid |= fill

    def _holes(self, w):
        """Openings in thick ground: rows of small ones where the pattern has room for them, now and then a dark one with the back wall in it."""
        out, h, rows = set(), self.h, self.t.stamps.get("Window") if "Window" not in self.without else None
        whole = lambda a, b, c, d: all((x, y) in self.solid and (x, y) not in self.tile for x in range(a, c) for y in range(b, d))
        top = lambda x, y: next((y - q for q in range(y - 1, -1, -1) if (x, q) not in self.solid), 99)
        for y in range(2, h - 3, 2):
            for x in range(-(y // 2 * 2) % 4, w - 3, 4):
                deep = top(x, y)
                if rows and x // 4 % 3 and whole(x - 1, y - 1, x + 3, y + 3) and deep in (4, 5) and ((x // 16) * 7919 + y // 6 * 31 + self.seed) % 3:
                    for j, r in enumerate(rows):
                        for i, t in enumerate(r):
                            self.tile[x + i, y + j] = t
        done = []
        for y in range(6, h - 6):
            for x in range(4, w - 9):
                if (x * 7919 + y * 104729) % 211 == 0 and whole(x - 3, y - 4, x + 8, y + 7) and all(abs(x - a) > 40 or abs(y - b) > 15 for a, b in done):
                    done.append((x, y))
                    out |= {(x + i, y + j) for i in range(5) for j in range(3)}
        self.solid -= out
        return out

    def finish(self, least=20):
        w, h = max(least, self.x), self.h
        m = [0] * (w * h)
        hole = set()
        if self.big:
            self._masses(w)
        filled = self.solid | set(self.tile)
        for t in self.things:                    # what ended up under a slope is lifted out of the ground
            if self.kit.objects[t["o"]].get("kind") in ("collectible", "power", "spring", "enemy_walk") and not t.get("hidden"):
                y = next((q for q in range(int(t["y"]), int(t["y"]) - 7, -1) if (int(t["x"]), q) not in filled), None)
                t["y"] = t["y"] if y is None else y
            hole = self._holes(w)
        for f, rows in [self._loops()]:          # nothing sticks into a ring
            for lx, ly in f:
                inside = {(lx + i, ly + j) for j, q in enumerate(rows) for i, t in enumerate(q) if t is None and
                          (len(q) != 10 or any(v is not None for v in q[:i]) and any(v is not None for v in q[i:]))}
                self.solid -= inside
                for c in inside:
                    self.tile.pop(c, None)
                y = ly + len(rows) - 1           # and no low step is left where a runner comes in or out
                for x0, d in ((lx - 1, -1), (lx + len(rows[0]), 1)):
                    x = next((x0 + i * d for i in range(9) if (x0 + i * d, y) in self.solid), None)
                    run = [x + i * d for i in range(9)] if x is not None else []
                    n = next((i for i, q in enumerate(run) if (q, y) not in self.solid), 0)
                    if n and not any((q, y - 2) in self.solid for q in run[:n]):
                        for q in run[:n]:
                            for c in ((q, y), (q, y - 1)):
                                self.solid.discard(c)
                                self.tile.pop(c, None)
        loops = oldrings.joined(self.t) or {v for row in self.t.stamps.get("Loop") or [] for v in row if v is not None and v not in self._rock()} if self.big else ()
        def edge(x, y, up=False):                # loops are part of the ground beside and above them
            return int(x < 0 or x >= w or y >= h or y < 0 and self.carve == "in" or (x, y) in self.solid and self.tile.get((x, y)) != "ladder" or
                       not up and self.tile.get((x, y)) in loops)
        for y in range(h):
            for x in range(w):
                r = self.tile.get((x, y))
                if isinstance(r, int):
                    m[y * w + x] = r
                elif r:
                    m[y * w + x] = self.t.role[r]
                elif (x, y) in self.solid:
                    n = mask(edge, x, y)
                    if n & 1 and not edge(x, y - 1, True):
                        n -= 1
                    m[y * w + x] = self.t.pick("g%d" % n, x, y)
        role = self.t.role
        if "d15" in role:                        # far inside the ground it gets dark
            hollow = {(x, y) for x in range(w) for y in range(h) if (x, y) not in self.solid}
            near = {(x + i, y + j) for x, y in hollow for i in range(-2, 3) for j in range(-2, 3)}
            dark = {c for c in self.solid if c not in near and c not in self.tile and c[0] < w}
            free = set(dark)
            inside = lambda x, y: int(x < 0 or x >= w or y >= h or (x, y) in dark)
            spots = sorted(dark, key=lambda c: (c[0] * 7919 + c[1] * 104729) % 10007)
            for n, (x, y) in enumerate(spots):
                m[y * w + x] = role["d%d" % mask(inside, x, y)] if mask(inside, x, y) < 15 or n % 9 else role["d15" + "bcd"[n // 9 % 3]]
            for n, (x, y) in enumerate(spots):   # and there are things in it
                name = DEEP[n % len(DEEP)]
                rows = self.t.stamps.get(name) if name not in self.without else None
                if rows:
                    area = {(x + i, y + j) for i in range(-2, len(rows[0]) + 2) for j in range(-1, len(rows) + 1)}
                    if area <= free and all((x + i, y + j) in dark for i in range(-3, len(rows[0]) + 3) for j in range(-1, len(rows) + 1)):
                        free -= {(x + i, y + j) for i in range(-6, len(rows[0]) + 6) for j in range(-3, len(rows) + 3)}
                        for j, r in enumerate(rows):
                            for i, t in enumerate(r):
                                if t is not None:
                                    m[(y + j) * w + x + i] = t
        back = hole
        if "k15" in role:
            for a, b in self.caves:
                low = None                       # how low the last roof hung, for the holes in it
                for x in range(max(0, a), min(w, b)):
                    roof = [y for y in range(h) if (x, y) in self.solid]
                    found = False
                    for i, y in enumerate(roof[:-1]):
                        if 1 < roof[i + 1] - y < 13:                     # higher than that is no cave
                            back |= {(x, z) for z in range(y + 1, roof[i + 1])}
                            low, found = y, True
                    if not found:
                        if low is not None and roof:
                            back |= {(x, z) for z in range(low, roof[0])}
                            if roof[-1] < low + 3:                # no floor here: the wall goes on down
                                back |= {(x, z) for z in range(roof[-1] + 1, h)}
            if self.carve:                       # rooms along the roads in the ground, but not around loops and on slopes
                skip = {(lx + i, ly + len(q)) for f, q in [self._loops()] for lx, ly in f for i in range(-3, len(q[0]) + 3)}
                skip |= {(x + i, y) for x, y in self.deck for i in (-1, 0, 1) if self.tile.get((x, y)) not in (None, "boost")}
                room = {}
                for x, y in self.deck:
                    z = y - 1
                    while z > 0 and (x, z) not in self.solid:
                        z -= 1
                    if (x, y) not in skip and y - z < 15 and x < w:
                        room[x, y] = z
                for x, y in list(room):
                    a = b = x
                    while (a - 1, y) in room:
                        a -= 1
                    while (b + 1, y) in room:
                        b += 1
                    if b - a > 6:
                        back |= {(x, z) for z in range(room[x, y] + 1, y)}
            behind = lambda x, y: int((x, y) in back or (x, y) in self.solid or x < 0 or x >= w or y >= h)
            for x, y in back:
                if not m[y * w + x]:
                    k = mask(behind, x, y)
                    m[y * w + x] = role["k%d" % k] if k < 15 else role["kt" + "b" * (x % 2)] if (x, y - 1) in self.solid else role.get(
                        ("k15", "k15b", "k15c", "k15d")[x % 2 + y % 2 * 2], role["k15"])
            for x, y in self.solid:              # the slopes in it have the same wall behind them
                if (x, y) in self.tile and m[y * w + x] and ((x, y - 1) in back or (x, y - 2) in back and (x, y - 1) in self.tile):
                    m[y * w + x] = self._wet(m[y * w + x], role["k15"], "cave")
        walls = {role[r] for r in role if r[:1] == "k" and r != "k"}
        flat = lambda t: role["k15"] if t in walls else t
        mixed = set()
        for a, b, top, rest, first in self.pools:
            for x in range(a, b):
                for y in range(max(0, top), h):
                    r = first if y == top else rest
                    if (x, y) not in self.solid and (not m[y * w + x] or m[y * w + x] in walls):
                        old, m[y * w + x] = m[y * w + x], self.t.role[r]
                        if r == first and old:
                            m[y * w + x] = self._wet(self.t.role[r], role["k15"], "cave")
                            mixed.add(m[y * w + x])
                    elif self.tile.get((x, y)) and ((x, y - 1) not in self.solid or (x, y - 1) in self.tile):
                        m[y * w + x] = self._wet(m[y * w + x], self.t.role[r])
        liquid = {self.t.role[r] for r in ("wtop", "water", "hottop", "hot") if r in self.t.role} | mixed
        hung = []
        for name, x, y, n in self.hung:
            rows = self.t.stamps.get(name)
            if rows:
                while (x + len(rows[0]) // 2, y) in self.solid:
                    y += 1
                if not n:
                    while y + n < h and (x + len(rows[0]) // 2, y + n) not in self.solid:
                        n += 1
                mid = rows[1:-1]
                hung.append((rows[:1] + [mid[i % len(mid)] for i in range(max(0, n - 2))] + rows[-1:], x, y + max(2, n) - 1))
        for name, x, y in self.decor + hung:
            rows = name if isinstance(name, list) else self.t.stamps.get(name) or []
            for j, row in enumerate(rows):
                for i, t in enumerate(row):
                    cx, cy = x + i, y - len(rows) + 1 + j
                    if t is not None and 0 <= cx < w and 0 <= cy < h and (cx, cy) not in self.tile:
                        old = m[cy * w + cx]
                        if not old:
                            m[cy * w + cx] = t
                        elif old in walls or old in liquid:
                            m[cy * w + cx] = self._wet(t, flat(old), "", old)
        for x in range(w if "grass" in self.t.role else 0):   # a little grass here and there
            for y in range(1, h):
                if m[y * w + x] in self.t.more["g14"] and not m[(y - 1) * w + x] and self.random.random() < .3:
                    m[(y - 1) * w + x] = self.t.role[self.random.choice(["grass", "grass2"])]
        for t in self.things:                    # coins on a hill follow it
            while self.kit.objects[t["o"]].get("kind") in ("coin", "collect") and (t["x"], t["y"]) in self.solid and t["y"] > 1:
                t["y"] -= 1
        return {"w": w, "h": h, "map": m, "things": self.things}


def entry(id):
    """A theme as the editor lists it. Also for one made of a texture."""
    v = data()["themes"][id]
    return {"name": v["name"], "credit": v["credit"], "top": bool(v.get("top")), "pal": v["pal"],
            "wall": v.get("wall"),
            "show": [next(({k: t[k] for k in ("px", "mask", "drop") if t.get(k)} for q in (r, r.rstrip("bcd")) for t in v["tiles"] if t["role"] == q), {"px": ""}) for r in SHOW.get(id, SHOW["top" if v.get("top") else ""])],
            "stamps": {n: [[None if i is None else v["tiles"][i]["role"] for i in row] for row in rows] for n, rows in v["stamps"].items()}}


def index():
    """What there is, with small pictures: everything the editor needs to show the library."""
    d = data()
    return {"credits": d["credits"],
            "sprites": {k: {a: v[a] for a in ("name", "group", "credit", "w", "h", "pal")} | {"px": v["frames"][0]["px"], "frames": len(v["frames"])}
                        for k, v in d["sprites"].items()},
            "themes": {k: entry(k) for k in d["themes"].built()}, "textures": texture.choices(SHOW[""]),
            "pictures": {k: {"name": v["name"], "credit": v["credit"], "pal": v["pal"], "w": v["w"] // 4, "h": v["h"] // 4,
                             "px": "".join(v["px"][y * v["w"] + x] for y in range(0, v["h"] // 4 * 4, 4) for x in range(0, v["w"], 4))}
                         for k, v in d["pictures"].items()},
            "catalog": {k: {"name": n, "kind": kind, "sprite": s} for k, (n, kind, s, _) in CATALOG.items()}}


# the tiles that show what a theme looks like: two rows of four
SHOW = {"": ["g6", "g14", "g14b", "g12", "g7", "g15", "g15b", "g13"], "top": ["g6", "g14", "g12", "floor", "g3", "g11", "g9", "grass"],
        "road": ["floor", "line", "p0", "grass", "block", "rock", "boost", "goal"], "snowroad": ["floor", "line", "p0", "grass", "block", "rock", "boost", "goal"],
        "warehouse": ["g6", "g14", "g12", "floor", "wall2", "block", "grass", "spot"],
        **{k: ["l6", "l14", "m12", "floor", "l3", "l11", "goal", "crowd"] for k in ("pitch", "rink", "court")}}


def part(kind, id):
    """One thing of the library with all it needs, as lists that fit in a project."""
    if kind == "puzzle":
        return puzzles.part()
    kit = Kit()
    if kind not in ("theme", "object", "picture", "sprite"):
        raise KeyError(kind)
    getattr(kit, kind)(id)
    return {"palettes": kit.palettes, "tiles": kit.tiles, "sprites": kit.sprites, "objects": kit.objects, "pictures": kit.pictures, "walls": kit.walls}
