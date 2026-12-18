// Copyright (c) 2026 Conte Audio Lab
// The ROM loader's frames (firmware/ui/romload.h): the player's own Alpha Juno-2 OS ROM, checked here, sent to the
// FM-1 as SysEx. For the loader page and the tests (tests/rom_frames.mjs).

export const OS_LEN = 0x4000;
export const PAYLOAD = OS_LEN;
export const CHUNK = 256;
const HEAD = [0x7d, 0x44, 0x43];
export const CODES = ["ok", "bad frame", "out of order", "flash error", "CRC mismatch", "not an Alpha Juno-2 OS ROM",
  "wrong size", "not loading"];

const CRC_TABLE = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c >>> 0;
  }
  return t;
})();

export function crc32(bytes, crc = 0) {
  crc = ~crc >>> 0;
  for (let i = 0; i < bytes.length; i++) crc = CRC_TABLE[(crc ^ bytes[i]) & 0xff] ^ (crc >>> 8);
  return ~crc >>> 0;
}

// the same check as the firmware's rl_os_ok: the DCO words rising, each next to its slope, and the time table from
// fast to slow, where the engine reads them (the JU-2's OS 2.4 and 2.5; not the JU-1's nor the MKS-50's)
export function osOk(os) {
  if (os.length !== OS_LEN) return false;
  const be16 = (a) => (os[a] << 8) | os[a + 1];
  for (let i = 0; i + 1 < 107; i++) {
    const w = be16(0x31f8 + 2 * i), next = be16(0x31f8 + 2 * i + 2);
    if (next <= w || be16(0x32db + 2 * i) !== next - w) return false;
  }
  return be16(0x3519) < be16(0x3519 + 2 * 127);
}

// what a file is: {kind: "os"} for a JU-2 OS ROM, else {kind: "unknown"}
export function identify(bytes) {
  if (bytes.length === OS_LEN && osOk(bytes)) return { kind: "os", name: "Alpha Juno-2 OS ROM" };
  return { kind: "unknown", name: `not an Alpha Juno-2 OS ROM (${bytes.length} bytes)` };
}

function num7(v, n) {
  const out = [];
  for (let i = 0; i < n; i++) out.push((v >>> (7 * i)) & 0x7f);
  return out;
}

// 7 bytes in 8: the first holds their top bits (bit i: byte i's), then their low 7 bits
export function pack(bytes) {
  const out = [];
  for (let i = 0; i < bytes.length; i += 7) {
    const group = bytes.subarray(i, i + 7);
    let top = 0;
    group.forEach((b, k) => { top |= (b >> 7) << k; });
    out.push(top, ...Array.from(group, (b) => b & 0x7f));
  }
  return out;
}

const frame = (body) => Uint8Array.from([0xf0, ...HEAD, ...body, 0xf7]);

export function payload(os) {
  if (!osOk(os)) throw new Error("the OS ROM is not an Alpha Juno-2's");
  return Uint8Array.from(os);
}

export const beginFrame = () => frame([0x01, ...num7(PAYLOAD, 4)]);
export const dataFrame = (p, off) => {
  const part = p.subarray(off, Math.min(off + CHUNK, p.length));
  return frame([0x02, ...num7(off, 4), ...num7(part.length, 2), ...pack(part)]);
};
export const endFrame = (p) => frame([0x03, ...num7(crc32(p), 5)]);
export const statusFrame = () => frame([0x04]);
export const removeFrame = () => frame([0x05]);

// every frame of a load, in order (the page sends them one at a time, each after the last one's answer)
export function* frames(p) {
  yield beginFrame();
  for (let off = 0; off < p.length; off += CHUNK) yield dataFrame(p, off);
  yield endFrame(p);
}

// an answer from the FM-1 (F0 .. F7): {code, text, arg}, or null for another frame
export function parseReply(b) {
  if (b.length !== 11 || b[0] !== 0xf0 || b[1] !== 0x7d || b[2] !== 0x44 || b[3] !== 0x43 || b[4] !== 0x7f) return null;
  const arg = b[6] | (b[7] << 7) | (b[8] << 14) | (b[9] << 21);
  return { code: b[5], text: CODES[b[5]] ?? `code ${b[5]}`, arg };
}
