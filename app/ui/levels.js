"use strict";
/* The Levels tab: paint ground, place things, see all levels. */
const lv = {zoom: 2, grid: true, screen: false, xray: false, reach: false, grass: true, wide: false, shape: -1};
function resetViews() {
  Object.assign(lv, {tool: "Draw", brush: null, layer: 0, hide: [false, false, false], alone: false, thing: -1, area: null, world: false, x: 0, y: 0, weak: null, go: "start"});
  pix = null; cache.clear(); tinted.clear(); roles = null;
}
const MODES = [["platformer", "Jump and run"], ["topdown", "Adventure, seen from above"], ["shooter", "Shooter, sideways"], ["shootup", "Shooter, upwards"], ["brawl", "Street fight"], ["race", "Race"], ["sport", "Ball sport"], ["map", "World map"], ["puzzle", "Puzzle"]];
const modeHelp = {puzzle: "A board on one screen: falling gems, chain reactions or a hidden picture. Pick which one under Puzzle.", platformer: "Gravity, jumping, ladders, loops.", topdown: "Walk in all directions, no gravity.", shooter: "The screen moves sideways by itself and the player flies.", shootup: "The screen moves upwards by itself. The player starts at the bottom.",
  brawl: "Walk along a street and fight. B hits, C jumps, A is a blow all around that costs a little strength. Walk into someone to hold on: B hits, a direction and B throws. Tap twice to run.", race: "Drive upwards to the goal line before the others.", sport: "Get the ball in the other goal. Goals are tiles of the kind Goal at the left and right edge.", map: "Walk between points and choose a level. Place Map points and choose where each one leads. They open one after the other."};
const MODE_LOOK = {platformer: "meadow", topdown: "village", race: "road", sport: "pitch", map: "worldmap"}, MODE_SIZE = {topdown: [40, 28], shooter: [120, 13], shootup: [20, 160], brawl: [80, 13], race: [20, 200], sport: [48, 30], map: [20, 13], puzzle: [20, 13]};
const TOOLS = [["Draw", "B"], ["Box", "R"], ["Fill", "G"], ["Select", "S"], ["Erase", "E"], ["Pick", "I"]];
const ZOOMS = [.25, .5, 1, 1.5, 2, 3, 4];

const hiddenBox = t => { const s = P.sprites[P.objects[t.o]?.sprite] || {w: 16, h: 16}; return [t.x * 16 + 8 - s.w / 2, t.y * 16 + 16 - s.h, s.w, s.h]; };
function miniature(l, w, hh) {                               // the whole level as a small picture
  const c = h("canvas", {width: w, height: hh}), x = c.getContext("2d"), z = Math.min(w / l.w, hh / l.h) / 16;
  x.fillStyle = l.sky || "#000"; x.fillRect(0, 0, w, hh);
  const ox = (w - l.w * 16 * z) / 2, oy = (hh - l.h * 16 * z) / 2, s = Math.ceil(16 * z);
  for (let y = 0; y < l.h; y++) for (let i = 0; i < l.w; i++) { const v = l.map[y * l.w + i]; if (v > 0) x.drawImage(placedPic(v, l.map[(y - 1) * l.w + i], i, y), ox + i * 16 * z, oy + y * 16 * z, s, s); }
  for (const t of l.things) { const p = spritePic(P.objects[t.o]?.sprite), b = hiddenBox(t); x.drawImage(p, ox + b[0] * z, oy + b[1] * z, Math.max(3, b[2] * z), Math.max(3, b[3] * z)); }
  return c;
}

/* ---- new levels and sizes ---- */
const loopNotes = l => { if (!lv.weak || lv.weakMap !== l.map) { lv.weak = weakLoops(l); lv.weakMap = l.map; } return lv.weak; };
async function newLevel() {
  try { await loadLibrary(); } catch (e) { return oops(e); }
  const now = P.levels[sel.levels], o = {mode: now?.mode || "platformer"};
  const looks = h("div"), plans = layoutPicker(o, () => showLooks()), modes = h("select", {onchange: () => { o.mode = modes.value; o.look = undefined; o.layout = ""; showLooks(); }}, MODES.map(([v, t]) => h("option", {value: v, selected: v === o.mode}, t))), name = h("input", {value: "Level " + (P.levels.length + 1), maxLength: 38});
  const showLooks = () => {
    const top = ["topdown", "race", "sport", "map"].includes(o.mode), sky = ["shooter", "shootup", "brawl", "puzzle"].includes(o.mode);
    const list = o.layout && LAYOUT_LOOKS[o.mode] ? LAYOUT_LOOKS[o.mode] : sky ? [] : [...Object.keys(LIB.themes).filter(k => LIB.themes[k].top === top), ...top ? [] : Object.keys(LIB.textures.sets).filter(k => !LIB.themes[k])];
    if (o.look && list.length && !list.includes(o.look)) o.look = undefined;
    if (o.look === undefined) o.look = sky ? "" : levelThemes(now || {map: []}).find(k => list.includes(k)) || MODE_LOOK[o.mode];
    const pics = ["platformer", "shooter", "brawl", "puzzle"].includes(o.mode) ? Object.keys(LIB.pictures) : [];
    if (!pics.includes(o.pic)) o.pic = pics.length ? (pics.includes(o.look) ? o.look : o.mode === "brawl" ? "street" : o.mode === "shooter" ? "space" : "meadow") : "";
    looks.replaceChildren(h("p", {class: "note"}, modeHelp[o.mode]), list.length ? h("div", {}, h("h3", {}, "Look"), h("div", {class: "looks"}, list.map(k => btn([themeShow(k), lookOf(k).name], () => { o.look = k; o.pic = LIB.pictures[k] ? k : o.pic; showLooks(); }, {class: "look" + (k === o.look ? " on" : "")})))) : "",
      pics.length ? h("div", {}, h("h3", {}, "Background"), h("div", {class: "looks"}, pics.map(k => btn([copyCanvas(libPicture(LIB.pictures[k].px, LIB.pictures[k].w, LIB.pictures[k].h, LIB.pictures[k].pal)), LIB.pictures[k].name], () => { o.pic = k; showLooks(); }, {class: "look" + (k === o.pic ? " on" : "")})))) : "");
    plans.show();
  };
  showLooks();
  dialog("New level", h("div", {class: "wide"}, field("Name", name), field("Kind of level", modes), plans.box, looks), [["Cancel"], ["Import from LDtk…", importLdtk], ["Create", () => { if (o.layout) buildLayout(o, name.value); else build(); }, "go"]]);
  const build = async () => {
    const [w, hh] = MODE_SIZE[o.mode] || [80, 20], map = Array(w * hh).fill(0), g = grid(map, w, hh);
    if (o.look && !await addPart("theme", o.look)) return;
    let pic = -1;
    if (o.pic) { const r = await addPart("picture", o.pic); if (!r) return; pic = r.pictures[0]; }
    const r = o.look ? themeRoles(o.look) : {}, put = (x, y, role) => { if (r[role] !== undefined) g.set(x, y, r[role]); };
    if (o.mode === "platformer") { for (let y = hh - 4; y < hh; y++) for (let x = 0; x < w; x++) put(x, y, "g15"); edgeArea(g, 0, 0, w, hh, true, Array(w * hh).fill(0)); }
    else if (["topdown", "map"].includes(o.mode)) { for (let y = 0; y < hh; y++) for (let x = 0; x < w; x++) put(x, y, !x || !y || x > w - 2 || y > hh - 2 ? "g15" : "floor"); edgeArea(g, 0, 0, w, hh); }
    else if (o.mode === "race") { for (let y = 0; y < hh; y++) for (let x = 0; x < w; x++) put(x, y, x > 5 && x < 14 ? y === 8 ? "goal" : x === 9 && y % 3 === 0 ? "line" : "floor" : "grass"); }
    else if (o.mode === "sport") {
      const line = (x, y) => (x === 1 || x === w - 2 || x === w >> 1) && y > 1 && y < hh - 2 || (y === 2 || y === hh - 3) && x > 0 && x < w - 1;
      for (let y = 0; y < hh; y++) for (let x = 0; x < w; x++) put(x, y, y < 2 || y === hh - 1 ? "crowd" : (!x || x === w - 1) ? Math.abs(y - hh / 2) < 3 ? "goal" : "block" : line(x, y) ? "l15" : x >> 2 & 1 ? "floor2" : "floor");
      edgeArea(g, 0, 0, w, hh);
    }
    else if (o.mode === "puzzle") { if (!await addPart("puzzle", "all")) return; map.splice(0, map.length, ...puzzleMap(puzzleClean(), puzzleBits())); }
    const p = P.objects.findIndex(b => b.kind === "player"), at = {puzzle: puzzleHero(puzzleClean()), platformer: [3, hh - 5], shootup: [w >> 1, hh - 3], race: [9, hh - 4], brawl: [3, 10]}[o.mode] || [3, hh >> 1];
    Object.assign(lv, {thing: -1, area: null, x: 0, y: o.mode === "platformer" || o.mode === "race" || o.mode === "shootup" ? 1e6 : 0, world: false, brush: null, layer: 0});
    addItem("levels", {name: name.value || "Level", mode: o.mode, sky: pic >= 0 && P.pictures[pic].sky || now?.sky || "#6db6ff", music: now?.music ?? -1, parallax: "medium", camera: "follow", scroll: 1, back: null, picture: pic, w, h: hh, map, things: p < 0 ? [] : [{o: p, x: at[0], y: at[1]}], ...o.mode === "puzzle" ? {puzzle: {kind: "pairs"}} : {}});
  };
}
function resizeLevel(l) {
  const v = {w: l.w, h: l.h}, w = h("input", {type: "number", min: 20, max: 1000, value: l.w}), hh = h("input", {type: "number", min: 13, max: 1000, value: l.h});
  const left = h("select", {}, ["on the right", "on the left"].map(t => h("option", {}, t))), top = h("select", {}, ["at the top", "at the bottom"].map(t => h("option", {}, t)));
  dialog("Level size", h("div", {}, field("Width (tiles)", w), field("Add or cut", left), field("Height (tiles)", hh), field("Add or cut", top), h("p", {class: "note"}, "One screen is 20 x 13 tiles.")), [["Cancel"], ["Change size", () => {
    v.w = clamp(Math.round(+w.value) || l.w, 20, 1000); v.h = clamp(Math.round(+hh.value) || l.h, 13, 1000);
    if (v.w * v.h > 30000) { toast("That is too big. Width times height can be at most 30 000."); return false; }
    const dx = left.selectedIndex ? v.w - l.w : 0, dy = top.selectedIndex ? 0 : v.h - l.h, map = Array(v.w * v.h).fill(emptyTile(l));
    for (let y = 0; y < l.h; y++) for (let x = 0; x < l.w; x++) if (x + dx >= 0 && x + dx < v.w && y + dy >= 0 && y + dy < v.h) map[(y + dy) * v.w + x + dx] = l.map[y * l.w + x];
    l.things.forEach(t => { t.x += dx; t.y += dy; });
    const lost = l.things.filter(t => t.x < 0 || t.y < 0 || t.x >= v.w || t.y >= v.h).length;
    l.things = l.things.filter(t => t.x >= 0 && t.y >= 0 && t.x < v.w && t.y < v.h);
    if (l.shapes) { shiftPlaced(l, "x", -1000, dx); if (l.shapes) shiftPlaced(l, "y", -1000, dy); }
    Object.assign(l, {w: v.w, h: v.h, map}); lv.thing = -1; lv.area = null; lv.weak = null; commit(); render();
    if (lost) toast(lost + " objects outside the new size were removed. Undo brings them back.");
  }, "go"]]);
}

