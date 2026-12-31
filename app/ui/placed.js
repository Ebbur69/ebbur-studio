"use strict";
/* Shapes the level remembers after they were laid down: loops, blocks and boxes of ground. A remembered shape can be moved, stretched
   and taken away, and what was there before comes back. l.shapes = [{kind: "shape" | "block" | "box", theme, code | name | fam, x, y, w, h,
   inn, r, under, put}]. r = the columns it touches, under and put = the tiles there before and after, as [how many, tile, ...].
   had = what stood there before: [object, x, y, the place it got out of the way to]. */
const MOST_PLACED = 60;
let shapeBusy = false;
const packRow = a => { const out = []; for (const v of a) if (out.length && out[out.length - 1] === v) out[out.length - 2]++; else out.push(1, v); return out; };
const unpackRow = a => { const out = []; for (let i = 0; i < a.length; i += 2) for (let k = 0; k < a[i]; k++) out.push(a[i + 1]); return out; };
const landOf = t => t && (family(t) || (/^d\d/.test(t.role || "") && !isTop(t.theme) ? "g" : null));
const sameLand = (a, b) => a === b || !!landOf(P.tiles[a]) && P.tiles[a].theme === P.tiles[b]?.theme && landOf(P.tiles[a]) === landOf(P.tiles[b]);
const firmAt = (g, x, y) => ["solid", "slope", "ice", "boost", "oneway"].includes(P.tiles[g.at(x, y)]?.type);
const solidAt = (g, x, y) => ["solid", "slope", "ice", "boost"].includes(P.tiles[g.at(x, y)]?.type);

/* The columns of a shape as they are now. The answer is called when the shape stands there. */
function startPlaced(l, x, y, w, hh, item) {
  const r = [x - 1, 0, w + 2, l.h], look = () => { const out = []; for (let j = 0; j < l.h; j++) for (let i = 0; i < r[2]; i++) { const u = x - 1 + i; out.push(u >= 0 && u < l.w ? l.map[j * l.w + u] : 0); } return packRow(out); };
  const under = look(), stood = l.things.filter(t => t.x >= x && t.x < x + w && t.y >= y - 4).map(t => [t, t.x, t.y]);
  return more => {
    const put = look();
    if (!item && under.length + put.length > 12000) return null;
    const it = item || {}, list = l.shapes = l.shapes || [];
    Object.assign(it, more, {x, y, w, h: hh, r, under, put, had: stood.map(([t, a, b]) => [t.o, a, b, t.x, t.y])});
    if (!item) { list.push(it); if (list.length > MOST_PLACED) list.shift(); }
    return it;
  };
}
/* What a remembered picture of the columns says about a place. The level may have grown since: the lowest row goes on downwards. */
function placedCell(it, cells, x, y) {
  const [a, b, w, hh] = it.r;
  return x < a || x >= a + w || y < b ? 0 : cells[Math.min(y - b, hh - 1) * w + x - a];
}
function shapeAlive(l, it) {
  const put = unpackRow(it.put); let all = 0, same = 0;
  for (let y = Math.max(0, it.y); y < Math.min(l.h, it.y + it.h); y++) for (let x = Math.max(0, it.x); x < Math.min(l.w, it.x + it.w); x++) { const v = placedCell(it, put, x, y); if (v) { all++; same += sameLand(v, l.map[y * l.w + x]); } }
  return same > 0 && same >= all * .5;
}
/* Forgets shapes that were painted over or whose level was made anew. */
function cleanPlaced(l) {
  if (!l.shapes || shapeBusy) return;
  const left = l.shapes.filter(it => shapeAlive(l, it));
  if (left.length !== l.shapes.length) { lv.shape = -1; if (left.length) l.shapes = left; else delete l.shapes; }
}
/* The level got bigger or smaller in front of a line. n < 0 takes lines away. */
function shiftPlaced(l, k, at, n) {
  const i = k === "x" ? 0 : 1, size = k === "x" ? "w" : "h";
  l.shapes = (l.shapes || []).filter(it => {
    if (it[k] + it[size] <= at) return true;                  // before the line: stays
    if (it[k] < (n < 0 ? at - n : at)) return false;          // the line goes through it
    it[k] += n; it.r[i] += n; for (const q of it.had || []) { q[1 + i] += n; q[3 + i] += n; } return true;
  });
  if (!l.shapes.length) delete l.shapes;
}
/* New numbers for the tiles that are remembered. */
function remapPlaced(l, f, only) {
  for (const it of l.shapes || []) for (const k of only || ["under", "put"]) it[k] = it[k].map((v, i) => i % 2 ? Math.max(0, f(v)) : v);
}
/* Tiles of shapes that nothing uses any more. Their places can be used again. */
function freeShapeTiles(keep) {
  const used = new Set(keep);
  remap("tiles", v => { used.add(v); return v; });
  for (const b of [lv.brush, lv.clip]) for (const v of [...b?.tiles || [], ...!b?.block && b?.cells || []]) used.add(v);
  return P.tiles.map((t, i) => i).filter(i => i && !used.has(i) && /^Shape /.test(P.tiles[i].role || ""));
}

