"use strict";
/* The handles round a remembered shape (placed.js): move, stretch, mirror, remove. The level view asks here before its own tools. */
const GRIPS = ["tl", "t", "tr", "r", "br", "b", "bl", "l"];
const shapeNow = l => lv.shape >= 0 && lv.thing < 0 && !lv.area ? l.shapes?.[lv.shape] : null;
const placedName = it => it.kind === "box" ? {g: "Ground", w: "Water", p: "Path", m: "Cliff", l: "Lines", floor: "Floor", grass: "Grass"}[it.fam] || "Box" : it.name || "Shape";

/* The row of the ground line that stays level: at the left edge, or at the right one when the shape is mirrored. */
const baseOf = it => (it.right ? it.out : it.inn) || 0;
/* How small and big a drawn shape can get: loops must stay loops. */
function stretchRoom(it) {
  const s = P.shapes?.[it.code], rings = (s?.steps || []).filter(t => t.do === "loop").map(t => t.r), low = it.kind === "shape" && s ? it.h - s.h : 0, inn = baseOf(it);
  if (it.kind !== "shape" || !s) return {low, inn};
  const rx = Math.min(...rings.map(r => r[0])), ry = Math.min(...rings.map(r => r[1])), top = Math.max(...rings.map(r => r[1]));
  return {low, inn, w: [rings.length ? Math.ceil(it.w * 40 / rx) : 4, 60], inns: rings.length ? [Math.ceil(inn * 40 / ry), Math.floor(inn * 160 / top)] : [2, 38], up: inn > 2, down: s.h - inn > (rings.length ? 6 : 3)};
}
function sidesOf(it) {
  if (it.kind === "box") return GRIPS;
  if (it.kind !== "shape") return [];
  const q = stretchRoom(it);
  return GRIPS.filter(s => (!s.includes("t") || q.up) && (!s.includes("b") || q.down));
}
/* The new frame when a side is pulled that many tiles. d = how much the ground line goes down inside it. */
function stretchFrame(l, it, side, dx, dy) {
  let {x, y, w, h: hh} = it, d = 0;
  if (side === "move") return {x: clamp(x + dx, 0, l.w - 1), y: it.kind === "box" ? clamp(y + dy, 0, l.h - 1) : clamp(y + dy, 1 - it.h, l.h - 1), w, h: hh, d};
  const q = stretchRoom(it), box = it.kind === "box";
  if (side.includes("l")) w = clamp(w - dx, box ? 1 : q.w[0], box ? x + w : Math.min(q.w[1], x + w));
  if (side.includes("r")) w = clamp(w + dx, box ? 1 : q.w[0], box ? l.w - x : q.w[1]);
  if (!box) { const most = Math.floor(1200 / w) - (hh - q.low); if (side.includes("t")) d = clamp(-dy, q.inns[0] - q.inn, Math.max(0, Math.min(q.inns[1] - q.inn, 40 - (hh - q.low), most))); hh += d; if (side.includes("b")) hh = clamp(hh + dy, q.inn + d + 2 + q.low, Math.max(it.h + d, Math.min(40, Math.floor(1200 / w)) + q.low)); if ((hh - q.low) * w > 1200) w = Math.floor(1200 / (hh - q.low)); y -= d; }
  else { if (side.includes("t")) { hh = clamp(hh - dy, 1, y + hh); y = it.y + it.h - hh; } if (side.includes("b")) hh = clamp(hh + dy, 1, l.h - y); }
  if (side.includes("l")) x = it.x + it.w - w;
  return {x, y, w, h: hh, d};
}
/* The drawing with other measures. The ground line at the left edge moves by whole tiles, so that it still fits the level. */
function stretchSpec(it, f) {
  const s = P.shapes[it.code], low = it.h - s.h, W = s.w * 16, edge = baseOf(it) * 16, side = it.right ? W : 0;
  let G = edge;
  for (const t of s.steps) if (t.as === "ground") { const p = t.pts.reduce((a, b) => Math.abs(b[0] - side) < Math.abs(a[0] - side) ? b : a); if (Math.abs(p[1] - edge) <= 8) { G = p[1]; break; } }
  const X = [[0, 0], [W, f.w * 16]], Y = [[0, 0], [G, G + f.d * 16], [s.h * 16, (f.h - low) * 16]].filter((q, i, a) => !i || q[0] > a[i - 1][0]);
  const fx = v => Math.round(along(X, v)), fy = v => Math.round(along(Y, v)), out = {...s, w: f.w, h: f.h - low};
  out.steps = s.steps.map(t => {
    const [cx, cy] = t.pts[0];
    if (t.do === "loop") {
      const ry = clamp(Math.round((fy(cy + t.r[1]) - fy(cy - t.r[1])) / 2), 40, 160), rx = Math.round(clamp(clamp(t.r[0] * f.w / s.w, ry / 1.6, ry * 1.6), 40, 160));
      return {...t, pts: [[fx(cx), fy(cy + t.r[1]) - ry]], r: [rx, ry]};
    }
    if (t.as === "round") { const a = [fx(cx - t.r[0]), fx(cx + t.r[0])], b = [fy(cy - t.r[1]), fy(cy + t.r[1])]; return {...t, pts: [[a[0] + a[1] >> 1, b[0] + b[1] >> 1]], r: [clamp(a[1] - a[0] >> 1, 4, 500), clamp(b[1] - b[0] >> 1, 4, 500)]}; }
    return {...t, pts: t.pts.map(([x, y]) => [clamp(fx(x), -400, 1400), clamp(fy(y), -400, 1100)])};
  });
  const spot = ([x, y]) => [clamp(Math.round(along(X, x * 16 + 8) / 16 - .5), 0, f.w - 1), clamp(Math.round(along(Y, y * 16 + 8) / 16 - .5), 0, f.h - low - 1)];
  if (s.coins) out.coins = s.coins.map(spot);
  if (s.things) out.things = s.things.map(([id, ...p]) => [id, ...spot(p)]);
  if (s.pads) { const all = new Set(); for (const [x, y] of s.pads) for (let i = Math.round(along(X, x * 16) / 16); i < Math.max(1 + Math.round(along(X, x * 16) / 16), Math.round(along(X, x * 16 + 16) / 16)); i++) if (i < f.w) all.add(i + "," + Math.round(along(Y, y * 16) / 16)); out.pads = [...all].slice(0, 40).map(q => q.split(",").map(Number)); }
  return {spec: out, X: X.map(q => q.map(v => v / 16)), Y: Y.map(q => q.map(v => v / 16))};
}
async function finishStretch(l, it, side, f) {
  if (f.x === it.x && f.y === it.y && f.w === it.w && f.h === it.h) return;
  const to = {x: f.x, y: f.y, w: f.w, h: f.h};
  if (side !== "move" && it.kind === "shape") {
    const q = stretchSpec(it, f), b = await shapeBlock(it.theme, q.spec).catch(e => { oops(e); return null; });
    if (!b) return;
    Object.assign(to, {shape: b.shape, X: q.X, Y: q.Y, h: b.h, y: it.y + baseOf(it) - (it.right ? b.out : b.inn)});      // the ground beside it stays level
  }
  if (await changePlaced(l, it, to)) { commit(); render(); }
}
async function dropPlaced(l, it) { if (await changePlaced(l, it, null)) { commit(); render(); } }
async function mirrorPlaced(l, it) {
  const to = {x: it.x, y: it.y, w: it.w, h: it.h, flip: true};
  if (it.kind === "block") { const b = await placedBlock(it); if (!b?.mirror) return toast("This block has no mirrored twin."); const o = blockName(it.theme, b.mirror); if (!o) return; Object.assign(to, {name: o.name, w: o.w, h: o.h, y: it.y + it.inn - o.inn}); }
  if (it.kind === "shape") { const b = await shapeBlock(it.theme, flipShape(P.shapes[it.code])).catch(() => null); if (!b) return; to.shape = b.shape; }
  if (await changePlaced(l, it, to)) { if (it.kind === "shape" && it.right) delete it.right; else if (it.kind === "shape") it.right = 1; commit(); render(); }
}
/* One tile more or less, from the buttons and arrows. Quick presses are put together while a step is on its way. */
let nudges = null;
async function nudgeShape(l, side, dx, dy) {
  if (nudges) return void nudges.push([side, dx, dy]);
  nudges = [[side, dx, dy]];
  try {
    while (nudges.length) {
      const it = shapeNow(l); if (!it) break;
      const [s, ...d] = nudges.shift();
      while (nudges[0]?.[0] === s) { const q = nudges.shift(); d[0] += q[1]; d[1] += q[2]; }
      const f = stretchFrame(l, it, s, ...d);
      if (s !== "move" && f.w === it.w && f.h === it.h && (d[0] || d[1])) toast("It can't be stretched further that way.");
      else await finishStretch(l, it, s, f);
    }
  } finally { nudges = null; }
}

