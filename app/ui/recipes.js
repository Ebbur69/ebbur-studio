// Ready rules: pick one, answer a few questions, and it becomes ordinary rules. Reached from the Rules page and from Easy.
const isFoe = o => o.kind === "boss" || o.kind.startsWith("enemy"), say = text => ({act: "message", obj: -1, n: 1, text});
const REWARDS = [["score", "Points"], ["heal", "Hearts"], ["life", "Extra lives"], ["key", "Keys"], ["coins", "Coins"]], ENDS = [["next", "Go to the next level"], ["win", "Win the game"]];
const NEEDS = {                                                 // what can be picked: a label, which objects fit, and what is missing when none does
  foes: ["Who has to be beaten", isFoe, "an enemy"], foe: ["Which enemy", isFoe, "an enemy"], who: ["Who or what", o => !["player", "decoration"].includes(o.kind), "something to touch"],
  person: ["Who", o => ["sign", "spot", "shop"].includes(o.kind), "a sign or a person"], coin: ["What to collect", o => o.kind === "collectible", "something to collect"],
  item: ["What they want", o => o.kind === "item", "a thing for the bag"], way: ["What goes away", o => !["player", "decoration", "goal"].includes(o.kind), "a door or a block"],
  prize: ["What appears", o => o.kind !== "player", "something that can appear"]};
const FIRST = {foes: ["boss"], way: ["door", "gate", "block", "break"], prize: ["key", "goal", "item", "heart", "life", "collectible"], who: ["sign", "button", "item", "power"], person: ["sign"]};   // what is picked from the start
const RECIPES = [
  ["Enemies", "The door opens when the enemies are beaten", "Beat them all, and what blocks the way is gone.", {foes: 1, way: 1, text: "The way is open!"}, q => [beaten(q, [say(q.text), {act: "remove", obj: q.way, n: 1}])]],
  ["Enemies", "Something appears when the enemies are beaten", "A key, a goal or a treasure that is hidden until then.", {foes: 1, prize: 1, text: ""}, q => [beaten(q, [{act: "appear", obj: q.prize, n: 1}, say(q.text)])]],
  ["Enemies", "Beat them to finish the level", "A boss fight, or a room full of enemies.", {foes: 1, end: 1, text: "You did it!"}, q => [beaten(q, [say(q.text), {act: q.end, obj: -1, n: 1}])]],
  ["Enemies", "A reward for every beaten enemy", "Points, hearts, keys or coins each time.", {foe: 1, reward: "coins", n: 5}, q => [{when: "defeat", obj: q.foe, n: 1, repeat: true, do: [{act: q.reward, obj: -1, n: q.n}]}]],
  ["People", "A message when the level starts", "Says hello, or what to do. Only the first time.", {text: "Find the way out!"}, q => [{when: "start", obj: -1, n: 1, first: true, do: [say(q.text)]}]],
  ["People", "Somebody says something", "When the player touches them. Works for things too.", {who: 1, text: "Hello there!"}, q => [{when: "touch", obj: q.who, n: 1, repeat: true, do: [say(q.text)]}]],
  ["People", "Somebody wants a thing", "Bring it, and the way opens. The player keeps the thing.", {person: 1, item: 1, way: 1, ask: "I have lost something. Can you find it?", text: "You found it! Come right in."}, q => [
    {when: "touch", obj: q.person, n: 1, repeat: true, lacks: q.item, do: [say(q.ask)]}, {when: "touch", obj: q.person, n: 1, repeat: false, has: q.item, do: [say(q.text), {act: "remove", obj: q.way, n: 1}]}]],
  ["People", "Somebody takes you to another level", "Asks first: yes or no.", {who: 1, to: 1, text: "Shall we go?"}, q => [{when: "touch", obj: q.who, n: 1, repeat: true, do: [{act: "ask", obj: -1, n: 1, text: q.text, answers: [{text: "Yes", do: [{act: "goto", obj: -1, n: q.to}]}, {text: "No", do: []}]}]}]],
  ["Things", "Touch this to open that", "A lever, a book, a strange stone …", {who: 1, way: 1}, q => [{when: "touch", obj: q.who, n: 1, repeat: false, do: [{act: "remove", obj: q.way, n: 1}]}]],
  ["Things", "Collect enough to open the way", "Ten coins, three stars …", {coin: 1, n: 10, way: 1, text: "That is enough. The way is open!"}, q => [{when: "count", obj: q.coin, n: q.n, repeat: false, do: [say(q.text), {act: "remove", obj: q.way, n: 1}]}]],
  ["Things", "A reward at a number of points", "The classic: an extra life at 5000.", {points: 5000, reward: "life", n: 1}, q => [{when: "score", obj: -1, n: q.points, repeat: false, do: [{act: q.reward, obj: -1, n: q.n}]}]],
  ["Time", "Hurry up!", "After a while the music changes and a text warns.", {time: 60, song: 1, text: "Hurry up!"}, q => [{when: "time", obj: -1, n: q.time, repeat: false, do: [{act: "music", obj: -1, n: q.song}, say(q.text)]}]],
  ["Time", "Dangerous air", "Takes a heart again and again until the level is done.", {time: 15, hurt: 1}, q => [{when: "every", obj: -1, n: q.time, repeat: true, do: [{act: "hurt", obj: -1, n: q.hurt}]}]]];
