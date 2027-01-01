"use strict";
/* Shared helpers: page building, project state, undo, saving. */
let P = null, FILE = "", TAB = "Game";
const sel = {tiles: 1, sprites: 0, objects: 0, levels: 0, sounds: 0, songs: 0};
const TABS = {Game: 0, Levels: 0, Tiles: 0, Sprites: 0, Objects: 0, Rules: 0, Battles: 0, Screen: 0, Scenes: 0, Sound: 0, Music: 0, Code: 0};   // name -> function that returns the page
const easy = {on: localStorage.easy !== "0", shelf: "Ground", all: false, only: false, side: false, from: false, mute: false};
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const clone = v => JSON.parse(JSON.stringify(v));

function h(tag, props, ...kids) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(props || {})) {
    if (v === undefined || v === null || v === false) continue;
    if (k === "class") e.className = v;
    else if (k === "style") e.style.cssText = v;
    else if (k.startsWith("on") && typeof v === "function") e.addEventListener(k.slice(2), v);
    else if (k === "help") { e.dataset.help = v; e.title = v; }
    else if (k in e && k !== "list") e[k] = v;
    else e.setAttribute(k, v);
  }
  e.append(...kids.flat(9).filter(x => x !== null && x !== undefined && x !== false));
  return e;
}
const btn = (text, onclick, props) => h("button", {type: "button", onclick, ...props}, text);

async function api(name, body) {
  let r;
  try {
    r = await fetch("/api/" + name, {method: "POST", headers: {"X-Token": TOKEN, "Content-Type": "application/json"}, body: JSON.stringify(body || {})});
  } catch (e) { throw new Error("Ebbur Studio is not running any more. Close this window and start it again."); }
  const d = await r.json();
  if (!r.ok) throw new Error(d.error);
  return d;
}

/* ---- dialogs ---- */
function dialog(title, body, buttons) {
  const d = h("dialog", {}, h("h2", {}, title), body);
  const close = () => { d.close(); d.remove(); };
  d.append(h("div", {class: "row", style: "justify-content:flex-end;margin-top:14px"},
    (buttons || [["Close"]]).map(([t, f, c]) => btn(t, async () => { if (!f || await f() !== false) close(); }, {class: c || ""}))));
  d.addEventListener("cancel", e => { e.preventDefault(); close(); });
  document.body.append(d);
  d.showModal();
  d.done = close;
  return d;
}
const oops = e => dialog("That did not work", h("pre", {}, e.message || String(e)));
function toast(text) {
  document.querySelectorAll(".toast").forEach(t => t.remove());
  const t = h("div", {class: "toast", role: "status"}, text);
  document.body.append(t);
  setTimeout(() => t.remove(), 3500);
}

/* ---- undo and saving ---- */
let last = "", undos = [], redos = [], mergeKey = null, mergeTime = 0, dirty = false, saveTimer = 0, info = {notes: []};
function opened(file, project) {
  P = project; FILE = file; last = JSON.stringify(P); undos = []; redos = []; dirty = false;
  Object.assign(sel, {tiles: Math.min(1, P.tiles.length - 1), sprites: 0, objects: 0, levels: 0, sounds: 0, songs: 0});
  TAB = "Levels"; resetViews(); render(); check();
}
/* Call after every change. Changes with the same key close in time become one undo step. */
function commit(key) {
  const now = JSON.stringify(P);
  if (now === last) return;
  if (!(key && key === mergeKey && Date.now() - mergeTime < 900)) { undos.push(last); while (undos.length > 80 || (undos.length > 10 && undos.length * last.length > 2.5e8)) undos.shift(); }
  mergeKey = key || null; mergeTime = Date.now();
  last = now; redos = []; changed();
}
function changed() {
  dirty = true;
  clearTimeout(saveTimer);
  saveTimer = setTimeout(saveNow, 900);
  drawTop(); drawStatus();
}
async function saveNow() {
  if (!dirty || !P) return;
  dirty = false;
  clearTimeout(saveTimer);
  try { info.saved = (await api("save", {file: FILE, project: P})).saved; }
  catch (e) { dirty = true; info.saveError = e.message; drawStatus(); saveTimer = setTimeout(saveNow, 3000); return; }
  info.saveError = null;
  check();
}
let checking = 0;                                                // 1 = being checked, 2 = changed since, so once more
async function check() {
  if (checking) { checking = 2; return; }
  checking = 1;
  const saved = info.saved, saveError = info.saveError;
  try { info = await api("check", {project: P}); } catch (e) { info = {notes: [], problem: e.message}; }
  const again = checking === 2;
  checking = 0;
  Object.assign(info, {saved, saveError});
  if (again && P) check();
  drawStatus();
}
function step(from, to) {
  if (!P || !from.length) return;
  to.push(last); last = from.pop(); P = JSON.parse(last); mergeKey = null;
  for (const k in sel) if (Array.isArray(P[k])) sel[k] = clamp(sel[k], 0, Math.max(0, P[k].length - 1));
  changed(); render();
}
const undo = () => step(undos, redos), redo = () => step(redos, undos);
addEventListener("beforeunload", e => { if (dirty) { saveNow(); e.preventDefault(); } });

