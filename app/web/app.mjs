// Copyright (c) 2026 Conte Audio Lab
// DCO-2's page: the editor (the MKS-50's APR and IPR, DCO-2's own edit request and write), the ROM loader
// (romsysex.mjs), tones in and out (calpreset.mjs: with their extras, or .syx, APRs and bulk dumps), the own banks and the Wi-Fi network for Ableton Link
// (wifi.mjs), over Web MIDI to the FM-1.
import * as C from "./calpreset.mjs";
import * as R from "./romsysex.mjs";
import * as W from "./wifi.mjs";
import { LCD_FONT } from "./lcdfont.mjs";
import * as L from "./layout.mjs";
import { PARAMS, NPARAM, INIT, valueText, sx, aprIn, iprIn, writeReplyIn, identityRequest, identityIn, takesRawBend, IN_USE, extrasRequest, extrasIn, useExtras,
  writeFrame, writtenIn, cleanName, CHARS,
  NAME_LEN, BANKS, bankSelectIn, programChangeIn, volumeIn, keysIn, selectProgram, isVoiceMessage, programNumber } from "./params.mjs";

const $ = (id) => document.getElementById(id);
const CH = 0;                                     // the MIDI channel the page talks on (the FM-1 answers on any: omni)

const state = {
  values: INIT.slice(),                           // the edit buffer, as the FM-1 last said or the page set it
  name: "INIT TONE ",
  stored: null,                                   // the tone as loaded, for COMPARE: {values, name}
  sel: 14,                                        // CUTOFF
  bank: 0, prog: 0, comparing: false,
  dial: "value",                                  // what the dial turns: value, select, name, time
  cursor: 0,                                      // the name's character the dial and the keys set
  extras: false,                                  // the firmware keeps the presets' extras (1.1.0 and later)
  shiftBend: true,                                // the firmware takes BEND RANGE shifted (before 1.1.2); a later one reads both
  timeOffset: 0,                                  // ENV TIME: how far the times moved since it was pressed
};

/* ---------------------------------------------------------------- MIDI --- */
const midi = { access: null, input: null, output: null, waiters: [], bank: 0 };   // bank: the FM-1's last bank select

function send(bytes) {
  if (!midi.output) throw new Error("not connected");
  midi.output.send(bytes instanceof Uint8Array ? bytes : Uint8Array.from(bytes));
}

// resolves with the first incoming message `match` returns a value for, or null after ms
function expect(match, ms = 2000) {
  return new Promise((resolve) => {
    const w = { match, resolve, timer: setTimeout(() => { midi.waiters.splice(midi.waiters.indexOf(w), 1); resolve(null); }, ms) };
    midi.waiters.push(w);
  });
}

function onMessage(e) {
  const b = e.data;
  for (const w of [...midi.waiters]) {
    const v = w.match(b);
    if (v !== null && v !== undefined) {
      clearTimeout(w.timer);
      midi.waiters.splice(midi.waiters.indexOf(w), 1);
      w.resolve(v);
    }
  }
  if (busy) return;
  const apr = aprIn(b);
  if (apr && !state.comparing) {
    state.values = apr.values;
    state.name = apr.name;
    if (!state.stored) state.stored = { values: apr.values.slice(), name: apr.name };
    render();
  }
  // the FM-1's panel: a value turned there shows here, selected, and turns the dial as much; another tone there,
  // here (its APR asked for); its volume (MASTER), on VOLUME
  const changes = iprIn(b);
  if (changes) {
    const [last, to] = changes[changes.length - 1];
    spinDial(Math.max(-15, Math.min(15, to - state.values[last])) * DIAL_STEP);
    if (state.comparing) {                        // the FM-1 plays the stored tone, now edited: leave COMPARE
      showCompare(false);
      sync();
    } else {
      for (const [i, v] of changes) {
        state.values[i] = v;
        pending.delete(i);
      }
    }
    state.sel = last;
    render();
  }
  const volume = volumeIn(b);
  if (volume !== null) {
    play.volume = volume;
    renderPlay();
  }
  const keys = keysIn(b);                         // the FM-1's octave and transposition: its OCT buttons, or ours
  if (keys) {
    play.oct = keys.octave;
    play.ktrWait = keys.transpose === null;
    if (keys.transpose !== null) play.ktr = keys.transpose;
    renderPlay();
  }
  const bank = bankSelectIn(b);
  if (bank !== null) midi.bank = bank;
  const program = programChangeIn(b);
  if (program !== null) {
    state.bank = Math.min(BANKS.length - 1, midi.bank + (program >> 6));
    state.prog = program & 63;
    state.stored = null;
    showCompare(false);
    render();
    sync();
  }
}

// the FM-1's port names (fm1-base's tools/fm1ports.py): felucca-bsp calls its USB-MIDI port "Felucca"
const PORT = /DCO-?2|FM-?1|Felucca/i;

function attach(input, output) {
  if (midi.input && midi.input !== input) midi.input.onmidimessage = null;
  midi.input = input;
  midi.output = output;
  if (input) input.onmidimessage = onMessage;
}

// the port DCO-2 answers on: its ROM loader answers a status request, with a ROM or without; resolves with that
// answer, or null
async function findFm1() {
  const inputs = [...midi.access.inputs.values()];
  for (const output of [...midi.access.outputs.values()].filter((p) => PORT.test(p.name))) {
    const input = inputs.find((i) => i.name === output.name) ?? inputs.find((i) => PORT.test(i.name));
    if (!input) continue;
    attach(input, output);
    send(R.statusFrame());
    const st = await expect((b) => R.parseReply(b), 1500);
    if (st) return st;
  }
  attach(null, null);
  return null;
}

/* ---------------------------------------------------------------- a keyboard --- */
// a MIDI keyboard on the computer, played through the page: the FM-1 is a USB device and cannot host one, and the
// computer does not pass one USB device's MIDI to another by itself. The choice is kept ("" for none, by choice).
const KEYBOARD_PREF = "dco2.keyboard";
let keyboard = null;

const keyboards = () => (midi.access ? [...midi.access.inputs.values()] : [])
  .filter((p) => p.state === "connected" && !PORT.test(p.name));

function listKeyboards() {
  const sel = $("keyboard");
  const list = keyboards();
  const saved = localStorage.getItem(KEYBOARD_PREF);
  const want = saved ?? list[0]?.name ?? "";
  sel.replaceChildren(new Option("No keyboard", ""), ...list.map((p) => new Option(p.name, p.name)));
  sel.value = list.some((p) => p.name === want) ? want : "";
  useKeyboard(sel.value);
}

function useKeyboard(name) {
  if (keyboard && keyboard.name !== name) keyboard.onmidimessage = null;
  keyboard = keyboards().find((p) => p.name === name) ?? null;
  if (keyboard) keyboard.onmidimessage = (e) => fromKeyboard(e.data);
}

async function connect() {
  if (!navigator.requestMIDIAccess) {
    link("off", "This browser has no Web MIDI: use Chrome or Edge");
    return;
  }
  try {
    midi.access = await navigator.requestMIDIAccess({ sysex: true });
  } catch {
    link("off", "MIDI access refused");
    return;
  }
  midi.access.onstatechange = (e) => {
    if (e.port === midi.output && e.port.state === "disconnected") { attach(null, null); link("off", "FM-1 unplugged"); }
    if (e.port.type === "input" && !PORT.test(e.port.name)) listKeyboards();
  };
  listKeyboards();
  await hello();
}

