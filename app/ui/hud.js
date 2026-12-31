"use strict";
/* The Screen page: status bars that the maker lays out piece by piece. They lie right on the picture (app/hud.py, engine/hudown.h). */
const H_NAMES = {text: "Words", score: "Score", coins: "Coins", time: "Time", lives: "Lives", hearts: "Hearts", bar: "Strength bar", keys: "Keys", name: "Name of the level",
  best: "Best score", own1: "First own thing", own2: "Second own thing", boss: "Boss or enemy strength", level: "Level number", ammo: "Missiles", reserve: "Reserve energy", number: "Your number", left: "How much is left"};
const H_HELP = {number: "One of your own numbers. They are made on the Rules page.", own1: "Counts the first thing to collect that has its own counter and is shown (Objects).", own2: "Counts the second one.", keys: "Shown when the player has a key.",
  boss: "Shown during a boss fight, and for the enemy you hit in street fights.", hearts: "Not shown when coins protect the player.", bar: "The same as hearts, as a bar.",
  coins: "Shown when coins protect or are used for something.", lives: "Not shown when lives never run out.",
  ammo: "Shown when the player can carry missiles.", reserve: "Shown when the player has a reserve tank.", left: "Shown in levels that are won by collecting, beating or getting points."};
const H_INK = {R: "#db2424", Y: "#ffdb24", O: "#b66d00", G: "#24b624", D: "#6d6d6d", P: "#ffb6b6", W: "#ffffff"};
const hAt = {piece: -1, level: null};
const hFont = {};

/* one 8x8 picture with a dark line around it, like in the game */
function hudGlyph(id, on) {
  if (hFont[id]) return hFont[id];
  const c = h("canvas", {width: 8, height: 8}), g = c.getContext("2d");
  for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) {
    let ink = on(x, y);
    if (!ink) for (let b = Math.max(0, y - 1); b < Math.min(8, y + 2); b++) for (let a = Math.max(0, x - 1); a < Math.min(8, x + 2); a++) if (on(a, b)) ink = "#000";
    if (ink) { g.fillStyle = ink; g.fillRect(x, y, 1, 1); }
  }
  return hFont[id] = c;
}
function hudWord(g, s, x, y) {
  const f = LIB.huds.fonts[P.settings?.font] ? P.settings.font : "", rows = LIB.huds.fonts[f];
  [...String(s)].forEach((q, i) => { const n = q.charCodeAt(0) - 32; if (n > 0 && n < 96) g.drawImage(hudGlyph(f + n, (a, b) => rows[n * 8 + b] >> 7 - a & 1 ? "#fff" : 0), (x + i) * 8, y * 8); });
}
function hudIcon(g, name, x, y) {
  const rows = LIB.huds.icons[name].split(" ");
  g.drawImage(hudGlyph("i" + name, (a, b) => H_INK[rows[b][a]] || 0), x * 8, y * 8);
}
const hudWide = q => q.what === "text" ? clamp((q.text || "").length, 1, 20) : clamp(q.w || LIB.huds.pieces[q.what][1], LIB.huds.pieces[q.what][0], LIB.huds.pieces[q.what][2]);

/* a piece as it can look in the middle of a game */
function hudPiece(g, q, l) {
  const w = hudWide(q), {x, y} = q, count = (icon, n) => { hudIcon(g, icon, x, y); hudWord(g, n, x + 1, y); };
  const meter = n => { for (let i = 0; i < w; i++) hudIcon(g, i < n ? "full" : "empty", x + i, y); };
  switch (q.what) {
    case "text": return hudWord(g, q.text || "", x, y);
    case "score": case "best": { const s = q.what === "score" ? "1250" : "20000"; return hudWord(g, s, x + w - s.length, y); }
    case "coins": return count(/RING/i.test(P.settings?.coinName || "") ? "ring" : "coin", 25);
    case "time": return hudWord(g, "1:07", x + 1, y);
    case "lives": return count("head", 3);
    case "keys": return count("key", 1);
    case "hearts": for (let i = 0; i < w; i++) hudIcon(g, i < 3 ? "heart" : "gone", x + i, y); return;
    case "bar": case "boss": return meter(Math.ceil(w * .7));
    case "name": { const s = (l?.name || "Level").toUpperCase().slice(0, w); return hudWord(g, s, x > 8 && x + w > 32 ? x + w - s.length : x, y); }
    case "own1": case "own2": {
      const o = P.objects.filter(o => o.kind === "collectible" && o.own && o.show)[q.what === "own1" ? 0 : 1], pic = o && spritePic(o.sprite);
      if (pic) g.drawImage(pic, x * 8, y * 8, 8, 8); else hudIcon(g, "mark", x, y);
      return hudWord(g, 4, x + 1, y);
    }
    case "ammo": case "reserve": return hudWord(g, q.what === "ammo" ? "M10" : "R 4", x, y);
    case "number": { const s = String(P.numbers?.[q.no || 0]?.start || 0).slice(0, w); return hudWord(g, s, x + w - s.length, y); }
    case "left": return hudWord(g, "LEFT 3", x, y);
    case "level": return hudWord(g, P.levels.indexOf(l) + 1, x, y);
  }
}

