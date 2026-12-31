/* ---- test mode: what the game is doing, on top of the picture ---- */
const TEST_COLORS = {hero: "#ffffff", enemy: "#ff5a4f", shot: "#ff9f1a", take: "#ffe14d", thing: "#4fd8ff"};
const FIRM = {1: "#3d7bff", 2: "#35d05a", 3: "#ff3b30", 4: "#ffd60a", 5: "#ff9f1a", 6: "#7fe3ff", 7: "#c77dff", 8: "#9a7b4f", 9: "#3d7bff"};
const kindColor = (k, i) => TEST_COLORS[!i || k === 19 || k === 42 ? "hero" : (k >= 1 && k <= 4) || k === 20 || k === 23 || k === 27 || k === 34 || k === 35 ? "enemy" : k === 43 ? "shot" : [5, 6, 8, 9, 15, 28, 40].includes(k) ? "take" : "thing"];
easy.show = easy.show || {boxes: true, ground: true, trail: true, names: false, dim: false};

function testMode() {
  const g = game; if (!g) return;
  easy.test = !easy.test; g.held = g.slow = g.rewind = false; g.look = null; g.map = null; g.trail = [];
  testBar(g); sendKeys(true);
}
function testBar(g) {
  g.button.classList.toggle("on", !!easy.test); g.button.setAttribute("aria-pressed", !!easy.test);
  g.over.getContext("2d").clearRect(0, 0, 960, 672);
  if (!easy.test) { g.bar.replaceChildren(); return; }
  const b = (text, run, help) => btn(text, () => { run(); g.canvas.focus(); }, {class: "small", help});
  const tick = (k, text) => h("label", {}, h("input", {type: "checkbox", checked: easy.show[k], onchange: e => { easy.show[k] = e.target.checked; again(g); g.canvas.focus(); }}), text);
  const back = btn("⏪ Rewind", () => {}, {class: "small", help: "Hold R"});
  back.onpointerdown = e => { back.setPointerCapture(e.pointerId); g.rewind = true; sendKeys(); };
  back.onpointerup = back.onpointercancel = () => { g.rewind = false; sendKeys(); g.canvas.focus(); };
  const color = (c, text) => [h("i", {style: "background:" + c}), text];
  g.say = h("output", {});
  g.hold = b("Pause", () => holdGame(), "P"); g.slowly = b("Slow", () => slowGame(), "O: a quarter of the speed");
  g.bar.replaceChildren(g.say, g.hold, b("Next picture", () => stepGame(), "N: one picture at a time"), g.slowly, back,
    b("Save spot", () => sendKeys(true, 2), "1: remember this moment"), g.home = b("Back to spot", () => sendKeys(true, 3), "2: practise it again"),
    tick("boxes", "Hit boxes"), tick("ground", "Solid parts"), tick("trail", "Path"), tick("names", "Names & angles"), tick("dim", "Dim picture"),
    h("span", {class: "dim key"}, color(TEST_COLORS.hero, "Hero"), color(TEST_COLORS.enemy, "Hurts"), color(TEST_COLORS.take, "Pick up"), color(TEST_COLORS.thing, "Other"),
      color(FIRM[1], "Solid"), color(FIRM[2], "Only from above")));
  testButtons(g);
}
function testButtons(g) { g.hold.textContent = g.held ? "Go on" : "Pause"; g.hold.classList.toggle("on", g.held); g.slowly.classList.toggle("on", g.slow); }
function holdGame() { game.held = !game.held; testButtons(game); sendKeys(); }
function slowGame() { game.slow = !game.slow; testButtons(game); sendKeys(); }
function stepGame() { game.held = true; testButtons(game); sendKeys(true, 1); }
function again(g) { if (g.look) drawTest(g, g.canvas.width, g.canvas.height); }
function testKey(k, down, repeat) {
  if (k === "q") { if (down && !repeat) testMode(); return true; }
  if (!easy.test || !"pno12r".includes(k) || k.length > 1) return false;
  if (k === "r") { game.rewind = down; sendKeys(); }
  else if (down && k === "n") stepGame();
  else if (down && !repeat) k === "p" ? holdGame() : k === "o" ? slowGame() : sendKeys(true, k === "1" ? 2 : 3);
  return true;
}