async function hello() {
  link("off", "Looking for the FM-1…");
  const st = await findFm1();
  if (!st) {
    link("off", "No DCO-2 found: plug the FM-1 in over USB, with DCO-2 installed");
    return;
  }
  const known = expect(extrasIn, 1000);
  send(extrasRequest(IN_USE));
  state.extras = (await known) !== null;
  const identity = expect(identityIn, 1000);
  send(identityRequest());
  state.shiftBend = !takesRawBend(await identity);
  link("on", st.arg === 0 ? "DCO-2 connected · own tables (no Alpha Juno-2 ROM loaded)" : "DCO-2 connected · your ROM");
  sync();
}

function link(kind, text) {
  $("lamp").className = `lamp ${kind === "on" ? "on" : kind === "warn" ? "warn" : ""}`;
  $("link-text").textContent = text;
  $("connect").textContent = kind === "off" ? "Connect" : "Reconnect";
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let busy = false;                                 // a load, a backup or a bank install under way

/* ---------------------------------------------------------------- the editor --- */
function sync() {
  if (midi.output) send(sx.editRequest());
}

let pending = new Map(), flushing = false;        // parameter changes, sent once a frame
function setValue(index, v) {
  const p = PARAMS[index];
  v = Math.max(0, Math.min(p.max, Math.round(v)));
  if (state.values[index] === v) return;
  state.values[index] = v;
  if (state.comparing) setCompare(false);
  pending.set(index, v);
  if (!flushing) {
    flushing = true;
    requestAnimationFrame(() => {
      flushing = false;
      if (midi.output) for (const [i, val] of pending) send(sx.ipr(CH, i, val, state.shiftBend));
      pending = new Map();
    });
  }
  render();
}

function setName(text) {
  state.name = cleanName(text);
  if (state.comparing) setCompare(false);
  if (midi.output) send(sx.apr(CH, state.values, state.name, state.shiftBend));
  render();
}

// a control touched: its parameter on the display, the dial on its value
function select(index) {
  state.sel = index;
  if (state.dial !== "select") state.dial = "value";
  render();
}

/* ---------------------------------------------------------------- the panel's controls --- */
// each built over the drawing where it has it (layout.mjs), in the drawing's pixels (the layer's coordinates)
const controls = [];                              // each: {el, index, update}
const ratio = (i) => state.values[i] / PARAMS[i].max;

function place(el, [x0, y0, x1, y1]) {
  Object.assign(el.style, { left: `${x0}px`, top: `${y0}px`, width: `${x1 - x0}px`, height: `${y1 - y0}px` });
  return el;
}

function make(tag, cls, box, attrs = {}) {
  const el = document.createElement(tag);
  el.className = cls;
  if (box) place(el, box);
  for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, v);
  $("tab-editor").append(el);
  return el;
}

function sprite(name, box) {
  const img = new Image();
  img.src = `parts/${name}.png`;
  img.alt = "";
  img.draggable = false;
  if (box) { img.style.position = "absolute"; place(img, box); }
  return img;
}

function mark(box) {
  return place(Object.assign(document.createElement("i"), { className: "mark" }), box);
}

// a pointer's place in the drawing's pixels, from the element's box there
function local(e, el) {
  const r = el.getBoundingClientRect();
  return [parseFloat(el.style.left) + ((e.clientX - r.left) / r.width) * parseFloat(el.style.width),
    parseFloat(el.style.top) + ((e.clientY - r.top) / r.height) * parseFloat(el.style.height)];
}

// a drag: at(e) on press and on every move while held
function drag(el, at, start = () => {}) {
  el.addEventListener("pointerdown", (e) => {
    el.setPointerCapture(e.pointerId);
    start(e);
    at(e);
    const up = () => { el.removeEventListener("pointermove", at); el.removeEventListener("pointerup", up); };
    el.addEventListener("pointermove", at);
    el.addEventListener("pointerup", up);
  });
}

function wheel(el, step) {
  el.addEventListener("wheel", (e) => { e.preventDefault(); step(e.deltaY < 0 ? 1 : -1, e); }, { passive: false });
}

function slider(box, i, cls) {
  const p = PARAMS[i];
  const el = make("div", `slider ${cls}`, box, { role: "slider", tabindex: "0", "aria-valuemin": "0",
    "aria-valuemax": String(p.max), "aria-label": `${p.group} ${p.name}` });
  el.addEventListener("focus", () => select(i));
  wheel(el, (d) => { select(i); setValue(i, state.values[i] + d); });
  return el;
}

function sliderInfo(el, i) {
  const p = PARAMS[i], v = state.values[i];
  el.setAttribute("aria-valuenow", v);
  el.setAttribute("aria-valuetext", valueText(p, v));
  el.title = `${p.dial} ${p.group} ${p.name}: ${valueText(p, v)}`;
}

// a fader: the cap goes where the slot is pressed, and follows
function fader(i, x, tier) {
  const [top, bottom] = L.TIERS[tier], { w, h, line } = L.CAP, box = [x - 40, top - 40, x + 40, bottom + 40];
  const el = slider(box, i, "fader");
  const part = place(document.createElement("div"), [x - box[0] - w / 2, 0, x - box[0] + w / 2, h]);
  part.className = "part";
  part.append(sprite("cap", [0, 0, w, h]), mark([6, line - 1.5, w - 6, line + 1.5]));
  el.append(part);
  drag(el, (e) => setValue(i, ((bottom - local(e, el)[1]) / (bottom - top)) * PARAMS[i].max), () => select(i));
  return { el, index: i, update: () => {
    part.style.top = `${bottom - ratio(i) * (bottom - top) - line - box[1]}px`;
    sliderInfo(el, i);
  } };
}

// a knob, 0 to its top over 270 degrees, dragged up and down: 160 px over the range, at least 1.2 a step
function knob(i, cx, cy) {
  const s = L.KNOB_CAP, el = slider([cx - 50, cy - 50, cx + 50, cy + 50], i, "knob");
  el.append(sprite("knob-cap", [50 - s / 2, 50 - s / 2, 50 + s / 2, 50 + s / 2]), mark([48.5, 50 - s / 2 + 2, 51.5, 50]));
  let y0 = 0, v0 = 0;
  drag(el, (e) => {
    const step = Math.max(1.2, 160 / (PARAMS[i].max + 1));
    setValue(i, v0 + (y0 - local(e, el)[1]) / step);
  }, (e) => { select(i); y0 = local(e, el)[1]; v0 = state.values[i]; });
  return { el, index: i, update: () => { el.style.setProperty("--turn", `${-135 + 270 * ratio(i)}deg`); sliderInfo(el, i); } };
}