/* ---- the numbers that point from one list to another ---- */
function remap(list, f) {
  const at = (o, k) => { if (o && Number.isInteger(o[k]) && o[k] >= 0) o[k] = f(o[k]); };
  const each = (list, f) => list.forEach(a => { f(a); if (a.act === "ask") (a.answers || []).forEach(q => each(q.do || [], f)); });
  const acts = (names, key) => [...P.rules, ...(P.menus || []).flatMap(m => m.rows || [])].forEach(r => each(r.do || [], a => { if (names.includes(a.act)) at(a, key); }));
  remapBattle(list, at);
  remapScenes(list, at, acts);
  if (list === "tiles") P.levels.forEach(l => { for (const k of ["map", "back"]) if (l[k]) l[k] = l[k].map(v => Math.max(0, f(v))); });
  if (list === "tiles") P.levels.forEach(l => remapPlaced(l, f));
  if (list === "tiles") (P.stamps || []).forEach(s => s.cells = s.cells.map(v => v < 0 ? v : Math.max(0, f(v))));
  if (list === "sprites") P.objects.forEach(o => { at(o, "sprite"); at(o, "shot"); }), at(P.settings, "boom");
  if (list === "objects") {
    P.objects.forEach(o => { at(o, "drop"); at(o, "other"); at(o, "opener"); at(o, "money"); (o.steps || []).forEach(s => at(s, "obj")); (o.wares || []).forEach(w => at(w, "obj")); if (o.wares) o.wares = o.wares.filter(w => w.obj >= 0); }); at(P.settings, "partner");
    (P.stamps || []).forEach(s => { (s.things || []).forEach(t => at(t, "o")); s.things = (s.things || []).filter(t => t.o >= 0); });
    P.levels.forEach(l => { at(l.twist?.aim, "obj"); at(l.opens, "obj"); if (l.opens?.what === "some" && !(l.opens.obj >= 0)) delete l.opens; l.things.forEach(t => at(t, "o")); l.things = l.things.filter(t => t.o >= 0); });
    P.rules.forEach(r => { at(r, "obj"); at(r, "has"); at(r, "lacks"); }); acts(["remove", "appear", "give", "take", "walk", "look", "spend"], "obj");
  }
  if (list === "levels") { at(P.settings.titleMenu, "level"); P.levels.forEach(l => l.things.forEach(t => at(t, "to"))); P.rules.forEach(r => at(r, "level")); acts(["goto", "play"], "n");
    const about = r => ["won", "lost"].includes(r.when) && r.n >= 0;        // -1 means any minigame: rules about a deleted one go with it
    P.rules = P.rules.filter(r => !about(r) || f(r.n) >= 0); P.rules.filter(about).forEach(r => at(r, "n")); }
  if (list === "huds") P.levels.forEach(l => { at(l, "hudNo"); if (l.hud === "own" && l.hudNo < 0) l.hud = ""; });
  if (list === "pictures") P.levels.forEach(l => at(l, "picture"));
  if (list === "sounds") { P.objects.forEach(o => at(o, "sound")); Object.keys(P.settings.sounds || {}).forEach(k => at(P.settings.sounds, k)); acts(["sound"], "n"); }
  if (list === "songs") { P.levels.forEach(l => at(l, "music")); ["titleSong", "winSong", "overSong"].forEach(k => at(P.settings, k)); acts(["music"], "n"); }
}
function removeItem(list, i) {
  P[list].splice(i, 1);
  if (list === "tiles") remap(list, v => v === i ? 0 : v > i ? v - 1 : v); else remap(list, v => v === i ? -1 : v > i ? v - 1 : v);
  sel[list] = clamp(i, 0, Math.max(0, P[list].length - 1));
  commit(); render();
}
function moveItem(list, i, by) {
  const j = i + by;
  if (j < 0 || j >= P[list].length) return;
  const a = P[list];
  [a[i], a[j]] = [a[j], a[i]];
  remap(list, v => v === i ? j : v === j ? i : v);
  sel[list] = j; commit(); render();
}
function addItem(list, item) { P[list].push(item); sel[list] = P[list].length - 1; commit(); render(); }
function copyName(n) {                                         // the first number that no other name has
  const base = n.replace(/ \d+$/, ""), all = new Set([P.tiles, P.sprites, P.objects, P.levels, P.sounds, P.songs].flat().map(q => q?.name));
  let i = 2; while (all.has(base + " " + i)) i++;
  return base + " " + i;
}