/* ---- more or less room in the middle of a level, swapping, rows of things ---- */
function moreRoom(l, down, at, n) {
  const before = l.things.length;
  if (changeLines(l, down, at, n) === false) return;
  commit(); render();
  if (before > l.things.length) toast(before - l.things.length + " objects went with it. Undo brings them back.");
}
function changeLines(l, down, at, n) {                          // n lines more in front of line `at`, or -n lines from there taken away
  const w = down ? l.w : l.w + n, hh = down ? l.h + n : l.h;
  if (n > 0 && (w > 1000 || hh > 1000 || w * hh > 30000)) { toast("The level would be too big. Width times height can be at most 30 000."); return false; }
  if (w < 20 || hh < 13) { toast("A level can't be smaller than one screen, 20 × 13 tiles."); return false; }
  const old = (x, y) => l.map[y * l.w + x], none = emptyTile(l), flat = v => { const t = P.tiles[v]; return t && !["slope", "loopl", "loopr"].includes(t.type) ? t.type + (t.theme || v) : ""; };
  const map = Array(w * hh).fill(none);
  for (let y = 0; y < hh; y++) for (let x = 0; x < w; x++) {
    const i = down ? y : x, q = i < at ? i : i - n, u = down ? x : q, v = down ? q : y;
    if (n > 0 && i >= at && i < at + n) {                        // the ground goes on through the new part when it does so on both sides
      if (at < 1) continue;
      const a = down ? old(x, at - 1) : old(at - 1, y), b = down ? old(x, at) : old(at, y);
      if (flat(a) && flat(a) === flat(b)) map[y * w + x] = a;
    } else map[y * w + x] = old(u, v);
  }
  const k = down ? "y" : "x";
  if (n < 0) l.things = l.things.filter(t => t[k] < at || t[k] >= at - n || P.objects[t.o]?.kind === "player");
  l.things.forEach(t => { if (t[k] >= at) t[k] = Math.max(n < 0 ? Math.min(at, (down ? hh : w) - 1) : 0, t[k] + n); });
  if (l.shapes) shiftPlaced(l, k, at, n);
  Object.assign(l, {w, h: hh, map}); lv.thing = -1; lv.area = null; lv.weak = null;
}
function replaceKind(l) {
  const a = lv.area && !look?.onBack ? {...lv.area} : {x: 0, y: 0, w: l.w, h: l.h}, inside = (x, y) => x >= a.x && y >= a.y && x < a.x + a.w && y < a.y + a.h;
  const q = {things: lv.layer === 1, from: -1, to: -1}, box = h("div", {class: "wide"});
  const show = () => {
    const count = new Map(), add = v => count.set(v, (count.get(v) || 0) + 1);
    if (q.things) l.things.forEach(t => { if (inside(t.x, t.y) && P.objects[t.o]?.kind !== "player") add(t.o); }); else l.map.forEach((v, i) => { if (v && inside(i % l.w, Math.floor(i / l.w))) add(v); });
    const all = (q.things ? P.objects : P.tiles).map((o, i) => i).filter(i => q.things ? P.objects[i].kind !== "player" : i > 0), name = i => (q.things ? P.objects : P.tiles)[i].name;
    const pics = (list, k, tip) => h("div", {class: "tiles", style: "max-height:170px;overflow:auto"}, list.map(i => btn(q.things ? thumb(spritePic(P.objects[i].sprite), 32) : thumb(tilePic(i), 32), () => { q[k] = i; show(); }, {class: q[k] === i ? "on" : "", title: name(i) + tip(i), "aria-label": name(i)})));
    box.replaceChildren(h("div", {class: "row"}, btn("Tiles", () => { Object.assign(q, {things: false, from: -1, to: -1}); show(); }, {class: "small" + (q.things ? "" : " on")}), btn("Objects", () => { Object.assign(q, {things: true, from: -1, to: -1}); show(); }, {class: "small" + (q.things ? " on" : "")})),
      h("h3", {}, "Take these away" + (q.from >= 0 ? `: ${name(q.from)}, ${count.get(q.from)} of them` : "")), count.size ? pics([...count.keys()].sort((x, y) => x - y), "from", i => ` (${count.get(i)})`) : h("p", {class: "dim"}, "There is nothing here."),
      h("h3", {}, "Put these there instead" + (q.to >= 0 ? ": " + name(q.to) : "")), pics(all, "to", () => ""), h("p", {class: "note"}, lv.area ? "Only in the selected area." : "In the whole level. Select an area first to change only that."));
  };
  show();
  dialog("Replace", box, [["Cancel"], ["Replace", () => {
    if (q.from < 0 || q.to < 0) { toast("Pick one in each list."); return false; }
    let n = 0;
    if (q.things) l.things.forEach(t => { if (t.o === q.from && inside(t.x, t.y)) { t.o = q.to; n++; } }); else l.map = l.map.map((v, i) => v === q.from && inside(i % l.w, Math.floor(i / l.w)) ? (n++, q.to) : v), lv.area || remapPlaced(l, v => v === q.from ? q.to : v, ["under"]);
    lv.weak = null; commit(); render(); toast(n + " replaced.");
  }, "go"]]);
}
function rowOf(l, t) {
  const num = (v, a, b) => h("input", {type: "number", min: a, max: b, value: v}), n = num(5, 1, 50), rows = num(1, 1, 20), dx = num(2, 1, 20), dy = num(2, 1, 20), val = (e, a, b) => clamp(Math.round(+e.value) || a, a, b);
  dialog("Make a row", h("div", {}, field("How many side by side", n), field("Tiles between them", dx), field("How many rows", rows), field("Tiles between the rows", dy), h("p", {class: "note"}, "They go to the right of this one and down.")), [["Cancel"], ["Make", () => {
    let full = 0, out = 0;
    for (let j = 0; j < val(rows, 1, 20); j++) for (let i = 0; i < val(n, 1, 50); i++) {
      const x = t.x + i * val(dx, 1, 20), y = t.y + j * val(dy, 1, 20);
      if (!i && !j || l.things.some(q => q.o === t.o && q.x === x && q.y === y)) continue;
      if (x >= l.w || y >= l.h) out++; else if (l.things.length >= 99) full++; else l.things.push({...clone(t), x, y});
    }
    commit(); render();
    if (full) toast("A level can have 99 objects. " + full + " did not fit."); else if (out) toast(out + " fell outside the level and were left out.");
  }, "go"]]);
}

/* ---- choosing from the library ---- */
async function pickTheme(title, top, done, extra) {
  try { await loadLibrary(); } catch (e) { return oops(e); }
  const keys = Object.keys(LIB.themes).filter(k => LIB.themes[k].top === top && !isMade(k));
  const box = dialog(title, h("div", {class: "wide"}, extra || "", top ? "" : textureShelf(k => { box.done(); done(k); }), top ? "" : h("h3", {}, "Ready-made looks"), h("div", {class: "looks"}, keys.map(k => btn([themeShow(k), LIB.themes[k].name], () => { box.done(); done(k); }, {class: "look"})))), [["Cancel"]]);
}
async function pickPicture(l) {
  try { await loadLibrary(); } catch (e) { return oops(e); }
  const use = i => { l.picture = i; l.back = null; if (P.pictures[i]?.sky) l.sky = P.pictures[i].sky; commit(); render(); };
  const box = dialog("Background", h("div", {class: "wide"}, h("div", {class: "row"}, btn("Use a picture file", () => { box.done(); bringBack(); }, {help: "PNG or JPG. It is made to fit and gets 15 colours."}), P.pictures?.[l.picture] ? btn("Paint the depth", () => { box.done(); paintDepth(l); }, {class: "go"}) : ""), h("div", {class: "looks"}, btn([h("div", {class: "nopic"}), "Only the sky"], () => { box.done(); l.picture = -1; l.back = null; commit(); render(); }, {class: "look"}),
    Object.entries(LIB.pictures).map(([k, p]) => btn([copyCanvas(libPicture(p.px, p.w, p.h, p.pal)), p.name], async () => { box.done(); const r = await addPart("picture", k); if (r) use(r.pictures[0]); }, {class: "look"})))), [["Cancel"]]);
}
const GROUPS = [["Players", k => k === "player"], ["Enemies", k => k.startsWith("enemy")], ["Things", k => !k.startsWith("enemy") && k !== "player"]];
async function pickThing() {
  try { await loadLibrary(); } catch (e) { return oops(e); }
  const box = dialog("Add from the library", h("div", {class: "wide"}, GROUPS.map(([t, f]) => [h("h3", {}, t), h("div", {class: "looks small"}, Object.entries(LIB.catalog).filter(([, o]) => f(o.kind)).map(([k, o]) => {
    const s = LIB.sprites[o.sprite];
    return btn([s ? thumb(copyCanvas(libPicture(s.px, s.w, s.h, s.pal)), 48) : "", o.name], async () => { box.done(); const r = await addPart("object", k); if (r) { const i = P.objects.findIndex(q => q.lib === k); commit(); setBrush({kind: "thing", o: i >= 0 ? i : r.objects[r.objects.length - 1]}); } }, {class: "look"});
  }))])), [["Cancel"]]);
}
function setBrush(b) {
  lv.brush = b; lv.thing = lv.shape = -1; lv.area = null;
  if (b.kind === "thing") { lv.layer = 1; lv.tool = "Draw"; } else { if (lv.layer === 1) lv.layer = 0; if (!["Draw", "Box", "Fill"].includes(lv.tool) || b.kind === "stamp") lv.tool = "Draw"; }
  lv.hide[lv.layer] = false; render();
}
const drawn = (cells, w, hh, max) => {                       // a small picture of a stamp
  const c = h("canvas", {width: w * 16, height: hh * 16}), x = c.getContext("2d");
  cells.forEach((v, i) => { if (v > 0) x.drawImage(placedPic(v, cells[i - w], i % w, Math.floor(i / w)), i % w * 16, Math.floor(i / w) * 16); });
  const z = Math.min(max / c.width, max / c.height, 2); c.style.cssText = `width:${c.width * z}px;height:${c.height * z}px`;
  return c;
};

/* ---- finding things in the project ---- */
function findAnything() {
  const out = h("div", {class: "list"}), q = h("input", {placeholder: "Name of a level, object or tile", style: "width:100%", oninput: () => show()});
  const show = () => {
    const w = q.value.trim().toLowerCase(), hit = n => (n || "").toLowerCase().includes(w), rows = [];
    P.levels.forEach((l, i) => { if (hit(l.name)) rows.push(["Level", l.name, copyCanvas(miniature(l, 48, 28)), () => { openLevel(i); }]); });
    P.levels.forEach((l, n) => l.things.forEach((t, i) => { if (w && rows.length < 80 && (hit(P.objects[t.o]?.name) || hit(t.text))) rows.push(["In " + l.name, P.objects[t.o]?.name, thumb(spritePic(P.objects[t.o]?.sprite), 28), () => { openLevel(n); lv.layer = 1; lv.tool = "Draw"; lv.thing = i; lv.go = [t.x, t.y]; render(); }]); }));
    P.objects.forEach((o, i) => { if (rows.length < 80 && hit(o.name)) rows.push(["Object", o.name, thumb(spritePic(o.sprite), 28), () => setBrush({kind: "thing", o: i})]); });
    if (w && P.levels[sel.levels]?.mode === "platformer") Object.values(blockSets).forEach(q => q.blocks?.forEach(b => { if (rows.length < 80 && hit(b.name)) rows.push(["Block, " + themeName(b.theme), b.name, blockThumb(b, 28), () => setBrush(b)]); }));
    P.tiles.forEach((t, i) => { if (w && rows.length < 80 && hit(t.name)) rows.push(["Tile", t.name, thumb(tilePic(i), 28), () => setBrush({kind: "tile", tiles: [i]})]); });
    out.replaceChildren(...rows.slice(0, 80).map(([a, b, c, f]) => btn([c, h("b", {class: "grow"}, b), h("span", {class: "dim"}, a)], () => { box.done(); f(); }, {class: "item"})));
  };
  const box = dialog("Find", h("div", {class: "wide"}, q, out), [["Close"]]);
  show(); q.focus();
}
function openLevel(i) { sel.levels = i; Object.assign(lv, {world: false, thing: -1, shape: -1, area: null, x: 0, y: 0, weak: null, go: "start"}); render(); }

