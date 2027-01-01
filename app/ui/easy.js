"use strict";
/* Easy mode: the level fills the window, a shelf of pictures above, and Play in the same window. */
function easyMode(on) { easy.on = on; localStorage.easy = on ? "1" : "0"; easy.side = false; lv.brush = null; lv.thing = -1; lv.layer = 0; lv.tool = "Draw"; if (on) TAB = "Levels"; render(); }
function easyState(l) {                                        // the parts of the big editor that Easy mode does without
  Object.assign(lv, {hide: [false, false, false], alone: false, xray: false, screen: false, area: null, wide: false});
  if (!["Draw", "Erase"].includes(lv.tool)) lv.tool = "Draw";
  if (lv.brush && lv.brush.kind === "thing" && !P.objects[lv.brush.o]) lv.brush = null;
  lv.layer = lv.tool === "Draw" && lv.brush?.kind === "thing" ? 1 : 0;
}
const isHero = t => P.objects[t?.o]?.kind === "player";
const ROWS = ["collectible", "heart", "spikes", "break", "bumper", "block"];                  // dragging places a row of these
const EASY_KEYS = [" ", "home", "h", "pageup", "pagedown", "w", "m", "escape", "delete", "backspace"];
function easyKeys(e, k) {                                      // true: the usual keys may have it
  if (e.ctrlKey) return false;
  if (k === "e") { lv.tool = lv.tool === "Erase" ? "Draw" : "Erase"; render(); e.preventDefault(); return false; }
  if (k === "p" && look?.hover()) { playFrom(look.hover().c); return false; }
  if ((k === "delete" || k === "backspace") && isHero(look?.l.things[lv.thing])) { toast("The hero can be moved but not taken away. Pick another hero to change it."); return false; }
  return EASY_KEYS.includes(k) || k.startsWith("arrow") && lv.shape >= 0;
}

/* ---- the row at the top of the window ---- */
function easyTop(top) {
  const l = P.levels[sel.levels], n = P.levels.length, at = TAB === "Levels" && !game;
  const go = i => { if (P.levels[i]) openLevel(i); };
  top.replaceChildren(
    btn("Projects", async () => { stopGame(); await saveNow(); P = null; startPage(); }, {help: "Back to the list of projects. Your work is saved by itself."}),
    btn(P.title || "My Game", () => { stopGame(); TAB = TAB === "Game" ? "Levels" : "Game"; render(); }, {class: "name", help: "The name of the game, lives, title screen and other settings"}),
    TAB !== "Levels" && !game ? btn("← Back to the level", () => { TAB = "Levels"; render(); }, {class: "go"}) : "",
    at ? h("div", {class: "row lvls"}, btn("◀", () => go(sel.levels - 1), {class: "small", disabled: !sel.levels, "aria-label": "Level before"}),
      h("select", {"aria-label": "Level", onchange: e => go(+e.target.value)}, P.levels.map((q, i) => h("option", {value: i, selected: i === sel.levels}, `${i + 1}. ${q.name}${isBeaten(q) ? " ★" : ""}`))),
      btn("▶", () => go(sel.levels + 1), {class: "small", disabled: sel.levels >= n - 1, "aria-label": "Next level"}), btn("+", newLevel, {class: "small", title: "New level", "aria-label": "New level"}),
      l ? h("span", {class: isBeaten(l) ? "star" : "dim unbeaten", help: "A level is finished when you have played it from the start to the end yourself. Changing it takes the star away."}, isBeaten(l) ? "★ Finished" : "Not beaten yet") : "") : "",
    h("span", {class: "grow"}),
    btn("Undo", undo, {disabled: !undos.length || !!game, help: "Ctrl+Z"}), btn("Redo", redo, {disabled: !redos.length || !!game, help: "Ctrl+Y"}),
    btn("Build ROM", buildRom, {help: "Makes a file you can run in any emulator or on a real Sega Genesis with a flash cartridge."}),
    btn("Save as PC game", buildPc, {help: "Makes a Windows program (.exe) that anyone can start, without an emulator."}),
    btn("Guide", () => guide(), {help: "F1: how everything works, and your first game step by step"}),
    btn("Advanced", () => { stopGame(); easyMode(false); }, {help: "All the tools: drawing, objects, rules, sound, music and code. It is the same game, and you can switch back at any time."}),
    game ? btn("■ Edit", () => stopGame(true), {class: "go big", id: "play", help: "Esc"})
      : btn("▶ Play", () => playGame(TAB === "Levels" ? sel.levels : undefined), {class: "go big", id: "play", help: "F5: play this level. P plays from where the pointer is."}));
}

/* ---- the shelf ---- */
const SHELF = [["Ground"], ["Blocks", k => ["break", "block", "platform", "door", "spikes", "swap"].includes(k)], ["Slopes & loops"], ["Coins", k => ["collectible", "heart", "life", "key", "weapon", "item", "power"].includes(k)],
  ["Machines", k => MACHINES.includes(k)], ["Enemies", k => k.startsWith("enemy") || k === "car" || k === "rival"], ["Things", k => ["spring", "bumper", "sign", "checkpoint", "goal", "enter", "shop", "spot", "decoration", "ball", "mate", "carry", "mount"].includes(k)], ["Heroes", k => k === "player"], ["Bosses", k => k === "boss"], ["Mine"]];