/* ---- form fields: they write straight into an object ---- */
function field(label, input, help) { return h("label", {class: "f", help}, h("span", {}, label), input); }
let fieldNo = 0;
function save1(o, k, v, after, key) { o[k] = v; commit(key); if (after === true) render(); else if (after) after(v); }
function text(label, o, k, help, after, max) {
  const key = "f" + ++fieldNo;
  return field(label, h("input", {value: o[k] || "", maxLength: max || 60, oninput: e => save1(o, k, e.target.value, after, key)}), help);
}
function area(label, o, k, help, rows) {
  const key = "f" + ++fieldNo;
  return field(label, h("textarea", {value: o[k] || "", rows: rows || 3, oninput: e => save1(o, k, e.target.value, null, key)}), help);
}
function range(label, o, k, min, max, stepBy, help, after, start) {
  const key = "f" + ++fieldNo, v = o[k] ?? start ?? min;
  const r = h("input", {type: "range", min, max, step: stepBy, value: v}), n = h("input", {type: "number", min, max, step: stepBy, value: v, "aria-label": label});
  const set = (x, other) => { if (x === "" || isNaN(x)) return; x = clamp(+x, min, max); other.value = x; save1(o, k, x, after, key); };
  r.addEventListener("input", () => set(r.value, n)); n.addEventListener("input", () => set(n.value, r));
  n.addEventListener("change", () => n.value = o[k] ?? v);
  return field(label, h("div", {class: "rng"}, r, n), help);
}
function options(o, k, list, after, props) {              // list: [value, text]
  const e = h("select", {...props, onchange: () => save1(o, k, list[e.selectedIndex][0], after ?? true)}, list.map(([v, t]) => h("option", {selected: v === (o[k] ?? -1)}, t)));
  if (!list.some(([v]) => v === (o[k] ?? -1))) e.selectedIndex = o[k] == null ? 0 : -1;
  return e;
}
const choose = (label, o, k, list, help, after) => field(label, options(o, k, list, after), help);
function tick(label, o, k, help, after) {
  return h("label", {class: "row", help}, h("input", {type: "checkbox", checked: !!o[k], onchange: e => save1(o, k, e.target.checked, after ?? true)}), label);
}
const names = (list, none) => [...(none ? [[-1, none]] : []), ...P[list].map((x, i) => [i, x.name || "(no name)"])];

