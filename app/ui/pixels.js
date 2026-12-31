"use strict";
/* Colours, the pixel editor, and the Tiles and Sprites tabs. */
const LV = [0, 36, 73, 109, 146, 182, 219, 255], hex2 = v => v.toString(16).padStart(2, "0");
const rgb = c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16) || 0);
const snap = v => LV.reduce((a, b) => Math.abs(b - v) < Math.abs(a - v) ? b : a);
const gen = (r, g, b) => "#" + [r, g, b].map(v => hex2(snap(v))).join("");
const palOf = v => P.palettes[v] ? v : 0;                 // tiles and sprites name their palette by number
const PALETTES = 250;

const cache = new Map();
/* A small canvas with one picture. px is one hex digit per pixel. */
function picture(px, w, hh, pal) {
  const row = P.palettes[pal] || P.palettes[0], key = w + "|" + row.join("") + px;
  let c = cache.get(key);
  if (c) return c;
  if (cache.size > 8000) cache.clear();
  c = h("canvas", {width: w, height: hh});
  const x = c.getContext("2d"), d = x.createImageData(w, hh), cols = row.map(rgb);
  for (let i = 0; i < w * hh; i++) {
    const v = parseInt(px[i] || "0", 16);
    if (v) { d.data.set(cols[v], i * 4); d.data[i * 4 + 3] = 255; }
  }
  x.putImageData(d, 0, 0);
  cache.set(key, c);
  return c;
}
const tilePic = i => picture(P.tiles[i]?.px || "", 16, 16, palOf(P.tiles[i]?.pal));
/* Ground with a pattern bigger than a tile. mask says which pixels show the pattern (1) or the dark wall behind (2),
   drop is what hangs down from the tile above. The game is built the same way: dress.py. */
const SPAN = 128, darkAt = (wall, x, y) => "1237".includes(wall[(y * 2 & 127) * SPAN + (x * 2 & 127)]) ? "1" : wall[SPAN * SPAN] || "e";   // the digit after the wall is the colour of the dark
function dress(t, above, wall, x, y) {
  if (!t.mask || !wall) return t.px;
  const drop = above && above.wall === t.wall ? above.drop : null, ax = (x & 7) * 16, ay = (y & 7) * 16;
  let out = "";
  for (let i = 0; i < 256; i++) {
    const k = t.mask[i], a = i & 15, b = i >> 4;
    let c = t.px[i];
    if (k !== "0" && k !== "2" && drop && drop[i] !== "0") c = drop[i];
    else if (k === "1" && c === wall[b * SPAN + a]) c = wall[(ay + b) * SPAN + ax + a];
    else if (k === "2" && c === darkAt(wall, a, b)) c = darkAt(wall, ax + a, ay + b);
    out += c;
  }
  return out;
}
const worn = new Map();
/* The picture of tile v at a place in a level. up = the tile above it. */
function placedPic(v, up, x, y) {
  const t = P.tiles[v], wall = t?.mask && P.walls?.[t.wall];
  if (!wall) return tilePic(v);
  const a = P.tiles[up]?.drop ? P.tiles[up] : null, key = v + "|" + (a ? up : "") + "|" + (x & 7) + "|" + (y & 7);
  let k = worn.get(key);
  if (!k || k.px !== t.px || k.mask !== t.mask || k.drop !== a?.drop || k.wall !== wall) {
    if (worn.size > 8000) worn.clear();
    worn.set(key, k = {px: t.px, mask: t.mask, drop: a?.drop, wall, out: dress(t, a, wall, x, y)});
  }
  return picture(k.out, 16, 16, palOf(t.pal));
}
const firstFrame = s => (s.frames.find(f => f.tag === "Stand") || s.frames[0])?.px || "";
const spritePic = i => { const s = P.sprites[i]; return s ? picture(firstFrame(s), s.w, s.h, palOf(s.pal)) : picture("", 16, 16, 0); };
function thumb(pic, size) {
  const c = h("canvas", {width: size, height: size, class: "thumb"}), x = c.getContext("2d"), k = size / Math.max(pic.width, pic.height);
  x.imageSmoothingEnabled = false;
  x.drawImage(pic, (size - pic.width * k) / 2, size - pic.height * k, pic.width * k, pic.height * k);
  return c;
}

