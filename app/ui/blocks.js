"use strict";
/* Ready-made blocks: big pieces of a level that fit together. The server builds them for every look (blocks.py). */
const blockSets = {};                                        // look -> {blocks, tiles, pics}, or "wait"
let blockQueue = Promise.resolve();                       // one look at a time, so that other pictures get their turn
function blockSet(id) {
  const s = blockSets[id];
  if (s) return s === "wait" ? null : s;
  blockSets[id] = "wait";
  blockQueue = blockQueue.then(() => api("blocks", {theme: id})).then(r => {
    r.pics = new Map();
    r.blocks.forEach(b => { b.kind = "stamp"; b.block = true; b.theme = id; b.key = id + "/" + b.name; b.things = []; b.set = r; b.tiles = r.tiles; });
    blockSets[id] = r;
    if (TAB === "Levels") render();
  }).catch(() => { blockSets[id] = {blocks: [], tiles: []}; });
  return null;
}
/* Cell i of a block, as it looks when the block stands at x, y. */
function blockPic(b, i, x, y) {
  const s = b.set, v = b.cells[i], up = s.tiles[b.cells[i - b.w]]?.drop ? b.cells[i - b.w] : -1, a = x + i % b.w & 7, c = y + Math.floor(i / b.w) & 7, key = (v * 9000 + up + 1) * 64 + a * 8 + c;
  let p = s.pics.get(key);
  if (!p) s.pics.set(key, p = libPicture(dress(s.tiles[v], s.tiles[up], (s.walls || {})[s.tiles[v].wall], a, c), 16, 16, s.pal));
  return p;
}
const blockName = (id, name) => blockSet(id)?.blocks.find(b => b.name === name);
function blockThumb(b, max) {
  const c = h("canvas", {width: b.w * 16, height: b.h * 16}), x = c.getContext("2d");
  b.cells.forEach((v, i) => { if (v >= 0) x.drawImage(blockPic(b, i, 0, 0), i % b.w * 16, Math.floor(i / b.w) * 16); });
  const z = Math.min(max / c.width, max / c.height, 1); c.style.cssText = `width:${c.width * z}px;height:${c.height * z}px`;
  return c;
}
/* The numbers the tiles of a block have in this project. Tiles that are missing are added. */
function blockTiles(b) {
  P.walls = {...P.walls, ...b.set.walls};
  const r = themeRoles(b.theme), pal = P.tiles[r.g15 ?? Object.values(r)[0]]?.pal ?? 0, out = {};
  const own = new Map(b.code ? P.tiles.map((t, i) => [t.theme + t.role + t.px, i]) : []);
  for (const v of new Set(b.cells)) {
    if (v < 0) continue;
    const t = b.tiles[v], plain = !t.role.endsWith("~") && themeRoles(b.theme)[t.role];
    let n = plain !== false && plain !== undefined ? plain : b.code ? own.get(t.theme + t.role + t.px) ?? -1 : P.tiles.findIndex(q => q.theme === t.theme && q.role === t.role && q.px === t.px);
    if (n < 0 && b.spare?.length) P.tiles[n = b.spare.shift()] = {...t, pal};              // the place of a shape that is gone
    if (n < 0) { if (P.tiles.length >= MOST_TILES) return null; n = P.tiles.push({...t, pal}) - 1; }
    out[v] = n;
  }
  return out;
}
/* Rows where one can stand in a column, seen at its left (0) or right (15) edge. */
function standRows(g, i, px) {
  const out = [], firm = t => t && ["solid", "slope", "ice", "boost"].includes(t.type) && !/^Loop/.test(t.role || "");
  for (let y = 1; y < g.h; y++) {
    const t = P.tiles[g.at(i, y)];
    if (!firm(t) || firm(P.tiles[g.at(i, y - 1)]) && P.tiles[g.at(i, y - 1)].px[15 * 16 + px] !== "0") continue;
    let k = 0; while (k < 16 && t.px[k * 16 + px] === "0") k++;
    if (k < 16) out.push(Math.round((y * 16 + k) / 16));
  }
  return out;
}
/* Where a block lands for a pointer: every eighth column, level with the ground beside it. */
function blockPos(g, b, cx, cy, free) {
  let px = cx - (b.w >> 1);
  if (!free) px = Math.round(px / 8) * 8;
  px = clamp(px, 0, Math.max(0, g.w - 1));
  if (b.air || free) return [px, cy - b.inn];
  const near = (i, edge) => i < 0 || i >= g.w ? undefined : standRows(g, i, edge).filter(y => Math.abs(y - cy) <= 14).sort((p, q) => Math.abs(p - cy) - Math.abs(q - cy))[0];
  const left = near(px - 1, 15);
  if (left !== undefined) return [px, left - b.inn];
  const right = near(px + b.w, 0);
  return [px, right !== undefined ? right - b.out : cy - b.inn];
}
/* More room to the right and at the top. */
function growLevel(l, right, top) {
  const w = l.w + right, hh = l.h + top;
  if (w > 1000 || hh > 1000 || w * hh > 30000) { toast("The level would be too big. Width times height can be at most 30 000."); return false; }
  const map = Array(w * hh).fill(0);
  for (let y = 0; y < l.h; y++) for (let x = 0; x < l.w; x++) map[(y + top) * w + x] = l.map[y * l.w + x];
  l.things.forEach(t => { t.y += top; });
  if (top && l.shapes) shiftPlaced(l, "y", -1000, top);
  lv.y += top * 16 * lv.zoom;
  Object.assign(l, {w, h: hh, map});
  return true;
}
/* how = {item: a remembered shape that is laid again, bare: without its coins and things} */
function putBlock(l, b, px, py, how = {}) {
  const right = Math.max(0, px + b.w - l.w), top = Math.max(0, 1 - py), before = JSON.stringify(P.tiles.length);
  const n = blockTiles(b);
  if (!n) return toast("The game has too many tiles for this block.");
  if (b.code) P.shapes = {...P.shapes, [b.code]: b.shape};
  if ((right || top) && !growLevel(l, right, top)) { P.tiles.length = +before; roles = null; return; }
  py += top;
  if (!b.air) for (let low = Math.min(py + Math.max(b.inn, b.out) + 7 - l.h, Math.floor(30000 / l.w) - l.h, 1000 - l.h); low > 0; low--) { l.map.push(...l.map.slice(-l.w)); l.h++; }   // and some below
  const placed = startPlaced(l, px, py, b.w, b.h, how.item);
  const g = grid(l.map, l.w, l.h), r = themeRoles(b.theme), solid = (i, j) => ["solid", "slope", "ice", "boost"].includes(P.tiles[g.at(i, j)]?.type);
  for (let i = 0; i < b.w; i++) {
    if (!b.air) for (let j = py - 1; j >= 0 && g.at(px + i, j) > 0; j--) g.set(px + i, j, 0);          // the old ground above goes
    for (let j = 0; j < (b.air ? b.h : l.h - py); j++) {
      let v = b.cells[Math.min(j, b.h - 1) * b.w + i];
      if (v < 0) { if (!b.air) g.set(px + i, py + j, 0); continue; }
      v = n[v];
      if (j >= b.h - 1 && inside(P.tiles[v])) v = r.d15 ?? r.g15 ?? v;
      g.set(px + i, py + j, v);
    }
  }
  for (const i of [px, px + b.w]) edgeArea(g, i, 0, i - 1, l.h - 1);
  if (b.air) edgeArea(g, px, py, px + b.w - 1, py + b.h - 1);
  for (const t of l.things) if (t.x >= px && t.x < px + b.w) while (t.y > 0 && solid(t.x, t.y)) t.y--;   // what stood here stands on the new ground
  const it = placed({kind: b.code ? "shape" : "block", name: b.name, theme: b.theme, inn: b.inn, out: b.out, more: right || how.item?.more || 0, ...b.code ? {code: b.code} : {}});
  if (how.bare) return true;
  lv.shape = it ? l.shapes.indexOf(it) : -1;
  const coin = P.objects.findIndex(o => o.kind === "collectible");
  if (lv.blockCoins !== false && coin >= 0) for (const [x, y] of b.coins) if (l.things.length < 99 && !l.things.some(t => t.x === px + x && t.y === py + y)) l.things.push({o: coin, x: px + x, y: py + y});
  for (const [id, x, y] of b.bring || []) { const o = P.objects.findIndex(q => q.lib === id); if (o >= 0 && l.things.length < 99) l.things.push({o, x: px + x, y: py + y}); }
  return true;
}
/* Puts a block after the last ground of the level, which gets longer when it has to. */
function endBlock(l, b) {
  const g = grid(l.map, l.w, l.h);
  let end = l.w, rows = [];
  while (end > 0 && !(rows = standRows(g, end - 1, 15)).length) end--;
  const row = rows.length ? rows[rows.length - 1] : l.h - 6;
  if (!putBlock(l, b, end, row - (b.air ? b.h + 1 : b.inn))) return;
  lv.go = [end + b.w - 4, row]; lv.weak = null;
  commit(); render();
}
function flipBlock(b) {
  if (b.code) { useShape(b.theme, flipShape(b.shape)); return b; }
  const o = b.mirror && blockName(b.theme, b.mirror);
  if (!o) toast("This block has no mirrored twin.");
  return o || b;
}
/* The list at the left of the level. */
function blockShelf(l, id) {
  const set = blockSet(id);
  if (!set) return h("p", {class: "dim"}, "Getting the blocks…");
  const groups = [...new Set(set.blocks.map(b => b.group))];
  const use = b => { if (lv.blockEnd) endBlock(l, b); else setBrush(b); };
  return h("div", {}, h("p", {class: "note"}, "Click a block, then click in the level. It snaps to the ground beside it. Alt places it freely, M mirrors it."),
    tick("Add straight to the end of the level", lv, "blockEnd", "A click on a block puts it after the last ground. The level grows by itself.", () => render()),
    P.objects.some(o => o.kind === "collectible") ? tick("Put coins on them", lv, "blockCoins", "Blocks that have coins bring them along.", () => {}) : "",
    groups.map(k => h("div", {}, h("h4", {}, k), h("div", {class: "stamps blocks"}, set.blocks.filter(b => b.group === k).map(b => {
      const t = [b.name, b.text].filter(Boolean).join(". ");
      return btn([blockThumb(b, 72), h("small", {}, b.name)], () => use(b), {class: "stamp" + (lv.brush.key === b.key ? " on" : ""), title: t, "aria-label": t});
    })))), shapeShelf(id, use));
}