/* ---- the frame around the tabs ---- */
function drawTop() {
  const top = document.getElementById("top");
  if (!P) { top.replaceChildren(h("b", {}, "Ebbur Studio")); return; }
  if (easy.on) return easyTop(top);
  const scroll = top.querySelector("nav")?.scrollLeft;
  top.replaceChildren(
    btn("Projects", async () => { await saveNow(); P = null; startPage(); }, {help: "Back to the list of projects. Your work is saved by itself."}),
    h("span", {class: "name", title: P.title}, P.title || "My Game"),
    h("nav", {}, Object.keys(TABS).map(t => btn(t, () => { TAB = t; render(); }, {class: t === TAB ? "on" : "", help: TAB_HELP[t]}))),
    btn("Undo", undo, {disabled: !undos.length, help: "Ctrl+Z"}), btn("Redo", redo, {disabled: !redos.length, help: "Ctrl+Y"}),
    btn("Build ROM", buildRom, {help: "Makes a .bin file for emulators and flash cartridges."}),
    btn("Save as PC game", buildPc, {help: "Makes a Windows program (.exe) that anyone can start, without an emulator."}),
    btn("Guide", () => guide(TAB), {help: "F1: how everything works, page by page"}),
    btn("Easy", () => easyMode(true), {help: "The simple mode: only the level and a shelf of things to place. It is the same game."}),
    game ? btn("■ Edit", () => stopGame(true), {class: "go", id: "play", help: "Esc"}) : btn("▶ Play", () => playGame(), {class: "go", id: "play", help: "F5: play the whole game from the title screen."}));
  if (scroll) top.querySelector("nav").scrollLeft = scroll;
}
function drawStatus(help) {
  drawTip();
  const s = document.getElementById("status");
  if (!P) { s.replaceChildren(); return; }
  const n = info.notes?.length || 0;
  s.replaceChildren(h("span", {class: "help"}, help || ""),
    info.problem ? btn("Problem: click to read", () => dialog("The game can't be built yet", h("pre", {}, info.problem)), {class: "bad"}) :
      n ? btn(n + (n > 1 ? " tips" : " tip"), () => dialog("Tips", h("ul", {}, info.notes.map(t => h("li", {}, t))))) : "",
    info.patterns !== undefined ? h("span", {title: "How much of the console's video memory your pictures use"}, "Graphics ",
      h("meter", {min: 0, max: info.patternLimit, high: info.patternLimit * .85, value: info.patterns}), ` ${info.patterns} / ${info.patternLimit}`) : "", sizeMeter(),
    TAB === "Levels" && P.levels[sel.levels] ? h("span", {title: "A level can hold 99 objects"}, `Objects ${P.levels[sel.levels].things.length} / 99`) : "",
    TAB === "Levels" && P.levels[sel.levels] ? h("span", {title: "How many different tiles this level uses. It can use 1000."}, `Tiles ${new Set([0, ...P.levels[sel.levels].map]).size} / 1000`) : "",
    info.saveError ? h("span", {class: "bad", title: info.saveError}, "Not saved!") : h("span", {}, dirty ? "Saving…" : info.saved ? "Saved " + info.saved : "Saved"));
}
document.addEventListener("pointerover", e => { const t = e.target.closest?.("[data-help]"); if (P) document.querySelector("#status .help")?.replaceChildren(t ? t.dataset.help : ""); });
function render() {
  if (!P) return startPage();
  stopViews();
  const main = document.getElementById("main"), old = [...main.querySelectorAll("[data-keep]")].map(e => [e.dataset.keep, e.scrollTop, e.scrollLeft]);
  if (game && game.tab !== TAB) stopGame();
  if (game) { main.replaceChildren(game.box); drawTop(); drawStatus(); return; }
  main.replaceChildren(TABS[TAB]());
  for (const [k, y, x] of old) { const e = main.querySelector(`[data-keep="${k}"]`); if (e) { e.scrollTop = y; e.scrollLeft = x; } }
  views.forEach(f => f());
  drawTop(); drawStatus();
}
/* Canvases that need drawing once they are on the page, and timers that stop when the tab changes. */
let views = [], timers = [];
function stopViews() { views = []; timers.forEach(clearInterval); timers = []; }

