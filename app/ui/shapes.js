"use strict";
/* Shapes of ground: loops of all sizes, bowls, tunnels, and the user's own. A shape is lines and rounds without any picture (shapespec.py),
   and the server draws it with the texture of the level. In the level it works like a block (blocks.js). */
let SHAPES = null;                                           // {ready: [{group, shape, text}], mine: [{id, shape}]}
const shapeMade = new Map();                                 // texture and shape -> the block, on its way or here
let shapeLine = Promise.resolve();                           // one at a time, so that the server has time for other things
async function loadShapes() { SHAPES = await api("shapes"); return SHAPES; }

function shapeBlock(theme, shape) {
  const key = theme + "|" + JSON.stringify(shape);
  if (!shapeMade.has(key)) {
    const job = shapeLine.then(() => api("shape", {theme, shape})).then(b => {
      b.set = {tiles: b.tiles, walls: b.walls, pal: b.pal, pics: new Map()};
      return Object.assign(b, {kind: "stamp", block: true, theme, key: "shape/" + theme + "/" + b.code, bring: b.things, things: []});
    });
    shapeLine = job.catch(() => 0);
    job.catch(() => shapeMade.delete(key));
    if (shapeMade.size > 300) shapeMade.delete(shapeMade.keys().next().value);
    shapeMade.set(key, job);
  }
  return shapeMade.get(key);
}
const OTHER_WAY = {springside: "springleft", springleft: "springside", rollgate: "rollgateleft", rollgateleft: "rollgate"};
function flipShape(s) {
  const w = s.w * 16, spots = q => q.map(([x, y]) => [s.w - 1 - x, y]), out = {...s, steps: s.steps.map(t => ({...t, pts: t.pts.map(([x, y]) => [w - x, y])}))};
  for (const k of ["coins", "pads"]) if (s[k]) out[k] = spots(s[k]);
  if (s.things) out.things = s.things.map(([id, x, y]) => [OTHER_WAY[id] || id, s.w - 1 - x, y]);
  return out;
}
/* New loops are always part of the ground. Old shapes with a ring on posts stay as they are where they were laid. */
const builtIn = shape => shape.steps.some(s => s.do === "loop" && !s.rock) ? {...shape, steps: shape.steps.map(s => s.do === "loop" ? {...s, rock: true} : s)} : shape;
const LOOPS = ["Small loop", "Big loop"];                     // what the shelves offer in every look
function loopShapes() {
  if (!SHAPES) { SHAPES = {ready: [], mine: []}; loadShapes().then(() => { if (TAB === "Levels") render(); }, () => { SHAPES = null; }); }
  return SHAPES.ready.map(q => q.shape).filter(s => LOOPS.includes(s.name));
}
/* In the hand, together with the things it brings along. */
async function useShape(theme, shape, use) {
  try {
    const b = await shapeBlock(theme, builtIn(shape));
    for (const id of new Set(b.bring.map(t => t[0]))) if (!P.objects.some(o => o.lib === id)) await addPart("object", id);
    (use || setBrush)(b);
  } catch (e) { oops(e); }
}
/* The numbers of these tiles in another look: the same place in the same shape. */
async function shapeTwins(tiles, to) {
  const out = new Map(), made = {};
  for (const v of new Set(tiles)) {
    const [, code, at] = /^Shape (\w+) (\d+)/.exec(P.tiles[v].role), shape = P.shapes?.[code];
    if (!shape) continue;
    if (!(code in made)) { const b = await shapeBlock(to, shape).catch(() => null), n = b && blockTiles(b); made[code] = n && {b, n}; }
    const q = made[code], c = q ? q.b.cells[+at] : -1;
    if (c >= 0) out.set(v, q.n[c]);
  }
  return out;
}
/* The loop a tile belongs to: how far in its foot is, how high it is and what run-up it needs, in tiles. */
function shapeLoop(t) {
  const m = /^Shape (\w+) (\d+)/.exec(t.role || ""), s = m && P.shapes?.[m[1]];
  if (!s) return null;
  const x = m[2] % s.w * 16 + 8, near = s.steps.filter(q => q.do === "loop").sort((a, b) => Math.abs(a.pts[0][0] - x) - Math.abs(b.pts[0][0] - x))[0];
  if (!near) return null;
  const [rx, ry] = near.r;
  return {foot: Math.max(0, Math.round((x - near.pts[0][0] + rx) / 16)), high: Math.ceil(ry / 8) + 2, need: Math.max(6, Math.round(ry / 7))};
}