// a lever switch over the parameter's values, or over one bit of it (bit: the VCA's ENV MODE, DYN); its slot
// steps it, its positions' names choose one
function lever({ p: i, bit, x, ys, names }) {
  const n = ys.length, { w, h } = L.LEVER;
  const get = () => (bit === undefined ? state.values[i] : (state.values[i] >> bit) & 1);
  const set = (pos) => setValue(i, bit === undefined ? pos : (state.values[i] & ~(1 << bit)) | (pos << bit));
  const box = [x - 22, ys[0] - 32, x + 22, ys[n - 1] + 32];
  const el = slider(box, i, "lever");
  el.setAttribute("aria-valuemax", String(n - 1));
  const part = place(document.createElement("div"), [x - box[0] - w / 2, 0, x - box[0] + w / 2, h]);
  part.className = "part";
  part.append(sprite("lever", [0, 0, w, h]), mark([5, h / 2 - 1.5, w - 5, h / 2 + 1.5]));
  el.append(part);
  el.addEventListener("click", () => { select(i); set((get() + 1) % n); });
  el.onwheel = null;
  wheel(el, (d) => { select(i); set(Math.max(0, Math.min(n - 1, get() - d))); });
  ys.forEach((y, k) => {
    const b = make("button", "hit", [names[0], y - 19, names[0] + names[1], y + 19], { "aria-label": `${PARAMS[i].group} ${PARAMS[i].name}: position ${k + 1}` });
    b.addEventListener("click", () => { select(i); set(k); });
  });
  return { el, index: i, update: () => { part.style.top = `${ys[get()] - h / 2 - box[1]}px`; sliderInfo(el, i); } };
}

// a key that turns a parameter (or one bit of it) on and off: the drawing's red key while on
function toggle(i, box, name, bit) {
  const m = bit === undefined ? 1 : 1 << bit;
  const b = make("button", "hit red", box, { "aria-label": name });
  b.append(sprite("key-red", [-3, -3, box[2] - box[0] + 4, box[3] - box[1] + 4]));
  b.addEventListener("click", () => { select(i); setValue(i, state.values[i] ^ m); });
  return { el: b, index: i, update: () => b.setAttribute("aria-pressed", String((state.values[i] & m) !== 0)) };
}

const led = (x, y) => make("img", "led", [x - L.LED / 2, y - L.LED / 2, x + L.LED / 2, y + L.LED / 2], { src: "parts/led-on.png", alt: "" });

// RANGE: four LEDs, one lit, each row a key
function range() {
  const { x, ys, hit } = L.RANGE, leds = ys.map((y) => led(x, y));
  const rows = ys.map((y, v) => {
    const b = make("button", "hit row", [hit[0], y - 22, hit[1], y + 22], { "aria-label": `Range ${valueText(PARAMS[0], v)}` });
    b.addEventListener("click", () => { select(0); setValue(0, v); });
    wheel(b, (d) => { select(0); setValue(0, state.values[0] - d); });
    return b;
  });
  return { el: rows[0], index: 0, update: () => {
    const v = state.values[0];
    leds.forEach((l, k) => l.classList.toggle("on", k === v));
    rows.forEach((b, k) => { b.setAttribute("aria-pressed", String(k === v)); b.classList.toggle("sel", k === v && state.sel === 0); });
  } };
}

// WAVEFORM: a row for each of the DCO's waves, its lamp lit while it sounds, its number the wave's variant; a click
// the next, a right-click the last
function waves() {
  const { x, rows, hit, num } = L.WAVES;
  return rows.map(([i, y]) => {
    const l = led(x, y), n = PARAMS[i].max + 1;
    const b = make("button", "hit row", [hit[0], y - 22, hit[1], y + 22], { title: `${PARAMS[i].dial} ${PARAMS[i].name}: click for the next, right-click for the last` });
    const badge = place(Object.assign(document.createElement("span"), { className: "num" }), [num - hit[0], 11, num - hit[0] + 26, 33]);
    badge.style.position = "absolute";
    b.append(badge);
    b.addEventListener("click", () => { select(i); setValue(i, (state.values[i] + 1) % n); });
    b.addEventListener("contextmenu", (e) => { e.preventDefault(); select(i); setValue(i, (state.values[i] + n - 1) % n); });
    wheel(b, (d) => { select(i); setValue(i, state.values[i] + d); });
    return { el: b, index: i, update: () => {
      const v = state.values;
      l.classList.toggle("on", i === 8 ? v[9] > 0 : v[i] > 0);
      badge.textContent = v[i];
      b.setAttribute("aria-label", `${PARAMS[i].name} ${v[i]}`);
    } };
  });
}

// the envelope: its curve over the drawing's grid, a column for each time and level (T1 L1 T2 L2 T3 L3 T4) to drag
// up and down, their names to click
function envelope() {
  const E = L.ENVELOPE, [x0, y0, x1, y1] = E.box;
  const cv = make("canvas", "", E.box, { id: "env", width: String((x1 - x0) * 2), height: String((y1 - y0) * 2), tabindex: "0",
    "aria-label": "The envelope: drag a column up or down" });
  const column = (e) => {
    const x = local(e, cv)[0];
    return E.params[E.xs.reduce((best, cx, k) => (Math.abs(cx - x) < Math.abs(E.xs[best] - x) ? k : best), 0)];
  };
  let i = E.params[0], py = 0, v0 = 0;
  drag(cv, (e) => {
    const step = Math.max(1.2, 160 / 128);
    setValue(i, v0 + (py - local(e, cv)[1]) / step);
  }, (e) => { i = column(e); select(i); py = local(e, cv)[1]; v0 = state.values[i]; });
  wheel(cv, (d, e) => { const k = column(e); select(k); setValue(k, state.values[k] + d); });
  const names = E.xs.map((x, k) => {
    const b = make("button", "hit envname", [x - 19, E.names - 16, x + 19, E.names + 16], { "aria-label": `Envelope ${PARAMS[E.params[k]].name}` });
    b.addEventListener("click", () => select(E.params[k]));
    return b;
  });
  return { el: cv, index: -1, update: () => {
    names.forEach((b, k) => b.classList.toggle("sel", E.params[k] === state.sel));
    drawEnv(cv);
  } };
}

/* the curve: T1 to L1, T2 to L2, T3 to L3 (held while the key is), T4 to zero; times on the tables' log scale */
function drawEnv(cv) {
  const E = L.ENVELOPE, g = cv.getContext("2d"), v = state.values, s = 2;
  const X = (x) => (x - E.box[0]) * s, Y = (y) => (y - E.box[1]) * s;
  g.clearRect(0, 0, cv.width, cv.height);
  const k = E.params.indexOf(state.sel);
  if (k >= 0) {
    g.strokeStyle = "#ff3a2c";
    g.lineWidth = 2 * s;
    g.beginPath();
    g.moveTo(X(E.xs[k]), Y(E.box[1] + 10));
    g.lineTo(X(E.xs[k]), Y(E.box[3] - 10));
    g.stroke();
  }
  const span = (E.end - E.xs[0]) * 0.22, t = (x) => 4 + (x / 127) ** 1.7 * span;
  const lvl = (x) => E.bottom - (x / 127) * (E.bottom - E.top);
  const pts = [[E.xs[0], E.bottom]];
  let x = E.xs[0] + t(v[28]);
  pts.push([x, lvl(v[29])]);
  x += t(v[30]);
  pts.push([x, lvl(v[31])]);
  x += t(v[32]);
  pts.push([x, lvl(v[33])]);
  x = Math.max(x + 20, E.end - t(v[34]));
  pts.push([x, lvl(v[33])], [Math.min(E.end, x + t(v[34])), E.bottom]);
  g.strokeStyle = "#e4e4e6";
  g.lineWidth = 3 * s;
  g.lineJoin = "round";
  g.beginPath();
  pts.forEach(([px, py], n) => (n ? g.lineTo(X(px), Y(py)) : g.moveTo(X(px), Y(py))));
  g.stroke();
  g.fillStyle = "#e4e4e6";
  for (const [px, py] of pts) { g.beginPath(); g.arc(X(px), Y(py), 6 * s, 0, 2 * Math.PI); g.fill(); }
}