function solidPicture(m) {                                    // each kind of tile once, then the ones in view are stamped
  const cells = Uint8Array.from(atob(m.cells), c => c.charCodeAt(0));
  const stamps = m.types.map((t, i) => {
    if (!t || !FIRM[t]) return null;
    const c = document.createElement("canvas"), x = c.getContext("2d"); c.width = c.height = 48; x.fillStyle = FIRM[t];
    if (t === 2) x.fillRect(0, 0, 48, 12);
    else if (t !== 9) x.fillRect(0, 0, 48, 48);
    else for (let y = 0; y < 16; y++) for (let k = 0; k < 16; k++) if (m.slopes[i][y] >> 15 - k & 1) x.fillRect(k * 3, y * 3, 3, 3);
    return c;
  });
  return {w: m.w, h: m.h, cells, stamps, tilt: m.types.map((t, i) => t === 9 ? tilt(m.slopes[i]) : 0)};
}
function tilt(rows) {                                         // how steep a drawn slope is, in degrees
  const from = [], to = [];
  for (let k = 0; k < 16; k++) { const on = rows.map((r, y) => r >> 15 - k & 1 ? y : -1).filter(y => y >= 0); if (on.length) { from.push([k, on[0]]); to.push([k, on.at(-1)]); } }
  const side = e => e.length < 2 ? 0 : Math.round(Math.atan2(Math.abs(e.at(-1)[1] - e[0][1]), e.at(-1)[0] - e[0][0]) * 180 / Math.PI);
  return side(from) || side(to);
}
function label(x, text, px, py, color) { x.font = "bold 16px Consolas,monospace"; x.lineWidth = 4; x.strokeStyle = "#000"; x.strokeText(text, px, py); x.fillStyle = color; x.fillText(text, px, py); }
function heroState(d) {
  if (d.dying) return "defeated";
  if (d.road || d.mode === 5) return d.vx || d.vy ? "driving" : "standing still";
  if (d.mode) return d.vx || d.vy ? "moving" : "standing still";
  if (d.climb) return "climbing";
  if (d.spin) return "charging a spin";
  if (!d.ground) return d.roll ? "in the air, rolled up" : d.vy < 0 ? "jumping" : "falling";
  return d.roll ? "rolling" : d.vx ? "running" : "standing still";
}
function drawTest(g, w, hh) {
  const d = g.look, x = g.over.getContext("2d"), z = 3, top = 16;
  if (g.over.width !== w * z || g.over.height !== hh * z) { g.over.width = w * z; g.over.height = hh * z; } else x.clearRect(0, 0, w * z, hh * z);
  if (d.map) { g.map = solidPicture(d.map); g.trail = []; d.map = null; }
  g.home.disabled = !d.spot;
  if (!d.play) { g.say.textContent = "The numbers show up when a level is on."; g.trail = []; return; }
  const [cx, cy] = d.cam;
  x.save(); x.beginPath(); x.rect(0, top * z, w * z, (hh - top) * z); x.clip();
  if (easy.show.dim) { x.fillStyle = "#000a"; x.fillRect(0, 0, w * z, hh * z); }
  if (easy.show.ground && g.map && !d.road) {
    x.globalAlpha = .45;
    for (let ty = Math.max(0, cy >> 4); ty < g.map.h && ty * 16 < cy + 208; ty++) for (let tx = Math.max(0, cx >> 4); tx < g.map.w && tx * 16 < cx + w; tx++) {
      const s = g.map.stamps[g.map.cells[ty * g.map.w + tx]]; if (s) x.drawImage(s, (tx * 16 - cx) * z, (ty * 16 - cy + top) * z);
    }
    x.globalAlpha = 1;
    if (easy.show.names) for (let ty = Math.max(0, cy >> 4); ty < g.map.h && ty * 16 < cy + 208; ty++) for (let tx = Math.max(0, cx >> 4); tx < g.map.w && tx * 16 < cx + w; tx++) {
      const a = g.map.tilt[g.map.cells[ty * g.map.w + tx]]; if (a) label(x, a + "°", (tx * 16 - cx) * z + 6, (ty * 16 - cy + top) * z + 44, "#fff");
    }
  }
  const me = d.boxes.find(b => !b[7]);
  if (me) {
    const p = [me[1] + cx + me[3] / 2, me[2] + cy + me[4] / 2], q = g.trail.at(-1);
    if (q && Math.hypot(q[0] - p[0], q[1] - p[1]) > 40) g.trail = [];
    if (!q || q[0] !== p[0] || q[1] !== p[1]) g.trail.push(p);
    if (g.trail.length > 150) g.trail.shift();
    if (easy.show.trail) { x.fillStyle = "#ff4fd8"; for (const [a, b] of g.trail) x.fillRect((a - cx) * z - 1.5, (b - cy + top) * z - 1.5, 3, 3); }
  }
  if (easy.show.boxes) for (const [k, bx, by, bw, bh, hp, inv, i, o] of d.boxes) {
    const c = kindColor(k, i), X = bx * z, Y = (by + top) * z;
    x.lineWidth = 5; x.strokeStyle = "#000a"; x.strokeRect(X + 1.5, Y + 1.5, bw * z - 3, bh * z - 3);
    x.lineWidth = 2; x.strokeStyle = c; x.setLineDash(inv ? [6, 5] : []); x.strokeRect(X + 1.5, Y + 1.5, bw * z - 3, bh * z - 3); x.setLineDash([]);
    if (easy.show.names && k !== 30 && k !== 31 && P.objects[o]) label(x, P.objects[o].name || "", X, Y + bh * z + 16, c);
    if (c === TEST_COLORS.enemy && hp) { x.font = "bold 20px Consolas,monospace"; x.lineWidth = 4; x.strokeStyle = "#000"; x.strokeText("♥" + hp, X, Y - 5); x.fillStyle = c; x.fillText("♥" + hp, X, Y - 5); }
  }
  if (easy.show.boxes && d.fast && me) feelers(x, d, me, z, top);
  x.restore();
  const n = (v, k = 2, l = 6) => v.toFixed(k).padStart(l), turn = Math.round(d.ang * 360 / 256), parts = [`x ${n(d.x / 256, 1, 7)}  y ${n(d.y / 256, 1, 7)}`, `speed ${n(d.vx / 256)} ${n(d.vy / 256)}`];
  if (!d.mode && (d.ang || d.gsp)) parts.push(`along the ground ${n(d.gsp / 256)}`, `angle ${String(turn > 180 ? turn - 360 : turn).padStart(4)}°`);
  parts.push(heroState(d)); if (d.inv) parts.push(`safe for ${d.inv} pictures`); parts.push(`rewind ${d.past.toFixed(1)} s`);
  g.say.textContent = parts.join("   ");
}

function feelers(x, d, [, bx, by, bw, bh], z, top) {          // the points a fast runner feels the ground and the walls with
  const hw = (bw >> 1) - 1, hh = bh >> 1, cx = bx + (bw >> 1), cy = by + hh, turn = d.ground ? (d.ang < 38 ? 0 : (d.ang + 32 & 255) >> 6) : 0;
  const [dx, dy] = [[0, 1], [1, 0], [0, -1], [-1, 0]][turn], ahead = Math.sign(d.ground ? d.gsp : d.vx);
  const ray = (px, py, a, b, c) => { px *= z; py = (py + top) * z; x.strokeStyle = c; x.lineWidth = 3; x.beginPath(); x.moveTo(px, py); x.lineTo(px + a * 24, py + b * 24); x.stroke(); x.fillStyle = "#fff"; x.fillRect(px - 3, py - 3, 6, 6); };
  for (const k of [-1, 1]) ray(cx + dx * hh + dy * hw * k, cy + dy * hh + dx * hw * k, dx, dy, "#35d05a");
  if (ahead) ray(cx + dy * ahead * (hw + 2), cy - dx * ahead * (hw + 2), dy * ahead, -dx * ahead, "#ff4fd8");
}