const MACHINES = ["fan", "cannon", "tube", "button", "gate", "crusher", "trap", "seesaw", "flipper", "bubbles", "bar", "roller"];
const TOPS = ["topdown", "race", "sport", "map"];
const HOME = {topdown: "rpghero faune sokoban orc slime mole punk tank turret crate spot girl villager woman sage shop chest acorn_ sword_ boots letter bomb axe glove raft drybush roundrock", race: "redcar racer racerblue car taxi viper police pickup coupeyellow coupeblue coupewhite coupegreen",
  shooter: "ship jet ufo1 ufo2 ufo3 alien alienfly battleship mine drone turret warship steelbird power puffer squid nautilus", shootup: "ship jet ufo1 ufo2 ufo3 alien alienfly battleship mine drone warship steelbird power puffer squid nautilus", brawl: "brawler punk orc biggunner bigmarine bigdetective bigdrone bigcop bigtank bigturret bigalienfly bigrhino", sport: "bluefoot bluemate redrival blueskater blueice redice ball football puck basketball", map: "mappoint rpghero"};
const homes = {}; for (const [m, s] of Object.entries(HOME)) for (const k of s.split(" ")) (homes[k] = homes[k] || []).push(m);
const fits = (lib, kind, mode) => !lib ? true : homes[lib] ? homes[lib].includes(mode) || mode === "platformer" && ["orc", "slime", "mole", "turret", "tank", "drone", "sage", "villager", "woman", "power", "sword_", "boots", "bomb", "puffer", "squid", "nautilus"].includes(lib)
  : ["spring", "bumper", "break", "platform", "power", "carry", "mount", "swap"].includes(kind) || MACHINES.includes(kind) && !["button", "trap"].includes(kind) || kind === "player" || kind.startsWith("enemy") || kind === "boss" ? mode === "platformer" : kind === "enter" ? ["platformer", "topdown"].includes(mode) : !["race", "sport", "map"].includes(mode);
const libPics = {};
function libThumb(k) {
  if (!libPics[k]) { const s = LIB.sprites[LIB.catalog[k].sprite]; libPics[k] = copyCanvas(libPicture(s.px, s.w, s.h, s.pal)); }
  return thumb(copyCanvas(libPics[k]), 44);
}
const same = (a, b) => JSON.stringify([a.kind, a.theme, a.fam, a.name, a.o, a.tiles]) === JSON.stringify([b.kind, b.theme, b.fam, b.name, b.o, b.tiles]);
async function takeThing(k) {                                  // from the library into the hand
  const r = await addPart("object", k); if (!r) return;
  const i = P.objects.findIndex(q => q.lib === k); commit(); setBrush({kind: "thing", o: i >= 0 ? i : r.objects.at(-1)});
}
function easyShelf(l, themes) {
  const here = [...new Set([...themes, ...projectThemes()])].filter(k => !LIB || isTop(k) === TOPS.includes(l.mode)), out = [];
  const item = (pic, name, f, on, help) => btn([h("span", {class: "pic"}, pic), h("small", {}, name)], f, {class: "thing" + (on ? " on" : ""), title: help || name});
  const brush = (pic, name, b, help) => item(pic, name, () => setBrush(b), lv.tool === "Draw" && same(b, lv.brush), help);
  let group = SHELF.find(([t]) => t === easy.shelf) || SHELF[0];
  if (group[0] === "Slopes & loops" && l.mode !== "platformer") group = SHELF[0];
  const [name, is] = group, art = {};
  for (const id of here) {
    const st = Object.keys(pieces(id)).map(k => pieceStamp(id, k)).filter(Boolean), used = new Set(st.flatMap(s => s.cells));
    art[id] = {st, single: P.tiles.map((t, i) => i).filter(i => { const t = P.tiles[i], r = t.role || ""; return t.theme === id && !family(t) && !used.has(i) && !/u$/.test(r) && !/^(up\d|dn\d|su|sd)$/.test(r); })};
  }
  const curved = s => /^(Loop|Hill|Dip|Pipe|Gentle|Steep)/.test(s.name), stamp = s => brush(drawn(s.cells, s.w, s.h, 44), s.name, s);
  if (name === "Ground") {
    for (const id of here) {
      const r = themeRoles(id);
      for (const f of pathsOf(id)) out.push(brush(drawn(f.length === 1 ? [r[f + 6], r[f + 14], r[f + 12], r[f + 3], r[f + 11], r[f + 9]] : [r[f]], f.length === 1 ? 3 : 1, f.length === 1 ? 2 : 1, 44), here.length > 1 ? themeName(id) + (f === "g" ? "" : " " + (FAMILY[f] || f).toLowerCase()) : FAMILY[f] || f, {kind: "terrain", theme: id, fam: f}));
      art[id].st.filter(s => !curved(s)).forEach(s => out.push(stamp(s)));
    }
    out.push(item("+", "More ground", () => pickTheme("Add ground", TOPS.includes(l.mode), async k => { if (await addPart("theme", k)) { commit(); setBrush({kind: "terrain", theme: k, fam: pathsOf(k)[0]}); } })));
  }
  if (name === "Slopes & loops") {
    out.push(item("+", "More shapes", () => moreShapes(here), false, "Tunnels, big loops, corkscrews and your own shapes"));
    for (const id of here) {
      if (pieces(id).Loop) loopShapes().forEach(s => out.push(shapeButton(id, s, "", null, {size: 44, class: "thing" + (lv.brush.shape?.name === s.name && lv.brush.theme === id ? " on" : "")})));
      art[id].st.filter(s => curved(s) && s.name !== "Loop").forEach(s => out.push(stamp(s)));    // the bare ring only lives on in old games
    }
  }
  if (name === "Blocks") {
    P.tiles.forEach((t, i) => { if (i && !t.theme && (t.type !== "empty" || !/^0*$/.test(t.px))) out.push(brush(thumb(tilePic(i), 32), t.name, {kind: "tile", tiles: [i]})); });
    for (const id of here) art[id].single.forEach(i => out.push(brush(thumb(tilePic(i), 32), P.tiles[i].name.replace(/^.*: /, ""), {kind: "tile", tiles: [i]})));
  }
  if (name === "Mine") out.push(...mineShelf(item, brush));
  if (is) {
    const mine = P.objects.map((o, i) => ({fit: fits(o.lib, o.kind, l.mode), own: !o.lib, o, i})).filter(q => is(q.o.kind)), libs = new Set(P.objects.map(o => o.lib));
    const more = LIB ? Object.entries(LIB.catalog).filter(([k, o]) => is(o.kind) && !libs.has(k)).map(([k, o]) => ({fit: fits(k, o.kind, l.mode), k, o})) : [];
    const show = q => q.k ? item(libThumb(q.k), q.o.name, () => takeThing(q.k)) : brush(thumb(spritePic(q.o.sprite), 44), q.o.name, {kind: "thing", o: q.i});
    const all = [...mine, ...more], bad = all.filter(q => !q.fit);
    out.push(...all.filter(q => q.fit).map(show));
    if (bad.length) out.push(easy.all ? bad.map(show) : item("…", "Show all", () => { easy.all = true; render(); }, false, "Also the ones made for other kinds of games"));
  }
  if (name !== "Slopes & loops" && name !== "Mine") out.push(item("✎", name === "Ground" || name === "Blocks" ? "Own block" : "Make my own", () => name === "Ground" || name === "Blocks" ? ownTile() : ownThing(name, is), false, "Draw it yourself or bring in a picture"));
  const top = themes.length && isTop(themes[0]), tool = (t, f, help, on) => btn(t, f, {class: "small" + (on ? " on" : ""), help});
  const wheel = e => { if (!e.deltaX) { e.currentTarget.scrollLeft += e.deltaY; e.preventDefault(); } }, row = h("div", {class: "things", "data-keep": "shelf" + name}, out);
  row.addEventListener("wheel", wheel, {passive: false});
  return h("div", {class: "shelf"}, h("div", {class: "row"},
    SHELF.filter(([t]) => t !== "Slopes & loops" || l.mode === "platformer").map(([t]) => btn(t, () => { easy.shelf = t; easy.all = false; render(); }, {class: "tab" + (t === name ? " on" : "")})),
    h("i", {class: "gap"}), tool("Eraser", () => { lv.tool = lv.tool === "Erase" ? "Draw" : "Erase"; lv.thing = -1; render(); }, "Takes away ground and things (E). The right mouse button does the same.", lv.tool === "Erase"),
    tool("Change a copy", () => copyInHand(l), "Makes a copy of what you have picked, for you to redraw and change. The original stays."),
    h("span", {class: "grow"}),
    tool("Look", () => { const q = {pic: true}; pickTheme("Change the look of the level", !!top, k => { if (!themes.length) return addPart("theme", k).then(() => { commit(); setBrush({kind: "terrain", theme: k, fam: pathsOf(k)[0]}); }); if (k !== themes[0]) { lv.brush = null; changeLook(sel.levels, themes[0], k, q.pic); } }, top ? "" : h("label", {class: "row"}, h("input", {type: "checkbox", checked: true, onchange: e => q.pic = e.target.checked}), "Change the background too")); }, "Give the whole level another look"),
    TOPS.includes(l.mode) ? "" : tool("Background", () => pickPicture(l), "The picture far away"),
    tool("Level", () => { easy.side = !easy.side; render(); }, "Name, size, music, weather and kind of level", easy.side),
    tool("Ready rules", readyRules, "Make things happen: a door that opens when the enemies are beaten, people who talk, rewards …", false),
    tool("Random level", randomDialog, "Let the computer build a level that you can change"),
    ["platformer", "topdown", "brawl"].includes(l.mode) ? tool("Play from…", () => { easy.from = !easy.from; render(); }, "Click a place in the level to start playing there (or press P over it)", easy.from) : ""), row);
}

