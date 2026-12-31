// What a boss does: its list of moves, ready-made fights, and moves of your own.
const MOVES = [["wait", "Stands still"], ["walk", "Walks towards the player"], ["jump", "Jumps at the player"], ["charge", "Runs at full speed"], ["shoot", "Shoots at the player"], ["fan", "Shoots a fan of shots"], ["rain", "Lets shots rain down"], ["spawn", "Calls a helper"], ["hover", "Stays above the player"], ["vanish", "Vanishes and comes back"], ["bolt", "Shoots straight down"], ["beam", "Shoots to both sides"], ["spin", "Shots circle around it"], ["slam", "Leaps and slams the ground"], ["dig", "Digs down, comes up under the player"], ["pull", "Pulls the player towards it"],
  ["bombs", "Crosses and drops bombs"], ["ring", "Shoots in all directions"], ["dash", "Runs across and back"], ["chain", "Swings a chain of shots"], ["drop", "Rises out of sight, falls on the player"], ["quake", "Shakes the ground, stones fall"], ["own", "A move of your own"]];
const PATTERNS = {
  "Easy": [["walk", 3], ["wait", 1.5], ["jump", 2, 1], ["wait", 1.5]], "Shooter": [["walk", 2], ["shoot", 2, .7], ["wait", 1], ["fan", 2, 1], ["wait", 1.5]],
  "Wild": [["charge", 2], ["jump", 2, .8], ["wait", 1], ["fan", 1.5, .7], ["charge", 2], ["wait", 1]], "Flyer": [["hover", 3], ["fan", 2, 1], ["charge", 2], ["vanish", 1.5], ["rain", 2.5, .4], ["wait", 1]],
  "Bomber": [["bombs", 4, .5], ["wait", 1.5], ["ring", 1.5, .75], ["hover", 2], ["bombs", 3, .3, {when: "under"}]],
  "Wrecker": [["chain", 3.5], ["wait", 2, 0, {open: true}], ["quake", 2.5, .4], ["wait", 1.5, 0, {open: true}], ["drop", 2.5, 0, {when: "under"}], ["wait", 2, 0, {open: true, when: "under"}]],
  "Two halves": [["walk", 2.5, 0, {when: "over"}], ["shoot", 2, .7, {when: "over"}], ["wait", 1.5], ["dash", 2.4, 0, {when: "under"}], ["ring", 1.5, .7, {when: "under"}], ["drop", 2.5, 0, {when: "under"}]],
};
const FIGHTS = {"Easy": "Walks, stops and jumps", "Shooter": "Keeps shooting", "Wild": "Runs and jumps at you", "Flyer": "Hangs above you and dives", "Bomber": "Flies over and drops bombs", "Wrecker": "Swings a chain; hurt it when it rests", "Two halves": "Becomes another boss at half health"};
const steps = k => PATTERNS[k].map(([d, time, every, more]) => ({do: d, time, every: every || .5, obj: -1, ...more}));
const setFight = (o, k) => { o.steps = steps(k); o.guarded = o.steps.some(s => s.open); if (k === "Flyer" || k === "Bomber") o.flies = true; };
const sameFight = o => Object.keys(PATTERNS).find(k => JSON.stringify(steps(k)) === JSON.stringify((o.steps || []).map(({do: d, time, every, obj, ...more}) => ({do: d, time, every, obj, ...more}))));
function bossQuick(o, target, t) {                           // in the box beside the boss in the level
  const now = sameFight(o), pick = h("select", {"aria-label": "How it fights", onchange: () => { if (pick.value) { setFight(target(), pick.value); commit(); render(); } }},
    now ? "" : h("option", {value: "", selected: true}, `Its own (${(o.steps || []).length} moves)`), Object.entries(FIGHTS).map(([k, v]) => h("option", {value: k, selected: k === now}, `${k}: ${v.toLowerCase()}`)));
  return h("div", {class: "pick3"}, h("span", {}, "Fights"), pick, btn("Attacks…", () => { target(); commit(); sel.objects = t.o; TAB = "Objects"; render(); setTimeout(() => document.getElementById("attacks")?.scrollIntoView(), 0); }, {class: "small", help: "Choose every attack, how long it takes and in what order"}), btn("▶ Try the fight", () => tryFight(P.objects[t.o]), {class: "small", help: "Starts the game beside the boss"}));
}
function tryFight(o) {                                        // plays the level where the boss is, with the hero beside it
  const n = P.objects.indexOf(o), i = P.levels.findIndex(l => l.things.some(t => t.o === n));
  if (i < 0) return toast("Place the boss in a level first.");
  const l = P.levels[i], t = l.things.find(q => q.o === n), solid = (x, y) => ["solid", "oneway", "slope", "ice", "grass"].includes(P.tiles[l.map[y * l.w + x]]?.type), free = (x, y) => x > 0 && x < l.w && y > 0 && y < l.h && !solid(x, y) && !solid(x, y - 1);
  const flat = l.mode !== "platformer", spots = [];
  for (const dx of [-6, -7, -5, -8, -4, -3, 5, 6, 4, 7, 3, 8]) for (let dy = 0; dy < 9; dy++) for (const y of dy ? [t.y + dy, t.y - dy] : [t.y]) if (free(Math.round(t.x) + dx, Math.round(y)) && (flat || solid(Math.round(t.x) + dx, Math.round(y) + 1))) spots.push([Math.round(t.x) + dx, Math.round(y), dy]);
  const best = spots.sort((a, b) => a[2] - b[2])[0];
  if (!best) return toast("There is no room beside the boss. Use “Start here” in the level.");
  sel.levels = i; TAB = "Levels"; lv.go = [t.x, t.y]; render(); playFrom(best);
}
const HALVES = [["", "Always"], ["over", "Over half health"], ["under", "Under half health"], ["near", "The player is near"], ["far", "The player is far away"]];
const OWN = {go: "still", pace: 1, shots: 3, aim: "player", spread: 20, fast: 2, falls: false};
function ownMove(s) {                                         // a move where everything can be set
  for (const k in OWN) s[k] ??= OWN[k];
  return [choose("How it moves", s, "go", [["still", "Stands still"], ["to", "Towards the player"], ["away", "Away from the player"], ["across", "From side to side"], ["hop", "Hops, or up and down in the air"]]),
    s.go === "still" ? "" : range("Speed", s, "pace", .25, 8, .25), range("Shots at a time", s, "shots", 0, 8, 1, "0 = does not shoot.", true),
    s.shots ? [choose("Shoots", s, "aim", [["player", "At the player"], ["ahead", "Straight ahead"], ["up", "Up"], ["down", "Down"], ["any", "Anywhere"]]),
      s.shots > 1 ? range("Degrees between shots", s, "spread", 0, 180, 5, "45 with 8 shots goes all around.") : "", range("Speed of the shots", s, "fast", .5, 8, .25), tick("The shots fall", s, "falls")] : ""];
}
function bossMoves(o) {                                       // the list of moves, in the order the boss makes them
  o.steps = o.steps || [];
  const again = () => { commit(); render(); }, used = o.steps.some(s => ["shoot", "fan", "rain", "bolt", "beam", "spin", "slam", "bombs", "ring", "chain", "drop", "quake", "own"].includes(s.do));
  const swap = (i, j) => { [o.steps[i], o.steps[j]] = [o.steps[j], o.steps[i]]; again(); };
  return [h("h3", {id: "attacks"}, "Attacks"), h("p", {class: "note"}, "1. Start from a ready fight. 2. Change, add and move the attacks as you like."),
    h("div", {class: "looks"}, Object.entries(FIGHTS).map(([k, v]) => btn([h("b", {}, k), h("small", {}, v)], () => { setFight(o, k); again(); }, {class: "look" + (sameFight(o) === k ? " on" : ""), "aria-pressed": sameFight(o) === k}))),
    h("p", {class: "note"}, (o.mixes ? "The boss picks any of these, never the same twice in a row." : "The boss does these from the top down, then from the start again.") + " Below half health it gets faster."),
    h("div", {class: "row"}, btn("▶ Try the fight", () => tryFight(o), {class: "go", help: "Starts the level where this boss is, close to it"})),
    tick("Warns before each attack", o, "warns", "Stops, shivers and beeps for half a second, so the player can get ready."), tick("In any order", o, "mixes", "Harder to learn by heart.", render),
    tick("Can only be hurt in the moves you tick", o, "guarded"),
    o.steps.map((s, i) => h("div", {class: "card"}, h("div", {class: "row"}, h("b", {}, i + 1 + "."), options(s, "do", MOVES, null, {"aria-label": "Move " + (i + 1), class: "grow"}),
        btn("↑", () => swap(i, i - 1), {class: "small", disabled: !i, "aria-label": "Earlier"}), btn("↓", () => swap(i, i + 1), {class: "small", disabled: i === o.steps.length - 1, "aria-label": "Later"}), btn("✕", () => { o.steps.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Remove this move"})),
      range("For", s, "time", .2, 20, .1, "Seconds.", null, 2), ["shoot", "fan", "rain", "bolt", "beam", "jump", "bombs", "ring", "quake", "own"].includes(s.do) ? range("Time between", s, "every", .1, 4, .1, "Seconds.", null, .5) : "",
      s.do === "spawn" ? field("Helper", options(s, "obj", [[-1, "Pick one"], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => P.objects[n].kind.startsWith("enemy"))])) : "",
      field("When", options(s, "when", HALVES)), o.guarded ? tick("Can be hurt now", s, "open") : "", s.do === "own" ? ownMove(s) : "")),
    h("div", {class: "row"}, o.steps.length < 16 ? btn("+ Add a move", () => { o.steps.push({do: "wait", time: 1, every: .5, obj: -1}); again(); }, {class: "small go"}) : ""),
    used ? [choose("Shot picture", o, "shot", names("sprites", "Pick one")), range("Shot speed", o, "shotSpeed", .5, 8, .25)] : ""];
}
function goalPanel(l) {                                       // what has to be done before the goal of a level opens
  const has = l.things.some(t => P.objects[t.o]?.kind === "goal") || l.map.some(v => P.tiles[v]?.type === "goal");
  if (!has && !l.opens || ["race", "sport", "map", "puzzle"].includes(l.mode)) return [];
  const q = l.opens || {what: ""}, there = [...new Set(l.things.map(t => t.o))].filter(n => P.objects[n] && !["player", "goal", "sign", "decoration", "platform", "checkpoint", "enter", "spring", "spot"].includes(P.objects[n].kind));
  if (q.what === "some" && !there.includes(q.obj)) q.obj = there[0] ?? -1;
  const most = l.things.filter(t => t.o === q.obj).length;
  return [choose("The goal opens", q, "what", [["", "At once"], ["foes", "When all enemies are beaten"], ...there.length ? [["some", "When enough are taken or beaten"]] : []], "Until then the goal says what is missing.", () => { if (q.what) l.opens = q; else delete l.opens; render(); }),
    q.what === "some" ? field("Of what", options(q, "obj", there.map(n => [n, P.objects[n].name]), render)) : "",
    q.what === "some" ? range("How many", q, "n", 0, Math.max(1, most), 1, `0 = all of them. The level has ${most}.`, null, 0) : "",
    q.what ? text("The goal says", q, "text", "Empty = a ready sentence.") : ""];
}
