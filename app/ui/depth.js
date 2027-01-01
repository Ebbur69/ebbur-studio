"use strict";
/* The depth painter: you paint lines of the background with a speed, and see it move at once.
   A picture's strips are [down to line, speed, wind, speed at the bottom, ripples]; the ground has speed 16. */
const DEPTH_BRUSHES = [["Stands still", [0, 0], "Sun, moon and stars"], ["Clouds", [2, 5], "Drifts by itself"], ["Very far", [2, 0], "Mountains"], ["Far", [4, 0], "Hills and woods"], ["Middle", [8, 0], "Trees and houses"],
  ["Near", [12, 0], "Almost as fast as the ground"], ["Water", [4, 0, 8, 1], "Ripples, and is faster near you"], ["Floor", [5, 0, 15], "Seems to come towards you"]];
const DEPTH_TINT = ["#8a93a8", "#7fd4ff", "#7c8cff", "#4fc3a1", "#a3d34f", "#ffb224", "#3f8cff", "#ff7a70"];
const RIPPLES = [0, 0, 1, 1, 2, 2, 2, 1, 1, 0, 0, -1, -1, -2, -2, -1, 0, 1, 1, 2, 1, 1, 0, -1, -2, -2, -2, -1, -1, 0, 0, 0];
const depthLines = p => p.h || 208, strip4 = q => [q[0], q[1] || 0, q[2] ?? q[0], q[3] ? 1 : 0], alike = (a, b) => a === b || strip4(a).join() === strip4(b).join();
const mostStrips = 16;

const toLines = (strips, H, start) => { const out = []; for (const s of strips.length ? strips : [[H, start, 0]]) { const q = s.slice(1); while (out.length < s[0] && out.length < H) out.push(q); } while (out.length < H) out.push(out.at(-1) || [start, 0]); return out; };
const toStrips = lines => { const out = []; lines.forEach((q, i) => { if (i && alike(q, lines[i - 1])) out.at(-1)[0] = i + 1; else out.push([i + 1, ...(q[2] === undefined && !q[3] ? [q[0], q[1] || 0] : strip4(q))]); }); return out; };