/* ---- all levels at once ---- */
function levelMap() {
  let from = -1;
  const map = rm.tab ?? P.levels.some(isRoom), tab = (t, on) => btn(t, () => { rm.tab = on; if (on && isRoom(P.levels[sel.levels])) rm.sel = sel.levels; render(); }, {class: "small" + (map === on ? " on" : ""), "aria-pressed": map === on});
  const tabs = [tab("In order", false), tab("World map", true)];
  if (map) return h("div", {class: "roompage"}, h("div", {class: "bar"}, tabs, h("span", {class: "grow"}), btn("Back to the level", () => { lv.world = false; render(); }, {class: "small", title: "W"})), roomView());
  return h("div", {class: "mid", style: "height:100%", "data-keep": "world"}, h("div", {class: "row"}, tabs, h("h2", {class: "grow", style: "margin:0"}, "All levels, in the order they are played"), btn("+ New level", newLevel, {class: "go"}), btn("Back to the level", () => { lv.world = false; render(); }, {title: "W"})),
    h("p", {class: "dim"}, "Click a level to open it. Drag it to change the order."),
    h("div", {class: "world"}, P.levels.map((l, i) => {
      const c = btn([miniature(l, 280, 130), h("div", {}, h("b", {}, levelTitle(l, i)), h("div", {class: "dim"}, `${MODES.find(m => m[0] === l.mode)?.[1] || l.mode}, ${l.w} × ${l.h}`))], () => openLevel(i), {class: "pick" + (i === sel.levels ? " on" : ""), draggable: true});
      c.addEventListener("dragstart", e => { from = i; e.dataTransfer.setData("text/plain", ""); });
      c.addEventListener("dragover", e => e.preventDefault());
      c.addEventListener("drop", e => { e.preventDefault(); if (from < 0 || from === i) return; sel.levels = from; while (from !== i) { const by = from < i ? 1 : -1; moveItem("levels", from, by); from += by; } });
      return c;
    })));
}