/* The block a remembered shape is made of (a promise). A box needs none. */
async function placedBlock(it) {
  if (it.kind === "box") { await needTheme(it.theme); return it; }
  if (it.kind === "shape") return P.shapes?.[it.code] ? shapeBlock(it.theme, P.shapes[it.code]) : null;
  if (!blockSet(it.theme)) await blockQueue;
  return blockName(it.theme, it.name) || null;
}
/* Ground, water, path or floor in one cell. */
function paintLand(g, b, cx, cy) {
  const r = themeRoles(b.theme);
  if (b.fam.length === 1) { const now = P.tiles[g.at(cx, cy)]; if (now?.theme === b.theme && family(now) === b.fam) return; const v = versions(r, b.fam + "15"); g.set(cx, cy, v[(cx + 3 * cy) % v.length]); }
  else g.set(cx, cy, b.fam === "floor" && r.floor2 !== undefined && hasLines(b.theme) && cx >> 2 & 1 ? r.floor2 : r[b.fam]);
}
function layBox(l, b, x, y, w, hh, item) {
  const g = Object.assign(grid(l.map, l.w, l.h), {room: isRoom(l)}), before = l.map.slice();
  w = Math.min(w, l.w - x); hh = Math.min(hh, l.h - y);
  const done = startPlaced(l, x, y, w, hh, item);
  for (let j = y; j < y + hh; j++) for (let i = x; i < x + w; i++) paintLand(g, b, i, j);
  edgeArea(g, x, y, x + w - 1, y + hh - 1, lv.grass, before);
  return done({kind: "box", theme: b.theme, fam: b.fam});
}

/* -- lifting: the shape goes, and what the user put on it is kept for the new place -- */
function liftPlaced(l, it, block) {
  const g = Object.assign(grid(l.map, l.w, l.h), {room: isRoom(l)}), under = unpackRow(it.under), put = unpackRow(it.put), other = new Map(), groups = [];
  for (let y = 0; y < l.h; y++) for (let x = it.r[0]; x < it.r[0] + it.r[2]; x++) {
    if (!g.in(x, y)) continue;
    if (sameLand(placedCell(it, put, x, y), g.at(x, y))) g.set(x, y, placedCell(it, under, x, y));
    else if (x >= it.x && x < it.x + it.w) other.set(x + "," + y, [x, y, g.at(x, y)]);
  }
  for (const [key, first] of other) {                          // things made of tiles hang together
    if (!other.delete(key)) continue;
    const cells = [first];
    for (let n = 0; n < cells.length; n++) for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) { const k = cells[n][0] + i + "," + (cells[n][1] + j), q = other.get(k); if (q) { other.delete(k); cells.push(q); } }
    const low = Math.max(...cells.map(c => c[1])), high = Math.min(...cells.map(c => c[1]));
    if (low < it.y - 1 || high >= it.y + it.h) continue;       // far above or below: stays where it is
    const foot = cells.filter(c => c[1] === low).find(([x]) => ["solid", "slope", "ice", "boost"].includes(P.tiles[placedCell(it, put, x, low + 1)]?.type));
    groups.push({cells, low, high, foot});
  }
  for (const c of groups) for (const [x, y] of c.cells) g.set(x, y, placedCell(it, under, x, y));
  for (const x of [it.x, it.x + it.w]) edgeArea(g, x, 0, x - 1, l.h - 1);
  edgeArea(g, it.x, it.y, it.x + it.w - 1, it.y + it.h - 1);
  return groups;
}
/* Takes the things out of the level that belong to a shape: those on it that were not there before it. The ones that were go back to
   their old places. Two of a kind can share a place, so each is counted once. The answer: [{t, x, y (from the corner of the shape), stood}]. */
