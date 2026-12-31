"use strict";
/* The Game, Objects, Rules and Code tabs. */
TABS.Game = () => {
  const s = P.settings; s.sounds = s.sounds || {}; s.titleColors = s.titleColors || ["#ffff00", "#ff4900"];
  const snd = (l, k) => choose(l, s.sounds, k, names("sounds", "No sound")), song = (l, k) => choose(l, s, k, names("songs", "No music"));
  return h("div", {class: "mid", style: "height:100%", "data-keep": "game"}, h("div", {class: "page"},
    h("h2", {}, "About the game"), h("div", {class: "grid2"}, h("div", {}, text("Title", P, "title", "Shown on the title screen.", drawTop, 38), text("Made by", P, "author", "Shown on the title screen.", null, 36)),
      h("div", {}, field("Letters", options(s, "font", [["", "Plain"], ["racer", "Racer: slanted and fast"], ["chunky", "Chunky: round and fat"], ["tech", "Tech: square"]]), "Used for the title, the level names and all text in the game."), colorField("Title, top", s.titleColors, 0), colorField("Title, bottom", s.titleColors, 1))),
    gameCredits().length ? h("div", {}, h("h2", {}, "Made by others"), gameCredits().map(creditLine)) : "",
    h("h2", {}, "How it feels"), h("div", {class: "grid2"}, h("div", {}, range("Lives", s, "lives", 1, 20, 1, "How many tries the player has. Matches, races, duels and puzzles have no lives: you just try again.", null, 3), range("Continues", s, "continues", 0, 9, 1, "After game over the player can go on from the same level this many times. The score starts over.", null, 0), range("Gravity", s, "gravity", .1, .6, .01, "Higher makes jumps shorter in time and heavier.", null, .25), range("Fall speed", s, "maxFall", 2, 12, .5, "The fastest anything can fall.", null, 6)),
      h("div", {}, range("Jump late", s, "coyote", 0, 15, 1, "How many moments after walking off an edge you can still jump. Makes the game kinder.", null, 6), range("Jump early", s, "buffer", 0, 15, 1, "How early you can press jump before landing. Makes the game kinder.", null, 6), tick("Smooth camera", s, "smooth", "The camera glides after the player instead of being locked to them.", () => {}))),
    h("h2", {}, "Extra rules for jumping levels"), h("div", {class: "grid2"}, h("div", {}, tick("Needs air under water", s, "drown", `After ${(s.air ?? 20) - 5} seconds in water dots over the head count down the last 5. Place air bubbles.`, () => {}), tick(`${s.lifeCoins ?? 100} coins give a life`, s, "coinLives", "", () => {})),
      h("div", {}, tick("More points for each enemy in a row", s, "chain", "Without touching the ground in between.", () => {}), tick("Bonus for time and coins", s, "endBonus", "Counted when a level is finished.", () => {}), text("Coins are called", s, "coinName", "Up to five letters, like RINGS or STARS. Empty = COINS.", null, 5))),
    exactNumbers(s),
    h("h2", {}, "Two players"), h("div", {class: "grid2"}, h("div", {}, tick("A second player can join", s, "twoPlayers", "Player 2 presses Start on the second controller, or T on the keyboard, and plays along in jumping, adventure and fighting levels."), s.twoPlayers ? tick("The computer plays along", s, "follow", "Follows you in jumping levels until somebody takes the second controller.", () => {}) : ""),
      h("div", {}, s.twoPlayers ? field("Player 2 is", options(s, "partner", [[-1, "The same, in other colours"], ...P.objects.map((o, i) => [i, o.name]).filter(([i]) => P.objects[i].kind === "player")])) : h("p", {class: "note"}, "In ball sports and duels player 2 can always join."))),
    h("h2", {}, "Kept on the cartridge"), h("div", {class: "grid2"}, h("div", {}, tick("Save the game", s, "save", "Saves after every level. The title screen gets a Continue choice. The rule action \"Save the game\" also saves in the middle of a level, where the player stands.", () => {})), h("div", {}, tick("High scores", s, "scores", "The five best scores, with three letters each.", () => {}))),
    h("h2", {}, "Title and ending"), h("div", {class: "grid2"}, h("div", {}, song("Title music", "titleSong"), song("Winning music", "winSong"), song("Game over music", "overSong")),
      h("div", {}, area("When you win", s, "winText"), area("Game over", s, "overText"))),
    h("h2", {}, "Sounds"), h("div", {class: "grid2"}, h("div", {}, snd("Jump", "jump"), snd("Shoot", "shoot"), snd("Player is hurt", "hurt"), snd("Enemy is hit", "hit")), h("div", {}, snd("Door opens", "door"), snd("Menu", "select"), snd("Goal", "goal")), h("div", {}, snd("Winding up a dash", "spin"), snd("Dash and speed pads", "dash"), snd("Into and out of water", "splash"), snd("Skidding", "skid"), snd("Coins lost", "lost")))));
};

