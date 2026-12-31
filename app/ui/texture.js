"use strict";
/* Textures: a pattern, an edge and colours that together become a whole set of ground.
   The server knows the shape of every tile, so any texture follows hills, loops, pipes, walls and undersides. */
function textureShelf(done) {
  const made = Object.keys(LIB.themes).filter(k => isMade(k) && !LIB.textures.sets[k]), list = [...made, ...Object.keys(LIB.textures.sets)];
  return h("div", {}, h("h3", {}, "Textures that follow the shape"), h("p", {class: "note"}, "They bend with hills and loops and get their own edges, sides and undersides."), h("div", {class: "looks"},
    btn([h("div", {class: "plus"}, "+"), "Make your own"], () => makeTexture(list[0], done), {class: "look"}), list.map(k => btn([themeShow(k), lookOf(k).name], () => done(k), {class: "look"}))));
}

/* A small piece of level, to see a texture on all its shapes. */
function textureScene(t) {
  const W = 46, H = 24, c = h("canvas", {width: W * 16, height: H * 16, class: "scene"}), x = c.getContext("2d"), m = Array(W * H).fill(null);
  x.fillStyle = "#6db6ff"; x.fillRect(0, 0, c.width, c.height);
  const solid = (a, b) => a < 0 || a >= W || b >= H || b >= 19 || a < 13 && b >= 5 && b < 10, dark = (a, b) => a >= 2 && a < 11 && b >= 10 && b < 19, any = (a, b) => solid(a, b) || dark(a, b);
  const around = (f, a, b) => f(a, b - 1) + 2 * f(a + 1, b) + 4 * f(a, b + 1) + 8 * f(a - 1, b), low = 18;
  for (let b = 0; b < H; b++) for (let a = 0; a < W; a++) {
    const k = "g" + around(solid, a, b);
    if (solid(a, b)) m[b * W + a] = (a + 3 * b) % 2 && t.tiles[k + "b"] ? k + "b" : k; else if (dark(a, b)) m[b * W + a] = "k" + around(any, a, b);
  }
  const stamp = (n, a, b) => (t.stamps[n] || []).forEach((r, j, all) => r.forEach((v, i) => { const y = b - all.length + 1 + j; if (y >= 0 && a + i < W && v) m[y * W + a + i] = v; }));
  stamp("Hump", 18, 19); stamp("Tall plant", 2, 4); stamp("Room", 3, 17); stamp("Bush", 8, 4); stamp("Hump", 32, 19); stamp("Road up", 30, 8); stamp("Road", 38, 5); stamp("Pillar", 41, low); stamp("Tank", 43, low);
  m.forEach((r, i) => { const q = t.tiles[r]; if (q) x.drawImage(libPicture(dress(q, t.tiles[m[i - W]], t.wall, i % W, Math.floor(i / W)), 16, 16, t.pal), i % W * 16, Math.floor(i / W) * 16); });
  return c;
}

const rankTone = c => parseInt(c.slice(1, 3), 16) * .3 + parseInt(c.slice(3, 5), 16) * .59 + parseInt(c.slice(5, 7), 16) * .11;
function ownTexture(i) {                                      // one of the project's tiles as a pattern and its colours
  const t = P.tiles[i], row = P.palettes[t.pal], use = {};
  for (const c of t.px) if (c !== "0") { const v = row[parseInt(c, 16)].toLowerCase(); use[v] = (use[v] || 0) + 1; }
  let tones = Object.keys(use).sort((a, b) => use[b] - use[a]).slice(0, 5).sort((a, b) => rankTone(a) - rankTone(b));
  if (!tones.length) return null;
  while (tones.length < 5) tones.push(tones[tones.length - 1]);
  const near = v => { let best = 0, d = 1e9; tones.forEach((q, n) => { const e = [1, 3, 5].reduce((s, k) => s + Math.abs(parseInt(q.slice(k, k + 2), 16) - parseInt(v.slice(k, k + 2), 16)), 0); if (e < d) { d = e; best = n; } }); return best + 2; };
  return {pattern: "@" + [...t.px].map(c => c === "0" ? 1 : near(row[parseInt(c, 16)].toLowerCase())).join(""), colors: tones.map(c => c.slice(1)).join("-")};
}

