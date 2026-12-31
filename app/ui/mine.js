"use strict";
/* The user's own library: things and blocks that can be used in every game. Kept by mine.py. */
let MINE = null;
async function loadMine() { MINE = (await api("mine")).things; return MINE; }

/* Everything a thing needs: its pictures, colours and the things it leaves behind. */
function packThing(start) {
  const kit = {palettes: [], sprites: [], pictures: [], objects: [], tiles: [], sounds: []}, from = {sprites: [], objects: [], palettes: []};
  const put = (list, i, make) => { if (!P[list][i]) return -1; let n = from[list].indexOf(i); if (n < 0) { n = from[list].push(i) - 1; kit[list][n] = null; kit[list][n] = make(clone(P[list][i])); } return n; };
  const sprite = i => put("sprites", i, s => { const by = s.by || libCredit(s.lib); if (by) s.by = by; delete s.lib; s.pal = put("palettes", palOf(s.pal), row => row); return s; });
  const object = i => put("objects", i, o => {
    delete o.lib; delete o.mine; delete o.troop; o.sprite = Math.max(0, sprite(o.sprite)); o.shot = sprite(o.shot);
    kit.sounds.push(P.sounds[o.sound] ? {o: from.objects.indexOf(i), sound: clone(P.sounds[o.sound])} : null); o.sound = -1;
    for (const k of ["drop", "money", "other", "opener"]) if (Number.isInteger(o[k])) o[k] = object(o[k]);
    for (const s of o.steps || []) if (Number.isInteger(s.obj)) s.obj = object(s.obj);
    if (o.wares) { o.wares.forEach(w => w.obj = object(w.obj)); o.wares = o.wares.filter(w => w.obj >= 0); }
    return o;
  });
  object(start); kit.sounds = kit.sounds.filter(Boolean);
  return kit;
}
function packTile(i) {
  const t = clone(P.tiles[i]);
  for (const k of ["theme", "role", "drop", "mask", "wall"]) delete t[k];
  const kit = {palettes: [clone(P.palettes[palOf(t.pal)])], sprites: [], pictures: [], objects: [], tiles: []};
  t.pal = 0; kit.tile = t;
  return kit;
}
function keepMine(name, make) {                              // for the button "Save for all my games"
  const box = h("input", {value: name || "My own", maxLength: 38});
  const save = async () => {
    const title = box.value.trim() || "My own"; try { await loadLibrary(); } catch (e) { return void oops(e); }
    const kit = make();
    if (kit.objects[0]) kit.objects[0].name = title; else kit.tile.name = title;
    try { await loadMine(); const old = MINE.find(q => q.name.toLowerCase() === title.toLowerCase() && !q.kit.back && !!q.kit.tile === !!kit.tile); if (old && !await sure(`Replace the "${old.name}" you have saved?`)) return; await api("keepmine", {id: old?.id, name: title, kit}); await loadMine(); } catch (e) { return void oops(e); }
    toast("Saved. You find it under Mine in all your games."); render();
  };
  dialog("Save for all my games", h("div", {}, field("Name", box), h("p", {class: "note"}, "This is a copy. Changing the thing later does not change the saved one, unless you save it again with the same name.")), [["Cancel"], ["Save", () => { save(); }, "go"]]);
}
const sure = text => new Promise(yes => { const d = dialog("Are you sure?", h("p", {}, text), [["No", () => yes(false)], ["Yes", () => yes(true), "go"]]); d.addEventListener("cancel", () => yes(false)); });

