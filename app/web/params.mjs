// Copyright (c) 2026 Conte Audio Lab
// A tone's 36 parameters in the JU-2's dial order (engine/aj_params.c AJ_PARAM; tests/params.mjs checks the two
// agree), the screen's labels for them (ui/ui.c), and the MIDI that carries tones: the MKS-50's APR and IPR (the
// JU-2's MIDI implementation), its bulk dump (BLD), and DCO-2's own frames.

export const PARAMS = [
  ["RANGE", "DCO", 3, "DCO RNG", "RANGE"], ["LFO DEPTH", "DCO", 127, "DCO LFO", "LFO"],
  ["ENV DEPTH", "DCO", 127, "DCO ENV", "ENV"], ["ENV MODE", "DCO", 3, "DCO MODE", "MODE"],
  ["AFTERTOUCH", "DCO", 15, "DCO AFTR", "AFTER"], ["BEND RANGE", "DCO", 12, "BEND RNG", "BEND"],
  ["PULSE", "WAVE", 3, "PULSE", "PULSE"], ["SAWTOOTH", "WAVE", 5, "SAWTOOTH", "SAW"],
  ["SUB", "WAVE", 5, "SUB", "SUB"], ["SUB LEVEL", "WAVE", 3, "SUB LEVL", "SUB LV"],
  ["NOISE LEVEL", "WAVE", 3, "NOISE", "NOISE"], ["PW/PWM DEPTH", "WAVE", 127, "PW/PWM", "PWM"],
  ["PWM RATE", "WAVE", 127, "PWM RATE", "RATE"], ["HPF", "HPF", 3, "HPF", "HPF"],
  ["CUTOFF", "VCF", 127, "CUTOFF", "CUTOFF"], ["RESONANCE", "VCF", 127, "RESO", "RESO"],
  ["ENV DEPTH", "VCF", 127, "VCF ENV", "ENV"], ["ENV MODE", "VCF", 3, "VCF MODE", "MODE"],
  ["LFO DEPTH", "VCF", 127, "VCF LFO", "LFO"], ["KEY FOLLOW", "VCF", 15, "VCF KEY", "KEY"],
  ["AFTERTOUCH", "VCF", 15, "VCF AFTR", "AFTER"], ["LEVEL", "VCA", 127, "VCA LEVL", "LEVEL"],
  ["ENV MODE", "VCA", 3, "VCA MODE", "MODE"], ["AFTERTOUCH", "VCA", 15, "VCA AFTR", "AFTER"],
  ["CHORUS", "CHORUS", 1, "CHORUS", "CHORUS"], ["CHORUS RATE", "CHORUS", 127, "CHR RATE", "RATE"],
  ["LFO RATE", "LFO", 127, "LFO RATE", "RATE"], ["LFO DELAY", "LFO", 127, "LFO DLY", "DELAY"],
  ["T1", "ENV", 127, "ENV T1", "T1"], ["L1", "ENV", 127, "ENV L1", "L1"], ["T2", "ENV", 127, "ENV T2", "T2"],
  ["L2", "ENV", 127, "ENV L2", "L2"], ["T3", "ENV", 127, "ENV T3", "T3"], ["L3", "ENV", 127, "ENV L3", "L3"],
  ["T4", "ENV", 127, "ENV T4", "T4"], ["KEY FOLLOW", "ENV", 15, "ENV KEY", "KEY"],
].map(([name, group, max, lcd, short], index) => ({ index, name, group, max, lcd, short, dial: index + 1 }));

export const NPARAM = PARAMS.length;
export const P = Object.fromEntries(PARAMS.map((p) => [`${p.group}/${p.name}`, p.index]));

// the panel's sections, as the screen's grid shows them: [title, first parameter, count]
export const SECTIONS = [
  ["DCO", 0, 6], ["WAVEFORM", 6, 7], ["HPF", 13, 1], ["VCF", 14, 7], ["VCA", 21, 3], ["CHORUS", 24, 2],
  ["LFO", 26, 2], ["ENVELOPE", 28, 8],
].map(([title, first, n]) => ({ title, first, n }));

