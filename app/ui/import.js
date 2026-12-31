"use strict";
/* Bringing in pictures: PNG files, several files at once, moving GIFs and whole sheets of sprites. */
function reduceColors(list, n) {                            // list: [r, g, b, count]; median cut
  let boxes = [list];
  const width = b => [0, 1, 2].map(i => Math.max(...b.map(c => c[i])) - Math.min(...b.map(c => c[i])));
  while (boxes.length < n) {
    const k = boxes.map((b, i) => [b.length > 1 ? Math.max(...width(b)) * Math.sqrt(b.reduce((s, c) => s + c[3], 0)) : -1, i]).sort((p, q) => q[0] - p[0])[0];
    if (!k || k[0] <= 0) break;
    const b = boxes.splice(k[1], 1)[0], s = width(b), ax = s.indexOf(Math.max(...s));
    b.sort((p, q) => p[ax] - q[ax]);
    const half = b.reduce((t, c) => t + c[3], 0) / 2;
    let t = 0, cut = 0;
    while (cut < b.length - 1 && (t += b[cut][3]) < half) cut++;
    cut = clamp(cut, 1, b.length - 1);
    boxes.push(b.slice(0, cut), b.slice(cut));
  }
  return [...new Set(boxes.filter(b => b.length).map(b => { const t = b.reduce((s, c) => s + c[3], 0); return gen(...[0, 1, 2].map(i => b.reduce((s, c) => s + c[i] * c[3], 0) / t)); }))];
}
const IMPORT_TAGS = [["Stand", "Standing, or the only one", /idle|stand|still/i], ["Walk", "Walking", /walk/i], ["Jump", "Jumping", /jump/i], ["Attack", "Attacking", /attack|slash|shoot|swing|hit(?!t)/i], ["Up", "Up or climbing", /climb|ladder|up$/i],
  ["Down", "Down or ducking", /duck|crouch|down/i], ["Hurt", "Hurt", /hurt|damage|die|dead/i], ["Run", "Running fast", /run|dash/i], ["Fall", "Falling", /fall/i]];
const STEPS_OF_8 = [8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96].map(v => [v, v + " pixels"]);

