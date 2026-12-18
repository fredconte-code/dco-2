# Copyright (c) 2026 Conte Audio Lab
"""Bank B: CLASSIC B. A second set of our own, in other colours: a showcase row, pads, plucks, sync and buzz, sweeps,
pulses, voices and winds, percussion and effects. Numbered as the panel's 11..88."""
from __future__ import annotations

from tone_kit import FAST_CHORUS, LUSH, VIBRATO, T

LOUD = (127, 2, 4)
WIDE = (74, 127, 84, 104, 94, 90, 92, 1)
SLOW = (102, 127, 100, 96, 104, 90, 100, 0)
PLUCK = (0, 127, 42, 40, 80, 0, 62, 4)
SHORT = (0, 127, 32, 30, 52, 0, 36, 5)
STAB = (6, 127, 48, 60, 64, 30, 46, 2)
HELD = (16, 127, 40, 120, 60, 120, 52, 0)
SWEEP = (90, 127, 106, 40, 108, 30, 92, 0)
HIT = (0, 127, 30, 0, 40, 0, 30, 0)

TITLE = "CLASSIC B"
THEME = "A second set of our own: a showcase row, pads, plucks, sync and buzz, sweeps, pulses, voices and percussion."

TONES = [
    # 11..18: the showcase
    T("Horizon", wave=(3, 3, 0, 2, 0, 76, 68), vcf=(1, 76, 16, 46, 2, 0, 9, 6), env=(36, 127, 78, 100, 92, 80, 86, 2),
      vca=LOUD, chorus=LUSH),
    T("Ember Poly", wave=(2, 1, 0, 3, 0, 0, 0), vcf=(1, 60, 34, 76, 2, 0, 9, 8), env=(4, 127, 64, 80, 86, 50, 60, 2),
      vca=LOUD, chorus=(1, 78)),
    T("Nova Stab", wave=(1, 3, 1, 2, 0, 80, 88), vcf=(1, 70, 40, 70, 2, 0, 9, 0), env=STAB, vca=LOUD, chorus=FAST_CHORUS),
    T("Velvet EP", wave=(1, 0, 3, 2, 0, 0, 0), vcf=(1, 58, 26, 72, 2, 0, 11, 6), env=(0, 127, 58, 72, 94, 0, 60, 4),
      vca=LOUD, chorus=LUSH),
    T("Titan Bass", dco=(2, 0, 0, 0, 0, 2), wave=(3, 1, 4, 3, 0, 34, 40), vcf=(0, 44, 28, 70, 2, 0, 6, 0),
      env=(0, 127, 50, 72, 72, 10, 34, 3), vca=LOUD),
    T("Comet Lead", dco=(1, 0, 0, 0, 6, 2), wave=(0, 3, 0, 0, 0, 66, 76), vcf=(1, 80, 44, 44, 2, 0, 12, 10),
      env=(4, 127, 62, 96, 80, 90, 52, 0), vca=LOUD, chorus=(1, 84), lfo=VIBRATO),
    T("Tide Pad", wave=(1, 1, 4, 2, 0, 0, 0), vcf=(1, 56, 36, 42, 0, 34, 8, 6), env=WIDE, vca=(127, 0, 5), chorus=LUSH,
      lfo=(46, 0)),
    T("Prism", dco=(0, 0, 0, 0, 0, 2), wave=(3, 2, 0, 0, 0, 90, 58), vcf=(2, 76, 58, 48, 2, 0, 13, 0),
      env=(0, 127, 56, 60, 96, 0, 86, 6), vca=LOUD, chorus=LUSH),
    # 21..28: pads
    T("Nimbus", wave=(3, 0, 0, 2, 0, 64, 52), vcf=(1, 62, 10, 24, 0, 0, 8, 4), env=WIDE, vca=(112, 0, 4), chorus=LUSH),
    T("Amber Sky", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 50, 44, 36, 0, 0, 8, 0), env=SLOW, vca=(108, 0, 0), chorus=LUSH),
    T("Snowfield", dco=(0, 10, 0, 0, 0, 2), wave=(1, 0, 0, 0, 1, 0, 0), vcf=(2, 74, 30, 12, 0, 20, 10, 0), env=SLOW,
      vca=(96, 0, 0), chorus=LUSH, lfo=(62, 80)),
    T("Dusk Fall", wave=(2, 1, 0, 2, 0, 0, 0), vcf=(0, 68, 22, 20, 1, 0, 8, 0), env=WIDE, vca=(100, 0, 0), chorus=(1, 58)),
    T("Deep Blue", dco=(2, 0, 0, 0, 0, 2), wave=(3, 1, 0, 3, 0, 48, 44), vcf=(0, 48, 18, 34, 0, 0, 7, 0), env=SLOW,
      vca=(110, 0, 0), chorus=LUSH),
    T("Halogen", wave=(1, 4, 0, 0, 0, 0, 0), vcf=(1, 64, 52, 30, 0, 24, 9, 0), env=WIDE, vca=(98, 0, 0), chorus=(1, 92),
      lfo=(52, 0)),
    T("Cloister", wave=(1, 0, 4, 3, 0, 0, 0), vcf=(1, 46, 62, 26, 0, 0, 12, 0), env=WIDE, vca=(116, 0, 0), chorus=LUSH),
    T("Morning", wave=(3, 3, 0, 0, 0, 96, 40), vcf=(1, 86, 4, 6, 0, 0, 10, 0), env=(80, 127, 70, 115, 90, 110, 88, 0),
      vca=(92, 0, 0), chorus=(1, 70)),
    # 31..38: plucks
    T("Zither", wave=(2, 1, 0, 0, 0, 0, 0), vcf=(1, 56, 30, 74, 2, 0, 11, 0), env=PLUCK, vca=(120, 2, 0), chorus=LUSH),
    T("Nylon", wave=(3, 1, 4, 1, 0, 30, 0), vcf=(0, 44, 12, 72, 2, 0, 10, 0), env=PLUCK, vca=(124, 2, 0)),
    T("Harp Run", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 60, 36, 58, 2, 0, 12, 0), env=(0, 127, 56, 40, 94, 0, 86, 6),
      vca=(122, 2, 0), chorus=(1, 60)),
    T("Koto Wire", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(2, 66, 56, 62, 2, 0, 11, 0), env=PLUCK, vca=(118, 2, 0)),
    T("Pizzicato", wave=(3, 1, 0, 0, 0, 56, 0), vcf=(1, 50, 10, 66, 2, 0, 10, 0), env=SHORT, vca=(127, 2, 0),
      chorus=FAST_CHORUS),
    T("Thumb Pno", wave=(1, 0, 2, 2, 0, 0, 0), vcf=(1, 42, 80, 56, 2, 0, 14, 0), env=(0, 127, 36, 30, 66, 0, 50, 8),
      vca=(122, 2, 0)),
    T("Dust Road", wave=(3, 5, 0, 0, 0, 36, 0), vcf=(2, 58, 48, 70, 2, 0, 10, 0), env=PLUCK, vca=(112, 2, 0),
      chorus=(1, 50)),
    T("Bounce", wave=(1, 1, 1, 1, 0, 0, 0), vcf=(1, 36, 76, 82, 2, 0, 9, 0), env=SHORT, vca=(116, 2, 0), chorus=LUSH),
    # 41..48: sync and buzz
    T("Sync Howl", dco=(1, 0, 88, 0, 6, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(1, 88, 20, 20, 0, 0, 12, 0),
      env=(0, 127, 78, 46, 94, 30, 56, 0), vca=(108, 2, 0), chorus=LUSH),
    T("Saw Teeth", wave=(0, 5, 0, 0, 0, 0, 0), vcf=(1, 72, 34, 46, 2, 0, 9, 0), env=STAB, vca=(114, 2, 0)),
    T("Fizz", dco=(0, 0, 0, 0, 0, 2), wave=(3, 4, 0, 0, 0, 100, 104), vcf=(3, 84, 30, 24, 0, 0, 11, 0), env=HELD,
      vca=(96, 0, 0), chorus=FAST_CHORUS),
    T("Grinder", dco=(2, 0, 0, 0, 0, 2), wave=(3, 5, 0, 2, 0, 80, 92), vcf=(0, 60, 66, 40, 0, 0, 8, 0), env=HELD,
      vca=(100, 1, 0)),
    T("Hoover Up", dco=(2, 0, 68, 1, 6, 2), wave=(0, 3, 0, 3, 0, 110, 100), vcf=(1, 90, 8, 0, 0, 0, 10, 0), env=HELD,
      vca=(108, 1, 0), chorus=(1, 110)),
    T("Hollow Saw", wave=(0, 2, 0, 2, 0, 0, 0), vcf=(1, 66, 46, 52, 2, 0, 9, 6), env=(10, 127, 66, 70, 84, 40, 58, 1),
      vca=(112, 2, 4), chorus=LUSH),
    T("Wasp", dco=(1, 24, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(3, 92, 68, 0, 0, 0, 12, 0), env=HELD,
      vca=(90, 0, 0), lfo=(118, 0)),
    T("Power Five", dco=(2, 0, 0, 0, 0, 7), wave=(1, 4, 4, 2, 0, 0, 0), vcf=(1, 58, 38, 58, 2, 0, 8, 0), env=STAB,
      vca=(116, 2, 0), chorus=(1, 80)),
    # 51..58: sweeps
    T("Long Sweep", wave=(1, 1, 0, 2, 0, 0, 0), vcf=(1, 26, 74, 86, 0, 0, 7, 0), env=SWEEP, vca=(108, 0, 0), chorus=LUSH),
    T("Fall Sweep", wave=(3, 1, 0, 0, 0, 70, 60), vcf=(1, 100, 68, 80, 1, 0, 8, 0), env=SWEEP, vca=(100, 0, 0),
      chorus=LUSH),
    T("Jet", wave=(1, 1, 0, 0, 2, 0, 0), vcf=(1, 40, 82, 60, 0, 40, 8, 0), env=SWEEP, vca=(94, 0, 0), lfo=(34, 0),
      chorus=(1, 66)),
    T("Reso Tide", wave=(0, 1, 0, 3, 0, 0, 0), vcf=(0, 44, 94, 24, 0, 66, 8, 0), env=HELD, vca=(104, 0, 0), lfo=(30, 0),
      chorus=LUSH),
    T("Vowel Arc", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(2, 46, 86, 64, 0, 0, 10, 0), env=(56, 127, 84, 30, 90, 20, 70, 0),
      vca=(108, 0, 0), chorus=(1, 72)),
    T("Pulse Gate", wave=(3, 0, 0, 2, 0, 90, 84), vcf=(1, 54, 60, 50, 2, 0, 8, 0), env=(0, 127, 60, 20, 66, 20, 24, 0),
      vca=(110, 3, 0), chorus=LUSH),
    T("Wobbler", dco=(2, 0, 0, 0, 0, 2), wave=(1, 1, 0, 3, 0, 0, 0), vcf=(0, 52, 70, 0, 0, 84, 6, 0), env=HELD,
      vca=(112, 0, 0), lfo=(92, 0)),
    T("Reverse", wave=(1, 3, 0, 1, 0, 60, 50), vcf=(1, 48, 42, 70, 0, 0, 9, 0), env=(110, 127, 30, 0, 20, 0, 16, 0),
      vca=(116, 0, 0), chorus=LUSH),
    # 61..68: voices and winds
    T("Aah Choir", wave=(3, 0, 0, 0, 0, 44, 62), vcf=(3, 66, 54, 14, 0, 0, 11, 0), env=WIDE, vca=(112, 0, 4),
      chorus=FAST_CHORUS, lfo=VIBRATO, dco=(1, 12, 0, 0, 0, 2)),
    T("Ooh Choir", wave=(1, 0, 4, 1, 0, 0, 0), vcf=(1, 46, 50, 16, 0, 0, 13, 0), env=WIDE, vca=(120, 0, 4),
      chorus=FAST_CHORUS, lfo=VIBRATO, dco=(1, 14, 0, 0, 0, 2)),
    T("Bamboo", wave=(1, 0, 0, 0, 1, 0, 0), vcf=(1, 56, 44, 26, 2, 0, 13, 6), env=(40, 127, 52, 100, 70, 90, 46, 0),
      vca=(114, 2, 4), lfo=VIBRATO, dco=(1, 18, 0, 0, 2, 2)),
    T("Clarino", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 72, 14, 24, 2, 0, 11, 6), env=(34, 127, 46, 115, 60, 110, 42, 0),
      vca=(108, 0, 4), lfo=VIBRATO, dco=(1, 14, 0, 0, 2, 2)),
    T("Oboe Dawn", wave=(2, 1, 0, 0, 0, 0, 0), vcf=(3, 64, 58, 30, 2, 0, 11, 6), env=(30, 127, 50, 110, 66, 105, 40, 0),
      vca=(110, 0, 4), lfo=VIBRATO, dco=(1, 16, 0, 0, 2, 2)),
    T("Breath", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(2, 70, 92, 16, 2, 0, 15, 6), env=(50, 127, 60, 90, 80, 80, 66, 0),
      vca=(104, 2, 4)),
    T("Seance", dco=(0, 34, 0, 0, 6, 12), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 60, 30, 6, 0, 0, 14, 0),
      env=(52, 127, 40, 120, 60, 120, 70, 0), vca=(104, 0, 5), lfo=(96, 40), chorus=LUSH),
    T("Low Monks", dco=(2, 8, 0, 0, 0, 2), wave=(2, 1, 1, 2, 0, 0, 0), vcf=(0, 42, 56, 20, 0, 0, 9, 0), env=SLOW,
      vca=(114, 0, 0), chorus=LUSH, lfo=VIBRATO),
    # 71..78: percussion
    T("Tom Drop", dco=(2, 0, 70, 0, 0, 2), wave=(1, 0, 0, 0, 1, 0, 0), vcf=(0, 62, 20, 30, 0, 0, 10, 0),
      env=(0, 127, 44, 0, 56, 0, 44, 0), vca=(124, 2, 0)),
    T("Snare Box", dco=(1, 0, 40, 0, 0, 2), wave=(1, 0, 0, 0, 3, 0, 0), vcf=(2, 90, 24, 20, 0, 0, 8, 0), env=HIT,
      vca=(122, 2, 0)),
    T("Hat Tick", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(3, 120, 30, 0, 0, 0, 8, 0), env=(0, 127, 18, 0, 26, 0, 18, 0),
      vca=(110, 2, 0)),
    T("Open Hat", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(3, 112, 50, 0, 0, 0, 8, 0), env=(0, 127, 56, 0, 62, 0, 50, 0),
      vca=(100, 2, 0)),
    T("Clap Room", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(2, 76, 58, 24, 2, 0, 8, 0), env=(6, 127, 40, 30, 58, 0, 48, 0),
      vca=(120, 2, 0), chorus=(1, 100)),
    T("Metal Pan", dco=(0, 0, 0, 0, 0, 2), wave=(2, 4, 3, 2, 0, 0, 0), vcf=(2, 66, 104, 30, 2, 0, 14, 0),
      env=(0, 127, 46, 20, 70, 0, 56, 6), vca=(100, 2, 0)),
    T("Zap", dco=(1, 0, 127, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 80, 60, 50, 0, 0, 8, 0),
      env=(0, 127, 38, 0, 48, 0, 36, 0), vca=(118, 0, 0)),
    T("Timpano", dco=(3, 0, 34, 0, 0, 2), wave=(1, 1, 0, 0, 1, 0, 0), vcf=(0, 48, 30, 40, 2, 0, 5, 0),
      env=(0, 127, 60, 20, 80, 0, 66, 0), vca=(127, 2, 0)),
    # 81..88: effects
    T("Siren Loop", dco=(1, 100, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 90, 20, 0, 0, 0, 10, 0), env=HELD,
      vca=(96, 0, 0), lfo=(52, 0)),
    T("Data Rain", dco=(0, 127, 0, 0, 0, 2), wave=(3, 0, 0, 0, 0, 30, 0), vcf=(1, 76, 70, 0, 0, 0, 12, 0), env=HELD,
      vca=(90, 0, 0), lfo=(122, 0), chorus=LUSH),
    T("Night Surf", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(0, 50, 36, 70, 0, 30, 6, 0), env=SWEEP, vca=(112, 0, 0),
      chorus=LUSH, lfo=(26, 0)),
    T("Geiger", dco=(3, 0, 0, 0, 0, 2), wave=(2, 4, 5, 1, 0, 0, 0), vcf=(1, 68, 90, 0, 0, 110, 8, 0), env=HELD,
      vca=(100, 1, 0), lfo=(127, 0)),
    T("Lift Off", dco=(1, 0, 112, 1, 0, 2), wave=(1, 1, 0, 2, 1, 0, 0), vcf=(1, 40, 66, 90, 0, 0, 10, 0),
      env=(112, 127, 90, 90, 90, 90, 70, 0), vca=(104, 0, 0), chorus=LUSH),
    T("Drip", dco=(0, 0, 60, 1, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 50, 108, 66, 0, 0, 14, 0),
      env=(0, 127, 30, 0, 44, 0, 40, 4), vca=(108, 2, 0), chorus=LUSH),
    T("Boiler", dco=(3, 50, 0, 0, 0, 2), wave=(3, 3, 1, 3, 1, 100, 110), vcf=(0, 46, 50, 0, 0, 44, 4, 0), env=HELD,
      vca=(110, 0, 0), lfo=(96, 0)),
    T("Starfield", dco=(0, 20, 0, 0, 0, 2), wave=(1, 0, 3, 2, 0, 0, 0), vcf=(2, 70, 100, 20, 0, 60, 15, 0), env=WIDE,
      vca=(92, 0, 0), chorus=LUSH, lfo=(108, 0)),
]