const KINDS = {
  player: ["Player", "The one you play. Every level needs one."],
  enemy_stand: ["Enemy: stands still", "Stays in place. Give it a shot to make a cannon."],
  enemy_walk: ["Enemy: walks", "Walks back and forth and turns at walls."],
  enemy_fly: ["Enemy: flies", "Flies back and forth in waves, through walls."],
  enemy_chase: ["Enemy: chases", "Runs after the player when they come close."],
  collectible: ["Something to collect", "Gives points. Coins, gems, stars."],
  key: ["Key", "Opens a door."], door: ["Door", "Blocks the way until the player has enough keys."],
  heart: ["Heart", "Gives health back."], life: ["Extra life", "One more try."],
  goal: ["Goal", "Finishes the level when touched."], spring: ["Spring", "Throws the player up in the air. For jumping levels."],
  platform: ["Moving platform", "Carries the player. For jumping levels."],
  sign: ["Sign or person", "Shows a text when touched. Write the text on the Levels tab, for each one you place."],
  checkpoint: ["Checkpoint", "The player starts again here after losing a life."],
  weapon: ["Weapon", "Lets a player that needs a weapon start shooting."], decoration: ["Decoration", "Just for looks."],
  car: ["Rival car", "Drives in races. Faster cars are harder to beat."], ball: ["Ball", "For ball sports. Every sports level needs one."], mate: ["Team mate", "Plays on your side in ball sports."], rival: ["Rival player", "Plays against you in ball sports."],
  boss: ["Boss", "A big enemy with its own health bar. It does its moves in order, over and over. One in each level."],
  enter: ["Way in", "Leads to another level: a door in a jumping level, a cave in an adventure, a point on a map. Choose where on the Levels tab, for each one you place."],
  bumper: ["Bumper", "Throws the player away from it."], break: ["Breakable block", "Solid until it is hit from below, rolled into or shot. Something can be hidden inside."],
  spikes: ["Moving spikes", "Hurt when they are out."],
  item: ["Thing for the bag", "The player keeps it. The pause screen shows what is in the bag, and rules can ask for it. It can also give a new skill."],
  shop: ["Shop", "Sells things for coins. Coins are the things to collect, so place some in the levels."],
  power: ["Power", "A shield, a star that nothing can hurt, or shoes that make you faster."],
  fan: ["Fan", "Blows the player away, up or to the side."], cannon: ["Cannon", "The player jumps in and is shot out."],
  tube: ["Tube opening", "Pulls the player in and on to the closest opening of the same kind, and so on to the last. Place two or more, at most 14 tiles apart."],
  button: ["Button", "Makes something go away or appear, such as a door. A pushed block can hold it down."],
  gate: ["One-way gate", "Lets the player through in one direction only."],
  roller: ["Roll zone", "Curls a momentum hero into a ball in one direction and lets go in the other. For steep tunnels and tubes."],
  crusher: ["Crusher", "A heavy block that slams, waits and goes back. Standing under it is a bad idea."],
  trap: ["Trap", "Falls or slides out when the player is near."], seesaw: ["Seesaw", "Land on it to be thrown up. The harder you land, the higher you go."],
  flipper: ["Flipper", "The player slides down it. Jump to be hit: the closer to the tip, the harder."],
  bubbles: ["Air bubbles", "Fresh air under water. Turn on Needs air under water on the Game tab."], bar: ["Bar to hang from", "The player hangs in it, moves along it and jumps off. It can travel."],
  carry: ["Thing to carry", "B picks it up and throws it. Down and B puts it down, Up and B throws it high. It can hold a button down."],
  mount: ["Animal to ride", "Jump on its back to ride it. It has its own speed, jump and shot. Down and jump gets off. A hit frightens it instead of hurting the player."],
  swap: ["Switch block", "Solid or gone. A button that flips switch blocks makes them change places."],
  block: ["Block to push", "Seen from above: the player can push it one step at a time."], spot: ["Spot for a block", "When every spot has a block, the puzzle is solved."],
};
const PICKUPS = ["collectible", "key", "heart", "life", "weapon", "item", "power"];
const WAYS = [["right", "Right"], ["left", "Left"], ["up", "Up"], ["down", "Down"]], SIDES = WAYS.slice(0, 2);
const GIVES = [["", "Nothing more"], ["heal", "Health"], ["life", "Extra lives"], ["time", "More time"], ["key", "Keys"], ["shield", "A shield"], ["star", "Can't be hurt"], ["shoes", "Speed"], ["weapon", "The weapon"],
  ["tank", "A larger health tank"], ["ammo", "Missiles"], ["moreammo", "Room for more missiles"], ["reserve", "A reserve tank"]];
