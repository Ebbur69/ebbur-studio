"use strict";
/* The window where shapes of ground are drawn. The picture comes from the server a moment after every change (see shapes.js). */
const SHAPE_TOOLS = [["Move", "Drag the points of the marked step. Click a line to mark it."], ["Ground", "Click points for the surface. Everything below it is ground. Double-click ends."], ["Area", "Click the corners of a solid form. Double-click ends."],
  ["Road", "Click points for a road in the air. Double-click ends."], ["Block", "Drag from the middle for a round lump of ground."], ["Tunnel", "Click points for a tunnel through the ground. Double-click ends."], ["Hole", "Drag from the middle for a round hole."],
  ["Cut", "Click the corners of what is to go. Double-click ends."], ["Loop", "Drag upwards from where the loop stands on the ground."], ["Coin", "Click where coins go. Click again to remove."], ["Speed pad", "Click on flat ground."], ["Spring", "Click above the ground."], ["Spikes", "Click above the ground."]];
const SHAPE_STEP = {Ground: ["add", "ground"], Area: ["add", "area"], Road: ["add", "road"], Tunnel: ["cut", "road"], Cut: ["cut", "area"], Block: ["add", "round"], Hole: ["cut", "round"], Loop: ["loop"]};
const stepName = s => s.do === "loop" ? "Loop" : (Object.entries(SHAPE_STEP).find(([, q]) => q[0] === s.do && q[1] === s.as) || ["Cut above a line"])[0];
const RINGS = ["Temple", "Stone gate", "Bronze", "Roller coaster", "Girders", "Copper tower"];   // rings.py NAMES
const SHAPE_THINGS = {Spring: "spring", Spikes: "spikes"};

