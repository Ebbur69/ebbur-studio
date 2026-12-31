"use strict";
/* Guesses what kind of thing a picture is, from its file name, size, frames and how much of it is see-through.
   The answer is only a suggestion: the window that asks "What is it?" opens with it chosen. */
const GUESS_NAMES = [                                          // [kind, words]; the first that fits wins
  ["back", /back ?ground|\bbg\b|backdrop|\bsky|parallax|panorama|landscape|horizon/], ["tiles", /tile|terrain|ground|\bfloor|\bwalls?\b/],
  ["break", /barrel|cracked|breakable|\bblock\b/], ["enemy_fly", /flock/],
  ["boss", /boss|\bgiant|overlord/], ["car", /\b(car|taxi|truck|van|police)\b/],
  ["spring", /spring|trampoline|bounce ?pad/], ["bumper", /bumper/], ["platform", /platform|\blift|elevator|\braft/], ["cannon", /cannon/],
  ["spikes", /spike|\bthorn|\bsaw\b/], ["checkpoint", /check ?point|star ?post/], ["goal", /\bgoal|finish|\bflag\b|treasure chest|\bexit/], ["door", /\bdoor\b/], ["button", /button|\blever|\bswitch/],
  ["power", /power|shield|\bpod\b/], ["key", /\bkeys?\b/], ["heart", /\bheart|health|potion/], ["life", /1 ?up|extra life/], ["block", /crate|\bbox\b|boulder|round rock/],
  ["collectible", /\bcoins?\b|\bgems?\b|\brings?\b|jewel|diamond|ruby|emerald|cherry|fruit|\bstars?\b|apple|crystal|money/], ["sign", /\bsign\b|villager|\bnpc\b|woman|merchant/],
  ["ball", /\bball\b|football|basketball|\bpuck/], ["fan", /\bfan\b/], ["item", /\bsword\b|\bboots?\b|\bpickaxe|\bbow\b|\btool\b|\baxe\b|\bbomb\b|\bglove|\bletter\b|\bstaff\b|\bhook\b|\bvest\b|\bcharm\b/],
  ["decoration", /tree|bush|flower|grass|plant|fern|mushroom|lamp ?post|lantern|torch|cloud|statue|fence|bench|rock|stone|pillar|column|banner|window|house|hut|decor|prop\b/],
  ["enemy_fly", /\bbat\b|\bbird|\bowl\b|wasp|\bbee\b|moth|\bfly|flying|winged|drone|ghost|dragonfly|\bufo|crow\b|eagle/], ["enemy_stand", /turret|toad|\bplant monster/],
  ["enemy_walk", /enemy|monster|dragon|ghoul|\bblob|\bworm|caterpillar|\bboar\b|penguin|\bmouse\b|crawler|\bbully|thug|soldier|guard|slime|goblin|\borc\b|zombie|skeleton|spider|beetle|snail|crab|\brat\b|lizard|\bbug\b|hound|\bfoe|robot|imp\b|troll|snake/],
  ["player", /player|hero|knight|character|\bmain\b|rabbit|\bfox\b|\bcat\b|racer|\bship\b|\bjet\b|fighter|hunter|trooper|gunner|ninja|warrior|princess|wizard/]];
const GUESS_WORDS = {back: "a background", tiles: "blocks for the ground", boss: "a boss", enemy_walk: "an enemy", enemy_fly: "a flying enemy", enemy_stand: "an enemy that stands still", player: "a hero", collectible: "something to collect",
  decoration: "decoration", platform: "a platform", spring: "a spring", item: "something to carry", block: "a crate to push", break: "a block that breaks", button: "a button", car: "a car"};