/* Puts a saved thing in this game, and in the hand. */
function takeMine(q) {
  const before = JSON.stringify(P), kit = clone(q.kit);
  try {
    if (kit.back) return takeBack(kit);
    if (kit.tile) {
      if (P.tiles.length >= MOST_TILES) throw new Error(`A game can have ${MOST_TILES} tiles.`);
      let pal = P.palettes.findIndex(r => r.join() === kit.palettes[0].join());
      if (pal < 0) { if (P.palettes.length >= PALETTES) throw new Error(`A game can have ${PALETTES} palettes.`); pal = P.palettes.push(kit.palettes[0]) - 1; }
      let i = P.tiles.findIndex((t, n) => n && !t.theme && t.name === kit.tile.name && t.px === kit.tile.px && t.type === kit.tile.type);
      if (i < 0) i = P.tiles.push({...kit.tile, pal}) - 1;
      commit(); return setBrush({kind: "tile", tiles: [i]});
    }
    const there = P.objects.findIndex(o => o.mine === q.id);
    if (there >= 0) return setBrush({kind: "thing", o: there});
    const first = P.objects.length, ids = absorb(kit).objects, to = (o, k) => { if (o[k] >= 0) o[k] = ids[o[k]] ?? -1; };
    P.objects.slice(first).forEach(o => { for (const k of ["drop", "money", "other", "opener"]) to(o, k); (o.steps || []).forEach(s => to(s, "obj")); (o.wares || []).forEach(w => to(w, "obj")); });
    for (const s of kit.sounds || []) { let n = P.sounds.findIndex(x => JSON.stringify(x) === JSON.stringify(s.sound)); if (n < 0 && P.sounds.length < 200) n = P.sounds.push(s.sound) - 1; P.objects[ids[s.o]].sound = n; }
    P.objects[ids[0]].mine = q.id;
    commit(); setBrush({kind: "thing", o: ids[0]});
  } catch (e) { P = JSON.parse(before); oops(e); }
}
function minePic(q) {
  const b = q.kit.back, s = b ? b : q.kit.tile ? {px: q.kit.tile.px, w: 16, h: 16, pal: 0} : q.kit.sprites[q.kit.objects[0].sprite], f = s.frames ? (s.frames.find(v => v.tag === "Stand") || s.frames[0]).px : s.px;
  return thumb(copyCanvas(libPicture(f, s.w, s.h, q.kit.palettes[s.pal] || q.kit.palettes[0])), 44);
}
function mineShelf(item, brush) {                            // what the tab Mine shows
  if (!MINE) { MINE = []; loadMine().then(() => render(), () => 0); }
  const here = P.objects.map((o, i) => ({o, i})).filter(q => !q.o.lib && !q.o.mine), tiles = P.tiles.map((t, i) => ({t, i})).filter(q => q.i && !q.t.theme && !/^0*$/.test(q.t.px));
  return [
    item("✎", "Own thing", () => ownThing("Mine", () => true), false, "Decoration, enemies, coins, machines: draw it or bring in a picture."),
    item("⇩", "Bring in pictures", () => bringIn(), false, "PNG or GIF files: figures, blocks or a background. The program guesses what it is. You can also drop the files on the window."),
    item("❒", "Open a pack", bringPack, false, "A file with graphics that somebody has made. You can also drop it on the window."),
    item("⇪", "Save a pack", savePack, false, "Puts your own things, blocks and backgrounds in one file, with your name on it, to share or keep"),
    item("▦", "Own block", ownTile, false, "Draw a block or bring in a picture"),
    ...MINE.map(q => item(minePic(q), q.name, () => takeMine(q), P.objects[lv.brush?.o]?.mine === q.id && lv.brush?.kind === "thing", q.name + ": saved for all your games" + (kitBy(q.kit) ? ". From " + kitBy(q.kit).pack + " by " + kitBy(q.kit).author : ""))),
    ...here.map(q => brush(thumb(spritePic(q.o.sprite), 44), q.o.name, {kind: "thing", o: q.i}, q.o.name + ": only in this game")),
    ...tiles.map(q => brush(thumb(tilePic(q.i), 32), q.t.name, {kind: "tile", tiles: [q.i]}, q.t.name + ": only in this game")),
    MINE.length ? item("🗑", "Remove…", removeMine, false, "Take away something you have saved") : ""].filter(Boolean);
}
function removeMine() {
  const box = h("div", {class: "looks"}), show = () => box.replaceChildren(...MINE.map(q => btn([minePic(q), q.name], async () => {
    if (!await sure(`Remove "${q.name}" from your saved things? Games that already use it keep it.`)) return;
    try { await api("dropmine", {id: q.id}); await loadMine(); } catch (e) { return oops(e); }
    show(); render();
  })));
  const packs = new Map(); MINE.forEach(q => { const b = kitBy(q.kit); if (b) packs.set(b.pack, [...packs.get(b.pack) || [], q]); });
  show(); const d = dialog("Click what you want to remove", h("div", {}, [...packs].map(([name, list]) => btn(`The whole pack “${name}”`, async () => {
    if (!await sure(`Remove all ${list.length} things from “${name}”? Games that already use them keep them.`)) return;
    try { for (const q of list) await api("dropmine", {id: q.id}); await loadMine(); } catch (e) { return oops(e); }
    d.done(); render();
  }, {class: "small"})), box));
}
const pictureButtons = o => btn("Save for all my games", () => keepMine(o.name, () => packThing(P.objects.indexOf(o))), {class: "small", help: "Keeps a copy that you find under Mine in every game"});