function shapeMaker(theme, shape, id) {
  let S = clone(shape || {name: "My shape", w: 28, h: 16, steps: [{do: "add", as: "ground", pts: [[-32, 208], [480, 208]]}]});
  let tool = shape ? "Move" : "Ground", mark = shape ? S.steps.length - 1 : 0, draw = null, grab = null, block = null, turn = 0, timer = 0, free = false, saved = JSON.stringify(S);
  const past = [], view = h("canvas", {class: "shapeview", tabIndex: 0}), side = h("div", {class: "shapeside"}), bar = h("div", {class: "row shapetools"}), say = h("p", {class: "note", role: "status"}), hint = h("p", {class: "note"});
  const size = () => Math.min(760 / (S.w * 16), 470 / (S.h * 16), 3);
  const remember = () => { const now = JSON.stringify(S); if (past[past.length - 1] !== now) past.push(now); if (past.length > 100) past.shift(); };
  const changed = () => { paint(); panel(); clearTimeout(timer); timer = setTimeout(ask, 180); };
  async function ask() {
    const n = ++turn;
    try { const b = await shapeBlock(theme, clone(S)); if (n !== turn) return; block = b; say.className = b.notes.length ? "warn" : "note"; say.textContent = b.notes.join(" ") || `Takes ${b.part} % of the picture memory of a level.`; }
    catch (e) { if (n !== turn) return; say.className = "warn"; say.textContent = e.message; }
    paint();
  }
  const soft = pts => {                                      // the same curve as shapespec.py
    if (pts.length < 3) return pts;
    const q = [pts[0], ...pts, pts[pts.length - 1]], out = [];
    for (let i = 0; i + 3 < q.length; i++) for (let k = 0; k < 12; k++) { const t = k / 12, [a, b, c, d] = q.slice(i, i + 4); out.push([0, 1].map(j => .5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t ** 3))); }
    return [...out, pts[pts.length - 1]];
  };
  const trace = (x, s) => {
    x.beginPath();
    if (s.r?.length === 2) x.ellipse(s.pts[0][0], s.pts[0][1], Math.max(1, s.r[0]), Math.max(1, s.r[1]), 0, 0, 7);
    else (s.soft ? soft(s.pts) : s.pts).forEach((p, i) => i ? x.lineTo(...p) : x.moveTo(...p));
    if (s.as === "area" && !s.open) x.closePath();
  };
  function paint() {
    const z = size(), w = S.w * 16, hh = S.h * 16;
    view.width = Math.round(w * z); view.height = Math.round(hh * z);
    const x = view.getContext("2d"); x.imageSmoothingEnabled = false; x.scale(z, z);
    x.fillStyle = "#6f9fd8"; x.fillRect(0, 0, w, hh);
    if (block) block.cells.forEach((v, i) => { if (v >= 0 && i < S.w * S.h && block.w === S.w) x.drawImage(blockPic(block, i, 0, 0), i % block.w * 16, Math.floor(i / block.w) * 16); });
    x.lineWidth = 1 / z; x.strokeStyle = "#0003"; x.beginPath();
    for (let i = 1; i < S.w; i++) { x.moveTo(i * 16, 0); x.lineTo(i * 16, hh); }
    for (let i = 1; i < S.h; i++) { x.moveTo(0, i * 16); x.lineTo(w, i * 16); }
    x.stroke();
    const spots = (list, c, t) => (list || []).forEach(([a, b]) => { x.fillStyle = c; x.beginPath(); x.arc(a * 16 + 8, b * 16 + 8, 6, 0, 7); x.fill(); x.fillStyle = "#000"; x.font = "bold 9px sans-serif"; x.textAlign = "center"; x.fillText(t, a * 16 + 8, b * 16 + 11); });
    spots(S.coins, "#ffd84d", "c"); spots(S.pads, "#ff9d3a", "»"); spots((S.things || []).filter(t => t[0] !== "spikes").map(t => t.slice(1)), "#ff7bb0", "s"); spots((S.things || []).filter(t => t[0] === "spikes").map(t => t.slice(1)), "#fff", "^");
    const s = draw || S.steps[mark];
    if (!s) return;
    for (const [c, n] of [["#000", 4], ["#ffe14d", 2]]) { x.strokeStyle = c; x.lineWidth = n / z; trace(x, s); x.stroke(); }
    if (!draw || draw.pts.length) for (const [px, py] of handles(s)) { x.fillStyle = "#fff"; x.strokeStyle = "#000"; x.lineWidth = 1.5 / z; x.beginPath(); x.arc(px, py, 5 / z, 0, 7); x.fill(); x.stroke(); }
  }
  /* The points that can be dragged: of a round also its right and lower edge. */
  const handles = s => s.r?.length === 2 ? [s.pts[0], [s.pts[0][0] + s.r[0], s.pts[0][1]], [s.pts[0][0], s.pts[0][1] + s.r[1]]] : s.pts;
  const least = s => s.do === "loop" ? 40 : 4, round = (v, low, high) => clamp(Math.round(v), low, high);
  const at = e => { const r = view.getBoundingClientRect(), g = e.altKey ? 1 : 8; return [e.clientX - r.left, e.clientY - r.top].map(v => Math.round(v / size() / g) * g); };
  const cell = p => [clamp(Math.floor(p[0] / 16), 0, S.w - 1), clamp(Math.floor(p[1] / 16), 0, S.h - 1)];
  const near = (p, q, d = 9) => Math.hypot(p[0] - q[0], p[1] - q[1]) < d / size();
  const raw = e => { const r = view.getBoundingClientRect(); return [(e.clientX - r.left) / size(), (e.clientY - r.top) / size()]; };
  function hit(p) {                                          // the topmost step whose line is under the pointer
    const x = view.getContext("2d");
    for (let i = S.steps.length - 1; i >= 0; i--) { trace(x, S.steps[i]); x.lineWidth = 12 / size(); if (x.isPointInStroke(p[0] * size(), p[1] * size())) return i; }
    return -1;
  }
  function end() {
    if (!draw) return;
    const s = draw, few = s.as === "area" ? 3 : 2; draw = null;
    delete s.open;
    if (s.pts.length < few) { paint(); return toast("That needs more points."); }
    if (s.as === "ground" && s.pts[0][0] > s.pts[s.pts.length - 1][0]) s.pts.reverse();
    remember(); S.steps.push(s); mark = S.steps.length - 1; changed();
  }
  view.onpointerdown = e => {
    if (e.button) return;
    view.focus(); view.setPointerCapture(e.pointerId);
    const p = at(e), q = SHAPE_STEP[tool];
    if (tool === "Move") {
      const s = S.steps[mark], k = s ? handles(s).findIndex(v => near(v, raw(e))) : -1;
      if (k >= 0) { remember(); grab = {k, s}; return; }
      const n = hit(raw(e)); if (n < 0) return;
      mark = n; remember(); grab = {s: S.steps[n], from: p, was: clone(S.steps[n].pts)}; panel(); return paint();
    }
    if (!q) {
      const c = cell(raw(e)), key = tool === "Coin" ? "coins" : tool === "Speed pad" ? "pads" : "things", put = key === "things" ? [SHAPE_THINGS[tool], ...c] : c, list = S[key] = S[key] || [], n = list.findIndex(v => v.join() === put.join());
      remember(); if (n >= 0) list.splice(n, 1); else if (list.length < (key === "things" ? 20 : 40)) list.push(put); return changed();
    }
    if (q[0] === "loop" || q[1] === "round") { grab = {round: true, p}; draw = {do: q[0], ...(q[1] ? {as: q[1]} : {rock: true}), pts: [tool === "Loop" ? [p[0], p[1] - 64] : p], r: tool === "Loop" ? [64, 64] : [32, 32]}; return paint(); }
    if (!draw) draw = {do: q[0], as: q[1], pts: [], open: true, ...(free || tool === "Tunnel" || tool === "Road" ? {soft: true} : {}), ...(q[1] === "road" ? {r: [tool === "Road" ? 40 : 72]} : {})};
    const l = draw.pts[draw.pts.length - 1];
    if (!l || !near(l, p, 4)) draw.pts.push(p);
    paint();
  };
  view.onpointermove = e => {
    if (!grab) return;
    const p = at(e);
    if (grab.round) {
      const s = draw, dx = Math.abs(p[0] - grab.p[0]), dy = Math.abs(p[1] - grab.p[1]);
      if (Math.max(dx, dy) < 8) return;
      if (tool === "Loop") { const ry = round((grab.p[1] - p[1]) / 2, 40, 160); s.r = [dx > 40 ? round(dx, 40, 160) : ry, ry]; s.pts = [[grab.p[0], grab.p[1] - ry]]; }
      else s.r = [round(dx < 8 ? dy : dx, 4, 500), round(dy < 8 ? dx : dy, 4, 500)];
    } else if (grab.from) grab.s.pts = grab.was.map(([a, b]) => [round(a + p[0] - grab.from[0], -400, 1400), round(b + p[1] - grab.from[1], -400, 1100)]);
    else if (grab.k && grab.s.r?.length === 2) grab.s.r[grab.k - 1] = round(Math.abs(p[grab.k - 1] - grab.s.pts[0][grab.k - 1]), least(grab.s), grab.s.do === "loop" ? 160 : 500);
    else grab.s.pts[grab.k] = [round(p[0], -400, 1400), round(p[1], -400, 1100)];
    paint();
  };
  view.onpointerup = () => { const g = grab; grab = null; if (!g) return; if (g.round) { const s = draw; draw = null; remember(); S.steps.push(s); mark = S.steps.length - 1; } changed(); };
  view.ondblclick = () => { if (draw) end(); else if (tool === "Move") panel(); };
  const undo = () => { if (draw) { draw.pts.pop(); if (!draw.pts.length) draw = null; return paint(); } const q = past.pop(); if (!q) return; S = JSON.parse(q); mark = Math.min(mark, S.steps.length - 1); changed(); };
  const drop = () => { if (!S.steps[mark]) return; remember(); S.steps.splice(mark, 1); mark = Math.min(mark, S.steps.length - 1); changed(); };
  function tools() {
    bar.replaceChildren(...SHAPE_TOOLS.map(([k, t]) => btn(k, () => { if (draw) end(); tool = k; tools(); }, {class: "small" + (k === tool ? " on" : ""), title: t})));
    hint.textContent = SHAPE_TOOLS.find(q => q[0] === tool)[1] + (SHAPE_STEP[tool] || tool === "Move" ? " Alt: without the grid." : "");
  }
  function panel() {
    const s = S.steps[mark], slide = (label, get, set, low, high) => { const o = h("output", {}, get()), i = h("input", {type: "range", min: low, max: high, value: get(), "aria-label": label, onpointerdown: remember, onkeydown: remember, oninput: () => { set(+i.value); o.textContent = i.value; paint(); clearTimeout(timer); timer = setTimeout(ask, 180); }}); return h("label", {class: "f"}, h("span", {}, label), i, o); };
    const check = (label, on, f) => h("label", {class: "row"}, h("input", {type: "checkbox", checked: on, onchange: e => f(e.target.checked)}), " " + label);
    const wide = (label, k, low, high) => { const i = h("input", {type: "number", min: low, max: high, value: S[k], onchange: () => { const v = round(+i.value || S[k], low, high), o = k === "w" ? S.h : S.w; if (v * o > 1200) { i.value = S[k]; return toast("At most 1200 tiles: width times height."); } remember(); const by = (v - S[k]) * 16; S[k] = v;
      if (k === "h") { S.steps.forEach(t => t.pts.forEach(p => { p[1] = clamp(p[1] + by, -400, 1100); })); for (const q of ["coins", "pads"]) if (S[q]) S[q] = S[q].map(([a, b]) => [a, b + by / 16]).filter(c => c[1] >= 0); if (S.things) S.things = S.things.map(([t, a, b]) => [t, a, b + by / 16]).filter(c => c[2] >= 0); }
      else { S.steps.forEach(t => { if (t.as === "ground") { const p = t.pts[t.pts.length - 1]; if (p[0] >= v * 16 - by) p[0] = Math.max(p[0], v * 16 + 32); } }); for (const q of ["coins", "pads"]) if (S[q]) S[q] = S[q].filter(c => c[0] < v); if (S.things) S.things = S.things.filter(c => c[1] < v); }
      changed(); }}); return h("label", {class: "f"}, h("span", {}, label), i); };
    const move = by => { const n = mark + by; if (!S.steps[n]) return; remember(); [S.steps[mark], S.steps[n]] = [S.steps[n], S.steps[mark]]; mark = n; changed(); };
    side.replaceChildren(field("Name", h("input", {value: S.name, maxLength: 40, oninput: e => { S.name = e.target.value; }})), h("div", {class: "row"}, wide("Width", "w", 2, 60), wide("Height", "h", 2, 40)),
      h("h4", {}, "Steps, from first to last"), h("div", {class: "shapesteps"}, S.steps.map((q, i) => btn(`${i + 1}. ${stepName(q)}`, () => { mark = i; if (tool !== "Move") { tool = "Move"; tools(); } panel(); paint(); }, {class: "small" + (i === mark ? " on" : "")}))),
      ...(s ? [h("div", {class: "row"}, btn("↑", () => move(-1), {class: "small", title: "Earlier"}), btn("↓", () => move(1), {class: "small", title: "Later"}), btn("Remove step", drop, {class: "small danger"})),
        s.do === "loop" ? field("Ring", h("select", {"aria-label": "Ring", onchange: e => { remember(); s.ring = e.target.selectedIndex; changed(); }}, RINGS.map((n, i) => h("option", {selected: i === (s.ring || 0)}, n)))) : "",
        s.do === "loop" && !s.rock ? check("Part of the ground", !!s.rock, v => { remember(); if (v) s.rock = true; else delete s.rock; changed(); }) : "",
        s.r?.length === 1 ? slide("Thickness", () => s.r[0], v => { s.r[0] = v; }, 8, 200) : "",
        s.r?.length !== 2 ? check("Soft curve", !!s.soft, v => { remember(); if (v) s.soft = true; else delete s.soft; changed(); }) : "",
        s.r?.length !== 2 ? h("div", {class: "row"}, btn("+ Point", () => { if (s.pts.length > 200) return; remember(); let k = 0, far = -1; s.pts.slice(1).forEach((p, i) => { const d = Math.hypot(p[0] - s.pts[i][0], p[1] - s.pts[i][1]); if (d > far) { far = d; k = i; } }); s.pts.splice(k + 1, 0, [0, 1].map(j => Math.round((s.pts[k][j] + (s.pts[k + 1] || s.pts[k])[j]) / 2))); changed(); }, {class: "small", title: "A new point on the longest part"}),
          s.pts.length > (s.as === "area" ? 3 : 2) ? btn("− Point", () => { remember(); s.pts.splice(s.pts.length - 1, 1); changed(); }, {class: "small", title: "Takes the last point away"}) : "") : ""] : []),
      h("div", {class: "row"}, btn("↶ Undo", undo, {class: "small"}), btn("⇄ Mirror", () => { remember(); S = flipShape(S); S.steps.forEach(q => { if (q.as === "ground") q.pts.reverse(); }); changed(); }, {class: "small"}), btn("Start from …", begin, {class: "small", title: "Take a shape that is there and change it"})));
  }
  function begin() {
    const d = dialog("Start from a shape", h("div", {class: "stamps blocks"}, [...SHAPES.mine, ...SHAPES.ready].map(q => shapeButton(theme, q.shape, "", b => { remember(); S = clone(b.shape); mark = S.steps.length - 1; tool = "Move"; d.done(); tools(); changed(); }))));
  }
  const good = () => { if (draw) end(); if (!S.steps.length) { toast("Draw something first."); return false; } S.name = S.name.trim() || "My shape"; return true; };
  const keep = async () => { if (!good()) return false; try { const n = await keepShape(clone(S), id); if (!n) return false; id = n; saved = JSON.stringify(S); toast("Saved. You find it under My shapes in all your games."); render(); return true; } catch (e) { oops(e); return false; } };
  const d = dialog(id ? "Change the shape" : "Make a shape", h("div", {class: "shapemaker"}, h("div", {}, bar, hint, view, say), side), [
    ["Close", async () => JSON.stringify(S) === saved && !draw || await sure("Close without saving the shape?")],
    ["Save as file", () => { if (good()) shareShapes([clone(S)], S.name); return false; }],
    ["Save", async () => { await keep(); return false; }],
    ["Save and use", async () => { if (JSON.stringify(S) !== saved || !id) if (!await keep()) return false; useShape(theme, clone(S)); }, "go"]]);
  d.classList.add("wide");
  d.addEventListener("keydown", e => {
    if (/^(INPUT|SELECT)$/.test(e.target.tagName) && e.target.type !== "checkbox") return e.stopPropagation();
    const k = e.key.toLowerCase();
    if (k === "enter" && draw) end(); else if (k === "escape" && draw) { draw = null; paint(); } else if (k === "z" && e.ctrlKey) undo(); else if (k === "delete" && !draw) drop(); else return e.stopPropagation();
    e.preventDefault(); e.stopPropagation();
  });
  tools(); panel(); paint(); ask();
}