/* ---- the editor ---- */
let look = null;                                             // what the keyboard needs from the open level
/* A race seen from above becomes a 3D road: cars seen from behind, things beside the road and a horizon. */
async function from3d(l) {
  const kind = t => P.objects[t.o]?.kind, looks = {snow: ["roadsnowfir", "roadsnowman"], desert: ["roaddead", "roadcliff"], night: ["roadtower", "roadsign"], city: ["roadhouse", "roadtower"], beach: ["roadpalm", "roadboard"], lava: ["roaddead", "roadcliff"], grass: ["roadtree", "roadfence"]};
  l.road ??= "grass"; l.hills ??= "small";
  if (l.things.some(t => ["car", "player"].includes(kind(t)) && !/^(racer|coupe)/.test(P.objects[t.o].lib || ""))) {
    const get = async (kind, id) => (await addPart(kind, id))?.[kind + "s"][0];
    const hero = await get("object", "racer"), cars = [], side = []; let pic = P.pictures?.[l.picture] ? l.picture : await get("picture", "ocean"), n = 0;
    for (const id of ["coupeyellow", "coupeblue", "coupegreen"]) cars.push(await get("object", id));
    for (const id of looks[l.road]) side.push(await get("object", id));
    if ([hero, pic, ...cars, ...side].some(v => v == null)) return render();
    l.picture = pic; l.back = null;
    l.things = l.things.filter(t => kind(t) !== "decoration").map(t => ({...t, o: kind(t) === "player" ? hero : kind(t) === "car" ? cars[n++ % 3] : t.o}));
    const road = i => l.map[i] > 0 && !P.tiles[l.map[i]]?.role?.startsWith("grass") && !["solid", "slow"].includes(P.tiles[l.map[i]]?.type);
    const step = Math.max(6, Math.ceil(l.h / Math.max(1, 96 - l.things.length)));
    for (let y = 6, j = 0; y < l.h - 6; y += step, j++) {
      let a = 0, b = l.w - 1; while (a < b && !road(y * l.w + a)) a++; while (b > a && !road(y * l.w + b)) b--;
      if (a < b) l.things.push({o: side[j % 5 === 4 ? 1 : 0], x: j % 2 ? Math.max(0, a - 2) : Math.min(l.w - 1, b + 2), y, text: "", hidden: false});
    }
    lv.thing = -1; commit(); toast("The cars are now seen from behind. Undo brings the old view back.");
  }
  render();
}
TABS.Levels = () => {
  if (!libraryReady()) { loadLibrary().then(() => { if (TAB === "Levels") render(); }).catch(oops); }
  look = null;
  const l = P.levels[sel.levels];
  if (!l) return h("div", {class: "mid"}, btn("+ New level", newLevel, {class: "go"}));
  if (lv.world) return levelMap();
  if (easy.on) easyState(l);
  if (!l.things[lv.thing]) lv.thing = -1;
  cleanPlaced(l);
  if (lv.shapeOf !== l || lv.thing >= 0 || lv.area) { if (lv.shapeOf) lv.shape = -1; lv.shapeOf = l; }
  if (lv.layer === 2 && !l.back && lv.tool !== "Draw") lv.tool = "Draw";
  const themes = levelThemes(l);
  if (!lv.brush || lv.brush.kind === "thing" && !P.objects[lv.brush.o] || lv.brush.kind === "tile" && !P.tiles[lv.brush.tiles[0]]) {
    const t = themes.find(k => pathsOf(k).length) || projectThemes()[0];
    lv.brush = t && pathsOf(t).length ? {kind: "terrain", theme: t, fam: pathsOf(t)[0]} : {kind: "tile", tiles: [Math.min(1, P.tiles.length - 1)]};
  }
  const onBack = lv.layer === 2 && !!l.back, W = onBack ? 32 : l.w, H = onBack ? 16 : l.h, map = onBack ? l.back : l.map, g = Object.assign(grid(map, W, H), {room: isRoom(l)});
  const canvas = h("canvas", {tabIndex: -1}), sizer = h("div", {}, canvas), scroller = h("div", {class: "scroller"}, sizer), x = canvas.getContext("2d");
  const mini = h("canvas", {class: "mini", height: 44, title: "Click to go there"}), where = h("span", {class: "dim where"});
  const empty = emptyTile(l, onBack);
  const hands = shapeHands(l, onBack, () => later());
  let alt = false, hover = null, act = null, space = false, ghost = null;
  sizer.style.cssText = `width:${W * 16 * lv.zoom}px;height:${H * 16 * lv.zoom}px`;

  const heroThing = l.things.find(t => P.objects[t.o]?.kind === "player"), hero = P.objects[heroThing?.o] || P.objects.find(o => o.kind === "player");
  const thingAt = (px, py) => {
    for (let i = l.things.length - 1; i >= 0; i--) { const [a, b, w, hh] = hiddenBox(l.things[i]); if (px >= a && py >= b && px < a + w && py < b + hh) return i; }
    const cx = Math.floor(px / 16), cy = Math.floor(py / 16); return l.things.findIndex(t => t.x === cx && t.y === cy);
  };
  const brushStamp = () => lv.brush.kind === "stamp" ? lv.brush : null;
  const hard = (i, j) => j >= H || ["solid", "slope"].includes(P.tiles[g.at(i, j)]?.type) && !/^Loop/.test(P.tiles[g.at(i, j)]?.role || "");
  const stampPos = (s, cx, cy) => {                          // ready-made pieces stand on the ground when it is close
    if (s.block) return blockPos(g, s, cx, cy, alt);
    const px = cx - (s.w >> 1), py = cy - s.h + 1; if (!s.theme || !s.name || onBack || l.mode !== "platformer") return [px, py];
    const [row, col] = standsOn(s), i = clamp(px + col, 0, W - 1);
    for (const d of [0, 1, -1, 2, -2, 3, -3, -4]) if (cy + d > 0 && hard(i, cy + d) && !hard(i, cy + d - 1)) return [px, cy + d - row];
    return [px, py];
  };

  /* -- drawing the view -- */
  const label = (t, a, b, color, size = 11) => { x.font = `600 ${size}px system-ui`; const w = x.measureText(t).width; x.fillStyle = "#000b"; x.fillRect(a - 3, b - size, w + 6, size + 5); x.fillStyle = color; x.fillText(t, a, b); };
  const XRAY = {solid: "#ff5f6d", ice: "#7ad7ff", oneway: "#ffd84d", hazard: "#ff3df2", goal: "#ffffff", ladder: "#b98cff", boost: "#ff9d2e", slow: "#4d9dff", slope: "#6dff8a", loopl: "#39e6d0", loopr: "#f0a0ff", grass: "#4cd137", ledge: "#c98a3a", water: "#2f6bff"};
  let shown = 0;
  const draw = () => {
    shown = 0;
    const vw = scroller.clientWidth, vh = scroller.clientHeight, z = lv.zoom, S = 16 * z;
    if (!vw || !vh) return;
    if (canvas.width !== vw || canvas.height !== vh) { canvas.width = vw; canvas.height = vh; canvas.style.width = vw + "px"; canvas.style.height = vh + "px"; }
    lv.x = scroller.scrollLeft; lv.y = scroller.scrollTop;
    const ox = -lv.x, oy = -lv.y, x0 = Math.max(0, Math.floor(lv.x / S)), y0 = Math.max(0, Math.floor(lv.y / S)), x1 = Math.min(W - 1, Math.floor((lv.x + vw) / S)), y1 = Math.min(H - 1, Math.floor((lv.y + vh) / S));
    const faint = n => lv.alone && lv.layer !== n ? .25 : 1;
    x.imageSmoothingEnabled = z < 1; x.fillStyle = "#0b0d12"; x.fillRect(0, 0, vw, vh);
    x.save(); x.beginPath(); x.rect(ox, oy, W * S, H * S); x.clip();
    x.fillStyle = l.sky || "#000"; x.fillRect(0, 0, vw, vh);
    const tiles = (m, w, hh, a0, b0, a1, b1, px, py, s) => { for (let j = b0; j <= b1; j++) for (let i = a0; i <= a1; i++) { const v = m[j % hh * w + i % w]; if (v > 0) x.drawImage(placedPic(v, j % hh ? m[(j % hh - 1) * w + i % w] : 0, i % w, j % hh), Math.round(px + i * s), Math.round(py + j * s), Math.ceil(s), Math.ceil(s)); } };
    const pic = !l.back && P.pictures?.[l.picture];
    if (!lv.hide[2] && !onBack) {
      x.globalAlpha = faint(2);
      if (pic) {
        const c = picture(pic.px, pic.w, pic.h, palOf(pic.pal)), tall = Math.min(vh, H * S), s = Math.max(z, tall / pic.h), w = pic.w * s;
        for (let a = -(lv.x * .25 % w); a < vw; a += w) x.drawImage(c, a, Math.max(0, oy) + Math.min(0, tall - pic.h * s), w, pic.h * s);
      } else if (l.back) { const s = S, a = -(lv.x * .25 % (32 * s)); for (let b = a; b < vw; b += 32 * s) tiles(l.back, 32, 16, 0, 0, 31, Math.min(63, Math.ceil(vh / s)), b, 0, s); }
      x.globalAlpha = 1;
    }
    if (onBack || !lv.hide[0]) { x.globalAlpha = onBack ? 1 : faint(0); tiles(map, W, H, x0, y0, x1, y1, ox, oy, S); x.globalAlpha = 1; }
    if (ghost && ghost.cells) ghost.cells.forEach((v, i) => { if (v > 0) x.drawImage(placedPic(v, ghost.cells[i - ghost.w], ghost.x + i % ghost.w, ghost.y + Math.floor(i / ghost.w)), ox + (ghost.x + i % ghost.w) * S, oy + (ghost.y + Math.floor(i / ghost.w)) * S, S, S); });
    if (lv.xray && !onBack) {
      x.fillStyle = "#0a0d18a6"; x.fillRect(0, 0, vw, vh);
      for (let j = y0; j <= y1; j++) for (let i = x0; i <= x1; i++) {
        const v = map[j * W + i], t = P.tiles[v], c = t && XRAY[t.type];
        if (!c) continue;
        x.globalAlpha = .85; x.drawImage(tintPic(v, c), ox + i * S, oy + j * S, S, S); x.globalAlpha = 1;
        if (z >= 2 && ["slope", "loopl", "loopr"].includes(t.type)) { const a = tileAngle(t.px); if (a !== null && a) { x.font = "600 10px system-ui"; x.fillStyle = "#000"; x.fillText(Math.abs(a) + "°", ox + i * S + 4, oy + j * S + S - 5); } }
      }
    }
    if (!onBack && !lv.hide[1]) l.things.forEach((t, i) => {
      const s = P.sprites[P.objects[t.o]?.sprite], [a, b, w, hh] = hiddenBox(t), o = P.objects[t.o] || {}, m = act?.kind === "thing" && act.i === i ? act : null, dx = m ? (m.x - t.x) * 16 : 0, dy = m ? (m.y - t.y) * 16 : 0;
      const sx = ox + (a + dx) * z, sy = oy + (b + dy) * z;
      if (sx > vw + 400 || sy > vh + 400 || sx + w * z < -400 || sy + hh * z < -400) return;
      x.globalAlpha = (t.hidden ? .4 : 1) * faint(1) * (lv.xray ? .75 : 1); x.drawImage(spritePic(o.sprite), sx, sy, w * z, hh * z); x.globalAlpha = 1;
      const span = (up, n) => { x.strokeStyle = "#ffd84d"; x.setLineDash([5, 4]); x.beginPath(); const mx = ox + (t.x * 16 + 8 + dx) * z, my = oy + (t.y * 16 + 8 + dy) * z; if (up) { x.moveTo(mx, my - n * z); x.lineTo(mx, my + n * z); } else { x.moveTo(mx - n * z, my); x.lineTo(mx + n * z, my); } x.stroke(); x.setLineDash([]); };
      if (lv.xray || i === lv.thing) {
        if (o.range && ["enemy_walk", "enemy_fly", "platform"].includes(o.kind) && !o.moves) span(o.vertical, o.range * 16);
        const aim = (dx2, dy2) => { x.strokeStyle = "#6dff8a"; x.setLineDash([5, 4]); x.beginPath(); const mx = sx + w * z / 2, my = sy + hh * z / 2; x.moveTo(mx, my); x.lineTo(mx + dx2 * S, my + dy2 * S); x.stroke(); x.setLineDash([]); };
        if (o.range && (["fan", "crusher", "bar"].includes(o.kind) || o.moves === "stepon")) { const [ax, ay] = {left: [-1, 0], right: [1, 0], up: [0, -1], down: [0, 1]}[o.way || {crusher: "down", bar: "right"}[o.kind] || "up"]; aim(ax * o.range, ay * o.range); }
        if (o.kind === "cannon") { const a = (o.angle ?? 45) * Math.PI / 180; aim(Math.cos(a) * 5, -Math.sin(a) * 5); }
        if (o.moves === "swing" || o.moves === "circle") { x.strokeStyle = "#ffd84d"; x.beginPath(); const mx = sx + w * z / 2, my = sy + hh * z / 2 - (o.moves === "swing" ? o.range * S : 0); if (o.moves === "swing") x.arc(mx, my, o.range * S, Math.PI / 6, Math.PI * 5 / 6); else x.arc(mx, my, o.range * S, 0, 7); x.stroke(); }
        if (o.range && ["enemy_chase", "enemy_stand"].includes(o.kind)) { x.strokeStyle = "#ffd84d"; x.setLineDash([5, 4]); x.strokeRect(ox + (t.x + .5 - o.range) * S, oy + (t.y + .5 - o.range) * S, o.range * 2 * S, o.range * 2 * S); x.setLineDash([]); }
        if (o.kind === "spring") { const n = (o.jump || 3.5) * 16; x.strokeStyle = "#6dff8a"; x.beginPath(); const mx = ox + (t.x * 16 + 8 + dx) * z, my = oy + (t.y * 16 + dy) * z; x.moveTo(mx, my); x.lineTo(mx, my - n * z); x.moveTo(mx - 8, my - n * z); x.lineTo(mx + 8, my - n * z); x.stroke(); }
      }
      if (lv.xray) { const q = hitBox(s, ["topdown", "map"].includes(l.mode) && o.kind === "player"); x.strokeStyle = "#7dffb0"; x.lineWidth = 1.5; x.strokeRect(sx + q[0] * z, sy + q[1] * z, q[2] * z, q[3] * z); x.lineWidth = 1; if (z >= 1.5) label(o.name || "", sx, sy - 4, "#fff", 10); }
      if (i === lv.thing) { x.strokeStyle = "#fff"; x.lineWidth = 2; x.strokeRect(sx - 1, sy - 1, w * z + 2, hh * z + 2); x.lineWidth = 1; }
    });
    if (ghost?.things) ghost.things.forEach(t => { const b = hiddenBox({...t, x: t.x + ghost.x, y: t.y + ghost.y}); x.globalAlpha = .8; x.drawImage(spritePic(P.objects[t.o]?.sprite), ox + b[0] * z, oy + b[1] * z, b[2] * z, b[3] * z); x.globalAlpha = 1; });
    if (lv.grid && z >= 1) {
      x.strokeStyle = "#ffffff1c"; x.beginPath();
      for (let i = x0; i <= x1 + 1; i++) { x.moveTo(ox + i * S + .5, 0); x.lineTo(ox + i * S + .5, vh); }
      for (let j = y0; j <= y1 + 1; j++) { x.moveTo(0, oy + j * S + .5); x.lineTo(vw, oy + j * S + .5); }
      x.stroke();
    }
    if (l.camera === "screens" && !onBack) { x.strokeStyle = "#ffa03c"; x.beginPath(); for (let i = 0; i <= W; i += 20) { x.moveTo(ox + i * S, 0); x.lineTo(ox + i * S, vh); } for (let j = 0; j <= H; j += 13) { x.moveTo(0, oy + j * S); x.lineTo(vw, oy + j * S); } x.stroke(); }
    if (!onBack && l.mode === "platformer" && (lv.xray || lv.layer === 0)) for (const q of loopNotes(l)) if (z >= 1) label("⚠ Too slow for the loop?", ox + q.x * S, oy + q.fy * S + S, "#ffd84d", 12);
    /* what the pointer would do */
    if (hover && !act && !space) {
      const [cx, cy] = hover.c, hx = ox + cx * S, hy = oy + cy * S, s = brushStamp();
      if (lv.layer === 1 && lv.tool === "Draw" && lv.brush.kind === "thing" && hover.t < 0) { const b = hiddenBox({o: lv.brush.o, x: cx, y: cy}); x.globalAlpha = .55; x.drawImage(spritePic(P.objects[lv.brush.o]?.sprite), ox + b[0] * z, oy + b[1] * z, b[2] * z, b[3] * z); x.globalAlpha = 1; }
      else if (s && lv.tool === "Draw" && lv.layer !== 1) {
        const [px, py] = stampPos(s, cx, cy); x.globalAlpha = .7; s.cells.forEach((v, i) => { if (s.block ? v >= 0 : v > 0) x.drawImage(s.block ? blockPic(s, i, px, py) : placedPic(v, s.cells[i - s.w], px + i % s.w, py + Math.floor(i / s.w)), ox + (px + i % s.w) * S, oy + (py + Math.floor(i / s.w)) * S, S, S); });
        (s.things || []).forEach(t => { const b = hiddenBox({...t, x: t.x + px, y: t.y + py}); x.drawImage(spritePic(P.objects[t.o]?.sprite), ox + b[0] * z, oy + b[1] * z, b[2] * z, b[3] * z); });
        x.globalAlpha = 1; x.strokeStyle = "#fff"; x.strokeRect(ox + px * S, oy + py * S, s.w * S, s.h * S);
      } else if (lv.layer !== 1 && lv.tool === "Draw" && lv.brush.kind === "tile") { x.globalAlpha = .6; x.drawImage(tilePic(lv.brush.tiles[0]), hx, hy, S, S); x.globalAlpha = 1; }
      if (g.in(cx, cy)) { x.strokeStyle = lv.tool === "Erase" ? "#ff6b6b" : "#fff"; x.strokeRect(hx + .5, hy + .5, S - 1, S - 1); }
    }
    if (hover && lv.reach && l.mode === "platformer" && hero && !onBack) {
      const r = reach(hero), bx = ox + (hover.c[0] * 16 + 8) * z, by = oy + (hover.c[1] * 16 + 16) * z;
      x.strokeStyle = "#6dff8a"; x.lineWidth = 2;
      for (const d of [1, -1]) { x.beginPath(); r.path.forEach((q, i) => x[i ? "lineTo" : "moveTo"](bx + d * q[0] * z, by + q[1] * z)); x.stroke(); }
      x.setLineDash([4, 4]); x.beginPath(); x.moveTo(bx - r.far * 16 * z, by - r.high * 16 * z); x.lineTo(bx + r.far * 16 * z, by - r.high * 16 * z); x.stroke(); x.setLineDash([]); x.lineWidth = 1;
      label(`Jumps ${r.high.toFixed(1)} tiles up and ${r.far.toFixed(1)} across`, bx + 10, by - r.high * 16 * z - 16, "#6dff8a", 12);
    }
    const frame = (a, b, w, hh, c) => { x.strokeStyle = "#000"; x.lineWidth = 3; x.strokeRect(a, b, w, hh); x.strokeStyle = c; x.lineWidth = 1.5; x.setLineDash([6, 4]); x.strokeRect(a, b, w, hh); x.setLineDash([]); x.lineWidth = 1; };
    if (lv.screen && !onBack) { const c = hover ? [hover.px, hover.py] : heroThing ? [heroThing.x * 16 + 8, heroThing.y * 16] : [160, 104]; frame(ox + clamp(c[0] - 160, 0, Math.max(0, W * 16 - 320)) * z, oy + clamp(c[1] - 104, 0, Math.max(0, H * 16 - 208)) * z, 320 * z, 208 * z, "#ffa03c"); }
    if (act?.kind === "box" || act?.kind === "area") { const [a, b, w, hh] = rect(act.from, act.to); frame(ox + a * S, oy + b * S, w * S, hh * S, act.erase ? "#ff6b6b" : "#fff"); label(`${w} × ${hh}`, ox + a * S + 4, oy + b * S - 6, "#fff"); }
    else if (ghost) frame(ox + ghost.x * S, oy + ghost.y * S, ghost.w * S, ghost.h * S, "#7ab8ff");
    else if (lv.area) frame(ox + lv.area.x * S, oy + lv.area.y * S, lv.area.w * S, lv.area.h * S, "#7ab8ff");
    hands.draw(x, ox, oy, z, hover, frame, label, lv.tool === "Select" && !easy.on);
    x.restore();
    miniDraw(vw, vh, S);
  };
  const later = () => { if (!shown) shown = requestAnimationFrame(draw); };
  let small = null;
  const miniDraw = (vw, vh, S) => {
    const w = mini.clientWidth || 300; if (mini.width !== w) { mini.width = w; small = null; }
    small = small || miniature(onBack ? {...l, w: 32, h: 16, map, things: []} : l, w, 44);
    const m = mini.getContext("2d"), z = Math.min(w / W, 44 / H), a = (w - W * z) / 2, b = (44 - H * z) / 2; m.imageSmoothingEnabled = true;
    m.fillStyle = "#0b0d12"; m.fillRect(0, 0, w, 44); m.drawImage(small, 0, 0); m.strokeStyle = "#fff"; m.lineWidth = 1.5; m.strokeRect(a + lv.x / S * z, b + lv.y / S * z, Math.min(W, vw / S) * z, Math.min(H, vh / S) * z);
  };
  const jump = e => { const r = mini.getBoundingClientRect(), z = Math.min(r.width / W, 44 / H), S = 16 * lv.zoom; scroller.scrollLeft = ((e.clientX - r.left - (r.width - W * z) / 2) / z) * S - scroller.clientWidth / 2; scroller.scrollTop = ((e.clientY - r.top - (44 - H * z) / 2) / z) * S - scroller.clientHeight / 2; };
  mini.addEventListener("pointerdown", e => { mini.setPointerCapture(e.pointerId); jump(e); });
  mini.addEventListener("pointermove", e => { if (e.buttons) jump(e); });

  /* -- changing the level -- */
  const rect = (a, b) => [Math.min(a[0], b[0]), Math.min(a[1], b[1]), Math.abs(a[0] - b[0]) + 1, Math.abs(a[1] - b[1]) + 1];
  const changed = full => { lv.weak = null; small = null; commit(); if (full) render(); else later(); };
  const paintCell = (cx, cy, erase) => {
    if (!g.in(cx, cy)) return;
    if (erase) return g.set(cx, cy, bare(empty, cx));
    const b = lv.brush;
    if (b.kind === "terrain") {
      paintLand(g, b, cx, cy);
    } else if (b.kind === "tile") g.set(cx, cy, b.tiles[b.tiles.length > 1 ? Math.floor(Math.random() * b.tiles.length) : 0]);
  };
  const fit = (a, b, c, d, before, erase) => { if (!onBack || lv.brush.kind === "terrain") edgeArea(g, a, b, c, d, !erase && lv.grass && lv.brush.kind === "terrain" && !onBack, before); };
  const flood = (cx, cy, erase) => {
    if (!g.in(cx, cy)) return;
    const key = v => { const t = P.tiles[v], f = family(t); return !v ? "0" : f ? t.theme + "/" + f : t?.role?.startsWith("floor") ? t.theme + "/floor" : v + ""; }, k = key(g.at(cx, cy)), before = map.slice(), seen = new Uint8Array(W * H), todo = [[cx, cy]];
    let a = cx, b = cy, c = cx, d = cy; seen[cy * W + cx] = 1; const cells = [];
    while (todo.length) { const [i, j] = todo.pop(); cells.push([i, j]); a = Math.min(a, i); c = Math.max(c, i); b = Math.min(b, j); d = Math.max(d, j); for (const [u, v] of [[i + 1, j], [i - 1, j], [i, j + 1], [i, j - 1]]) if (g.in(u, v) && !seen[v * W + u] && key(before[v * W + u]) === k) { seen[v * W + u] = 1; todo.push([u, v]); } }
    cells.forEach(([i, j]) => paintCell(i, j, erase)); fit(a, b, c, d, before, erase); changed();
  };
  const addThings = (list, dx, dy) => {
    for (const t of list) {
      if (l.things.length >= 99) { toast("A level can have 99 objects."); break; }
      const n = {...t, x: t.x + dx, y: t.y + dy}; if (!g.in(n.x, n.y)) continue;
      if (P.objects[n.o]?.kind === "player") l.things = l.things.filter(q => P.objects[q.o]?.kind !== "player");
      l.things.push(n);
    }
  };
  const stampDown = (s, cx, cy) => { const [px, py] = stampPos(s, cx, cy), low = stampAt(g, s, px, py); if (!onBack) addThings(s.things || [], px, py); if (s.theme) edgeArea(g, px, py, px + s.w - 1, low, false); };
  const lift = (a, things = !lv.hide[1] && !onBack) => {     // what is in an area, as a stamp
    const cells = []; for (let j = 0; j < a.h; j++) for (let i = 0; i < a.w; i++) { const v = g.at(a.x + i, a.y + j); cells.push(lv.layer === 1 || v === empty || v < 0 ? -1 : v); }
    return {kind: "stamp", w: a.w, h: a.h, cells, things: things ? l.things.filter(t => t.x >= a.x && t.y >= a.y && t.x < a.x + a.w && t.y < a.y + a.h).map(t => ({...t, x: t.x - a.x, y: t.y - a.y})) : []};
  };
  const clear = a => {
    if (lv.layer !== 1) for (let j = 0; j < a.h; j++) for (let i = 0; i < a.w; i++) g.set(a.x + i, a.y + j, bare(empty, a.x + i));
    if (!onBack && !lv.hide[1]) l.things = l.things.filter(t => !(t.x >= a.x && t.y >= a.y && t.x < a.x + a.w && t.y < a.y + a.h));
    if (lv.layer !== 1) edgeArea(g, a.x, a.y, a.x + a.w - 1, a.y + a.h - 1);
  };
  const wholeAt = c => {                                     // the whole tree, flower or own piece that a tile is a part of: {x, y, w, h, s}
    const v = g.at(...c), t = P.tiles[v]; if (v < 1 || !t || v === empty || !LIB) return null;
    const bare = q => q && (q.theme || "") + "/" + (q.role || "").replace(/~+$/, ""), same = (a, b) => a === b || !!P.tiles[a]?.role && bare(P.tiles[a]) === bare(P.tiles[b]);
    const list = [...(t.theme && !family(t) ? Object.keys(pieces(t.theme)).map(n => pieceStamp(t.theme, n)) : []), ...(P.stamps || []).map(s => ({kind: "stamp", things: [], ...s}))].filter(s => s && s.w * s.h > 1);
    list.sort((a, b) => b.cells.filter(q => q >= 0).length - a.cells.filter(q => q >= 0).length);
    let best = null;                                          // a part may be hidden behind something that stands in front of it
    for (const s of list) for (let k = 0; k < s.cells.length; k++) if (s.cells[k] > 0 && same(s.cells[k], v)) {
      const x = c[0] - k % s.w, y = c[1] - (k / s.w | 0); let hit = 0, all = 0;
      if (x < 0 || y < 0 || x + s.w > W || y + s.h > H) continue;
      s.cells.forEach((q, i) => { if (q > 0) { all++; hit += same(q, g.at(x + i % s.w, y + (i / s.w | 0))); } });
      if (hit === all) return {x, y, w: s.w, h: s.h, s};
      if (hit > 1 && hit / all > Math.max(.5, best?.part || 0)) best = {x, y, w: s.w, h: s.h, s, part: hit / all};
    }
    if (best) return best;
    if (family(t)) return null;
    const part = (x, y) => { const n = g.in(x, y) ? g.at(x, y) : 0, q = P.tiles[n]; return n > 0 && n !== empty && q && !family(q) && q.theme === t.theme; };
    const seen = new Set([c + ""]), todo = [c]; let [a, b] = c, [d, e] = c;      // otherwise all that hangs together
    while (todo.length) {
      const [x, y] = todo.pop(); a = Math.min(a, x); d = Math.max(d, x); b = Math.min(b, y); e = Math.max(e, y);
      if (d - a > 24 || e - b > 24) return null;
      for (const q of [[x + 1, y], [x - 1, y], [x, y + 1], [x, y - 1]]) if (!seen.has(q + "") && part(...q)) { seen.add(q + ""); todo.push(q); }
    }
    return {x: a, y: b, w: d - a + 1, h: e - b + 1};
  };
  const pickAt = (c, px, py) => {
    const i = !onBack && !lv.hide[1] ? thingAt(px, py) : -1;
    if (i >= 0) return setBrush({kind: "thing", o: l.things[i].o});
    const v = g.at(...c), t = P.tiles[v]; if (v < 1) return toast("There is nothing here to pick.");
    const whole = wholeAt(c);
    if (whole && !whole.s && whole.w * whole.h > 1) { const s = lift(whole, false); lv.layer = onBack ? 2 : 0; return setBrush({...s, kind: "stamp"}); }
    if (whole?.s) { lv.layer = onBack ? 2 : 0; return setBrush(whole.s); }
    lv.layer = onBack ? 2 : 0; const f = family(t); setBrush(f && f !== "f" ? {kind: "terrain", theme: t.theme, fam: hasLines(t.theme) ? "l" : f} : {kind: "tile", tiles: [v]});
  };
  const placeThing = (c, quiet) => {
    if (l.things.length >= 99) return toast("A level can have 99 objects.");
    if (lv.brush.kind !== "thing") return toast("Pick an object in the list on the left first.");
    const o = P.objects[lv.brush.o]; if (!o || !g.in(...c)) return;
    if (o.kind === "player") l.things = l.things.filter(t => P.objects[t.o]?.kind !== "player");
    const t = {o: lv.brush.o, x: c[0], y: c[1]}; if (o.kind === "sign") t.text = "Hello!"; if (o.kind === "shop") t.text = "Welcome!"; if (o.kind === "enter") t.to = nextWay(l);
    l.things.push(t); lv.thing = ["sign", "shop", "enter"].includes(o.kind) || o.kind === "goal" && o.secret ? l.things.length - 1 : -1; if (!quiet) changed(true);
  };

  /* -- the pointer -- */
  const at = e => { const r = canvas.getBoundingClientRect(), px = (e.clientX - r.left + scroller.scrollLeft) / lv.zoom, py = (e.clientY - r.top + scroller.scrollTop) / lv.zoom, c = [Math.floor(px / 16), Math.floor(py / 16)]; return {px, py, c, t: onBack || lv.hide[1] ? -1 : thingAt(px, py)}; };
  const line = (a, b, f) => { const n = Math.max(Math.abs(a[0] - b[0]), Math.abs(a[1] - b[1])); for (let i = n ? 1 : 0; i <= n; i++) f(Math.round(a[0] + (b[0] - a[0]) * (n ? i / n : 0)), Math.round(a[1] + (b[1] - a[1]) * (n ? i / n : 0))); };
  const wipeThings = c => { const n = l.things.length; l.things = l.things.filter(t => !(t.x === c[0] && t.y === c[1]) || easy.on && isHero(t)); return n !== l.things.length; };
  canvas.addEventListener("contextmenu", e => e.preventDefault());
  const rub = c => { wipeThings(c); if (!act.thing) { paintCell(...c, true); fit(...c, ...c, act.before, true); } };
  canvas.addEventListener("pointerdown", e => {
    canvas.focus({preventScroll: true}); canvas.setPointerCapture(e.pointerId);
    const m = at(e), right = e.button === 2, erase = right || lv.tool === "Erase";
    if (e.button === 1 || space) { act = {kind: "pan", x: e.clientX, y: e.clientY, l: scroller.scrollLeft, t: scroller.scrollTop}; e.preventDefault(); return; }
    if (!right && !(easy.on && easy.from)) { const got = hands.down(m, lv.zoom, lv.tool === "Select" && !easy.on); if (got === true) return later(); if (got) { render(); if (easy.on || lv.tool === "Select") return; } }
    if (easy.on) {
      if (easy.from && !right) return playFrom(m.c);
      if (erase) {
        if (m.t >= 0 && isHero(l.things[m.t])) return toast("The hero can be moved but not taken away. Pick another hero to change it.");
        act = {kind: "rub", last: m.c, thing: m.t >= 0, before: map.slice()};
        if (m.t >= 0) { l.things.splice(m.t, 1); lv.thing = -1; } else rub(m.c);
        return later();
      }
      if (m.t >= 0) { act = {kind: "thing", i: m.t, from: m.c, x: l.things[m.t].x, y: l.things[m.t].y}; return later(); }
      if (lv.thing >= 0) { lv.thing = -1; return render(); }
      if (lv.brush.kind === "thing") {
        if (!ROWS.includes(P.objects[lv.brush.o]?.kind)) return placeThing(m.c);
        placeThing(m.c, true); act = {kind: "row", last: m.c}; return later();
      }
      lv.layer = 0;
    }
    if (lv.layer === 2 && !onBack) return toast("Pick a background on the left, or make one of tiles.");
    if (lv.hide[lv.layer]) return toast("This layer is hidden. Click its eye to show it.");
    if (e.altKey && !right && !e.ctrlKey && !(lv.brush.block && lv.tool === "Draw" && lv.layer !== 1) || lv.tool === "Pick" && !right) return pickAt(m.c, m.px, m.py);
    if (lv.tool === "Select" && !right) {
      const a = lv.area;
      if (a && m.c[0] >= a.x && m.c[1] >= a.y && m.c[0] < a.x + a.w && m.c[1] < a.y + a.h) {
        const s = lift(a), copy = e.ctrlKey && e.altKey; act = {kind: "move", from: m.c, s, a, copy};
        ghost = {...s, x: a.x, y: a.y};
      } else { lv.area = null; act = {kind: "area", from: m.c, to: m.c}; }
      return later();
    }
    if (lv.layer === 1) {
      if (erase) { if (m.t >= 0) { l.things.splice(m.t, 1); lv.thing = -1; changed(true); } else act = {kind: "wipe", last: m.c}; return; }
      if (m.t >= 0) { act = {kind: "thing", i: m.t, from: m.c, x: l.things[m.t].x, y: l.things[m.t].y}; return later(); }
      if (lv.thing >= 0) { lv.thing = -1; return render(); }
      return placeThing(m.c);
    }
    if (e.shiftKey || lv.tool === "Fill" && !right) return flood(...m.c, right);
    if (lv.tool === "Box") { act = {kind: "box", from: m.c, to: m.c, erase: right}; return later(); }
    const s = brushStamp();
    if (s?.block && !erase) { act = null; if (!onBack && putBlock(l, s, ...stampPos(s, ...m.c))) changed(true); return; }
    if (s && !erase) { stampDown(s, ...m.c); act = {kind: "stamps", last: m.c}; return later(); }
    act = {kind: "paint", erase, last: m.c, before: map.slice()};
    paintCell(...m.c, erase); fit(...m.c, ...m.c, act.before, erase); later();
  });
  canvas.addEventListener("pointermove", e => {
    const m = at(e); hover = m; alt = e.altKey;
    if (!space) canvas.style.cursor = hands.cursor(m, lv.zoom);
    if (hands.move(m, lv.zoom)) return later();
    where.textContent = g.in(...m.c) ? `${m.c[0]}, ${m.c[1]}  ${P.tiles[g.at(...m.c)]?.name || ""}${m.t >= 0 ? "  ·  " + (P.objects[l.things[m.t].o]?.name || "") : ""}` : "";
    if (act?.kind === "pan") { scroller.scrollLeft = act.l - e.clientX + act.x; scroller.scrollTop = act.t - e.clientY + act.y; }
    else if (act?.kind === "paint") { if (m.c + "" !== act.last + "") { const a = act.last; line(a, m.c, (i, j) => { paintCell(i, j, act.erase); fit(i, j, i, j, act.before, act.erase); }); act.last = m.c; } }
    else if (act?.kind === "stamps") { const s = brushStamp(); if (Math.abs(m.c[0] - act.last[0]) >= s.w || Math.abs(m.c[1] - act.last[1]) >= s.h) { stampDown(s, ...m.c); act.last = m.c; } }
    else if (act?.kind === "box" || act?.kind === "area") act.to = m.c;
    else if (act?.kind === "thing") { act.x = clamp(l.things[act.i].x + m.c[0] - act.from[0], 0, W - 1); act.y = clamp(l.things[act.i].y + m.c[1] - act.from[1], 0, H - 1); }
    else if (act?.kind === "wipe") { if (wipeThings(m.c)) act.hit = true; }
    else if (act?.kind === "rub" || act?.kind === "row") { if (m.c + "" !== act.last + "") { line(act.last, m.c, (i, j) => act.kind === "rub" ? rub([i, j]) : l.things.some(t => t.x === i && t.y === j) || placeThing([i, j], true)); act.last = m.c; } }
    else if (act?.kind === "move") { ghost.x = act.a.x + m.c[0] - act.from[0]; ghost.y = act.a.y + m.c[1] - act.from[1]; }
    later();
  });
  const up = () => {
    if (hands.up()) return;
    const a = act; act = null;
    if (!a) return;
    if (["rub", "row"].includes(a.kind)) return changed(true);
    if (["paint", "stamps"].includes(a.kind) || a.kind === "wipe" && a.hit) changed();
    else if (a.kind === "box") { const [i, j, w, hh] = rect(a.from, a.to), before = map.slice(); if (lv.brush.kind === "terrain" && !a.erase && !onBack && w * hh > 1) { layBox(l, lv.brush, i, j, w, hh); return changed(); } for (let v = j; v < j + hh; v++) for (let u = i; u < i + w; u++) { if (brushStamp() && !a.erase) { const s = brushStamp(), c = s.cells[(v - j) % s.h * s.w + (u - i) % s.w]; if (c >= 0) g.set(u, v, c); } else paintCell(u, v, a.erase); } fit(i, j, i + w - 1, j + hh - 1, before, a.erase); changed(); }
    else if (a.kind === "area") { const whole = a.from + "" === a.to + "" && wholeAt(a.from); let [i, j, w, hh] = whole ? [whole.x, whole.y, whole.w, whole.h] : rect(a.from, a.to); const r = Math.min(W, i + w), b = Math.min(H, j + hh); i = Math.max(0, i); j = Math.max(0, j); lv.area = r > i && b > j ? {x: i, y: j, w: r - i, h: b - j} : null; render(); }
    else if (a.kind === "move") {
      const q = ghost; ghost = null;
      if (q.x !== a.a.x || q.y !== a.a.y) {
        if (!a.copy) clear(a.a); stampAt(g, {...a.s, theme: null}, q.x, q.y); addThings(a.s.things, q.x, q.y); edgeArea(g, q.x, q.y, q.x + q.w - 1, q.y + q.h - 1);
        lv.area = {...a.a, x: q.x, y: q.y}; changed();
      }
    } else if (a.kind === "thing") { const t = l.things[a.i], moved = t.x !== a.x || t.y !== a.y; t.x = a.x; t.y = a.y; lv.thing = easy.on && moved ? -1 : a.i; if (moved) changed(true); else render(); }
    later();
  };
  canvas.addEventListener("pointerup", up); canvas.addEventListener("pointercancel", () => { hands.cancel(); up(); });
  canvas.addEventListener("pointerleave", () => { if (!act) { hover = null; later(); } });
  const zoomTo = (z, e) => {
    const r = canvas.getBoundingClientRect(), mx = e ? e.clientX - r.left : scroller.clientWidth / 2, my = e ? e.clientY - r.top : scroller.clientHeight / 2, px = (scroller.scrollLeft + mx) / lv.zoom, py = (scroller.scrollTop + my) / lv.zoom;
    lv.zoom = z; sizer.style.cssText = `width:${W * 16 * z}px;height:${H * 16 * z}px`; scroller.scrollLeft = px * z - mx; scroller.scrollTop = py * z - my; zoomText.textContent = Math.round(z * 100) + "%"; later();
  };
  const zoomBy = (d, e) => zoomTo(ZOOMS[clamp(ZOOMS.indexOf(lv.zoom) + d, 0, ZOOMS.length - 1)] || 2, e);
  scroller.addEventListener("wheel", e => { if (e.ctrlKey) { e.preventDefault(); zoomBy(e.deltaY < 0 ? 1 : -1, e); } else if (!e.shiftKey && !e.deltaX && scroller.scrollHeight <= scroller.clientHeight + 2) { e.preventDefault(); scroller.scrollLeft += e.deltaY; } }, {passive: false});
  scroller.addEventListener("scroll", later);

  look = {
    l, lift, clear, changed, zoomBy, later, hover: () => hover,
    space: on => { if (space !== on) { space = on; canvas.style.cursor = on ? "grab" : ""; later(); } },
    center: () => { const t = heroThing || {x: 0, y: 0}, S = 16 * lv.zoom; scroller.scrollLeft = t.x * S - scroller.clientWidth / 2; scroller.scrollTop = t.y * S - scroller.clientHeight / 2; },
    all: () => { lv.area = {x: 0, y: 0, w: W, h: H}; lv.tool = "Select"; render(); }, onBack,
    move: (dx, dy) => {
      const t = l.things[lv.thing], a = lv.area;
      if (shapeNow(l)) { nudgeShape(l, "move", dx, dy); return true; }
      if (t && !a) { if (!g.in(t.x + dx, t.y + dy)) return true; t.x += dx; t.y += dy; changed(true); return true; }
      if (!a) return false;
      if (a.x + dx < 0 || a.y + dy < 0 || a.x + dx + a.w > W || a.y + dy + a.h > H) return true;
      const x = a.x + dx, y = a.y + dy, now = () => JSON.stringify([lv.layer, lv.area, map, l.things]);
      let n = lv.nudge;                                          // step after step: what it only passed over comes back
      if (n?.l === l && n.now === now()) { n.map.forEach((v, i) => map[i] = v); l.things = clone(n.things); }
      else { const s = lift(a); clear(a); n = lv.nudge = {l, s, map: map.slice(), things: clone(l.things)}; }
      stampAt(g, {...n.s, theme: null}, x, y); addThings(n.s.things, x, y); lv.area = {...a, x, y}; n.now = now(); changed(true); return true;
    },
  };
  views.push(() => {
    if (lv.go === "start") { lv.go = heroThing ? [heroThing.x + (l.mode === "platformer" ? 6 : 0), heroThing.y - (l.mode === "platformer" ? 3 : 0)] : [0, 0]; }
    if (lv.go) { const S = 16 * lv.zoom; lv.x = lv.go[0] * S - scroller.clientWidth / 2; lv.y = lv.go[1] * S - scroller.clientHeight / 2; lv.go = null; }
    scroller.scrollLeft = lv.x; scroller.scrollTop = lv.y; draw(); new ResizeObserver(later).observe(scroller);
  });

  /* -- the bar above -- */
  const zoomText = h("span", {class: "dim", style: "min-width:42px;text-align:center"}, Math.round(lv.zoom * 100) + "%");
  const flag = (k, t, help) => btn(t, () => { lv[k] = !lv[k]; render(); }, {class: "small" + (lv[k] ? " on" : ""), help, "aria-pressed": lv[k]});
  const bar = h("div", {class: "bar"}, TOOLS.map(([t, k]) => btn(t, () => { lv.tool = t; if (t !== "Select") lv.area = null; render(); }, {class: "small" + (lv.tool === t ? " on" : ""), title: k, "aria-pressed": lv.tool === t})),
    h("i", {class: "gap"}), flag("grid", "Grid", "Show the squares (H)"), flag("screen", "Screen", "Show how much the player sees at once"), l.mode === "platformer" ? flag("reach", "Jump", "Show how high and far the player jumps from the pointer (J)") : "", flag("xray", "X-ray", "Show what is hard, the slopes in degrees and what touches what (X-ray, Q)"),
    h("i", {class: "gap"}), btn("−", () => zoomBy(-1), {class: "small", title: "Zoom out (Page Down)"}), zoomText, btn("+", () => zoomBy(1), {class: "small", title: "Zoom in (Page Up)"}),
    h("span", {class: "grow"}), btn("All levels", () => { lv.world = true; render(); }, {class: "small", title: "W"}), btn("Find", findAnything, {class: "small", title: "Ctrl+F"}), btn("▶", () => playGame(sel.levels), {class: "small go", title: "Play this level", "aria-label": "Play this level"}));
  const legend = lv.xray ? h("div", {class: "legend"}, [["solid", "Hard"], ["oneway", "Only from above"], ["slope", "Slope"], ["loopl", "Loop, left"], ["loopr", "Loop, right"], ["boost", "Speed"], ["slow", "Water, slow"], ["ice", "Ice"], ["grass", "Tall grass"], ["hazard", "Hurts"], ["ladder", "Ladder"], ["goal", "Goal"], ["ledge", "Jump down only"], ["water", "Needs a raft"]].filter(([k]) => map.some(v => P.tiles[v]?.type === k)).map(([k, t]) => h("span", {}, h("i", {style: "background:" + XRAY[k]}), t)), h("span", {}, h("i", {style: "border:2px solid #7dffb0"}), "What can be touched")) : "";
  if (easy.on) return h("div", {class: "cols easy" + (easy.side ? " sided" : "")}, h("div", {class: "lev"}, easyShelf(l, themes), h("div", {class: "stage" + (easy.from ? " from" : "")}, scroller, where, lv.thing >= 0 ? easyPop(l, scroller) : shapeBar(l),
    h("div", {class: "zoom"}, btn("−", () => zoomBy(-1), {class: "small", title: "Zoom out (Page Down)"}), zoomText, btn("+", () => zoomBy(1), {class: "small", title: "Zoom in (Page Up)"}))), mini), easy.side ? levelRight(l, onBack, themes) : "");
  return h("div", {class: "cols" + (lv.wide ? " bare" : "")}, lv.wide ? "" : levelLeft(l, onBack, themes), h("div", {class: "lev"}, bar, h("div", {class: "stage"}, scroller, legend, where, onBack ? "" : shapeBar(l)), mini), lv.wide ? "" : levelRight(l, onBack, themes));
};

