"use strict";
/* Battles, the rest: moves that two or three do together, a party of people beside the creatures, and what is worn. */
const B_SLOTS = [["weapon", "Weapon"], ["armour", "Armour"], ["charm", "Charm"]];

function togetherPage(b, again) {
  const pick = (c, i, none) => options(c.who, i, cNames(none), again, {"aria-label": "Who"});
  return h("div", {class: "card"}, h("p", {class: "dim"}, "When everybody in the row stands in the battle, the first one to act can choose the move. All of them pay for it and use up their turn, and it hits harder. Enemies can do it too."),
    b.combos.map((c, i) => h("div", {class: "row"}, pick(c, 0, "Pick a creature"), h("span", {}, "+"), pick(c, 1, "Pick a creature"), h("span", {}, "+"), c.who.length > 2 ? pick(c, 2, "Nobody more") : btn("One more", () => { c.who.push(-1); again(); }, {class: "small"}),
      h("span", {}, "="), options(c, "m", [[-1, "Pick a move"], ...b.moves.map((m, n) => [n, m.name])], null, {"aria-label": "Move"}), btn("✕", () => { b.combos.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Remove"}))),
    b.combos.length < 40 ? btn("+ Move together", () => { b.combos.push({who: [-1, -1], m: -1}); again(); }, {class: "small"}) : "");
}
function partyPart(b, again) {
  const people = b.creatures.some(c => c.hero);
  return [h("h3", {}, "People and creatures"), h("p", {class: "dim"}, "Tick “This is a person” on a creature, and it always fights. The creatures you catch stand beside."),
    people ? choose("Creatures beside the people", b, "beside", [[0, "None"], [1, "One"], [2, "Two"]], "Only as many as there is room for: see “Fighters side by side”.") : "",
    tick("Creatures can rest at home", b, "rest", "When the team is full, those you catch go home to rest. Change them on the team page: press Start and then C.")];
}
function wornPart(b, again) {
  return [h("h3", {}, "Weapons and armour"), h("p", {class: "dim"}, b.worn ? "One in the team puts the thing on. Everybody can wear one weapon, one armour and one charm." : "Who has the thing in the bag gets stronger."),
    tick("One at a time wears each thing", b, "worn", "Chosen on the team page: press Start and then C.", again), tick("Shops show who gets stronger", b, "shopHelp"),
    b.gear.map((g, i) => h("div", {class: "row"}, options(g, "obj", kindNames(["item", "weapon"], "Pick a thing"), null, {"aria-label": "Thing"}), b.worn ? options(g, "slot", B_SLOTS, null, {"aria-label": "Worn as"}) : "", options(g, "who", cNames("Everybody"), null, {"aria-label": "Who"}),
      small(g, "att", 0, 100, "Strength"), small(g, "def", 0, 100, "Protection"), btn("✕", () => { b.gear.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Remove"}))),
    btn("+ Weapon or armour", () => { b.gear.push({obj: -1, who: -1, att: 5, def: 0, slot: "weapon"}); again(); }, {class: "small"})];
}
