"use strict";
/* What the level editor knows about the ready-made art: adding parts of the library to a project, ground that
   gets its own edges, curved pieces, and swapping the look of a level. */
let LIB = null;
const MOST_TILES = 16000;
async function loadLibrary() {                               // also what this project made of textures
  LIB = LIB || await (loadLibrary.asked ??= api("library").finally(() => { loadLibrary.asked = null; }));
  if (P) await Promise.all(projectThemes().map(needTheme));
  return LIB;
}
const isMade = id => id.startsWith("tex:");
const libraryReady = () => LIB && projectThemes().every(k => !isMade(k) || LIB.themes[k]);
async function needTheme(id) {
  if (!isMade(id) || LIB.themes[id]) return;
  const t = await api("texture", {id});
  LIB.themes[id] = t;
}
const lookOf = id => LIB.themes[id] || LIB.textures.sets[id];

/* ---- adding library parts to the project ---- */
function libSound(n) {                    // the library counts its sounds in the order of a new game
  const s = LIB?.sounds?.[n];
  if (!s) return -1;
  const have = P.sounds.findIndex(x => x.name === s.name);
  if (have >= 0 || P.sounds.length >= 200) return have;
  return P.sounds.push(clone(s)) - 1;
}
function absorb(part) {
  const pal = part.palettes.map(row => {
    const i = P.palettes.findIndex(q => q.join() === row.join());
    if (i >= 0) return i;
    if (P.palettes.length >= PALETTES) throw new Error(`A game can have ${PALETTES} palettes, and this one is full.`);
    return P.palettes.push(row) - 1;
  });
  const merge = (list, max, same, fix) => {
    P[list] = P[list] || [];
    return part[list].map(x => {
      const i = P[list].findIndex(y => same(x, y));
      if (i >= 0) return i;
      if (P[list].length >= max) throw new Error(`A game can have ${max} ${list}, and this one is full.`);
      if (fix) fix(x);
      return P[list].push(x) - 1;
    });
  };
  const lib = (x, y) => x.lib && x.lib === y.lib, color = x => x.pal = pal[x.pal] ?? 0;
  const out = {tiles: merge("tiles", MOST_TILES, (x, y) => x.bit || y.bit ? x.bit === y.bit : x.role ? x.role === y.role && x.theme === y.theme : y === P.tiles[0], color), sprites: merge("sprites", 250, lib, color), pictures: merge("pictures", 40, lib, color)};
  out.objects = merge("objects", 250, lib, o => { o.sprite = out.sprites[o.sprite]; if (o.shot >= 0) o.shot = out.sprites[o.shot]; o.sound = libSound(o.sound); });
  if (part.walls && Object.keys(part.walls).length) P.walls = {...P.walls, ...part.walls};
  roles = null;
  return out;
}
async function addPart(kind, id) {                           // gives the numbers its things got in the project
  const before = JSON.stringify(P);
  try { if (kind === "theme") await needTheme(id); return absorb(await api("part", {kind, id})); }
  catch (e) { P = JSON.parse(before); roles = null; oops(e); return null; }
}
/* Long arms need a picture of the hands: the ready one, unless the one that is chosen has all seven. Without the arms the old shot comes back. */
const shotWas = new Map();
async function giveHands(o) {
  const now = P.sprites[o.shot];
  if (!o.longarms) {
    if (now?.lib !== "longhands") return;
    o.shot = P.sprites.findIndex(s => s.name === shotWas.get(o.name));
  } else {
    if (now?.frames.length >= 7 && now.w === 16 && now.h === 16) return;
    const r = await addPart("sprite", "longhands"); if (!r) return;
    shotWas.set(o.name, now?.name); o.shot = r.sprites[0];
  }
  commit(); render();
}
/* Pictures of things that are only in the library. */
function libPicture(px, w, hh, row) { P.palettes.push(row); const c = picture(px, w, hh, P.palettes.length - 1); P.palettes.pop(); return c; }
function themeShow(id) {
  const t = lookOf(id), c = h("canvas", {width: 64, height: 32, class: "show"}), x = c.getContext("2d");
  t.show.forEach((q, i) => q.px && x.drawImage(libPicture(dress(q, t.show[i - 4], t.wall, i % 4, i >> 2), 16, 16, t.pal), i % 4 * 16, i >> 2 << 4));
  return c;
}
function copyCanvas(c) { const d = h("canvas", {width: c.width, height: c.height}); d.getContext("2d").drawImage(c, 0, 0); return d; }