/* ---- left side: layers and brushes ---- */
const FAMILY = {g: "Ground", w: "Water", p: "Path", m: "Cliff", l: "Lines", floor: "Floor", grass: "Grass"};
function pathsOf(id) {
  const r = themeRoles(id), out = [];
  if (hasLines(id)) return ["floor", "l"];
  for (const f of ["g", "p", "w", "m"]) if (r[f + "15"] !== undefined) out.push(f);
  if (isTop(id)) for (const f of ["floor", "grass"]) if (r[f] !== undefined && !P.tiles[r[f]].name.includes("Empty")) out.push(f);
  return out;
}
function levelLeft(l, onBack, used) {
  const layer = (n, name, help) => h("div", {class: "layer" + (lv.layer === n ? " on" : "")}, btn(lv.hide[n] ? "○" : "◉", () => { lv.hide[n] = !lv.hide[n]; render(); }, {class: "eye", title: lv.hide[n] ? "Show" : "Hide", "aria-label": (lv.hide[n] ? "Show " : "Hide ") + name}), btn([h("b", {}, name), h("span", {class: "dim"}, String(n + 1))], () => { lv.layer = n; lv.area = null; lv.thing = -1; if (n === 1 && lv.brush.kind !== "thing" && P.objects.length) lv.brush = {kind: "thing", o: 0}; if (n !== 1 && lv.brush.kind === "thing") lv.brush = null; render(); }, {class: "name", help}));
  const out = [h("div", {class: "layers"}, layer(1, "Things", "Players, enemies, coins, signs"), layer(0, "Ground", "What you walk on and bump into"), layer(2, "Background", "The picture far away")), tick("Fade the other layers", lv, "alone", "Shift+A")];
  const on = b => JSON.stringify([b.kind, b.theme, b.fam, b.name, b.o]) === JSON.stringify([lv.brush.kind, lv.brush.theme, lv.brush.fam, lv.brush.name, lv.brush.o]);
  if (lv.layer === 1) {
    for (const [t, f] of GROUPS) {
      const list = P.objects.map((o, i) => [o, i]).filter(([o]) => f(o.kind)); if (!list.length) continue;
      out.push(h("h3", {}, t), h("div", {class: "list"}, list.map(([o, i]) => btn([thumb(spritePic(o.sprite), 28), h("span", {}, o.name)], () => setBrush({kind: "thing", o: i}), {class: "item" + (lv.brush.kind === "thing" && lv.brush.o === i ? " on" : "")}))));
    }
    out.push(btn("+ From the library", pickThing), btn("+ Make your own", () => { TAB = "Objects"; render(); }, {title: "Opens the Objects page"}));
    return h("div", {class: "side left", "data-keep": "left1"}, out);
  }
  if (lv.layer === 2 && !onBack) {
    const pic = P.pictures?.[l.picture];
    out.push(h("h3", {}, "Background"), pic ? h("div", {class: "backpic"}, copyCanvas(picture(pic.px, pic.w, pic.h, palOf(pic.pal)))) : h("p", {class: "dim"}, "Only the sky."), btn(pic ? "Change picture" : "Pick a picture", () => pickPicture(l), {class: "go"}),
      btn("Make one of tiles", () => { l.back = Array(512).fill(0); l.picture = -1; lv.brush = null; commit(); render(); }, {title: "Draw your own background, 32 × 16 tiles that repeat"}));
    if (pic) {
      out.push(h("h3", {}, "Depth"), btn("Paint the depth", () => paintDepth(l), {class: "go", help: "Paint which parts are far away, and see the picture move"}), h("p", {class: "note"}, "The picture is cut in strips. Slow strips look far away."));
      pic.strips = pic.strips || []; if (!pic.strips.length) pic.strips.push([208, 4, 0]);
      pic.strips.forEach((s, i) => out.push(h("div", {class: "strip"}, h("b", {}, i === pic.strips.length - 1 ? "Down to the bottom" : "Down to line " + s[0]), i < pic.strips.length - 1 ? range("Line", s, 0, i ? pic.strips[i - 1][0] + 1 : 1, 207, 1, "", render) : "", range("Speed", s, 1, -16, 32, 1, "Compared to the ground, which is 16. 0 stands still.", null, 4), range("Wind", s, 2, -32, 32, 1, "Moves by itself, like clouds.", null, 0),
        range("Speed at the bottom", {get 0() { return s[3] ?? s[1]; }, set 0(v) { s[3] = v; }}, 0, -16, 32, 1, "Different from Speed: water or a floor that seems to come towards you.", null, 4),
tick("Ripples like water", {get 0() { return !!s[4]; }, set 0(v) { s[3] = s[3] ?? s[1]; s[4] = v ? 1 : 0; }}, 0), pic.strips.length > 1 ? btn("Remove", () => { pic.strips.splice(i, 1); pic.strips[pic.strips.length - 1][0] = 208; commit(); render(); }, {class: "small danger"}) : "")));
      if (pic.strips.length < 16) out.push(btn("+ Add a strip", () => { const n = pic.strips.length, last = pic.strips[n - 1], from = n > 1 ? pic.strips[n - 2][0] : 0; pic.strips.splice(n - 1, 0, [Math.round((from + 208) / 2), ...last.slice(1)]); commit(); render(); }, {class: "small"}));
    }
    return h("div", {class: "side left", "data-keep": "left2"}, out);
  }
  if (onBack) out.push(btn("Use a picture instead", () => pickPicture(l), {class: "small"}));
  const here = [...new Set([...used, ...projectThemes()])], stampB = s => btn(drawn(s.cells, s.w, s.h, 56), () => setBrush(s), {class: "stamp" + (on(s) ? " on" : ""), title: s.name});
  if ((P.stamps || []).length) out.push(h("h3", {}, "My pieces"), h("div", {class: "stamps"}, P.stamps.map((s, i) => { const b = stampB(s); b.addEventListener("contextmenu", e => { e.preventDefault(); P.stamps.splice(i, 1); commit(); render(); }); b.title = (s.name || "") + " (right-click to remove)"; return b; })));
  out.push(...puzzleShelf(l));
  here.forEach((id, n) => {
    const r = themeRoles(id), all = pieces(id), done = new Set();
    if (!onBack && l.mode === "platformer" && "up1" in r && all.Loop) out.push(h("details", {open: lv.open?.["b/" + id] ?? n === 0, ontoggle: e => { (lv.open = lv.open || {})["b/" + id] = e.target.open; }}, h("summary", {}, "Blocks: " + themeName(id)), blockShelf(l, id)));
    const body = [pathsOf(id).length ? h("div", {class: "stamps"}, pathsOf(id).map(f => { const c = drawn(f.length === 1 ? [r[f + 6], r[f + 14], r[f + 12], r[f + 3], r[f + 11], r[f + 9]] : [r[f]], f.length === 1 ? 3 : 1, f.length === 1 ? 2 : 1, 52), b = {kind: "terrain", theme: id, fam: f}; return btn([c, h("small", {}, FAMILY[f] || f)], () => setBrush(b), {class: "stamp" + (on(b) ? " on" : ""), help: "Paint freely. The edges fix themselves."}); })) : ""];
    const st = Object.keys(all).map(k => pieceStamp(id, k)).filter(Boolean);
    const shelf = st.map(s => s.name === "Loop" ? -1 : SHELVES.findIndex(q => q[1].test(s.name)));
    SHELVES.forEach(([title], k) => { const some = st.filter((s, i) => shelf[i] === k); if (some.length) body.push(st.length > 12 ? h("h4", {}, title) : "", h("div", {class: "stamps"}, some.map(stampB))); });
    st.forEach(s => s.cells.forEach(v => done.add(v)));
    const single = P.tiles.map((t, i) => i).filter(i => P.tiles[i].theme === id && !family(P.tiles[i]) && !done.has(i) && !/[u~]$/.test(P.tiles[i].role || "") && !/^(up\d|dn\d|su|sd)$/.test(P.tiles[i].role || ""));
    body.push(tileButtons(single));
    if (isMade(id)) body.push(btn("Change this texture …", () => makeTexture(id, to => remake(id, to)), {class: "small", help: "New pattern, edge or colours, everywhere it is used in the game"}));
    out.push(h("details", {open: lv.open?.[id] ?? (n === 0 || lv.brush.theme === id), ontoggle: e => { (lv.open = lv.open || {})[id] = e.target.open; }}, h("summary", {}, themeName(id)), body));
  });
  const own = P.tiles.map((t, i) => i).filter(i => i && !P.tiles[i].theme && !P.tiles[i].bit);
  if (own.length) out.push(h("details", {open: lv.open?.own ?? !here.length, ontoggle: e => { (lv.open = lv.open || {}).own = e.target.open; }}, h("summary", {}, "Own tiles"), tileButtons(own)));
  if (here.some(k => !isTop(k))) out.push(tick("Let grass grow", lv, "grass", "New flat ground gets some grass by itself.", () => {}));
  out.push(btn("+ Textures and looks", () => pickTheme("Add a look", ["topdown", "race", "sport", "map"].includes(l.mode), async k => { if (await addPart("theme", k)) { commit(); setBrush({kind: "terrain", theme: k, fam: pathsOf(k)[0]}); } })), btn("+ Draw a tile", () => { TAB = "Tiles"; render(); }));
  return h("div", {class: "side left", "data-keep": "left0"}, out);
}
function tileButtons(list) {
  return h("div", {class: "tiles"}, list.map(i => btn(thumb(tilePic(i), 32), e => { const b = lv.brush; if (e.ctrlKey && b.kind === "tile") { const t = b.tiles.includes(i) && b.tiles.length > 1 ? b.tiles.filter(v => v !== i) : [...new Set([...b.tiles, i])]; setBrush({kind: "tile", tiles: t}); } else setBrush({kind: "tile", tiles: [i]}); },
    {class: lv.brush.kind === "tile" && lv.brush.tiles.includes(i) ? "on" : "", title: P.tiles[i].name + " (Ctrl+click several to mix them)", "aria-label": P.tiles[i].name})));
}

