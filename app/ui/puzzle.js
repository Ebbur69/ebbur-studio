"use strict";
/* Puzzle levels (l.puzzle): falling gems, chain reactions and picture logic. The board is ordinary tiles on a map of one
   screen, so a picture or a start position is drawn like anything else. puzzleClean, puzzlePlace and puzzleMap count the
   same way as clean, place and empty in app/puzzles.py. */

const PUZZLES = [["pairs", "Falling gems"], ["atoms", "Chain reaction"], ["picture", "Hidden picture"]];
const PUZZLE_SIZE = {pairs: [6, 8, 6, 12, 12, 12], atoms: [4, 10, 8, 4, 9, 7], picture: [5, 10, 10, 5, 10, 10]};   // width from, to, normal; height the same
const puzzleHelp = {pairs: "Pairs of gems fall. Four or more of one colour that touch vanish, and what falls after them can start a chain. A and C turn the pair, down makes it fall faster.",
  atoms: "Take turns putting atoms in the cells. A cell that is full bursts, spreads to its neighbours and takes them over. Whoever has all the atoms wins. Draw atoms on the board to begin from another position.",
  picture: "The numbers tell how many cells in a row are filled. Draw the picture on the board with the paint tiles: that is the answer the player has to find."};

function puzzleClean(q = {}) {
  const whole = (v, low, high, normal) => typeof v === "number" ? Math.max(low, Math.min(high, Math.trunc(v))) : normal;
  const kind = PUZZLE_SIZE[q.kind] ? q.kind : "pairs", s = PUZZLE_SIZE[kind];
  const rival = kind === "pairs" ? whole(q.rival, 0, 3, 0) : kind === "atoms" ? whole(q.rival, 1, 3, 2) : 0;
  return {kind, rival, w: whole(q.w, s[0], kind === "pairs" && rival ? 6 : s[1], s[2]), h: whole(q.h, s[3], s[4], s[5])};
}
function puzzlePlace(q) {
  if (q.kind === "pairs") return [q.rival ? [1, 11] : [9 - (q.w + 1 >> 1)], 0];
  return q.kind === "atoms" ? [[20 - q.w >> 1], 3 + (9 - q.h >> 1)] : [[6 + (10 - q.w >> 1)], 3 + (10 - q.h >> 1)];
}
function puzzleMap(q, bits, keep = () => 0) {                // keep(x, y): a tile to have in that cell of the board, or 0
  const [xs, top] = puzzlePlace(q), m = Array(260).fill(0).fill(bits.frame, 240);
  for (const left of xs) for (let y = -1; y <= q.h; y++) for (let x = -1; x <= q.w; x++) {
    if (top + y < 0 || top + y > 12 || left + x < 0 || left + x > 19) continue;
    const inside = x >= 0 && y >= 0 && x < q.w && y < q.h;
    m[(top + y) * 20 + left + x] = !inside ? bits.frame : keep(x, y) || (q.kind === "pairs" ? bits.well : bits.cell);
  }
  return m;
}
const puzzleBits = () => { const bits = {}; P.tiles.forEach((t, i) => { if (t.bit && !(t.bit in bits)) bits[t.bit] = i; }); return bits; };
const puzzleHero = q => q.kind === "atoms" ? [2, 11] : q.kind === "pairs" && q.rival ? [9, 11] : [18, 11];

