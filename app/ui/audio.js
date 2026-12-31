"use strict";
/* The Sound and Music tabs. "Listen" plays what the console itself would play. */
let sounding = null;
function stopSound() { sounding?.pause(); sounding = null; }
async function listen(body, b, began) {
  stopSound();
  const label = b.textContent;
  b.disabled = true; b.textContent = "Getting ready…";
  try {
    const r = await api("listen", body);
    sounding = new Audio("data:audio/wav;base64," + r.wav);
    sounding.play(); began?.(sounding);
  } catch (e) { oops(e); } finally { b.disabled = false; b.textContent = label; }
}
const R = (a, b) => Math.round(a + Math.random() * (b - a)), oneOf = a => a[R(0, a.length - 1)];
const fmIdea = (inst, tune, start, by, more) => ({wave: "fm", inst, tune, start, end: Math.round(start * by), jump: 0, wobble: 0, ring: 16, hiss: 0, swap: false, ...more});
const IDEAS = {
  Jump: () => ({wave: "square", start: R(180, 380), end: R(550, 1100), length: R(9, 16), jump: 0, wobble: 0}),
  Coin: () => ({wave: "square", start: R(700, 1200), end: 0, length: R(14, 24), jump: oneOf([3, 4, 5, 7, 12]), wobble: 0}),
  Shot: () => ({wave: oneOf(["square", "both"]), start: R(900, 2200), end: R(120, 400), length: R(6, 14), jump: 0, wobble: 0}),
  Explosion: () => ({wave: "noise", start: R(600, 2000), end: R(60, 150), length: R(28, 60), jump: 0, wobble: 0}),
  Hurt: () => ({wave: "both", start: R(300, 600), end: R(70, 160), length: R(12, 26), jump: 0, wobble: R(0, 4)}),
  "Power up": () => ({wave: "square", start: R(250, 450), end: R(900, 1600), length: R(30, 50), jump: oneOf([0, 5, 7]), wobble: R(2, 6)}),
  Bell: () => fmIdea("Chime", oneOf(["0:4 5:4 12:24", "0:3 7:26", "0:5 4:5 7:5 12:20", "12:3 7:3 12:22"]), R(500, 1300), 1, {swap: true}),
  Spring: () => fmIdea("Coil", `0:${R(3, 8)} ${R(5, 14)}:${R(18, 34)}`, R(200, 450), 1.2, {wobble: R(0, 2)}),
  Bumper: () => fmIdea("Bumper bell", `0:3 ${R(3, 12)}:${R(16, 34)}`, R(180, 420), 1, {swap: true}),
  Engine: () => fmIdea("Rev", `0:${R(14, 30)} 12:${R(8, 20)}`, R(90, 220), R(12, 24) / 10),
  Boom: () => fmIdea("Boom", `0:5 ${R(-7, 0)}:${R(18, 44)}`, R(80, 220), .5, {wobble: R(0, 4), hiss: R(8, 15)}),
  Surprise: () => ({wave: oneOf(["square", "noise", "both"]), start: R(80, 2500), end: R(80, 2500), length: R(6, 60), jump: R(-12, 12), wobble: oneOf([0, 0, R(1, 12)])}),
};
/* Recorded sounds: 16 kHz, 8 bits, signed, the way the console plays them. */
const RATE = 16000, LONGEST = 10;
const pcmOf = s => Uint8Array.from(atob(s.pcm || ""), c => c.charCodeAt(0));
async function toPcm(buf) {
  const ctx = mu.ctx ??= new AudioContext(), a = await ctx.decodeAudioData(buf);
  const off = new OfflineAudioContext(1, Math.max(1, Math.ceil(Math.min(a.duration, 60) * RATE)), RATE), src = off.createBufferSource();
  src.buffer = a; src.connect(off.destination); src.start();
  let d = (await off.startRendering()).getChannelData(0), top = 0;
  for (const v of d) top = Math.max(top, Math.abs(v));
  if (top < .003) throw Error("That recording is silent.");
  let i = 0, e = d.length; while (Math.abs(d[i]) < top * .02) i++; while (Math.abs(d[e - 1]) < top * .02) e--;
  i = Math.max(0, i - 160); d = d.subarray(i, Math.min(e + 800, i + LONGEST * RATE, d.length));
  let t = ""; for (let k = 0; k < d.length; k++) t += String.fromCharCode(Math.round(d[k] / top * 125 * Math.min(1, (d.length - k) / 200)) & 255);
  return btoa(t);
}
function recording(s, curve) {                              // the buttons for a recorded sound
  const take = async blob => { try { s.pcm = await toPcm(await blob.arrayBuffer()); commit(); render(); document.getElementById("listen")?.click(); } catch (e) { oops(e.message.includes("silent") ? e : Error("That file could not be read as sound.")); } };
  const pick = h("input", {type: "file", accept: "audio/*,.wav,.mp3,.ogg,.flac", style: "display:none", onchange: () => pick.files[0] && take(pick.files[0])});
  let mic = null;
  const rec = btn("● Record", async () => {
    if (mic) return mic.stop();
    try {
      const st = await navigator.mediaDevices.getUserMedia({audio: true}), parts = [];
      mic = new MediaRecorder(st); mic.ondataavailable = e => parts.push(e.data);
      mic.onstop = () => { st.getTracks().forEach(t => t.stop()); mic = null; rec.textContent = "● Record"; take(new Blob(parts)); };
      mic.start(); rec.textContent = "■ Stop recording"; const m = mic; setTimeout(() => m.state === "recording" && m.stop(), LONGEST * 1000);
    } catch { oops(Error("No microphone could be used. Check that one is plugged in and allowed.")); }
  }, {help: "Say something, or make a noise. Ten seconds at most."});
  const d = pcmOf(s), x = curve.getContext("2d");
  views.push(() => { x.clearRect(0, 0, 480, 90); x.fillStyle = "#ffb224"; for (let i = 0; i < 480 && d.length; i++) { let m = 0; for (let k = Math.floor(i * d.length / 480); k < (i + 1) * d.length / 480; k++) m = Math.max(m, Math.abs(d[k] > 127 ? d[k] - 256 : d[k])); x.fillRect(i, 45 - m / 3, 1, m / 1.5 + 1); } });
  return [h("div", {class: "row"}, rec, btn("Choose a sound file…", () => pick.click()), pick, h("span", {class: "dim"}, d.length ? `${(d.length / RATE).toFixed(1)} seconds, ${Math.ceil(d.length / 1024)} KB` : "Nothing recorded yet.")),
    h("p", {class: "note"}, "Voices, shouts, real explosions: anything can be used. Silence at the ends is cut away. One second takes 16 KB of the cartridge. Use only sounds you may use.")];
}
TABS.Sound = () => {
  const s = P.sounds[sel.sounds], make = () => addItem("sounds", {name: "New sound", wave: "square", start: 440, end: 880, length: 14, volume: 11, fade: true, jump: 0, wobble: 0});
  const left = sideList("sounds", null, make);
  if (!s) return h("div", {class: "cols two"}, left, h("div", {class: "mid"}, "Make your first sound."));
  const play = btn("▶ Listen", () => listen({sound: s}, play), {class: "go"});
  const curve = h("canvas", {width: 480, height: 90, style: "background:#10131a;border-radius:6px;max-width:100%"}), draw = () => {
    const tune = s.wave === "fm" && (s.tune || "0:12").split(/[ ,]+/).filter(Boolean).map(w => w.split(":").map(Number)).flatMap(([u, f]) => Array(clamp(f || 6, 1, 120)).fill(u || 0));
    const x = curve.getContext("2d"), n = tune ? Math.min(tune.length, 120) : s.length, y = f => 85 - Math.log(clamp(f, 60, 8000) / 60) / Math.log(8000 / 60) * 80;
    x.clearRect(0, 0, 480, 90); x.fillStyle = s.wave === "noise" ? "#9aa4b8" : "#ffb224";
    for (let i = 0; i < n; i++) { const t = i / Math.max(1, n - 1); let f = s.start * (s.end / s.start) ** t; if (tune) f *= 2 ** (tune[i] / 12); else if (t >= .35) f *= 2 ** (s.jump / 12); if (s.wobble) f *= 2 ** (Math.sin(i * 1.6) * s.wobble / 12); const v = s.volume / 15 * (s.fade ? 1 - t * .9 : 1); x.globalAlpha = .25 + .75 * v; x.fillRect(i * 480 / 120, y(f) - 6 * v, 3, 2 + 12 * v); }
  };
  const fm = s.wave === "fm", real = s.wave === "recorded", tone = choose("Tone", s, "wave", [["square", "Beep"], ["noise", "Noise"], ["both", "Both"], ["fm", "FM instrument"], ["recorded", "Recorded sound"]], "", () => { if (s.wave === "fm") { s.inst ||= "Chime"; s.tune ??= "0:4 5:4 12:24"; s.ring ??= 14; s.hiss ??= 0; } if (s.wave === "recorded") s.volume = 15; render(); });
  if (real) return h("div", {class: "cols two"}, left, h("div", {class: "mid"}, h("div", {style: "max-width:520px"},
    h("h3", {style: "margin-top:0"}, "This sound"), curve, h("div", {class: "row"}, Object.assign(play, {id: "listen", disabled: !s.pcm})), recording(s, curve), text("Name", s, "name"), tone, range("Volume", s, "volume", 0, 15, 1))));
  views.push(draw);
  return h("div", {class: "cols two"}, left, h("div", {class: "mid"}, h("div", {style: "max-width:520px"},
    h("h3", {style: "margin-top:0"}, "Give me an idea"), h("p", {class: "note", style: "margin-top:0"}, "Each click makes a new sound of that kind."), h("div", {class: "row"}, Object.entries(IDEAS).map(([n, f]) => btn(n, () => { const v = f(); if (!v.end) v.end = v.start; Object.assign(s, {volume: 12, fade: true}, v); commit(); render(); document.getElementById("listen")?.click(); }))),
    h("h3", {}, "This sound"), curve, h("div", {class: "row"}, Object.assign(play, {id: "listen"})),
    text("Name", s, "name"), tone,
    fm && choose("Instrument", s, "inst", instruments()), fm && h("div", {class: "row"}, btn("Instrument from a file…", () => importInstrument(v => s.inst = v), {title: "Instruments from FM trackers: .tfi or .vgi"})),
    fm && text("Notes", s, "tune", "Half notes up, then how long: 0:4 5:4 12:24 plays three rising notes. 60 is one second."),
    range("Pitch at start", s, "start", 60, 4000, 10, "", draw), range("Pitch at end", s, "end", 60, 4000, 10, "", draw), !fm && range("Length", s, "length", 1, 120, 1, "60 is one second.", draw), range("Volume", s, "volume", 0, 15, 1, "", draw),
    fm && range("Noise with it", s, "hiss", 0, 15, 1, "Good for bangs and splashes."), fm && range("Rings out", s, "ring", 0, 60, 1, "How long it may fade away afterwards."), fm && tick("Left and right in turn", s, "swap", "Every other time from the other speaker."),
    !fm && range("Step in pitch", s, "jump", -24, 24, 1, "Jumps up or down part way through, like a coin sound.", draw), range("Wobble", s, "wobble", 0, 12, 1, "", draw), tick("Fades out", s, "fade", "", draw))));
};