function holdThings(l, it) {
  const was = new Map(), g = grid(l.map, l.w, l.h), side = l.mode === "platformer";
  for (const q of it.had || []) { const t = l.things.find(t => !was.has(t) && t.o === q[0] && t.x === q[3] && t.y === q[4]); if (t) was.set(t, q); }
  const own = l.things.filter(t => !was.has(t) && t.x >= it.x && t.x < it.x + it.w && t.y >= it.y - 4 && t.y < it.y + it.h)
    .map(t => ({t, x: t.x - it.x, y: t.y - it.y, stood: side && firmAt(g, t.x, t.y + 1) && !solidAt(g, t.x, t.y)}));
  for (const [t, q] of was) [, t.x, t.y] = q;
  l.things = l.things.filter(t => !own.some(m => m.t === t));
  return own;
}
/* The empty columns a shape once added at the right end go when it is not there any more. */
function trimLevel(l, it) {
  let n = 0;
  while (n < (it.more || 0) && l.w - n > 20) { const x = l.w - n - 1; let free = !l.things.some(t => t.x === x) && !l.shapes.some(q => q !== it && q.x + q.w > x); for (let y = 0; free && y < l.h; y++) free = !l.map[y * l.w + x]; if (!free) break; n++; }
  if (n) { l.map = l.map.filter((v, i) => i % l.w < l.w - n); l.w -= n; }
  it.more = 0;
}
/* From an old place to the new one: a line between points, and the same distance outside them. */
function along(knots, v) {
  const last = knots[knots.length - 1];
  if (v >= last[0]) return v - last[0] + last[1];
  for (let i = knots.length - 1; i > 0; i--) { const [a, p] = knots[i - 1], [b, q] = knots[i]; if (v >= a && b > a) return p + (v - a) * (q - p) / (b - a); }
  return v;
}
const cellAlong = (knots, v) => Math.round(along(knots, v + .5) - .5);

/* Moves, stretches, mirrors or removes (to = null) a remembered shape. to = {x, y, w, h, shape, name, X, Y, flip}: X and Y are the points
   that tell where the inside goes. Shapes laid later on the same columns are lifted first and laid down again afterwards. */
