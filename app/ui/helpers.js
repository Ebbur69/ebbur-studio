"use strict";
/* Falling gems without an opponent: the hint, the endless game and the figures that help (l.puzzle.hint, endless, helpers and
   jobs). app/puzzles.py packs them and engine/helpers.h plays them. All of it is off from the start. */

const HELPER_JOBS = [["sweep", "Sweeps the two lowest rows"], ["paint", "Paints the rarest colour like the commonest"], ["break", "Breaks stones and the top of each column"]];
const HELPER_X = [1, 3, 15];                                 // the same places as in app/puzzles.py
const helperThings = l => l.things.filter(t => duelFigures().some(([i]) => i === t.o)).slice(0, 3);

function setHelper(l, n, i) {                                // figure number n of the level: another one, a new one or nobody
  const now = helperThings(l)[n];
  if (!now && i >= 0) l.things.push({o: i, x: HELPER_X.find(x => !l.things.some(t => t.x === x && t.y === 11)) ?? 15, y: 11});
  else if (now && i >= 0) now.o = i;
  else if (now) { l.things.splice(l.things.indexOf(now), 1); const [job] = l.puzzle.jobs.splice(n, 1); l.puzzle.jobs.push(job); }
}

function moveFigures(l, rival) {                             // from friends to one opponent, or the other way
  const [first, ...more] = helperThings(l);
  if (first) [first.x, first.y] = rival ? DUEL_SPOT : [HELPER_X[0], 11];
  if (rival) l.things = l.things.filter(t => !(more.includes(t) && t.y === 11 && HELPER_X.includes(t.x)));
}

function helperPanel(l, o, q) {
  const out = [tick("Show a good place", o, "hint", "For beginners: marks blink where the pair would do most good. They only show, the player still decides.")];
  if (q.rival) return out;
  out.push(tick("Endless", o, "endless", "The game goes on until the pile is too high. Every 30 gems it gets faster, and from level 3 stones fall too. Good as the last level, for the high score.", render),
    tick("Figures that help", o, "helpers", "After 24 gems a figure is ready and hops. Press up, and it does its work. They take turns.", render));
  if (!o.helpers) return out;
  const known = HELPER_JOBS.map(([k]) => k), figures = duelFigures(), here = helperThings(l);
  o.jobs = known.map((k, i) => known.includes(o.jobs?.[i]) ? o.jobs[i] : k);
  if (!figures.length) out.push(h("p", {class: "note"}, "The game has no figures for this yet. Get an enemy from the library: here it is a friend."));
  else for (let n = 0; n < Math.min(3, here.length + 1); n++) {
    const now = here[n]?.o ?? -1;
    out.push(field(`Helper ${n + 1}`, h("select", {onchange: e => { setHelper(l, n, +e.target.value); commit(); render(); }},
      [[-1, "None"], ...figures.map(([i, v]) => [i, v.name])].map(([i, name]) => h("option", {value: i, selected: i === now}, name))), "Any enemy of the game. Here it is a friend and stands beside the board."));
    if (here[n]) out.push(choose("What it does", o.jobs, n, HELPER_JOBS));
  }
  return out;
}