const mu = {ch: 0, pat: 0, len: 2, scale: "Major", root: 0, ctx: null};
const SCALES = {"All notes": null, Major: [0, 2, 4, 5, 7, 9, 11], Minor: [0, 2, 3, 5, 7, 8, 10], "Five notes": [0, 2, 4, 7, 9]};
const NOTE = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"], INST = ["Piano", "Synth lead", "Brass", "Bell", "Organ", "Strings", "Slap bass", "Round bass",
  "Bright piano", "Electric piano", "Glass piano", "Harpsichord", "Glockenspiel", "Music box", "Vibraphone", "Steel drums", "Rock organ", "Harmonica", "Nylon guitar", "Steel guitar", "Clean guitar", "Distorted guitar", "Upright bass", "Fretless bass", "Pop bass", "Synth bass", "Violin", "Harp", "String section", "Choir", "Trumpet", "Trombone", "Tuba", "Synth brass", "Soprano sax", "Alto sax", "Tenor sax", "Recorder", "Square lead", "Saw lead", "Poly synth", "Bright synth", "Warm pad", "Crystal", "Echo drops",
  "Chime", "Coil", "Rev", "Boom", "Bumper bell", "Thud", "Squeal", "Glow"];
const instruments = () => [...INST.map(n => [n, n]), ...(P.instruments || []).map(i => ["#" + i.data, i.name])];
function importInstrument(done) {                           // .tfi and .vgi, the usual files from FM trackers
  const f = h("input", {type: "file", accept: ".tfi,.vgi", multiple: true, onchange: async () => {
    let last;
    for (const file of f.files) {
      const b = new Uint8Array(await file.arrayBuffer()), at = b.length === 42 ? 2 : b.length === 43 ? 3 : 0;
      if (!at) { toast(file.name + " is not a .tfi or .vgi instrument."); continue; }
      const rows = [[], [], [], [], [], []];
      for (let i = 0; i < 4; i++) {
        const [mul, dt, tl, rs, ar, dr, sr, rr, sl] = b.subarray(at + i * 10), d = clamp(dt, 0, 6) - 3;
        [(d < 0 ? 4 - d : d) << 4 | mul & 15, tl & 127, (rs & 3) << 6 | ar & 31, dr & 159, sr & 31, (sl & 15) << 4 | rr & 15].forEach((v, r) => rows[r].push(v));
      }
      const data = [(b[1] & 7) << 3 | b[0] & 7, ...rows.flat()].map(v => v.toString(16).padStart(2, "0")).join("");
      P.instruments ||= [];
      if (!P.instruments.some(i => i.data === data)) P.instruments.push({name: file.name.replace(/\.\w+$/, "").slice(0, 40), data});
      last = "#" + data;
    }
    if (last) { done(last); commit(); render(); }
  }});
  f.click();
}
function blip(note) {                                       // a quick beep while drawing notes
  const c = mu.ctx ??= new AudioContext(), o = c.createOscillator(), g = c.createGain();
  o.type = "triangle"; o.frequency.value = 440 * 2 ** ((note - 1 - 57) / 12);
  g.gain.setValueAtTime(.2, c.currentTime); g.gain.exponentialRampToValueAtTime(.001, c.currentTime + .3);
  o.connect(g).connect(c.destination); o.start(); o.stop(c.currentTime + .3);
}
TABS.Music = () => {
  const s = P.songs[sel.songs], make = () => { mu.pat = 0; addItem("songs", {name: "New song", kit: "studio", echo: false, tempo: 120, loop: true, inst: ["Synth lead", "Piano", "Round bass"], vol: [12, 9, 13], patterns: [Array(128).fill(0)], order: [0]}); };
  const left = sideList("songs", null, make);
  if (!s) return h("div", {class: "cols two"}, left, h("div", {class: "mid"}, "Make your first song."));
  mu.pat = clamp(mu.pat, 0, s.patterns.length - 1);
  s.kit ??= "chip"; s.echo ??= false;
  const p = s.patterns[mu.pat], ch = mu.ch, CW = 24, RH = 14, LOW = 13, HIGH = 84, rows = ch === 3 ? 5 : HIGH - LOW + 1, colors = ["#ffb224", "#5aa2ff", "#4ee0a0"], parts = ["Melody", "Harmony", "Bass", "Drums"], hit = ["Crash", "Hi-hat", "Tom", "Snare", "Kick"], bit = [16, 4, 8, 2, 1];
  const rh = ch === 3 ? 34 : RH, c = h("canvas", {width: 32 * CW + 52, height: rows * rh, style: "cursor:pointer;touch-action:none"}), x = c.getContext("2d"), good = n => !SCALES[mu.scale] || SCALES[mu.scale].includes(((n - 1 - mu.root) % 12 + 12) % 12);
  let now = -1, down = null;
  const lenAt = (k, i) => { let n = 1; while (i + n < 32 && !p[(i + n) * 4 + k]) n++; return n; };
  const draw = () => {
    for (let r = 0; r < rows; r++) {
      const n = HIGH - r;
      x.fillStyle = ch === 3 ? (r % 2 ? "#1c202a" : "#222734") : good(n) ? (SCALES[mu.scale] ? "#262d3c" : "#1e2330") : "#14171e"; x.fillRect(0, r * rh, c.width, rh);
      x.fillStyle = "#9aa4b8"; x.font = "11px Segoe UI";
      if (ch === 3) x.fillText(hit[r], 6, r * rh + 21); else if ((n - 1) % 12 === mu.root || (n - 1) % 12 === 0) x.fillText(NOTE[(n - 1) % 12] + Math.floor((n - 1) / 12), 8, r * rh + 11);
      x.fillStyle = "#0b0d12"; x.fillRect(0, r * rh, c.width, 1);
    }
    for (let i = 0; i <= 32; i++) { x.fillStyle = i % 16 ? i % 4 ? "#ffffff10" : "#ffffff30" : "#ffffff70"; x.fillRect(52 + i * CW, 0, 1, c.height); }
    if (ch === 3) for (let i = 0; i < 32; i++) bit.forEach((b, r) => { if (p[i * 4 + 3] & b) { x.fillStyle = "#ffb224"; x.fillRect(54 + i * CW, r * rh + 4, CW - 4, rh - 8); } });
    else for (const k of [0, 1, 2].filter(v => v !== ch).concat(ch)) for (let i = 0; i < 32; i++) { const v = p[i * 4 + k]; if (v && v !== 255) { x.globalAlpha = k === ch ? 1 : .3; x.fillStyle = colors[k]; x.fillRect(53 + i * CW, (HIGH - v) * rh + 2, lenAt(k, i) * CW - 2, rh - 3); x.globalAlpha = 1; } }
    if (now >= 0) { x.fillStyle = "#ffffff30"; x.fillRect(52 + now * CW, 0, CW, c.height); }
  };
  const at = e => { const b = c.getBoundingClientRect(); return [clamp(Math.floor((e.clientX - b.left - 52) / CW), 0, 31), clamp(Math.floor((e.clientY - b.top) / rh), 0, rows - 1)]; };
  const place = (i, n, len) => { p.splice(0, 128, ...down.old); const end = Math.min(32, i + len); for (let k = i; k < end; k++) p[k * 4 + ch] = 0; p[i * 4 + ch] = n; if (end < 32 && !p[end * 4 + ch]) p[end * 4 + ch] = 255; };
  c.addEventListener("contextmenu", e => e.preventDefault());
  c.addEventListener("pointerdown", e => {
    const [i, r] = at(e);
    c.setPointerCapture(e.pointerId);
    if (ch === 3) { const on = !(p[i * 4 + 3] & bit[r]); down = {r, on}; p[i * 4 + 3] = on ? p[i * 4 + 3] | bit[r] : p[i * 4 + 3] & ~bit[r]; return draw(); }
    const n = HIGH - r;
    let st = i; while (st > 0 && !p[st * 4 + ch]) st--;
    if (p[st * 4 + ch] === n) { const len = lenAt(ch, st), e2 = st + len; p[st * 4 + ch] = st ? 255 : 0; if (p[e2 * 4 + ch] === 255) p[e2 * 4 + ch] = 0; commit(); return draw(); }      // click a note: remove it
    if (e.button === 2 || !good(n)) return;
    down = {i, n, old: [...p]}; place(i, n, mu.len); blip(n); draw();
  });
  c.addEventListener("pointermove", e => {
    if (!down) return;
    const [i, r] = at(e);
    if (ch === 3) p[i * 4 + 3] = down.on ? p[i * 4 + 3] | bit[down.r] : p[i * 4 + 3] & ~bit[down.r];
    else { const n = HIGH - r; if (i > down.i) mu.len = i - down.i + 1; else if (i === down.i && mu.len > 1 && down.moved) mu.len = 1; if (i !== down.i) down.moved = true; if (n !== down.n && good(n) && !down.moved) { down.n = n; blip(n); } place(down.i, down.n, mu.len); }
    draw();
  });
  c.addEventListener("pointerup", () => { if (down) { down = null; commit(); draw(); } });
  views.push(() => { draw(); if (ch !== 3) { const used = Array.from({length: 32}, (_, i) => p[i * 4 + ch]).filter(v => v && v !== 255), mid = used.length ? (Math.max(...used) + Math.min(...used)) / 2 : ch === 2 ? 30 : 61; roll.scrollTop = roll.dataset.set ? roll.scrollTop : (HIGH - mid) * rh - roll.clientHeight / 2; } });
  const roll = h("div", {class: "roll"}, c), L = i => i < 26 ? String.fromCharCode(65 + i) : "A" + String.fromCharCode(39 + i);
  const run = b => a => { const at0 = Date.now(); clearInterval(run.t); const t = run.t = setInterval(() => { if (a.paused || a !== sounding) { clearInterval(t); now = -1; return draw(); } const st = Math.floor(a.currentTime * s.tempo * 4 / 60), o = s.order[Math.floor(st / 32) % s.order.length]; now = o === mu.pat ? st % 32 : -1; draw(); }, 40); timers.push(t); };
  const play = btn("▶ Listen to the song", () => listen({song: s}, play, run()), {class: "go"}), one = btn("▶ This part", () => listen({song: {...s, order: [mu.pat], loop: true}}, one, a => { const t = setInterval(() => { if (a.paused || a !== sounding) { clearInterval(t); now = -1; return draw(); } now = Math.floor(a.currentTime * s.tempo * 4 / 60) % 32; draw(); }, 40); timers.push(t); }));
  const ctl = {scale: mu.scale, root: mu.root};
  const uiPick = (list, k) => { const e = h("select", {"aria-label": k, onchange: () => { mu[k] = list[e.selectedIndex][0]; render(); }}, list.map(([v, t]) => h("option", {selected: v === ctl[k]}, t))); return e; };
  return h("div", {class: "cols two"}, left, h("div", {class: "mid", "data-keep": "music"},
    h("div", {class: "row"}, play, one, btn("■ Stop", stopSound), h("div", {style: "width:200px"}, text("Name", s, "name")), h("div", {style: "width:300px"}, range("Tempo", s, "tempo", 40, 240, 1, "Beats per minute.")), tick("Repeats", s, "loop", "Play the song again when it ends.", () => {}), tick("Echo", s, "echo", "The melody comes back a little later and quieter, for a bigger sound.", () => {})),
    h("div", {class: "row"}, parts.map((t, i) => btn(t, () => { mu.ch = i; render(); }, {class: i === ch ? "on" : ""})), ch < 3 ? [h("span", {class: "dim"}, "played by"), options(s.inst, ch, instruments(), () => {}, {"aria-label": "Instrument"}), btn("From a file…", () => importInstrument(v => s.inst[ch] = v), {title: "Instruments from FM trackers: .tfi or .vgi"}), h("div", {style: "width:270px"}, range("Volume", s.vol, ch, 0, 15, 1))] : ""),
    ch < 3 ? h("div", {class: "row"}, h("span", {class: "dim"}, "Notes that fit together:"), uiPick(NOTE.map((n, i) => [i, n]), "root"), uiPick(Object.keys(SCALES).map(n => [n, n]), "scale"), h("span", {class: "dim"}, "Click to add a note, drag to make it longer, click it again to remove it.")) : h("div", {class: "row"}, h("span", {class: "dim"}, "Drum kit:"), options(s, "kit", [["chip", "Chip drums"], ["studio", "Studio (recorded)"], ["deep", "Deep (recorded)"], ["electro", "Electro (recorded)"]], () => {}, {"aria-label": "Drum kit"}), h("span", {class: "dim"}, "Click to add or remove a drum hit.")),
    roll,
    h("h3", {}, "Parts"), h("div", {class: "row"}, s.patterns.map((_, i) => btn("Part " + L(i), () => { mu.pat = i; render(); }, {class: i === mu.pat ? "on" : ""})), btn("+ Empty", () => { s.patterns.push(Array(128).fill(0)); mu.pat = s.patterns.length - 1; commit(); render(); }, {class: "small", disabled: s.patterns.length > 50}), btn("+ Copy of this", () => { s.patterns.push([...p]); mu.pat = s.patterns.length - 1; commit(); render(); }, {class: "small", disabled: s.patterns.length > 50}),
      btn("Delete part", () => { s.patterns.splice(mu.pat, 1); s.order = s.order.filter(v => v !== mu.pat).map(v => v > mu.pat ? v - 1 : v); if (!s.order.length) s.order = [0]; commit(); render(); }, {class: "small danger", disabled: s.patterns.length < 2})),
    h("h3", {}, "The song plays these parts in order"), h("div", {class: "row"}, s.order.map((v, i) => btn(L(v) + " ✕", () => { if (s.order.length > 1) { s.order.splice(i, 1); commit(); render(); } }, {class: "small", help: "Click to take it out."})), btn(`+ Add part ${L(mu.pat)} last`, () => { s.order.push(mu.pat); commit(); render(); }, {class: "small", disabled: s.order.length > 249}))));
};
