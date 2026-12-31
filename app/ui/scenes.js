"use strict";
/* The Scenes page: pages with pictures, menus of your own and the title, each with a preview (scenes.py, scenes.h). */
const sc = {part: "Pages", page: 0, title: 0};
const MOVE = [["", "Stands still"], ["left", "Glides to the left"], ["right", "Glides to the right"], ["up", "Slowly upwards"], ["down", "Slowly downwards"]];
const TITLE_ROW = {start: "Start / New game", continue: "Continue", scores: "High scores", options: "Options", scene: "Show pages"};
const TITLE_WORD = {start: "START", continue: "CONTINUE", scores: "HIGH SCORES", options: "OPTIONS", scene: "PAGES"};
const OPTION = {difficulty: "Difficulty", lives: "Lives", sound: "Sound test"};
const inTitle = s => (s.titleMenu ||= {}).rows ||= ["continue", "start", ...(s.scores ? ["scores"] : [])].map(v => ({do: v}));
const madeMenu = s => (s.titleMenu?.rows || [{do: "start"}, ...(s.scores ? [{do: "scores"}] : [])]);
const newPage = () => ({picture: -1, text: "", move: "", place: "bottom", time: 0});

function remapScenes(list, at, acts) {                          // called by remap in core.js
  const s = P.settings, t = s.titleMenu;
  if (list === "pictures") {
    (P.scenes || []).forEach(q => q.pages.forEach(g => at(g, "picture")));
    (P.menus || []).forEach(m => at(m, "picture")); at(t, "picture");
  }
  if (list === "songs") (P.scenes || []).forEach(q => at(q, "song"));
  if (list === "scenes") { at(s, "intro"); acts(["scene"], "n"); if (t?.rows) { t.rows.forEach(r => { if (r.do === "scene") at(r, "n"); }); t.rows = t.rows.filter(r => r.do !== "scene" || r.n >= 0); } }
  if (list === "menus") { at(s, "pauseMenu"); acts(["menu"], "n"); }
}
function pageOf(a) {                                            // which pages or which menu an action shows
  const list = a.act === "scene" ? "scenes" : "menus";
  P[list] ||= [];
  return P[list].length ? options(a, "n", names(list, "Pick one"), null, {"aria-label": "Pick"})
    : btn(a.act === "scene" ? "Make pages first" : "Make a menu first", () => { TAB = "Scenes"; sc.part = a.act === "scene" ? "Pages" : "Menus"; render(); }, {class: "small"});
}