/* ---- colour picker: only the 512 colours the console has ---- */
function pickColor(now, done) {
  let c = gen(...rgb(now));
  const show = h("div", {style: "height:44px;border-radius:6px"}), grid = h("div", {class: "c512"}), sl = [0, 1, 2].map(i => h("input", {type: "range", min: 0, max: 7, "aria-label": ["Red", "Green", "Blue"][i], oninput: () => set(gen(...sl.map(s => LV[s.value])))}));
  const cells = {};
  for (let g = 0; g < 8; g++) for (let half = 0; half < 2; half++) for (let b = 0; b < 4; b++) for (let r = 0; r < 8; r++) {
    const v = gen(LV[r], LV[g], LV[half * 4 + b]);
    grid.append(cells[v] = btn("", () => set(v), {style: "background:" + v, title: v}));
  }
  const set = v => { cells[c]?.classList.remove("on"); c = v; cells[c].classList.add("on"); show.style.background = c; rgb(c).forEach((x, i) => sl[i].value = LV.indexOf(x)); };
  set(c);
  dialog("Pick a colour", h("div", {}, show, grid, ["Red", "Green", "Blue"].map((n, i) => field(n, sl[i])), h("p", {class: "note"}, "These are all 512 colours a Sega Genesis can show.")),
    [["Cancel"], ["Use this colour", () => done(c), "go"]]);
}
const colorField = (label, o, k, help, after) => h("div", {class: "f", help}, h("span", {}, label),
  btn("", () => pickColor(o[k] || "#000000", c => save1(o, k, c, after ?? true)), {class: "sw", style: "background:" + (o[k] || "#000000"), "aria-label": label}));

