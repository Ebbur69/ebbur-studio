"use strict";
/* A level's own rules (l.twist): gravity, speed, abilities, an aim to win it by, and minigames. app/twists.py reads them,
   engine/minigame.h plays by them. "My game modes" are kept for all games by app/mine.py. */
const TWIST_TICKS = [["onehit", "One hit and you are out"], ["run", "Runs by itself"], ["nojump", "No jumping"], ["nohit", "No attacking"], ["mirror", "Left and right change places"], ["slip", "The ground is slippery"]];
const TWIST_ABLE = [["doublejump", "Double jump"], ["walljump", "Wall jump"], ["hook", "Hook"], ["jet", "Jetpack"], ["blimp", "Floating"], ["super", "Super form"]];
const NO_AIM = ["puzzle", "versus", "sport", "map"];                // these are won in their own way
const READY_MODES = [
  {name: "Moon walk", twist: {gravity: 45, jump: 110}},
  {name: "Speed run", twist: {speed: 150, text: "Hurry to the goal!"}, time: 60},
  {name: "Runner", twist: {run: true, onehit: true, text: "Jump!"}},
  {name: "Coin hunt", twist: {aim: {what: "collect", obj: -1, n: 10}, text: "Take 10 coins!"}, time: 45},
  {name: "Hold out", twist: {aim: {what: "survive"}, text: "Stay alive!"}, time: 30},
  {name: "Clean up", twist: {aim: {what: "defeat", n: 0}, text: "Beat them all!"}},
  {name: "Upside down", twist: {mirror: true, text: "Left is right!"}},
  {name: "Slippery", twist: {slip: true, speed: 120}},
  {name: "No jumping", twist: {nojump: true, off: ["doublejump", "walljump", "jet"]}},
];
let MODES_MINE = null;

const ownAim = l => !NO_AIM.includes(l.mode) && l.twist?.aim?.what && l.twist.aim.what !== "goal";
const isMini = l => !!l?.twist?.mini;
const levelTitle = (l, i) => `${i + 1}. ${l.name}${isMini(l) ? " (minigame)" : ""}`;

function twistPlain(t) {                                            // without what has no meaning
  const q = clone(t);
  for (const k of ["gravity", "speed", "jump"]) if (q[k] === 100) delete q[k];
  for (const k of Object.keys(q)) if (!q[k] || Array.isArray(q[k]) && !q[k].length) delete q[k];
  if (q.aim && (!q.aim.what || q.aim.what === "goal")) delete q.aim;
  return q;
}
function twistWords(l) {                                            // one line about what is different here
  const t = twistPlain(l.twist || {}), out = [];
  if (t.mini) out.push("minigame");
  if (ownAim(l)) out.push({survive: "survive", collect: `collect ${t.aim.n || 1}`, defeat: t.aim.n ? `beat ${t.aim.n}` : "beat all", score: `get ${t.aim.n || 1} points`}[t.aim.what]);
  for (const [k, name] of [["gravity", "gravity"], ["speed", "speed"], ["jump", "jump"]]) if (t[k]) out.push(`${name} ${t[k]} %`);
  TWIST_TICKS.forEach(([k, name]) => { if (t[k]) out.push(name.toLowerCase()); });
  (t.on || []).forEach(k => out.push("with " + TWIST_ABLE.find(q => q[0] === k)?.[1].toLowerCase()));
  (t.off || []).forEach(k => out.push("without " + TWIST_ABLE.find(q => q[0] === k)?.[1].toLowerCase()));
  return out.join(", ");
}

function useMode(l, m) {
  const mini = isMini(l);
  l.twist = clone(m.twist || {});
  if (mini) l.twist.mini = true; else delete l.twist.mini;          // whether it is a minigame belongs to the level
  if (l.twist.aim?.what === "collect" && m.thing) {                 // own things have other numbers in another game
    const at = P.objects.findIndex(o => o.kind === "collectible" && o.own && o.name === m.thing);
    l.twist.aim.obj = at;
    if (at < 0) toast(`This game has no "${m.thing}", so coins are collected instead.`);
  }
  if (Number.isInteger(m.time)) l.time = m.time;
  commit(); render();
}
function keepMode(l) {
  const box = h("input", {value: l.name || "My mode", maxLength: 38});
  const save = async () => {
    const name = box.value.trim() || "My mode", mode = {name, twist: twistPlain(l.twist || {}), time: l.time || 0}, thing = P.objects[mode.twist.aim?.obj];
    delete mode.twist.mini;
    if (thing) { mode.thing = thing.name; mode.twist.aim.obj = -1; }
    try {
      MODES_MINE = (await api("modes")).modes;
      const old = MODES_MINE.find(q => q.mode.name.toLowerCase() === name.toLowerCase());
      if (old && !await sure(`Replace the "${old.mode.name}" you have saved?`)) return;
      await api("keepmode", {id: old?.id, mode});
      toast("Saved. You find it under Game modes in all your games.");
    } catch (e) { toast(e.message); }
  };
  dialog("Save as my game mode", h("div", {}, field("Name", box), h("p", {class: "note"}, "The rules, the aim and the time of this level, to use in other levels and games.")), [["Cancel"], ["Save", () => { save(); }, "go"]]);
}
async function pickMode(l) {
  try { MODES_MINE = (await api("modes")).modes; } catch (e) { MODES_MINE = []; toast(e.message); }
  const about = m => twistWords({mode: l.mode, twist: m.twist}) + (m.time ? `, ${m.time} seconds` : "");
  const card = (m, more) => h("div", {class: "row"}, btn([h("b", {}, m.name), h("div", {class: "dim"}, about(m))], () => { d.close(); useMode(l, m); }, {class: "grow", style: "text-align:left"}), more || "");
  const mine = h("div", {});
  const fill = () => mine.replaceChildren(...MODES_MINE.length ? MODES_MINE.map(q => card(q.mode, btn("Delete", async () => {
    if (!await sure(`Delete "${q.mode.name}" from my game modes?`)) return;
    try { await api("dropmode", {id: q.id}); MODES_MINE = MODES_MINE.filter(o => o !== q); fill(); } catch (e) { toast(e.message); }
  }, {class: "small danger"}))) : [h("p", {class: "note"}, "None yet. Set the rules of a level as you like, and press Save as mine.")]);
  fill();
  const d = dialog("Game modes", h("div", {style: "max-height:60vh;overflow:auto"}, h("h3", {}, "Mine"), mine, h("h3", {}, "Ready"), READY_MODES.map(m => card(m))), [["Cancel"]]);
}