// a key over the drawing's
function key(box, cls, label, onClick) {
  const b = make("button", `hit ${cls}`, box, { "aria-label": label });
  b.addEventListener("click", onClick);
  return b;
}

function buildPanel() {
  for (const [i, x, tier] of L.FADERS) controls.push(fader(i, x, tier));
  for (const [i, x, y] of L.KNOBS) controls.push(knob(i, x, y));
  for (const l of L.LEVERS) controls.push(lever(l));
  controls.push(toggle(22, L.KEYS.gate, "Gate", 0), toggle(24, L.KEYS.chorus, "Chorus on or off"));
  controls.push(range(), ...waves(), envelope());
  place($("lcd"), L.LCD);
}

/* ---------------------------------------------------------------- the dial and the display --- */
// the dial turns the value (VALUE), the parameter (PARAMETER SELECT), the name's character at the cursor (VALUE again:
// NAME; the computer's keys type it too), or the four times together (TONE MODIFY's ENV TIME)
function turn(d) {
  if (state.dial === "select") state.sel = Math.max(0, Math.min(NPARAM - 1, state.sel + d));
  else if (state.dial === "name") {
    const c = [...state.name], k = CHARS.indexOf(c[state.cursor]);
    c[state.cursor] = CHARS[(Math.max(0, k) + d + CHARS.length) % CHARS.length];
    setName(c.join(""));
  } else if (state.dial === "time") {
    state.timeOffset += d;
    for (const i of [28, 30, 32, 34]) setValue(i, state.values[i] + d);
  } else setValue(state.sel, state.values[state.sel] + d);
  render();
}

function dialMode(mode) {
  state.dial = mode;
  state.cursor = 0;
  state.timeOffset = 0;
  render();
}

function typeName(e) {
  const c = [...state.name];
  if (e.key === "Enter" || e.key === "Escape") dialMode("value");
  else if (e.key === "ArrowLeft") state.cursor = Math.max(0, state.cursor - 1);
  else if (e.key === "ArrowRight") state.cursor = Math.min(NAME_LEN - 1, state.cursor + 1);
  else if (e.key === "Backspace") { state.cursor = Math.max(0, state.cursor - 1); c[state.cursor] = " "; setName(c.join("")); }
  else if (e.key.length === 1 && CHARS.includes(e.key)) {
    c[state.cursor] = e.key;
    state.cursor = Math.min(NAME_LEN - 1, state.cursor + 1);
    setName(c.join(""));
  } else return false;
  render();
  return true;
}

// the dial: 30 steps a turn; it turns too when a value moves on the FM-1 (spinDial)
const DIAL_STEP = 12;
let dialAngle = 0;
function spinDial(deg) {
  dialAngle += deg;
  $("dial").style.setProperty("--turn", `${dialAngle}deg`);
}

function buildDial() {
  const dial = make("div", "dial", L.DIAL.box, { id: "dial", role: "slider", tabindex: "0", "aria-label": "Dial: turns the value, the parameter or the name" });
  dial.append(sprite("dial"));
  let last = null, rest = 0;
  const at = (e) => {
    const r = dial.getBoundingClientRect();
    return (Math.atan2(e.clientY - (r.top + r.height / 2), e.clientX - (r.left + r.width / 2)) * 180) / Math.PI;
  };
  const spin = (deg) => {
    spinDial(deg);
    rest += deg;
    const steps = Math.trunc(rest / DIAL_STEP);
    if (steps) { rest -= steps * DIAL_STEP; turn(steps); }
  };
  dial.addEventListener("pointerdown", (e) => {
    dial.setPointerCapture(e.pointerId);
    last = at(e);
    dial.style.cursor = "grabbing";
  });
  dial.addEventListener("pointermove", (e) => {
    if (last === null) return;
    const a = at(e);
    spin(((a - last + 540) % 360) - 180);
    last = a;
  });
  dial.addEventListener("pointerup", () => { last = null; dial.style.cursor = ""; });
  wheel(dial, (d) => spin(d * DIAL_STEP));
}

/* the LCD: the tone on the large line, the parameter and its value on the small one, amber, dot-matrix */
function lcdLines() {
  const tone = `${BANKS[state.bank]}-${programNumber(state.prog)} ${state.name}`.padEnd(16).slice(0, 16);
  const item = (name, value) => {
    const room = 16 - value.length - 1;
    return `${name.slice(0, Math.max(0, room)).padEnd(Math.max(0, room))} ${value}`.padStart(16).slice(-16);
  };
  if (state.dial === "name") return [tone, item("NAME", `${state.cursor + 1}/${NAME_LEN}`), "NAME", "CHARACTER"];
  if (state.dial === "time") {
    return [tone, item("ENV TIME", `${state.timeOffset > 0 ? "+" : ""}${state.timeOffset}`), "TONE MODIFY", "OFFSET"];
  }
  const p = PARAMS[state.sel], v = valueText(p, state.values[state.sel]), full = `${p.dial} ${p.lcd}`;
  return [tone, item(full.length + 1 + v.length <= 16 ? full : p.lcd, v),
    state.dial === "select" ? "PARAMETER SELECT" : "PARAMETER NAME", "VALUE"];
}

function drawLcd() {
  const cv = $("lcd"), g = cv.getContext("2d"), W = cv.width, H = cv.height;
  const [big, small, left, right] = lcdLines();
  const back = g.createLinearGradient(0, 0, 0, H);
  back.addColorStop(0, "#f9da94");
  back.addColorStop(1, "#e8b45c");
  g.fillStyle = back;
  g.fillRect(0, 0, W, H);
  const line = (text, dot, y, cursor = -1) => {
    const cw = 6 * dot, x0 = Math.round((W - 16 * cw + dot) / 2);
    [...text].forEach((c, col) => {
      const glyph = LCD_FONT[(c.charCodeAt(0) - 32) & 127] ?? LCD_FONT[0];
      for (let r = 0; r < 8; r++) {
        for (let k = 0; k < 5; k++) {
          const on = r < 7 ? (glyph[r] >> k) & 1 : col === cursor;
          g.fillStyle = on ? "#3a280c" : "#efc679";
          g.fillRect(x0 + col * cw + k * dot, y + r * dot, dot - 1, dot - 1);
        }
      }
    });
    return x0;
  };
  line(big, 8, 12, state.dial === "name" ? 5 + state.cursor : -1);   // ("A-11 ": the name from column 5)
  const x0 = line(small, 6, 132);
  g.fillStyle = "#4a3410";
  g.font = "500 28px 'Helvetica Neue', Helvetica, Arial, sans-serif";
  g.textBaseline = "alphabetic";
  g.textAlign = "left";
  g.fillText(left, x0, 118);
  g.textAlign = "right";
  g.fillText(right, W - x0, 118);
}

/* ---------------------------------------------------------------- render --- */
const keys = {};                                  // the keys render() lights: {groups, bank, number, modify}

function render() {
  drawLcd();
  for (const c of controls) {
    c.el.classList.toggle("sel", c.index === state.sel && state.dial !== "name" && state.dial !== "time");
    c.update();
  }
  $("mode-select").setAttribute("aria-pressed", String(state.dial === "select"));
  $("mode-value").setAttribute("aria-pressed", String(state.dial === "value" || state.dial === "name"));
  for (const b of keys.modify) {
    const m = b.dataset.modify;
    b.setAttribute("aria-pressed", String(m === "time" ? state.dial === "time" : state.dial === "value" && +m === state.sel));
  }
  keys.groups.forEach(([b, lamp], i) => { b.setAttribute("aria-pressed", String(i === state.bank)); lamp.classList.toggle("on", i === state.bank); });
  keys.bank.forEach((b, d) => b.setAttribute("aria-pressed", String(d === Math.floor(state.prog / 8))));
  keys.number.forEach((b, d) => b.setAttribute("aria-pressed", String(d === state.prog % 8)));
  renderPlay();
}

