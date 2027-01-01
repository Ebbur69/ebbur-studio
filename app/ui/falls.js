"use strict";
/* Waterfalls in a background: boxes [x, y, width, height] on the picture. app/falls.py makes the same eight frames for
   the game: change both. */
const FALLS = {frames: 8, loop: 16, step: 2, most: 12, room: 64};

function fallLane(run, shades, x) {                          // 16 pixels of falling water
  const out = Array.from({length: FALLS.loop}, (_, n) => run[n % run.length]), count = s => out.filter(v => v === s).length;
  const most = [...new Set(out)].sort().reduce((a, b) => count(b) > count(a) ? b : a), other = shades.find(s => s !== most);
  if (other !== undefined && count(most) > FALLS.loop - 3) for (let n = 0; n < 4; n++) out[(x * 7 + n) % FALLS.loop] = other;
  return out;
}
/* The picture's pixels in each of the eight frames, and how many different 8 x 8 patterns move. */
function fallFrames(px, W, H, falls) {
  const shown = Array.from({length: FALLS.frames}, () => px.split("")), cells = new Set();
  for (const q of falls) {
    const x = Math.max(0, q[0]), y = Math.max(0, q[1]), w = Math.min(W, q[0] + q[2]) - x, hh = Math.min(H, q[1] + q[3]) - y;
    if (w <= 0 || hh <= 0) continue;
    const n = new Map(), third = Math.floor(w / 3);
    for (let a = x + third; a < x + w - third; a++) for (let b = y; b < y + hh; b++) { const v = px[b * W + a]; n.set(v, (n.get(v) || 0) + 1); }
    const shades = [...n.keys()].sort((a, b) => n.get(b) - n.get(a) || (a < b ? -1 : 1));
    for (let a = x; a < x + w; a++) for (let b = y; b < y + hh; b++) {
      let end = b; const run = [];
      while (end < y + hh && shades.includes(px[end * W + a])) run.push(px[end++ * W + a]);
      if (!run.length) continue;
      const water = fallLane(run, shades, a);
      for (let f = 0; f < FALLS.frames; f++) for (let k = b; k < end; k++) shown[f][k * W + a] = water[((k - b - f * FALLS.step) % FALLS.loop + FALLS.loop) % FALLS.loop];
      for (let k = b; k < end; k++) cells.add((k >> 3) * (W >> 3) + (a >> 3));
      b = end;
    }
  }
  const kinds = new Set();
  for (const c of cells) {
    const col = c % (W >> 3) * 8, row = Math.floor(c / (W >> 3)) * 8;
    const cell = shown.map(p => { let s = ""; for (let k = 0; k < 8; k++) s += p.slice((row + k) * W + col, (row + k) * W + col + 8).join(""); return s; });
    if (new Set(cell).size > 1) kinds.add(cell.join());
  }
  return {frames: shown.map(p => p.join("")), patterns: kinds.size};
}
/* The painter's side of it: where on the picture the mouse is, although the lines move, and the boxes themselves. */
function fallTool(p, H, pal) {
  let falls = (p.falls || []).map(q => q.slice()), pics = [], from = null;
  const make = () => { pics = (falls.length ? fallFrames(p.px, p.w, H, falls).frames : [p.px]).map(px => copyCanvas(picture(px, p.w, H, pal))); };
  make();
  return {
    get falls() { return falls; },
    set(list) { falls = list.map(q => q.slice()); make(); },
    pic: t => pics[(t >> 2) % pics.length],
    down(x, y) {                                             // on a waterfall: takes it away
      const at = falls.findIndex(q => x >= q[0] && x < q[0] + q[2] && y >= q[1] && y < q[1] + q[3]);
      if (at >= 0) { falls.splice(at, 1); make(); return false; }
      if (falls.length >= FALLS.most) { toast(`A picture can have ${FALLS.most} waterfalls.`); return false; }
      from = [x, y, 1, 1]; this.box = from; return true;
    },
    move(x, y) { this.box = [Math.min(from[0], x), Math.min(from[1], y), Math.abs(x - from[0]) + 1, Math.abs(y - from[1]) + 1]; },
    up() {
      const b = this.box; this.box = null;
      if (!b || b[2] < 3 || b[3] < 6) return;
      if (fallFrames(p.px, p.w, H, [...falls, b]).patterns > FALLS.room) return toast("That is too much moving water. Drag a smaller box.");
      falls.push(b); make();
    },
    box: null,
  };
}
