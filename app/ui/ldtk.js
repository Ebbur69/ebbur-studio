"use strict";
/* Reads levels made in LDtk (https://ldtk.io): the .ldtk file and the pictures its tiles come from. */
const LDTK_TYPES = [["solid", "Solid"], ["empty", "Just for looks"], ["oneway", "Stand on, jump up through"], ["ladder", "Ladder"], ["slow", "Water, slow"], ["hazard", "Hurts"], ["ice", "Ice"], ["goal", "Goal"], ["ledge", "Jump down only"], ["water", "Needs a raft"]];
function ldtkType(name) {
  const g = [[/ladder|climb|vine|rope/, "ladder"], [/one.?way|semi|platform/, "oneway"], [/water|liquid|mud|swamp/, "slow"], [/spike|lava|hazard|danger|death|trap|acid/, "hazard"], [/\bice|icy/, "ice"], [/exit|goal|finish/, "goal"], [/bg|back|empty|air|deco|void|floor_?tile/, "empty"]].find(([r]) => r.test((name || "").toLowerCase()));
  return g ? g[1] : "solid";
}
function ldtkObject(name) {
  const n = name.toLowerCase(), k = [[/player|hero|start|spawn/, ["player"]], [/coin|gem|collect|gold|treasure|pickup|item/, ["collectible"]], [/heart|health|potion/, ["heart"]], [/key/, ["key"]], [/door/, ["door", "goal"]], [/exit|goal|finish|flag|end/, ["goal"]],
    [/check|save/, ["checkpoint"]], [/spring|bounce/, ["spring"]], [/plat|lift|elev/, ["platform"]], [/spike|trap/, ["spikes"]], [/sign|text|npc/, ["sign"]], [/mob|enem|monster|slime|bat|boss/, ["enemy_walk", "enemy_chase", "enemy_fly", "enemy_stand"]]].find(([r]) => r.test(n));
  const same = P.objects.findIndex(o => o.name.toLowerCase() === n);
  if (same >= 0 || !k) return same;
  for (const q of k[1]) { const i = P.objects.findIndex(o => o.kind === q); if (i >= 0) return i; }
  return -1;
}
const baseName = p => (p || "").split(/[\\/]/).pop().toLowerCase();

function importLdtk() {
  const pick = h("input", {type: "file", multiple: true, accept: ".ldtk,.ldtkl,.json,image/*"});
  pick.addEventListener("change", () => readLdtk([...pick.files]).catch(oops));
  dialog("Import from LDtk", h("div", {}, h("p", {}, "Choose the .ldtk file and, in the same window, the pictures its tiles are drawn with. Hold Ctrl to choose several files."),
    h("p", {class: "note"}, "If the project saves its levels in separate files, choose those .ldtkl files as well.")), [["Cancel"], ["Choose files…", () => pick.click(), "go"]]);
}