// the init tone (aj_program_init)
export const INIT = [1, 0, 0, 0, 0, 2, 0, 1, 0, 0, 0, 0, 0, 1, 127, 0, 0, 0, 0, 0, 0, 110, 0, 0, 0, 64, 64, 0,
  0, 127, 40, 100, 40, 90, 30, 0];

const RANGE = ["4'", "8'", "16'", "32'"];
const MODES = { DCO: ["ENV", "ENV INV", "ENV DYN", "INV DYN"], VCF: ["ENV", "ENV INV", "ENV DYN", "DYNAMICS"],
  VCA: ["ENV", "GATE", "ENV DYN", "GATE DYN"] };

// a value as the FM-1's screen shows it (aj_param_text)
export function valueText(p, v) {
  if (p.index === 0) return RANGE[v & 3];
  if (p.name === "ENV MODE") return MODES[p.group][v & 3];
  if (p.name === "CHORUS") return v ? "ON" : "OFF";
  if (p.name === "PWM RATE" && v === 0) return "MANUAL";
  return String(v);
}

/* ---------------------------------------------------------------- the name --- */
export const CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -";   // AJ_CHARS
export const NAME_LEN = 10;

// a name as the JU-2 keeps it: ten characters of CHARS (another character: a space), padded with spaces
export const cleanName = (s) => [...String(s)].slice(0, NAME_LEN).map((c) => (CHARS.includes(c) ? c : " ")).join("")
  .padEnd(NAME_LEN, " ");
const charCode = (c) => { const i = CHARS.indexOf(c); return i < 0 ? 62 : i; };

/* ---------------------------------------------------------------- the APR --- */
// the APR's order of the parameters (AJ_APR_PARAM: the MKS-50's ALL PARAMETERS), and their values there: the
// five aftertouch/key-follow depths in the top bits of seven; BEND RANGE (5) travels raw, 0-12 semitones
export const APR_ORDER = [3, 17, 22, 6, 7, 8, 0, 9, 10, 13, 24, 1, 2, 4, 11, 12, 14, 15, 18, 16, 19, 20, 21, 23, 26, 27,
  28, 29, 30, 31, 32, 33, 34, 35, 25, 5];
const APR_SCALED = new Set([4, 19, 20, 23, 35]);
const BEND = 5;
// shiftBend: for DCO-2 1.0.0 to 1.1.1, which sent and took BEND RANGE shifted too (2 as 16). Past 12 it is one of
// theirs, in a file or from the FM-1: read as they meant it
export const aprValue = (i, v, shiftBend = false) => (APR_SCALED.has(i) || (i === BEND && shiftBend) ? v << 3 : v);
export const fromApr = (i, a) =>
  Math.min(PARAMS[i].max, APR_SCALED.has(i) || (i === BEND && a > PARAMS[BEND].max) ? a >> 3 : a);

const HEAD = (kind, ch) => [0xf0, 0x41, kind, ch & 15, 0x23, 0x20, 0x01];
const OWN = [0xf0, 0x7d, 0x44, 0x43];

export const sx = {
  // ALL PARAMETERS: the 36 values in the APR's order and the name's ten characters, into the edit buffer
  apr: (ch, values, name, shiftBend) => [...HEAD(0x35, ch), ...APR_ORDER.map((i) => aprValue(i, values[i], shiftBend)),
    ...[...cleanName(name)].map(charCode), 0xf7],
  // INDIVIDUAL PARAMETER: one value
  ipr: (ch, index, value, shiftBend) => [...HEAD(0x36, ch), APR_ORDER.indexOf(index), aprValue(index, value, shiftBend), 0xf7],
  // DCO-2's own: the edit buffer asked for (answered with its APR); the edit buffer written to program prog of the
  // bank playing (answered 7E 00 written, 7E 01 not)
  editRequest: () => [...OWN, 0x06, 0xf7],
  write: (prog) => [...OWN, 0x07, prog & 63, 0xf7],
  // the keys' OCT TRANSPOSE (-2..+2) and KEY TRANSPOSE (-12..+12 semitones; null: the next key sets it), the FM-1's
  // own keys' as the page's keyboard's; the FM-1 tells them back the same way
  keys: (octave, transpose) => [...OWN, 0x08, octave + 2, transpose === null ? 0x7f : transpose + 12, 0xf7],
};

