/* Ready-made layouts under "+ New": whole levels with ground, obstacles, enemies and a goal, see layouts.py. */
const LAYOUT_LOOKS = {topdown: ["village", "dungeon"], race: ["road", "snowroad"], sport: ["pitch", "rink", "court"], map: ["worldmap"]};
let layoutList = null;
const layoutParts = new Map();                               // what the server built, by layout and look
async function layoutOf(id, look) {
  const key = id + "|" + (look || "");
  if (!layoutParts.has(key)) {
    if (layoutParts.size > 60) layoutParts.clear();
    layoutParts.set(key, await api("layouts", {id, theme: look || undefined}));
  }
  return layoutParts.get(key);
}

function drawLayout(r) {                                     // the whole level, 8 points for each tile, without touching the game
  const l = r.level, c = h("canvas", {width: l.w * 8, height: l.h * 8}), x = c.getContext("2d"), done = new Map();
  l.map.forEach((v, i) => {
    if (!v) return;
    const t = r.tiles[v], a = i % l.w, b = Math.floor(i / l.w), up = r.tiles[l.map[i - l.w]], key = [v, up?.drop ? l.map[i - l.w] : "", t.mask ? (a & 7) + 8 * (b & 7) : ""].join();
    if (!done.has(key)) done.set(key, libPicture(dress(t, up, r.walls[t.wall], a, b), 16, 16, r.palettes[t.pal]));
    x.drawImage(done.get(key), a * 8, b * 8, 8, 8);
  });
  for (const t of l.things) {
    const s = r.sprites[r.objects[t.o].sprite];
    x.drawImage(libPicture(firstFrame(s), s.w, s.h, r.palettes[s.pal]), t.x * 8 + 4 - s.w / 4, t.y * 8 + 8 - s.h / 2, s.w / 2, s.h / 2);
  }
  return c;
}
function layoutCard(r, whole) {                              // a card shows the start; the wide picture below shows everything
  const l = r.level, w = whole ? 720 : 240, hh = whole ? 150 : 120, c = h("canvas", {width: w, height: hh, class: whole ? "plan" : ""}), x = c.getContext("2d"), all = drawLayout(r);
  const back = r.back || (l.picture >= 0 ? r.pictures[l.picture] : null);
  x.fillStyle = back?.sky || l.sky; x.fillRect(0, 0, w, hh);
  if (back) {                                                // the background beside itself, as high as the card
    const p = libPicture(back.px, back.w, back.h, Array.isArray(back.pal) ? back.pal : r.palettes[back.pal]), bw = back.w * hh / back.h;
    for (let a = 0; a < w; a += bw) x.drawImage(p, a, 0, bw, hh);
  }
  const start = l.things.find(t => r.objects[t.o].kind === "player") || {x: 0, y: 0}, tall = l.h > 40;
  if (!whole) {
    const sw = Math.min(all.width, 400), sh = sw / 2, sx = clamp(start.x * 8 - sw / 3, 0, all.width - sw), sy = all.height <= sh ? (all.height - sh) / 2 : clamp(start.y * 8 - sh * .7, 0, all.height - sh);
    x.drawImage(all, sx, sy, sw, sh, 0, 0, w, hh);
  } else if (tall) {                                         // a tall level lies in strips beside each other, the start at the bottom left
    const n = Math.max(1, Math.min(12, Math.round(Math.sqrt(l.h * w / hh / (l.w + 1))))), ph = all.height / n, z = Math.min(hh / ph, w / n / (all.width + 8));
    for (let i = 0; i < n; i++) x.drawImage(all, 0, all.height - ph * (i + 1), all.width, ph, (w - n * (all.width + 8) * z) / 2 + i * (all.width + 8) * z, hh - ph * z, all.width * z, ph * z);
  } else { const z = Math.min(w / all.width, hh / all.height, 1); x.drawImage(all, (w - all.width * z) / 2, hh - all.height * z, all.width * z, all.height * z); }
  return c;
}