/* The files as [{name, pics: [picture, ...], speed}]: files called walk1, walk2, ... belong together. */
async function readPictures(files) {
  const out = [];
  for (const f of [...files].sort((a, b) => a.name.localeCompare(b.name, "en", {numeric: true}))) {
    const base = f.name.replace(/\.\w+$/, "").slice(0, 40), pics = [];
    let speed = 0;
    try {
      if (f.type === "image/gif" && window.ImageDecoder) {
        const d = new ImageDecoder({data: await f.arrayBuffer(), type: f.type});
        await d.tracks.ready; await d.completed;
        for (let i = 0; i < Math.min(64, d.tracks.selectedTrack.frameCount); i++) { const {image} = await d.decode({frameIndex: i}); speed = speed || Math.round((image.duration || 0) * 60 / 1e6); pics.push(await createImageBitmap(image)); image.close(); }
        d.close();
      } else pics.push(await createImageBitmap(f));
    } catch (e) { throw new Error(`${f.name} could not be opened as a picture.`); }
    if (pics.some(p => p.width * p.height > 4e6)) throw new Error(`${f.name} is very large. Make it smaller than 2000 x 2000 pixels first.`);
    const name = files.length > 1 ? base.replace(/[\s_\-(]*\d+\)?$/, "") || base : base, old = out.find(g => g.name === name);
    if (old) old.pics.push(...pics); else out.push({name, pics, speed});
  }
  return out;
}
/* The picture as a canvas where the background is really see-through. */
function cleared(img, corner) {
  const c = h("canvas", {width: img.width, height: img.height}), x = c.getContext("2d", {willReadFrequently: true});
  x.drawImage(img, 0, 0);
  const all = x.getImageData(0, 0, c.width, c.height), d = all.data, [r, g, b, a] = d;
  if (corner && a > 127) { for (let i = 0; i < d.length; i += 4) if (Math.abs(d[i] - r) + Math.abs(d[i + 1] - g) + Math.abs(d[i + 2] - b) < 24) d[i + 3] = 0; x.putImageData(all, 0, 0); }
  return c;
}
/* Blocks often fill the whole sheet. The corner's colour is a background only if a whole 16 x 16 cell is nothing else. */
function emptyCell(img) {
  const c = cleared(img, true), d = c.getContext("2d").getImageData(0, 0, c.width, c.height).data, W = c.width;
  for (let y = 0; y + 16 <= c.height; y += 16) for (let x = 0; x + 16 <= W; x += 16) {
    let i = 0; while (i < 256 && d[((y + (i >> 4)) * W + x + (i & 15)) * 4 + 3] < 128) i++;
    if (i === 256) return true;
  }
  return false;
}
/* Finds the figures on a sheet by the empty space between them: rows of [x, y, w, h]. */
function findFigures(c, gap) {
  const {width: W, height: H} = c, d = c.getContext("2d").getImageData(0, 0, W, H).data, full = (x, y) => d[(y * W + x) * 4 + 3] > 127;
  const runs = (n, used) => { const out = []; let from = -1, end = 0; for (let i = 0; i < n; i++) if (used(i)) { if (from < 0) from = i; else if (i - end > gap) { out.push([from, end]); from = i; } end = i + 1; } if (from >= 0) out.push([from, end]); return out; };
  const some = (n, f) => { for (let i = 0; i < n; i++) if (f(i)) return true; return false; };
  return runs(H, y => some(W, x => full(x, y))).map(([t, b]) => runs(W, x => some(b - t, y => full(x, t + y))).map(([l, r]) => {
    const ys = runs(b - t, y => some(r - l, x => full(l + x, t + y)));
    return [l, t + ys[0][0], r - l, ys.at(-1)[1] - ys[0][0]];
  }).filter(q => q[2] * q[3] > 8)).filter(q => q.length);
}
const cutOut = (c, w, hh, sx, sy, sw, sh, k) => {           // a piece in the middle, standing on the bottom
  const out = h("canvas", {width: w, height: hh}), x = out.getContext("2d", {willReadFrequently: true}), dw = Math.max(1, Math.round(sw * k)), dh = Math.max(1, Math.round(sh * k));
  x.imageSmoothingEnabled = k < 1; x.imageSmoothingQuality = "high";
  x.drawImage(c, sx, sy, sw, sh, Math.floor((w - dw) / 2), hh - dh, dw, dh);
  return out;
};
const up8 = v => clamp(Math.ceil(v / 8) * 8, 8, 96);