/* ---------------------------------------------------------------- programs --- */
// GROUP: the banks A..H; BANK and NUMBER: the tone's two digits, 11..88; COMPARE; WRITE; and the dial's keys,
// PARAMETER SELECT and VALUE / NAME, and TONE MODIFY's
function buildPrograms() {
  const K = L.KEYS, [lx0, ly0, lx1, ly1] = K.groupLed;
  keys.groups = K.groups.map((box, i) => [key(box, "group", `Group ${BANKS[i]}`, () => choose(i, state.prog)),
    make("i", "lamp-win", [box[0] + lx0, box[1] + ly0, box[0] + lx1, box[1] + ly1])]);
  keys.bank = K.bank.map((box, d) => key(box, "light", `Bank ${d + 1}`, () => choose(state.bank, d * 8 + (state.prog % 8))));
  keys.number = K.number.map((box, d) => key(box, "light", `Number ${d + 1}`, () => choose(state.bank, Math.floor(state.prog / 8) * 8 + d)));
  key(K.compare, "light", "Compare", () => state.stored && setCompare(!state.comparing)).id = "compare";
  key(K.write, "light write", "Write", writeTone).id = "write";
  key(K.select, "dark", "Parameter select: the dial chooses the parameter", () => dialMode(state.dial === "select" ? "value" : "select")).id = "mode-select";
  key(K.value, "dark", "Value, then name: the dial sets the value; again, the name", () => dialMode(state.dial === "value" ? "name" : "value")).id = "mode-value";
  const modify = [["26", "Mod rate: the dial sets the LFO's rate"], ["1", "Mod depth: the dial sets the DCO's LFO depth"],
    ["14", "Brilliance: the dial sets the cutoff"], ["time", "Env time: the dial moves the four times together"]];
  keys.modify = K.modify.map((box, k) => {
    const [m, label] = modify[k];
    const b = key(box, "dark", label, () => (m === "time" ? dialMode("time") : (dialMode("value"), select(+m))));
    b.dataset.modify = m;
    return b;
  });
}

/* ---------------------------------------------------------------- playing: the left of the panel --- */
// VOLUME and PORTAMENTO go to the FM-1 (CC 7, CC 65), and VOLUME follows the FM-1's (its MASTER knob, told as CC 7).
// OCT TRANSPOSE and KEY TRANSPOSE are the FM-1's (own frame 08), for its keys and for the keyboard played through the
// page, as the JU-2's: KEY TRANSPOSE, then a key (the FM-1's or the keyboard's), plays from that key as from middle C;
// again, back to C. CHORD MEMORY acts on the keyboard: with a chord held it keeps it, and then one key plays it
const play = { volume: 127, porta: false, oct: 0, ktr: 0, ktrWait: false, chord: null, chordOn: false };
const down = new Map();                           // a key held on the keyboard: the notes it sent

function fromKeyboard(d) {
  if (!midi.output || !isVoiceMessage(d)) return;
  const st = d[0] & 0xf0, ch = d[0] & 15;
  if (st !== 0x90 && st !== 0x80) { midi.output.send(d); return; }
  const key = d[1], on = st === 0x90 && d[2] > 0;
  if (on && play.ktrWait) {
    setKeys(play.oct, Math.max(-12, Math.min(12, key - 60)));
    return;
  }
  if (on) {
    const base = key + 12 * play.oct + play.ktr;
    const notes = (play.chordOn && play.chord ? play.chord : [0]).map((k) => base + k).filter((n) => n >= 0 && n < 128);
    down.set(key, notes);
    for (const n of notes) midi.output.send([0x90 | ch, n, d[2]]);
  } else {
    for (const n of down.get(key) ?? []) midi.output.send([0x80 | ch, n, 0]);
    down.delete(key);
  }
}

function chordMemory() {
  const held = [...down.keys()].sort((a, b) => a - b);
  if (held.length > 1) {
    play.chord = held.map((k) => k - held[0]);
    play.chordOn = true;
  } else if (play.chord) play.chordOn = !play.chordOn;
  else link(midi.output ? "on" : "off", "CHORD MEMORY: hold a chord on the keyboard, then press it");
  renderPlay();
}

// the octave and the transposition (null: the next key sets it), here and on the FM-1
function setKeys(octave, transpose) {
  play.oct = octave;
  play.ktrWait = transpose === null;
  if (transpose !== null) play.ktr = transpose;
  if (midi.output) send(sx.keys(octave, transpose));
  renderPlay();
}

function keyTranspose() {
  setKeys(play.oct, play.ktrWait ? play.ktr : play.ktr ? 0 : null);
}

function setVolume(v) {
  play.volume = Math.max(0, Math.min(127, Math.round(v)));
  if (midi.output) send([0xb0 | CH, 7, play.volume]);
  renderPlay();
}

const octLeds = [];
let volumeCap = null;

function buildPlay() {
  const K = L.KEYS;
  K.oct.forEach((box, k) => key(box, "dark", ["Octave down", "Octave normal", "Octave up"][k], () => setKeys(k - 1, play.ktrWait ? null : play.ktr)));
  for (const [x, y] of K.octLeds) octLeds.push(led(x, y));
  key(K.porta, "dark", "Portamento", () => {
    play.porta = !play.porta;
    if (midi.output) send([0xb0 | CH, 65, play.porta ? 127 : 0]);
    renderPlay();
  }).id = "porta";
  key(K.chord, "dark", "Chord memory", chordMemory).id = "chord";
  key(K.ktr, "dark", "Key transpose", keyTranspose).id = "ktr";
  const V = L.VOLUME, { w, h, line } = V.cap;
  const track = make("div", "slider", V.slot, { id: "volume", role: "slider", tabindex: "0", "aria-label": "Volume",
    "aria-valuemin": "0", "aria-valuemax": "127" });
  volumeCap = sprite("volume-cap", [V.x - w / 2 - V.slot[0], 0, V.x + w / 2 - V.slot[0], h]);
  track.append(volumeCap);
  drag(track, (e) => setVolume(((V.bottom - local(e, track)[1]) / (V.bottom - V.top)) * 127));
  wheel(track, (d) => setVolume(play.volume + d * 4));
  track.addEventListener("keydown", (e) => {
    if (e.key === "ArrowUp" || e.key === "ArrowDown") { e.preventDefault(); e.stopPropagation(); setVolume(play.volume + (e.key === "ArrowUp" ? 4 : -4)); }
  });
}

function renderPlay() {
  octLeds.forEach((l, k) => l.classList.toggle("on", k - 1 === Math.sign(play.oct)));
  $("porta").setAttribute("aria-pressed", String(play.porta));
  $("chord").setAttribute("aria-pressed", String(play.chordOn));
  $("chord").title = play.chord ? `Chord: ${play.chord.join(" ")}` : "Hold a chord on the keyboard, then press";
  $("ktr").setAttribute("aria-pressed", String(play.ktrWait || play.ktr !== 0));
  $("ktr").title = play.ktrWait ? "Press the key to play from" : `Key transpose: ${play.ktr > 0 ? "+" : ""}${play.ktr}`;
  const V = L.VOLUME;
  volumeCap.style.top = `${V.bottom - (play.volume / 127) * (V.bottom - V.top) - V.cap.line - V.slot[1]}px`;
  $("volume").setAttribute("aria-valuenow", play.volume);
}