/* ---- pixel editor ---- */
const pen = {tool: "Pencil", color: 1, mirror: false, clip: null};
let pix = null;                                             // what the keyboard shortcuts act on
function pixelEditor(o, w, hh, pal, refresh) {              // o.px is edited
  const scale = Math.floor(Math.min(w === 16 && hh === 16 ? 26 : 400 / Math.max(w, hh), 448 / hh)), W = w * scale, H = hh * scale;
  const c = h("canvas", {width: W, height: H, class: "pix"}), x = c.getContext("2d");
  let a = [...o.px.padEnd(w * hh, "0")], down = null, shape = null, hover = null;
  const draw = () => {
    for (let j = 0; j < hh; j++) for (let i = 0; i < w; i++) { x.fillStyle = (i + j) % 2 ? "#3a4152" : "#333a49"; x.fillRect(i * scale, j * scale, scale, scale); }
    x.imageSmoothingEnabled = false;
    x.drawImage(picture((shape || a).join(""), w, hh, pal), 0, 0, W, H);
    x.fillStyle = "#ffffff18";
    for (let i = 1; i < w; i++) x.fillRect(i * scale, 0, 1, H);
    for (let j = 1; j < hh; j++) x.fillRect(0, j * scale, W, 1);
    x.fillStyle = "#ffffff55";
    for (let i = 8; i < w; i += 8) x.fillRect(i * scale, 0, 1, H);
    for (let j = 8; j < hh; j += 8) x.fillRect(0, j * scale, W, 1);
    if (hover) { x.strokeStyle = "#fff"; x.strokeRect(hover[0] * scale + .5, hover[1] * scale + .5, scale - 1, scale - 1); }
  };
  const done = () => { o.px = a.join(""); commit(); refresh?.(); draw(); };
  const col = () => pen.tool === "Eraser" ? "0" : pen.color.toString(16);
  const put = (b, i, j, v) => { for (const q of pen.mirror ? [i, w - 1 - i] : [i]) if (q >= 0 && q < w && j >= 0 && j < hh) b[j * w + q] = v; };
  const line = (b, [i, j], [m, n], v) => { const k = Math.max(Math.abs(m - i), Math.abs(n - j), 1); for (let t = 0; t <= k; t++) put(b, Math.round(i + (m - i) * t / k), Math.round(j + (n - j) * t / k), v); };
  const fill = (i, j, v) => { const from = a[j * w + i], todo = [[i, j]]; if (from === v) return; while (todo.length) { const [p, q] = todo.pop(); if (p < 0 || q < 0 || p >= w || q >= hh || a[q * w + p] !== from) continue; a[q * w + p] = v; todo.push([p + 1, q], [p - 1, q], [p, q + 1], [p, q - 1]); } };
  const at = e => { const r = c.getBoundingClientRect(); return [Math.floor((e.clientX - r.left) / scale), Math.floor((e.clientY - r.top) / scale)]; };
  c.addEventListener("contextmenu", e => e.preventDefault());
  c.addEventListener("pointerdown", e => {
    const p = at(e);
    if (e.button === 2) { pen.color = parseInt(a[p[1] * w + p[0]] || "0", 16); if (pen.tool === "Eraser") pen.tool = "Pencil"; render(); return; }
    if (e.button) return;
    c.setPointerCapture(e.pointerId);
    down = p;
    if (pen.tool === "Fill") { fill(...p, col()); down = null; return done(); }
    if (pen.tool === "Pencil" || pen.tool === "Eraser") put(a, ...p, col()); else { shape = [...a]; put(shape, ...p, col()); }
    draw();
  });
  c.addEventListener("pointermove", e => {
    const p = at(e); hover = p;
    if (down) {
      if (!shape) { line(a, down, p, col()); down = p; }
      else { shape = [...a]; if (pen.tool === "Line") line(shape, down, p, col()); else for (let j = Math.min(down[1], p[1]); j <= Math.max(down[1], p[1]); j++) line(shape, [down[0], j], [p[0], j], col()); }
    }
    draw();
  });
  c.addEventListener("pointerleave", () => { hover = null; draw(); });
  c.addEventListener("pointerup", () => { if (!down) return; if (shape) a = shape; shape = down = null; done(); });
  const change = f => { const b = [...a]; for (let j = 0; j < hh; j++) for (let i = 0; i < w; i++) { const [p, q] = f(i, j); b[j * w + i] = a[((q % hh + hh) % hh) * w + (p % w + w) % w]; } a = b; done(); };
  pix = {
    tool: t => { pen.tool = t; render(); },
    copy: () => { pen.clip = {px: a.join(""), w, h: hh}; toast("Copied. Paste it into any tile or frame."); },
    paste: () => { const k = pen.clip; if (!k) return; for (let j = 0; j < hh; j++) for (let i = 0; i < w; i++) a[j * w + i] = i < k.w && j < k.h ? k.px[j * k.w + i] : "0"; done(); },
  };
  draw();
  const T = {Pencil: "B: draw. Right-click picks up a colour.", Eraser: "E: make pixels see-through.", Fill: "G: fill an area with the colour.", Line: "L: drag a straight line.", Box: "R: drag a filled box."};
  return h("div", {},
    h("div", {class: "row"}, Object.keys(T).map(t => btn(t, () => pix.tool(t), {class: pen.tool === t ? "on" : "", help: T[t]})),
      h("label", {class: "row", help: "Draw both halves at the same time."}, h("input", {type: "checkbox", checked: pen.mirror, onchange: e => pen.mirror = e.target.checked}), "Mirror")),
    c, palette(pal),
    h("div", {class: "row"}, btn("Flip ↔", () => change((i, j) => [w - 1 - i, j])), btn("Flip ↕", () => change((i, j) => [i, hh - 1 - j])),
      w === hh ? btn("Rotate", () => change((i, j) => [j, w - 1 - i])) : "",
      [["←", 1, 0], ["→", -1, 0], ["↑", 0, 1], ["↓", 0, -1]].map(([t, dx, dy]) => btn(t, () => change((i, j) => [i + dx, j + dy]), {help: "Move the picture one pixel."})),
      btn("Copy", () => pix.copy(), {help: "Ctrl+C"}), btn("Paste", () => pix.paste(), {disabled: !pen.clip, help: "Ctrl+V"}),
      btn("Clear", () => { a.fill("0"); done(); }, {class: "danger"})));
}
function palette(pal) {
  const row = P.palettes[pal], lock = !pen.color, users = P.tiles.filter(t => t.pal === pal).length + P.sprites.filter(t => t.pal === pal).length;
  return h("div", {}, h("div", {class: "pal"}, row.map((c, i) => btn("", () => { pen.color = i; if (pen.tool === "Eraser") pen.tool = "Pencil"; render(); },
    {class: "sw" + (i === pen.color ? " on" : "") + (i ? "" : " none"), style: i ? "background:" + c : "", "aria-label": "Colour " + i,
      help: i ? "Colour " + i + ". Double-click to change it." : "See-through", ondblclick: () => { if (i) editColor(pal, i); }}))),
    h("div", {class: "row"}, btn("Change this colour", () => editColor(pal, pen.color), {disabled: lock}),
      h("span", {class: "dim"}, lock ? "This one is see-through." : users > 1 ? `${users} pictures share these colours and change with it.` : "")));
}
/* Choosing among all palettes of the project, or making a new one. o.pal is changed. */
const swatches = row => h("span", {class: "sws"}, row.slice(1).map(c => h("i", {style: "background:" + c})));
function paletteField(o) {
  const add = () => { if (P.palettes.length >= PALETTES) { toast(`A game can have ${PALETTES} palettes.`); return; } P.palettes.push([...P.palettes[palOf(o.pal)]]); o.pal = P.palettes.length - 1; commit(); render(); };
  return h("div", {class: "f"}, h("span", {}, "Colours"), btn(swatches(P.palettes[palOf(o.pal)]), () => {
    const d = dialog("Pick 15 colours", h("div", {class: "list"}, P.palettes.map((row, i) => btn([swatches(row), h("span", {class: "dim"}, i === o.pal ? "used now" : "")], () => { o.pal = i; d.done(); commit(); render(); }, {class: "item" + (i === o.pal ? " on" : "")}))),
      [["Cancel"], ["+ Own copy of the colours", add, "go"]]);
  }, {help: "The 15 colours this picture uses. Click to pick others, or make an own copy that can be changed freely."}));
}
const editColor = (pal, i) => pickColor(P.palettes[pal][i], c => { P.palettes[pal][i] = c; commit(); render(); });
keyHandlers.Tiles = keyHandlers.Sprites = (e, k) => {
  if (!pix) return;
  if (e.ctrlKey && k === "c") return pix.copy();
  if (e.ctrlKey && k === "v") return pix.paste();
  const t = {b: "Pencil", e: "Eraser", g: "Fill", l: "Line", r: "Box"}[k];
  if (t && !e.ctrlKey) pix.tool(t);
};