/* ---- tiles by theme and role ---- */
let roles = null;
function themeRoles(id) {                                    // {role: number of the tile}
  if (!roles || roles.of !== P.tiles || roles.n !== P.tiles.length) {
    roles = {of: P.tiles, n: P.tiles.length, map: {}};
    P.tiles.forEach((t, i) => { if (t.theme && t.role) ((roles.map[t.theme] = roles.map[t.theme] || {})[t.role] ??= i); });
  }
  return roles.map[id] || {};
}
const projectThemes = () => { themeRoles(""); return Object.keys(roles.map); };
const themeName = id => LIB?.themes[id]?.name || id;
const isTop = id => !!LIB?.themes[id]?.top;
const hasLines = id => "crowd" in themeRoles(id);            // sports fields: lines on a striped floor
const TERRAIN = /^([gwpmlf])(\d+)([b-h]?)$/;
const family = t => { const m = t && t.theme && TERRAIN.exec(t.role || ""); return m ? m[1] : null; };
/* The dark inside of thick ground, and the pictures in it. */
const inside = t => !!t && t.type === "solid" && /^(d\d|(Fossil|Crystals|Carving|Gear|Windows|Ore vein|Old bones|Fern print) \d)/.test(t.role || "");
const GROUND = /^(g\d|up|dn|su|sd|boost|Hill|Dip|Pipe|Shape)/;
function versions(r, role) { return [r[role], r[role + "b"], r[role + "c"], r[role + "d"], r[role + "e"], r[role + "f"], r[role + "g"], r[role + "h"]].filter(v => v !== undefined); }
/* Eight versions make one big picture, 4 x 2 tiles; every other row of pictures is moved half a picture. */
const version = (v, x, y) => v.length === 8 ? v[(x + (y >> 1) * 2) % 4 + y % 2 * 4] : v[(x + 3 * y) % v.length];
const isBig = id => "g15h" in themeRoles(id) || !!P.tiles[themeRoles(id).g15]?.mask;
const chance = (x, y) => ((x * 73856093 ^ y * 19349663) >>> 3) % 10;

/* One level (or its background) seen as a grid. */
const grid = (map, w, h_) => ({map, w, h: h_, in: (x, y) => x >= 0 && y >= 0 && x < w && y < h_, at: (x, y) => x >= 0 && y >= 0 && x < w && y < h_ ? map[y * w + x] : -1, set(x, y, v) { if (this.in(x, y)) map[y * w + x] = v; }});

