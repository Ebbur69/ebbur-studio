// Changing what is already there: the exact numbers of the game and its hero, and a copy of anything in the shelf.
let exactOpen = false;
const folded = (title, note, parts) => h("details", {class: "card", open: exactOpen, ontoggle: e => exactOpen = e.currentTarget.open}, h("summary", {}, title), h("p", {class: "note"}, note), h("div", {class: "grid2"}, parts));
function back(o, keys) { return btn("Back to normal", () => { keys.forEach(k => delete o[k]); commit(); render(); }, {class: "small", disabled: !keys.some(k => k in o)}); }

function exactNumbers(s) {
  return folded("Exact numbers", "For fine tuning. Leave them alone and everything works as before.", [
    h("div", {}, range("Coins for an extra life", s, "lifeCoins", 5, 999, 1, "If coins give a life.", null, 100), range("Coins for the super form", s, "superCoins", 1, 999, 1, "", null, 50), range("Seconds of air under water", s, "air", 6, 120, 1, "The last five are counted down.", null, 20), range("Seconds in a day", s, "dayTime", 20, 1800, 10, "In levels where day and night take turns. Close to half of it is evening and night.", null, 240)),
    h("div", {}, range("Bounce on enemies", s, "bounce", 1, 12, .1, "How hard the player is thrown up after landing on one.", null, 3.5), range("Safe after a hit", s, "safe", .3, 4, .1, "Seconds when nothing can hurt the player again.", null, 1.5),
      range("Smallest jump", s, "jumpCut", .2, 12, .1, "The speed left when the jump button is let go early. High = every jump is a big one.", null, 1.5)),
    back(s, ["lifeCoins", "superCoins", "air", "bounce", "safe", "jumpCut", "dayTime"])]);
}
function heroNumbers(o) {                                    // only for a hero with real speed and slopes (engine/momentum.h)
  if (!o.momentum) return "";
  const r = (t, k, help) => range(t, o, k, 10, 400, 5, help, null, 100);
  return folded("Exact speed", "In percent of the normal.", [h("div", {}, r("Gains speed", "pickup", "How fast the hero gets going."), r("Brakes", "brakes", "When you steer the other way.")),
    h("div", {}, r("Slows down alone", "slows", "When no direction is pressed."), r("Loses speed rolling", "rolls", "Low = rolls very far.")), back(o, ["pickup", "brakes", "slows", "rolls"])]);
}

/* "Change a copy": whatever is in the hand becomes the user's own, and the original stays as it is */
function copyInHand(l) {
  const b = lv.brush; if (!b) return toast("Pick something in the shelf first.");
  if (b.shape) return shapeMaker(b.theme, b.shape);
  if (b.kind === "thing") {
    const o = P.objects[b.o]; if (!o) return;
    if (P.objects.length >= 250 || P.sprites.length >= 250) return toast("A game can have 250 kinds of objects.");
    const c = clone(o), s = P.sprites[o.sprite] && clone(P.sprites[o.sprite]);
    delete c.lib; delete c.mine; c.name = copyName(o.name).slice(0, 38);
    if (s) { delete s.lib; s.name = c.name; c.sprite = P.sprites.push(s) - 1; sel.sprites = c.sprite; sel.frame = 0; }
    sel.objects = P.objects.push(c) - 1; lv.brush = {kind: "thing", o: sel.objects}; lv.tool = "Draw"; TAB = "Objects"; commit(); render();
    return toast(`“${c.name}” is yours: change its picture and what it does. “${o.name}” stays as it was.`);
  }
  if (b.kind === "terrain" && isMade(b.theme)) return makeTexture(b.theme, k => setBrush({...b, theme: k}));
  ownTile();
}
