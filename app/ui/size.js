"use strict";
/* How big the game is, and what takes the room. Only what the game uses goes into the cartridge. */
const CARTRIDGE = 4 * 1024 * 1024, bytesText = n => n < 1000 * 1024 ? Math.max(n ? 1 : 0, Math.round(n / 1024)) + " KB" : (n / 1024 / 1024).toFixed(2) + " MB";
const SIZE_HELP = {
  "Figures": "Every frame of every figure in your levels. Fewer or smaller frames make this less.",
  "Tiles and backgrounds": "The pictures of the ground and the backgrounds. The same tile in many levels is there once.",
  "Sounds and music": "Recorded sounds take by far the most: 16 KB for a second. Written music and sounds are tiny.",
  "Levels, rules and texts": "Maps, things, rules, pages and texts.",
  "The engine and your code": "The program itself. It is the same for every game."};
const gameSize = () => (info.parts || []).reduce((s, p) => s + p[1], 0);
function sizeMeter() {
  if (!info.parts) return "";
  const n = gameSize();
  return h("button", {class: "sizebtn", title: "How much of the largest cartridge the game fills. Click to see what takes the room.", onclick: showSize}, "Game ",
    h("meter", {min: 0, max: CARTRIDGE, high: CARTRIDGE * .85, value: n}), ` ${bytesText(n)} of 4 MB`);
}
function sizeTable(parts) {
  const most = Math.max(...parts.map(p => p[1]), 1);
  return h("div", {class: "sizes"}, parts.map(([name, n]) => h("div", {title: SIZE_HELP[name] || ""}, h("b", {}, name), h("i", {}, h("s", {style: `width:${Math.max(1, n / most * 100)}%`})), h("span", {}, bytesText(n)))));
}
function showSize() {
  const left = info.unused || {}, some = Object.entries(left).filter(([, v]) => v.length), n = gameSize();
  dialog("The size of the game", h("div", {},
    h("p", {}, `About ${bytesText(n)}. A cartridge holds 4 MB at most, and ${bytesText(Math.max(0, CARTRIDGE - n))} is free.`),
    sizeTable(info.parts), h("p", {class: "note"}, "Point at a line to read what it is. The finished file is rounded up to the next 128 KB."),
    some.length ? h("h3", {}, "In your project, but not in the game") : h("p", {}, "Everything in your project is used in the game."),
    some.map(([what, names]) => h("p", {}, h("b", {}, `${names.length} ${names.length === 1 ? what.slice(0, -1) : what}: `), names.slice(0, 40).join(", ") + (names.length > 40 ? " …" : ""))),
    some.length ? h("p", {class: "note"}, "They take no room in the cartridge. You don't have to remove them.") : ""), [["Close", null, "go"]]);
}