function sameGround(theme, fam, top, t) {
  if (!t || t.theme !== theme || !t.role) return false;
  if (hasLines(theme)) return /^[lm]\d/.test(t.role);
  if (fam === "g" && !top) return (GROUND.test(t.role) || inside(t)) && t.type !== "loopl" && t.type !== "loopr";
  return family(t) === fam;
}
/* Gives one cell of ground, water, path or lines the picture that fits its neighbours. */
function edgeCell(g, x, y) {
  const i = g.at(x, y), t = P.tiles[i];
  if (i < 1) return;
  const deep = !isTop(t.theme) && inside(t), fam = deep ? "g" : family(t);
  if (!fam) return;
  const r = themeRoles(t.theme), top = isTop(t.theme) || hasLines(t.theme);
  const big = isBig(t.theme);                                // loops are part of the ground beside and above them
  const near = (a, b) => { const v = g.at(a, b), q = P.tiles[v]; if (v < 0) return top || g.room ? true : b >= 0; return sameGround(t.theme, fam, top, q) || big && fam === "g" && b >= y && q?.theme === t.theme && /^loop[lr]$/.test(q.type); };
  const m = near(x, y - 1) | near(x + 1, y) << 1 | near(x, y + 1) << 2 | near(x - 1, y) << 3;
  if (hasLines(t.theme) && /[lm]/.test(fam)) { const v = r[(x >> 2 & 1 ? "m" : "l") + m]; if (v !== undefined) g.set(x, y, v); return; }
  const now = deep ? 15 : +TERRAIN.exec(t.role)[2], v = versions(r, fam + m);
  if ((now !== m || v.length === 8) && v.length) g.set(x, y, version(v, x, y));
}
/* Fits the edges in and around an area. grass = let it grow on new flat ground. before = the map as it was. */
function edgeArea(g, x0, y0, x1, y1, grass, before) {
  for (let y = y0 - 1; y <= y1 + 1; y++) for (let x = x0 - 1; x <= x1 + 1; x++) edgeCell(g, x, y);
  for (let y = y0 - 2; y <= y1 + 1; y++) for (let x = x0 - 1; x <= x1 + 1; x++) {
    const v = g.at(x, y), under = P.tiles[g.at(x, y + 1)], t = P.tiles[v];
    if (v < 0) continue;
    const flat = under && !isTop(under.theme) && /^g(6|12|14)[b-h]?$/.test(under.role || "");
    if (v && /^grass2?$/.test(t.role || "") && !isTop(t.theme) && !flat) g.set(x, y, 0);
    if (!v && grass && flat && before && before[(y + 1) * g.w + x] !== g.at(x, y + 1) && !/^g(6|12|14)/.test(P.tiles[before[(y + 1) * g.w + x]]?.role || "") && chance(x, y) < 3) {
      const r = themeRoles(under.theme), pick = chance(y, x) < 6 ? r.grass : r.grass2 ?? r.grass;
      if (pick !== undefined) g.set(x, y, pick);
    }
  }
}
/* What is left when something is erased: sky, or the floor in levels seen from above. */
function emptyTile(l, back) {
  if (back) return 0;
  const n = {};
  for (const v of l.map) { const q = P.tiles[v]?.role; if (q === "floor" || q === "grass" && P.tiles[v].theme && /road/.test(P.tiles[v].theme)) n[v] = (n[v] || 0) + 1; }
  const best = Object.entries(n).sort((a, b) => b[1] - a[1])[0];
  return best && ["topdown", "brawl", "race", "sport", "map"].includes(l.mode) ? +best[0] : 0;
}
function bare(empty, x) {                                    // striped floors take turns
  const t = P.tiles[empty], r = t && t.theme && themeRoles(t.theme);
  return r && r.floor2 !== undefined && x >> 2 & 1 ? r.floor2 : empty;
}

/* ---- pieces: hills, loops, trees ---- */
const SLOPES = {"Gentle up": [["up1", "up2"], ["up1u", "up2u"]], "Gentle down": [["dn1", "dn2"], ["dn1u", "dn2u"]], "Steep up": [["su"], ["suu"]], "Steep down": [["sd"], ["sdu"]]};
const CURVED = /^(Hill|Dip|Pipe|Gentle|Steep|Chute|Hump|Road)/;
const MIRROR = {"Hill up": "Hill down", "Pipe right": "Pipe left", "Gentle up": "Gentle down", "Steep up": "Steep down", "Chute up": "Chute down", "Road up": "Road down", Loop: "Loop", Dip: "Dip", Hump: "Hump"};
for (const k of Object.keys(MIRROR)) MIRROR[MIRROR[k]] = k;
/* The shelves of a look: which pieces lie together. What is not named here comes last. */
const SHELVES = [["Ground and roads", /^(Hill|Dip|Pipe|Loop|Gentle|Steep|Chute|Hump|Road)/], ["Climb and stand on", /^(Climbing pole|Branch post|Hanging root|Rungs|Round-stone bridge|Floating stone|Column|Round tower|Battlement)$/],
  ["Walls and undersides", /^(Window|Pillar|Room|Hatch|Hanging pipes|Lumps|Lumpy trunk|Ring window|Arch window|Wall with holes|Lattice)/], ["Plants and ornaments", /./]];
