"use strict";
/* A maze with several floors: the computer builds one level for each floor, with stairs both ways. Called from "Random level". */
function mazeDialog(q) {
  const l = P.levels[sel.levels], above = l?.mode === "topdown";
  q.floors = q.floors || 3; q.from = above;
  dialog("A maze with several floors", h("div", {}, h("p", {}, "Every floor becomes a level, last in the list. Stairs lead both ways, and the treasure lies behind a locked door on the last floor."),
    P.battle?.on ? h("p", {class: "note"}, "The creatures of this game's battles live here. They get stronger further down, and the strongest guards the treasure.") : "",
    choose2("Floors", q, "floors", [2, 3, 4, 5, 6, 7, 8].map(n => [n, String(n)])), choose2("How hard", q, "hard", [[1, "Easy"], [2, "Medium"], [3, "Hard"]]),
    above ? choose2("The way in", q, "from", [[true, "Stairs near the start of this level. The treasure leads back here."], [false, "None. The first floor is the next level."]]) : ""),
    [["Cancel"], ["Make the maze", () => { randomMaze(q.hard, q.floors, q.from); }, "go"]]);
}
/* a place for the stairs: two by two free squares with free ground around, as near the hero as possible */
function stairsPlace(l) {
  const hero = l.things.find(isHero), free = (x, y) => x > 0 && y > 0 && x < l.w - 1 && y < l.h - 1 && ["empty", undefined].includes(P.tiles[l.map[y * l.w + x]]?.type);
  let best = null, far = 1e9;
  if (!hero) return null;
  for (let y = 2; y < l.h - 2; y++) for (let x = 2; x < l.w - 3; x++) {
    const d = Math.hypot(x + .5 - hero.x, y - hero.y);
    if (d < 3 || d >= far) continue;
    let ok = !l.things.some(t => { const s = P.sprites[P.objects[t.o]?.sprite], w = (s?.w || 16) / 32, high = (s?.h || 16) / 16; return Math.abs(t.x - x - .5) < w + 1.6 && t.y > y - 3 && t.y - high < y + 2; });
    for (let b = -2; ok && b < 2; b++) for (let a = -1; ok && a < 3; a++) ok = free(x + a, y + b);
    if (ok) { best = {x: x + .5, y}; far = d; }
  }
  return best;
}
async function randomMaze(hard, floors, from, seed) {
  const before = JSON.stringify(P);
  try {
    await loadLibrary();
    const here = sel.levels, old = P.levels[here], first = P.levels.length, spot = from ? stairsPlace(old) : null;
    if (from && !spot) throw new Error("There is no room for the stairs near the start of this level. Make some free ground, or let the maze be the next level.");
    if (first + floors > 99) throw new Error("A game can have 99 levels.");
    const r = await api("random", {kind: "maze", hard, floors, from: !!from, seed, battle: P.battle?.on ? P.battle : undefined});
    const plain = r.tiles.map((t, i) => t.role ? 0 : P.tiles.findIndex(q => q.type === "empty" && /^0*$/.test(q.px))), ids = absorb(r), hero = P.objects.indexOf(P.objects[old?.things.find(isHero)?.o]);
    r.tiles.forEach((t, i) => { if (i && !t.role) ids.tiles[i] = plain[i] >= 0 ? plain[i] : P.tiles.push({...t, pal: 0}) - 1; });
    new Set(ids.objects).forEach(i => { const o = P.objects[i], c = P.battle?.creatures?.[o.troop?.[0]?.c]; if (o.name === "Keeper of the maze" && P.sprites[c?.sprite]) o.sprite = c.sprite; });   // the guard looks like the creature it is
    r.levels.forEach((l, n) => {
      l.map = l.map.map(v => ids.tiles[v]);
      l.things.forEach(t => {
        t.o = ids.objects[t.o];
        if ("to" in t) t.to = t.to === -2 ? here : first + t.to;
        if (hero >= 0 && old.mode === "topdown" && isHero(t) && (P.battle?.on || P.objects[hero].shoots)) t.o = hero;
      });
      if (!P.songs[l.music]) l.music = old?.music ?? -1;
      P.levels.push(l);
    });
    if (spot) old.things.push({o: P.objects.findIndex(o => o.lib === "stairsdown"), ...spot, to: first});
    sel.levels = first;
    Object.assign(lv, {brush: null, thing: -1, tool: "Draw", layer: 0, weak: null, go: "start", world: false});
    for (let n = 0; n < floors; n++) await slim(first + n);
    commit(); render(); toast(`The maze is level ${first + 1} to ${first + floors}.`); return r.seed;
  } catch (e) { P = JSON.parse(before); roles = null; render(); oops(e); }
}