function shapeBar(l) {
  const it = shapeNow(l); if (!it) return "";
  const sides = sidesOf(it), two = (t, a, b) => h("span", {class: "row"}, t, btn("−", a, {class: "small", "aria-label": t + " less"}), btn("+", b, {class: "small", "aria-label": t + " more"}));
  return h("div", {class: "pop shapebar"}, h("b", {}, placedName(it)), sides.includes("r") ? two("Width", () => nudgeShape(l, "r", -1, 0), () => nudgeShape(l, "r", 1, 0)) : "",
    sides.includes("t") ? two("Height", () => nudgeShape(l, "t", 0, 1), () => nudgeShape(l, "t", 0, -1)) : sides.includes("b") ? two("Depth", () => nudgeShape(l, "b", 0, -1), () => nudgeShape(l, "b", 0, 1)) : "",
    it.kind !== "box" ? btn("Mirror", () => mirrorPlaced(l, it), {class: "small", title: "M"}) : "",
    it.kind === "shape" ? btn("Draw on a copy …", () => shapeMaker(it.theme, P.shapes[it.code]), {class: "small", help: "Opens the shape in the shape maker. Save it there and it is under My shapes."}) : "",
    btn("Remove", () => dropPlaced(l, it), {class: "small", title: "Delete"}), btn("Done", () => { lv.shape = -1; render(); }, {class: "small go", title: "Esc"}));
}