function nextWay(l) {                                          // the first level nothing leads to yet
  const used = new Set(l.things.map(t => t.to)), i = P.levels.findIndex((q, n) => q !== l && q.mode !== "map" && !used.has(n));
  return i;
}
/* ---- right side: what is selected, and the level ---- */
function levelRight(l, onBack, used) {
  const out = [], t = l.things[lv.thing], a = lv.area;
  if (t && lv.layer === 1) {
    const o = P.objects[t.o] || {};
    out.push(h("h3", {}, o.name), h("p", {class: "note"}, KINDS[o.kind]?.[1]), ["sign", "shop"].includes(o.kind) ? area(o.kind === "shop" ? "What the shopkeeper says" : "What it says", t, "text", "", 4) : "", o.kind === "enter" || o.kind === "goal" && o.secret ? field("Leads to", options(t, "to", [[-1, "Pick a level"], ...P.levels.map((q, n) => [n, `${n + 1}. ${q.name}`]).filter(([n]) => n !== sel.levels)])) : "", tick("Hidden until a rule makes it appear", t, "hidden", "", () => look?.later()), l.light === "clock" && o.kind !== "player" ? choose("Is there", t, "when", [["", "Day and night"], ["day", "Only by day"], ["night", "Only at night"]]) : "",
      h("div", {class: "row"}, btn("Change this kind", () => { sel.objects = t.o; TAB = "Objects"; render(); }, {class: "small"}), o.kind === "player" ? "" : btn("Make a row …", () => rowOf(l, t), {class: "small", help: "Several of the same kind, evenly spaced"}), btn("Remove", () => { l.things.splice(lv.thing, 1); lv.thing = -1; commit(); render(); }, {class: "small danger"})), h("hr"));
  }
  if (a) out.push(h("h3", {}, `Selected: ${a.w} × ${a.h}`), h("div", {class: "row"}, btn("Copy", () => areaKey("c"), {class: "small", title: "Ctrl+C"}), btn("Cut", () => areaKey("x"), {class: "small", title: "Ctrl+X"}), btn("Copy and place", () => areaKey("d"), {class: "small", title: "Ctrl+D"}), btn("Clear", () => areaKey("delete"), {class: "small danger", title: "Delete"})),
    btn("Save as my own piece", () => { const s = look.lift(a, false); if (!s.cells.some(v => v >= 0)) return toast("There are no tiles in the area."); s.name = "Piece " + ((P.stamps = P.stamps || []).length + 1); P.stamps.push(s); lv.layer = look.onBack ? 2 : 0; commit(); setBrush(s); }, {class: "small"}), h("p", {class: "note"}, "Drag it or use the arrow keys to move it. Ctrl+Alt+drag makes a copy."),
    onBack ? "" : h("div", {class: "row"}, btn(`+ ${a.w} columns`, () => moreRoom(l, false, a.x, a.w), {class: "small", help: "Makes room to the left of the area. Everything after it moves along."}), btn(`− ${a.w} columns`, () => moreRoom(l, false, a.x, -a.w), {class: "small danger", help: "Takes these columns out of the level, from top to bottom, and closes the gap."}),
      btn(`+ ${a.h} rows`, () => moreRoom(l, true, a.y, a.h), {class: "small", help: "Makes room above the area. Everything below moves down."}), btn(`− ${a.h} rows`, () => moreRoom(l, true, a.y, -a.h), {class: "small danger", help: "Takes these rows out of the level and closes the gap."})),
    onBack ? "" : h("div", {class: "row"}, btn("Texture …", () => areaTexture(l, a), {class: "small", help: "Give the ground in the area another texture. Hills, edges and undersides keep their shape."}), btn("Replace …", () => replaceKind(l), {class: "small", help: "Swap one tile or object for another in the area"})), h("hr"));
  const weak = l.mode === "platformer" ? loopNotes(l) : [];
  weak.slice(0, 2).forEach(q => out.push(h("div", {class: "warn"}, h("p", {}, q.text), h("div", {class: "row"}, btn("Show", () => { lv.go = [q.x + 4, q.fy - 4]; render(); }, {class: "small"}), q.theme && themeRoles(q.theme).boost !== undefined && q.x > 4 ? btn("Add a speed pad", () => { const g = grid(l.map, l.w, l.h); for (const i of [q.x - 4, q.x - 3]) g.set(i, q.fy, themeRoles(q.theme).boost); lv.weak = null; commit(); render(); }, {class: "small go"}) : ""))));
  const pick = h("select", {"aria-label": "Level", onchange: e => openLevel(+e.target.value)}, P.levels.map((q, i) => h("option", {value: i, selected: i === sel.levels}, levelTitle(q, i))));
  out.push(h("h3", {}, "Level"), pick, h("div", {class: "row"}, btn("+ New", newLevel, {class: "small go"}), btn("Copy", () => addItem("levels", {...clone(l), name: copyName(l.name)}), {class: "small"}), btn("↑", () => moveItem("levels", sel.levels, -1), {class: "small", title: "Earlier", "aria-label": "Earlier"}), btn("↓", () => moveItem("levels", sel.levels, 1), {class: "small", title: "Later", "aria-label": "Later"}),
      P.levels.length > 1 ? btn("Delete", () => { removeItem("levels", sel.levels); lv.weak = null; }, {class: "small danger"}) : ""),
    text("Name", l, "name", "", null, 38), choose("Kind", l, "mode", MODES), h("p", {class: "note"}, modeHelp[l.mode]), field("Size", btn(`${l.w} × ${l.h} tiles`, () => resizeLevel(l))), a || onBack ? "" : btn("Replace …", () => replaceKind(l), {class: "small", help: "Swap one tile or object for another in the whole level"}));
  const top = used.length && isTop(used[0]);
  if (used.length) out.push(field("Look", btn(themeName(used[0]) + " …", () => { const q = {pic: true}; pickTheme("Change the look of the level", top, k => { if (k !== used[0]) changeLook(sel.levels, used[0], k, q.pic); }, top ? "" : h("label", {class: "row"}, h("input", {type: "checkbox", checked: true, onchange: e => q.pic = e.target.checked}), "Change the background too")); }), "Gives the whole level another look and keeps its shape."));
  out.push(colorField("Sky", l, "sky", "", () => look?.later()), choose("Music", l, "music", names("songs", "No music")), choose("Weather", l, "weather", [["none", "Clear"], ["rain", "Rain"], ["storm", "Rain and lightning"], ["snow", "Snow"], ["leaves", "Falling leaves"]]));
  if (!["race", "sport", "map"].includes(l.mode)) out.push(choose("Light", l, "light", [["", "Always day"], ["clock", "Day and night take turns"], ["evening", "Always evening"], ["night", "Always night"]], l.light === "clock" ? "Click a thing in the level to have it there only by day or only at night. A rule can change the time. How long a day lasts is set on the Game page, under Exact numbers." : "", render));
  if (!["race", "sport", "map"].includes(l.mode) && !(l.mode === "brawl" && l.duel)) out.push(choose("Status bar", l, "hud", [["", "Automatic, suits the game"], ["clear", "No black bar"], ...(P.huds || []).length ? [["own", "My own design"]] : [], ["jump", "Platform: lives, hearts, score"], ["speed", "Speed: coins, time, score"], ["adventure", "Adventure: hearts, keys, place"], ["arcade", "Arcade: score, high score, power"], ["fight", "Fight: you against the enemy"], ["puzzle", "Puzzle: solved, pushes, time"]]));
  out.push(...puzzlePanel(l), ...ownAim(l) || l.mode === "puzzle" ? [] : goalPanel(l), ...twistPanel(l));
  if (l.mode === "brawl") out.push(tick("Duel, one against one", l, "duel", "Two fighters and the best of three rounds. Place the player and one enemy. Player 2 can join with Start and play the enemy."));
  if (l.mode === "race") out.push(l.bonus && l.camera === "3d" ? range("Coins to collect", l, "need", 1, 99, 1, "Enough coins give an extra life. The game goes on either way.", null, 30)
      : range("Worst winning place", l, "need", 1, 8, 1, "1 = must win the race. 3 = the best three go on.", null, 3),
    l.camera === "3d" ? tick("Bonus round", l, "bonus", "No rivals: collect coins and dodge spikes. Moves by itself, and nobody loses a life.") : "",
    choose("Seen from", l, "camera", [["follow", "Above"], ["3d", "Behind the car, 3D road"]], "The 3D road follows the bends you draw on the map. The rest of the level stays the same.", () => l.camera === "3d" ? from3d(l) : render()),
    ...(l.camera === "3d" ? [choose("Landscape", l, "road", [["grass", "Fields"], ["desert", "Desert"], ["snow", "Snow"], ["night", "Night"], ["city", "City"], ["beach", "Beach"], ["lava", "Lava"]]), choose("Hills", l, "hills", [["none", "Flat"], ["small", "Small hills"], ["big", "Big hills"]])] : []));
  out.push(...wildPanel(l));
  if (l.mode === "sport") out.push(range("Goals to win", l, "need", 1, 15, 1, "", null, 3), range("Time", l, "time", 0, 600, 10, "Seconds. 0 = no time limit.", null, 0));
  if (["shooter", "shootup"].includes(l.mode)) out.push(range("Scroll speed", l, "scroll", 0, 4, .25, "How fast the screen moves.", null, 1)); else if (!["race", "sport", "puzzle"].includes(l.mode)) out.push(choose("Camera", l, "camera", [["follow", "Follows the player"], ["screens", "One screen at a time"]]));
  if (l.back || !P.pictures?.[l.picture]) out.push(choose("Background moves", l, "parallax", [["fixed", "Not at all"], ["slow", "Slowly"], ["medium", "Half speed"], ["full", "With the level"]]));
  out.push(h("details", {class: "keys"}, h("summary", {}, "Keys"), h("p", {class: "note"}, "Right button erases. Shift+click fills an area, Alt+click picks what is there. M mirrors a piece. 1, 2, 3 change layer. Space or the middle button moves the view, Home goes to the player. Tab hides the sides. Page Up and Page Down zoom. W shows all levels. Ctrl+F finds. The arrow keys move what is selected.")));
  return h("div", {class: "side right", "data-keep": "right"}, out);
}