async function readLdtk(files) {
  const main = files.find(f => /\.(ldtk|json)$/i.test(f.name));
  if (!main) throw new Error("Choose the .ldtk file too, together with its pictures.");
  let d;
  try { d = JSON.parse(await main.text()); } catch (e) { d = null; }
  if (!d?.defs?.layers || !Array.isArray(d.levels)) throw new Error("That is not an LDtk project.");
  const levels = d.levels.length ? d.levels : (d.worlds || []).flatMap(w => w.levels);
  for (const [i, l] of levels.entries()) if (!l.layerInstances && l.externalRelPath) {
    const f = files.find(q => q.name.toLowerCase() === baseName(l.externalRelPath));
    if (f) levels[i] = {...l, ...JSON.parse(await f.text())};
  }
  const ready = levels.filter(l => l.layerInstances);
  if (!ready.length) throw new Error("This project keeps its levels in separate files. Choose the .ldtkl files too.");
  const sets = {}, missing = [];
  for (const t of d.defs.tilesets) {
    const f = t.relPath && files.find(q => q.name.toLowerCase() === baseName(t.relPath));
    if (f) { try { sets[t.uid] = {img: await createImageBitmap(f), size: t.tileGridSize}; } catch (e) { missing.push(baseName(t.relPath)); } }
    else if (t.relPath && ready.some(l => l.layerInstances.some(y => y.__tilesetDefUid === t.uid && y.gridTiles.length + y.autoLayerTiles.length))) missing.push(baseName(t.relPath));
  }
  const values = [], layers = [], things = [];                // what the dialog asks about
  for (const y of d.defs.layers) for (const v of y.intGridValues || []) if (ready.some(l => l.layerInstances.some(q => q.layerDefUid === y.uid && q.intGridCsv.includes(v.value))))
    values.push({uid: y.uid, value: v.value, color: v.color, name: v.identifier || y.identifier + " " + v.value, type: ldtkType(v.identifier || y.identifier)});
  for (const y of d.defs.layers) { const used = ready.flatMap(l => l.layerInstances.filter(q => q.layerDefUid === y.uid && q.gridTiles.length + q.autoLayerTiles.length)); if (used.length) layers.push({uid: y.uid, name: y.identifier, on: used.some(q => q.visible !== false), type: values.length ? "empty" : ldtkType(y.identifier)}); }
  for (const l of ready) for (const y of l.layerInstances) for (const e of y.entityInstances) if (!things.some(t => t.name === e.__identifier)) things.push({name: e.__identifier, o: ldtkObject(e.__identifier)});
  const o = {which: -1, mode: "platformer", scale: 1, pals: 2};
  const sel_ = (list, now, f) => { const e = h("select", {onchange: () => f(list[e.selectedIndex][0])}, list.map(([v, t]) => h("option", {selected: v === now}, t))); return e; };
  const objects = [[-1, "Leave out"], ...P.objects.map((q, i) => [i, q.name])];
  const body = h("div", {class: "wide"},
    missing.length ? h("div", {class: "warn"}, h("p", {}, "These pictures were not chosen, so their tiles will be missing: " + [...new Set(missing)].join(", ")), btn("Choose the files again", () => { box.done(); importLdtk(); }, {class: "small"})) : "",
    field("Levels", sel_([[-1, `All ${ready.length}`], ...ready.map((l, i) => [i, `${l.identifier} (${l.pxWid} × ${l.pxHei} pixels)`])], -1, v => o.which = v)),
    field("Kind of level", sel_(MODES, o.mode, v => o.mode = v)),
    field("Size", sel_([[1, "As it was drawn"], [2, "Twice as large"]], 1, v => o.scale = v), "Tiles in Ebbur Studio are 16 pixels. Levels drawn with 8 pixel tiles can be made twice as large."),
    field("Colours", sel_([[1, "15"], [2, "30"], [3, "45"]], 2, v => o.pals = v), "A level has room for 60 colours, and the hero and the enemies need some of them."),
    values.length ? h("div", {}, h("h3", {}, "What the painted areas do"), values.map(v => field(v.name, sel_(LDTK_TYPES, v.type, q => v.type = q)))) : "",
    layers.length ? h("div", {}, h("h3", {}, "Layers with pictures"), layers.map(y => h("div", {class: "row"}, h("label", {class: "row grow"}, h("input", {type: "checkbox", checked: y.on, onchange: e => y.on = e.target.checked}), y.name), values.length ? "" : sel_(LDTK_TYPES, y.type, q => y.type = q)))) : "",
    things.length ? h("div", {}, h("h3", {}, "Things"), things.map(t => field(t.name, sel_(objects, t.o, q => t.o = q)))) : "");
  const box = dialog("Import from LDtk", body, [["Cancel"], ["Import", () => { try { makeLdtk(o.which < 0 ? ready : [ready[o.which]], {...o, values, layers, things, sets}); } catch (e) { oops(e); return false; } }, "go"]]);
}