/* what: "tiles" or "sprites". files: already chosen ones. loop: all the frames are one animation. */
function importPicture(what, done, files, loop) {
  const open = list => readPictures(list).then(sets => sets.length && importSets(what, done, sets, loop)).catch(oops);
  if (files) return open(files);
  const file = h("input", {type: "file", accept: "image/*", multiple: true});
  file.addEventListener("change", () => file.files.length && open([...file.files]));
  file.click();
}
function importSets(what, done, sets, loop) {
  const all = sets.flatMap(s => s.pics), img = all[0], one = all.length === 1, tiles = what === "tiles", W = Math.max(...all.map(p => p.width)), H = Math.max(...all.map(p => p.height));
  const o = {how: "whole", w: tiles ? 16 : up8(W), h: tiles ? 16 : up8(H), pal: -1, corner: !tiles || emptyCell(sets[0].pics[0]), gap: 1, tall: 0}, tags = {};
  if (one && tiles && (W > 32 || H > 32) && W <= 512 && H <= 512) o.how = "cut";
  if (one && !tiles) {
    if (H % 8 === 0 && H <= 64 && W > H && W % H === 0) Object.assign(o, {how: "cut", w: H, h: H});       // a row of square frames
    else if (findFigures(cleared(img, true), 1).flat().length > 1) o.how = "find";
  }
  const body = h("div"), names = sets.length > 1 || !one ? sets.map(s => s.name) : [];
  let result = null;
  const frames = () => {                                        // rows of canvases, all w x h
    const pics = sets.map(s => s.pics.map(p => cleared(p, o.corner)));
    if (o.how === "find") {
      const rows = findFigures(pics[0][0], o.gap), list = rows.flat();
      if (!list.length) return [];
      const mw = Math.max(...list.map(q => q[2])), mh = Math.max(...list.map(q => q[3])), k = Math.min(o.tall ? o.tall / mh : 1, 96 / mw, 96 / mh);
      o.w = up8(mw * k); o.h = up8(mh * k);
      return rows.map(r => r.map(q => cutOut(pics[0][0], o.w, o.h, ...q, k)));
    }
    if (o.how === "cut") return pics.flat(2).flatMap(c => Array.from({length: Math.floor(c.height / o.h)}, (_, y) => Array.from({length: Math.floor(c.width / o.w)}, (_, x) => cutOut(c, o.w, o.h, x * o.w, y * o.h, o.w, o.h, 1))));
    const k = Math.min(1, o.w / W, o.h / H);
    return pics.map(r => r.map(c => cutOut(c, o.w, o.h, 0, 0, c.width, c.height, k)));
  };
  const work = () => {
    const rows = frames().map(r => r.map(c => c.getContext("2d").getImageData(0, 0, o.w, o.h).data)), count = new Map(), room = 15;
    for (const d of rows.flat()) for (let i = 0; i < d.length; i += 4) if (d[i + 3] > 127) { const v = gen(d[i], d[i + 1], d[i + 2]); count.set(v, (count.get(v) || 0) + 1); }
    const row = [...(P.palettes[o.pal] || Array(16).fill("#000000"))];
    if (o.pal < 0) {
      const cs = count.size <= room ? [...count.keys()] : reduceColors([...count].map(([v, n]) => [...rgb(v), n]), room), sum = v => rgb(v).reduce((s, q) => s + q);
      cs.sort((p, q) => sum(p) - sum(q)).forEach((v, i) => row[i + 1] = v);
    }
    const usable = row.map((v, i) => [i, rgb(v)]).slice(1), near = new Map(), seen = new Set();
    const match = v => { if (!near.has(v)) { const q = rgb(v); near.set(v, usable.map(([i, p]) => [(p[0] - q[0]) ** 2 * 3 + (p[1] - q[1]) ** 2 * 6 + (p[2] - q[2]) ** 2, i]).sort((m, n) => m[0] - n[0])[0][1].toString(16)); } return near.get(v); };
    const parts = rows.map((r, n) => ({name: names[n], list: r.map(d => { let px = ""; for (let i = 0; i < d.length; i += 4) px += d[i + 3] > 127 ? match(gen(d[i], d[i + 1], d[i + 2])) : "0"; return px; })
      .filter(px => { if (/^0*$/.test(px) || tiles && seen.has(px)) return false; seen.add(px); return true; })})).filter(r => r.list.length);
    parts.forEach((r, n) => r.tag = tags[n] ?? (loop ? "Stand" : r.name && IMPORT_TAGS.find(t => t[2].test(r.name))?.[0] || (parts.length > 1 && o.how !== "whole" ? IMPORT_TAGS[n]?.[0] || "Stand" : r.list.length > 1 && !sets[0].speed ? "first" : "Stand")));
    const total = parts.reduce((s, r) => s + r.list.length, 0);
    result = {row, parts, total};
    P.palettes.push(row);
    const pics = parts.map(r => r.list.slice(0, 24).map(px => thumb(picture(px, o.w, o.h, P.palettes.length - 1), 40)));
    P.palettes.pop();
    const f = (l, k2, list, help) => { const e = h("select", {onchange: () => { o[k2] = list[e.selectedIndex][0]; work(); }}, list.map(([v, t]) => h("option", {selected: v === o[k2]}, t))); return field(l, e, help); };
    const tag = (r, n) => { const list = [...IMPORT_TAGS, ...(r.list.length > 1 ? [["first", "First standing, the rest walking"]] : [])], e = h("select", {"aria-label": "What this row shows", onchange: () => { tags[n] = list[e.selectedIndex][0]; }}, list.map(([v, t]) => h("option", {selected: v === r.tag}, t))); return e; };
    body.replaceChildren(...[
      one ? f("Picture", "how", tiles ? [["cut", "Cut it into tiles"], ["whole", "Make it one tile"]] : [["find", "Find the figures on it"], ["cut", "Cut it into equal squares"], ["whole", "It is one picture"]]) : "",
      o.how === "find" ? [f("Size", "tall", [[0, "As it is"], ...STEPS_OF_8.map(([v, t]) => [v, t + " high"])], "The tallest figure gets this height."), f("Loose parts", "gap", [[1, "Every part is a figure"], [3, "Join parts that are close"], [6, "Join more"], [12, "Join a lot"]], "Choose more if a figure was split in two.")]
        : tiles ? "" : [f("Width", "w", STEPS_OF_8), f("Height", "h", STEPS_OF_8)],
      o.pal < 0 ? h("div", {class: "f"}, h("span", {}, "These colours"), swatches(row)) : "",
      f("Colours", "pal", [[-1, "The picture's own colours"], ...P.palettes.map((_, i) => [i, "The closest in palette " + (i + 1)])], "Pictures that share a palette save room: a level can only show four palettes."),
      h("label", {class: "row"}, h("input", {type: "checkbox", checked: o.corner, onchange: e => { o.corner = e.target.checked; work(); }}), "The colour in the top left corner is see-through"),
      h("p", {}, `${total} ${tiles ? "tiles" : `frames of ${o.w} × ${o.h}`}` + (count.size > room && o.pal < 0 ? `, ${count.size} colours reduced to ${room}` : "")),
      h("div", {style: "max-height:38vh;overflow:auto"}, parts.map((r, n) => h("div", {class: "row"}, tiles || total < 2 ? "" : tag(r, n), r.name && sets.length > 1 ? h("small", {class: "dim"}, r.name) : "", pics[n], r.list.length > 24 ? "…" : "")))].flat());
  };
  work();
  dialog(all.length > 1 ? `Import ${all.length} pictures` : "Import a picture", body, [["Cancel"], ["Import", () => {
    const {row, parts, total} = result, base = sets[0].name.slice(0, 24);
    if (!total) { toast("There is nothing to import with these choices."); return false; }
    if (tiles && P.tiles.length + total > MOST_TILES) { oops(new Error(`A game can have ${MOST_TILES} tiles. You have ${P.tiles.length} and this adds ${total}.`)); return false; }
    if (!tiles && total > 64) { oops(new Error("That makes more than 64 frames. Choose a larger size or cut the picture up first.")); return false; }
    if (!tiles && P.sprites.length >= 250) { oops(new Error("A game can have 250 sprites.")); return false; }
    if (o.pal < 0) { o.pal = P.palettes.findIndex(q => q.join() === row.join()); if (o.pal < 0) { if (P.palettes.length >= PALETTES) { oops(new Error(`A game can have ${PALETTES} palettes. Use one you already have.`)); return false; } o.pal = P.palettes.push(row) - 1; } }
    if (tiles) parts.flatMap(r => r.list).forEach((px, i) => P.tiles.push({name: total > 1 ? `${base} ${i + 1}` : base, type: "solid", pal: o.pal, px}));
    else {
      const shown = parts.flatMap(r => r.list.map((px, i) => ({tag: r.tag === "first" ? i ? "Walk" : "Stand" : r.tag, px})));
      if (!shown.some(q => q.tag === "Stand")) shown.unshift({tag: "Stand", px: shown[0].px});
      P.sprites.push({name: base, w: o.w, h: o.h, pal: o.pal, speed: clamp(sets[0].speed || 8, 1, 40), frames: shown.slice(0, 64)});
    }
    sel[what] = P[what].length - 1; sel.frame = 0; if (done) done(); commit(); render();
  }, "go"]]);
}

/* ---- files dropped on the window ---- */
const hasFiles = e => e.dataTransfer && [...e.dataTransfer.types].includes("Files");
addEventListener("dragover", e => { if (hasFiles(e)) e.preventDefault(); });
addEventListener("drop", e => {
  if (!hasFiles(e)) return;
  e.preventDefault();
  const files = [...e.dataTransfer.files].filter(f => f.type.startsWith("image/"));
  if (!P || document.querySelector("dialog[open]") || game) return;
  const pack = [...e.dataTransfer.files].find(f => /\.json$/i.test(f.name));
  if (pack) return openPack(pack);
  if (!files.length) return toast("Drop a picture (PNG or GIF) or a pack.");
  if (TAB === "Sprites") importPicture("sprites", null, files); else if (TAB === "Tiles") importPicture("tiles", null, files); else bringIn(files);
});