function layoutPicker(o, changed) {                          // o.layout: the picked one, "" is an empty level as before
  const box = h("div");
  let turn = 0;
  o.layout = "";
  const show = async () => {
    const mine = ++turn;
    try {
      layoutList = layoutList || await api("layouts", {});
      const list = layoutList.filter(q => q.mode === o.mode);
      if (mine !== turn) return;
      if (!list.length) return box.replaceChildren();
      const cards = list.map(q => btn([h("canvas", {width: 240, height: 120}), q.name], () => { o.layout = q.id; changed(); }, {class: "look" + (q.id === o.layout ? " on" : ""), title: q.about}));
      const wide = h("div", {class: "planbox"}), now = list.find(q => q.id === o.layout);
      if (now) wide.append(h("p", {class: "note"}, now.about + " Everything can be moved and changed afterwards."), h("canvas", {width: 720, height: 150, class: "plan"}));
      const top = box.closest("dialog")?.scrollTop;
      box.replaceChildren(h("h3", {}, "Start with"), h("div", {class: "looks plans"}, btn([h("canvas", {width: 240, height: 120}), "Empty level"], () => { o.layout = ""; changed(); }, {class: "look" + (o.layout ? "" : " on"), title: "Only the ground"}), cards), wide);
      if (top) box.closest("dialog").scrollTop = top;
      const look = LAYOUT_LOOKS[o.mode] && !LAYOUT_LOOKS[o.mode].includes(o.look) ? undefined : o.look, back = o.pic ? LIB.pictures[o.pic] : null;
      for (const [i, q, large] of [...(now ? [[0, now, true]] : []), ...list.map((q, i) => [i, q])]) {
        const r = {...await layoutOf(q.id, look), back};
        if (mine !== turn) return;
        if (large) wide.querySelector("canvas").replaceWith(layoutCard(r, true)); else cards[i].querySelector("canvas").replaceWith(layoutCard(r));
      }
    } catch (e) { if (mine === turn) box.replaceChildren(h("p", {class: "note"}, "The layouts could not be shown: " + e.message)); }
  };
  return {box, show};
}

function heroFor(l) {                                        // the hero this game already has for such a level, or the one that came with the layout
  const made = P.objects[l.things.find(isHero)?.o], old = [P.levels[sel.levels], ...P.levels].filter(q => q && q.mode === l.mode && (q.camera === "3d") === (l.camera === "3d"));
  for (const q of old) { const i = q.things.find(isHero)?.o, b = P.objects[i]; if (b && !q.things.some(t => P.objects[t.o]?.kind === "spot") && !!b.momentum === !!made?.momentum) return i; }
  return P.objects.indexOf(made);
}
async function buildLayout(o, name) {
  const before = JSON.stringify(P), at = sel.levels;
  try {
    if (P.levels.length >= 99) throw new Error("A game can have 99 levels.");
    const now = P.levels[sel.levels], l = takeLevel(structuredClone(await layoutOf(o.layout, o.look))), p = l.things.find(isHero);
    if (p) p.o = heroFor(l);
    if (o.pic) { const r = await addPart("picture", o.pic); if (!r) return; l.picture = r.pictures[0]; l.sky = P.pictures[l.picture].sky || l.sky; }
    if (l.mode === "map") {                                  // the places lead to the levels of the game, in order
      const ways = P.levels.map((q, i) => i).filter(i => P.levels[i].mode !== "map");
      l.things.forEach(t => { if (P.objects[t.o].kind === "enter") t.to = ways[t.to] ?? -1; });
    }
    Object.assign(l, {name: name || "Level", music: now?.music ?? -1});
    sel.levels = P.levels.push(l) - 1;
    Object.assign(lv, {brush: null, thing: -1, area: null, tool: "Draw", layer: 0, weak: null, go: "start", world: false});
    const all = l.things.length;
    await slim(sel.levels);
    commit(); render();
    if (l.things.length < all) toast("Some enemies stayed out: their pictures did not fit beside this look.");
  } catch (e) { P = JSON.parse(before); roles = null; sel.levels = at; render(); oops(e); }
}