function newDesign(kind) {
  const from = LIB.huds.ready[kind];
  return {name: from ? {speed: "Speed", jump: "Platform", arcade: "Arcade", adventure: "Adventure", fight: "Fight"}[kind] : "Empty", pieces: clone(from || [])};
}

function hudCanvas(d, l, redraw) {
  const c = h("canvas", {width: 320, height: 224, class: "hudview", tabindex: 0, "aria-label": "The screen. Drag the pieces, or move the picked one with the arrow keys."}), g = c.getContext("2d");
  let drag = null;
  const draw = () => {
    g.imageSmoothingEnabled = false;
    g.fillStyle = l?.sky || "#4992db"; g.fillRect(0, 0, 320, 224);
    const p = P.pictures?.[l?.picture];
    if (p) { const pic = picture(p.px, p.w, p.h, palOf(p.pal)); g.drawImage(pic, 0, 0, 320, 1, 0, 0, 320, 224 - p.h); g.drawImage(pic, 0, 224 - p.h); }
    d.pieces.forEach((q, i) => {
      hudPiece(g, q, l);
      if (i === hAt.piece) { g.strokeStyle = "#fff"; g.setLineDash([3, 2]); g.strokeRect(q.x * 8 - .5, q.y * 8 - .5, hudWide(q) * 8 + 1, 9); g.setLineDash([]); }
    });
  };
  const at = e => { const r = c.getBoundingClientRect(); return [(e.clientX - r.left) / r.width * 40, (e.clientY - r.top) / r.height * 28]; };
  const put = (q, x, y) => { q.x = clamp(x, 0, 40 - hudWide(q)); q.y = clamp(y, 0, 27); };
  c.onpointerdown = e => {
    const [x, y] = at(e);
    let i = d.pieces.length - 1;
    while (i >= 0 && !(x >= d.pieces[i].x - .3 && x < d.pieces[i].x + hudWide(d.pieces[i]) + .3 && y >= d.pieces[i].y - .3 && y < d.pieces[i].y + 1.3)) i--;
    hAt.piece = i; draw(); c.focus();
    if (i >= 0) { drag = {q: d.pieces[i], x: x - d.pieces[i].x, y: y - d.pieces[i].y, moved: false}; c.setPointerCapture(e.pointerId); } else redraw();
  };
  c.onpointermove = e => {
    const [x, y] = at(e);
    if (!drag) return;
    put(drag.q, Math.round(x - drag.x), Math.round(y - drag.y)); drag.moved = true; draw();
  };
  c.onpointerup = () => { if (!drag) return; if (drag.moved) commit(); drag = null; redraw(); };
  c.onkeydown = e => {
    const q = d.pieces[hAt.piece], by = {ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1]}[e.key];
    if (!q) return;
    if (by) { put(q, q.x + by[0], q.y + by[1]); commit("hudmove"); draw(); }
    else if (e.key === "Delete" || e.key === "Backspace") { d.pieces.splice(hAt.piece, 1); hAt.piece = -1; commit(); redraw(); }
    else return;
    e.preventDefault(); e.stopPropagation();
  };
  c.redraw = draw; draw();
  return c;
}