/* ---- pictures ---- */
async function choosePicture(o, after) {
  try { await loadLibrary(); } catch (e) { return oops(e); }
  const use = i => { box.done(); o.picture = i; after?.(); commit(); render(); }, look = (c, name, f) => btn([copyCanvas(c), name], f, {class: "look"});
  const box = dialog("Picture", h("div", {class: "wide"},
    h("div", {class: "row"}, btn("Use a picture file", () => { box.done(); pictureFile(i => { o.picture = i; after?.(); commit(); render(); }); }, {class: "go", help: "PNG or JPG. It is made to fit the screen and gets 15 colours."})),
    h("h3", {}, "In this game"), h("div", {class: "looks"}, btn([h("div", {class: "nopic"}), "No picture"], () => use(-1), {class: "look"}), (P.pictures || []).map((p, i) => look(picture(p.px, p.w, p.h, palOf(p.pal)), p.name, () => use(i)))),
    h("h3", {}, "From the library"), h("div", {class: "looks"}, Object.entries(LIB.pictures).filter(([k]) => !(P.pictures || []).some(p => p.lib === k)).map(([k, p]) =>
      look(libPicture(p.px, p.w, p.h, p.pal), p.name, async () => { const r = await addPart("picture", k); if (r) use(r.pictures[0]); else box.done(); })))), [["Cancel"]]);
}
function pictureFile(done) {
  const file = h("input", {type: "file", accept: "image/*"});
  file.addEventListener("change", async () => {
    if (!file.files[0]) return;
    try { done(addPicture(await createImageBitmap(file.files[0]), file.files[0].name.replace(/\.\w+$/, ""))); } catch (e) { oops(e instanceof DOMException ? new Error("That file could not be opened as a picture.") : e); }
  });
  file.click();
}
function addPicture(img, name, w = 320, hh = 224) {                   // makes it fit the screen, or a wider background, with 15 colours
  if ((P.pictures ||= []).length >= 40) throw new Error("A game can have 40 pictures, and this one is full.");
  if (P.palettes.length >= PALETTES) throw new Error(`A game can have ${PALETTES} palettes.`);
  const k = Math.max(w / img.width, hh / img.height), x = h("canvas", {width: w, height: hh}).getContext("2d");
  x.imageSmoothingEnabled = k < 1; x.imageSmoothingQuality = "high";
  x.drawImage(img, (w - img.width * k) / 2, (hh - img.height * k) / 2, img.width * k, img.height * k);
  const d = x.getImageData(0, 0, w, hh).data, count = new Map(), cells = [];
  for (let i = 0; i < d.length; i += 4) { const v = d[i + 3] < 128 ? "#000000" : gen(d[i], d[i + 1], d[i + 2]); cells.push(v); count.set(v, (count.get(v) || 0) + 1); }
  const light = v => rgb(v).reduce((a, b) => a + b), found = (count.size <= 15 ? [...count.keys()] : reduceColors([...count].map(([v, n]) => [...rgb(v), n]), 15)).sort((a, b) => light(a) - light(b));
  const near = new Map([...count.keys()].map(v => { const q = rgb(v); return [v, found.map((f, i) => { const p = rgb(f); return [(p[0] - q[0]) ** 2 * 3 + (p[1] - q[1]) ** 2 * 6 + (p[2] - q[2]) ** 2, i + 1]; }).sort((a, b) => a[0] - b[0])[0][1].toString(16)]; }));
  P.palettes.push(["#000000", ...found, ...Array(15 - found.length).fill("#000000")]);
  return P.pictures.push({name: (name || "").slice(0, 24) || "Picture", w, h: hh, px: cells.map(v => near.get(v)).join(""), pal: P.palettes.length - 1, sky: "#000000"}) - 1;
}
const pictureRow = (label, o, after) => h("div", {class: "row"}, h("span", {class: "grow"}, label + ": " + (P.pictures?.[o.picture]?.name || "none")), btn("Choose", () => choosePicture(o, after), {class: "small"}));