function collectParts(o) {                                    // what a thing to collect does
  const others = P.objects.map((q, n) => [n, q.name]).filter(([n]) => PICKUPS.includes(P.objects[n].kind) && P.objects[n] !== o);
  const all = o.gives || o.drop >= 0, long = ["star", "shoes"].includes(o.gives);
  return [
    tick("Has its own counter", o, "own", "Counted by itself instead of together with the coins. Rules and shops can use it.", () => { commit(); render(); }),
    o.own ? tick("Show it in the status bar", o, "show", "Two kinds fit. The rest are shown when the game is paused.") : "",
    range("Each one counts as", o, "keys", 1, 50, 1),
    choose("It also gives", o, "gives", GIVES, "What happens when the player takes it."),
    ["heal", "life", "time", "key", "star", "shoes", "tank", "ammo", "moreammo", "reserve"].includes(o.gives) ? range(long ? "For how long" : "How much", o, "amount", 1, o.gives === "time" || long ? 60 : ["ammo", "moreammo", "reserve"].includes(o.gives) ? 50 : 9, 1, o.gives === "time" || long ? "Seconds." : o.gives === "reserve" ? "Hearts left over fill it. They are used when the last heart is gone." : "") : "",
    field("And this thing", options(o, "drop", [[-1, "Nothing"], ...others])),
    all ? range("Only for every", o, "every", 1, 100, 1, "1 = each time. 10 = when the counter reaches 10, 20, 30…") : "",
    choose("How it moves", o, "drift", [["", "Stays still"], ["bob", "Floats up and down"], ["magnet", "Flies to the player"], ["flee", "Runs away from the player"]])];
}
function decorParts(o) {                                      // birds, clouds and signs in the background
  return [
    choose("Where it is", o, "depth", [["", "In the level"], ["near", "A little behind"], ["mid", "In the background"], ["far", "Far away"], ["sky", "In the sky, almost still"], ["front", "In front of everything"]],
      "Further away moves slower when the picture scrolls, like the background. Not for 3D races and ball sports."),
    tick("Flies past, again and again", o, "passes", "For birds and clouds."),
    o.passes ? choose("Direction", o, "way", SIDES) : "", o.passes ? range("Speed", o, "speed", .1, 4, .1, "Pixels per moment.") : "",
    tick("Floats up and down", o, "bob")];
}
const POWER_HELP = {ball: "Down curls up, up or jump stands up. The ball fits through passages one tile high. For jumping levels.", missile: "C fires one. They run out: let enemies leave more behind.", raft: "Seen from above, the player can sail on tiles of the kind Water you sail on.", freeze: "Shots turn enemies to ice for a while. Ice can be stood on, and does no harm."};
function powerParts(o) {                                      // more about a thing that teaches the player something
  const pic = choose(o.gives === "raft" ? "Picture of the raft" : o.gives === "ball" ? "Picture of the ball" : "Picture of the missile", o, "shot", names("sprites", "Pick one"));
  if (o.gives === "ball" || o.gives === "raft") return [pic];
  if (o.gives === "strong") return [range("Extra damage", o, "damage", 1, 20, 1)];
  if (o.gives !== "missile") return [];
  return [pic, range("How many", o, "amount", 1, 50, 1, "The most the player can carry, until more room is found.", null, 5), range("Damage", o, "damage", 1, 50, 1), range("Speed", o, "shotSpeed", 1, 8, .25), range("Reaches this far", o, "range", 0, 30, 1, "In tiles. 0 means no limit.")];
}
function shopWares(o) {                                       // what a shop sells
  o.wares = o.wares || [];
  const again = () => { commit(); render(); }, all = P.objects.map((q, n) => [n, q.name]).filter(([n]) => PICKUPS.includes(P.objects[n].kind) && P.objects[n].kind !== "collectible");
  const own = P.objects.map((q, n) => [n, q.name]).filter(([n]) => P.objects[n].kind === "collectible" && P.objects[n].own);
  return [own.length ? field("Paid with", options(o, "money", [[-1, P.settings.coinName || "Coins"], ...own])) : "", h("h3", {}, "For sale"), h("p", {class: "note"}, all.length ? "Hearts, lives, keys, weapons and things for the bag can be sold." : "First make something to sell: a heart, an extra life, a key, a weapon or a thing for the bag."),
    o.wares.map((w, i) => h("div", {class: "card"}, h("div", {class: "row"}, options(w, "obj", all, null, {"aria-label": "For sale " + (i + 1), class: "grow"}), btn("✕", () => { o.wares.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Stop selling this"})), range("Price", w, "price", 0, 200, 1, "Coins."))),
    o.wares.length < 10 && all.length ? btn("+ Sell something", () => { o.wares.push({obj: (all.find(([n]) => !o.wares.some(w => w.obj === n)) || all[0])[0], price: 10}); again(); }, {class: "small go"}) : ""];
}
TABS.Objects = () => {
  const o = P.objects[sel.objects], make = () => addItem("objects", {name: "New object", kind: "collectible", sprite: 0, speed: 1, jump: 3.5, health: 1, damage: 1, points: 10, range: 0, rate: 1, shot: -1, shotSpeed: 3, sound: -1, keys: 1, shoots: false});
  if (!o) return h("div", {class: "cols two"}, sideList("objects", null, make), h("div", {class: "mid"}, "Make your first object."));
  const k = o.kind, boss = k === "boss", foe = k.startsWith("enemy") || boss, me = k === "player", picked = PICKUPS.includes(k), out = [], more = (...x) => out.push(...x);
  if (me || k === "mount" || foe && k !== "enemy_stand" || k === "platform" || ["car", "ball", "mate", "rival"].includes(k)) more(range("Speed", o, "speed", .25, 8, .25, "Pixels per moment. 1 is slow, 3 is fast."));
  if (me || boss || k === "mount" || k === "spring" && !o.flat) more(range(k === "spring" ? "Throw height" : "Jump height", o, "jump", 1, 10, .1, "In tiles."));
  if (k === "spring") more(range("Sideways push", o, "push", -14, 14, .5, "Minus pushes to the left. 0 is straight up.", null, 0), tick("Only sideways", o, "flat", "For springs on a wall."), tick("Springboard", o, "board", "Bends under the player and throws by itself, higher if the jump button is held. With 0 sideways push the player keeps the speed."), tick("Charge it up", o, "charge", "The player stands on it, holds the jump button to press it down and lets go to fly. The longer, the higher."));
  if (k === "bumper") more(range("Power", o, "power", 2, 14, .5, "How hard it throws the player.", null, 7), range("Hits before it breaks", o, "hits", 0, 8, 1, "0 = it never breaks.", null, 0));
  if (k === "spikes") more(range("In and out", o, "rate", 0, 4, .1, "Seconds between. 0 = always out."));
  if (me || foe) more(range("Health", o, "health", 1, me ? 8 : 100, 1, me ? "Hearts." : "How many hits it takes."));
  if (k === "heart") more(range("Hearts given", o, "health", 1, 8, 1));
  if (foe || k === "spikes" || me && o.shoots) more(range("Damage", o, "damage", 0, 8, 1, me ? "How much each shot hurts." : "Hearts the player loses."));
  if (foe || picked || ["bumper", "break"].includes(k)) more(range("Points", o, "points", 0, 5000, 10));
  if (k === "door") more(tick("Only a button opens it", o, "byButton"), o.byButton ? "" : choose("Opened by", o, "lock", [["", "Keys"], ["shot", "Any shot"], ["missile", "A missile"], ["freeze", "A freezing shot"], ["item", "Having a thing"]]),
    o.byButton || o.lock ? "" : range("Keys needed", o, "keys", 1, 9, 1),
    !o.byButton && o.lock === "item" ? field("The thing", options(o, "opener", [[-1, "Pick one"], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => P.objects[n].kind === "item")])) : "");
  if (k === "platform") more(choose("Moves", o, "moves", [["", "Back and forth"], ["swing", "Swings in a chain"], ["circle", "In a circle"], ["sink", "Sinks when stood on"], ["stepon", "Leaves when stood on"], ["belt", "Stays, but carries you along"], ["bridge", "Rope bridge: sags under you"], ["blink", "Comes and goes"]]));
  if (["fan", "crusher", "bar", "gate", "roller"].includes(k) || k === "platform" && o.moves === "stepon") more(choose(k === "gate" ? "Lets you through to the" : k === "roller" ? "Rolls you to the" : "Direction", o, "way", k === "gate" || k === "roller" ? SIDES : k === "fan" ? WAYS.slice(0, 3) : WAYS));
  if (k === "flipper" || k === "platform" && o.moves === "belt") more(choose("Direction", o, "way", SIDES));
  if (["fan", "cannon", "tube", "crusher", "flipper", "seesaw"].includes(k)) more(range("Force", o, "force", 1, 14, .5, "How hard or fast it is.", null, 8));
  if (k === "cannon") more(range("Angle", o, "angle", -90, 270, 15, "0 is right, 90 straight up, 180 left.", null, 45), range("Fires after", o, "rate", 0, 4, .1, "Seconds. 0 = when the player presses jump."));
  if (k === "fan") more(range("Time on and off", o, "rate", 0, 2, .1, "Seconds. 0 = always blowing."));
  if (k === "platform" && o.moves === "blink") more(range("Shown and gone for", o, "rate", .5, 4, .1, "Seconds. Every other one starts gone, so a row makes a path.", null, 1.5));
  if (k === "crusher") more(range("Waits", o, "rate", .1, 4, .1, "Seconds before each slam."));
  if (["fan", "crusher", "trap", "bar"].includes(k)) more(range(k === "fan" ? "Reaches this far" : k === "trap" ? "Sees this far" : "Moves this far", o, "range", k === "bar" ? 0 : 1, 30, 1, k === "bar" ? "In tiles. 0 = it stays." : "In tiles."));
  if (k === "bar" && o.range) more(range("Speed", o, "speed", .25, 4, .25));
  if (k === "trap") more(tick("Slides out sideways", o, "slides", "Instead of falling."), range("Damage", o, "damage", 1, 8, 1, "Hearts the player loses."));
  if (k === "carry") more(choose("When it lands", o, "lands", [["", "Comes to rest"], ["breaks", "Breaks"], ["slides", "Slides on until it is jumped on"]]), range("Throw speed", o, "force", 1, 8, .25, "Pixels per moment.", null, 4), range("Throw height", o, "lift", 0, 6, .25, "0 throws it straight ahead.", null, 2.5), range("Damage", o, "damage", 1, 8, 1, "How much it hurts an enemy."),
    o.lands === "breaks" ? field("Leaves behind", options(o, "drop", [[-1, "Nothing"], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => PICKUPS.includes(P.objects[n].kind))])) : "");
  if (k === "mount") more(range("Saddle", o, "saddle", 0, 60, 1, "How high up the player's feet are, in pixels from the ground.", null, 14));
  if (k === "swap") more(tick("Starts gone", o, "gone", "Give the picture a Down animation to show an outline while the block is gone."));
  if (k === "goal") more(tick("A secret way out", o, "secret", "Leads to the level you choose for each one you place. On a map it opens a hidden point."));
  if (k === "enter") more(tick("Lies on the ground", o, "flat", "Seen from above: everybody walks over the picture and never behind it. For stairs and holes."), tick("Opens by a secret way out", o, "secret", "Only on a map: closed until the player finds the secret goal that leads to the same level."));
  if (k === "button") more(choose("What it does", o, "does", [["", "Opens or closes something"], ["timed", "Changes something for a while"], ["flip", "Flips the switch blocks"]]), o.does === "timed" ? range("Lasts", o, "lasts", 2, 60, 1, "Seconds. It ticks faster at the end.", null, 8) : "",
    o.does === "timed" ? field("Turns into", options(o, "other", [[-1, "Nothing, it just goes away"], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => ["collectible", "break", "swap", "platform", "spikes", "heart", "spring"].includes(P.objects[n].kind) && n !== o.drop)])) : "",
    o.does === "flip" ? "" : field(o.does === "timed" ? "What changes" : "Opens or closes", options(o, "drop", [[-1, "Nothing"], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => P.objects[n] !== o && P.objects[n].kind !== "player")])), tick("Only while held down", o, "whilePressed", "Otherwise it stays down.", render), o.whilePressed ? "" : tick("Works every time", o, "again", "A switch: each time it is stepped on, what is there goes away and what is gone comes back."), o.does ? "" : h("p", {class: "note"}, "All of that kind in the level go away, and hidden ones appear. Place some blocks as they are and some with “Hidden” ticked, and the two groups take turns."));
  if (k === "power") more(...powerProps(o));
  if (foe && P.battle?.on) more(h("h3", {}, "Fighters"), h("p", {class: "note"}, "With fighters, touching it starts a turn-based battle."), fighters(o.troop = o.troop || [], 3, "+ Add a fighter"));
  if (foe && !boss) more(choose("Trick", o, "trick", [["", "None"], ["leap", "Jumps up from a pit"], ["swoop", "Waits high up and dives"], ["burst", "Blows up when you are near"], ["guard", "Has a guard in front: hit it from above or behind"], ["charge", "Sees you, revs up and rushes"], ["up", "Shoots straight up"], ["lob", "Throws its shots in a high arc"], ["zap", "Lets out lightning now and then"], ["orbit", "Has pieces that circle around it"], ["flee", "Runs away from you"], ["behind", "Beat 'em up: comes in from behind"]], "For jumping levels."));
  if (foe && !boss || k === "platform" && o.moves !== "belt") more(range(k === "enemy_chase" ? "Sees this far" : k === "enemy_stand" ? "Shoots this far" : "Moves this far", o, "range", 0, 30, 1, k === "platform" ? "Tiles in each direction from where you placed it." : "In tiles. 0 means no limit."));
  if (["enemy_walk", "enemy_fly", "platform"].includes(k)) more(tick("Moves up and down", o, "vertical", "Instead of sideways."));
  if (foe) more(tick("Can be jumped on", o, "stomp", "In jumping levels the player can beat it by landing on it."));
  if (k === "enemy_walk") more(tick("Turns around at edges", o, "edges", "Otherwise it walks off and falls."));
  if (k === "platform") more(tick("Falls when stood on", o, "falls", "Shakes for a moment, falls and comes back later."));
  if (boss) more(tick("Can fly", o, "flies", "Moves freely in the air."), tick("Beating it finishes the level", o, "lastboss", "Otherwise the player goes on to a goal, or a rule decides what happens."));
  if (k === "break" || k === "block") more(field("Needs a thing", options(o, "opener", [[-1, "Nothing"], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => P.objects[n].kind === "item")]), k === "block" ? "Can only be pushed by a player who has it, like a strong glove." : "Only gives way to a player who has it, like an axe. Seen from above it is enough to walk into it."));
  if (k === "break") more(tick("Only a blade breaks it", o, "dig", "The player needs a blade. Strike it, or strike downwards from above."));
  if (foe || k === "break") more(field("Leaves behind", options(o, "drop", [[-1, "Nothing"], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => [...PICKUPS, "checkpoint", "goal"].includes(P.objects[n].kind) || P.objects[n].trick === "flee" && P.objects[n] !== o)])));
  if (k === "collectible") more(...collectParts(o));
  if (k === "decoration") more(...decorParts(o));
  if (k === "item") more(choose("Gives", o, "gives", [["", "Nothing, just a thing to have"], ["doublejump", "A second jump in the air"], ["walljump", "Jumps between walls"], ["hook", "A grappling hook"], ["weapon", "The weapon"],
    ["ball", "Rolls into a ball"], ["missile", "Missiles"], ["freeze", "Freezing shots"], ["strong", "Stronger shots"], ["suit", "A suit that halves all damage"], ["raft", "A raft that crosses water"]], POWER_HELP[o.gives] || "The new skill lasts as long as the player has the thing."), ...powerParts(o));
  if (k === "shop") more(...shopWares(o));
  if (boss) more(...bossMoves(o));
  if (k === "enemy_chase") more(tick("Can fly", o, "flies", "Ignores walls and gravity."));
  if (me) more(tick("Has a super form", o, "super", `With ${P.settings.superCoins ?? 50} coins, press Up in the air: faster, and nothing can hurt you, until the coins run out.`), tick("Can jump again in the air", o, "doublejump"), tick("Real speed and slopes", o, "momentum", "Builds up speed, rolls down hills and runs through loops. For jumping levels."), tick("Spin jump", o, "spinjump", "Jump with A: bounces off spikes and enemies that can't be jumped on, and breaks blocks from above. C is the usual jump."), tick("Has long arms", o, "longarms", "B throws the hands the way the arrows point. They fetch coins and things, pull the player to enemies and crates, hang on walls and swing round bars. The shot picture is the hands: seven frames, see Hands on long arms in the library.", () => { render(); giveHands(o); }), tick("Has a pocket", o, "pocket", "A power or a heart there is no use for is saved. It falls down when the player is hurt, or with X, Y or Z."), tick("Fights with a blade", o, "blade", "B strikes ahead. Down in the air strikes downwards and bounces on what it hits. Up and B shoots, when the figure can shoot. For jumping levels."), o.blade && range("Reach of the blade", o, "reach", 8, 48, 1), tick("Jumps between walls", o, "walljump", "Slides down a wall when you press towards it. Jump to leap off."), tick("Has a grappling hook", o, "hook", "C throws it. It holds on to ground and ledges: swing with left and right, climb with up and down, jump to let go."), tick("Flies with a jet", o, "jet", "Press jump again in the air and hold it. The fuel lasts two seconds and is filled up on the ground."), tick("Turns into an airship", o, "blimp", "Up in the air blows the figure up: it floats slowly in all directions for nine seconds. Jump changes back, and a hit only pops the balloon."), tick("Can be chosen", o, "pick", "Mark two or more players and the game starts by asking which one to be."), tick("Coins protect", o, "coinshield", "When hurt the player drops the coins instead of losing a heart."), tick("Leaves coins behind", o, "treasure", "A beaten player loses a quarter of the coins. They lie where the player last stood and can be fetched once. For jumping levels."));
  if (me || k === "mount" || foe && !boss) {
    more(h("h3", {}, "Shooting"), tick("Can shoot", o, "shoots"));
    if (o.longarms && !o.shoots) more(choose("Picture of the hands", o, "shot", names("sprites", "Pick one")));
    if (o.shoots) more(choose("Shot picture", o, "shot", names("sprites", "Pick one")), range("Shot speed", o, "shotSpeed", .5, 8, .25), range("Time between", o, "rate", .1, 4, .1, "Seconds between shots."),
      me || k === "mount" ? tick("Only after finding a weapon", o, "needsweapon") : tick("Aims at the player", o, "aim"));
    else if (["burst", "orbit"].includes(o.trick)) more(choose(o.trick === "orbit" ? "Picture of the pieces" : "Picture of the splinters", o, "shot", names("sprites", "Pick one")));
  }
  if (!me && !foe && k !== "platform" && k !== "spikes" && k !== "decoration" && !["car", "ball", "mate", "rival", "spot"].includes(k)) more(h("h3", {}, "Sound"), choose(k === "break" ? "When broken" : "When touched", o, "sound", names("sounds", "No sound")));
  return h("div", {class: "cols two"}, sideList("objects", n => thumb(spritePic(P.objects[n].sprite), 28), make),
    h("div", {class: "mid", "data-keep": "object"}, h("div", {style: "max-width:520px"},
      text("Name", o, "name"), choose("What it is", o, "kind", Object.entries(KINDS).map(([v, [t]]) => [v, t])), h("p", {class: "note"}, KINDS[k]?.[1]),
      choose("Picture", o, "sprite", names("sprites")), h("div", {class: "row"}, thumb(spritePic(o.sprite), 64), btn("Draw it", () => { if (o.sprite >= 0) { sel.sprites = o.sprite; sel.frame = 0; } TAB = "Sprites"; render(); }), pictureButtons(o)), out, me ? heroNumbers(o) : "", whatHappens(o))));
};