/* ---- a list on the left with add, copy, move and delete ---- */
function sideList(list, pic, make, extra) {
  const i = sel[list], items = P[list];
  return h("div", {class: "side left", "data-keep": list},
    h("div", {class: "row"}, btn("+ New", make, {class: "small"}), extra || "",
      btn("Copy", () => { const c = clone(items[i]); c.name = copyName(c.name || "Copy"); addItem(list, c); }, {class: "small", disabled: !items[i]})),
    h("div", {class: "list"}, items.map((it, n) => btn([pic ? pic(n) : "", h("span", {}, it.name || "(no name)")], () => { sel[list] = n; sel.frame = 0; render(); }, {class: "item" + (n === i ? " on" : "")}))),
    h("div", {class: "row"}, btn("↑", () => moveItem(list, i, -1), {class: "small", disabled: i < (list === "tiles" ? 2 : 1), help: "Move up in the list"}), btn("↓", () => moveItem(list, i, 1), {class: "small", disabled: i >= items.length - 1 || list === "tiles" && !i, help: "Move down in the list"}),
      btn("Delete", () => removeItem(list, i), {class: "small danger", disabled: !items[i] || list === "tiles" && !i || (list === "levels" || list === "sprites") && items.length < 2})));
}

TABS.Tiles = () => {
  const i = sel.tiles, t = P.tiles[i];
  const kinds = [["empty", "Background (walk through)"], ["solid", "Solid"], ["oneway", "Platform (jump up through)"], ["hazard", "Dangerous"], ["goal", "Goal (ends the level)"], ["ladder", "Ladder"], ["slope", "Slope or curve"], ["ice", "Ice (slippery)"], ["boost", "Speed pad"], ["slow", "Water, or slow ground"], ["grass", "Tall grass (wild creatures)"], ["loopl", "Loop, left half"], ["loopr", "Loop, right half"], ["ledge", "Ledge (jump down only)"], ["water", "Water you sail on"]];
  const tell = {ledge: "Seen from above: the player can hop down over it, but not climb back up. In other levels it is solid.", water: "Solid, until the player has a raft. Seen from above only.", empty: "Nothing happens. Use it for grass, clouds and other decoration.", solid: "Nobody can pass through it.", oneway: "The player can jump up through it and stand on it.", hazard: "Hurts the player, like spikes or lava.", goal: "The level is finished when the player touches it.", ladder: "The player can climb it with up and down.", slope: "The player follows exactly what is drawn. Use it for hills and curves.", ice: "Solid, but hard to stop on.", boost: "Solid, and throws the player forward.", grass: "Can be walked through. Wild creatures hide here when the game has battles.", slow: "In jumping levels it is water. In races and seen from above it is mud, sand or grass that slows everybody down.", loopl: "Can be run on the inside of, all the way round. Easiest is the ready-made Loop on the Levels tab.", loopr: "Can be run on the inside of, all the way round. Easiest is the ready-made Loop on the Levels tab."};
  const demo = h("canvas", {width: 144, height: 144}), show = () => { const x = demo.getContext("2d"); x.fillStyle = P.levels[0]?.sky || "#000"; x.fillRect(0, 0, 144, 144); x.imageSmoothingEnabled = false; for (let a = 0; a < 9; a++) x.drawImage(tilePic(i), a % 3 * 48, Math.floor(a / 3) * 48, 48, 48); };
  views.push(show);
  return h("div", {class: "cols"},
    sideList("tiles", n => thumb(tilePic(n), 28), () => addItem("tiles", {name: "New tile", type: "solid", pal: palOf(P.tiles[sel.tiles]?.pal), px: "0".repeat(256)}), btn("Import", () => importPicture("tiles"), {class: "small", help: "Turn a PNG picture into tiles."})),
    h("div", {class: "mid"}, i ? pixelEditor(t, 16, 16, palOf(t.pal), show) : h("p", {class: "dim"}, "The first tile is always empty: it shows the sky. Pick another tile, or make a new one.")),
    h("div", {class: "side right"}, i ? [h("h3", {}, "Tile"), text("Name", t, "name"), choose("What it does", t, "type", kinds), h("p", {class: "note"}, tell[t.type]),
      paletteField(t), tick("In front of the player", t, "front", "Drawn over everybody who walks past it.", () => {}), h("h3", {}, "Side by side"), demo, btn("Save for all my games", () => keepMine(t.name, () => packTile(i)), {class: "small", help: "Keeps a copy that you find under Mine in every game"})] : ""));
};