const beaten = (q, acts) => ({when: q.foes < 0 ? "cleared" : "gone", obj: q.foes, n: 1, repeat: false, do: acts});

const inLevel = (l, n) => !!l?.things.some(t => t.o === n);
function fitting(need, l) {                                     // [number, name], the ones in the level first
  const [, ok] = NEEDS[need], first = FIRST[need] || [], rank = n => (inLevel(l, n) ? 0 : 100) + (first.indexOf(P.objects[n].kind) + 1 || 50);
  return P.objects.map((o, n) => [n, o]).filter(([, o]) => ok(o)).sort((a, b) => rank(a[0]) - rank(b[0])).map(([n, o]) => [n, o.name + (!l || inLevel(l, n) ? "" : " (not in this level yet)")]);
}
const missing = asks => Object.keys(asks).filter(k => NEEDS[k] && !P.objects.some(NEEDS[k][1])).map(k => NEEDS[k][2]);

/* a rule in one line, for the list of what the game has */
function ruleLine(r) {
  const name = n => P.objects[n]?.name || "?", said = s => "“" + (s.length > 40 ? s.slice(0, 39) + "…" : s) + "”";
  const end = ABOUT.includes(r.when) || r.when === "has" ? " " + name(r.obj) : ["score", "keys", "time", "every", "count", "number"].includes(r.when) ? ` (${r.n}${r.when === "count" ? " " + name(r.obj) : ""})` : "";
  const acts = r.do.map(a => (ACT.find(([v]) => v === a.act)?.[1] || a.act) + (a.text ? " " + said(a.text) : ["remove", "appear", "give", "take"].includes(a.act) ? " " + name(a.obj) : REWARDS.some(([v]) => v === a.act) || a.act === "hurt" ? " " + a.n : ""));
  const when = WHEN.find(([v]) => v === r.when)?.[1] || r.when;
  return `${when[0].toUpperCase() + when.slice(1)}${end} → ${acts.join(", ") || "nothing yet"}${r.level >= 0 && P.levels[r.level] ? ` (level ${r.level + 1})` : ""}`;
}

function readyRules() {
  const groups = [...new Set(RECIPES.map(r => r[0]))], list = h("div", {class: "myrules"});
  const fill = () => list.replaceChildren(...(P.rules.length ? [h("h3", {}, "Rules in the game now"), ...P.rules.map((r, i) => h("div", {class: "row"}, h("span", {class: "grow"}, ruleLine(r)),
    btn("✕", () => { P.rules.splice(i, 1); commit(); render(); fill(); }, {class: "small danger", "aria-label": "Delete this rule", title: "Delete this rule (Undo brings it back)"})))] : []));
  fill();
  const box = dialog("Ready rules", h("div", {class: "recipes"}, h("p", {class: "dim"}, "Pick what should happen. You answer a few questions, and the rule is done."),
    groups.map(g => [h("h3", {}, g), h("div", {class: "looks"}, RECIPES.filter(r => r[0] === g).map(r => { const no = missing(r[3]); return btn([h("b", {}, r[1]), h("small", {}, no.length ? "First you need " + no.join(" and ") + "." : r[2])], () => { box.done(); askRule(r); }, {class: "look", disabled: !!no.length}); }))]), list));
}

