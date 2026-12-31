"use strict";
/* Duels with falling gems (l.puzzle against the computer): how it plays, the extra rules, a figure for the other side and
   the next rival of a tournament. app/puzzles.py packs them and engine/duel.h plays them. All of it is off from the start. */

const DUEL_STYLES = [["plain", "Ordinary"], ["build", "Builds chains"], ["edge", "Piles up at the edges"], ["rush", "In a hurry"], ["careful", "Careful"]];
const duelStyleHelp = {plain: "Puts gems beside others of the same colour.", build: "Plans ahead and saves up for long chains. When its board gets full it clears it first.",
  edge: "Starts at the walls and keeps the middle free.", rush: "Drops fast, and just anywhere once the board starts to fill up.", careful: "Clears what it can at once and keeps its board low."};
const duelFigures = () => P.objects.map((o, i) => [i, o]).filter(([, o]) => ["enemy_stand", "enemy_walk", "enemy_fly", "enemy_chase"].includes(o.kind));
const DUEL_SPOT = [18, 11];

function duelFigure(l) { return l.things.find(t => duelFigures().some(([i]) => i === t.o)); }
function setDuelFigure(l, i) {                               // the rival's figure stands to the right of its board
  const now = duelFigure(l);
  if (now) l.things.splice(l.things.indexOf(now), 1);
  if (i >= 0) { l.things.push({o: i, x: DUEL_SPOT[0], y: DUEL_SPOT[1]}); l.puzzle.moods = true; }
}

function nextRival(l) {                                      // a copy of the level with a harder opponent, last among the levels
  const n = JSON.parse(JSON.stringify(l)), q = n.puzzle, figures = duelFigures().map(([i]) => i), now = duelFigure(l);
  const styles = DUEL_STYLES.map(([k]) => k), base = l.name.replace(/ \d+$/, "");
  let no = 2; while (P.levels.some(v => v.name === `${base} ${no}`)) no++;
  n.name = `${base} ${no}`;
  q.style = styles[(styles.indexOf(q.style || "plain") + 1) % styles.length];
  q.speed = Math.min(9, (q.speed ?? 3) + 1);
  if (q.speed % 2 === 0) q.rival = Math.min(3, q.rival + 1);
  if (q.speed > 6) q.colors = 5;
  if (now && figures.length > 1) setDuelFigure(n, figures[(figures.indexOf(now.o) + 1) % figures.length]);
  addItem("levels", n);
  toast(`${n.name} is added after the last level. Change what you like.`);
}

function duelPanel(l, o, q) {
  const out = [], on = k => tick({warn: "Show stones on their way", fair: q.rival ? "Same gems for both" : "Same amount of every colour", clear: "Bonus for an empty board", moods: "The figures show how it goes"}[k], o, k,
    {warn: "A stone and a number under the next pair show how many stones will fall. They blink when it is a whole row or more.",
      fair: q.rival ? "Both sides get the same gems in the same order, and no colour is missing for long. Stones fall in random columns." : "All colours come equally often, so no colour is missing for long.",
      clear: q.rival ? "Whoever empties the whole board sends a row of stones to the other. The player also gets 2000 points." : "The player gets 2000 points for emptying the whole board.",
      moods: "An enemy on the map belongs to the other side: it stands still, jumps for joy, shakes when stones hit and worries when its board is full. The hero does the same."}[k]);
  if (q.rival) {
    const figures = duelFigures(), pick = {i: duelFigure(l)?.o ?? -1};
    out.push(choose("Way of playing", o, "style", DUEL_STYLES, "", render), h("p", {class: "note"}, duelStyleHelp[o.style] || duelStyleHelp.plain));
    out.push(field("The rival's figure", h("select", {onchange: e => { setDuelFigure(l, +e.target.value); commit(); render(); }},
      [[-1, "None"], ...figures.map(([i, v]) => [i, v.name])].map(([i, name]) => h("option", {value: i, selected: i === pick.i}, name))), "Any enemy of the game. It stands beside the board of the computer."));
    if (!figures.length) out.push(h("p", {class: "note"}, "The game has no enemies yet. Get one from the library to have a figure for the rival."));
    out.push(on("warn"));
  }
  out.push(on("fair"), on("clear"));
  if (q.rival) out.push(on("moods"), btn("Add the next rival", () => nextRival(l), {help: "Makes a tournament: a copy of this level with another figure, another way of playing and more speed."}));
  return out;
}