/* ---- what can be changed on a thing: a small box beside it ---- */
function easyPop(l, scroller) {
  const t = l.things[lv.thing], o = P.objects[t?.o]; if (!o) return "";
  const count = P.levels.reduce((n, q) => n + q.things.filter(v => v.o === t.o).length, 0), k = o.kind, foe = k.startsWith("enemy"), me = k === "player", out = [];
  const target = () => {                                       // the object to change: this kind, or a new one for only this thing
    if (!easy.only || count < 2) return o;
    if (P.objects.length >= 250) { toast("A game can have 250 kinds of objects."); return o; }
    const c = clone(o); delete c.lib; c.name = copyName(o.name).slice(0, 38); t.o = P.objects.push(c) - 1; return c;
  };
  const again = () => { commit(); render(); };
  const three = (label, key, list) => { const v = o[key] ?? list[1][1], near = list.reduce((a, b) => Math.abs(b[1] - v) < Math.abs(a[1] - v) ? b : a); return h("div", {class: "pick3"}, h("span", {}, label), list.map(q => btn(q[0], () => { target()[key] = q[1]; again(); }, {class: "small" + (q === near ? " on" : ""), "aria-pressed": q === near}))); };
  const flag = (label, on, set, help) => btn(label, () => { set(target(), !on); again(); }, {class: "small" + (on ? " on" : ""), "aria-pressed": !!on, help});
  const f = (key, label, help) => flag(label, o[key], (q, v) => q[key] = v, help);
  if (count > 1 && !me) out.push(h("div", {class: "pick3"}, h("span", {}, "Change"), btn(`All ${count}`, () => { easy.only = false; render(); }, {class: "small" + (easy.only ? "" : " on")}), btn("Only this one", () => { easy.only = true; render(); }, {class: "small" + (easy.only ? " on" : "")})));
  if (foe || k === "platform" || k === "car") out.push(three("Speed", "speed", k === "car" ? [["Slow", 2.5], ["Normal", 3.25], ["Fast", 4]] : [["Slow", .5], ["Normal", 1], ["Fast", 2]]));
  if (foe) out.push(three("Takes", "health", [["1 hit", 1], ["3 hits", 3], ["6 hits", 6]]));
  if (me && !["race", "sport"].includes(l.mode)) {
    out.push(three("Speed", "speed", o.momentum ? [["Slow", 4.5], ["Normal", 6], ["Fast", 8]] : [["Slow", 1.25], ["Normal", 1.75], ["Fast", 2.5]]));
    if (l.mode === "platformer") out.push(three("Jump", "jump", o.momentum ? [["Low", 5], ["Normal", 6.5], ["High", 8]] : [["Low", 2.6], ["Normal", 3.6], ["High", 5]]));
    out.push(three("Hearts", "health", [["1", 1], ["3", 3], ["5", 5]]));
  } else if (me) out.push(three("Speed", "speed", [["Slow", 2.5], ["Normal", 3.5], ["Fast", 4.5]]));
  if (k === "spring" && !o.flat) out.push(three("Throws", "jump", [["Low", 5], ["Normal", 7], ["High", 10]]));
  if (["fan", "cannon", "crusher", "flipper", "seesaw", "tube"].includes(k)) out.push(three(k === "tube" || k === "crusher" ? "Speed" : "Power", "force", k === "fan" ? [["Weak", 3], ["Normal", 6], ["Strong", 10]] : k === "cannon" ? [["Weak", 8], ["Normal", 11], ["Strong", 14]] : k === "crusher" || k === "tube" ? [["Slow", 3], ["Normal", 6], ["Fast", 10]] : [["Weak", 7], ["Normal", 10], ["Strong", 14]]));
  if (k === "cannon") out.push(three("Aims", "angle", [["↖", 135], ["↑", 90], ["↗", 45]]));
  if (["fan", "crusher"].includes(k)) out.push(three("Reaches", "range", [["4", 4], ["7", 7], ["12", 12]]));
  if (["gate", "flipper", "roller"].includes(k) || k === "platform" && o.moves === "belt") out.push(h("div", {class: "pick3"}, h("span", {}, "Direction"), [["←", "left"], ["→", "right"]].map(([t, v]) => btn(t, () => { target().way = v; again(); }, {class: "small" + ((o.way || "right") === v ? " on" : ""), "aria-label": v}))));
  if (k === "boss") out.push(three("Takes", "health", [["10 hits", 10], ["20 hits", 20], ["40 hits", 40]]), bossQuick(o, target, t));
  if (k === "power") out.push(...powerQuick(o, target, again, three, flag));
  const flags = [];
  if (k === "enemy_walk" || k === "enemy_fly") flags.push(flag("Flies", k === "enemy_fly", (q, v) => q.kind = v ? "enemy_fly" : "enemy_walk"));
  if (k === "enemy_walk") flags.push(f("edges", "Turns at edges"));
  if (foe) flags.push(flag("Shoots", o.shoots, shootWith), l.mode === "platformer" ? f("stomp", "Can be jumped on") : "");
  if (k === "platform") flags.push(o.moves ? "" : f("vertical", "Up and down"), f("falls", "Falls"));
  if (k === "button" && o.does !== "timed") flags.push(f("whilePressed", "Only while held"));
  if (k === "swap") flags.push(f("gone", "Starts gone", "The other kind: it comes when the rest go"));
  if (k === "goal" || k === "enter" && l.mode === "map") flags.push(f("secret", "Secret", k === "goal" ? "Leads to a level you choose" : "Opens when the secret way out to it is found"));
  if (me && l.mode === "platformer") flags.push(f("super", "Super form", `With ${P.settings.superCoins ?? 50} coins, press Up in the air`), f("doublejump", "Double jump"), f("walljump", "Wall jump"), f("spinjump", "Spin jump", "Jump with A: bounces off spikes and breaks blocks from above"), f("pocket", "Pocket", "Saves a power there is no use for right now"), f("blade", "Blade", "B strikes ahead, Down in the air strikes downwards and bounces"), f("hook", "Hook"), flag("Long arms", o.longarms, (q, v) => { q.longarms = v; giveHands(q); }, "B throws the hands: they fetch things, climb walls and swing round bars"), flag("Rolls and loops", o.momentum, (q, v) => { q.momentum = v; q.speed = v ? 6 : 1.75; q.jump = v ? 6.5 : 3.6; }, "Builds up speed, rolls down hills and runs through loops"));
  if (me && !["race", "sport", "map"].includes(l.mode)) flags.push(flag("Shoots", o.shoots, shootWith));
  if (!me) flags.push(btn("Hidden", () => { t.hidden = !t.hidden; again(); }, {class: "small" + (t.hidden ? " on" : ""), help: "Not there until a rule makes it appear (Rules, in Advanced)"}));
  if (!me && l.light === "clock") flags.push(btn({day: "Only by day", night: "Only at night"}[t.when] || "Day and night", () => { t.when = {"": "night", night: "day", day: ""}[t.when || ""]; again(); }, {class: "small" + (t.when ? " on" : ""), help: "When it is there"}));
  out.push(h("div", {class: "row"}, flags));
  if (["sign", "shop"].includes(k)) out.push(area(k === "shop" ? "What the shopkeeper says" : "What it says", t, "text", "", 3));
  if (k === "enter" || k === "goal" && o.secret) out.push(field("Leads to", options(t, "to", [[-1, "Pick a level"], ...P.levels.map((q, n) => [n, `${n + 1}. ${q.name}`]).filter(([n]) => n !== sel.levels)])));
  if (k === "decoration") out.push(h("div", {class: "pick3"}, h("span", {}, "Where"), [["In the level", ""], ["Behind", "mid"], ["Far away", "far"], ["In front", "front"]].map(([t, v]) => btn(t, () => { target().depth = v; again(); }, {class: "small" + ((o.depth || "") === v ? " on" : "")}))),
    h("div", {class: "row"}, flag("Flies past", o.passes, (q, v) => { q.passes = v; q.speed = q.speed || 1; }, "Again and again, like birds and clouds"), f("bob", "Floats up and down"), o.passes ? flag("To the left", o.way === "left", (q, v) => q.way = v ? "left" : "right") : ""), o.passes ? three("Speed", "speed", [["Slow", .4], ["Normal", 1], ["Fast", 2]]) : "");
  out.push(h("div", {class: "row"}, btn("Draw it", () => { const q = target(); if (q !== o && P.sprites[q.sprite]) { const s = clone(P.sprites[q.sprite]); delete s.lib; s.name = q.name; q.sprite = P.sprites.push(s) - 1; commit(); } sel.sprites = Math.max(0, q.sprite); sel.frame = 0; TAB = "Sprites"; render(); }, {class: "small", help: "Change its picture"}),
    btn("More…", () => { target(); commit(); sel.objects = t.o; TAB = "Objects"; render(); }, {class: "small", help: "Everything that can be changed"}), pictureButtons(o),
    me ? "" : btn("Remove", () => { l.things.splice(lv.thing, 1); lv.thing = -1; again(); }, {class: "small danger"})));
  const box = h("div", {class: "pop", "data-keep": "pop" + sel.levels + "." + lv.thing}, h("b", {}, o.name), out);
  const put = () => {
    box.style.maxHeight = scroller.clientHeight - 12 + "px";
    const S = 16 * lv.zoom, s = P.sprites[o.sprite] || {w: 16, h: 16}, W = scroller.clientWidth, H = scroller.clientHeight, x = t.x * S - scroller.scrollLeft, y = t.y * S - scroller.scrollTop, right = x + S / 2 + s.w * lv.zoom / 2 + 10;
    box.style.left = clamp(right + box.offsetWidth < W ? right : x + S / 2 - s.w * lv.zoom / 2 - 10 - box.offsetWidth, 4, Math.max(4, W - box.offsetWidth - 4)) + "px";
    box.style.top = clamp(y - box.offsetHeight / 2, 4, Math.max(4, H - box.offsetHeight - 4)) + "px";
  };
  views.push(put); scroller.addEventListener("scroll", put);
  return box;
}
function shootWith(o, on) {                                    // shooting needs a picture of a shot
  o.shoots = on; if (!on) { o.needsweapon = false; return; }
  if (!P.sprites[o.shot]) { const other = P.objects.find(q => P.sprites[q.shot]); o.shot = other ? other.shot : P.sprites.findIndex(s => /shot|bullet/i.test(s.name)); }
  if (o.shot < 0) o.shot = P.sprites.push({name: "Shot", w: 8, h: 8, pal: P.sprites[o.sprite]?.pal || 0, speed: 8, frames: [{tag: "Stand", px: "00ffff000ffffff0ffffffffffffffffffffffffffffffff0ffffff000ffff00"}]}) - 1;
  o.rate = o.kind === "player" ? .3 : 2; o.shotSpeed = o.shotSpeed || 3; if (o.kind !== "player" && !o.range) o.range = 10;
}