async function choose(bank, prog) {
  state.bank = bank;
  state.prog = prog;
  state.stored = null;
  setCompare(false);
  render();
  if (!midi.output) return;
  for (const m of selectProgram(CH, bank, prog)) send(m);
  await sleep(120);
  sync();
}

function showCompare(on) {
  state.comparing = on;
  $("compare").setAttribute("aria-pressed", String(on));
}

function setCompare(on) {
  showCompare(on);
  if (!midi.output || !state.stored) return;
  const t = on ? state.stored : { values: state.values, name: state.name };
  send(sx.apr(CH, t.values, t.name, state.shiftBend));
}

// the edit buffer into a program of the bank playing: with the extras in use (none given), with none (null) or with these;
// soundAlone: by the request of before, all that 1.0.0 knows. Resolves with whether it was written
async function store(prog, extras, soundAlone = !state.extras) {
  const answer = expect(soundAlone ? writeReplyIn : writtenIn);
  send(soundAlone ? sx.write(prog) : writeFrame(prog, extras));
  const got = await answer;
  return soundAlone ? got === 0 : got?.ok === true;
}

async function writeTone() {
  if (!midi.output) return;
  setCompare(false);
  const ok = await store(state.prog);
  $("write").setAttribute("aria-pressed", "true");
  setTimeout(() => $("write").setAttribute("aria-pressed", "false"), 600);
  if (ok) state.stored = { values: state.values.slice(), name: state.name };
  link(ok ? "on" : "warn", ok ? `Written to ${BANKS[state.bank]}-${programNumber(state.prog)}${state.extras ? ": the tone and the extras" : ""}` : "Write failed");
}

/* ---------------------------------------------------------------- the ROM --- */
let romFile = null;                               // {name, bytes, id}

async function addRomFiles(files) {
  const f = files[0];
  if (!f) return;
  const bytes = new Uint8Array(await f.arrayBuffer());
  romFile = { name: f.name, bytes, id: R.identify(bytes) };
  showRom();
}

function showRom() {
  const body = $("rom-table").tBodies[0];
  body.innerHTML = "";
  if (romFile) {
    const tr = body.insertRow();
    tr.insertCell().textContent = romFile.name;
    const what = tr.insertCell();
    what.className = romFile.id.kind === "os" ? "ok" : "bad";
    what.textContent = romFile.id.name;
  }
  const ok = romFile?.id.kind === "os";
  $("rom-load").disabled = !ok || busy;
  status("rom-status", ok ? "Ready to load" : "");
}

async function ensureLink(statusId) {
  if (midi.output) return true;
  status(statusId, "Connecting to the FM-1…");
  if (midi.access) await hello(); else await connect();
  if (!midi.output) { status(statusId, `Not connected: ${$("link-text").textContent}`, "bad"); return false; }
  status(statusId, "");
  return true;
}

async function loadRom() {
  if (romFile?.id.kind !== "os" || !(await ensureLink("rom-status"))) return;
  busy = true;
  $("rom-load").disabled = true;
  try {
    const p = R.payload(romFile.bytes);
    const ask = async (frame, ms = 4000) => { send(frame); return expect((b) => R.parseReply(b), ms); };
    let r = await ask(R.beginFrame());
    if (!r || r.code !== 0) throw new Error(r ? r.text : "no answer: is DCO-2 running?");
    let off = 0;
    while (off < p.length) {
      r = await ask(R.dataFrame(p, off));
      if (!r) throw new Error("no answer: check the cable");
      if (r.code === 0 || r.code === 2) off = r.arg;             // in order, or where the FM-1 wants to go on
      else throw new Error(r.text);
      $("rom-bar").style.width = `${(100 * off) / p.length}%`;
      status("rom-status", `Loading… ${Math.round((100 * off) / p.length)} %`);
    }
    r = await ask(R.endFrame(p), 8000);
    if (!r || r.code !== 0) throw new Error(r ? r.text : "no answer at the end");
    status("rom-status", "Loaded: the FM-1 plays your ROM", "ok");
    link("on", "DCO-2 connected · your ROM");
    setTimeout(sync, 500);
  } catch (e) {
    status("rom-status", `Not loaded: ${e.message}`, "bad");
  } finally {
    busy = false;
    $("rom-load").disabled = romFile?.id.kind !== "os";
  }
}

async function removeRom() {
  if (!confirm("Remove the Alpha Juno-2 ROM from the FM-1? It goes back to its own tables; your tones stay.")) return;
  if (!(await ensureLink("rom-remove-status"))) return;
  busy = true;
  $("rom-remove").disabled = true;
  try {
    send(R.removeFrame());
    const r = await expect((b) => R.parseReply(b), 4000);
    if (!r || r.code !== 0) throw new Error(r ? r.text : "no answer: is DCO-2 running?");
    status("rom-remove-status", "Removed: the FM-1 plays its own tables", "ok");
    link("on", "DCO-2 connected · own tables (no Alpha Juno-2 ROM loaded)");
    setTimeout(sync, 500);
  } catch (e) {
    status("rom-remove-status", `Not removed: ${e.message}`, "bad");
  } finally {
    busy = false;
    $("rom-remove").disabled = false;
  }
}

function status(id, text, kind = "") {
  $(id).textContent = text;
  $(id).className = `status ${kind}`;
}

/* ---------------------------------------------------------------- tones in and out --- */
let picked = { synth: null, presets: [] };       // the file to send (calpreset.mjs): {values, name, extras} each

async function readTones(f) {
  picked = { synth: null, presets: [] };
  status("syx-status", "");
  if (f) {
    try {
      const file = C.read(new Uint8Array(await f.arrayBuffer()));
      if (file.synth !== null && file.synth !== C.SYNTH) throw new Error(`a file for the ${file.synth}, not for DCO-2`);
      if (file.newer) throw new Error("made by a newer version of this page: reload it");
      if (!file.presets.length) throw new Error("no Alpha Juno or MKS-50 tones in this file (APR or bulk dump)");
      picked = file;
    } catch (e) {
      status("syx-status", e.message, "bad");
    }
  }
  const n = picked.presets.length, extras = picked.presets.filter((p) => p.extras).length;
  $("syx-name").textContent = f ? `${f.name}: ${n} tone${n === 1 ? "" : "s"}${extras ? `, ${n === 1 ? "" : `${extras} `}with extras` : ""}` : "Pick a .calpreset or a .syx";
  $("syx-send").disabled = n === 0;
}

// tones into bank `bank` from its 11 on, each as an APR then a write; throws on the first that fails. soundAlone: a .syx,
// which says nothing of the extras
async function writeTones(bank, tones, statusId, soundAlone) {
  for (const [i, t] of tones.entries()) {
    for (const m of selectProgram(CH, bank, i)) send(m);
    await sleep(60);
    send(sx.apr(CH, t.values, t.name, state.shiftBend));
    if (!(await store(i, t.extras ?? null, soundAlone || !state.extras))) throw new Error(`${BANKS[bank]}-${programNumber(i)} not written`);
    status(statusId, `Writing ${BANKS[bank]}-${programNumber(i)}…`);
  }
}