// the FM-1's package identity asked for whole (felucca-bsp's chip/ota.c, the installer's handshake)
export const identityRequest = () => [0xf0, 0x00, 0x32, 0x45, 0x08, 0x00, 0x00, 0x40, 0x00, 0x7e, 0x01, 0xf7];
// its answer, 8-bit bytes packed low bits first: 00 59 11, the length (3), the text up to a zero. The text, or null
export function identityIn(b) {
  const d = [];
  for (let i = 1, acc = 0, bits = 0; i < b.length - 1; i++) {
    acc |= b[i] << bits;
    bits += 7;
    if (bits >= 8) { d.push(acc & 0xff); acc >>= 8; bits -= 8; }
  }
  if (b[0] !== 0xf0 || b[b.length - 1] !== 0xf7 || d.length !== 34 || d[0] !== 0 || d[1] !== 0x59 || d[2] !== 0x11) return null;
  return String.fromCharCode(...d.slice(6, 33)).split("\0")[0];
}
// whether that DCO-2 takes BEND RANGE raw: 1.1.2 (FM-1_2502010102) and later, and development builds (FM-1_250200)
export function takesRawBend(identity) {
  const release = /^FM-1_2502(\d{6})$/.exec(identity ?? "");
  return identity === "FM-1_250200" || (release !== null && +release[1] >= 10102);
}

// the FM-1's keys' octave and transposition (F0 7D 44 43 08 oo tt F7): {octave, transpose (null: waiting for a
// key)}, or null
export function keysIn(b) {
  if (b.length !== 8 || b[0] !== 0xf0 || b[1] !== 0x7d || b[2] !== 0x44 || b[3] !== 0x43 || b[4] !== 0x08 ||
    b[7] !== 0xf7 || b[5] > 4 || (b[6] > 24 && b[6] !== 0x7f)) return null;
  return { octave: b[5] - 2, transpose: b[6] === 0x7f ? null : b[6] - 12 };
}

const isHead = (b, kind) => b[0] === 0xf0 && b[1] === 0x41 && b[2] === kind && b[3] < 16 && b[4] === 0x23 &&
  b[5] === 0x20 && b[6] === 0x01;

// an APR frame (F0 41 35 0n 23 20 01, 46 bytes, F7): {values, name}, or null
export function aprIn(b) {
  if (b.length !== 54 || !isHead(b, 0x35) || b[53] !== 0xf7) return null;
  const values = PARAMS.map(() => 0);
  APR_ORDER.forEach((i, k) => { values[i] = fromApr(i, b[7 + k] & 0x7f); });
  const name = Array.from(b.slice(43, 53), (c) => CHARS[c & 0x3f]).join("");
  return { values, name };
}

// an IPR frame (F0 41 36 0n 23 20 01, parameter and value pairs, F7): [[index, value], ...], or null
export function iprIn(b) {
  if (b.length < 10 || !isHead(b, 0x36) || b[b.length - 1] !== 0xf7 || (b.length - 8) % 2) return null;
  const out = [];
  for (let k = 7; k < b.length - 1; k += 2) {
    if (b[k] >= NPARAM) return null;
    const i = APR_ORDER[b[k]];
    out.push([i, fromApr(i, b[k + 1] & 0x7f)]);
  }
  return out;
}