/* ---- own things and blocks ---- */
const KINDS_OF = () => [["Decoration", k => k === "decoration"], ...SHELF.filter(([t, is]) => is && t !== "Things"), ["Other things", k => k !== "decoration" && SHELF.find(([t]) => t === "Things")[1](k)]];
function ownThing(name, is, files, sets) {
  const all = [...P.objects.map((o, i) => ({o, i})), ...Object.entries(LIB?.catalog || {}).filter(([k]) => !P.objects.some(q => q.lib === k)).map(([k, o]) => ({o, k}))], groups = name === "Mine" ? KINDS_OF().filter(g => all.some(q => g[1](q.o.kind))) : [];
  const guess = sets && guessThing(sets), route = {back: () => importBack(sets[0].pics[0], title.value.trim()), tiles: () => importSets("tiles", null, sets)};
  if (sets) groups.push(["A background", "back"], ["Blocks for the ground", "tiles"]);
  const first = Math.max(0, groups.findIndex(g => guess && (g[1] === guess.kind || g[1].call && g[1](guess.kind)))), of = n => all.filter(q => groups[n] ? groups[n][1].call && groups[n][1](q.o.kind) : is(q.o.kind));
  let list = of(first), way = groups[first]?.[1];
  if (!all.length) return toast("The library is not loaded yet. Try again in a moment.");
  const now = list.findIndex(q => lv.brush?.kind === "thing" && q.i === lv.brush.o), q = {n: guess && list.length ? likeThing(list, guess) : Math.max(0, now)}, title = h("input", {value: sets ? niceName(sets[0].name) : "My own", maxLength: 38}), pic = h("div", {class: "row"});
  const show = () => pic.replaceChildren(!list.length ? "" : list[q.n].k ? libThumb(list[q.n].k) : thumb(spritePic(list[q.n].o.sprite), 48));
  const from = h("select", {onchange: () => { q.n = from.selectedIndex; show(); }}), fill = () => { like.hidden = !list.length; from.replaceChildren(...list.map((v, i) => h("option", {selected: i === q.n}, v.o.name))); show(); };
  const what = h("select", {onchange: () => { list = of(what.selectedIndex); way = groups[what.selectedIndex][1]; q.n = 0; fill(); }}, groups.map(([t], i) => h("option", {selected: i === first}, t)));
  const like = h("div", {}, field("Works like", from), pic, h("p", {class: "note"}, "It moves and behaves like the one you pick. You can change that afterwards by clicking it in the level."));
  fill();
  const make = async how => {
    if (route[way]) return route[way]();
    let i = list[q.n].i;
    if (P.objects.length > 248) return toast("A game can have 250 kinds of objects.");
    if (list[q.n].k) { const r = await addPart("object", list[q.n].k); if (!r) return; i = P.objects.findIndex(v => v.lib === list[q.n].k); }
    const o = clone(P.objects[i]), done = sprite => {
      delete o.lib; delete o.mine; o.name = title.value.trim() || "My own"; o.sprite = sprite;
      const n = P.objects.push(o) - 1; lv.brush = {kind: "thing", o: n}; lv.tool = "Draw"; easy.shelf = "Mine"; sel.sprites = sprite; sel.objects = n; sel.frame = 0; TAB = how === "import" ? "Levels" : "Sprites"; commit(); render();
      toast(how === "import" ? "Your picture is ready. Click in the level to place it, then click it to change what it does." : "Draw it here, then go back to the level and place it.");
    };
    if (how === "import") return importPicture("sprites", () => { P.sprites[sel.sprites].name = title.value.trim() || P.sprites[sel.sprites].name; done(sel.sprites); }, files, !(o.kind === "player" || o.kind === "boss" || o.kind.startsWith("enemy")));
    const s = clone(P.sprites[o.sprite] || {w: 16, h: 16, pal: 0, speed: 8, frames: []}); delete s.lib; s.name = title.value.trim() || "My own";
    if (how === "empty") s.frames = [{tag: "Stand", px: "0".repeat(s.w * s.h)}];
    done(P.sprites.push(s) - 1);
  };
  dialog(files ? "What is it?" : "Make my own", h("div", {}, field("Name", title), guess ? h("p", {class: "note"}, guess.why + " Change it if that is wrong.") : "", groups.length ? field("What it is", what) : "", like),
    [["Cancel"], ...(files ? [["Next", () => { make("import"); }, "go"]] : [["Import pictures", () => { make("import"); }], ["Empty picture", () => { make("empty"); }], ["Draw on this picture", () => { make("copy"); }, "go"]])]);
}
function ownTile() {
  const q = {type: "solid"}, title = h("input", {value: "My block", maxLength: 38}), b = lv.brush, start = b.kind === "tile" ? b.tiles[0] : b.kind === "terrain" ? themeRoles(b.theme)[b.fam + "15"] ?? 0 : 0;
  const types = [["solid", "Hard"], ["oneway", "Stand on, jump up through"], ["hazard", "Hurts"], ["ice", "Slippery"], ["slow", "Water, slow"], ["ladder", "Climb"], ["ledge", "Jump down only"], ["water", "Needs a raft"], ["empty", "Just for looks"]], pick = h("select", {onchange: () => q.type = types[pick.selectedIndex][0]}, types.map(([, t]) => h("option", {}, t)));
  const done = i => { Object.assign(P.tiles[i], {type: q.type}); sel.tiles = i; lv.brush = {kind: "tile", tiles: [i]}; lv.tool = "Draw"; easy.shelf = "Blocks"; };
  const make = px => { const i = P.tiles.push({name: title.value.trim() || "My block", type: q.type, pal: palOf(P.tiles[start]?.pal), px}) - 1; done(i); TAB = "Tiles"; commit(); render(); toast("Draw it here, then go back to the level."); };
  dialog("Make my own block", h("div", {}, field("Name", title), field("What it does", pick), start > 0 ? thumb(tilePic(start), 48) : "", h("p", {class: "note"}, "Large pictures are cut into blocks of 16 × 16 pixels.")),
    [["Cancel"], ["Import a picture", () => { const n = P.tiles.length; importPicture("tiles", () => { for (let i = n; i < P.tiles.length; i++) done(i); done(n); }); }], ["Empty block", () => { make("0".repeat(256)); }], ...(start > 0 ? [["Draw on this block", () => { make(P.tiles[start].px); }, "go"]] : [])]);
}

