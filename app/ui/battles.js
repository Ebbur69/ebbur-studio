"use strict";
/* The Battles page: a team, creatures, what they can do and who fights whom. Turn by turn, for games seen from above. */
const B_TYPES = ["Plain", "Flame", "Water", "Leaf", "Stone", "Spark", "Shadow", "Light"].map((t, i) => [i, t]);
const B_EFFECTS = [["", "Only hurts"], ["heal", "Heals a friend"], ["poison", "Poison"], ["sleep", "Puts to sleep"], ["drain", "Steals health"], ["weaken", "Less protected"], ["boost", "A friend hits harder"]];
const newCreature = name => ({name, sprite: 0, type: 0, hp: 20, att: 10, def: 8, spd: 8, tp: 10, xp: 10, coins: 3, catch: 30, grow: 0, into: -1, moves: []});
const battleOf = () => P.battle = Object.assign({on: false, front: 2, song: -1, picture: -1, healObj: -1, healBy: 20, netObj: -1, catch: false}, P.battle, {
  gear: P.battle?.gear || [], combos: P.battle?.combos || [], moves: P.battle?.moves || [], creatures: P.battle?.creatures || [], team: P.battle?.team || []});
const cNames = none => [...(none ? [[-1, none]] : []), ...(P.battle?.creatures || []).map((c, i) => [i, c.name || "(no name)"])];
const kindNames = (kinds, none) => [[-1, none], ...P.objects.map((o, i) => [i, o.name]).filter(([i]) => kinds.includes(P.objects[i].kind))];