let busy = false;
async function working(label, f) {
  if (busy) return;
  busy = true;
  const b = document.getElementById("play");
  if (b) { b.disabled = true; b.textContent = label; }
  try { return await f(); } catch (e) { oops(e); } finally { busy = false; drawTop(); }
}
const ownWindow = (level, project) => working("Building…", async () => {
  const r = await api("play", {project: project || P, level});
  toast("Your game is starting in its own window. Arrows move, Z jumps, X shoots, Enter is Start.");
  return r;
});
const buildRom = () => working("Building…", async () => {
  const r = await api("rom", {project: P});
  dialog("Your ROM is ready", h("div", {}, h("p", {}, "Saved as ", h("b", {}, r.path)),
    h("p", {class: "dim"}, "Your project is stored inside it, so you can open the ROM here again with “Open a file”."),
    h("p", {class: "dim"}, `${Math.round(r.size / 1024)} KB. It opens in any Sega Genesis emulator and is made for flash cartridges too.`), sizeTable(r.parts),
    r.notes.length ? h("ul", {}, r.notes.map(n => h("li", {}, n))) : ""), [["Show the file", () => { api("show", {what: "roms"}); }], ["Close", null, "go"]]);
});
/* What a PC game may do that the console can't. The choice is kept with the project. */
function buildPc() {
  const st = P.settings = P.settings || {}, free = h("input", {type: "checkbox", checked: st.pcFree !== false}), full = h("input", {type: "checkbox", checked: !!st.pcColors});
  dialog("Save as PC game", h("div", {},
    h("label", {class: "row"}, free, "Without the limits of the console"),
    h("p", {class: "dim"}, "A much faster processor and no flicker when many things stand in a row. The game still runs at the normal 60 pictures per second, never faster. Without this it behaves exactly like on a real console."),
    h("label", {class: "row"}, full, "Full colours"),
    h("p", {class: "dim"}, "Every picture keeps its own colours, instead of sharing the four palettes of 15 colours that a level has on the console. The status bar, story pages and the road in 3D races look as before."),
    h("p", {class: "dim"}, "Neither changes your project or the ROM.")),
    [["Cancel"], ["Save", () => { st.pcFree = free.checked; st.pcColors = full.checked; commit(); savePc(); }, "go"]]);
}
const savePc = () => working("Building…", async () => {
  const r = await api("pc", {project: P});
  dialog("Your PC game is ready", h("div", {}, h("p", {}, "Saved as ", h("b", {}, r.path)),
    h("p", {class: "dim"}, `${Math.round(r.size / 1024)} KB, one file. Double-click it to play. Esc opens a menu with picture size, full screen, sound and keys, and controllers work too. Saved games are kept beside it.`),
    h("p", {class: "dim"}, "Players can't open your project from it, so keep the project yourself. You may share or sell the game, as long as the pictures and music in it allow that: the Credits list says whose they are. Windows may warn about a new program from an unknown maker the first time it is started."),
    r.notes.length ? h("ul", {}, r.notes.map(n => h("li", {}, n))) : ""), [["Show the file", () => { api("show", {what: "roms"}); }], ["Close", null, "go"]]);
});
addEventListener("keydown", e => {
  const k = e.key.toLowerCase(), typing = e.target.matches?.("input:not([type=range]):not([type=checkbox]),textarea");
  if (e.key === "F5") { e.preventDefault(); if (P && !document.querySelector("dialog[open]")) playGame(easy.on && TAB === "Levels" ? sel.levels : undefined); }
  else if ((e.ctrlKey || e.metaKey) && k === "s") { e.preventDefault(); dirty = !!P; saveNow(); }
  else if (!P || typing || document.querySelector("dialog[open]")) return;
  else if ((e.ctrlKey || e.metaKey) && (k === "y" || k === "z" && e.shiftKey)) { e.preventDefault(); redo(); }
  else if ((e.ctrlKey || e.metaKey) && k === "z") { e.preventDefault(); undo(); }
  else if (keyHandlers[TAB]) keyHandlers[TAB](e, k);
});
const keyHandlers = {};