/* ---- random levels ---- */
const RANDOM = [["platformer", "Jump and run"], ["fast", "Fast runner with loops"], ["topdown", "Adventure, seen from above"], ["maze", "Maze with several floors"], ["puzzle", "Push the crates"], ["shooter", "Shooter, sideways"], ["shootup", "Shooter, upwards"], ["brawl", "Street fight"], ["race", "Race from above"], ["race3d", "Race on a 3D road"], ["sport", "Ball sport"]];
function takeLevel(r) {                                      // a level with its own parts becomes a level with the parts of this game
  const l = r.level, plain = r.tiles.map(t => t.role ? -1 : /^0*$/.test(t.px) ? P.tiles.findIndex(q => q.name === t.name && q.type === t.type && /^0*$/.test(q.px)) : -2), ids = absorb(r);
  r.tiles.forEach((t, i) => { if (i && !t.role) ids.tiles[i] = plain[i] >= 0 ? plain[i] : P.tiles.push({...t, pal: 0}) - 1; });
  l.map = l.map.map(v => ids.tiles[v]); delete l.shapes;
  l.things.forEach(t => t.o = ids.objects[t.o]);
  if (l.picture >= 0) l.picture = ids.pictures[l.picture];
  return l;
}
async function randomLevel(kind, hard, theme, fresh, seed) {
  const before = JSON.stringify(P);
  try {
    await loadLibrary();
    const r = await api("random", {kind, hard, theme: theme || undefined, seed}), old = P.levels[sel.levels], hero = P.objects[old?.things.find(isHero)?.o], l = takeLevel(r);
    const p = l.things.find(isHero), made = P.objects[p?.o];     // the hero of this game plays, if it can jump as far
    if (hero && made && hero !== made && old.mode === l.mode && !!hero.momentum === !!made.momentum && !!hero.shoots === !!made.shoots && (l.mode !== "platformer" || hero.jump >= made.jump - .05 && hero.speed >= made.speed - .05)) p.o = P.objects.indexOf(hero);
    if (!P.songs[l.music]) l.music = old?.music ?? -1;
    if (fresh || !old) { if (P.levels.length >= 99) throw new Error("A game can have 99 levels."); l.name = "Random level " + (P.levels.length + 1); sel.levels = P.levels.push(l) - 1; } else { l.name = old.name; P.levels[sel.levels] = l; }
    Object.assign(lv, {brush: null, thing: -1, tool: "Draw", layer: 0, weak: null, go: "start", world: false}); easy.shelf = easy.shelf === "Slopes & loops" && l.mode !== "platformer" ? "Ground" : easy.shelf;
    await slim(sel.levels);
    commit(); render(); return r.seed;
  } catch (e) { P = JSON.parse(before); roles = null; render(); oops(e); }
}
async function slim(n) {                                      // too many pictures for the console: some enemies stay at home
  const l = P.levels[n], cost = o => { const s = P.sprites[P.objects[o].sprite]; return s ? s.w * s.h / 64 * s.frames.length : 0; };
  for (let i = 0; i < 6; i++) {
    const m = await api("check", {project: P}).then(() => null, e => new RegExp(`Level ${n + 1} [^\\n]*?needs (\\d+) patterns[^\\n]*?only (\\d+)`).exec(e.message));
    if (!m) return;
    const kinds = [...new Set(l.things.map(t => t.o))].filter(o => /^enemy|^decoration/.test(P.objects[o].kind)).sort((a, b) => cost(a) - cost(b));
    if (!kinds.length) return;
    const out = kinds.find(o => cost(o) >= m[1] - m[2]) ?? kinds.at(-1);
    l.things = l.things.filter(t => t.o !== out);
  }
}
function randomDialog() {
  const l = P.levels[sel.levels], hero = P.objects[l?.things.find(isHero)?.o], q = easy.rnd = easy.rnd || {hard: 1};
  q.kind = l?.mode === "race" && l.camera === "3d" ? "race3d" : l?.mode === "platformer" && hero?.momentum ? "fast" : l?.mode === "topdown" && l.things.some(t => P.objects[t.o]?.kind === "spot") ? "puzzle" : RANDOM.some(([k]) => k === l?.mode) ? l.mode : "platformer";
  q.fresh = false;
  dialog("Random level", h("div", {}, h("p", {}, "The computer builds a whole level. Play it as it is, or change it as you like."), choose2("Kind", q, "kind", RANDOM), choose2("How hard", q, "hard", [[1, "Easy"], [2, "Medium"], [3, "Hard"]]), choose2("Put it", q, "fresh", [[false, "In place of this level (Undo brings the old one back)"], [true, "Last, as a new level"]])),
    [["Cancel"], ["Make a level", () => { if (q.kind === "maze") return mazeDialog(q); randomLevel(q.kind, q.hard, null, q.fresh); }, "go"]]);
}
function choose2(label, o, k, list) { const s = h("select", {onchange: () => o[k] = list[s.selectedIndex][0]}, list.map(([v, t]) => h("option", {selected: v === o[k]}, t))); return field(label, s); }