TABS.Screen = () => {
  if (!LIB) { loadLibrary().then(() => TAB === "Screen" && render()); return h("div", {class: "mid"}, "One moment…"); }
  P.huds ||= [];
  const make = async () => {
    const box = dialog("New design", h("div", {}, h("p", {class: "dim"}, "Start from a finished one and move things around, or from an empty screen."),
      h("div", {class: "looks"}, [...Object.keys(LIB.huds.ready), ""].map(k => btn(newDesign(k).name, () => { box.done(); hAt.piece = -1; addItem("huds", newDesign(k)); })))), [["Cancel", null]]);
  };
  const d = P.huds[sel.huds = clamp(sel.huds || 0, 0, Math.max(0, P.huds.length - 1))], left = sideList("huds", null, make);
  if (!d) return h("div", {class: "cols two"}, left, h("div", {class: "mid"}, h("div", {class: "card"}, h("h2", {}, "Your own screen"),
    h("p", {}, "Decide what the player sees while playing: score, time, lives, hearts, your own words. Put it anywhere. It lies right on the picture, without a black bar."), btn("+ New design", make, {class: "primary"}))));
  const redraw = () => { render(); document.querySelector(".hudview")?.focus({preventScroll: true}); }, n = sel.huds, uses = P.levels.filter(l => l.hud === "own" && (l.hudNo || 0) === n);
  if (!P.levels.includes(hAt.level)) hAt.level = uses[0] || P.levels[0];
  const canvas = hudCanvas(d, hAt.level, redraw), q = d.pieces[hAt.piece], now = () => canvas.redraw();
  const cells = d.pieces.reduce((a, q) => a + hudWide(q), 0), full = d.pieces.length >= LIB.huds.most;
  const add = what => { d.pieces.push({what, x: 1, y: 1 + d.pieces.filter(q => q.x < 8 && q.y < 24).length % 24, w: LIB.huds.pieces[what][1], ...(what === "text" ? {text: "HELLO"} : {})}); hAt.piece = d.pieces.length - 1; commit(); render(); };
  const free = l => !["race", "sport", "map"].includes(l.mode) && !(l.mode === "brawl" && l.duel);
  const right = h("div", {class: "side right"},
    q ? [h("h3", {}, H_NAMES[q.what]), H_HELP[q.what] ? h("p", {class: "dim"}, H_HELP[q.what]) : "",
      q.what === "text" ? text("Words", q, "text", "Up to 20 letters.", now, 20) : "",
      q.what !== "text" && LIB.huds.pieces[q.what][0] < LIB.huds.pieces[q.what][2] ? range("Width", q, "w", LIB.huds.pieces[q.what][0], LIB.huds.pieces[q.what][2], 1, "", now) : "",
      q.what === "number" ? field("Which number", whichNumber(q)) : "",
      h("div", {class: "row"}, btn("Remove piece", () => { d.pieces.splice(hAt.piece, 1); hAt.piece = -1; commit(); render(); }, {class: "danger"}))] : h("p", {class: "dim"}, "Click a piece on the screen to change it, or drag it."),
    h("h3", {}, "Add"), h("div", {class: "row"}, Object.keys(H_NAMES).map(k => btn(H_NAMES[k], () => add(k), {class: "small", disabled: full, title: H_HELP[k] || ""}))),
    h("p", {class: "dim"}, `${cells} of ${LIB.huds.cells} letters used.` + (cells > LIB.huds.cells ? " The last pieces will not be shown: remove some or make them narrower." : "")));
  const levels = h("div", {class: "card"}, h("h3", {}, "Used in"), h("div", {class: "row"}, P.levels.map(l => free(l) ? h("label", {class: "chip"}, h("input", {type: "checkbox", checked: uses.includes(l),
    onchange: e => { if (e.target.checked) { l.hud = "own"; l.hudNo = n; hAt.level = l; } else l.hud = ""; commit(); render(); }}), " " + l.name) : "")),
    P.levels.some(l => !free(l)) ? h("p", {class: "dim"}, "Races, sports, maps and duels keep their own.") : "");
  return h("div", {class: "cols"}, left, h("div", {class: "mid"}, h("div", {class: "card"}, text("Name", d, "name", "", null, 24), canvas,
    h("p", {class: "dim"}, "Televisions can hide the outermost letters: leave one free along the edges.")), levels), right);
};
