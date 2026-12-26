// Copyright (c) 2026 Conte Audio Lab
// The page's parameter table and MIDI (web/params.mjs) against the engine's and the screen's: the same parameters,
// in the same order, with the same ranges, labels, APR order and init tone; the frames read back as written; the
// banks the page offers in range. node tests/params.mjs
import { readFileSync } from "node:fs";
import {
  APR_ORDER, CHARS, INIT, NAME_LEN, PARAMS, SECTIONS, aprIn, bankSelectIn, bld, cleanName, decodeRecord, encodeRecord, identityIn, keysIn,
  iprIn, isVoiceMessage, programChangeIn, programNumber, selectProgram, sx, takesRawBend, tonesIn, valueText, volumeIn, writeReplyIn,
} from "../web/params.mjs";

const read = (path) => readFileSync(new URL(`../${path}`, import.meta.url), "utf8");
let fails = 0, checks = 0;
const check = (ok, what) => { checks++; if (!ok) { fails++; console.log(`FAIL ${what}`); } };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const block = (src, start) => src.slice(src.indexOf(start), src.indexOf("};", src.indexOf(start)));

// the engine's table: names, groups and ranges in the dial's order (aj_params.c), the enum it is indexed by
const params = read("engine/aj_params.c");
const c = [...block(params, "AJ_PARAM[AJ_NPARAM]").matchAll(/\{"([^"]+)", "([^"]+)", (\d+)\}/g)]
  .map((m) => [m[1], m[2], +m[3]]);