/* the questions of one of them */
function askRule([, title, about, asks, make]) {
  const q = {...asks, level: sel.levels}, body = h("div", {}), l = () => P.levels[q.level];
  const number = (label, k, max) => field(label, h("input", {type: "number", min: 1, max, value: q[k], oninput: e => q[k] = clamp(Math.round(+e.target.value) || 1, 1, max)}));
  const words = (label, k) => field(label, h("input", {value: q[k], maxLength: 400, placeholder: "Leave it empty for no text", oninput: e => q[k] = e.target.value}));
  for (const k of Object.keys(asks)) if (NEEDS[k]) q[k] = fitting(k, l())[0][0];
  if ("foes" in asks && (P.objects[q.foes].kind !== "boss" || !inLevel(l(), q.foes))) q.foes = -1;
  if ("to" in asks) q.to = Math.min(sel.levels + 1, P.levels.length - 1);
  if ("song" in asks) q.song = P.songs.length > 1 ? 1 : 0;
  const draw = () => body.replaceChildren(h("p", {class: "dim"}, about),
    choose2("In which level", q, "level", [...P.levels.map((v, i) => [i, `${i + 1}. ${v.name}`]), [-1, "All levels"]]),
    ...Object.keys(asks).map(k => NEEDS[k] ? choose2(NEEDS[k][0], q, k, [...(k === "foes" ? [[-1, "All the enemies"]] : []), ...fitting(k, l())]) : k === "end" ? choose2("And then", q, "end", ENDS) : k === "reward" ? choose2("Reward", q, "reward", REWARDS)
      : k === "to" ? choose2("To which level", q, "to", P.levels.map((v, i) => [i, `${i + 1}. ${v.name}`])) : k === "song" ? choose2("Music", q, "song", P.songs.map((s, i) => [i, s.name])) : k === "text" ? words("What it says", k) : k === "ask" ? words("What they say first", k)
      : k === "points" ? number("At how many points", k, 60000) : k === "time" ? number("Seconds", k, 999) : number(k === "hurt" ? "Hearts each time" : "How many", k, k === "n" && asks.reward ? q.reward === "score" ? 60000 : 99 : 99)),
    "prize" in asks ? h("p", {class: "note"}, "What appears is hidden in the level for you, if it is not hidden already.") : "");
  body.addEventListener("change", e => { if (e.target.tagName === "SELECT") draw(); });
  if ("end" in asks) q.end = sel.levels === P.levels.length - 1 ? "win" : "next";
  draw();
  dialog(title, body, [["Back", () => readyRules()], ["Add the rule", () => {
    const made = make(q).map(r => ({level: q.level, ...r, do: r.do.filter(a => a.act !== "message" || a.text.trim())}));
    if (!made.some(r => r.do.length)) { toast("Write what it should say first."); return false; }
    if ("foes" in asks && "prize" in asks && q.foes === q.prize) { toast("The ones to beat cannot be what appears."); return false; }
    if (P.rules.length + made.length > 250) { toast("The game has as many rules as it can hold."); return false; }
    P.rules.push(...made);
    const gone = Object.keys(asks).filter(k => NEEDS[k] && q[k] >= 0 && q.level >= 0 && !inLevel(l(), q[k])).map(k => P.objects[q[k]].name);
    if ("prize" in asks) for (const v of q.level < 0 ? P.levels : [l()]) { const there = v.things.filter(t => t.o === q.prize); if (!there.some(t => t.hidden)) there.forEach(t => t.hidden = true); }
    commit(); render();
    toast(gone.length ? `The rule is added. Now place ${gone.join(" and ")} in the level${"prize" in asks && gone.includes(P.objects[q.prize].name) ? ", and press Hidden" : ""}.` : "The rule is added. Press Play to try it.");
  }, "go"]]);
}