/* ---- keys ---- */
function areaKey(k) {
  const a = lv.area; if (!a || !look) return false;
  if (k === "delete" || k === "backspace") { look.clear(a); look.changed(true); return true; }
  const s = look.lift(a); s.name = "Copy";
  if (k === "x") look.clear(a);
  if (!s.cells.some(v => v >= 0) && !s.things.length) { toast("There is nothing in the area."); return true; }
  lv.clip = s;
  if (k === "x") look.changed(true); else if (k === "c") toast("Copied. Ctrl+V places it.");
  if (k === "d") paste();
  return true;
}
function paste() { if (!lv.clip) return toast("Select and copy something first."); if (lv.layer === 1) lv.layer = 0; setBrush(lv.clip); }
keyHandlers.Levels = (e, k) => {
  const yes = () => { e.preventDefault(); return true; };
  if (easy.on && !easyKeys(e, k)) return;
  if (k === "w" && !e.ctrlKey) { lv.world = !lv.world; render(); return yes(); }
  if (e.ctrlKey && k === "f") { findAnything(); return yes(); }
  if (!look) return;
  if (e.ctrlKey) {
    if (k === "v") { paste(); return yes(); }
    if (k === "a") { look.all(); return yes(); }
    if ("cxd".includes(k) && lv.area) { areaKey(k); return yes(); }
    return;
  }
  const tool = TOOLS.find(t => t[1].toLowerCase() === k);
  if (tool) { lv.tool = tool[0]; if (k !== "s") lv.area = null; render(); }
  else if (k === "a" && e.shiftKey) { lv.alone = !lv.alone; render(); }
  else if (k >= "1" && k <= "3" && k.length === 1) document.querySelectorAll(".layer .name")[[1, 0, 2][k - 1]]?.click();
  else if (k === "h") { lv.grid = !lv.grid; render(); }
  else if (k === "q") { lv.xray = !lv.xray; render(); }
  else if (k === "j") { lv.reach = !lv.reach; render(); }
  else if (k === "m" && shapeNow(look.l)) mirrorPlaced(look.l, shapeNow(look.l));
  else if (k === "m" && lv.brush.kind === "stamp") { lv.brush = lv.brush.block ? flipBlock(lv.brush) : flipStamp(lv.brush); render(); }
  else if (k === "tab") { lv.wide = !lv.wide; render(); }
  else if (k === "pageup") look.zoomBy(1); else if (k === "pagedown") look.zoomBy(-1); else if (k === "home") look.center();
  else if (k.startsWith("arrow")) { const d = {arrowleft: [-1, 0], arrowright: [1, 0], arrowup: [0, -1], arrowdown: [0, 1]}[k]; if (!d || !look.move(...d)) return; }
  else if (k === " ") look.space(true);
  else if (k === "escape") { lv.area = null; lv.thing = lv.shape = -1; render(); }
  else if (k === "delete" || k === "backspace") { if (lv.area) areaKey(k); else if (shapeNow(look.l)) dropPlaced(look.l, shapeNow(look.l)); else if (lv.thing >= 0) { look.l.things.splice(lv.thing, 1); lv.thing = -1; look.changed(true); } }
  else return;
  return yes();
};
addEventListener("keyup", e => { if (e.key === " ") look?.space(false); });
addEventListener("blur", () => look?.space(false));