/* ---- the preview: the same rows and widths as in the engine ---- */
function wrapped(s, wide) {
  const out = [];
  for (const part of String(s || "").split("\n")) {
    let row = "";
    for (const w of part.split(" ")) { if (row && (row + " " + w).length > wide) { out.push(row); row = w.slice(0, wide); } else row = row ? row + " " + w : w.slice(0, wide); }
    out.push(row);
  }
  while (out.length && !out[out.length - 1]) out.pop();
  return out;
}
const middle = (g, s, y) => hudWord(g, s, 40 - s.length >> 1, y);
function screenView(paint, label) {
  const c = h("canvas", {width: 320, height: 224, class: "hudview", style: "cursor:default", "aria-label": label}), g = c.getContext("2d");
  c.redraw = () => { g.imageSmoothingEnabled = false; g.fillStyle = "#000"; g.fillRect(0, 0, 320, 224); paint(g); };
  c.redraw();
  return c;
}
function paintPicture(g, n, fit) {
  const p = P.pictures?.[n];
  if (!p) return false;
  const pic = picture(p.px, p.w, p.h, palOf(p.pal));
  if (fit === "center") { g.drawImage(pic, Math.floor((40 - (p.w >> 3)) / 2) * 8, Math.max(0, 28 - (p.h >> 3) >> 1) * 8); return true; }
  g.fillStyle = p.sky || "#000"; g.fillRect(0, 0, 320, 224);
  for (let x = 0; x < 320; x += p.w) { g.drawImage(pic, x, 0); for (let y = p.h; y < 224; y += 8) g.drawImage(pic, 0, p.h - 8, p.w, 8, x, y, p.w, 8); }
  return true;
}
function paintPage(g, q) {
  const pic = paintPicture(g, q.picture, q.move === "left" || q.move === "right" ? "" : q.fit), all = wrapped(q.text, 36), place = q.place || (pic ? "bottom" : "middle");
  const rows = q.crawl ? all.slice(0, 14) : all.slice(0, pic ? 5 : 12), top = q.crawl ? 14 : place === "top" ? 2 : place === "middle" ? 14 - (rows.length >> 1) : 26 - rows.length;
  rows.forEach((s, i) => middle(g, s, top + i));
  if (!q.crawl && !q.time) hudWord(g, ">", 37, 26);
}
function paintMenu(g, m) {
  const head = wrapped((m.text || "").slice(0, 200), 36), rows = (m.rows || []).filter(r => (r.text || "").trim()).slice(0, 8), gap = head.length ? head.length + 1 : 0;
  let top = 25 - rows.length, first = 2;
  if (!paintPicture(g, m.picture)) {
    const l = P.levels[0], p = P.pictures?.[l?.picture];
    g.fillStyle = l?.sky || "#4992db"; g.fillRect(0, 0, 320, 224);
    if (p) g.drawImage(picture(p.px, p.w, p.h, palOf(p.pal)), 0, 224 - p.h);
    g.fillStyle = "#000"; g.fillRect(0, 0, 320, (4 + gap + rows.length) * 8); top = 3 + gap; first = 3;
  }
  head.forEach((s, i) => middle(g, s, first + i));
  rows.forEach((r, i) => hudWord(g, r.text.slice(0, 32), 5, top + i));
  if (rows.length) hudWord(g, ">", 3, top);
}
function paintTitle(g) {
  const s = P.settings, t = s.titleMenu || {}, l = P.levels[t.level] || P.levels[0];
  if (!paintPicture(g, t.picture) && !paintPicture(g, l?.picture)) { g.fillStyle = l?.sky || "#4992db"; g.fillRect(0, 0, 320, 224); }
  if (t.logo !== false) {
    const top = rgb(s.titleColors?.[0] || "#ffff00"), low = rgb(s.titleColors?.[1] || "#ff4900");
    wrapped((P.title || "My game").toUpperCase(), 19).slice(0, 2).forEach((w, i) => {
      const c = h("canvas", {width: w.length * 8, height: 8}), x = c.getContext("2d");
      hudWord(x, w, 0, 0);
      const d = x.getImageData(0, 0, c.width, 8);
      for (let p = 0; p < d.data.length; p += 4) if (d.data[p] > 128) { const y = (p / 4 / c.width | 0) / 7; for (let k = 0; k < 3; k++) d.data[p + k] = top[k] + (low[k] - top[k]) * y; }
      x.putImageData(d, 0, 0); g.drawImage(c, 160 - w.length * 8, 64 + i * 16, w.length * 16, 16);
    });
  }
  const rows = madeMenu(s).filter(r => r.do !== "continue" && (r.do !== "scores" || s.scores) && (r.do !== "scene" || P.scenes?.[r.n])).slice(0, 8);
  if (rows.length < 2) return middle(g, "PRESS START", 20);
  const word = r => (r.text || TITLE_WORD[r.do]).toUpperCase(), wide = Math.max(...madeMenu(s).map(r => word(r).length)), left = wide <= 12 ? 15 : 42 - wide >> 1, by = rows.length > 5 ? 1 : 2;
  rows.forEach((r, i) => hudWord(g, word(r), left, (by === 1 ? 27 - rows.length : 18) + i * by));
  hudWord(g, ">", left - 2, by === 1 ? 27 - rows.length : 18);
}

/* ---- the three parts of the page ---- */
const mover = (list, i, go) => [btn("↑", () => { [list[i], list[i - 1]] = [list[i - 1], list[i]]; go?.(i - 1); commit(); render(); }, {class: "small", disabled: !i, "aria-label": "Earlier"}),
  btn("↓", () => { [list[i], list[i + 1]] = [list[i + 1], list[i]]; go?.(i + 1); commit(); render(); }, {class: "small", disabled: i >= list.length - 1, "aria-label": "Later"}),
  btn("✕", () => { list.splice(i, 1); go?.(Math.max(0, i - 1)); commit(); render(); }, {class: "small danger", "aria-label": "Remove"})];
const empty = (title, words, add, make) => h("div", {class: "mid"}, h("div", {class: "card"}, h("h2", {}, title), h("p", {}, words), btn(add, make, {class: "primary"})));