/* What the picture itself tells: size of a figure, number of frames, how much is filled. */
function measurePicture(sets) {
  const all = sets.flatMap(s => s.pics), img = all[0], c = cleared(img, false), d = c.getContext("2d").getImageData(0, 0, c.width, c.height).data, W = c.width, H = c.height;
  let full = 0, border = 0; const at = (x, y) => (y * W + x) * 4, edge = new Map();
  for (let i = 3; i < d.length; i += 4) if (d[i] > 127) full++;
  for (let x = 0; x < W; x++) for (const y of [0, H - 1]) { const i = at(x, y), v = d[i + 3] < 128 ? "-" : [d[i], d[i + 1], d[i + 2]].map(q => q >> 4).join(); edge.set(v, (edge.get(v) || 0) + 1); border++; }
  for (let y = 0; y < H; y++) for (const x of [0, W - 1]) { const i = at(x, y), v = d[i + 3] < 128 ? "-" : [d[i], d[i + 1], d[i + 2]].map(q => q >> 4).join(); edge.set(v, (edge.get(v) || 0) + 1); border++; }
  const plain = Math.max(...edge.values()) / border, cut = cleared(img, plain > .6), strip = H <= 96 && W > H && W % H === 0;
  const figs = all.length > 1 ? [] : findFigures(cut, 1).flat().filter(q => q[2] * q[3] > 30);
  const e = cut.getContext("2d").getImageData(0, 0, W, H).data; let rest = 0; for (let i = 3; i < e.length; i += 4) if (e[i] > 127) rest++;
  let frames = all.length, w = W, hh = H;
  if (all.length === 1 && strip && W / H > 1 && !(full === W * H && plain < .6)) { frames = W / H; w = H; }
  else if (figs.length > 1) { frames = figs.length; w = Math.max(...figs.map(q => q[2])); hh = Math.max(...figs.map(q => q[3])); }
  else if (figs.length) [, , w, hh] = figs[0];
  const corner = (x, y) => { const i = at(x, y); return d[i + 3] < 128 ? "-" : [d[i], d[i + 1], d[i + 2]].map(q => q >> 4).join(); }, same = plain > .6 && new Set([corner(0, 0), corner(W - 1, 0), corner(0, H - 1), corner(W - 1, H - 1)]).size === 1;
  return {W, H, w, h: hh, frames, filled: full / (W * H), rest: rest / (W * H), same};
}
function guessThing(sets) {
  const name = sets.map(s => s.name).join(" ").replace(/([a-z])([A-Z])/g, "$1 $2").replace(/[_\-.]+/g, " ").replace(/(\D)\d+/g, "$1 ").toLowerCase(), m = measurePicture(sets), solid = m.filled > .97 && (!m.same || m.W >= 200 && m.H >= 100 && m.rest > .4);
  const say = (kind, why) => ({kind, m, why: `This looks like ${GUESS_WORDS[kind] || "a " + kind}, going by ${why}.`}), size = "its size and shape";
  const big = m.W >= 200 && m.H >= 100, sheet = m.W % 8 === 0 && m.H % 8 === 0 && m.W <= 512 && m.H <= 512;
  for (const [kind, words] of GUESS_NAMES) if (words.test(name) && (kind !== "back" || big || solid) && (kind !== "tiles" || sheet)) return say(kind, "the file name");
  if (sets.length > 1 || sets.some(s => IMPORT_TAGS.some(t => t[2].test(s.name)))) return say(m.h > 72 ? "boss" : "enemy_walk", "its movements");
  if (solid && big && m.W >= m.H) return say("back", size);
  if (solid && sheet && (m.W > 32 || m.H > 32)) return say("tiles", size);
  if (solid && m.W <= 32 && m.W === m.H) return say("break", size);
  if (m.w >= m.h * 2 && m.h <= 24) return say("platform", size);
  if (m.w <= 20 && m.h <= 20) return say("collectible", size);
  if (m.w > 72 && m.h > 64) return say("boss", size);
  if (m.frames > 2) return say(m.h > 72 ? "boss" : "enemy_walk", "its size and number of pictures");
  return say("decoration", size);
}
/* Which existing thing of that kind it should work like: one for this sort of level, about as big. */
function likeThing(list, g) {
  const mode = P.levels[sel.levels]?.mode, size = o => { const s = o.o.sprite in P.sprites && !o.k ? P.sprites[o.o.sprite] : LIB?.sprites[o.o.sprite]; return s ? Math.abs(s.w - g.m.w) + Math.abs(s.h - g.m.h) : 99; };
  let best = -1, most = 1e9;
  list.forEach((q, i) => { const v = size(q) + (q.o.kind === g.kind ? 0 : 5000) + (fits(q.k || q.o.lib, q.o.kind, mode) ? 0 : 1000) + (q.k ? 8 : 0) + (q.o.moves || q.o.flat || q.o.trick || q.o.passes ? 60 : 0); if (v < most) { most = v; best = i; } });
  return Math.max(0, best);
}

/* A background for the level: 512 x 208, and it goes round. Narrow pictures are laid out twice. */
function importBack(img, name) {
  const w = 512, hh = 208, wide = img.width / img.height * hh, c = h("canvas", {width: w, height: hh}), x = c.getContext("2d"), l = P.levels[sel.levels], before = JSON.stringify(P);
  const small = wide < 512 || img.height > hh; x.imageSmoothingEnabled = !(img.width === 256 || img.width === 512) || img.height !== hh; x.imageSmoothingQuality = "high";
  if (wide <= 300) for (const at of [0, 256]) x.drawImage(img, at, 0, 256, hh);
  else { const k = Math.max(w / img.width, hh / img.height); x.drawImage(img, (w - img.width * k) / 2, small ? hh - img.height * k : (hh - img.height * k) / 2, img.width * k, img.height * k); }
  try {
    const n = addPicture(c, name, w, hh), p = P.pictures[n], top = new Map(); p.strips = [[hh, 4, 0]];
    for (const v of p.px.slice(0, w)) top.set(v, (top.get(v) || 0) + 1);
    p.sky = P.palettes[p.pal][parseInt([...top].sort((a, b) => b[1] - a[1])[0][0], 16)];
    if (l) { l.picture = n; l.back = null; l.sky = p.sky; }
    TAB = "Levels"; if (!easy.on) lv.layer = 2; commit(); render(); toast("The background is in the level. Choose “Paint the depth” to let its parts move at their own speed.");
  } catch (e) { P = JSON.parse(before); oops(e); }
}
const niceName = s => {                                        // "forest_monster-walk1" becomes "Forest monster"
  const t = s.replace(/([a-z])([A-Z])/g, "$1 $2").replace(/[_\-.]+/g, " ").replace(/\b(idle|stand|walk|run|jump|attack|hurt|spin|die|sprite ?sheet|sheet|sprites?|\d+|\d+x\d+)\d*\b/gi, " ").replace(/\s+/g, " ").trim();
  return t ? (t[0].toUpperCase() + t.slice(1)).slice(0, 38) : "My own";
};
function bringBack() {
  const f = h("input", {type: "file", accept: "image/*"});
  f.addEventListener("change", () => f.files.length && readPictures([...f.files]).then(s => importBack(s[0].pics[0], niceName(s[0].name))).catch(oops));
  f.click();
}
function bringIn(files) {                                      // any picture: dropped on the window, or chosen
  const go = list => readPictures(list).then(sets => { if (sets.length) ownThing("Mine", () => true, list, sets); }).catch(oops);
  if (files) return go(files);
  const f = h("input", {type: "file", accept: "image/*", multiple: true});
  f.addEventListener("change", () => f.files.length && go([...f.files]));
  f.click();
}