const extrasLeft = () => (!state.extras && picked.presets.some((p) => p.extras) ? "; the extras need DCO-2 1.1.0 or later on the FM-1" : "");

async function sendTones() {
  if (!midi.output) { status("syx-status", "Connect the FM-1 first", "bad"); return; }
  if (picked.presets.length === 1) {
    const [one] = picked.presets;
    send(sx.apr(CH, one.values, one.name, state.shiftBend));
    if (one.extras && state.extras) send(useExtras(one.extras));
    status("syx-status", `Sent to the edit buffer${extrasLeft()}`, "ok");
    sync();
    return;
  }
  const bank = +$("syx-bank").value, tones = picked.presets.slice(0, 64);
  busy = true;
  try {
    await writeTones(bank, tones, "syx-status", picked.synth === null);
    status("syx-status", `${tones.length} tones written to bank ${BANKS[bank]}${extrasLeft()}`, "ok");
  } catch (e) {
    status("syx-status", e.message, "bad");
  } finally {
    busy = false;
    choose(bank, 0);
  }
}

// what the FM-1 answers `request` with, asked twice before giving up
async function ask(request, match) {
  for (let tries = 0; tries < 2; tries++) {
    const answer = expect(match, 1500);
    send(request);
    const got = await answer;
    if (got !== null) return got;
  }
  throw new Error("no answer from the FM-1");
}

// the edit buffer as a preset, with the extras in use or a program's
async function presetNow(withExtras, prog = IN_USE) {
  const tone = await ask(sx.editRequest(), aprIn);
  return { ...tone, extras: withExtras ? (await ask(extrasRequest(prog), (b) => (extrasIn(b)?.prog === prog ? extrasIn(b) : null))).extras : null };
}

function download(bytes, name) {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([Uint8Array.from(bytes)], { type: "application/octet-stream" }));
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}

// the tone playing, as it is now, or a bank, tone by tone; kind: the file's extension
async function saveFile(kind) {
  if (!midi.output) { status("bak-status", "Connect the FM-1 first", "bad"); return; }
  const withExtras = kind === "calpreset", what = $("bak-what").value;
  if (withExtras && !state.extras) { status("bak-status", "The extras need DCO-2 1.1.0 or later on the FM-1: save the tone alone", "bad"); return; }
  const tones = [], bank = +what;
  busy = true;
  try {
    if (what === "now") {
      tones.push(await presetNow(withExtras));
    } else {
      for (let i = 0; i < 64; i++) {
        for (const m of selectProgram(CH, bank, i)) send(m);
        await sleep(80);
        tones.push(await presetNow(withExtras, i));
        status("bak-status", `Reading ${BANKS[bank]}-${programNumber(i)}…`);
      }
    }
    const label = what === "now" ? `${BANKS[state.bank]}${programNumber(state.prog)}` : `bank-${BANKS[bank]}`;
    download(C[kind](tones), `dco-2-${label.toLowerCase()}.${kind}`);
    status("bak-status", what === "now" ? `${BANKS[state.bank]}-${programNumber(state.prog)} saved` : `Bank ${BANKS[bank]} saved`, "ok");
  } catch (e) {
    status("bak-status", e.message, "bad");
  } finally {
    busy = false;
    if (what !== "now") choose(bank, state.prog);
  }
}

/* ---------------------------------------------------------------- the own banks --- */
// DCO-2's own banks (banks/, written by tools/gen_tones.py): pick one, install it into any bank, names and all
const kit = { banks: [], chosen: null };

async function loadKit() {
  try {
    const r = await fetch("banks/index.json");
    if (!r.ok) throw new Error(`banks/index.json: ${r.status}`);
    kit.banks = await r.json();
  } catch (e) {
    status("kit-status", `The banks did not load: ${e.message}`, "bad");
    return;
  }
  $("banklist").replaceChildren(...kit.banks.map((b, i) => {
    const el = document.createElement("button");
    el.className = "bankcard";
    el.setAttribute("aria-pressed", "false");
    el.innerHTML = `<b></b><span class="title"></span><span class="theme"></span>`;
    el.querySelector("b").textContent = b.letter;
    el.querySelector(".title").textContent = b.title;
    el.querySelector(".theme").textContent = b.theme;
    el.onclick = () => chooseKit(i);
    return el;
  }));
}

async function chooseKit(i) {
  const b = kit.banks[i];
  for (const [j, el] of [...$("banklist").children].entries()) el.setAttribute("aria-pressed", String(j === i));
  $("kit-target").value = String(BANKS.indexOf(b.letter));
  $("kit-go").disabled = true;
  status("kit-status", "");
  try {
    const r = await fetch(`banks/${b.file}`);
    if (!r.ok) throw new Error(`${b.file}: ${r.status}`);
    kit.chosen = await r.json();
  } catch (e) {
    kit.chosen = null;
    status("kit-status", e.message, "bad");
    return;
  }
  $("kit-names").replaceChildren(...kit.chosen.tones.map((t, k) => {
    const li = document.createElement("li");
    li.textContent = `${programNumber(k)} ${t.name}`;
    return li;
  }));
  $("kit-go").disabled = false;
}

async function installKit() {
  if (!midi.output) { status("kit-status", "Connect the FM-1 first", "bad"); return; }
  const bank = +$("kit-target").value, { title, tones } = kit.chosen;
  busy = true;
  $("kit-go").disabled = true;
  try {
    await writeTones(bank, tones, "kit-status");
    status("kit-status", `${title} installed in bank ${BANKS[bank]}`, "ok");
  } catch (e) {
    status("kit-status", e.message, "bad");
  } finally {
    busy = false;
    $("kit-go").disabled = false;
    choose(bank, 0);
  }
}

/* ---------------------------------------------------------------- Wi-Fi, for Ableton Link --- */
let wifiAsking = Promise.resolve();
// one request at a time (an answer does not say whose it is): the answer's lines, or null if it never ended
function wifiAsk(bytes, ms = 3000) {
  const ask = () => {
    const lines = [];
    send(bytes);
    return expect((b) => {
      const a = W.answerIn(b);
      if (!a) return null;
      if (a.end) return lines;
      lines.push(a.line);
      return null;
    }, ms);
  };
  wifiAsking = wifiAsking.then(ask, ask);
  return wifiAsking;
}

async function wifiStatus() {
  const lines = await wifiAsk(W.frame(W.OP.status));
  const s = lines ? W.statusIn(lines[0] ?? "") : null;
  status("wifi-state", W.describe(s), s?.state === "connected" ? "ok" : s?.state === "failed" ? "bad" : "");
  return s;
}

async function wifiKept() {
  const lines = (await wifiAsk(W.frame(W.OP.saved))) ?? [];
  const list = $("wifi-kept");
  if (!lines.length) {
    list.replaceChildren(Object.assign(document.createElement("li"), { className: "fine", textContent: "None yet" }));
    return;
  }
  list.replaceChildren(...lines.map((ssid, i) => {
    const li = document.createElement("li");
    const name = Object.assign(document.createElement("span"), { textContent: ssid });
    const forget = Object.assign(document.createElement("button"), { className: "btn", textContent: "Forget" });
    forget.onclick = async () => {
      if (!confirm(`Forget ${ssid}? The FM-1 no longer joins it until you join it here again.`)) return;
      try {
        await wifiAsk(W.forgetFrame(i));
        await wifiKept();
      } catch (e) {
        status("wifi-status", `Not forgotten: ${e.message}`, "bad");
      }
    };
    li.append(name, forget);
    return li;
  }));
}

