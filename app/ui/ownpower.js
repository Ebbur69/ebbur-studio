"use strict";
/* Power-ups you make yourself: how the hero looks, what it gives and how long it lasts. ownpowers.py puts them in the game. */
const POWER_GIVES = [["shield", "A shield that takes one hit"], ["star", "Nothing can hurt you"], ["shoes", "Runs faster"], ["random", "One of them, by chance"], ["own", "What I choose myself"]];
const POWER_IDEAS = [
  ["Feather", "Jumps high and falls slowly", {leaps: 125, weighs: 50}],
  ["Dash", "Runs fast and knocks enemies over", {runs: 170, ram: true, lasts: 10}],
  ["Fire", "Shoots until you are hit", {shoots: true, until: "hit"}],
  ["Wings", "Flies while you hold the jump button", {jet: true, lasts: 10}],
  ["Magnet", "Coins come to you", {magnet: true}],
  ["Climber", "Jumps off walls and once more in the air", {walljump: true, doublejump: true, until: "level"}],
  ["Armour", "Heavy and slow, but takes a hit and hurts what it touches", {runs: 80, leaps: 90, weighs: 130, ram: true, shield: true, until: "hit"}],
];
const POWER_KEYS = ["runs", "leaps", "weighs", "shield", "safe", "ram", "magnet", "heals", "until", "lasts", "doublejump", "walljump", "jet", "shoots"];

function powerIdea(o, idea) {                                  // the look, the picture and the sound stay as they are
  for (const k of POWER_KEYS) delete o[k];
  Object.assign(o, {gift: "own", ...idea}); if (o.shoots) powerShoots(o, true);
}
function powerShoots(o, on) { shootWith(o, on); if (on) o.rate = .3; }
const powerIdeas = (get, after) => h("div", {class: "row"}, POWER_IDEAS.map(([t, help, idea]) => btn(t, () => { powerIdea(get(), idea); after(); }, {class: "small", help})));
function powerLook(o, get, after) {                            // the picture the hero gets
  const s = h("select", {onchange: () => { get().look = s.selectedIndex - 1; after(); }}, names("sprites", "As always").map(([v, t]) => h("option", {selected: v === (o.look ?? -1)}, t)));
  return [field("Looks like", h("div", {class: "row", style: "flex-wrap:nowrap"}, s, P.sprites[o.look] ? thumb(spritePic(o.look), 32) : ""), "Any picture on the Sprites tab, moving with the tags it has: Stand, Walk, Jump.")];
}

function powerProps(o) {                                       // on the Objects tab
  const after = () => { commit(); render(); }, head = choose("Gives", o, "gift", POWER_GIVES);
  if (o.gift !== "own") return [head, o.gift === "shield" ? "" : range("Lasts", o, "lasts", 1, 60, 1, "Seconds.", null, 20)];
  const shot = h("input", {type: "checkbox", checked: !!o.shoots, onchange: e => { powerShoots(o, e.target.checked); after(); }});
  return [head, h("p", {class: "note"}, "Start from an idea, then change what you like."), powerIdeas(() => o, after),
    h("h3", {}, "How it looks"), powerLook(o, () => o, after),
    h("h3", {}, "What it gives"),
    range("Runs", o, "runs", 25, 250, 5, "Percent of the hero's own speed. 100 is as always.", null, 100), range("Jumps", o, "leaps", 25, 180, 5, "Percent of the hero's own jump.", null, 100),
    range("Weighs", o, "weighs", 20, 200, 5, "Percent. Low falls slowly, high falls fast.", null, 100), range("Hearts back", o, "heals", 0, 99, 1, "When it is taken.", null, 0),
    tick("Takes one hit", o, "shield"), tick("Nothing can hurt you", o, "safe"), tick("Hurts enemies it touches", o, "ram"), tick("Coins come to you", o, "magnet"),
    tick("Jumps again in the air", o, "doublejump"), tick("Jumps off walls", o, "walljump"), tick("Flies while jump is held", o, "jet"),
    h("label", {class: "row"}, shot, "Shoots"),
    o.shoots ? [choose("Shot picture", o, "shot", names("sprites", "Pick one")), range("Shot speed", o, "shotSpeed", .5, 8, .25), range("Damage", o, "damage", 1, 50, 1, "", null, 1), range("Reaches this far", o, "range", 0, 30, 1, "In tiles. 0 means no limit.", null, 0), range("Time between", o, "rate", .1, 4, .1, "Seconds between shots.", null, .3)] : "",
    h("h3", {}, "How long"),
    choose("It ends", o, "until", [["time", "After some time"], ["hit", "When the hero is hit"], ["level", "At the end of the level"]]), !o.until || o.until === "time" ? range("Lasts", o, "lasts", 1, 60, 1, "Seconds. It blinks and beeps before it ends.", null, 20) : "",
    h("p", {class: "note"}, "One power at a time: a new one takes over. It is also lost with a life and in a new room. Flying, wall jumps and falling slowly are for jumping levels.")].flat(9);
}

function powerQuick(o, get, again, three, flag) {              // on the easy page
  const s = h("select", {onchange: () => { get().gift = POWER_GIVES[s.selectedIndex][0]; again(); }}, POWER_GIVES.map(([v, t]) => h("option", {selected: v === (o.gift || "shield")}, t))), out = [field("Gives", s)];
  const f = (k, t, help) => flag(t, o[k], (q, v) => q[k] = v, help), secs = () => three("Seconds", "lasts", [["5", 5], ["20", 20], ["40", 40]]);
  if (o.gift !== "own") return [...out, o.gift && o.gift !== "shield" ? secs() : ""];
  out.push(powerIdeas(get, again), ...powerLook(o, get, again), three("Runs", "runs", [["Slow", 70], ["As always", 100], ["Fast", 170]]), three("Jumps", "leaps", [["Low", 75], ["As always", 100], ["High", 130]]), three("Falls", "weighs", [["Slowly", 50], ["As always", 100], ["Fast", 150]]),
    h("div", {class: "row"}, f("shield", "Takes a hit"), f("safe", "Can't be hurt"), f("ram", "Hurts enemies"), f("magnet", "Coin magnet"), f("doublejump", "Double jump"), f("walljump", "Wall jump"), f("jet", "Flies", "While jump is held"), flag("Shoots", o.shoots, powerShoots)),
    h("div", {class: "pick3"}, h("span", {}, "Ends"), [["After a time", "time"], ["When hit", "hit"], ["With the level", "level"]].map(([t, v]) => btn(t, () => { get().until = v; again(); }, {class: "small" + ((o.until || "time") === v ? " on" : "")}))));
  if (!o.until || o.until === "time") out.push(secs());
  return out;
}