function pieces(id) {                                        // {name: rows of roles}
  const r = themeRoles(id), all = {...(r.up1 !== undefined ? SLOPES : {}), ...(LIB?.themes[id]?.stamps || {})};
  return Object.fromEntries(Object.entries(all).filter(([, rows]) => rows.some(q => q.some(v => v && r[v] !== undefined))));
}
function pieceStamp(id, name) {
  const r = themeRoles(id), rows = pieces(id)[name];
  if (!rows) return null;
  return {kind: "stamp", name, theme: id, w: rows[0].length, h: rows.length, cells: rows.flat().map(v => v ? r[v] ?? -1 : -1), things: []};
}
/* Which row of a piece lies level with the ground, and in which column to look for that ground. */
function standsOn(s) {
  if (s.name === "Loop" || !s.cells.some(v => v > 0 && P.tiles[v]?.type === "slope")) return [s.h, s.w >> 1];
  const top = (i, x) => { for (let y = 0; y < s.h * 16; y++) { const t = P.tiles[s.cells[(y >> 4) * s.w + i]]; if (t && ["solid", "slope"].includes(t.type) && t.px[(y & 15) * 16 + x] !== "0") return y; } return s.h * 16; };
  const a = top(0, 0), b = top(s.w - 1, 15);
  return a >= b ? [Math.round(a / 16), 0] : [Math.round(b / 16), s.w - 1];
}
/* Puts a piece with its top left corner at x, y. Hills and pipes get ground under them. */
function stampAt(g, s, x, y) {
  const top = s.theme && s.name;
  for (let j = 0; j < s.h; j++) for (let i = 0; i < s.w; i++) {
    const v = s.cells[j * s.w + i];
    if (v >= 0) g.set(x + i, y + j, v);
    else if (top && CURVED.test(s.name) && sameGround(s.theme, "g", false, P.tiles[g.at(x + i, y + j)])) g.set(x + i, y + j, 0);
  }
  if (!top || !(CURVED.test(s.name) || s.name === "Loop")) return y + s.h - 1;
  const fill = themeRoles(s.theme).g15;
  let low = y + s.h - 1;
  if (fill !== undefined) for (let i = 0; i < s.w; i++) for (let j = y + s.h; j < g.h; j++) {
    if (x + i < 0 || x + i >= g.w || sameGround(s.theme, "g", false, P.tiles[g.at(x + i, j)]) || j > y + s.h && P.tiles[g.at(x + i, j)]?.type === "solid") break;
    g.set(x + i, j, fill); low = Math.max(low, j);
  }
  return low;
}
function flipTile(v) {                                       // the tile that is its mirror image
  const t = P.tiles[v];
  if (v < 1 || !t?.theme || !t.role) return v;
  const r = themeRoles(t.theme), m = TERRAIN.exec(t.role);
  if (m) { const n = +m[2], f = n & 5 | (n & 2) << 2 | (n & 8) >> 2; return r[m[1] + f + m[3]] ?? r[m[1] + f] ?? v; }
  const pair = {up1: "dn2", up2: "dn1", dn1: "up2", dn2: "up1", su: "sd", sd: "su"}, u = t.role.endsWith("u") && t.role !== "su" ? "u" : "", b = u ? t.role.slice(0, -1) : t.role;
  if (pair[b]) return r[pair[b] + u] ?? v;
  const st = LIB?.themes[t.theme]?.stamps || {}, name = t.role.replace(/ \d+$/, ""), other = MIRROR[name];
  if (!other || !st[name] || !st[other]) return v;
  for (let j = 0; j < st[name].length; j++) { const i = st[name][j].indexOf(t.role); if (i >= 0) return r[st[other][j]?.[st[name][j].length - 1 - i]] ?? v; }
  return v;
}
const flipStamp = s => {
  const o = MIRROR[s.name];
  if (o && s.theme) return pieceStamp(s.theme, o) || s;
  if (s.theme && pieces(s.theme)[s.name]) return s;          // a plant or a tower is drawn from one side
  return {...s, cells: s.cells.map((_, n) => { const j = Math.floor(n / s.w), v = s.cells[j * s.w + s.w - 1 - n % s.w]; return v < 0 ? v : flipTile(v); }), things: (s.things || []).map(t => ({...t, x: s.w - 1 - t.x}))};
};