/* a small field with a number */
function small(o, k, min, max, label, start = min) {
  const key = "b" + ++fieldNo;
  return h("label", {class: "mini-num"}, h("span", {class: "dim"}, label), h("input", {type: "number", min, max, value: o[k] ?? start, style: "width:66px", "aria-label": label,
    oninput: e => { if (e.target.value !== "") save1(o, k, clamp(Math.round(+e.target.value), min, max), null, key); }}));
}
/* a list of fighters: who and at which level */
function fighters(list, max, add) {
  const again = () => { commit(); render(); };
  return h("div", {}, list.map((t, i) => h("div", {class: "row"}, thumb(spritePic(P.battle?.creatures?.[t.c]?.sprite ?? -1), 28), options(t, "c", cNames("Pick a creature"), null, {"aria-label": "Creature"}), small(t, "level", 1, 50, "Level", 5),
    btn("✕", () => { list.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Remove"}))),
    list.length < max ? btn(add, () => { list.push({c: (P.battle?.creatures || []).length ? 0 : -1, level: 5}); again(); }, {class: "small"}) : "");
}
/* moves and creatures point at each other by number */
function dropBattle(list, i) {
  const b = battleOf(), f = v => v === i ? -1 : v > i ? v - 1 : v;
  b[list].splice(i, 1);
  b.combos = b.combos.map(c => list === "moves" ? {...c, m: f(c.m)} : {...c, who: c.who.map(f)});
  if (list === "moves") b.creatures.forEach(c => c.moves = (c.moves || []).map(m => ({...m, m: f(m.m)})).filter(m => m.m >= 0));
  else {
    const left = l => { const n = (l || []).map(t => ({...t, c: f(t.c)})).filter(t => t.c >= 0); if (l) l.splice(0, l.length, ...n); };
    b.creatures.forEach(c => { c.into = f(c.into ?? -1); }); b.gear = b.gear.filter(g => g.who !== i); b.gear.forEach(g => { g.who = f(g.who ?? -1); });
    left(b.team); P.objects.forEach(o => left(o.troop)); P.levels.forEach(l => left(l.wild?.list));
    const acts = d => (d || []).forEach(a => { left(a.foes); if (a.act === "join") a.c = f(a.c ?? -1); (a.answers || []).forEach(q => acts(q.do)); });
    P.rules.forEach(r => acts(r.do));
  }
  commit(); render();
}
/* called by core.js when something in another list moves */
function remapBattle(list, at) {
  const b = P.battle;
  if (!b) return;
  if (list === "sprites") (b.creatures || []).forEach(c => at(c, "sprite"));
  if (list === "objects") { at(b, "healObj"); at(b, "netObj"); (b.gear || []).forEach(g => at(g, "obj")); }
  if (list === "songs") at(b, "song");
  if (list === "pictures") { at(b, "picture"); P.levels.forEach(l => l.wild && at(l.wild, "picture")); }
}
/* on the right side of the level */
function wildPanel(l) {
  if (!P.battle?.on || l.mode !== "topdown") return [];
  const w = l.wild?.list ? l.wild : null;
  const out = [tick("Wild creatures", {get on() { return !!w; }, set on(v) { if (v) l.wild = {picture: -1, chance: 12, everywhere: false, max: 1, ...l.wild, list: []}; else if ((l.wild.picture ?? -1) >= 0) l.wild = {picture: l.wild.picture}; else delete l.wild; }}, "on", "A battle can start while the player walks in tall grass.", () => { commit(); render(); })];
  if (!w) return out;
  const again = () => { commit(); render(); };
  out.push(range("How often", w, "chance", 1, 60, 1, "Percent for each step.", null, 12), range("Most at once", w, "max", 1, 3, 1, "", null, 1), tick("Everywhere, not only in tall grass", w, "everywhere", "For caves and mazes."),
    choose("Battle background", w, "picture", names("pictures", "The same as on the Battles page")),
    w.list.map((c, i) => h("div", {class: "card"}, h("div", {class: "row"}, options(c, "c", cNames("Pick a creature"), null, {"aria-label": "Creature"}), btn("✕", () => { w.list.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Remove"})),
      h("div", {class: "row"}, small(c, "lo", 1, 50, "Level", 2), small(c, "hi", 1, 50, "to", 4)), small(c, "weight", 1, 100, "How common", 10))),
    w.list.length < 12 ? btn("+ Add a creature", () => { w.list.push({c: P.battle.creatures.length ? 0 : -1, lo: 2, hi: 4, weight: 10}); again(); }, {class: "small"}) : "");
  return out;
}

let bAt = {tab: "creatures", creature: 0};
TABS.Battles = () => {
  const b = battleOf(), again = () => { commit(); render(); };
  const tabs = h("div", {class: "row"}, [["creatures", "Creatures and people"], ["moves", "Moves"], ["together", "Moves together"], ["team", "The team"], ["how", "How battles work"]].map(([k, t]) => btn(t, () => { bAt.tab = k; render(); }, {class: bAt.tab === k ? "on" : ""})));
  const top = h("div", {class: "card"}, tick("This game has turn-based battles", b, "on", "", again), h("p", {class: "dim"}, "For adventures seen from above. Battles start in tall grass, when an enemy with fighters touches the player, or from a rule: “When the player touches the captain, start a battle.”"));
  let page;
  if (!b.on) page = "";
  else if (bAt.tab === "how") page = h("div", {class: "card"}, range("Fighters side by side", b, "front", 1, 3, 1, "How many of the team fight at once. The others can be swapped in."), choose("Music", b, "song", names("songs", "The level's own")),
    choose("Background", b, "picture", names("pictures", "The level's own")), choose("Thing that heals", b, "healObj", kindNames(["collectible", "item"], "None"), "Must be collected on its own: tick that on the Objects page."), range("Heals", b, "healBy", 1, 250, 1),
    tick("Wild creatures can be caught", b, "catch", "", again), b.catch ? choose("Thing to catch with", b, "netObj", kindNames(["collectible", "item"], "Nothing needed")) : "",
    partyPart(b, again), wornPart(b, again));
  else if (bAt.tab === "team") page = h("div", {class: "card"}, h("p", {class: "dim"}, "Who the player has from the beginning. More can join by a rule, or be caught. Six at most."), fighters(b.team, 6, "+ Add to the team"));
  else if (bAt.tab === "together") page = togetherPage(b, again);
  else if (bAt.tab === "moves") page = [b.moves.map((m, i) => { const key = "m" + ++fieldNo; return h("div", {class: "card"}, h("div", {class: "row"}, h("input", {value: m.name || "", maxLength: 12, style: "width:150px", "aria-label": "Name", oninput: e => save1(m, "name", e.target.value, null, key)}),
      options(m, "type", B_TYPES, null, {"aria-label": "Type"}), options(m, "effect", B_EFFECTS, null, {"aria-label": "What it does"}), h("span", {class: "grow"}), btn("✕", () => dropBattle("moves", i), {class: "small danger", "aria-label": "Remove"})),
      h("div", {class: "row"}, small(m, "power", 0, 60, "Power", 8), small(m, "cost", 0, 99, "Costs", 3), small(m, "rate", 1, 100, "Hits, %", 95), tick("Everybody at once", m, "all"))); }),
    b.moves.length < 120 ? btn("+ New move", () => { b.moves.push({name: "New move", type: 0, power: 10, cost: 3, rate: 95, effect: "", all: false}); again(); }) : ""];
  else {
    const c = b.creatures[bAt.creature = clamp(bAt.creature, 0, Math.max(0, b.creatures.length - 1))];
    const list = h("div", {class: "list", style: "width:190px;flex:none"}, b.creatures.map((q, i) => btn([thumb(spritePic(q.sprite), 28), h("span", {}, q.name || "(no name)")], () => { bAt.creature = i; render(); }, {class: "item" + (i === bAt.creature ? " on" : "")})),
      b.creatures.length < 120 ? btn("+ New creature", () => { b.creatures.push(newCreature("Creature")); bAt.creature = b.creatures.length - 1; again(); }) : "");
    page = h("div", {class: "row", style: "align-items:flex-start;flex-wrap:nowrap"}, list, !c ? h("p", {class: "dim grow"}, "Make your first creature. A hero is a creature too.") : h("div", {class: "card grow"},
      h("div", {class: "row"}, thumb(spritePic(c.sprite), 64), h("div", {class: "grow"}, text("Name", c, "name", "", again, 10), choose("Picture", c, "sprite", names("sprites"), "", again), choose("Type", c, "type", B_TYPES, "Water beats Flame, Flame beats Leaf, Leaf beats Water, and so on."), tick("This is a person", c, "hero", "Always fights, with the creatures beside. Cannot be caught.", again))),
      range("Health", c, "hp", 1, 200, 1), range("Strength", c, "att", 1, 100, 1), range("Protection", c, "def", 1, 100, 1), range("Quickness", c, "spd", 1, 100, 1, "The quickest goes first."), range("Magic", c, "tp", 0, 100, 1, "Moves cost magic."),
      h("p", {class: "note"}, "These are the numbers at the start. They grow with every level."),
      h("h3", {}, "Moves"), (c.moves = c.moves || []).map((m, i) => h("div", {class: "row"}, options(m, "m", [[-1, "Pick a move"], ...b.moves.map((q, n) => [n, q.name])], null, {"aria-label": "Move"}), small(m, "level", 1, 50, "Learned at level", 1), btn("✕", () => { c.moves.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Remove"}))),
      btn("+ Move", () => { c.moves.push({m: b.moves.length ? 0 : -1, level: 1}); again(); }, {class: "small"}),
      h("h3", {}, "When it is beaten"), range("Experience", c, "xp", 0, 250, 1), range("Coins", c, "coins", 0, 250, 1), b.catch && !c.hero ? range("Easy to catch", c, "catch", 0, 100, 1, "0 = cannot be caught.") : "",
      h("h3", {}, "Growing up"), range("Changes at level", c, "grow", 0, 50, 1, "0 = never."), choose("Turns into", c, "into", cNames("Nothing")),
      h("div", {class: "row"}, btn("Copy", () => { b.creatures.push({...clone(c), name: (c.name || "").slice(0, 8) + " 2"}); bAt.creature = b.creatures.length - 1; again(); }, {class: "small"}), btn("Remove", () => dropBattle("creatures", bAt.creature), {class: "small danger"}))));
  }
  return h("div", {class: "mid", style: "height:100%", "data-keep": "battles" + bAt.tab}, h("div", {class: "page"}, top, b.on ? tabs : "", page));
};
