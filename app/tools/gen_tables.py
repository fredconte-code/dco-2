#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""DCO-2's own tables (engine/aj_tables.c): what the OS's arithmetic reads when the player has loaded no ROM.

The engine runs the JU-2's OS, which takes five tables from its ROM (engine/aj_engine.h, aj_rom_t). These are ours:
each is computed from a musical quantity we chose, through the OS's own arithmetic (engine/aj_os.c), so a setting does
what its name says. None is read from or fitted to Roland's ROM.

- time: one coefficient k a setting, read by every timed part. With s = 65535 - k, a setting's time is 65536 / s
  ticks: an envelope's attack (or T2) rises full scale in it, its decays (T3, release) fall with it as time constant,
  the LFO's and the PWM's triangles go up and back down in it (the LFO's sign changes every other time: its cycle is
  twice that), the chorus's at a quarter step, and the LFO delay waits that long, then fades in as long. Setting 0 is
  the fastest (an envelope's jump, no delay), the others follow TIME_ANCHORS, log-linear between them, k never under
  0x100 (K_MIN). The LFO reads setting 127 - RATE x 245 / 256, the PWM and the chorus 127 - RATE x 208 / 256.
- curve: a 0-127 response, for the DCO's LFO and envelope depths and the volume: a square law, fine steps at small
  depths (at least 1 above 0).
- porta: the portamento's speed a tick (twice it, in 1/256 semitone), from the glide time of an octave: 25 ms at
  PORTAMENTO TIME 0 to 6 s at 127, log-linear.
- word, slope: the DCO word at each of the table's 107 semitones, equal temperament, scaled so that A4 sounds 442.0 Hz at
  the default master tune (what the JU-2's TUNE display shows there; the master tune's 440.0 is 20 steps under); slope,
  the difference to the next semitone, which the OS interpolates by.

  gen_tables.py OUT.c
"""
from __future__ import annotations

import argparse
import itertools
from pathlib import Path

TICK = (4018 + 4108) / 2 / 1e6           # s: the OS tick, half a main loop (aj_engine.h AJ_TICK_CYCLES_A, _B)
TIME_ANCHORS = (                         # (setting, seconds): the envelope's full-scale time, half the LFO's cycle
    (1, 0.004),                          # one tick: the shortest that is not a jump
    (6, 0.025),                          # LFO RATE 127: 15 Hz (its ramps are whole ticks)
    (32, 0.083),                         # LFO RATE 100: a vibrato, 5.6 Hz
    (51, 0.200),                         # LFO RATE 80: 2.5 Hz
    (70, 0.500),                         # LFO RATE 60: 1 Hz
    (89, 1.6),                           # LFO RATE 40: 0.3 Hz
    (127, 25.0),                         # the longest envelope; LFO RATE 0: 0.02 Hz
)
SEMITONES = 107                          # the word table's length (aj_engine.h)
A4_INDEX = 63 + 74 / 256                 # MIDI 69 at the default tune: (73 << 8) + 0x3200 - 0x3BB6 (aj_os.c)
A4_WORD = 442.0 / (12e6 / 2 ** 27)       # the word that sounds 442.0 Hz at 8' (aj_engine.h AJ_HZ_PER_WORD_8)
PORTA_FAST, PORTA_SLOW = 0.025, 6.0      # s: an octave's glide at PORTAMENTO TIME 0 and 127


def setting_time(t: int) -> float:
    """seconds of time setting t (1..127), log-linear between the anchors"""
    for (t0, s0), (t1, s1) in itertools.pairwise(TIME_ANCHORS):
        if t0 <= t <= t1:
            return s0 * (s1 / s0) ** ((t - t0) / (t1 - t0))
    raise ValueError(f"time setting {t} outside 1..127")


K_MIN = 0x100                            # the LFO delay's fade-in rises 256 - k's high byte a tick, in 8 bits: a high
                                         # byte of 0 would make it 0, and the LFO would never come in


def time_table() -> list[int]:
    """k a setting: s = 65536 x TICK / time ticks, k = 65535 - s, at least K_MIN; setting 0 (an envelope's jump, the
    LFO's delay none) is the fastest"""
    out = [K_MIN]
    for t in range(1, 128):
        s = max(1, round(65536 * TICK / setting_time(t)))
        out.append(max(K_MIN, 0xFFFF - s))
    return out


def curve_table() -> list[int]:
    """v^2 / 127, at least 1 for any depth above 0"""
    return [max(min(v, 1), round(127 * (v / 127) ** 2)) for v in range(128)]


def porta_table() -> list[int]:
    """the speed a tick for each PORTAMENTO TIME: an octave (12 x 256) at 2 x speed a tick"""
    out = []
    for t in range(128):
        glide = PORTA_FAST * (PORTA_SLOW / PORTA_FAST) ** (t / 127)
        out.append(max(1, min(255, round(12 * 256 * TICK / glide / 2))))
    return out


def word_tables() -> tuple[list[int], list[int]]:
    w0 = A4_WORD / 2 ** (A4_INDEX / 12)
    words = [round(w0 * 2 ** (n / 12)) for n in range(SEMITONES + 1)]
    return words[:SEMITONES], [words[n + 1] - words[n] for n in range(SEMITONES)]


def c_list(values: list[int], per_line: int, fmt: str = "{}") -> str:
    lines = [", ".join(fmt.format(v) for v in values[i:i + per_line]) for i in range(0, len(values), per_line)]
    return "".join(f"        {line},\n" for line in lines)


def render() -> str:
    words, slopes = word_tables()
    return (
        "/* Copyright (c) 2026 Conte Audio Lab */\n"
        "/* DCO-2's own tables (tools/gen_tables.py writes this file; edit that): what the OS reads when no ROM is loaded */\n"
        '#include "aj_tables.h"\n\n'
        "const aj_rom_t AJ_OWN_ROM = {\n"
        "    .time = {\n" + c_list(time_table(), 10, "0x{:04X}") + "    },\n"
        "    .curve = {\n" + c_list(curve_table(), 16) + "    },\n"
        "    .porta = {\n" + c_list(porta_table(), 16) + "    },\n"
        "    .word = {\n" + c_list(words, 12) + "    },\n"
        "    .slope = {\n" + c_list(slopes, 12) + "    },\n"
        "    .has_presets = 0,\n"
        "};\n"
    )


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.parse_args().out.write_text(render())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
