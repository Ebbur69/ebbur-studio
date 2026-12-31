"use strict";
/* The first page: open a project or start a new one. */
async function startPage() {
  drawTop(); drawStatus();
  const main = document.getElementById("main");
  let d;
  try { d = await api("list"); } catch (e) { return oops(e); }
  if (P) return;
  const open = async f => { try { const r = await api("load", {file: f}); opened(r.file, r.project); if (r.renewed) toast(`${r.renewed} old pictures in the levels were exchanged for the new drawings.`); } catch (e) { oops(e); } };
  const make = t => {
    const name = h("input", {value: "", placeholder: "Name of your game", maxLength: 38, style: "width:100%"});
    const go = async () => { try { const r = await api("new", {key: t.key, name: name.value.trim() || undefined}); opened(r.file, r.project); } catch (e) { oops(e); } };
    const box = dialog("New game: " + t.label, name, [["Cancel"], ["Create", go, "go"]]);
    name.addEventListener("keydown", e => { if (e.key === "Enter") { e.preventDefault(); go(); box.done(); } });
    name.focus();
  };
  const pick = () => {
    const f = h("input", {type: "file", accept: ".json,.bin,.md,.gen"});
    f.addEventListener("change", () => {
      const r = new FileReader();
      r.onload = async () => { try { const q = await api("open", {data: r.result.split(",")[1] || ""}); opened(q.file, q.project); } catch (e) { oops(e); } };
      if (f.files[0]) r.readAsDataURL(f.files[0]);
    });
    f.click();
  };
  main.replaceChildren(h("div", {class: "mid", style: "height:100%"}, h("div", {class: "page"},
    h("h1", {}, "Make a Sega Genesis game"),
    h("p", {class: "dim"}, "Pick a finished little game and change it into your own. No programming needed."),
    h("h2", {}, "Start a new game"),
    h("div", {class: "cards"}, d.templates.map(t => btn([h("img", {src: `t-${t.key}.png`, alt: ""}), h("div", {}, h("b", {}, t.label), h("div", {class: "dim"}, t.text))], () => make(t), {class: "pick"}))),
    h("h2", {}, "Your games"), h("div", {class: "list"}, d.projects.map(p => btn([h("b", {class: "grow"}, p.file), h("span", {class: "dim"}, p.time)], () => open(p.file), {class: "item"}))),
    h("div", {class: "row"}, btn("Open a file…", pick, {title: "A project file, or a ROM you made with Ebbur Studio"}), btn("Show the projects folder", () => api("show", {what: "projects"})), btn("Credits", showCredits)))));
}
const alive = new EventSource("/alive?" + TOKEN);
alive.onerror = () => { info.saveError = "Ebbur Studio is not running any more. Close this window and start it again."; drawStatus(); };
startPage();

async function showCredits() {                               // who made the art: the program's own first, then the free packs
  await loadLibrary();
  const c = LIB.credits, own = Object.keys(c).filter(k => /^(own|user)/.test(k)), row = k => h("p", {}, h("b", {}, c[k].title), h("div", {class: "dim"}, `${c[k].author} · ${c[k].license}`));
  dialog("Credits", h("div", {style: "max-height:60vh;overflow:auto"}, P && gameCredits().length ? [h("h3", {}, "In this game"), gameCredits().map(creditLine)] : "", h("h3", {}, "Original art"), own.map(row),
    h("p", {class: "dim"}, "The heroes, robots, bosses, rings, machines, worlds and backgrounds of the fast runner mode, partly made with AI picture tools."),
    h("h3", {}, "Free packs"), Object.keys(c).filter(k => !own.includes(k)).map(row)), [["Close", null, "primary"]]);
}