// a preset's extras: {on: 1 the arpeggiator + 4 the chords, values: ui/extras.h's settings by number}
const own = (b, cmd) => b[b.length - 1] === 0xf7 && [...OWN, cmd].every((v, i) => b[i] === v);
const EXTRAS_N = 28;
export const IN_USE = 0x7f;                               // in place of a program's number: the extras in use
export const extrasBytes = ({ on, values }) => [on, ...values.flatMap((v) => [v >> 7, v & 0x7f])];
export const extrasFrom = (b) => (b.length === 1 + 2 * EXTRAS_N
  ? { on: b[0], values: Array.from({ length: EXTRAS_N }, (_, i) => (b[1 + 2 * i] << 7) | b[2 + 2 * i]) } : null);
// those of a program of the bank playing asked for, or put in use; answered with them: {prog, extras: null when none}
export const extrasRequest = (prog) => [...OWN, 0x0a, prog, 0xf7];
export const useExtras = (extras) => [...OWN, 0x0a, IN_USE, 1, ...extrasBytes(extras), 0xf7];
export const extrasIn = (b) => (own(b, 0x0a) && b.length === 9 + 2 * EXTRAS_N
  ? { prog: b[5], extras: b[6] ? extrasFrom(b.slice(7, -1)) : null } : null);
// the edit buffer written to a program of the bank playing, with the extras in use (none given), with none (null), or
// with these; answered with {prog, ok}
export const writeFrame = (prog, extras) =>
  [...OWN, 0x0b, prog, ...(extras === undefined ? [] : extras ? [1, ...extrasBytes(extras)] : [0]), 0xf7];
export const writtenIn = (b) => (own(b, 0x0b) && b.length === 8 ? { prog: b[5], ok: b[6] === 0 } : null);

// DCO-2's answer to a write (F0 7D 44 43 7E code F7): 0 written, 1 not; null for another frame
export const writeReplyIn = (b) => (b.length === 7 && b[0] === 0xf0 && b[1] === 0x7d && b[2] === 0x44 &&
  b[3] === 0x43 && b[4] === 0x7e && b[6] === 0xf7 ? b[5] : null);

/* ---------------------------------------------------------------- the tone record and the bulk dump --- */
// the JU-2's tone record (32 bytes; aj_program_encode / aj_program_decode): bytes 0-2 two four-bit parameters each,
// 3-20 seven-bit ones, the switches in bit 7 of bytes 4-26, the name's six-bit codes in 21-30, CHORUS RATE's bits in
// bits 6-7 of 27-30
const NIBBLE = [[4, 19], [20, 23], [35, 5]];
const SEVEN = [1, 2, 11, 12, 14, 15, 16, 18, 21, 26, 27, 28, 29, 30, 31, 32, 33, 34];
const SWITCH = [[24, 1], [3, 2], [17, 2], [22, 2], [8, 3], [7, 3], [6, 2], [13, 2], [0, 2], [9, 2], [10, 2]];

export function encodeRecord({ values, name }) {
  const rec = new Uint8Array(32), rate = values[25];
  NIBBLE.forEach(([a, b], i) => { rec[i] = ((values[a] & 15) << 4) | (values[b] & 15); });
  SEVEN.forEach((p, i) => { rec[3 + i] = values[p] & 0x7f; });
  let bit = 0;
  for (const [p, width] of SWITCH) {
    for (let k = width - 1; k >= 0; k--, bit++) rec[4 + bit] |= ((values[p] >> k) & 1) << 7;
  }
  [...cleanName(name)].forEach((c, i) => { rec[21 + i] |= charCode(c); });
  for (let k = 0; k < 4; k++) rec[27 + k] |= (((rate >> (2 * k)) & 1) << 6) | (((rate >> (2 * k + 1)) & 1) << 7);
  return rec;
}