/* What the Code page shows: "" = the user's code, "own:name" = an added file, "eng:name" = a file of the engine. */
let codeAt = "", ENG = null;
const OWNFILE = /^[A-Za-z_][\w-]{0,38}\.[chs]$/;
const FILE_START = {c: '#include "engine.h"\n#include "names.h"\n\n', h: "#pragma once\n\n", s: "    .text\n    .even\n\n"};
function addSource() {
  const f = h("input", {type: "file", accept: ".c,.h,.s", multiple: true});
  f.addEventListener("change", async () => {
    const bad = [], list = P.files ||= [];
    for (const x of f.files) {
      const name = x.name.replace(/\.S$/, ".s");
      if (!OWNFILE.test(name) || x.size > 1e6 || ENG && ENG[name]) { bad.push(x.name); continue; }
      const text_ = (await x.text()).replace(/\r\n?/g, "\n"), old = list.find(o => o.name.toLowerCase() === name.toLowerCase());
      if (old) old.text = text_; else list.push({name, text: text_});
      codeAt = "own:" + (old || {name}).name;
    }
    if (list.length) P.codeEnabled = true;
    commit(); render();
    if (bad.length) oops(new Error("These files were not added: " + bad.join(", ") + "\n\nOnly .c, .h and .s files work, up to 1 MB, with names made of letters, numbers and _ that the engine does not use itself."));
  });
  f.click();
}
function newSource() {
  const name = h("input", {placeholder: "magic.c", maxLength: 42, style: "width:100%"});
  dialog("New source file", h("div", {}, name, h("p", {class: "note"}, "End the name with .c for code, .h for a header or .s for 68000 assembly.")), [["Cancel"], ["Create", () => {
    const n = name.value.trim();
    if (!OWNFILE.test(n) || ENG && ENG[n] || n === "names.h" || (P.files || []).some(f => f.name.toLowerCase() === n.toLowerCase())) { toast("That name can't be used. Try something like magic.c"); return false; }
    (P.files ||= []).push({name: n, text: FILE_START[n.slice(-1)]}); P.codeEnabled = true; codeAt = "own:" + n; commit(); render();
  }, "go"]]);
  name.focus();
}
TABS.Code = () => {
  if (!ENG) { ENG = {}; api("engine").then(r => { ENG = r.files; if (TAB === "Code") render(); }).catch(oops); }
  const own = P.files || [], [what, name] = codeAt.split(":"), file = what === "own" ? own.find(f => f.name === name) : null;
  if (what === "own" && !file || what === "eng" && !ENG[name]) codeAt = "";
  const eng = codeAt && what === "eng", changed = n => P.engine?.[n] !== undefined;
  const store = v => {
    if (!codeAt) P.code = v; else if (file) file.text = v;
    else if (v === ENG[name]) { if (P.engine) delete P.engine[name]; } else { if (!changed(name)) { P.codeEnabled = true; use.querySelector("input").checked = true; } (P.engine ||= {})[name] = v; }
    if (eng) { back.disabled = !changed(name); codefiles.querySelector(".item.on .dim").textContent = changed(name) ? "changed" : ""; }
    commit("code" + codeAt);
  };
  const box = h("textarea", {class: "code", value: !codeAt ? P.code || "" : file ? file.text : P.engine?.[name] ?? ENG[name], spellcheck: false, "aria-label": "Code", oninput: e => { store(e.target.value); where(); }, onkeydown: e => { if (e.key === "Tab" && !e.ctrlKey) { e.preventDefault(); put("    "); } }, onclick: () => where(), onkeyup: () => where()});
  const put = t => { box.setRangeText(t, box.selectionStart, box.selectionEnd, "end"); store(box.value); box.focus(); };
  const line = h("input", {type: "number", min: 1, style: "width:76px", "aria-label": "Line", title: "The line you are on. Type a number and press Enter to go there.", onkeydown: e => {
    if (e.key !== "Enter") return;
    e.preventDefault();
    const rows = box.value.split("\n"), n = clamp(+line.value || 1, 1, rows.length), at = rows.slice(0, n - 1).join("\n").length + (n > 1 ? 1 : 0);
    box.focus(); box.setSelectionRange(at, at + rows[n - 1].length); box.scrollTop = (n - 1) * 21 - box.clientHeight / 2;
  }});
  const where = () => line.value = box.value.slice(0, box.selectionStart).split("\n").length;
  setTimeout(where);
  const nm = (pre, list) => { const used = new Set(); return P[list].map(x => { let b = pre + ((x.name || "").normalize("NFKD").replace(/[^\x00-\x7f]/g, "").toUpperCase().replace(/[^A-Z0-9]+/g, "_").replace(/^_+|_+$/g, "") || "X"), n = b, i = 2; while (used.has(n)) n = b + "_" + i++; used.add(n); return n; }); };
  const words = ["player.x", "player.y", "player.vy", "game.score", "game.hp", "game.lives", "game.keys", "buttons()", 'show_message("Hello!");', "add_score(100);", "heal_player(1);", "hurt_player(1);", "win_game();", "end_game();", "go_to_level(1);", "spawn(, player.x >> 8, player.y >> 8);", "play_sound();", "play_music();"];
  const row = (at, label, note) => btn([h("span", {class: "grow"}, label), h("span", {class: "dim"}, note || "")], () => { codeAt = at; render(); }, {class: "item" + (at === codeAt ? " on" : "")});
  const restore = n => dialog("Restore the original?", h("p", {}, n ? `Your changes in ${n} are removed.` : "All your changes in the engine are removed. Your own code and files stay."), [["Cancel"], ["Restore", () => { if (n) delete P.engine[n]; else P.engine = {}; commit(); render(); }, "danger"]]);
  const use = tick("Use my code and changes in the game", P, "codeEnabled"), back = btn("Restore the original", () => restore(name), {class: "small", disabled: !changed(name)}), count = Object.keys(P.engine || {}).length;
  const codefiles = h("div", {class: "side left", "data-keep": "codefiles"},
    h("h3", {}, "Your code"), h("div", {class: "list"}, row("", "Main code"), own.map(f => row("own:" + f.name, f.name))),
    h("div", {class: "row"}, btn("Add files", addSource, {class: "small", title: "Add ready-made .c, .h and .s files"}), btn("+ New", newSource, {class: "small"})),
    h("h3", {}, "The engine"), h("div", {class: "list"}, Object.keys(ENG).map(n => row("eng:" + n, n, changed(n) ? "changed" : ""))),
    count ? btn("Restore everything", () => restore(), {class: "small"}) : "");
  return h("div", {class: "cols", style: "grid-template-columns:200px minmax(0,1fr) 240px"},
    codefiles,
    h("div", {class: "mid"}, h("p", {class: "dim"}, eng ? "This is the engine that runs your game. Changes here only affect this game, and the original can always be restored." : file ? "This file is compiled into your game. Call its functions from your main code." : "Only for those who like to program. Everything else in Ebbur Studio works without this page. The language is C and all of SGDK is available."),
      h("div", {class: "row"}, use, h("span", {class: "grow"}), h("label", {class: "row"}, "Line", line),
        eng ? back : "",
        file ? btn("Remove file", () => dialog("Remove " + name + "?", h("p", {}, "The file is taken out of the game."), [["Cancel"], ["Remove", () => { own.splice(own.indexOf(file), 1); codeAt = ""; commit(); render(); }, "danger"]]), {class: "small danger"}) : ""), box),
    h("div", {class: "side right"}, h("h3", {}, "Click to insert"), h("div", {class: "row"}, [...words, ...nm("OBJ_", "objects"), ...nm("SND_", "sounds"), ...nm("SONG_", "songs"), ...nm("LEVEL_", "levels")].map(w => btn(w, () => put(w), {class: "small", style: "font-family:Consolas"})))));
};