/* Where the picture changes most from one line to the next: usually the edge of the water, the hills or the clouds. */
function findParts(p) {
  const W = p.w, H = depthLines(p), rows = Array.from({length: H}, (_, y) => { const n = Array(16).fill(0); for (const v of p.px.slice(y * W, y * W + W)) n[parseInt(v, 16)]++; return n; });
  const sum = (a, b) => rows.slice(a, b).reduce((s, r) => s.map((v, i) => v + r[i]), Array(16).fill(0)), jump = [];
  for (let y = 16; y < H - 12; y++) { const a = sum(y - 6, y), b = sum(y, y + 6); jump.push([a.reduce((s, v, i) => s + Math.abs(v - b[i]), 0) / (12 * W), y]); }
  const cuts = [];
  for (const [v, y] of jump.sort((a, b) => b[0] - a[0])) if (v > .25 && cuts.length < 4 && cuts.every(c => Math.abs(c - y) >= 20)) cuts.push(y);
  cuts.sort((a, b) => a - b);
  const n = cuts.length + 1;
  return [...cuts, H].map((y, i) => [y, n === 1 ? 4 : Math.round(1 + i * 9 / (n - 1)), 0]);
}
/* Draws the background as the console does, a line at a time. cam: how far the camera has gone, t: frames since the start. */
function drawDepth(g, pic, strips, cam, t, W, H) {
  let from = 0;
  for (const [end, speed, wind, last, ripple] of strips) {
    for (let y = from; y < Math.min(end, H); y++) {
      const s = last === undefined ? speed : speed + (last - speed) * (y - from) / Math.max(1, end - from);
      let x = Math.floor((cam * s + t * (wind || 0)) / 16) + (ripple ? RIPPLES[y - from + (t >> 2) & 31] : 0);
      x = (x % pic.width + pic.width) % pic.width;
      for (let at = -x; at < W; at += pic.width) g.drawImage(pic, 0, y, pic.width, 1, at, y, pic.width, 1);
    }
    from = end;
  }
}
function paintDepth(l) {
  const p = P.pictures?.[l.picture];
  if (!p) return toast("Pick a background picture first.");
  const H = depthLines(p), W = 320, Z = 2, water = fallTool(p, H, palOf(p.pal)), start = {fixed: 0, slow: 4, medium: 8, full: 16}[l.parallax] ?? 4;
  let lines = toLines(p.strips || [], H, start), strips = toStrips(lines), chosen = -1, brush = 3, tool = "paint", past = [], going = true, front = null, cam = 0, t = 0, hold = null, over = -1, look = 0;
  const c = h("canvas", {width: W * Z, height: H * Z, class: "depth", tabIndex: 0, "aria-label": "The background, moving"}), g = c.getContext("2d"), small = h("canvas", {width: W, height: H}), sg = small.getContext("2d"), side = h("div", {class: "depthside"}), bar = h("div", {class: "row"});
  const tintOf = q => { const n = DEPTH_BRUSHES.findIndex(b => alike(b[1], q)); return DEPTH_TINT[n < 0 ? (Math.abs(q[0]) >> 1) % 8 : n]; };
  const keep = () => { past.push([lines.slice(), water.falls.map(q => q.slice())]); if (past.length > 60) past.shift(); };
  const change = f => { const old = lines.slice(); f(); const s = toStrips(lines); if (s.length > mostStrips) { lines = old; toast("A picture can have 16 parts. Join some of them first."); } else strips = s; };
  const partAt = y => strips.findIndex(s => y < s[0]);
  const ground = () => {                                       // the lowest part of the level, as it would be in front
    const w = Math.min(l.w, 96), rows = Math.min(l.h, Math.floor(H / 16)), f = h("canvas", {width: w * 16, height: H}), x = f.getContext("2d");
    for (let y = 0; y < rows; y++) for (let i = 0; i < w; i++) { const at = (l.h - rows + y) * l.w + i, v = l.map[at]; if (v > 0) x.drawImage(placedPic(v, l.map[at - l.w], i, l.h - rows + y), i * 16, H - rows * 16 + y * 16); }
    return f;
  };
  const draw = () => {
    if (!c.isConnected) { if (t) clearInterval(clock); return; }
    if (going) { t++; cam += 2; }
    sg.fillStyle = p.sky || l.sky || "#000"; sg.fillRect(0, 0, W, H);
    if (tool !== "fall") drawDepth(sg, water.pic(t), strips, cam, t, W, H);
    else {                                                     // the picture stands still, so that it is easy to mark
      drawDepth(sg, water.pic(t), [[H, 16, 0]], look, 0, W, H);
      for (const q of [...water.falls, water.box].filter(Boolean)) { sg.strokeStyle = q === water.box ? "#ffb224" : "#fff"; sg.strokeRect(q[0] - look - .5, q[1] - .5, q[2] + 1, q[3] + 1); }
    }
    if (front && front.width && tool !== "fall") for (let at = -(cam % front.width); at < W; at += front.width) sg.drawImage(front, at, 0);
    g.imageSmoothingEnabled = false; g.drawImage(small, 0, 0, W * Z, H * Z);
    let from = 0;
    if (tool !== "fall") strips.forEach((s, i) => {
      g.fillStyle = tintOf(s.slice(1)); g.fillRect(0, from * Z, 10, (s[0] - from) * Z);
      if (i === chosen) { g.strokeStyle = "#fff"; g.lineWidth = 2; g.strokeRect(1, from * Z + 1, W * Z - 2, (s[0] - from) * Z - 2); }
      if (i < strips.length - 1) { g.fillStyle = over === i ? "#fff" : "rgba(255,255,255,.45)"; g.fillRect(10, s[0] * Z - 1, W * Z, over === i ? 3 : 1); }
      from = s[0];
    });
  };
  const slider = (label, k, min, max, help) => {
    const s = strips[chosen], v = s[k] ?? s[1], r = h("input", {type: "range", min, max, step: 1, value: v}), n = h("b", {}, v);
    r.addEventListener("pointerdown", keep);
    r.addEventListener("input", () => { const from = chosen ? strips[chosen - 1][0] : 0, end = strips[chosen][0], q = strips[chosen].slice(1); if (k === 1 && q[2] === q[0]) q[2] = undefined; q[k - 1] = +r.value; n.textContent = r.value; strips[chosen] = [end, ...q]; lines.fill(q, from, end); });
    r.addEventListener("change", () => { strips = toStrips(lines); chosen = Math.min(chosen, strips.length - 1); show(); });
    return field(label, h("div", {class: "rng"}, r, n), help);
  };
  const show = () => {
    const pick = (i, text) => btn(text, () => { tool = "paint"; brush = i; chosen = -1; show(); }, {class: "small" + (tool === "paint" && brush === i ? " on" : ""), title: DEPTH_BRUSHES[i][2], style: `border-left:6px solid ${DEPTH_TINT[i]}`}), s = strips[chosen];
    bar.replaceChildren(btn(going ? "Stop" : "Move", () => { going = !going; show(); }, {class: "small"}), btn("Level in front", () => { front = front ? null : ground(); show(); }, {class: "small" + (front ? " on" : "")}),
      btn("Undo", () => { if (past.length) { const old = past.pop(); lines = old[0]; water.set(old[1]); strips = toStrips(lines); chosen = -1; show(); } }, {class: "small", disabled: !past.length}),
      btn("Find the parts", () => { keep(); lines = toLines(findParts(p), H, start); strips = toStrips(lines); chosen = -1; show(); }, {class: "small", title: "The program looks for edges in the picture and gives the parts more speed the lower they are"}),
      btn("All the same", () => { keep(); lines = Array(H).fill([start, 0]); strips = toStrips(lines); chosen = -1; show(); }, {class: "small"}), h("span", {class: "dim"}, `${strips.length} of ${mostStrips} parts`));
    side.replaceChildren(h("b", {}, "Paint with"), ...DEPTH_BRUSHES.map((b, i) => pick(i, b[0])), btn("Choose a part", () => { tool = "pick"; chosen = Math.max(0, chosen); show(); }, {class: "small" + (tool === "pick" ? " on" : "")}),
      btn("Mark waterfalls", () => { tool = "fall"; chosen = -1; show(); }, {class: "small" + (tool === "fall" ? " on" : ""), title: "The water inside the boxes falls in the game"}),
      ...(tool === "fall" ? [h("p", {class: "note"}, "Drag a box around the water. Click a box to take it away."), field("Look at", h("input", {type: "range", min: 0, max: p.w - W, step: 8, value: look, disabled: p.w <= W, oninput: e => { look = +e.target.value; }}), "The rest of the picture")] : s ? [slider("Speed", 1, -16, 32, "The ground is 16. 0 stands still."), slider("At the bottom", 3, -16, 32, "Another speed at its lowest line"), slider("Wind", 2, -32, 32, "Moves by itself"),
        h("label", {class: "row"}, h("input", {type: "checkbox", checked: !!s[4], onchange: e => { keep(); const from = chosen ? strips[chosen - 1][0] : 0, q = strip4(s.slice(1)); q[3] = e.target.checked ? 1 : 0; lines.fill(q, from, s[0]); strips = toStrips(lines); show(); }}), "Ripples like water")] : [h("p", {class: "note"}, DEPTH_BRUSHES[brush][2] + ". Drag up and down over the picture.")]));
  };
  const colOf = e => { const b = c.getBoundingClientRect(); return clamp(Math.floor((e.clientX - b.left) / b.width * W), 0, W - 1) + look; };
  const lineOf = e => { const b = c.getBoundingClientRect(); return clamp(Math.floor((e.clientY - b.top) / b.height * H), 0, H - 1); };
  const edgeAt = y => strips.slice(0, -1).findIndex(s => Math.abs(s[0] - y) <= 2);
  c.addEventListener("pointerdown", e => {
    c.setPointerCapture(e.pointerId); const y = lineOf(e), edge = edgeAt(y);
    keep();
    if (tool === "fall") { if (water.down(colOf(e), y)) hold = {fall: 1}; else show(); return; }
    if (edge >= 0) hold = {edge};
    else if (tool === "pick") { past.pop(); chosen = partAt(y); show(); }
    else { hold = {from: y, base: lines.slice()}; stroke(y); }
  });
  const stroke = y => change(() => { lines = hold.base.slice(); lines.fill(DEPTH_BRUSHES[brush][1], Math.min(hold.from, y), Math.max(hold.from, y) + 1); });
  c.addEventListener("pointermove", e => {
    const y = lineOf(e);
    if (tool === "fall") { c.style.cursor = "crosshair"; if (hold) water.move(colOf(e), y); return; }
    if (!hold) { over = edgeAt(y); c.style.cursor = over >= 0 ? "ns-resize" : tool === "pick" ? "pointer" : "crosshair"; return; }
    if (hold.edge === undefined) return stroke(y);
    const i = hold.edge, low = (i ? strips[i - 1][0] : 0) + 1, to = clamp(y, low, strips[i + 1][0] - 1), a = strips[i].slice(1), b = strips[i + 1].slice(1);
    lines.fill(a, low - 1, to); lines.fill(b, to, strips[i + 1][0]); strips[i][0] = to;
  });
  const drop = () => { if (hold) { if (hold.fall) water.up(); hold = null; strips = toStrips(lines); show(); } };
  c.addEventListener("pointerup", drop); c.addEventListener("pointercancel", drop);
  const clock = setInterval(draw, 1000 / 60), shared = P.levels.filter(q => q.picture === l.picture).length;
  show();
  const box = dialog("Paint the depth", h("div", {class: "depthbox"}, h("div", {}, c, bar, h("p", {class: "note"}, "Slow parts look far away. Drag a white line to move the edge between two parts." + (shared > 1 ? ` ${shared} levels use this picture and get the same depth.` : ""))), side),
    [["Cancel"], ["Use it", () => { p.strips = strips.map(s => s.slice()); p.strips.at(-1)[0] = H; if (water.falls.length || p.falls) p.falls = water.falls; commit(); render(); }, "go"]]);
  box.classList.add("widebox");
}