function twistPanel(l) {
  if (l.mode === "map") return [];
  const t = l.twist = l.twist || {}, words = twistWords(l), aims = !NO_AIM.includes(l.mode), foot = !["race", "sport", "puzzle"].includes(l.mode), out = [];
  const percent = (label, k, help) => range(label, t, k, 10, 300, 5, help, null, 100);
  const able = ([k, name]) => {
    const q = {v: (t.on || []).includes(k) ? "on" : (t.off || []).includes(k) ? "off" : ""};
    return choose(name, q, "v", [["", "As in the game"], ["on", "Always"], ["off", "Never"]], "", () => {
      for (const s of ["on", "off"]) { t[s] = (t[s] || []).filter(n => n !== k); if (q.v === s) t[s].push(k); }
      commit(); render();
    });
  };
  out.push(tick("This is a minigame", t, "mini", "It is not one of the levels that follow each other. A rule or an answer starts it with “Play a minigame”, and afterwards the player is back at the same place.", render));
  if (isMini(l)) {
    if (P.levels[0] === l) out.push(h("div", {class: "warn"}, h("p", {}, "This is the first level, so the game begins here. Put another level before it.")));
    else if (!JSON.stringify([P.rules, P.menus || [], P.scenes || []]).includes(`"act":"play"`)) out.push(h("div", {class: "warn"}, h("p", {}, "Nothing starts it yet."), h("div", {class: "row"}, btn("Make a rule for it", () => miniRule(l), {class: "small"}))));
  }
  if (aims) {
    const q = t.aim = t.aim || {what: "goal"}, own = P.objects.map((o, i) => [i, o]).filter(([, o]) => o.kind === "collectible" && o.own).map(([i, o]) => [i, o.name]);
    out.push(choose("Won by", q, "what", [["goal", "Reaching the goal"], ["collect", "Collecting"], ["defeat", "Beating enemies"], ["score", "Getting points"], ["survive", "Staying alive until the time is up"]], "", () => {
      if (q.what === "collect") { q.obj = q.obj ?? -1; q.n = q.n || 5; }
      if (q.what === "score") q.n = Math.max(q.n || 0, 1000);
      if (q.what === "defeat") q.n = 0;
      if (q.what === "survive" && !l.time) l.time = 30;
      commit(); render();
    }));
    if (q.what === "collect") out.push(field("What", options(q, "obj", [[-1, "Coins"], ...own])), range("How many", q, "n", 1, 99, 1, "", null, 5));
    if (q.what === "defeat") out.push(range("How many", q, "n", 0, 99, 1, "0 = everyone in the level.", null, 0));
    if (q.what === "score") out.push(range("Points", q, "n", 100, 9900, 100, "Counted from when the level begins.", null, 1000));
  }
  if (!["sport", "race"].includes(l.mode)) out.push(range("Time", l, "time", 0, 600, 5, ownAim(l) && t.aim.what === "survive" ? "Seconds to hold out." : "Seconds. 0 = no time limit.", null, 0));
  out.push(text("Said at the start", t, "text", "Shown for a moment when the level begins.", null, 38));
  if (foot) {
    if (l.mode === "platformer") out.push(percent("Gravity, %", "gravity", "100 = as in the rest of the game."), percent("Jump, %", "jump", ""));
    out.push(percent("Speed, %", "speed", "How fast the player moves here."));
    out.push(...TWIST_TICKS.filter(([k]) => !(l.mode !== "platformer" && ["slip", "run"].includes(k)) && !(k === "nojump" && !["platformer", "brawl"].includes(l.mode))).map(([k, name]) => tick(name, t, k, "")));
    if (l.mode === "platformer") out.push(h("details", {class: "keys"}, h("summary", {}, "Abilities"), TWIST_ABLE.map(able)));
  }
  out.push(h("div", {class: "row"}, btn("Game modes …", () => pickMode(l), {class: "small", help: "Ready sets of rules, and those you have saved."}), words ? btn("Save as mine", () => keepMode(l), {class: "small"}) : "",
    words ? btn("Back to normal", () => { delete l.twist; commit(); render(); }, {class: "small"}) : ""));
  return [h("details", {class: "keys", open: twistPanel.open === true || null, ontoggle: e => { twistPanel.open = e.target.open; }}, h("summary", {}, "Own rules and aim" + (words ? ": " + words : "")), out)];
}

function miniRule(l) {                                              // a first rule that starts it, to go on from
  const n = P.levels.indexOf(l), sign = P.objects.findIndex(o => o.kind === "npc" || o.kind === "sign");
  P.rules.push({when: "touch", obj: sign, n: 1, level: -1, repeat: true, do: [{act: "play", obj: -1, n}]},
    {when: "won", obj: -1, n, level: -1, repeat: false, do: [{act: "score", obj: -1, n: 1000}]});
  commit(); TAB = "Rules"; render();
  toast("Pick what the player has to touch, and what is won.");
}
