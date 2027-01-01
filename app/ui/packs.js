"use strict";
/* Packs of graphics: a file with things, blocks and backgrounds, and the name of whoever made them. Read by packs.py. */
const LICENSES = ["Free for everything (CC0)", "Free if you name the maker (CC BY 4.0)", "Ask the maker first"];
const libCredit = id => { const c = LIB?.credits?.[LIB.sprites[id]?.credit]; return c ? {pack: c.title, author: c.author, license: c.license} : null; };
const kitBy = kit => (kit.tile || kit.back || kit.objects[0])?.by;
function packBack(i) {
  const back = clone(P.pictures[i]), kit = {palettes: [clone(P.palettes[palOf(back.pal)])], sprites: [], pictures: [], objects: [], tiles: []};
  delete back.lib; back.pal = 0; back.h = back.h || back.px.length / back.w; kit.back = back;
  return kit;
}
function takeBack(kit) {                                     // a background goes into the level that is open
  const l = P.levels[sel.levels], b = kit.back;
  let i = P.pictures.findIndex(p => p.px === b.px && p.w === b.w && JSON.stringify([p.strips || [], p.falls || []]) === JSON.stringify([b.strips || [], b.falls || []]));
  if (i < 0) {
    if (P.pictures.length >= 40) throw new Error("A game can have 40 pictures.");
    let pal = P.palettes.findIndex(r => r.join() === kit.palettes[b.pal].join());
    if (pal < 0) { if (P.palettes.length >= PALETTES) throw new Error(`A game can have ${PALETTES} palettes.`); pal = P.palettes.push(kit.palettes[b.pal]) - 1; }
    i = P.pictures.push({...b, pal}) - 1;
  }
  l.picture = i; if (b.sky) l.sky = b.sky;
  commit(); render(); toast(`${b.name} is behind ${l.name}.`);
}
/* Who made what is in this game: found from the things themselves, so it is always right. */
function gameCredits() {
  const out = new Map();
  for (const list of ["sprites", "tiles", "pictures", "objects"]) for (const x of P?.[list] || []) if (x.by) out.set([x.by.pack, x.by.author, x.by.license].join("|"), x.by);
  return [...out.values()];
}
const creditLine = c => h("p", {}, h("b", {}, c.pack), h("div", {class: "dim"}, `${c.author} · ${c.license}`));

const choices = (list, on) => h("div", {class: "looks small packlist"}, list.map(q => h("label", {class: "look"}, h("input", {type: "checkbox", checked: on.has(q), onchange: e => { e.target.checked ? on.add(q) : on.delete(q); }}), minePic(q), h("span", {}, q.name))));
function ownParts() {                                        // what can go in a pack: nothing that everybody has in the library already
  const back = new Set(P.levels.map(l => l.picture));
  const here = [...P.objects.map((o, i) => o.lib || o.mine ? null : {name: o.name, kit: packThing(i)}), ...P.tiles.map((t, i) => !i || t.theme || /^0*$/.test(t.px) ? null : {name: t.name, kit: packTile(i)}),
    ...(P.pictures || []).map((p, i) => p.lib || !back.has(i) || ![256, 512].includes(p.w) ? null : {name: p.name, kit: packBack(i)})].filter(Boolean);
  return [here, (MINE || []).map(q => ({name: q.name, kit: q.kit}))];
}
async function savePack() {
  try { await loadLibrary(); await loadMine(); } catch (e) { return oops(e); }
  const [here, kept] = ownParts();
  if (!here.length && !kept.length) return toast("There is nothing of your own here yet. Draw something or bring in pictures first.");
  const on = new Set(here), name = h("input", {value: (P.title || "My pack").slice(0, 60), maxLength: 60}), author = h("input", {value: P.author || "", maxLength: 60, placeholder: "Your name or nickname"}), note = h("input", {maxLength: 400, placeholder: "For example: forest animals for jumping games"});
  const license = h("select", {}, LICENSES.map(t => h("option", {value: t}, t)));
  license.value = LICENSES[1];
  dialog("Save a pack of graphics", h("div", {class: "wide"}, field("Name of the pack", name), field("Made by", author, "Follows the pack into every game that uses it."), field("Others may use it", license), field("About it", note),
    h("div", {style: "max-height:40vh;overflow:auto"}, here.length ? [h("h3", {}, "In this game"), choices(here, on)] : "", kept.length ? [h("h3", {}, "Saved under Mine"), choices(kept, on)] : ""),
    h("p", {class: "note"}, "Only share what you have made yourself or may pass on. Things from the library are not listed: everybody has those.")),
  [["Cancel"], ["Save the file", async () => {
    if (!on.size) { toast("Tick at least one thing."); return false; }
    if (!author.value.trim()) { toast("Write who made it."); author.focus(); return false; }
    try {
      const d = await api("checkpack", {app: "Ebbur Studio", pack: {name: name.value, author: author.value, license: license.value, note: note.value}, things: [...here, ...kept].filter(q => on.has(q))});
      const a = h("a", {href: URL.createObjectURL(new Blob([JSON.stringify({app: "Ebbur Studio", ...d})], {type: "application/json"})), download: (d.pack.name.replace(/[^\w -]/g, "").trim() || "pack") + ".pack.json"});
      document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 5000);
      toast("Saved in your downloads. Send the file to a friend, who drops it on the window.");
    } catch (e) { oops(e); return false; }
  }, "go"]]);
}
/* A pack from somebody else: shown first, and only what is ticked is kept. */
async function openPack(file) {
  try {
    if (file.size > 4e7) throw new Error("This file is too big to be a pack.");
    let d; try { d = JSON.parse(await file.text()); } catch (e) { throw new Error("This file is not a pack, or it is damaged."); }
    d = await api("checkpack", d);
    const on = new Set(d.things);
    dialog(d.pack.name, h("div", {class: "wide"}, h("p", {}, "Made by ", h("b", {}, d.pack.author), h("span", {class: "dim"}, " · " + d.pack.license)), d.pack.note ? h("p", {}, d.pack.note) : "",
      h("div", {style: "max-height:50vh;overflow:auto"}, choices(d.things, on)), h("p", {class: "note"}, "What you keep is found under Mine in all your games. The maker's name goes with it.")),
    [["Cancel"], ["Keep these", async () => {
      if (!on.size) { toast("Tick at least one thing."); return false; }
      try { const r = await api("keeppack", {app: "Ebbur Studio", pack: d.pack, things: d.things.filter(q => on.has(q))}); await loadMine(); toast(r.kept ? `${r.kept} new under Mine.` : "You have these already."); if (P) render(); } catch (e) { oops(e); return false; }
    }, "go"]]);
  } catch (e) { oops(e); }
}
function bringPack() {
  const f = h("input", {type: "file", accept: ".json"});
  f.onchange = () => f.files[0] && openPack(f.files[0]);
  f.click();
}
