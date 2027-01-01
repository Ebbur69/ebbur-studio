// Rules: when something happens, the game does something. Also shown on the pages of the things, and the maker's own numbers.
const WHEN = [["start", "the level starts"], ["touch", "the player touches"], ["defeat", "the player beats"], ["gone", "none are left of"], ["score", "the score reaches"], ["keys", "the player has this many keys"], ["time", "this many seconds have passed"], ["end", "a shooter level reaches its end"], ["solved", "every block is on a spot"], ["has", "the player gets"], ["count", "the player has collected"], ["hit", "the player hits"], ["every", "Again and again, after this many seconds"], ["number", "one of your numbers reaches"], ["night", "night falls"], ["day", "morning comes"], ["won", "a minigame is won"], ["lost", "a minigame is lost"], ["cleared", "every enemy is beaten"]];
const ACT = [["message", "Show a message"], ["battle", "Start a battle"], ["join", "Somebody joins the team"], ["rest", "Heal the whole team"], ["save", "Save the game"], ["score", "Give points"], ["heal", "Give hearts"], ["hurt", "Take hearts"], ["life", "Give extra lives"], ["key", "Give keys"], ["weapon", "Give the weapon"], ["give", "Give"], ["take", "Take from the bag:"], ["coins", "Give coins"], ["pay", "Take coins"], ["spend", "Take what was collected:"], ["ask", "Ask a question"], ["remove", "Remove all"], ["appear", "Make hidden ones appear:"], ["sound", "Play a sound"], ["music", "Change the music"], ["next", "Go to the next level"], ["goto", "Go to level"], ["win", "Win the game"], ["gameover", "End the game"], ["story", "Tell a story on a black screen"], ["walk", "Scene: walk"], ["look", "Scene: look at"], ["wait", "Scene: wait"], ["fade", "Scene: darkness"], ["shake", "Shake the ground"], ["scene", "Show pages with pictures"], ["menu", "Show a menu"], ["title", "Go back to the title"], ["numadd", "Your number: add"], ["numtake", "Your number: take away"], ["numset", "Your number: set to"], ["clock", "Change the time of day to"], ["play", "Play a minigame"]];
function actionTools() {                                       // the fields of a list of actions: for rules and for the rows of menus
  const num = (o, k, max) => { const key = "f" + ++fieldNo; return h("input", {type: "number", min: 0, max, value: o[k] ?? 1, style: "width:90px", "aria-label": "Number", oninput: e => { if (e.target.value !== "") save1(o, k, clamp(Math.round(+e.target.value), 0, max), null, key); }}); };
  const pick = (o, k, list, none) => options(o, k, names(list, none), null, {"aria-label": "Pick"});
  const again = () => { commit(); render(); }, who = none => [[-1, none], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => P.objects[n].kind !== "player")];
  const only = (o, kinds, none) => options(o, "obj", [[-1, none], ...P.objects.map((q, n) => [n, q.name]).filter(([n]) => kinds.includes(P.objects[n].kind))], null, {"aria-label": "Pick"});
  const words = (o, k, hint, max) => { const key = "f" + ++fieldNo; return h(k === "text" && max > 300 ? "textarea" : "input", {class: "grow", rows: max > 1000 ? 5 : 2, value: o[k] || "", maxLength: max, placeholder: hint, "aria-label": hint, oninput: e => save1(o, k, e.target.value, null, key)}); };
  const steps = (a, k, max, min = -max) => { const key = "f" + ++fieldNo; return h("input", {type: "number", min, max, step: k === "time" ? .1 : 1, value: a[k] ?? (k === "time" ? 1 : 0), style: "width:80px", "aria-label": k === "dx" ? "Tiles to the right" : k === "dy" ? "Tiles down" : "Seconds", oninput: e => { if (e.target.value !== "") save1(a, k, clamp(+e.target.value, min, max), null, key); }}); };
  const reset = a => { a.n = a.act === "play" ? Math.max(0, P.levels.findIndex(isMini)) : ["goto", "sound", "music", "fade", "scene", "menu"].includes(a.act) ? 0 : a.act === "score" ? 100 : ["coins", "pay", "spend"].includes(a.act) ? 10 : 1; a.obj = -1;
    if (a.act === "clock") a.hour = "morning"; if (a.act === "walk") Object.assign(a, {dx: 3, dy: 0}); if (NUMACT.includes(a.act)) { a.no = 0; firstNumber(); } if (a.act === "battle") a.foes = a.foes || [{c: -1, level: 5}]; if (a.act === "join") Object.assign(a, {c: -1, level: 5}); if (a.act === "ask") a.answers = a.answers || [{text: "Yes", do: []}, {text: "No", do: []}]; again(); };
  const row = (list, a, i, deep) => h("div", {class: "row"}, options(a, "act", ACT.filter(([v]) => (v !== "ask" || deep < 2 || a.act === "ask") && (P.battle?.on || a.act === v || !["battle", "join", "rest"].includes(v))), () => reset(a), {"aria-label": "Action"}),
    a.act === "message" ? words(a, "text", "What should it say?", 400) : a.act === "ask" ? words(a, "text", "What is the question?", 130) : a.act === "story" ? words(a, "text", "Once upon a time…", 1200) : "",
    ["score", "heal", "hurt", "life", "key", "coins", "pay", "spend"].includes(a.act) ? num(a, "n", a.act === "score" ? 60000 : ["coins", "pay", "spend"].includes(a.act) ? 999 : 99) : "",
    NUMACT.includes(a.act) ? [num(a, "n", 60000), h("span", {}, a.act === "numadd" ? "to" : a.act === "numtake" ? "from" : "for"), whichNumber(a)] : "",
    ["remove", "appear"].includes(a.act) ? pick(a, "obj", "objects", "Pick an object") : a.act === "give" ? only(a, PICKUPS, "Pick an object") : a.act === "take" ? only(a, ["item"], "Pick a thing") : a.act === "spend" ? only(a, ["collectible"], "Pick what") : "",
    a.act === "walk" ? [options(a, "obj", who("The player"), null, {"aria-label": "Who"}), steps(a, "dx", 60), h("span", {}, "tiles right,"), steps(a, "dy", 60), h("span", {}, "down")] : a.act === "look" ? options(a, "obj", who("The player"), null, {"aria-label": "At what"}) : "",
    ["wait", "shake"].includes(a.act) ? [steps(a, "time", 30, .1), h("span", {}, "seconds")] : a.act === "fade" ? options(a, "n", [[0, "Turn the lights out"], [1, "Turn them on again"]], null, {"aria-label": "Light"}) : "",
    a.act === "battle" ? fighters(a.foes = a.foes || [], 3, "+ One more") : a.act === "join" ? [options(a, "c", cNames("Pick a creature"), null, {"aria-label": "Creature"}), small(a, "level", 1, 50, "Level", 5)] : "",
    a.act === "clock" ? options(a, "hour", [["morning", "Morning"], ["evening", "Evening"], ["night", "Night"]], null, {"aria-label": "Time of day"}) : "",
    a.act === "goto" || a.act === "play" ? options(a, "n", P.levels.map((l, i) => [i, levelTitle(l, i)]), null, {"aria-label": "Level"}) : a.act === "sound" ? pick(a, "n", "sounds") : a.act === "music" ? pick(a, "n", "songs") : a.act === "scene" || a.act === "menu" ? pageOf(a) : "",
    btn("↑", () => { [list[i], list[i - 1]] = [list[i - 1], list[i]]; again(); }, {class: "small", disabled: !i, "aria-label": "Earlier"}), btn("✕", () => { list.splice(i, 1); again(); }, {class: "small danger", "aria-label": "Remove this action"}));
  const acts = (list, deep) => [list.map((a, i) => [row(list, a, i, deep), a.act === "ask" ? h("div", {class: "answers"}, (a.answers = a.answers || []).map((q, j) => h("div", {class: "answer"},
      h("div", {class: "row"}, h("b", {}, "Answer"), words(q, "text", "What the player can answer", 32), btn("✕", () => { a.answers.splice(j, 1); again(); }, {class: "small danger", "aria-label": "Remove this answer"})), acts(q.do = q.do || [], deep + 1))),
      a.answers.length < 6 ? btn("+ Another answer", () => { a.answers.push({text: "", do: []}); again(); }, {class: "small"}) : "") : ""]),
    h("div", {class: "row"}, btn("+ Then…", () => { list.push({act: "message", obj: -1, n: 1, text: ""}); again(); }, {class: "small"}))];
  return {num, pick, only, acts};
}
const NUMACT = ["numset", "numadd", "numtake"], ABOUT = ["touch", "defeat", "gone", "hit"];   // the rules that are about one kind of thing
/* one rule as a card; on: the object whose page it is shown on, which then needs no picking */
function ruleCard(r, i, tools, on) {
  const {num, pick, only, acts} = tools, things = P.objects.map((q, n) => [n, q.name]).filter(([n]) => P.objects[n].kind === "item"), again = () => { commit(); render(); };
  const have = none => [[-1, none], ...things], test = r.test || {is: ""};
  const bag = things.length ? h("div", {class: "row"}, h("span", {class: "dim"}, "Only if the player has"), options(r, "has", have("anything")), h("span", {class: "dim"}, "and does not have"), options(r, "lacks", have("–"))) : "";
  const only2 = P.numbers?.length || test.is ? h("div", {class: "row"}, h("span", {class: "dim"}, "Only if"), test.is ? [whichNumber(test), options(test, "is", [["least", "is at least"], ["below", "is less than"], ["is", "is exactly"], ["", "– does not matter"]], again, {"aria-label": "How"}), num(test, "n", 60000)]
    : btn("+ a number of yours is …", () => { r.test = {no: 0, is: "least", n: 1}; again(); }, {class: "small"})) : "";
  return h("div", {class: "card"}, h("div", {class: "row"}, h("b", {}, "When"),
      options(r, "when", on ? WHEN.filter(([v]) => ABOUT.includes(v) || v === r.when) : WHEN, () => { if (r.when === "number") { r.no = r.no || 0; firstNumber(); } if (["won", "lost"].includes(r.when)) { r.n = -1; r.repeat = true; } else if (r.n < 0) r.n = 1; again(); }, {"aria-label": "When"}),
      on ? h("b", {}, on.name) : ABOUT.includes(r.when) ? pick(r, "obj", "objects", "Pick an object") : r.when === "has" ? only(r, ["item"], "Pick a thing") : "",
      r.when === "number" ? whichNumber(r) : "", ["won", "lost"].includes(r.when) ? options(r, "n", [[-1, "any minigame"], ...P.levels.map((l, i) => [i, l]).filter(([i, l]) => isMini(l) || i === r.n).map(([i, l]) => [i, l.name])], null, {"aria-label": "Minigame"}) : "", ["score", "keys", "time", "count", "every", "number"].includes(r.when) ? num(r, "n", 60000) : "", r.when === "count" ? only(r, ["collectible"], "Pick what") : "",
      h("span", {}, "in"), options(r, "level", names("levels", "any level"), null, {"aria-label": "Level"}), h("span", {class: "grow"}), btn("Delete rule", () => { P.rules.splice(i, 1); again(); }, {class: "small danger"})),
    bag, only2, acts(r.do, 0), r.when === "every" ? "" : r.when === "start" ? tick("Only the first time in a game, not when you come back", r, "first") : tick("Every time, not just once", r, "repeat"));
}
TABS.Rules = () => {
  const tools = actionTools();
  return h("div", {class: "mid", style: "height:100%", "data-keep": "rules"}, h("div", {class: "page"}, h("p", {class: "dim"}, "Rules make things happen: “When the player touches the crown, show a message and win the game.”"),
    P.rules.map((r, i) => ruleCard(r, i, tools)),
    btn("+ New rule", () => { P.rules.push({when: "touch", obj: -1, n: 1, level: -1, repeat: false, do: [{act: "message", obj: -1, n: 1, text: ""}]}); commit(); render(); }, {class: P.rules.length ? "" : "go"}), " ", btn("+ Ready rule", readyRules, {help: "Pick from a list and answer a few questions. It becomes an ordinary rule that you can change."}),
    numberPage()));
};