async function wifiRefresh() {
  if (!(await ensureLink("wifi-status"))) return;
  try {
    await wifiStatus();
    await wifiKept();
  } catch (e) {
    status("wifi-status", `Not read: ${e.message}`, "bad");
  }
}

// the Wi-Fi left as GLOBAL's ABLETON LINK had it: off again after a scan or a join the page turned it on for
async function withWifiOn(work) {
  let now = await wifiStatus();
  const wasOff = now?.state === "off";
  if (wasOff) await wifiAsk(W.frame(W.OP.on));
  try {
    for (let tries = 0; tries < 40 && (now?.state === "off" || now?.state === "starting"); tries++) {
      await sleep(250);                           // the FM-1 ignores a scan or a join until its radio has started
      now = await wifiStatus();
    }
    if (!now) throw new Error("no answer from the FM-1");
    if (now.state === "off" || now.state === "starting") throw new Error("the FM-1's Wi-Fi did not start");
    return await work(wasOff);
  } finally {
    if (wasOff) {
      await wifiAsk(W.frame(W.OP.off));
      await wifiStatus();
    }
  }
}

async function wifiScan() {
  if (!(await ensureLink("wifi-status"))) return;
  $("wifi-scan").disabled = true;
  status("wifi-status", "Looking for networks…");
  try {
    const found = await withWifiOn(async () => {
      await wifiAsk(W.frame(W.OP.scan));
      for (let tries = 0; tries < 4; tries++) {
        await sleep(2500);
        const nets = ((await wifiAsk(W.frame(W.OP.found))) ?? []).map(W.foundIn).filter(Boolean);
        if (nets.length) return nets;
      }
      return [];
    });
    const seen = new Set();
    const nets = found.filter((n) => !seen.has(n.ssid) && seen.add(n.ssid));
    $("wifi-found").replaceChildren(new Option(nets.length ? "Pick a network" : "None found", ""),
      ...nets.map((n) => new Option(`${n.ssid} · ${n.rssi} dBm${n.secured ? "" : " · open: not joined"}`, n.ssid)));
    status("wifi-status", nets.length ? `${nets.length} found` : "None found: is the router's 2.4 GHz band on?", nets.length ? "" : "bad");
  } catch (e) {
    status("wifi-status", `No scan: ${e.message}`, "bad");
  } finally {
    $("wifi-scan").disabled = false;
  }
}

async function wifiJoin() {
  const ssid = $("wifi-ssid").value;
  if (!ssid) { status("wifi-status", "Type or pick the network's name", "bad"); return; }
  if (!(await ensureLink("wifi-status"))) return;
  const password = $("wifi-pass").value;
  $("wifi-join").disabled = true;
  status("wifi-status", `Joining ${ssid}…`);
  try {
    let hint = "";
    const s = await withWifiOn(async (wasOff) => {
      if (wasOff) hint = " GLOBAL: ABLETON LINK on to play with Link.";
      await wifiAsk(W.joinFrame(ssid, password === "" ? null : password));   // none: a kept one's
      $("wifi-pass").value = "";
      for (let t = 0; t < 30; t++) {
        await sleep(1000);
        const now = await wifiStatus();
        if (now?.state === "connected" || now?.state === "failed") return now;
      }
      return null;
    });
    if (s?.state === "connected") status("wifi-status", `Joined and kept: ${ssid}.${hint}`, "ok");
    else status("wifi-status", s ? `Not joined: ${s.why || "no answer from the network"}` : "No answer in 30 s: try again", "bad");
    await wifiStatus();
    await wifiKept();
  } catch (e) {
    status("wifi-status", `Not joined: ${e.message}`, "bad");
  } finally {
    $("wifi-join").disabled = false;
  }
}

/* the drawing scaled to the window: its width, at most its own, never below a third */
function fit() {
  $("stage").style.setProperty("--zoom", String(Math.max(0.33, Math.min(1, (document.documentElement.clientWidth - 24) / 2680))));
}

/* ---------------------------------------------------------------- wiring --- */
// the tabs; the address's #rom, #tones, #banks, #link or #install opens that one
function tabs() {
  const show = (name) => {
    for (const o of document.querySelectorAll("[data-tab]")) o.setAttribute("aria-selected", String(o.dataset.tab === name));
    for (const s of document.querySelectorAll(".tab")) s.hidden = s.id !== `tab-${name}`;
    if (name === "link" && midi.output) wifiRefresh();
  };
  for (const t of document.querySelectorAll("[data-tab]")) {
    t.addEventListener("click", () => { show(t.dataset.tab); history.replaceState(null, "", `#${t.dataset.tab}`); });
  }
  const want = location.hash.slice(1);
  if (document.querySelector(`[data-tab="${CSS.escape(want)}"]`)) show(want);
}

function dropZone(el, onFiles) {
  el.addEventListener("dragover", (e) => { e.preventDefault(); el.classList.add("over"); });
  el.addEventListener("dragleave", () => el.classList.remove("over"));
  el.addEventListener("drop", (e) => { e.preventDefault(); el.classList.remove("over"); onFiles(e.dataTransfer.files); });
}

function bankOptions(sel, prefix) {
  sel.replaceChildren(...[...BANKS].map((b, i) => new Option(`${prefix}${b}`, i)));
}

function wire() {
  $("connect").onclick = () => (midi.access ? hello() : connect());
  $("keyboard").onchange = (e) => { localStorage.setItem(KEYBOARD_PREF, e.target.value); useKeyboard(e.target.value); };
  $("rom-files").onchange = (e) => addRomFiles(e.target.files);
  dropZone($("drop"), addRomFiles);
  dropZone($("syx-drop"), (files) => readTones(files[0]));
  $("rom-load").onclick = loadRom;
  $("rom-remove").onclick = removeRom;
  $("syx-file").onchange = (e) => readTones(e.target.files[0]);
  $("syx-send").onclick = sendTones;
  $("bak-all").onclick = () => saveFile("calpreset");
  $("bak-sound").onclick = () => saveFile("syx");
  $("kit-go").onclick = installKit;
  $("wifi-refresh").onclick = wifiRefresh;
  $("wifi-scan").onclick = wifiScan;
  $("wifi-join").onclick = wifiJoin;
  $("wifi-found").onchange = (e) => { if (e.target.value) $("wifi-ssid").value = e.target.value; $("wifi-pass").focus(); };
  bankOptions($("syx-bank"), "Bank ");
  bankOptions($("bak-what"), "Bank ");
  $("bak-what").prepend(new Option("The tone playing", "now", true, true));
  bankOptions($("kit-target"), "Into bank ");
  document.addEventListener("keydown", (e) => {
    if (e.target.closest("input, select") || e.metaKey || e.ctrlKey || e.altKey || !$("tab-editor").checkVisibility()) return;
    if (e.key === "ArrowUp" || e.key === "ArrowDown") { e.preventDefault(); turn(e.key === "ArrowUp" ? 1 : -1); return; }
    if (state.dial === "name" && typeName(e)) e.preventDefault();
  });
  addEventListener("resize", fit);
}

if (PARAMS.length !== NPARAM) throw new Error("params");
buildPanel();
buildDial();
buildPlay();
buildPrograms();
fit();
loadKit();
tabs();
wire();
render();
if (navigator.requestMIDIAccess && navigator.permissions) {
  navigator.permissions.query({ name: "midi", sysex: true }).then((p) => { if (p.state === "granted") connect(); }).catch(() => {});
}