function pagesPart(tabs) {
  const make = () => { sc.page = 0; addItem("scenes", {name: P.scenes.length ? "Pages " + (P.scenes.length + 1) : "Intro", song: -1, pages: [newPage()]}); };
  const s = P.scenes[sel.scenes = clamp(sel.scenes || 0, 0, Math.max(0, P.scenes.length - 1))], left = sideList("scenes", null, make);
  if (!s) return [left, h("div", {class: "mid"}, tabs, empty("Tell the story in pictures", "Pages with a picture, text and music. Use them as an intro, as “How to play” on the title, or in the middle of a level with the rule action “Show pages with pictures”.", "+ New pages", make))];
  const q = s.pages[sc.page = clamp(sc.page, 0, Math.max(0, s.pages.length - 1))], view = q && screenView(g => paintPage(g, q), "The page"), now = () => view.redraw();
  const mid = h("div", {class: "mid", "data-keep": "scenes"}, tabs, h("div", {class: "card"}, text("Name", s, "name", "", null, 24), h("div", {class: "row"}, s.pages.map((_, i) => btn(String(i + 1), () => { sc.page = i; render(); }, {class: "small" + (i === sc.page ? " on" : ""), "aria-label": "Page " + (i + 1)})),
    btn("+ Page", () => { s.pages.splice(sc.page + 1, 0, {...newPage(), picture: q?.picture ?? -1}); sc.page = Math.min(sc.page + 1, s.pages.length - 1); commit(); render(); }, {class: "small", disabled: s.pages.length >= 30})), view || ""));
  const start = h("input", {type: "checkbox", checked: P.settings.intro === sel.scenes, onchange: e => { P.settings.intro = e.target.checked ? sel.scenes : -1; commit(); render(); }});
  return [left, mid, h("div", {class: "side right"}, h("label", {class: "row"}, start, "Show before the title"), choose("Music", s, "song", names("songs", "Goes on as before")),
    q ? [h("div", {class: "row"}, h("h3", {class: "grow"}, "Page " + (sc.page + 1)), mover(s.pages, sc.page, i => sc.page = i)), pictureRow("Picture", q), area("Text", q, "text", "Long texts are divided over several screens.", 5),
      q.picture >= 0 ? choose("The picture", q, "move", MOVE, "Upwards and downwards need a picture that is higher than 224 pixels.") : "",
      q.picture >= 0 && !["left", "right"].includes(q.move) ? choose("Shown", q, "fit", [["", "Over the whole width"], ["center", "Once, in the middle"]]) : "",
      tick("The text rises like in a film", q, "crawl"), q.crawl ? "" : choose("Text is", q, "place", [["top", "At the top"], ["middle", "In the middle"], ["bottom", "At the bottom"]]),
      q.crawl ? "" : range("Seconds", q, "time", 0, 30, 1, "0 = until the player presses a button.", now, 0)] : "",
    h("p", {class: "dim"}, "A, B and C turn the page. Start skips all of them."))];
}
function menusPart(tabs) {
  const make = () => addItem("menus", {name: "Menu " + (P.menus.length + 1), text: "WHAT NOW?", picture: -1, leave: true, rows: [{text: "Go on", do: []}]});
  const m = P.menus[sel.menus = clamp(sel.menus || 0, 0, Math.max(0, P.menus.length - 1))], left = sideList("menus", null, make);
  if (!m) return [left, h("div", {class: "mid"}, tabs, empty("Your own menus", "Rows the player can pick, and what each of them does. Show a menu with the rule action “Show a menu”, or let its rows be part of the pause.", "+ New menu", make))];
  const view = screenView(g => paintMenu(g, m), "The menu"), {acts} = actionTools();
  const rows = m.rows.map((r, i) => h("div", {class: "card"}, h("div", {class: "row"}, h("b", {}, "Row " + (i + 1)), text("", r, "text", "", () => view.redraw(), 32), h("span", {class: "grow"}), mover(m.rows, i)), acts(r.do ||= [], 0)));
  const pause = h("input", {type: "checkbox", checked: P.settings.pauseMenu === sel.menus, onchange: e => { P.settings.pauseMenu = e.target.checked ? sel.menus : -1; commit(); render(); }});
  return [left, h("div", {class: "mid", "data-keep": "menus"}, tabs, h("div", {class: "card"}, text("Name", m, "name", "", null, 24), view), rows,
      btn("+ Another row", () => { m.rows.push({text: "", do: []}); commit(); render(); }, {disabled: m.rows.length >= 8})),
    h("div", {class: "side right"}, text("Heading", m, "text", "", () => view.redraw(), 200), pictureRow("Picture", m), h("p", {class: "dim"}, "Without a picture the menu lies over the level."),
      tick("B closes the menu", {get leave() { return m.leave !== false; }, set leave(v) { m.leave = v; }}, "leave"), h("label", {class: "row"}, pause, "Part of the pause menu"),
      h("p", {class: "dim"}, "In the pause the rows come after “Continue”, without heading and picture."))];
}
function titlePart(tabs) {
  const s = P.settings, t = s.titleMenu ||= {}, view = screenView(paintTitle, "The title"), rows = madeMenu(s), own = t.rows;
  const list = own || ["continue", "start", ...(s.scores ? ["scores"] : [])].map(v => ({do: v}));
  const more = Object.keys(TITLE_ROW).filter(k => k === "scene" ? P.scenes.length : !list.some(r => r.do === k) && (k !== "scores" || s.scores));
  const word = (r, i) => { const key = "title" + i; return h("input", {value: r.text || "", maxLength: 28, placeholder: TITLE_WORD[r.do], "aria-label": "Name of the row", oninput: e => { const q = inTitle(s)[i]; q.text = e.target.value; commit(key); view.redraw(); }}); };
  const change = f => { f(inTitle(s)); commit(); render(); };
  const on = k => !Array.isArray(t.options) || t.options.includes(k);
  return [h("div", {class: "mid", "data-keep": "title"}, tabs, h("div", {class: "card"}, view, h("p", {class: "dim"}, "“Continue” is only there when a game is saved. With a single row it says PRESS START.")),
    h("div", {class: "card"}, h("h3", {}, "Rows"), list.map((r, i) => h("div", {class: "row"}, h("span", {style: "width:130px"}, TITLE_ROW[r.do]), word(r, i),
        r.do === "scene" ? h("select", {"aria-label": "Pages", onchange: e => change(q => q[i].n = e.target.selectedIndex)}, P.scenes.map((c, n) => h("option", {selected: n === r.n}, c.name))) : "",
        btn("↑", () => change(q => [q[i], q[i - 1]] = [q[i - 1], q[i]]), {class: "small", disabled: !i, "aria-label": "Earlier"}), btn("✕", () => change(q => q.splice(i, 1)), {class: "small danger", disabled: r.do === "start", "aria-label": "Remove"}))),
      h("div", {class: "row"}, list.length < 8 ? more.map(k => btn("+ " + TITLE_ROW[k], () => change(q => q.push(k === "scene" ? {do: k, n: 0, text: "How to play"} : {do: k})), {class: "small"})) : ""))),
    h("div", {class: "side right"}, pictureRow("Picture", t), h("p", {class: "dim"}, "Without a picture the title shows a level's background."),
      t.picture >= 0 ? choose("The picture", t, "move", MOVE) : choose("Background from", t, "level", names("levels", "The first level")),
      tick("Show the game's name", {get logo() { return t.logo !== false; }, set logo(v) { t.logo = v; }}, "logo", "Turn it off when the name is already in the picture."),
      list.some(r => r.do === "options") ? [h("h3", {}, "Options"), Object.keys(OPTION).map(k => h("label", {class: "row"}, h("input", {type: "checkbox", checked: on(k), onchange: e => { t.options = Object.keys(OPTION).filter(q => q === k ? e.target.checked : on(q)); commit(); render(); }}), OPTION[k])),
        h("p", {class: "dim"}, "Easy halves what the player loses, hard doubles it.")] : "",
      choose("Before the title", s, "intro", names("scenes", "Nothing")), choose("Title music", s, "titleSong", names("songs", "No music")))];
}
TABS.Scenes = () => {
  if (!LIB) { loadLibrary().then(() => TAB === "Scenes" && render()).catch(oops); return h("div", {class: "mid"}, "One moment…"); }
  P.scenes ||= []; P.menus ||= []; P.pictures ||= [];
  const tabs = h("div", {class: "row"}, ["Pages", "Menus", "Title"].map(k => btn(k, () => { sc.part = k; render(); }, {class: k === sc.part ? "on" : "", "aria-pressed": k === sc.part})));
  const parts = sc.part === "Pages" ? pagesPart(tabs) : sc.part === "Menus" ? menusPart(tabs) : titlePart(tabs);
  return h("div", {class: "cols" + (parts.length === 2 ? " two" : ""), style: sc.part === "Title" ? "grid-template-columns:minmax(0,1fr) 300px" : ""}, parts);
};