export function decodeRecord(rec) {
  const values = PARAMS.map(() => 0);
  NIBBLE.forEach(([a, b], i) => { values[a] = rec[i] >> 4; values[b] = rec[i] & 15; });
  SEVEN.forEach((p, i) => { values[p] = rec[3 + i] & 0x7f; });
  let bit = 0, rate = 0;
  for (const [p, width] of SWITCH) {
    let v = 0;
    for (let k = 0; k < width; k++, bit++) v = (v << 1) | (rec[4 + bit] >> 7);
    values[p] = v;
  }
  for (let k = 0; k < 4; k++) rate |= (((rec[27 + k] >> 6) & 1) << (2 * k)) | (((rec[27 + k] >> 7) & 1) << (2 * k + 1));
  values[25] = rate & 0x7f;
  PARAMS.forEach((p, i) => { values[i] = Math.min(values[i], p.max); });   // (SAWTOOTH 6, 7: what the dial shows)
  const name = Array.from(rec.slice(21, 31), (c) => CHARS[c & 0x3f]).join("");
  return { values, name };
}

// a bulk dump: 16 messages of four tones (F0 41 37 0n 23 20 01 00 tt, the 128 bytes as 256 nibbles low first, F7)
export function bld(ch, tones) {
  const out = [];
  for (let m = 0; m < tones.length / 4; m++) {
    const msg = [...HEAD(0x37, ch), 0x00, 4 * m];
    for (let t = 0; t < 4; t++) for (const byte of encodeRecord(tones[4 * m + t])) msg.push(byte & 15, byte >> 4);
    out.push(...msg, 0xf7);
  }
  return out;
}

// every tone in a .syx file's bytes, in order: APRs (one tone each) and bulk dumps (four a message)
export function tonesIn(bytes) {
  const out = [];
  for (let i = 0; i < bytes.length; i++) {
    if (bytes[i] !== 0xf0) continue;
    const end = bytes.indexOf(0xf7, i);
    if (end < 0) break;
    const b = bytes.subarray(i, end + 1);
    const apr = aprIn(b);
    if (apr) out.push(apr);
    else if (b.length === 266 && isHead(b, 0x37)) {
      for (let t = 0; t < 4; t++) {
        const rec = new Uint8Array(32);
        for (let k = 0; k < 32; k++) rec[k] = (b[9 + 64 * t + 2 * k] & 15) | ((b[10 + 64 * t + 2 * k] & 15) << 4);
        out.push(decodeRecord(rec));
      }
    }
    i = end;
  }
  return out;
}

/* ---------------------------------------------------------------- banks and programs --- */
// the banks, A..H: a bank select (CC 0) chooses one, the program changes after it count from it (64..127: the next)
export const BANKS = "ABCDEFGH";

export function bankSelectIn(b) {
  return b.length === 3 && (b[0] & 0xf0) === 0xb0 && b[1] === 0 && b[2] < BANKS.length ? b[2] : null;
}

// a volume (CC 7): the FM-1 tells its own, MASTER's or the last CC 7's, as one; null for another message
export function volumeIn(b) {
  return b.length === 3 && (b[0] & 0xf0) === 0xb0 && b[1] === 7 && b[2] < 128 ? b[2] : null;
}

export function programChangeIn(b) {
  return b.length === 2 && (b[0] & 0xf0) === 0xc0 && b[1] < 128 ? b[1] : null;
}

// the messages that choose bank b's program p: its bank select, then its program change
export const selectProgram = (ch, bank, prog) => [[0xb0 | ch, 0, bank], [0xc0 | ch, prog]];

// what a keyboard's message the page passes on to the FM-1: notes, controllers, bend, pressure, program changes
export const isVoiceMessage = (b) => b.length > 0 && b[0] >= 0x80 && b[0] < 0xf0;

// the panel's numbers: index 0..63 is 11..88
export const programNumber = (i) => (Math.floor(i / 8) + 1) * 10 + (i % 8) + 1;