/* the same rules on the page of the thing they are about */
function whatHappens(o) {
  const at = P.objects.indexOf(o), k = o.kind, tools = actionTools(), mine = P.rules.map((r, i) => [r, i]).filter(([r]) => r.obj === at && ABOUT.includes(r.when));
  if (at < 0 || k === "player") return "";
  const add = when => { P.rules.push({when, obj: at, n: 1, level: -1, repeat: when !== "gone", do: [{act: "message", obj: -1, n: 1, text: ""}]}); commit(); render(); };
  const beats = k === "boss" || k.startsWith("enemy");
  return [h("h3", {}, "What happens"), mine.length ? "" : h("p", {class: "note"}, "Pick a moment, and then what the game does: a message, points, a sound, something hidden that appears …"), mine.map(([r, i]) => ruleCard(r, i, tools, o)),
    h("div", {class: "row"}, btn("+ When touched", () => add("touch"), {class: "small"}), beats ? [btn("+ When hit", () => add("hit"), {class: "small"}), btn("+ When beaten", () => add("defeat"), {class: "small"})] : "", btn("+ When all are gone", () => add("gone"), {class: "small"}))];
}

/* ---- numbers of your own: up to eight, for anything the game should count or remember ---- */
function firstNumber() { P.numbers ||= []; if (!P.numbers.length) P.numbers.push({name: "My number", start: 0}); }
function whichNumber(o) {
  const all = (P.numbers || []).map((q, i) => [i, q.name || "Number " + (i + 1)]);
  if (!all.length) return btn("Make a number", () => { firstNumber(); o.no = 0; commit(); render(); }, {class: "small"});
  return options(o, "no", all, null, {"aria-label": "Which number"});
}
function removeNumber(n) {
  P.numbers.splice(n, 1);
  const fix = q => { if (q && q.no > n) q.no--; else if (q && q.no === n) q.no = 0; };
  const each = list => (list || []).forEach(a => { if (NUMACT.includes(a.act)) fix(a); (a.answers || []).forEach(q => each(q.do)); });
  P.rules = P.rules.filter(r => !(r.when === "number" && r.no === n));
  P.rules.forEach(r => { if (r.when === "number") fix(r); if (r.test?.no === n) delete r.test; else fix(r.test); });
  const gone = a => NUMACT.includes(a.act) && a.no === n, sweep = list => { for (let i = (list || []).length - 1; i >= 0; i--) if (gone(list[i])) list.splice(i, 1); else (list[i].answers || []).forEach(q => sweep(q.do)); };
  for (const r of [...P.rules, ...(P.menus || []).flatMap(m => m.rows || [])]) { sweep(r.do); each(r.do); }
  (P.huds || []).forEach(d => { d.pieces = d.pieces.filter(q => !(q.what === "number" && (q.no || 0) === n)); d.pieces.forEach(fix); });
  commit(); render();
}
function numberPage() {
  const all = P.numbers || [];
  return [h("h2", {}, "Your own numbers"), h("p", {class: "note"}, "For anything the game should count or remember: friends saved, fuel, how angry the king is. Rules change them and look at them, and the Screen page can show them. They are kept when the game is saved."),
    all.map((q, i) => h("div", {class: "card"}, h("div", {class: "grid2"}, h("div", {}, text("Name", q, "name", "", null, 24)), h("div", {}, range("Starts at", q, "start", 0, 60000, 1, "", null, 0), tick("Starts over in every level", q, "level"))),
      btn("Remove number", () => removeNumber(i), {class: "small danger"}))),
    all.length < 8 ? btn("+ New number", () => { (P.numbers ||= []).push({name: "Number " + (all.length + 1), start: 0}); commit(); render(); }, {class: "small"}) : ""];
}
