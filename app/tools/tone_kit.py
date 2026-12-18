# Copyright (c) 2026 Conte Audio Lab
"""The parts DCO-2's tones are written with (banks/bank_a.py .. bank_h.py; tools/gen_tones.py writes them out).

A tone is the init tone (engine/aj_params.c aj_program_init) with these changes, by the JU-2's 36 parameters in the
panel's sections:
  dco = (range, lfo, env, env_mode, after, bend)        range 0 4', 1 8', 2 16', 3 32'; env_mode 0 ENV, 1 ENV INV,
                                                         2 ENV DYN, 3 INV DYN
  wave = (pulse, saw, sub, sub_level, noise, pw, pwm_rate)   the levels 0-3; pwm_rate 0: the width fixed at pw
      pulse 0 off, 1 square, 2 a narrow pulse (25 %), 3 the pulse at PW, swept by PWM RATE
      saw 0 off, 1 sawtooth, 2 the saw chopped every half cycle (hollow), 3 the saw gated by the PWM (the rave
          "hoover" wave with PWM RATE on), 4 the saw chopped at four times the pitch (buzzy), 5 chopped by both
      sub (heard at sub_level 1-3) 0 a square an octave down, 1-3 narrower pulses an octave down, 4 a square two
          octaves down, 5 a pulse two octaves down
  vcf = (hpf, cutoff, reso, env, env_mode, lfo, key, after)  hpf 0 bass boost, 1 flat, 2-3 cut; env_mode 0 ENV,
                                                         1 ENV INV, 2 ENV DYN, 3 DYNAMICS
  vca = (level, mode, after)                             mode 0 ENV, 1 GATE, 2 ENV DYN, 3 GATE DYN
  chorus = (on, rate); lfo = (rate, delay); env = (t1, l1, t2, l2, t3, l3, t4, key_follow)

On the own tables (tools/gen_tables.py), measured through the OS's arithmetic:
  times (an attack or T2 full scale; T3 and T4's time constant): 0 none, 10 = 30 ms, 20 = 50 ms, 30 = 75 ms,
  40 = 120 ms, 48 = 175 ms, 56 = 255 ms, 64 = 375 ms, 72 = 565 ms, 80 = 0.9 s, 90 = 1.7 s, 100 = 3.5 s, 110 = 7.3 s,
  120 = 15 s, 127 = 25 s
  LFO RATE 40 = 0.33 Hz, 60 = 1 Hz, 80 = 2.5 Hz, 100 = 5.6 Hz, 120 = 12 Hz, 127 = 15 Hz
  PWM RATE 40 = 0.25 Hz, 60 = 0.57 Hz, 80 = 1.5 Hz, 100 = 3.1 Hz, 127 = 7.7 Hz
  CHORUS RATE 60 = 0.33 Hz, 80 = 0.74 Hz, 100 = 1.6 Hz, 127 = 4.3 Hz
  DCO LFO 25 = a vibrato of +-15 cents, 30 = +-22, 45 = +-50; DCO ENV 40 = 3 semitones, 64 = 8, 90 = 16
  CUTOFF 40 = 134 Hz, 50 = 270 Hz, 56 = 400 Hz, 64 = 600 Hz, 72 = 1 kHz, 80 = 1.6 kHz, 88 = 2.8 kHz, 96 = 4.6 kHz,
  104 = 8 kHz; VCF ENV 32 = about 3 octaves, 64 = 5.5, 127 = 11
"""
from __future__ import annotations

PARAMETERS = (                    # the JU-2's dial order (engine/aj_params.c AJ_PARAM): name, maximum
    ("dco_range", 3), ("dco_lfo", 127), ("dco_env", 127), ("dco_env_mode", 3), ("dco_after", 15), ("bend", 12),
    ("pulse", 3), ("saw", 5), ("sub", 5), ("sub_level", 3), ("noise", 3), ("pw", 127), ("pwm_rate", 127),
    ("hpf", 3), ("cutoff", 127), ("reso", 127), ("vcf_env", 127), ("vcf_env_mode", 3), ("vcf_lfo", 127),
    ("vcf_key", 15), ("vcf_after", 15),
    ("vca_level", 127), ("vca_mode", 3), ("vca_after", 15), ("chorus", 1), ("chorus_rate", 127),
    ("lfo_rate", 127), ("lfo_delay", 127),
    ("t1", 127), ("l1", 127), ("t2", 127), ("l2", 127), ("t3", 127), ("l3", 127), ("t4", 127), ("env_key", 15),
)

INIT = dict(zip((name for name, _ in PARAMETERS), (    # aj_program_init
    1, 0, 0, 0, 0, 2,
    0, 1, 0, 0, 0, 0, 0,
    1, 127, 0, 0, 0, 0, 0, 0,
    110, 0, 0, 0, 64, 64, 0,
    0, 127, 40, 100, 40, 90, 30, 0), strict=True))

GROUPS = {
    "dco": ("dco_range", "dco_lfo", "dco_env", "dco_env_mode", "dco_after", "bend"),
    "wave": ("pulse", "saw", "sub", "sub_level", "noise", "pw", "pwm_rate"),
    "vcf": ("hpf", "cutoff", "reso", "vcf_env", "vcf_env_mode", "vcf_lfo", "vcf_key", "vcf_after"),
    "vca": ("vca_level", "vca_mode", "vca_after"),
    "chorus": ("chorus", "chorus_rate"),
    "lfo": ("lfo_rate", "lfo_delay"),
    "env": ("t1", "l1", "t2", "l2", "t3", "l3", "t4", "env_key"),
}

CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -"   # aj_params.c AJ_CHARS
NAME_LEN = 10


ORGAN_VCA = (110, 1, 0)                  # the level held while a key is down
LUSH = (1, 80)                           # the chorus at 0.74 Hz
FAST_CHORUS = (1, 110)                   # 2.3 Hz: an ensemble's shimmer
VIBRATO = (100, 60)                      # 5.6 Hz, after a delay


def T(name: str, **kw: tuple[int, ...]) -> tuple[str, dict[str, int]]:
    """a tone: the init tone with the sections given"""
    tone = dict(INIT)
    for key, value in kw.items():
        tone.update(zip(GROUPS[key], value, strict=True))
    return name, tone


def values(name: str, tone: dict[str, int]) -> list[int]:
    """a tone's 36 values in the dial's order, its name and every value checked"""
    out = []
    for key, maximum in PARAMETERS:
        v = tone[key]
        if not 0 <= v <= maximum:
            raise SystemExit(f"{name}: {key}={v} out of 0..{maximum}")
        out.append(v)
    if not 0 < len(name) <= NAME_LEN or any(c not in CHARS for c in name):
        raise SystemExit(f"{name!r}: 1 to {NAME_LEN} characters of A-Z a-z 0-9 space -")
    return out
