/* The world map: levels that sit together as rooms. A room is one or more whole screens, and the hero walks from one to the next. */
const RW = 20, RH = 13, WORLD = 32;                           // tiles in one screen, screens on each side of the map
const rm = {tab: null, zoom: 88, x: null, y: 0, sel: -1};
const isRoom = l => !!l.room && ["platformer", "topdown"].includes(l.mode);
const roomSize = l => [Math.ceil(l.w / RW), Math.ceil(l.h / RH)];
const isHard = v => P.tiles[v]?.type === "solid";
function roomAtCell(x, y, not) {
  return P.levels.findIndex((l, i) => { if (i === not || !isRoom(l)) return false; const [w, h] = roomSize(l); return x >= l.room.x && y >= l.room.y && x < l.room.x + w && y < l.room.y + h; });
}
function roomFits(i, x, y, w, h) {
  if (x < 0 || y < 0 || x + w > WORLD || y + h > WORLD) return false;
  for (let b = y; b < y + h; b++) for (let a = x; a < x + w; a++) if (roomAtCell(a, b, i) >= 0) return false;
  return true;
}
/* Every side of every screen where two rooms meet or a room is open to nothing. */
function roomDoors() {
  const out = [];
  P.levels.forEach((l, i) => {
    if (!isRoom(l)) return;
    const [w, h] = roomSize(l), open = (q, x, y) => x < q.w && y < q.h && !isHard(q.map[y * q.w + x]);
    const side = (cx, cy, down, back) => {                      // the side of screen cx, cy of this room
      const x = l.room.x + cx + (down ? 0 : back ? -1 : 1), y = l.room.y + cy + (down ? back ? -1 : 1 : 0), j = x < 0 || y < 0 ? -1 : roomAtCell(x, y, i);
      if (back && j >= 0) return;                               // the room on the other side tells about this one
      const n = down ? RW : RH, mine = [], both = [], q = P.levels[j];
      for (let k = 0; k < n; k++) {
        const a = down ? open(l, cx * RW + k, back ? 0 : l.h - 1) : open(l, back ? 0 : l.w - 1, cy * RH + k);
        const b = q && (down ? open(q, (x - q.room.x) * RW + k, 0) : open(q, 0, (y - q.room.y) * RH + k));
        if (a) mine.push(k); if (a && b) both.push(k); if (b && !a) mine.other = true;
      }
      if (j >= 0) out.push({a: i, b: j, down, x: x, y: y, open: both, half: !both.length && (mine.length || mine.other)});
      else if (mine.length && !(down && back)) out.push({a: i, b: -1, down, x: x + (back ? 1 : 0), y, open: mine, pit: down});
    };
    for (let c = 0; c < h; c++) { side(w - 1, c, false, false); side(0, c, false, true); }
    for (let c = 0; c < w; c++) { side(c, h - 1, true, false); side(c, 0, true, true); }
  });
  return out;
}
const firstRoom = () => P.levels.findIndex(isRoom);
function roomsReached(doors) {
  const seen = new Set([firstRoom()]);
  for (let more = true; more;) {
    more = false;
    for (const d of doors) if (d.b >= 0 && d.open.length && seen.has(d.a) !== seen.has(d.b)) { seen.add(d.a); seen.add(d.b); more = true; }
  }
  return seen;
}
/* Make a level a whole number of screens. What is at the far wall stays at the far wall. */
function wallStart(l, down) {
  const n = down ? l.h : l.w, m = down ? l.w : l.h;
  let i = n;
  while (i > n - 6) { let hard = 0; for (let k = 0; k < m; k++) hard += isHard(down ? l.map[(i - 1) * l.w + k] : l.map[k * l.w + i - 1]); if (hard < m * .6) break; i--; }
  return i;
}
/* What stands on the floor (up to 4 tiles high) follows the floor when a room gets higher or lower. */
function roomGrow(l, down, n) { const at = wallStart(l, down) - (down ? 4 : 0); return !n || changeLines(l, down, Math.max(1, n > 0 ? at : at + n), n); }
function wholeScreens(l) {
  const [w, h] = roomSize(l);
  return w * RW * h * RH <= 30000 && roomGrow(l, false, w * RW - l.w) !== false && roomGrow(l, true, h * RH - l.h) !== false;
}
/* Open or close the way between two rooms. */
function roomWays(d, shut) {
  const A = P.levels[d.a], B = P.levels[d.b], sides = [[A, false], [B, true]];
  const theme = l => levelThemes(l).find(k => themeRoles(k).g15 !== undefined);
  const wall = (l, back) => {                                   // how thick the wall is, up to 5
    const c = d.down ? (d.x - l.room.x) * RW : (d.y - l.room.y) * RH, span = d.down ? RW : RH;
    let k = 0;
    for (; k < 5; k++) { let hard = 0; for (let q = 0; q < span; q++) { const [x, y] = d.down ? [c + q, back ? k : l.h - 1 - k] : [back ? k : l.w - 1 - k, c + q]; hard += isHard(l.map[y * l.w + x]); } if (hard < span * .5) break; }
    return {l, back, c, k: Math.max(1, k)};
  };
  const ws = sides.map(([l, back]) => wall(l, back));
  let from, to;
  if (d.down) { from = 8; to = 12; }
  else {                                                        // just above the floor of the room on the left, or of the other one
    const floor = w => { const x = w.back ? w.k : w.l.w - 1 - w.k; for (let y = RH - 1; y > 3; y--) if (!isHard(w.l.map[(w.c + y) * w.l.w + x])) return y === RH - 1 ? 0 : y + 1; return 0; };
    to = Math.min(floor(ws[0]) || 99, floor(ws[1]) || 99); if (to > 12) to = 11; from = to - 4;
  }
  for (const w of ws) {
    const l = w.l, g = Object.assign(grid(l.map, l.w, l.h), {room: true}), r = themeRoles(theme(l)), none = emptyTile(l), cells = [];
    if (shut && r.g15 === undefined) return toast("There is no ground in " + l.name + " to close the way with.");
    const lo = shut ? 0 : from, hi = shut ? (d.down ? RW : RH) : to;
    for (let k = 0; k < (shut ? Math.max(w.k, 2) : w.k); k++) for (let q = lo; q < hi; q++) cells.push(d.down ? [w.c + q, w.back ? k : l.h - 1 - k] : [w.back ? k : l.w - 1 - k, w.c + q]);
    const before = l.map.slice();
    for (const [x, y] of cells) if (!shut) g.set(x, y, none); else if (!isHard(g.at(x, y))) g.set(x, y, r.g15);
    if (d.down && !w.back && !shut) { /* the hole in the floor: nothing more to do */ }
    if (d.down && w.back && !shut && l.mode === "platformer") {   // steps up to the hole in the ceiling
      const step = r.oneway ?? P.tiles.findIndex(t => t.type === "oneway"), low = () => { for (let y = w.k; y < l.h; y++) if (isHard(g.at(w.c + 10, y))) return y; return l.h; };
      if (step >= 0) for (let y = w.k + 1, n = 0; y < low() - 2; y += 3, n++) for (let q = 0; q < 3; q++) { const x = w.c + [8, 12, 5][n % 3] + q; if (g.at(x, y) === none) g.set(x, y, step); }
    }
    const xs = cells.map(c => c[0]), ys = cells.map(c => c[1]);
    edgeArea(g, Math.min(...xs) - 1, Math.min(...ys) - 1, Math.max(...xs) + 1, Math.max(...ys) + 1, l.mode === "platformer", before);
  }
  lv.weak = null; commit(); render();
}
/* A new room: walls all around in the look of the level it is made from. */
function newRoom(x, y) {
  const now = P.levels[rm.sel] || P.levels[sel.levels], mode = now.mode === "topdown" ? "topdown" : "platformer", top = mode === "topdown";
  const theme = levelThemes(now).find(k => themeRoles(k).g15 !== undefined) || projectThemes().find(k => themeRoles(k).g15 !== undefined && isTop(k) === top), r = themeRoles(theme);
  const floor = top ? r.floor ?? emptyTile(now) : 0, map = Array(RW * RH).fill(floor), g = Object.assign(grid(map, RW, RH), {room: true});
  if (r.g15 !== undefined) { for (let b = 0; b < RH; b++) for (let a = 0; a < RW; a++) if (a < 2 || b < 2 || a > RW - 3 || b > RH - 3) g.set(a, b, r.g15); edgeArea(g, 0, 0, RW - 1, RH - 1, !top, Array(RW * RH).fill(0)); }
  let heroes = now.things.filter(t => P.objects[t.o]?.kind === "player").map(t => t.o); if (!heroes.length) heroes = [P.objects.findIndex(o => o.kind === "player")].filter(i => i >= 0);
  const l = {...clone({...now, map: [], things: [], stamps: undefined, back: null}), back: now.back ? clone(now.back) : null, name: "Room " + (P.levels.filter(isRoom).length + 1), mode, w: RW, h: RH, map, things: heroes.map((o, i) => ({o, x: 4 + i, y: RH - 4})), rules: [], room: {x, y}};
  P.levels.push(l); rm.sel = P.levels.length - 1; commit(); render();
}
/* ---- the view ---- */
function roomView() {
  const Z = rm.zoom, H = Math.round(Z * RH / RW), doors = roomDoors(), first = firstRoom(), reached = roomsReached(doors);
  if (!P.levels[rm.sel]) rm.sel = -1;
  const rooms = P.levels.map((l, i) => [l, i]).filter(q => isRoom(q[0])), rest = P.levels.map((l, i) => [l, i]).filter(q => !isRoom(q[0]) && ["platformer", "topdown"].includes(q[0].mode));
  const field_ = h("div", {class: "rooms", style: `width:${WORLD * Z}px;height:${WORLD * H}px;background-size:${Z}px ${H}px`});
  const scroller = h("div", {class: "roomscroll"}, field_);
  const place = (el, x, y, w, hh) => Object.assign(el.style, {left: x * Z + "px", top: y * H + "px", width: w * Z + "px", height: hh * H + "px"});
  const cell = e => { const b = field_.getBoundingClientRect(); return [(e.clientX - b.left) / Z, (e.clientY - b.top) / H]; };
  const plus = h("div", {class: "roomplus"}, "+"); plus.hidden = true; field_.append(plus);
  let spot = null, press = null;
  field_.addEventListener("pointermove", e => {
    if (e.target !== field_ || e.buttons) { plus.hidden = true; return; }
    const [x, y] = cell(e).map(Math.floor); spot = x >= 0 && y >= 0 && x < WORLD && y < WORLD && roomAtCell(x, y) < 0 ? [x, y] : null;
    plus.hidden = !spot; if (spot) place(plus, x, y, 1, 1);
  });
  field_.addEventListener("pointerleave", () => { plus.hidden = true; });
  field_.addEventListener("pointerdown", e => {                  // an empty place: click for a new room, drag to move the view
    if (e.target !== field_ || e.button > 1) return;
    press = [e.clientX, e.clientY, scroller.scrollLeft, scroller.scrollTop, false]; field_.setPointerCapture(e.pointerId);
  });
  field_.addEventListener("pointermove", e => { if (!press) return; if (Math.hypot(e.clientX - press[0], e.clientY - press[1]) > 5) press[4] = true; if (press[4]) { scroller.scrollLeft = press[2] + press[0] - e.clientX; scroller.scrollTop = press[3] + press[1] - e.clientY; } });
  field_.addEventListener("pointerup", e => { const p = press; press = null; if (p && !p[4] && e.button === 0) { const [x, y] = cell(e).map(Math.floor); if (roomAtCell(x, y) < 0) newRoom(x, y); } });
  const put = (i, x, y) => {
    const l = P.levels[i], [w, hh] = roomSize(l);
    if (!roomFits(i, x, y, w, hh)) { toast("There is no room for it there."); return false; }
    if (!isRoom(l)) { const was = [l.w, l.h]; if (wholeScreens(l) === false) return false; if (was[0] !== l.w || was[1] !== l.h) toast(`${l.name} is now ${l.w} × ${l.h} tiles, so it fills whole screens.`); }
    l.room = {x, y}; rm.sel = i; commit(); render(); return true;
  };
  for (const [l, i] of rooms) {
    const [w, hh] = roomSize(l), pic = miniature(l, w * Z - 2, hh * H - 2);
    const grip = h("i", {class: "grip", title: "Drag to make the room bigger or smaller"});
    const el = h("div", {class: "room" + (i === rm.sel ? " on" : "") + (reached.has(i) ? "" : " lost"), tabindex: 0, role: "button", "aria-label": l.name, title: l.name + ". Drag to move it, double-click to open it."}, pic, h("b", {}, (i === first ? "▶ " : "") + l.name), grip);
    place(el, l.room.x, l.room.y, w, hh);
    let d = null;
    el.addEventListener("pointerdown", e => { if (e.button) return; e.preventDefault(); el.focus({preventScroll: true}); const c = cell(e); d = {c, grow: e.target === grip, x: l.room.x, y: l.room.y, w, h: hh, moved: false}; el.setPointerCapture(e.pointerId); });
    el.addEventListener("pointermove", e => {
      if (!d) return;
      const c = cell(e), dx = c[0] - d.c[0], dy = c[1] - d.c[1];
      if (!d.moved && Math.hypot(dx * Z, dy * H) < 5) return;
      d.moved = true; el.classList.add("drag");
      if (d.grow) { d.w = clamp(Math.round(w + dx), 1, WORLD); d.h = clamp(Math.round(hh + dy), 1, WORLD); }
      else { d.x = clamp(Math.round(l.room.x + dx), 0, WORLD - w); d.y = clamp(Math.round(l.room.y + dy), 0, WORLD - hh); }
      place(el, d.x, d.y, d.w, d.h); el.classList.toggle("bad", !roomFits(i, d.x, d.y, d.w, d.h));
    });
    el.addEventListener("pointercancel", () => { d = null; render(); });
    el.addEventListener("pointerup", () => {
      const q = d; d = null; if (!q) return;
      if (!q.moved) { if (rm.sel !== i) { rm.sel = i; render(); } return; }
      if (!q.grow) { if (!put(i, q.x, q.y)) render(); return; }
      resizeRoom(i, q.w, q.h);
    });
    el.addEventListener("dblclick", () => openLevel(i));
    el.addEventListener("keydown", e => { if (e.key === "Enter") openLevel(i); });
    field_.append(el);
  }
  for (const d of doors) {                                      // the ways between rooms
    const n = d.down ? RW : RH, a = d.open.length ? d.open[0] : n / 2 - 2, b = d.open.length ? d.open.at(-1) + 1 : n / 2 + 2;
    const state = d.b < 0 ? "out" : d.open.length ? "open" : d.half ? "half" : "shut";
    const say = {open: "Open. Click to close it.", half: "Open on one side only. Click to open the other side.", shut: "Closed. Click to open a way.", out: d.pit ? "A hole with no room below: the hero is hurt and put back." : "Open, but there is no room here."}[state];
    const el = h("button", {class: "way " + state + (d.down ? " down" : ""), title: say, "aria-label": say, onclick: () => { if (d.b >= 0) roomWays(d, state === "open"); }});
    if (d.down) Object.assign(el.style, {left: (d.x + a / n) * Z + "px", top: d.y * H - 5 + "px", width: Math.max(10, (b - a) / n * Z) + "px"});
    else Object.assign(el.style, {left: d.x * Z - 5 + "px", top: (d.y + a / n) * H + "px", height: Math.max(10, (b - a) / n * H) + "px"});
    field_.append(el);
  }
  const resizeRoom = (i, w, hh) => {
    const l = P.levels[i], [w0, h0] = roomSize(l), n = l.things.length;
    if (!roomFits(i, l.room.x, l.room.y, w, hh)) { toast("There is no room for that size."); return render(); }
    if (w * hh * RW * RH > 30000) { toast("That is too big. A room can be at most 115 screens."); return render(); }
    if (w < w0) roomGrow(l, false, (w - w0) * RW); if (hh < h0) roomGrow(l, true, (hh - h0) * RH);
    if (w > w0) roomGrow(l, false, (w - w0) * RW); if (hh > h0) roomGrow(l, true, (hh - h0) * RH);
    commit(); render(); if (l.things.length < n) toast(n - l.things.length + " objects went with it. Undo brings them back.");
  };
  scroller.addEventListener("dragover", e => e.preventDefault());
  scroller.addEventListener("drop", e => { e.preventDefault(); const i = +e.dataTransfer.getData("text/plain"); if (P.levels[i] && !isRoom(P.levels[i])) put(i, ...cell(e).map(Math.floor)); });
  scroller.addEventListener("scroll", () => { rm.x = scroller.scrollLeft; rm.y = scroller.scrollTop; });
  requestAnimationFrame(() => {
    if (rm.x === null) { const xs = rooms.map(q => q[0].room.x), ys = rooms.map(q => q[0].room.y); rm.x = rooms.length ? Math.max(0, (Math.min(...xs) - 1) * Z) : 12 * Z; rm.y = rooms.length ? Math.max(0, (Math.min(...ys) - 1) * H) : 10 * H; }
    scroller.scrollLeft = rm.x; scroller.scrollTop = rm.y;
  });
  const zoom = by => { const old = rm.zoom; rm.zoom = clamp(Math.round(old * by), 36, 220); const k = rm.zoom / old; rm.x = (scroller.scrollLeft + scroller.clientWidth / 2) * k - scroller.clientWidth / 2; rm.y = (scroller.scrollTop + scroller.clientHeight / 2) * k - scroller.clientHeight / 2; render(); };

  const s = P.levels[rm.sel], right = [];
  const count = (label, n, fn) => field(label, h("div", {class: "row"}, btn("−", () => fn(n - 1), {class: "small", disabled: n < 2, "aria-label": "Smaller"}), h("b", {}, String(n)), btn("+", () => fn(n + 1), {class: "small", "aria-label": "Bigger"})));
  if (s && isRoom(s)) {
    const [w, hh] = roomSize(s);
    right.push(h("h3", {}, "Room"), text("Name", s, "name", "", null, 38), count("Screens wide", w, n => resizeRoom(rm.sel, n, hh)), count("Screens high", hh, n => resizeRoom(rm.sel, w, n)),
      h("div", {class: "row"}, btn("Open", () => openLevel(rm.sel), {class: "small go"}), btn("Play", () => playGame(rm.sel), {class: "small"}), rm.sel === first ? "" : btn("Start here", () => { let i = rm.sel; while (i > first) moveItem("levels", i--, -1); rm.sel = first; render(); }, {class: "small", help: "The game begins in this room"})),
      h("div", {class: "row"}, btn("Copy", () => {
        const l = clone(s); l.name = copyName(s.name);
        for (let r = 0; r < WORLD; r++) for (let y = 0; y < WORLD; y++) for (let x = 0; x < WORLD; x++) if (Math.max(Math.abs(x - s.room.x), Math.abs(y - s.room.y)) === r && roomFits(-1, x, y, w, hh)) { l.room = {x, y}; P.levels.push(l); rm.sel = P.levels.length - 1; commit(); return render(); }
      }, {class: "small"}), btn("Off the map", () => { delete s.room; commit(); render(); }, {class: "small", help: "It becomes an ordinary level again"}), P.levels.length > 1 ? btn("Delete", () => { const i = rm.sel; rm.sel = -1; removeItem("levels", i); }, {class: "small danger"}) : ""), h("hr"));
  }
  const lost = rooms.filter(q => !reached.has(q[1])), half = doors.filter(d => d.half), out = doors.filter(d => d.b < 0 && !d.pit), warn = t => right.push(h("div", {class: "warn"}, h("p", {style: "margin:0"}, t)));
  if (lost.length) warn("There is no way to " + lost.map(q => q[0].name).join(", ") + ". Click the line between two rooms to open one.");
  if (half.length) warn("Red lines are open on one side only.");
  if (out.length) warn("Yellow lines are open where there is no room. The hero stops there.");
  if (rooms.length && !P.levels.some(l => isRoom(l) && (l.things.some(t => { const o = P.objects[t.o]; return o?.kind === "goal" || o?.kind === "boss" && o.lastboss; }) || l.map.some(v => P.tiles[v]?.type === "goal")))) warn("None of the rooms has a goal or a last boss, so the game can't be finished.");
  right.push(h("h3", {}, "Levels that are not rooms"), rest.length ? h("div", {class: "restlist"}, rest.map(([l, i]) => {
    const c = btn([miniature(l, 96, 44), h("span", {}, l.name)], () => {
      const [w, hh] = roomSize(l), z = rooms.length ? P.levels[first].room : {x: 14, y: 12};
      for (let r = 0; r < WORLD; r++) for (let y = 0; y < WORLD; y++) for (let x = 0; x < WORLD; x++) if (Math.max(Math.abs(x - z.x), Math.abs(y - z.y)) === r && roomFits(i, x, y, w, hh)) return put(i, x, y);
    }, {class: "item", draggable: true, title: "Drag it onto the map, or click to add it"});
    c.addEventListener("dragstart", e => e.dataTransfer.setData("text/plain", String(i)));
    return c;
  })) : h("p", {class: "dim"}, "None"));
  right.push(h("details", {}, h("summary", {}, "How rooms work"), h("p", {class: "note"}, "The hero walks, falls or jumps straight into the next room. START shows a map of the rooms the player has seen. Keys and things that were taken stay taken, and a checkpoint saves the game."), h("p", {class: "note"}, "Rules that begin when the level starts run on the first visit only. Doors, keys and carried things such as double jump decide where the player can go.")));
  return h("div", {class: "roomcols"}, h("div", {class: "stage"}, scroller, rooms.length ? "" : h("div", {class: "roomhint"}, h("b", {}, "Build a world of rooms"), h("span", {}, "Click a square to make a room, or drag a level in from the right.")),
    h("div", {class: "zoom"}, btn("−", () => zoom(.8), {class: "small", title: "Zoom out"}), btn("+", () => zoom(1.25), {class: "small", title: "Zoom in"}))), h("div", {class: "side", "data-keep": "roomside"}, right));
}