check(c.length === PARAMS.length, `${c.length} parameters in aj_params.c, ${PARAMS.length} in params.mjs`);
c.forEach(([name, group, max], i) => {
  const p = PARAMS[i];
  check(p && p.name === name && p.group === group && p.max === max && p.dial === i + 1, `parameter ${i + 1} (${name})`);
});
const header = read("engine/aj_params.h");
const enumNames = [...block(header, "enum {").matchAll(/\b(P_[A-Z0-9_]+)/g)].map((m) => m[1]);
const apr = [...block(params, "AJ_APR_PARAM[AJ_NPARAM]").matchAll(/\b(P_[A-Z0-9_]+)/g)].map((m) => enumNames.indexOf(m[1]));
check(enumNames.length === PARAMS.length && same(apr, APR_ORDER), "the APR's order is AJ_APR_PARAM's");
const init = [...block(params, "INIT[AJ_NPARAM]").replace(/\/\*.*?\*\//g, "").matchAll(/\b(\d+)\b/g)].map((m) => +m[1]);
check(same(init, INIT), "the init tone is aj_program_init's");

// the screen's labels (ui/ui.c): the LCD's and the cells'
const ui = read("ui/ui.c");
const labels = (name) => [...block(ui, `${name}[AJ_NPARAM]`).matchAll(/"([^"]*)"/g)].map((m) => m[1]);
check(same(labels("LCD_NAME"), PARAMS.map((p) => p.lcd)), "the LCD's names are the screen's");
check(same(labels("SHORT"), PARAMS.map((p) => p.short)), "the cells' labels are the screen's");
check(SECTIONS.reduce((n, s) => (s.first === n ? n + s.n : -1), 0) === PARAMS.length, "the sections cover the dial");
check(valueText(PARAMS[0], 1) === "8'" && valueText(PARAMS[22], 1) === "GATE" && valueText(PARAMS[24], 1) === "ON" &&
  valueText(PARAMS[12], 0) === "MANUAL" && valueText(PARAMS[14], 90) === "90", "values as the screen shows them");
check(CHARS === /AJ_CHARS\[\d*\] = "([^"]+)"/.exec(params)?.[1], "the name's characters are AJ_CHARS");

// the frames read back as they were written
const tone = { values: PARAMS.map((p, i) => (p.max * (i + 3)) % (p.max + 1)), name: "Test-Tone9" };
const aprFrame = Uint8Array.from(sx.apr(5, tone.values, tone.name));
check(aprFrame.length === 54 && same(aprIn(aprFrame), tone), "an APR read back");
check(same(iprIn(Uint8Array.from(sx.ipr(2, 19, 15))), [[19, 15]]) && same(iprIn(Uint8Array.from(sx.ipr(0, 5, 12))),
  [[5, 12]]), "an IPR read back, the depths in the top bits");
check(sx.ipr(0, 5, 12).at(-2) === 12 && sx.ipr(2, 19, 15).at(-2) === 120,
  "on the wire: BEND RANGE raw 0-12, a depth shifted into 0-127");
// 1.0.0 to 1.1.1 shifted BEND RANGE too: their files read back, and the page speaks to them as they do
const oldApr = (bend) => Uint8Array.from(sx.apr(0, tone.values.with(5, bend), tone.name, true));
check(oldApr(2).at(-12) === 16 && [2, 7, 12].every((v) => aprIn(oldApr(v)).values[5] === v) &&
  same(iprIn(Uint8Array.from(sx.ipr(0, 5, 2, true))), [[5, 2]]), "a BEND RANGE as 1.1.1 sent it");
const fromFm1 = "f0 00 32 45 58 01 00 00 23 4d 5a 44 79 65 06 0e 18 39 60 40 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 1e f7";
check(identityIn(fromFm1.split(" ").map((h) => parseInt(h, 16))) === "FM-1_680900" && identityIn(aprFrame) === null,
  "an identity, as an FM-1 answered it");
check(["FM-1_2502010102", "FM-1_2502010200", "FM-1_2502020000", "FM-1_250200"].every(takesRawBend) &&
  !["FM-1_2502010000", "FM-1_2502010101", "FM-1_250", "FM-1_680900", null].some(takesRawBend), "who takes BEND RANGE raw");
check(iprIn(aprFrame) === null && aprIn(Uint8Array.from(sx.ipr(0, 1, 1))) === null, "an APR is not an IPR");
check(writeReplyIn(Uint8Array.from([0xf0, 0x7d, 0x44, 0x43, 0x7e, 0, 0xf7])) === 0 &&
  writeReplyIn(aprFrame) === null, "a write's answer");
check(same(sx.write(70), [0xf0, 0x7d, 0x44, 0x43, 0x07, 6, 0xf7]), "a write names a program 0..63");
check(cleanName("Ab!c") === "Ab c      " && cleanName("12345678901").length === NAME_LEN, "names as the JU-2 keeps them");

// the bank the page offers, through the tone record and a bulk dump and back
const index = JSON.parse(read("web/banks/index.json"));
check(index.length === 8 && same(index.map((b) => b.letter).join(""), "ABCDEFGH"), "eight banks on the page");
for (const { file, letter } of index) {
  const b = JSON.parse(read(`web/banks/${file}`));
  const tones = b.tones.map((t) => ({ values: t.values, name: cleanName(t.name) }));
  const ok = b.tones.length === 64 && b.tones.every((t) => t.name.length <= NAME_LEN && cleanName(t.name).trimEnd() === t.name &&
    t.values.length === PARAMS.length && t.values.every((v, i) => Number.isInteger(v) && v >= 0 && v <= PARAMS[i].max));
  check(ok && b.letter === letter, `bank ${letter}: 64 named tones in range`);
  check(tones.every((t) => same(decodeRecord(encodeRecord(t)), t)), `bank ${letter}: every tone through the record`);
  const dump = Uint8Array.from(bld(3, tones));
  check(dump.length === 16 * 266 && same(tonesIn(dump), tones), `bank ${letter}: through a bulk dump`);
}

// programs and the keyboard
const [bs, pc] = selectProgram(0, 7, 11).map((m) => Uint8Array.from(m));
check(bankSelectIn(bs) === 7 && programChangeIn(pc) === 11, "bank H's twelfth tone: a bank select, a program change");
check(bankSelectIn(Uint8Array.from([0xb0, 0, 8])) === null && bankSelectIn(Uint8Array.from([0xb0, 7, 3])) === null &&
  programChangeIn([0x90, 1]) === null, "a bank past H, another controller, a note: none of them");
check(volumeIn([0xb0, 7, 100]) === 100 && volumeIn([0xbf, 7, 0]) === 0 && volumeIn([0xb0, 1, 100]) === null &&
  volumeIn([0x90, 7, 100]) === null, "the FM-1's volume: CC 7 on any channel, no other controller, no note");
const keys = (o, t) => keysIn(Uint8Array.from(sx.keys(o, t)));
check(JSON.stringify(keys(1, 4)) === '{"octave":1,"transpose":4}' && JSON.stringify(keys(-2, -12)) ===
  '{"octave":-2,"transpose":-12}' && keys(0, null).transpose === null, "the keys' octave and transposition: frame 08 read back");
check(keysIn([0xf0, 0x7d, 0x44, 0x43, 0x08, 5, 12, 0xf7]) === null && keysIn([0xf0, 0x7d, 0x44, 0x43, 0x08, 2, 25, 0xf7]) === null,
  "an octave past two, a transposition past twelve: not one");
check(programNumber(0) === 11 && programNumber(63) === 88 && programNumber(9) === 22, "tones numbered 11..88");
check([[0x90, 60, 100], [0x80, 60, 0], [0xb3, 1, 64], [0xe0, 0, 64], [0xd0, 9], [0xc0, 5]].every(isVoiceMessage),
  "a keyboard's notes, controllers, bend, pressure and program changes pass to the FM-1");
check(![[0xf0, 0x7e, 0xf7], [0xf8], [0xfe], [0xfa], []].some(isVoiceMessage),
  "its SysEx, clock, active sensing and transport stay on the computer");

console.log(`params: ${checks} checks, ${fails} failed`);
process.exit(fails ? 1 : 0);