function makeTexture(from, done) {
  const T = LIB.textures, now = from.split(":").slice(1), box = h("div", {class: "wide texmake"}), show = h("div", {class: "texshow"});
  const id = () => ["tex", ...now].join(":");
  let turn = 0;
  const draw = async () => {
    const mine = ++turn;
    try { const t = await api("texture", {id: id(), tiles: true}); if (mine === turn) show.replaceChildren(textureScene(t)); } catch (e) { if (mine === turn) show.replaceChildren(h("p", {class: "note"}, e.message)); }
  };
  const ramp = k => T.ramps[k] || k.split("-").map(c => "#" + c);
  if (now[0][0] !== "@" && !now[0].includes("/")) now[0] += "/Plain";
  const grain = () => now[0].split("/")[0], relief = () => now[0].split("/")[1] || "Plain", set = (g, r) => { now[0] = g + "/" + r; paint(); };
  const patPic = (k, a, b) => { const c1 = ramp(a), c2 = ramp(b), pal = ["#000000", "#101010", ...c1, c2[1], c2[2], c2[4]]; while (pal.length < 16) pal.push("#000000");
    return copyCanvas(k[0] === "@" ? libPicture(k.slice(1, 257), 16, 16, pal) : T.grains[k] ? libPicture(T.grains[k], 32, 32, pal) : libPicture(T.reliefs[k], 64, 64, pal)); };
  const colors = (n, title, help) => h("div", {class: "f"}, h("span", {title: help}, title), h("div", {class: "ramps"}, [...new Set([now[n].includes("-") ? now[n] : null, ...Object.keys(T.ramps)])].filter(Boolean).map(k =>
    btn(ramp(k).map(c => h("i", {style: "background:" + c})), () => { now[n] = k; paint(); }, {class: "ramp" + (now[n] === k ? " on" : ""), title: k.includes("-") ? "Colours of your tile" : k, "aria-label": title + ": " + (k.includes("-") ? "own" : k)}))));
  const paint = () => {
    const top = box.scrollTop;
    box.replaceChildren(show, h("h3", {}, "Big shapes"), h("p", {class: "note"}, "The large relief in the ground: cliffs, studs, arches."), h("div", {class: "pats big"}, Object.keys(T.reliefs).map(k => btn([patPic(k, now[2], now[3]), k], () => set(grain(), k), {class: "look" + (relief() === k ? " on" : "")}))),
      h("h3", {}, "Surface"), h("div", {class: "pats"}, now[0][0] === "@" ? btn([patPic(now[0], now[2], now[3]), "Your tile"], () => {}, {class: "look on"}) : "",
      Object.keys(T.grains).map(k => btn([patPic(k, now[2], now[3]), k], () => set(k, relief()), {class: "look" + (grain() === k ? " on" : "")})), btn([h("div", {class: "plus"}, "+"), "One of my tiles"], pickOwn, {class: "look", title: "Draw a tile on the Tiles page, then use it here"})),
      h("h3", {}, "Edge"), h("div", {class: "row caps"}, Object.entries(T.caps).map(([k, n]) => btn(n, () => { now[1] = k; paint(); }, {class: "small" + (now[1] === k ? " on" : "")}))),
      h("h3", {}, "Colours"), colors(2, "Ground", "The pattern itself"), colors(3, "Details", "Marks and odd stones in the pattern"), colors(4, "Edge", "Grass, snow, plates"));
    box.scrollTop = top;
    draw();
  };
  const pickOwn = () => {
    const list = P.tiles.map((t, i) => i).filter(i => i && (!P.tiles[i].theme || !isMade(P.tiles[i].theme)) && !P.tiles[i].px.includes("0")).sort((a, b) => !!P.tiles[a].theme - !!P.tiles[b].theme);
    const d = dialog("One of my tiles", h("div", {class: "wide"}, h("p", {class: "note"}, list.length ? "The tile is repeated inside the ground. Pick one without holes." : "There are no tiles without holes yet. Draw one on the Tiles page first."), h("div", {class: "tiles"}, list.map(i => btn(thumb(tilePic(i), 32), () => { const o = ownTexture(i); d.done(); if (o) { now[0] = o.pattern; now[2] = o.colors; paint(); } }, {title: P.tiles[i].name})))), [["Cancel"]]);
  };
  const box2 = dialog("Make a texture", box, [["Cancel"], ["Surprise me", () => { const any = a => a[Math.floor(Math.random() * a.length)], r = Object.keys(T.ramps); now.splice(0, 5, any(Object.keys(T.grains)) + "/" + any(Object.keys(T.reliefs)), any(Object.keys(T.caps)), any(r), any(r), any(r)); paint(); return false; }],
    ["Use it", async () => { try { await needTheme(id()); } catch (e) { oops(e); return false; } done(id()); }, "go"]]);
  paint();
  return box2;
}

/* Another texture in place of one the game already has: every level that uses it follows along. */
async function remake(from, to) {
  if (from === to) return;
  if (projectThemes().includes(to)) { for (let i = 0; i < P.levels.length; i++) if (levelThemes(P.levels[i]).includes(from)) await changeLook(i, from, to); return; }
  const a = themeRoles(from), n = P.tiles.length, out = await addPart("theme", to);
  if (!out) return;
  const b = themeRoles(to);
  for (const [r, i] of Object.entries(a)) if (b[r] !== undefined) { const q = P.tiles[b[r]]; Object.assign(P.tiles[i], {px: q.px, pal: q.pal, theme: to, mask: q.mask, drop: q.drop, wall: q.wall}); }
  P.tiles.length = n; roles = null;
  if (lv.brush?.theme === from) setBrush({...lv.brush, theme: to});
  commit(); render(); toast("Done. The texture is changed everywhere.");
}
async function areaTexture(l, a) {
  const g = new Set();
  for (let y = a.y; y < a.y + a.h; y++) for (let x = a.x; x < a.x + a.w; x++) { const t = P.tiles[l.map[y * l.w + x]]?.theme; if (t && !isTop(t)) g.add(t); }
  if (!g.size) return toast("There is no ground in the area.");
  pickTheme("Texture for the area", false, async to => { for (const k of g) if (k !== to && !await changeLook(P.levels.indexOf(l), k, to, false, a)) return; });
}