/* ---- the list at the left of the level ---- */
function shapeButton(id, shape, text, use, {size = 72, ...more} = {}) {
  const pic = h("span", {class: "wait"}), code = lv.brush.shape && lv.brush.theme === id && lv.brush.shape.name === shape.name;
  shapeBlock(id, builtIn(shape)).then(b => pic.replaceWith(blockThumb(b, size))).catch(() => { pic.textContent = "?"; });
  const t = [shape.name, text].filter(Boolean).join(". ");
  return btn([pic, h("small", {}, shape.name)], () => useShape(id, shape, use), {class: "stamp" + (code ? " on" : ""), title: t, "aria-label": t, ...more});
}
function shapeShelf(id, use) {
  if (!SHAPES) { SHAPES = {ready: [], mine: []}; loadShapes().then(() => { if (TAB === "Levels") render(); }, () => { SHAPES = null; }); }
  const open = lv.open = lv.open || {}, known = new Set([...SHAPES.mine, ...SHAPES.ready].map(q => JSON.stringify(q.shape.steps)));
  const fold = (name, first, body) => h("details", {open: open["s/" + name] ?? first, ontoggle: e => { if (!!(open["s/" + name] ?? first) !== e.target.open) { open["s/" + name] = e.target.open; render(); } }}, h("summary", {}, name),
    open["s/" + name] ?? first ? h("div", {class: "stamps blocks"}, body()) : "");
  const here = Object.values(P.shapes || {}).filter(s => !known.has(JSON.stringify(s.steps)));
  return h("div", {}, [...new Set(SHAPES.ready.map(q => q.group))].map(k => fold(k, false, () => SHAPES.ready.filter(q => q.group === k).map(q => shapeButton(id, q.shape, q.text, use)))),
    fold("My shapes", true, () => [...SHAPES.mine.map(q => shapeButton(id, q.shape, "Right-click to change it", use, {oncontextmenu: e => { e.preventDefault(); shapeMaker(id, q.shape, q.id); }})), ...here.map(s => shapeButton(id, s, "Only in this game. Right-click to change and save it", use, {oncontextmenu: e => { e.preventDefault(); shapeMaker(id, s); }}))]),
    h("div", {class: "row"}, btn("✎ Make a shape", () => shapeMaker(id), {class: "small", help: "Draw your own loop, tunnel or hill. It gets the texture by itself."}), btn("My shapes …", () => myShapes(id), {class: "small", help: "Change, remove, share or bring in shapes"})));
}