/* ---- the look of a whole level ---- */
function levelThemes(l) { const n = {}; for (const v of l.map) { const t = P.tiles[v]?.theme; if (t) n[t] = (n[t] || 0) + 1; } return Object.entries(n).sort((a, b) => b[1] - a[1]).map(q => q[0]); }
async function changeLook(level, from, to, picture_, area) {
  if (!await addPart("theme", to)) return false;
  let pic = null;
  if (picture_ && LIB.pictures[to]) { const r = await addPart("picture", to); if (r) pic = r.pictures[0]; }
  const l = P.levels[level], a = themeRoles(from), b = themeRoles(to), swap = new Map();
  let lost = 0;
  const twin = {}, sa = LIB.themes[from]?.stamps || {}, sb = LIB.themes[to]?.stamps || {};    // curved pieces match by their place in the piece
  for (const [n, rows] of Object.entries(sa)) if (sb[n]) rows.forEach((q, j) => q.forEach((v, i) => { if (v && !(v in twin)) twin[v] = sb[n][j]?.[i]; }));
  for (const [role, i] of Object.entries(a)) swap.set(i, (/ \d+$/.test(role) ? b[twin[role]] : b[role]) ?? b[role.replace(/[b-h]$/, "")] ?? (role === "grass2" ? b.grass : undefined) ?? null);
  const shaped = l.map.filter(v => P.tiles[v]?.theme === from && /^Shape /.test(P.tiles[v].role || ""));
  if (shaped.length) for (const [v, n] of await shapeTwins(shaped, to)) swap.set(v, n);
  l.map = l.map.map((v, i) => { if (!swap.has(v) || area && (i % l.w < area.x || i % l.w >= area.x + area.w || i < area.y * l.w || i >= (area.y + area.h) * l.w)) return v; const n = swap.get(v); if (n === null) { lost++; return 0; } return n; });
  if (l.shapes) {                                            // remembered shapes get the new look too
    if (area) l.shapes = l.shapes.filter(s => s.r[0] >= area.x + area.w || s.r[0] + s.r[2] <= area.x);
    else { remapPlaced(l, v => swap.has(v) ? swap.get(v) ?? 0 : v); l.shapes.forEach(s => { if (s.theme === from) s.theme = to; }); }
  }
  const g = grid(l.map, l.w, l.h);
  if (isBig(from) !== isBig(to)) for (let y = 0; y < l.h; y++) for (let x = 0; x < l.w; x++) if (family(P.tiles[g.at(x, y)]) === "g") edgeCell(g, x, y);
  if (pic !== null) { l.picture = pic; if (P.pictures[pic].sky) l.sky = P.pictures[pic].sky; }
  commit(); render();
  toast(lost ? `Done. ${lost} tiles have no twin in the new look and were taken away.` : area ? "Done. The area has a new look." : "Done. The level has a new look.");
  return true;
}

/* ---- the shape of a tile, the same way the game sees it ---- */
const shapes = new Map();
function tileAngle(px) {                                     // degrees, 0 = flat, 90 = a wall
  if (shapes.has(px)) return shapes.get(px);
  const at = (x, y) => (px[clamp(y, 0, 15) * 16 + clamp(x, 0, 15)] || "0") !== "0" ? 1 : 0;
  let xx = 0, yy = 0, xy = 0;
  for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) {
    let gx = 0, gy = 0;
    for (const i of [-1, 0, 1]) { gx += at(x + 1, y + i) - at(x - 1, y + i); gy += at(x + i, y + 1) - at(x + i, y - 1); }
    xx += gx * gx; yy += gy * gy; xy += gx * gy;
  }
  let a = null;
  if (xx + yy) { a = Math.round(-(0.5 * Math.atan2(2 * xy, xx - yy) + Math.PI / 2) / Math.PI * 180) % 180; if (a < 0) a += 180; if (a > 90) a -= 180; }
  shapes.set(px, a);
  return a;
}
const tinted = new Map();
function tintPic(i, color) {                                 // only what is drawn in the tile, in one colour
  const key = color + (P.tiles[i]?.px || "");
  let c = tinted.get(key);
  if (!c) {
    if (tinted.size > 1500) tinted.clear();
    c = copyCanvas(tilePic(i));
    const x = c.getContext("2d");
    x.globalCompositeOperation = "source-in"; x.fillStyle = color; x.fillRect(0, 0, 16, 16);
    tinted.set(key, c);
  }
  return c;
}
/* The part of a sprite that touches things: x, y, w, h. */
function hitBox(s, small) {
  if (!s) return [0, 0, 16, 16];
  let b = s.box;
  if (!b) {
    const px = s.frames[0].px, rows = [...Array(s.h)].map((_, y) => px.slice(y * s.w, y * s.w + s.w)), ys = rows.map((r, y) => /[^0]/.test(r) ? y : -1).filter(y => y >= 0);
    if (!ys.length) return [0, 0, s.w, s.h];
    const full = rows.filter(r => /[^0]/.test(r)), left = Math.min(...full.map(r => r.search(/[^0]/))), right = Math.min(...full.map(r => s.w - 1 - Math.max(...[...r].map((c, i) => c !== "0" ? i : -1))));
    const side = Math.min(Math.min(left, right) + (s.w >= 16 ? 1 : 0), s.w / 2 - 2);
    b = [side, ys[0], s.w - 2 * side, ys[ys.length - 1] - ys[0] + 1];
  }
  if (small && b[3] <= 24) { const w = Math.min(b[2], 14), hh = Math.min(b[3], 14); b = [b[0] + (b[2] - w >> 1), b[1] + b[3] - hh, w, hh]; }
  return b;
}

