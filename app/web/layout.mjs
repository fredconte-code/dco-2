// Copyright (c) 2026 Conte Audio Lab
// Where the panel's controls are on the owner's drawing (2720 x 1530 px), as tools/panel_art.py left it in
// panel.jpg (the drawing cut at CROP) and in parts/ (its moving parts). Boxes are [left, top, right, bottom].

export const CROP = [20, 30, 2700, 1400];

// faders: [parameter, slot's x, tier]; a tier's white line runs from its top tick (the top value) to its bottom (0)
export const TIERS = { top: [658, 902], low: [1036, 1242] };
export const FADERS = [
  [1, 665, "top"], [2, 749, "top"], [13, 1095, "top"], [14, 1221, "top"], [15, 1321, "top"], [21, 1546, "top"],
  [26, 1788, "top"], [27, 1876, "top"], [35, 2352, "top"], [25, 2482, "top"],
  [11, 665, "low"], [12, 749, "low"], [18, 1221, "low"], [16, 1307, "low"],
];
export const CAP = { w: 45, h: 47, line: 23 };                    // parts/cap.png, its white line from its top
export const VOLUME = { x: 149, top: 840, bottom: 1049, slot: [118, 790, 180, 1095], cap: { w: 37, h: 75, line: 38 } };

// knobs: [parameter, centre x, y]; 0 to the top over 270 degrees
export const KNOBS = [[5, 567, 1062], [4, 567, 1200], [19, 1418, 690], [20, 1418, 852], [23, 1651, 1196]];
export const KNOB_CAP = 61;                                       // parts/knob-cap.png, its pointer up

// lever switches: the slot's x, the lever's centre at each position, the positions' names' boxes (x, width);
// VCA's moves ENV MODE's bit 1 (DYN), its bit 0 is GATE
export const LEVERS = [
  { p: 3, x: 921, ys: [1074, 1113, 1151, 1190], names: [939, 80] },
  { p: 17, x: 1392, ys: [1074, 1113, 1151, 1190], names: [1410, 66] },
  { p: 22, bit: 1, x: 1631, ys: [722, 840], names: [1648, 80] },
];
export const LEVER = { w: 33, h: 43 };                            // parts/lever.png

// LEDs: RANGE's four, WAVEFORM's rows [parameter, y] (their LED at x 828, the variant's number at its right)
export const RANGE = { x: 557, ys: [671, 727, 782, 838], hit: [538, 612] };
export const WAVES = { x: 828, rows: [[6, 671], [7, 727], [8, 782], [9, 838], [10, 893]], hit: [810, 1030], num: 1003 };
export const LED = 31;                                            // parts/led-on.png

// the envelope: its graph's box, the columns T1 L1 T2 L2 T3 L3 T4 at its grid lines, their names' y
export const ENVELOPE = { box: [1970, 632, 2312, 940], xs: [1998, 2040, 2081, 2122, 2163, 2204, 2245], end: 2287,
  bottom: 915, top: 655, names: 608, params: [28, 29, 30, 31, 32, 33, 34] };

export const DIAL = { box: [133, 246, 420, 533] };                // parts/dial.png
export const LCD = [545, 322, 1023, 420];

// keys
const row = (y0, y1) => Array.from({ length: 8 }, (_, i) => [Math.round(1675 + i * 106.3), y0, Math.round(1767 + i * 106.3), y1]);
export const KEYS = {
  select: [1127, 325, 1200, 360],                                 // PARAMETER SELECT
  value: [1127, 413, 1200, 450],                                  // VALUE / NAME
  groups: Array.from({ length: 8 }, (_, i) => [1244 + i * 43, 330, 1289 + i * 43, 456]),
  groupLed: [13, 13, 28, 28],                                     // in a group key, from its corner
  bank: row(288, 325), compare: [2520, 288, 2612, 325],
  number: row(413, 450), write: [2520, 413, 2612, 450],
  oct: [[237, 723, 305, 757], [312, 723, 380, 757], [386, 723, 455, 757]],
  octLeds: [[272, 671], [346, 671], [421, 671]],
  porta: [235, 985, 310, 1026], chord: [383, 985, 457, 1026], ktr: [309, 1192, 382, 1233],
  gate: [1517, 1010, 1577, 1047], chorus: [2542, 765, 2604, 802],
  modify: [[1992, 1195, 2064, 1235], [2092, 1195, 2164, 1235], [2191, 1195, 2263, 1235], [2291, 1195, 2360, 1235]],
};

// the pages that are not the panel go over its body, between its head and its foot
export const BODY = [56, 214, 2666, 1302];