/* ---- keeping and sharing ---- */
async function keepShape(shape, id) {
  const old = SHAPES.mine.find(q => q.id !== id && q.shape.name.toLowerCase() === shape.name.toLowerCase());
  if (old && !await sure(`Replace the "${old.shape.name}" you have saved?`)) return null;
  const r = await api("keepshape", {id: old ? old.id : id, shape});
  await loadShapes();
  return r.id;
}
function shareShapes(list, name) {
  const a = h("a", {href: URL.createObjectURL(new Blob([JSON.stringify({app: "Ebbur Studio", shapes: list}, null, 1)], {type: "application/json"})), download: (name.replace(/[^\w -]/g, "").trim() || "shapes") + ".shape.json"});
  document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 5000);
  toast("Saved as a file in your downloads. Send it to a friend, who opens it with Bring in.");
}
/* A file from somebody else. The server only lets through what belongs in a shape. */
async function readShapes(file) {
  if (file.size > 2e6) throw new Error("This file is too big to be shapes.");
  let d; try { d = JSON.parse(await file.text()); } catch (e) { throw new Error("This file has no shapes in it."); }
  const list = Array.isArray(d?.shapes) ? d.shapes : d?.steps ? [d] : [];
  if (!list.length) throw new Error("This file has no shapes in it.");
  let n = 0;
  if (!SHAPES?.ready.length) await loadShapes();
  const names = new Set(SHAPES.mine.map(q => q.shape.name.toLowerCase())), same = new Set(SHAPES.mine.map(q => JSON.stringify(q.shape.steps)));
  try {
    for (const s of list.slice(0, 100)) {
      if (same.has(JSON.stringify(s?.steps))) continue;
      let name = String(s?.name || "Shape").slice(0, 36), k = 2;
      const plain = name; while (names.has(name.toLowerCase())) name = plain + " " + k++;
      await api("keepshape", {shape: {...s, name}}); names.add(name.toLowerCase()); n++;
    }
  } finally { await loadShapes(); }
  return n;
}
function bringShapes(done) {
  const f = h("input", {type: "file", accept: ".json"});
  f.onchange = async () => { try { const n = await readShapes(f.files[0]); toast(n ? `${n} new ${n === 1 ? "shape" : "shapes"} under My shapes.` : "You have these already."); done(); } catch (e) { oops(e); } };
  f.click();
}
async function myShapes(id) {
  try { await loadShapes(); } catch (e) { return oops(e); }
  const box = h("div"), again = () => { show(); render(); };
  const show = () => box.replaceChildren(h("p", {class: "note"}, SHAPES.mine.length ? "Your shapes work in all your games and with every texture." : "You have no shapes of your own yet."),
    ...SHAPES.mine.map(q => h("div", {class: "myshape"}, shapeButton(id, q.shape, "", b => { d.done(); setBrush(b); }), h("div", {class: "row"},
      btn("Change", () => { d.done(); shapeMaker(id, q.shape, q.id); }, {class: "small"}), btn("Save as file", () => shareShapes([q.shape], q.shape.name), {class: "small", help: "To share it with others"}),
      btn("Remove", async () => { if (!await sure(`Remove "${q.shape.name}"? Games that already use it keep it.`)) return; try { await api("dropshape", {id: q.id}); await loadShapes(); } catch (e) { return oops(e); } again(); }, {class: "small danger"})))),
    h("div", {class: "row"}, btn("Bring in …", () => bringShapes(again), {help: "Open a file with shapes that somebody has shared"}), SHAPES.mine.length > 1 ? btn("Save all as one file", () => shareShapes(SHAPES.mine.map(q => q.shape), "My shapes")) : ""));
  show(); const d = dialog("My shapes", box);
}
async function moreShapes(ids) {                             // the easy page: every shape there is, in the look you choose
  try { await loadShapes(); } catch (e) { return oops(e); }
  const box = h("div", {class: "wide"}), hold = {id: ids[0]}, take = b => { d.done(); setBrush(b); };
  const show = () => box.replaceChildren(ids.length > 1 ? field("Look", options(hold, "id", ids.map(k => [k, themeName(k)]), show)) : "",
    ...[...new Set(SHAPES.ready.map(q => q.group))].flatMap(k => [h("h3", {}, k), h("div", {class: "stamps blocks"}, SHAPES.ready.filter(q => q.group === k).map(q => shapeButton(hold.id, q.shape, q.text, take)))]),
    SHAPES.mine.length ? h("h3", {}, "My shapes") : "", h("div", {class: "stamps blocks"}, SHAPES.mine.map(q => shapeButton(hold.id, q.shape, "", take))),
    h("div", {class: "row"}, btn("✎ Make a shape", () => { d.done(); shapeMaker(hold.id); }), btn("My shapes …", () => { d.done(); myShapes(hold.id); })));
  show(); const d = dialog("More shapes", box);
}