/* ---- how far the player gets ---- */
function reach(o) {                                          // the way of a running jump, in pixels
  const g = P.settings.gravity || .25, fast = !!o.momentum, G = g, fall = fast ? 15 : P.settings.maxFall || 6;
  const v0 = Math.sqrt(2 * g * (o.jump || 3.5) * 16 + g * g), path = [[0, 0]];
  let x = 0, y = 0, v = -v0, top = 0, two = o.doublejump;
  const speed = o.speed || 1;
  for (let i = 0; i < 400 && y < 128; i++) {
    if (two && v >= 0) { v = -v0; two = false; }
    x += speed; y += v; v = Math.min(v + G, fall); top = Math.min(top, y); path.push([x, y]);
  }
  const land = path.find((q, i) => i > 2 && q[1] >= 0) || path[path.length - 1];
  return {path, high: -top / 16, far: land[0] / 16};
}
/* Loops that are hard to get around: speed is needed at the bottom, from a run-up, a slope down or a speed pad. */
const RUN_UP = 14;
function weakLoops(l) {
  const out = [], hero = l.things.map(t => P.objects[t.o]).find(o => o?.kind === "player");
  if (l.mode !== "platformer") return out;
  const g = grid(l.map, l.w, l.h), firm = (x, y) => /^(solid|slope|boost|ice|oneway)$/.test(P.tiles[g.at(x, y)]?.type || "");
  for (let y = 0; y < l.h; y++) for (let x = 0; x < l.w; x++) {
    const t = P.tiles[l.map[y * l.w + x]];
    if (t?.type !== "loopl" || P.tiles[g.at(x - 1, y)]?.type === "loopl" || !/^(Loop|Shape)/.test(t.role || "")) continue;
    const own = shapeLoop(t);                              // a loop of another size
    if (own && (!firm(x, y + 1) || P.tiles[g.at(x, y + 1)].type === "slope" && !firm(x, y + 2))) continue;
    const rows = !own && LIB?.themes[t.theme]?.stamps.Loop;
    const foot = rows ? rows[rows.length - 1].findIndex(r => r && P.tiles[themeRoles(t.theme)[r]]?.type === "loopl") : -1;
    if (!own && (foot < 0 || rows[rows.length - 1][foot] !== t.role)) continue;
    let fy = y + 1, n = 0, ok = false;
    const left = own ? x - own.foot : x - foot, high = own ? y + 1 - own.high : y + 1 - rows.length, need = own ? own.need : RUN_UP;
    if (!hero?.momentum) { out.push({x: left, y: high, fy, text: "Only a player with real speed and slopes gets around a loop. Tick it on the player's object."}); continue; }
    for (let i = x - 1; i >= 0 && n < need; i--) {
      if (firm(i, fy - 1)) { while (firm(i, fy - 1) && fy > 1) fy--; if (P.tiles[g.at(i, fy)]?.type === "slope") ok = true; else { n = 0; break; } }
      if (!firm(i, fy)) { if (P.tiles[g.at(i, fy + 1)]?.type === "slope") break; else if (!firm(i, fy + 1)) break; else fy++; }
      if (P.tiles[g.at(i, fy)]?.type === "boost") ok = true;
      n++;
    }
    if (!ok && n < need) out.push({x: left, y: high, fy: y + 1, n, theme: t.theme, text: `This loop has ${n} tiles of flat run-up. It needs about ${need}, a slope down to it, or a speed pad.`});
  }
  return out;
}
