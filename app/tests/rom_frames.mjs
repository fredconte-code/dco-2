// Copyright (c) 2026 Conte Audio Lab
// The ROM loader's frames for the simulator (tests/*.txt), made by the page's own module (web/romsysex.mjs):
//   node tests/rom_frames.mjs OUT_DIR           a stand-in OS ROM (tables of the right shapes, no Roland data)
//   node tests/rom_frames.mjs OUT_DIR OS.bin    the player's own OS ROM: OUT_DIR/rom-real.syx
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import * as R from "../web/romsysex.mjs";

const [out, osPath] = process.argv.slice(2);
const save = (name, frames) => writeFileSync(join(out, name), Buffer.concat(frames.map((f) => Buffer.from(f))));

// tables of our own where the JU-2's OS keeps its own (tests/aj_testdata.h's shapes), and 64 presets of one plain
// tone: a sawtooth through a half-open filter, chorus on ("STAND IN")
function standInOs() {
  const os = new Uint8Array(R.OS_LEN);
  const put16 = (a, v) => { os[a] = (v >> 8) & 0xff; os[a + 1] = v & 0xff; };
  for (let i = 0; i < 128; i++) {
    put16(0x3519 + 2 * i, Math.trunc(65535 - 64800 * 2 ** (-i / 9)) & 0xfff0);
    os[0x33b9 + i] = Math.trunc((i * i) / 127);
    os[0x3485 + i] = Math.trunc(1 + 254 * 2 ** (-i / 11));
  }
  const w = Array.from({ length: 108 }, (_, i) => Math.round(127 * 2 ** (i / 12)));
  for (let i = 0; i < 107; i++) {
    put16(0x31f8 + 2 * i, w[i]);
    put16(0x32db + 2 * i, w[i + 1] - w[i]);
  }
  const tone = Buffer.from("000002008000005a1e28006e4000007fa864285a9e1293000d033e080d3e7e", "hex");
  for (let t = 0; t < 64; t++) os.set(tone, 0x3800 + 31 * t);
  return os;
}

if (osPath) {
  const os = new Uint8Array(readFileSync(osPath));
  if (R.identify(os).kind !== "os") throw new Error("not an Alpha Juno-2 OS ROM");
  save("rom-real.syx", [...R.frames(R.payload(os))]);
} else {
  const p = R.payload(standInOs());
  const all = [...R.frames(p)];
  save("rom-ok.syx", all);
  const bad = R.endFrame(p);
  bad[5] ^= 0x01;                                   // a CRC the payload does not have
  save("rom-badcrc.syx", [...all.slice(0, -1), bad]);
  save("rom-cut.syx", all.slice(0, 30));             // the cable out halfway
  save("rom-skip.syx", [all[0], all[1], all[3]]);    // a chunk lost
  const notJu2 = new Uint8Array(R.OS_LEN);           // no tables: sent anyway (the page would refuse it)
  save("rom-notju2.syx", [R.beginFrame(), ...[...R.frames(notJu2)].slice(1)]);
  save("rom-status.syx", [R.statusFrame()]);
  save("rom-remove.syx", [R.removeFrame()]);
  if (R.parseReply(Uint8Array.from([0xf0, 0x7d, 0x44, 0x43, 0x7f, 4, 0, 0, 0, 0, 0xf7])).text !== "CRC mismatch")
    throw new Error("parseReply");
}