async function changePlaced(l, it, to) {
  if (shapeBusy) return false;
  shapeBusy = true;
  const list = l.shapes, group = [it], near = (a, b) => a.r[0] < b.r[0] + b.r[2] && b.r[0] < a.r[0] + a.r[2];
  for (const q of list.slice(list.indexOf(it) + 1)) if (group.some(a => near(a, q))) group.push(q);
  let save = null;
  try {
    const now = new Map(), next = to && (it.kind === "box" ? it : to.shape ? await shapeBlock(it.theme, to.shape) : to.name ? blockName(it.theme, to.name) : await placedBlock(it));
    for (const q of group) if (q !== it) now.set(q, await placedBlock(q));
    if (to && !next || [...now.values()].some(b => !b)) { toast("This shape can't be made in the look of the level."); return false; }
    if (!P.levels.includes(l) || l.shapes !== list) return false;
    save = {l: clone(l), tiles: clone(P.tiles), shapes: clone(P.shapes || {}), y: lv.y};
    const old = {x: it.x, y: it.y, w: it.w, h: it.h, code: it.code}, side = l.mode === "platformer", all = l.things, kept = new Map(), held = new Map();
    for (const q of group.slice().reverse()) { held.set(q, holdThings(l, q)); kept.set(q, liftPlaced(l, q)); }
    const mine = held.get(it), put = things => { const now = new Set([...l.things, ...things]); l.things = all.filter(t => now.has(t)); };   // in the order they had
    trimLevel(l, it);
    const back = (q, groups, X, Y, dx, dy, flip) => {          // what the user had put on it
      const g = Object.assign(grid(l.map, l.w, l.h), {room: isRoom(l)});
      for (const c of groups) {
        const xs = c.cells.map(p => p[0]), mid = (Math.min(...xs) + Math.max(...xs)) / 2 - dx, foot = c.foot ? c.foot[0] - dx : Math.round(mid);
        const turn = v => flip ? flip - 1 - v : v, mx = Math.round(along(X, mid + .5) - .5 - mid), at = turn(foot + mx) + q.x;
        let my = c.foot ? cellAlong(Y, c.low + 1 - dy) - (c.low + 1 - dy) : cellAlong(Y, Math.round((c.low + c.high) / 2) - dy) - (Math.round((c.low + c.high) / 2) - dy);
        if (c.foot) { const y = groundNear(g, at, c.low + 1 - dy + my + q.y); if (y !== null) my = y - q.y - (c.low + 1 - dy); }
        for (const [x, y, v] of c.cells) g.set(turn(x - dx + mx) + q.x, y - dy + my + q.y, flip && v ? flipTile(v) : v);
        const a = Math.min(...xs) - dx + mx + q.x, b = Math.max(...xs) - dx + mx + q.x;
        edgeArea(g, Math.min(a, b), c.high - dy + my + q.y, Math.max(a, b), c.low - dy + my + q.y);
      }
    };
    const lay = (q, b, x, y) => q.kind === "box" ? layBox(l, q, x, y, q.w, q.h, q) : putBlock(l, b, x, y, {item: q, bare: true});
    const same = q => [[[0, 0], [q.w, q.w]], [[0, 0], [q.h, q.h]]];
    for (const q of group) if (q !== it) {
      const from = [q.x, q.y];
      if (!lay(q, now.get(q), q.x, q.y)) throw 0;
      back(q, kept.get(q), ...same(q), ...from);
      for (const m of held.get(q)) { m.t.x = q.x + m.x; m.t.y = q.y + m.y; }
      put(held.get(q).map(m => m.t));
    }
    list.splice(list.indexOf(it), 1);
    if (!to) {
      if (!list.length) delete l.shapes;
      const g = grid(l.map, l.w, l.h), stay = mine.filter(m => P.objects[m.t.o]?.kind === "player");
      put(stay.map(m => m.t));
      for (const {t, stood} of stay) { t.x = Math.min(t.x, l.w - 1); while (t.y > 0 && solidAt(g, t.x, t.y)) t.y--; if (stood) for (let y = t.y; y < l.h - 1; y++) if (firmAt(g, t.x, y + 1)) { t.y = y; break; } }
    } else {
      it.under = it.put = []; list.push(it);
      const X = to.X || [[0, 0], [old.w, to.w]], Y = to.Y || [[0, 0], [old.h, to.h]];
      Object.assign(it, {w: to.w, h: to.h});
      const spare = freeShapeTiles([...kept.values()].flatMap(c => c.flatMap(q => q.cells.map(p => p[2]))));
      if (next.set) next.spare = spare;
      const ok = lay(it, next, to.x, to.y); delete next.spare;
      if (!ok) throw 0;
      put(mine.map(m => m.t));
      back(it, kept.get(it), X, Y, old.x, old.y, to.flip && to.w);
      const g = grid(l.map, l.w, l.h);
      for (const m of mine) {
        let x = cellAlong(X, m.x), y = cellAlong(Y, m.y); if (to.flip) x = to.w - 1 - x;
        x = clamp(x + it.x, 0, l.w - 1); y = clamp(y + it.y, 0, l.h - 1);
        if (m.stood) { const row = groundNear(g, x, y + 1); if (row !== null) y = row - 1; }
        while (side && y > 0 && solidAt(g, x, y)) y--;
        m.t.x = x; m.t.y = y;
      }
    }
    if (old.code && !P.levels.some(q => q.shapes?.some(s => s.code === old.code))) { const mark = "Shape " + old.code + " "; if (!P.tiles.some((t, i) => t.role?.startsWith(mark))) delete P.shapes[old.code]; }
    const free = new Set(freeShapeTiles([])); while (free.has(P.tiles.length - 1)) P.tiles.pop();
    roles = null; lv.shape = to ? l.shapes.indexOf(it) : -1; lv.weak = null;
    return true;
  } catch (e) {
    if (save) { Object.keys(l).forEach(k => delete l[k]); Object.assign(l, save.l); P.tiles = save.tiles; P.shapes = save.shapes; lv.y = save.y; roles = null; }
    if (e) oops(e);
    return false;
  } finally { shapeBusy = false; }
}
/* The row where one stands in a column, closest to a wanted one. */
function groundNear(g, x, y) {
  for (let d = 0; d < g.h; d++) for (const k of [y - d, y + d]) if (k > 0 && k < g.h && firmAt(g, x, k) && !solidAt(g, x, k - 1)) return k;
  return null;
}