/* ---- finished levels ---- */
function levelMark(l) { let a = 2166136261; const s = JSON.stringify([l.map, l.things, l.w, l.h, l.mode]); for (let i = 0; i < s.length; i++) a = Math.imul(a ^ s.charCodeAt(i), 16777619); return (a >>> 0).toString(36); }
const isBeaten = l => !!l.beaten && l.beaten === levelMark(l);

/* ---- the game in the window ---- */
let game = null;
const BITS = {arrowup: 1, arrowdown: 2, arrowleft: 4, arrowright: 8, enter: 16, z: 32, " ": 32, x: 64, c: 128}, BITS2 = {w: 1, s: 2, a: 4, d: 8, t: 16, f: 32, g: 64, h: 128};
const COLORS = new Uint32Array(65536); for (let i = 0; i < 65536; i++) { const r = i >> 11, g = i >> 5 & 63, b = i & 31; COLORS[i] = (255 << 24 | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2)) >>> 0; }
function playFrom(c) {                                         // the same level, but the hero starts somewhere else
  easy.from = false;
  const p = clone(P), l = p.levels[sel.levels], t = l.things.find(isHero);
  if (!t) return toast("Place a hero first."); t.x = c[0]; t.y = c[1];
  return playGame(sel.levels, p);
}
const playGame = (level, project) => working("Building…", async () => {
  const p = project || clone(P), sound = game?.sound || new AudioContext({latencyHint: "interactive"});
  if (game) { game.sound = null; stopGame(); }
  await api("watch", {project: p, level});
  if (!P) return;
  const canvas = h("canvas", {class: "tv", width: 320, height: 224}), x = canvas.getContext("2d"), g = game = {tab: TAB, level, project, sound, keys: [0, 0], pads: [0, 0], paused: false, sent: "", canvas, frames: 0, held: false, slow: false, rewind: false, trail: []};
  g.over = h("canvas", {class: "over", width: 960, height: 672});
  const gain = sound.createGain(); gain.gain.value = easy.mute ? 0 : 1; gain.connect(sound.destination); sound.resume();
  const mute = btn(easy.mute ? "Sound off" : "Sound on", () => { easy.mute = !easy.mute; gain.gain.value = easy.mute ? 0 : 1; mute.textContent = easy.mute ? "Sound off" : "Sound on"; canvas.focus(); }, {class: "small"});
  g.mute = () => mute.click();
  g.box = h("div", {class: "play"}, h("div", {class: "screen"}, canvas, g.over), g.bar = h("div", {class: "row test"}), h("div", {class: "row"},
    btn("↻ Again", () => playGame(level, project), {class: "small", help: "F5"}), level === undefined ? "" : btn("Whole game", () => playGame(), {class: "small", help: "From the title screen"}), mute,
    g.button = btn("Test mode", () => { testMode(); canvas.focus(); }, {class: "small", help: "Q: hit boxes, speed, pause, slow motion and rewind"}),
    btn("Own window", () => { stopGame(true); ownWindow(level, project); }, {class: "small", help: "Plays in a window of its own, which can fill the screen"}),
    h("span", {class: "dim"}, "Arrows move · Z = A · X = B · C = C · Enter = Start · Esc = back to editing · Player 2: W A S D, F G H, T")));
  const ws = g.ws = new WebSocket(`ws://${location.host}/watch?${TOKEN}`); ws.binaryType = "arraybuffer";
  let rate = 44100, next = 0, img = null, out = null, seen = 0;
  const marks = p.levels.map(levelMark);
  ws.onmessage = m => {
    const d = new DataView(m.data);
    if (d.getUint8(0) === 0) { rate = d.getUint16(2, true); return; }
    if (d.getUint8(0) === 2) { g.look = JSON.parse(new TextDecoder().decode(new Uint8Array(m.data, 2))); return; }
    const done = d.getUint8(1), w = d.getUint16(2, true), hh = d.getUint16(4, true), n = w * hh, px = new Uint16Array(m.data, 6, n);
    if (!img || img.width !== w || img.height !== hh) { canvas.width = w; canvas.height = hh; img = x.createImageData(w, hh); out = new Uint32Array(img.data.buffer); }
    for (let i = 0; i < n; i++) out[i] = COLORS[px[i]];
    x.putImageData(img, 0, 0); g.frames++;
    if (easy.test && g.look) drawTest(g, w, hh);
    const at = 6 + n * 2, len = m.data.byteLength - at >> 2;
    if (len > 0 && g.sound) {
      const s = new Int16Array(m.data.slice(at, at + len * 4)), b = sound.createBuffer(2, len, rate), a = b.getChannelData(0), c = b.getChannelData(1);
      for (let i = 0; i < len; i++) { a[i] = s[i * 2] / 32768; c[i] = s[i * 2 + 1] / 32768; }
      if (next < sound.currentTime + .005) next = sound.currentTime + .05; else if (next > sound.currentTime + .2) return won(done);
      const q = sound.createBufferSource(); q.buffer = b; q.connect(gain); q.start(next); next += len / rate;
    }
    won(done);
  };
  const won = done => {
    if (!done || done === seen) return; seen = done;
    const l = P?.levels[done - 1]; if (!l || project || levelMark(l) !== marks[done - 1] || isBeaten(l)) return;
    l.beaten = marks[done - 1]; commit(); toast(`You finished “${l.name}”. It has its star now. ★`);
  };
  ws.onclose = () => { if (game === g) stopGame(true); };
  ws.onopen = () => sendKeys(true);
  const poll = () => { if (game !== g) return; pads(g); requestAnimationFrame(poll); };
  testBar(g); render(); poll(); canvas.tabIndex = -1; canvas.focus();
});
function pads(g) {
  const list = [...navigator.getGamepads?.() || []].filter(p => p && p.connected).slice(0, 2);
  g.pads = [0, 1].map(n => { const p = list[n]; if (!p) return 0; const b = i => p.buttons[i]?.pressed, ax = p.axes;
    return (b(12) || ax[1] < -.5 ? 1 : 0) | (b(13) || ax[1] > .5 ? 2 : 0) | (b(14) || ax[0] < -.5 ? 4 : 0) | (b(15) || ax[0] > .5 ? 8 : 0) | (b(9) ? 16 : 0) | (b(0) ? 32 : 0) | (b(2) ? 64 : 0) | (b(1) || b(3) ? 128 : 0); });
  sendKeys();
}
function sendKeys(always, command) {
  const g = game; if (!g || g.ws.readyState !== 1) return;
  const m = [g.keys[0] | g.pads[0], g.keys[1] | g.pads[1], (g.paused ? 1 : 0) | (easy.test ? 2 | (g.held ? 4 : 0) | (g.slow ? 8 : 0) | (g.rewind ? 16 : 0) : 0), command || 0];
  if (always || command || m.join() !== g.sent) { m[3] = 0; g.sent = m.join(); m[3] = command || 0; g.ws.send(new Uint8Array(m)); }
}
function stopGame(show) {
  const g = game; if (!g) return; game = null;
  g.ws.onclose = null; g.ws.close(); g.sound?.close();
  if (show) render();
}
const gameKey = down => e => {
  if (!game || document.querySelector("dialog[open]")) return;
  const k = e.key.toLowerCase();
  if (down && k === "escape") { stopGame(true); e.preventDefault(); e.stopPropagation(); return; }
  if (e.ctrlKey || e.metaKey || e.altKey) return;
  if (k === "f5") { if (down && !e.repeat) { const g = game; playGame(g.level, g.project); } e.preventDefault(); e.stopPropagation(); return; }
  if (down && k === "m" && !e.repeat) game.mute();
  if (testKey(k, down, e.repeat)) { e.preventDefault(); e.stopPropagation(); return; }
  const n = BITS[k] ? 0 : BITS2[k] ? 1 : -1;
  if (n >= 0) { const b = (n ? BITS2 : BITS)[k]; game.keys[n] = down ? game.keys[n] | b : game.keys[n] & ~b; sendKeys(); e.preventDefault(); }
  e.stopPropagation();
};
addEventListener("keydown", gameKey(true), true); addEventListener("keyup", gameKey(false), true);
addEventListener("blur", () => { if (game) { game.keys = [0, 0]; game.rewind = false; game.paused = true; sendKeys(); } });
addEventListener("focus", () => { if (game) { game.paused = false; sendKeys(); } });