async function puzzleBoard(l, before) {                      // draws the board of the settings; what was drawn on it stays
  if (!await addPart("puzzle", "all")) return false;
  const bits = puzzleBits(), q = puzzleClean(l.puzzle), old = before && puzzleClean(before), was = l.map;
  const drawn = i => /^(paint|me|foe)/.test(P.tiles[i]?.bit || "") || i > 0 && !P.tiles[i]?.bit;
  const keep = old && old.kind === q.kind && q.kind !== "pairs" && l.w === 20 && l.h === 13 ? (x, y) => {
    const [[left], top] = puzzlePlace(old), i = x < old.w && y < old.h ? was[(top + y) * 20 + left + x] : 0;
    return drawn(i) ? i : 0;
  } : undefined;
  Object.assign(l, {w: 20, h: 13, map: puzzleMap(q, bits, keep)});
  if (old && q.kind === "pairs" && !old.rival !== !q.rival) moveFigures(l, q.rival);
  l.things = l.things.filter(t => t.x < 20 && t.y < 13 || P.objects[t.o]?.kind === "player");
  for (const t of l.things) if (P.objects[t.o]?.kind === "player") [t.x, t.y] = puzzleHero(q);
  return true;
}

function puzzlePanel(l) {
  if (l.mode !== "puzzle") return [];
  const o = l.puzzle = l.puzzle || {kind: "pairs"}, q = puzzleClean(o), s = PUZZLE_SIZE[q.kind], out = [];
  for (const k of ["kind", "w", "h", "rival"]) o[k] = q[k];
  const sizes = (from, to) => Array.from({length: to - from + 1}, (_, i) => [from + i, `${from + i} cells`]);
  let before = {...o};
  const redraw = async () => { const b = before; before = {...o}; if (await puzzleBoard(l, b)) { commit(); render(); } };
  const kind = () => { delete o.w; delete o.h; delete o.rival; return redraw(); };
  if (l.w !== 20 || l.h !== 13 || !l.map.some(i => P.tiles[i]?.bit)) out.push(h("p", {class: "note"}, "A puzzle is one screen with a board on it. This level has none yet."), btn("Make the board", redraw, {class: "go", help: "Replaces the map of this level. Undo brings it back."}));
  out.push(choose("Puzzle", o, "kind", PUZZLES, "", kind), h("p", {class: "note"}, puzzleHelp[q.kind]));
  if (q.kind === "pairs") out.push(choose("Against", o, "rival", [[0, "Nobody"], [1, "Easy computer"], [2, "Good computer"], [3, "Very good computer"]], "Chains send stones to the other board. Player 2 can take over from the computer with Start.", redraw));
  if (q.kind === "pairs") out.push(...duelPanel(l, o, q), ...helperPanel(l, o, q));
  if (q.kind === "atoms") out.push(choose("Against", o, "rival", [[1, "Easy computer"], [2, "Good computer"], [3, "Very good computer"]], "Player 2 can take over from the computer with Start."));
  if (!(q.kind === "pairs" && q.rival)) out.push(choose("Board width", o, "w", sizes(s[0], s[1]), "", redraw));
  if (q.kind !== "pairs") out.push(choose("Board height", o, "h", sizes(s[3], s[4]), "", redraw));
  if (q.kind === "pairs") out.push(range("Colours", o, "colors", 3, 5, 1, "Fewer colours make it easier.", null, 4), range("Speed", o, "speed", 1, 9, 1, "How fast the gems fall from the start. It gets faster.", null, 3));
  if (q.kind === "pairs" && !q.rival && !o.endless) out.push(range("Gems to clear", o, "goal", 1, 200, 1, "So many gems have to vanish to win.", null, 40));
  if (q.kind === "picture") out.push(tick("Mistakes cost health", o, "strict", "A wrong cell is crossed out and takes a heart. Without this the player can try freely."));
  return out;
}

function puzzleShelf(l) {                                    // what can be drawn on this kind of board, first among the tiles
  const kind = puzzleClean(l.puzzle).kind, bits = puzzleBits();
  const some = {pairs: [], atoms: ["me1", "me2", "me3", "foe1", "foe2", "foe3", "cell"], picture: ["paint1", "paint2", "paint3", "paint4", "paint5", "paint6", "cell"]}[kind].filter(b => b in bits);
  return l.mode === "puzzle" && some.length ? [h("h3", {}, kind === "atoms" ? "Atoms for the start" : "Draw the picture"), tileButtons(some.map(b => bits[b]))] : [];
}