function makeLdtk(list, o) {
  const notes = [], cells = new Map(), made = [];              // cells: every different 16 x 16 picture
  if (P.levels.length + list.length > 99) throw new Error("A game can have 99 levels.");
  for (const l of list) {
    const z = o.scale, lw = Math.ceil(l.pxWid * z / 16), lh = Math.ceil(l.pxHei * z / 16), w = clamp(lw, 20, 1000), hh = clamp(lh, 13, Math.min(1000, Math.floor(30000 / w))), top = hh - lh;
    if (w < lw || hh < lh) notes.push(`${l.identifier} was too large and was cut to ${w} × ${hh} tiles.`);
    const c = h("canvas", {width: w * 16, height: hh * 16}), x = c.getContext("2d", {willReadFrequently: true}), votes = Array.from({length: w * hh}, () => ({}));
    x.imageSmoothingEnabled = false;
    const vote = (px, py, size, type) => {                    // how much of each 16 x 16 square is of each type
      const s = size * z, x0 = px * z, y0 = py * z + top * 16;
      for (let cy = Math.max(0, Math.floor(y0 / 16)); cy < Math.min(hh, Math.ceil((y0 + s) / 16)); cy++) for (let cx = Math.max(0, Math.floor(x0 / 16)); cx < Math.min(w, Math.ceil((x0 + s) / 16)); cx++)
        votes[cy * w + cx][type] = (votes[cy * w + cx][type] || 0) + (Math.min(x0 + s, cx * 16 + 16) - Math.max(x0, cx * 16)) * (Math.min(y0 + s, cy * 16 + 16) - Math.max(y0, cy * 16));
    };
    const drawn = l.layerInstances.some(y => o.layers.find(q => q.uid === y.layerDefUid)?.on && o.sets[y.__tilesetDefUid]);
    for (const y of [...l.layerInstances].reverse()) {         // the first one in the file is in front
      const ox = y.__pxTotalOffsetX || 0, oy = y.__pxTotalOffsetY || 0, g = y.__gridSize, q = o.layers.find(k => k.uid === y.layerDefUid), set = o.sets[y.__tilesetDefUid];
      (y.intGridCsv || []).forEach((v, i) => {
        const k = v && o.values.find(e => e.uid === y.layerDefUid && e.value === v);
        if (!k) return;
        const px = i % y.__cWid * g + ox, py = Math.floor(i / y.__cWid) * g + oy;
        if (k.type !== "empty") vote(px, py, g, k.type);
        if (!drawn) { x.fillStyle = k.color; x.fillRect(px * z, py * z + top * 16, g * z, g * z); }
      });
      if (!q?.on) continue;
      for (const t of [...y.gridTiles, ...y.autoLayerTiles]) {
        const px = t.px[0] + ox, py = t.px[1] + oy, s = set ? set.size : g;
        if (!o.values.length && q.type !== "empty") vote(px, py, s, q.type);
        if (!set) continue;
        x.save(); x.globalAlpha = (y.__opacity ?? 1) * (t.a ?? 1);
        x.translate((px + (t.f & 1 ? s : 0)) * z, (py + (t.f & 2 ? s : 0)) * z + top * 16); x.scale(t.f & 1 ? -z : z, t.f & 2 ? -z : z);
        x.drawImage(set.img, t.src[0], t.src[1], s, s, 0, 0, s, s); x.restore();
      }
    }
    const map = [], d = x.getImageData(0, 0, w * 16, hh * 16).data;
    for (let cy = 0; cy < hh; cy++) for (let cx = 0; cx < w; cx++) {
      const best = Object.entries(votes[cy * w + cx]).sort((a, b) => b[1] - a[1])[0], type = best && best[1] >= 128 ? best[0] : "empty", px = [];
      for (let j = 0; j < 16; j++) for (let i = 0; i < 16; i++) { const n = ((cy * 16 + j) * w * 16 + cx * 16 + i) * 4; px.push(d[n + 3] < 128 ? "" : gen(d[n], d[n + 1], d[n + 2])); }
      if (type === "empty" && !px.some(v => v)) { map.push(null); continue; }
      const key = type + px.join();
      if (!cells.has(key)) cells.set(key, {type, px, n: 0});
      const cell = cells.get(key); cell.n++; map.push(cell);
    }
    const found = [];
    for (const y of l.layerInstances) for (const e of y.entityInstances) {
      const k = o.things.find(t => t.name === e.__identifier);
      if (!k || k.o < 0) continue;
      const mx = (e.px[0] + (y.__pxTotalOffsetX || 0) + (0.5 - e.__pivot[0]) * e.width) * z, my = (e.px[1] + (y.__pxTotalOffsetY || 0) + (1 - e.__pivot[1]) * e.height) * z - 1;
      const q = {o: k.o, x: clamp(Math.floor(mx / 16), 0, w - 1), y: clamp(Math.floor(my / 16) + top, 0, hh - 1)};
      if (!found.some(f => f.x === q.x && f.y === q.y)) found.push(q);
    }
    const hero = q => P.objects[q.o].kind === "player", heroes = found.filter(hero), rest = found.filter(q => !hero(q));
    if (!heroes.length) {
      const p = P.objects.findIndex(b => b.kind === "player"), free = (i, j) => { const t = map[j * w + i]; return !t || t.type === "empty"; };
      let at = [2, hh >> 1];
      find: for (let i = 1; i < w; i++) for (let j = hh - 2; j > 0; j--) if (free(i, j) && free(i, j - 1) && (o.mode !== "platformer" || !free(i, j + 1))) { at = [i, j]; break find; }
      if (p >= 0) heroes.push({o: p, x: at[0], y: at[1]});
    }
    if (rest.length > 98) notes.push(`${l.identifier} had ${rest.length + 1} things. A level has room for 99.`);
    made.push({l, w, hh, map, things: [heroes[0], ...rest.slice(0, 98)].filter(Boolean)});
  }

  // one or more groups of 15 colours; every square uses the group that fits it best
  const all = [...cells.values()], tone = new Map(), dist = (a, b) => (a[0] - b[0]) ** 2 * 3 + (a[1] - b[1]) ** 2 * 6 + (a[2] - b[2]) ** 2;
  const rgbOf = v => { if (!tone.has(v)) tone.set(v, rgb(v)); return tone.get(v); };
  for (const c of all) { c.has = new Map(); for (const v of c.px) if (v) c.has.set(v, (c.has.get(v) || 0) + 1); }
  const colours = group => { const t = new Map(); for (const c of group) for (const [v, n] of c.has) t.set(v, (t.get(v) || 0) + n * Math.min(c.n, 20)); return t; };
  const total = colours(all), reduce = t => t.size <= 15 ? [...t.keys()] : reduceColors([...t].map(([v, n]) => [...rgbOf(v), n]), 15);
  const miss = (c, row) => { let s = 0; for (const [v, n] of c.has) s += n * Math.min(...row.map(q => dist(rgbOf(v), rgbOf(q)))); return s; };
  let rows = [reduce(total)];
  while (total.size > 15 && rows.length < o.pals) {            // split off what fits worst, then let everybody choose again
    const worst = [...all].sort((a, b) => miss(b, rows[b.g || 0]) * b.n - miss(a, rows[a.g || 0]) * a.n).slice(0, Math.max(1, Math.ceil(all.length / (rows.length + 2))));
    rows.push(reduce(colours(worst)));
    for (let k = 0; k < 6; k++) {
      for (const c of all) { const e = rows.map(r => r.length ? miss(c, r) : 1e12); c.g = e.indexOf(Math.min(...e)); }
      rows = rows.map((r, i) => { const t = colours(all.filter(c => c.g === i)); return t.size ? reduce(t) : r; });
    }
  }
  if (total.size > rows.reduce((s, r) => s + r.length, 0)) notes.push(`${total.size} colours became ${new Set(rows.flat()).size}.`);
  const pals = rows.map(r => {
    const row = Array(16).fill("#000000"); [...r].sort((p, q) => rgbOf(p).reduce((s, v) => s + v) - rgbOf(q).reduce((s, v) => s + v)).forEach((v, i) => row[i + 1] = v);
    const i = P.palettes.findIndex(q => q.join() === row.join());
    return i >= 0 ? i : {row};
  });
  if (P.palettes.length + pals.filter(p => p.row).length > PALETTES) throw new Error(`A game can have ${PALETTES} palettes.`);
  const table = rows.map(() => new Map()), rowOf = i => pals[i].row || P.palettes[pals[i]];
  for (const c of all) {
    const g = c.g || 0, row = rowOf(g);
    c.out = c.px.map(v => { if (!v) return "0"; const t = table[g]; if (!t.has(v)) { let b = 1; for (let i = 2; i < 16; i++) if (dist(rgbOf(v), rgb(row[i])) < dist(rgbOf(v), rgb(row[b]))) b = i; t.set(v, b.toString(16)); } return t.get(v); }).join("");
    c.id = `${c.type} ${g} ${c.out}`;
  }

  // no more than 250 different tiles in a level: the rarest become the one most like them
  const swap = new Map();
  for (const m of made) {
    const n = new Map(); for (const c of m.map) if (c) n.set(c.id, {c, n: (n.get(c.id)?.n || 0) + 1});
    const order = [...n.values()].sort((a, b) => b.n - a.n), keep = order.slice(0, 250), own = new Map();
    const paint = c => c.paint ||= [...c.out].map(v => v === "0" ? null : rgb(rowOf(c.g || 0)[parseInt(v, 16)]));
    for (const {c} of order.slice(250)) {
      let best = null, score = Infinity;
      for (const k of keep) {
        if (k.c.type !== c.type) continue;
        const a = paint(c), b = paint(k.c); let s = 0;
        for (let i = 0; i < 256 && s < score; i++) s += !a[i] !== !b[i] ? 2e5 : a[i] ? dist(a[i], b[i]) : 0;
        if (s < score) { score = s; best = k.c; }
      }
      own.set(c.id, best || keep[0].c);
    }
    if (order.length > 250) notes.push(`${m.l.identifier} had ${order.length} different tiles. The rarest ${order.length - 250} were replaced by similar ones.`);
    m.map = m.map.map(c => c && (own.get(c.id) || c));
  }
  const need = new Set(made.flatMap(m => m.map.filter(Boolean).map(c => c.id)));
  if (P.tiles.length + need.size > MOST_TILES) throw new Error(`A game can have ${MOST_TILES} tiles. You have ${P.tiles.length} and this adds ${need.size}.`);
  const pal = pals.map(p => p.row ? P.palettes.push(p.row) - 1 : p), look = P.levels[sel.levels];
  for (const m of made) {
    const map = m.map.map(c => { if (!c) return 0; if (!swap.has(c.id)) swap.set(c.id, P.tiles.push({name: "LDtk " + (swap.size + 1), type: c.type, pal: pal[c.g || 0], px: c.out}) - 1); return swap.get(c.id); });
    P.levels.push({name: (m.l.identifier || "Level").replace(/_/g, " ").slice(0, 38), mode: o.mode, sky: gen(...rgb(m.l.__bgColor || "#6db6ff")), music: look?.music ?? -1, parallax: "medium", camera: "follow", scroll: 1, back: null, picture: -1, w: m.w, h: m.hh, map, things: m.things});
  }
  sel.levels = P.levels.length - made.length;
  Object.assign(lv, {thing: -1, area: null, x: 0, y: o.mode === "platformer" ? 1e6 : 0, world: false, brush: null, layer: 0});
  commit(); render();
  if (notes.length) dialog("Imported", h("div", {}, notes.map(t => h("p", {}, t)))); else toast(made.length > 1 ? `${made.length} levels were imported.` : "The level was imported.");
}