TABS.Sprites = () => {
  const s = P.sprites[sel.sprites], n = sel.frame = clamp(sel.frame || 0, 0, s.frames.length - 1), pal = palOf(s.pal), f = s.frames[n];
  const tags = [["Stand", "Standing"], ["Walk", "Walking"], ["Jump", "Jumping"], ["Attack", "Attacking"], ["Up", "Up or climbing"], ["Down", "Down or ducking"], ["Hurt", "Hurt"], ["Run", "Running fast"], ["Skid", "Braking"], ["Push", "Pushing"], ["Edge", "At an edge"], ["Wait", "Waiting"], ["Look", "Looking up"], ["Fall", "Falling"], ["Turn", "Turning around"], ["Charge", "Charging a roll"], ["Hang", "Hanging"], ["Gasp", "Taking a breath"], ["Lose", "Losing a life"], ["Cheer", "Cheering"], ["Sleep", "Asleep"], ["Twirl", "Thrown up by a spring"], ["Panic", "Back to an edge"], ["Climb", "Hand over hand"], ["Bored", "Tired of waiting"], ["Fly", "Flying with a jet"], ["Blimp", "Blown up like an airship"], ["Plunge", "Striking downwards"], ["Reach", "Arms thrown out"], ["Swing", "Swinging round a bar"], ["Angry", "Angry"]];
  const size = [8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96].map(v => [v, v + " pixels"]), demo = h("canvas", {width: 128, height: 128, class: "thumb"});
  const resize = (k, v) => { const w = s.w, hh = s.h; s[k] = v; s.frames.forEach(fr => { let px = ""; for (let j = 0; j < s.h; j++) for (let i = 0; i < s.w; i++) { const y = j + hh - s.h, x = i + Math.floor((w - s.w) / 2); px += y >= 0 && x >= 0 && x < w ? fr.px[y * w + x] || "0" : "0"; } fr.px = px; }); commit(); render(); };
  const sizeField = (l, k) => { const e = h("select", {onchange: () => resize(k, size[e.selectedIndex][0])}, size.map(([v, t]) => h("option", {selected: v === s[k]}, t))); return field(l, e); };
  sel.anim = s.frames.some(fr => fr.tag === sel.anim) ? sel.anim : f.tag;
  let clock = 0;
  timers.push(setInterval(() => { const g = s.frames.filter(fr => fr.tag === sel.anim); if (!g.length) return; const fr = g[Math.floor(clock++ / (s.speed || 8)) % g.length], x = demo.getContext("2d"), k = Math.floor(128 / Math.max(s.w, s.h)); x.clearRect(0, 0, 128, 128); x.imageSmoothingEnabled = false; x.drawImage(picture(fr.px, s.w, s.h, pal), (128 - s.w * k) / 2, 128 - s.h * k, s.w * k, s.h * k); }, 1000 / 60));
  const strip = h("div", {class: "frames"}), drawStrip = () => strip.replaceChildren(...s.frames.map((fr, i) => h("div", {class: "frame" + (i === n ? " on" : ""), onclick: e => { if (e.target.tagName !== "SELECT" && e.target.tagName !== "OPTION") { sel.frame = i; sel.anim = fr.tag; render(); } }}, thumb(picture(fr.px, s.w, s.h, pal), 48), options(fr, "tag", tags, () => { sel.anim = fr.tag; render(); }, {"aria-label": "Used when"}))));
  drawStrip();
  const swap = by => { const j = n + by; [s.frames[n], s.frames[j]] = [s.frames[j], s.frames[n]]; sel.frame = j; commit(); render(); };
  return h("div", {class: "cols"},
    sideList("sprites", i => thumb(spritePic(i), 28), () => addItem("sprites", {name: "New sprite", w: 16, h: 16, pal: palOf(P.sprites[sel.sprites]?.pal), speed: 8, frames: [{tag: "Stand", px: "0".repeat(256)}]}), btn("Import", () => importPicture("sprites"), {class: "small", help: "Turn pictures into a sprite: one file, several files, a GIF or a whole sheet. You can also drop the files on the window."})),
    h("div", {class: "mid"}, strip, h("div", {class: "row"}, btn("+ Frame", () => { s.frames.splice(n + 1, 0, clone(f)); sel.frame = n + 1; commit(); render(); }, {help: "Adds a copy of this frame, ready to change.", disabled: s.frames.length > 63}),
      btn("←", () => swap(-1), {disabled: !n, help: "Move this frame earlier"}), btn("→", () => swap(1), {disabled: n >= s.frames.length - 1, help: "Move this frame later"}), btn("Delete frame", () => { s.frames.splice(n, 1); commit(); render(); }, {class: "danger", disabled: s.frames.length < 2})),
      pixelEditor(f, s.w, s.h, pal, drawStrip)),
    h("div", {class: "side right"}, h("h3", {}, "Sprite"), text("Name", s, "name"), sizeField("Width", "w"), sizeField("Height", "h"),
      paletteField(s),
      range("Frame time", s, "speed", 1, 40, 1, "How long each frame stays. Lower is faster."),
      h("h3", {}, "Animation"), h("div", {class: "row"}, tags.filter(([t]) => s.frames.some(fr => fr.tag === t)).map(([t, l]) => btn(l, () => { sel.anim = t; render(); }, {class: "small" + (sel.anim === t ? " on" : "")}))), demo,
      h("p", {class: "note", style: "margin-top:12px"}, "Draw it facing right. The game turns it around by itself. Missing animations use the standing frames.")));
};