/* What the level view uses: places are in pixels of the level, z is how big it is shown. */
function shapeHands(l, onBack, later) {
  let act = null, wait = null;
  const top = c => { const s = l.shapes || []; for (let i = s.length - 1; i >= 0; i--) if (c[0] >= s[i].x && c[0] < s[i].x + s[i].w && c[1] >= s[i].y && c[1] < s[i].y + s[i].h) return i; return -1; };
  const tag = (it, z) => [it.x * 16, Math.max(0, it.y * 16 - 18 / z), (placedName(it).length * 7 + 26) / z, 18 / z];
  const tagAt = (px, py, z) => { const s = l.shapes || []; for (let i = s.length - 1; i >= 0; i--) if (s[i].kind !== "box" && i !== lv.shape) { const [a, b, w, hh] = tag(s[i], z); if (px >= a && py >= b && px < a + w && py < b + hh) return i; } return -1; };
  const spots = (f, sides) => sides.map(s => [s, (f.x + (s.includes("l") ? 0 : s.includes("r") ? f.w : f.w / 2)) * 16, (f.y + (s.includes("t") ? 0 : s.includes("b") ? f.h : f.h / 2)) * 16]);
  const handAt = (it, px, py, z) => spots(it, sidesOf(it)).find(([, a, b]) => Math.abs(px - a) <= 9 / z && Math.abs(py - b) <= 9 / z)?.[0];
  const within = (it, c) => c[0] >= it.x && c[0] < it.x + it.w && c[1] >= it.y && c[1] < it.y + it.h;
  const pic = (cells, w) => { const c = h("canvas", {width: w * 16, height: Math.max(1, cells.length / w) * 16}), x = c.getContext("2d"); cells.forEach((v, i) => { if (v > 0) x.drawImage(placedPic(v, cells[i - w], i % w, Math.floor(i / w)), i % w * 16, Math.floor(i / w) * 16); }); return c; };
  return {
    busy: () => !!act,
    /* true = the click was for a shape; "off" = a shape was let go, and the tool goes on */
    down(m, z, select) {
      if (onBack || shapeBusy) return shapeBusy;
      const it = shapeNow(l), side = it && handAt(it, m.px, m.py, z);
      if (it && (side || within(it, m.c) && m.t < 0)) {
        const put = unpackRow(it.put), cells = []; for (let j = 0; j < it.h; j++) for (let i = 0; i < it.w; i++) cells.push(placedCell(it, put, it.x + i, it.y + j));
        act = {it, side: side || "move", from: m.c, f: stretchFrame(l, it, "move", 0, 0), old: pic(cells, it.w)}; return true;
      }
      const n = tagAt(m.px, m.py, z), k = n >= 0 ? n : select && m.t < 0 ? top(m.c) : -1;
      if (k >= 0) { lv.shape = k; lv.thing = -1; lv.area = null; render(); return true; }
      if (it) { lv.shape = -1; return "off"; }
      return false;
    },
    move(m, z) {
      if (!act) return false;
      act.f = stretchFrame(l, act.it, act.side, m.c[0] - act.from[0], m.c[1] - act.from[1]);
      if (act.side !== "move" && act.it.kind === "shape") {     // the real picture comes as soon as the server has drawn it
        const f = act.f, key = f.w + "," + f.h + "," + f.d;
        const ask = () => { const a = act; if (!a || wait) return; const g = a.f, k = g.w + "," + g.h + "," + g.d; if (a.key === k) return; wait = shapeBlock(a.it.theme, stretchSpec(a.it, g).spec).then(b => { a.key = k; a.real = blockThumb(b, 1e6); later(); }, () => { a.key = k; }).finally(() => { wait = null; ask(); }); };
        if (act.key !== key) ask();
      }
      return true;
    },
    up() { const a = act; act = null; if (!a) return false; later(); finishStretch(l, a.it, a.side, a.f); return true; },
    cancel() { act = null; },
    cursor(m, z) {
      const it = shapeNow(l), s = act?.side || it && handAt(it, m.px, m.py, z);
      if (s && s !== "move") return {t: "ns", b: "ns", l: "ew", r: "ew", tl: "nwse", br: "nwse", tr: "nesw", bl: "nesw"}[s] + "-resize";
      return s || it && m.t < 0 && within(it, m.c) ? "move" : tagAt(m.px, m.py, z) >= 0 ? "pointer" : "";
    },
    draw(x, ox, oy, z, hover, frame, label, select) {
      if (onBack) return;
      const S = 16 * z, it = shapeNow(l), show = i => {
        const q = l.shapes[i], [a, b, w, hh] = tag(q, z);
        frame(ox + q.x * S, oy + q.y * S, q.w * S, q.h * S, "#ffd24a");
        if (q.kind === "box") return;
        x.fillStyle = "#ffd24a"; x.fillRect(ox + a * z, oy + b * z, w * z, hh * z); x.fillStyle = "#1a1c22"; x.font = "12px system-ui"; x.fillText("✥ " + placedName(q), ox + a * z + 5, oy + b * z + 13);
      };
      if (hover && !act) { const t = tagAt(hover.px, hover.py, z), n = t >= 0 ? t : top(hover.c); if (n >= 0 && n !== lv.shape && (l.shapes[n].kind !== "box" || select)) show(n); }
      if (!it) return;
      const f = act?.f || it;
      if (act) { const p = act.key === f.w + "," + f.h + "," + f.d ? act.real : act.old; x.globalAlpha = .7; if (p) x.drawImage(p, ox + f.x * S, oy + f.y * S, f.w * S, f.h * S); x.globalAlpha = 1; }
      frame(ox + f.x * S, oy + f.y * S, f.w * S, f.h * S, "#ffd24a");
      if (act) label(`${f.w} × ${f.h}`, ox + f.x * S + 4, oy + f.y * S - 8, "#ffd24a");
      for (const [, a, b] of spots(f, sidesOf(it))) { x.fillStyle = "#1a1c22"; x.fillRect(ox + a * z - 6, oy + b * z - 6, 12, 12); x.fillStyle = "#ffd24a"; x.fillRect(ox + a * z - 4, oy + b * z - 4, 8, 8); }
    },
  };
}
