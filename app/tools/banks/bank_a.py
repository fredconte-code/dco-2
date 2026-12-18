# Copyright (c) 2026 Conte Audio Lab
"""Bank A: CLASSIC A. Our own takes on a polysynth's staples: a showcase row, strings, keys, organs, brass, leads,
basses, bells and effects. Numbered as the panel's 11..88."""
from __future__ import annotations

from tone_kit import FAST_CHORUS, LUSH, ORGAN_VCA, VIBRATO, T

LOUD = (127, 2, 4)                       # full level, louder the harder the key, pressure too
PLUCK = (0, 127, 40, 70, 72, 0, 56, 3)
KEYS = (0, 127, 52, 80, 92, 0, 52, 4)
PAD = (68, 127, 80, 110, 90, 100, 84, 2)
SWELL = (90, 127, 86, 100, 96, 95, 92, 1)
BRASS = (44, 127, 62, 92, 80, 80, 50, 2)
HELD = (8, 127, 40, 120, 60, 120, 40, 0)
BELL = (0, 127, 60, 70, 100, 0, 90, 6)
BASS = (0, 127, 46, 78, 70, 20, 30, 5)
HIT = (0, 127, 34, 0, 45, 0, 34, 0)

TITLE = "CLASSIC A"
THEME = "Our own polysynth staples: a showcase row, strings, keys, organs, brass, leads, basses, bells and effects."

TONES = [
    # 11..18: the showcase, full and answering to the touch
    T("Aurora", wave=(3, 1, 0, 2, 0, 58, 72), vcf=(1, 82, 12, 44, 2, 0, 9, 6), env=(30, 127, 74, 96, 90, 80, 80, 2),
      vca=LOUD, chorus=LUSH),
    T("Grand Poly", wave=(1, 1, 0, 2, 0, 0, 0), vcf=(1, 66, 22, 70, 2, 0, 10, 5), env=(0, 127, 66, 78, 88, 40, 62, 3),
      vca=LOUD, chorus=LUSH),
    T("Solar Brs", wave=(1, 1, 0, 1, 0, 0, 0), vcf=(1, 58, 28, 76, 2, 0, 9, 8), env=BRASS, vca=LOUD, chorus=(1, 70)),
    T("Silver EP", wave=(2, 0, 4, 2, 0, 0, 0), vcf=(1, 72, 10, 66, 2, 0, 12, 0), env=KEYS, vca=LOUD, chorus=FAST_CHORUS),
    T("Deep Atlas", dco=(2, 0, 0, 0, 0, 2), wave=(1, 1, 0, 3, 0, 0, 0), vcf=(0, 46, 34, 78, 2, 0, 7, 0), env=BASS,
      vca=LOUD),
    T("Neon Lead", dco=(1, 0, 0, 0, 6, 2), wave=(3, 1, 0, 2, 0, 44, 80), vcf=(1, 86, 30, 40, 2, 0, 12, 10),
      env=(0, 127, 60, 100, 80, 90, 45, 0), vca=LOUD, chorus=(1, 76), lfo=VIBRATO),
    T("Cathedral", wave=(3, 1, 0, 1, 0, 70, 56), vcf=(1, 70, 8, 30, 0, 0, 8, 6), env=SWELL, vca=(127, 0, 4),
      chorus=LUSH),
    T("Quartz", dco=(0, 0, 0, 0, 0, 2), wave=(2, 2, 2, 1, 0, 0, 0), vcf=(2, 84, 36, 52, 2, 0, 14, 0), env=BELL,
      vca=LOUD, chorus=LUSH),
    # 21..28: strings
    T("Silk Bows", wave=(3, 1, 0, 0, 0, 54, 92), vcf=(1, 78, 6, 16, 0, 0, 9, 4), env=PAD, vca=(100, 0, 3),
      chorus=FAST_CHORUS),
    T("Warm Bows", wave=(0, 1, 0, 2, 0, 0, 0), vcf=(1, 68, 0, 22, 0, 0, 8, 3), env=PAD, vca=(104, 0, 3),
      chorus=FAST_CHORUS),
    T("High Bows", dco=(0, 14, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 66, 98), vcf=(2, 90, 0, 10, 0, 0, 10, 2), env=PAD,
      vca=(88, 0, 0), chorus=FAST_CHORUS, lfo=(92, 70)),
    T("Bass Bows", dco=(2, 8, 0, 0, 0, 2), wave=(3, 1, 0, 2, 0, 50, 70), vcf=(0, 62, 10, 20, 0, 0, 7, 0), env=PAD,
      vca=(100, 0, 0), chorus=LUSH, lfo=VIBRATO),
    T("Marcato", wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 74, 10, 34, 2, 0, 9, 0), env=(24, 127, 50, 90, 70, 70, 46, 2),
      vca=(108, 2, 0), chorus=FAST_CHORUS),
    T("Ensemble", wave=(3, 3, 0, 0, 0, 80, 84), vcf=(2, 82, 0, 12, 0, 0, 9, 0), env=(56, 127, 70, 120, 80, 120, 76, 0),
      vca=(86, 0, 0), chorus=(1, 100)),
    T("Tremolando", dco=(1, 22, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 40, 110), vcf=(1, 72, 14, 18, 0, 26, 9, 0),
      env=PAD, vca=(96, 0, 0), chorus=FAST_CHORUS, lfo=(116, 20)),
    T("Slow Rise", wave=(1, 1, 0, 1, 0, 0, 0), vcf=(1, 42, 30, 58, 0, 0, 8, 0), env=(100, 127, 98, 90, 100, 90, 90, 0),
      vca=(108, 0, 0), chorus=LUSH),
    # 31..38: keys
    T("Tine Dusk", wave=(2, 0, 4, 1, 0, 0, 0), vcf=(1, 62, 6, 72, 2, 0, 11, 0), env=KEYS, vca=(122, 2, 0),
      chorus=LUSH),
    T("Wire Grand", wave=(3, 1, 0, 0, 0, 24, 0), vcf=(1, 68, 8, 74, 2, 0, 11, 0), env=(0, 127, 50, 70, 98, 0, 56, 6),
      vca=(120, 2, 0)),
    T("Funk Key", wave=(2, 0, 0, 0, 0, 0, 0), vcf=(2, 58, 58, 82, 2, 0, 10, 0), env=PLUCK, vca=(122, 2, 0)),
    T("Quill", dco=(0, 0, 0, 0, 0, 2), wave=(2, 1, 0, 0, 0, 0, 0), vcf=(3, 96, 20, 30, 0, 0, 12, 0),
      env=(0, 127, 42, 50, 84, 0, 40, 6), vca=(112, 2, 0), chorus=(1, 60)),
    T("Soft Felt", wave=(1, 0, 4, 2, 0, 0, 0), vcf=(0, 52, 0, 56, 2, 0, 10, 0), env=(10, 127, 56, 76, 92, 0, 60, 3),
      vca=(127, 2, 0), chorus=(1, 60)),
    T("Glass Key", dco=(0, 0, 0, 0, 0, 2), wave=(1, 0, 3, 1, 0, 0, 0), vcf=(1, 80, 46, 40, 2, 0, 13, 0), env=KEYS,
      vca=(110, 2, 0), chorus=LUSH),
    T("Clavier", wave=(3, 0, 0, 0, 0, 18, 0), vcf=(2, 74, 40, 56, 2, 0, 11, 0), env=(0, 127, 36, 40, 64, 0, 30, 4),
      vca=(124, 2, 0)),
    T("Stage Key", wave=(1, 1, 4, 1, 0, 0, 0), vcf=(1, 60, 18, 66, 2, 0, 9, 4), env=KEYS, vca=(116, 2, 0),
      chorus=FAST_CHORUS),
    # 41..48: organs
    T("Drawbars", wave=(1, 0, 3, 3, 0, 0, 0), vcf=(1, 80, 0, 0, 0, 0, 12, 0), env=HELD, vca=ORGAN_VCA, chorus=(1, 110)),
    T("Full Pipes", dco=(1, 0, 0, 0, 0, 2), wave=(1, 1, 4, 3, 0, 0, 0), vcf=(1, 88, 0, 0, 0, 0, 12, 0), env=HELD,
      vca=ORGAN_VCA, chorus=LUSH),
    T("Flute Stop", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 58, 4, 8, 0, 0, 14, 0), env=(30, 127, 40, 120, 60, 120, 44, 0),
      vca=ORGAN_VCA, chorus=(1, 56)),
    T("Jazz Perc", wave=(1, 0, 3, 2, 0, 0, 0), vcf=(1, 68, 22, 44, 0, 0, 12, 0), env=(0, 127, 34, 40, 50, 30, 30, 0),
      vca=(112, 0, 0), chorus=(1, 118)),
    T("Reed Organ", wave=(2, 2, 1, 2, 0, 0, 0), vcf=(1, 66, 12, 0, 0, 0, 11, 0), env=(20, 127, 40, 127, 60, 127, 40, 0),
      vca=ORGAN_VCA, chorus=(1, 90)),
    T("Vox Organ", wave=(0, 2, 2, 3, 0, 0, 0), vcf=(2, 76, 26, 0, 0, 0, 12, 0), env=HELD, vca=ORGAN_VCA,
      chorus=(1, 110), lfo=VIBRATO, dco=(1, 18, 0, 0, 0, 2)),
    T("Low Pedals", dco=(2, 0, 0, 0, 0, 2), wave=(1, 0, 4, 3, 0, 0, 0), vcf=(0, 56, 0, 0, 0, 0, 9, 0), env=HELD,
      vca=ORGAN_VCA),
    T("Chapel", wave=(1, 1, 4, 2, 0, 0, 0), vcf=(1, 64, 0, 0, 0, 0, 11, 0), env=(52, 127, 40, 127, 60, 127, 82, 0),
      vca=ORGAN_VCA, chorus=LUSH),
    # 51..58: brass
    T("Horn Line", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 50, 16, 68, 2, 0, 9, 6), env=BRASS, vca=(118, 2, 4),
      chorus=(1, 66)),
    T("Punch Sec", wave=(0, 1, 1, 2, 0, 0, 0), vcf=(1, 56, 30, 84, 2, 0, 9, 0), env=(16, 127, 46, 70, 60, 60, 36, 2),
      vca=(122, 2, 0), chorus=(1, 74)),
    T("Soft Horn", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(0, 56, 8, 42, 2, 0, 10, 4), env=(60, 127, 70, 100, 80, 90, 58, 0),
      vca=(120, 0, 4), lfo=VIBRATO),
    T("Fanfare", wave=(3, 1, 0, 1, 0, 30, 60), vcf=(1, 62, 36, 72, 2, 0, 9, 0), env=(30, 127, 54, 96, 76, 90, 44, 0),
      vca=(116, 2, 0), chorus=LUSH),
    T("Low Brass", dco=(2, 0, 0, 0, 4, 2), wave=(1, 1, 0, 2, 0, 0, 0), vcf=(0, 40, 22, 74, 2, 0, 7, 8), env=BRASS,
      vca=(120, 2, 0)),
    T("Mute Tpt", wave=(2, 1, 0, 0, 0, 0, 0), vcf=(3, 70, 50, 46, 2, 0, 10, 6), env=(36, 127, 60, 90, 76, 80, 40, 2),
      vca=(118, 0, 4), lfo=VIBRATO, dco=(1, 16, 0, 0, 2, 2)),
    T("Swell Brs", wave=(1, 1, 0, 1, 0, 0, 0), vcf=(1, 38, 24, 86, 0, 0, 8, 0), env=(86, 127, 80, 96, 84, 80, 60, 0),
      vca=(114, 0, 4), chorus=LUSH),
    T("Stab Brs", wave=(3, 3, 0, 0, 0, 90, 70), vcf=(1, 60, 42, 80, 2, 0, 8, 0), env=(0, 127, 44, 30, 56, 0, 36, 0),
      vca=(120, 2, 0), chorus=(1, 80)),
    # 61..68: leads
    T("Razor Solo", dco=(1, 0, 0, 0, 6, 2), wave=(0, 5, 0, 0, 0, 0, 0), vcf=(1, 90, 28, 36, 0, 0, 12, 10),
      env=HELD, vca=(105, 1, 5), lfo=VIBRATO, chorus=(1, 64)),
    T("Whistler", dco=(0, 18, 0, 0, 6, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 80, 112, 0, 0, 0, 15, 0),
      env=(28, 127, 40, 120, 60, 120, 40, 0), vca=(100, 0, 0), lfo=VIBRATO),
    T("Square One", dco=(1, 0, 0, 0, 6, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 84, 18, 22, 0, 0, 12, 8), env=HELD,
      vca=(112, 1, 5), lfo=VIBRATO),
    T("Fifth Fire", dco=(1, 0, 0, 0, 6, 7), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(1, 76, 40, 50, 2, 0, 11, 8),
      env=(0, 127, 56, 96, 80, 80, 46, 0), vca=(110, 2, 0), chorus=(1, 80)),
    T("Sync Claw", dco=(1, 0, 72, 0, 6, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(1, 82, 34, 30, 0, 0, 12, 8),
      env=(0, 127, 70, 40, 90, 20, 50, 0), vca=(108, 0, 0), chorus=(1, 90)),
    T("Sub Lead", dco=(1, 0, 0, 0, 6, 2), wave=(3, 0, 0, 3, 0, 30, 46), vcf=(1, 70, 46, 48, 2, 0, 11, 10),
      env=(0, 127, 58, 90, 70, 80, 40, 0), vca=(112, 2, 0)),
    T("Glide Sine", dco=(1, 14, 0, 0, 6, 12), wave=(1, 0, 4, 1, 0, 0, 0), vcf=(1, 56, 20, 16, 0, 0, 14, 8),
      env=(20, 127, 40, 120, 60, 120, 56, 0), vca=(120, 0, 5), lfo=VIBRATO),
    T("Nasal", dco=(1, 0, 0, 0, 6, 2), wave=(2, 2, 0, 0, 0, 0, 0), vcf=(3, 74, 74, 34, 2, 0, 11, 8), env=HELD,
      vca=(108, 2, 0), lfo=VIBRATO),
    # 71..78: basses
    T("Bedrock", dco=(2, 0, 0, 0, 0, 2), wave=(1, 0, 0, 3, 0, 0, 0), vcf=(0, 40, 12, 56, 2, 0, 6, 0), env=BASS,
      vca=(127, 2, 0)),
    T("Squelch", dco=(2, 0, 0, 0, 6, 2), wave=(0, 1, 0, 0, 0, 0, 0), vcf=(1, 28, 88, 86, 2, 0, 6, 0),
      env=(0, 127, 44, 30, 66, 0, 24, 0), vca=(116, 2, 0)),
    T("Rubber", dco=(2, 0, 0, 0, 0, 2), wave=(2, 0, 1, 2, 0, 0, 0), vcf=(0, 34, 46, 76, 2, 0, 6, 0),
      env=(0, 127, 40, 36, 56, 0, 26, 0), vca=(127, 2, 0)),
    T("Saw Floor", dco=(2, 0, 0, 0, 0, 2), wave=(0, 1, 4, 3, 0, 0, 0), vcf=(0, 50, 24, 60, 2, 0, 6, 0), env=BASS,
      vca=(120, 2, 0)),
    T("PWM Bass", dco=(2, 0, 0, 0, 0, 2), wave=(3, 0, 0, 2, 0, 50, 66), vcf=(0, 52, 30, 50, 2, 0, 7, 0), env=BASS,
      vca=(118, 2, 0), chorus=(1, 50)),
    T("Pick Bass", dco=(2, 0, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 20, 0), vcf=(1, 38, 18, 80, 2, 0, 8, 0),
      env=(0, 127, 36, 46, 72, 0, 30, 2), vca=(122, 2, 0)),
    T("Deep Gate", dco=(3, 0, 0, 0, 0, 2), wave=(1, 1, 0, 2, 0, 0, 0), vcf=(0, 54, 20, 30, 0, 0, 7, 0), env=HELD,
      vca=(108, 3, 0)),
    T("Octave Run", dco=(2, 0, 0, 0, 0, 2), wave=(3, 4, 5, 2, 0, 64, 0), vcf=(1, 48, 34, 68, 2, 0, 8, 0), env=PLUCK,
      vca=(116, 2, 0)),
    # 81..88: bells and effects
    T("Belfry", dco=(0, 0, 0, 0, 0, 2), wave=(1, 0, 2, 2, 0, 0, 0), vcf=(2, 72, 96, 34, 0, 0, 15, 0), env=BELL,
      vca=(108, 2, 0), chorus=LUSH),
    T("Mallets", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 46, 70, 60, 2, 0, 14, 0), env=(0, 127, 40, 30, 62, 0, 46, 8),
      vca=(120, 2, 0)),
    T("Music Box", dco=(0, 0, 0, 0, 0, 2), wave=(2, 0, 3, 1, 0, 0, 0), vcf=(2, 92, 40, 20, 0, 0, 15, 0),
      env=(0, 127, 48, 50, 92, 0, 80, 10), vca=(100, 2, 0), chorus=(1, 60)),
    T("Ocean Wind", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(0, 62, 60, 0, 0, 74, 8, 0), env=SWELL, vca=(100, 0, 0),
      chorus=LUSH, lfo=(40, 0)),
    T("Rotor", wave=(0, 0, 0, 0, 2, 0, 0), vcf=(1, 56, 84, 0, 0, 100, 8, 0), env=HELD, vca=(96, 0, 0), lfo=(108, 0)),
    T("Skyfall", dco=(1, 0, 104, 1, 0, 2), wave=(3, 0, 0, 0, 0, 40, 90), vcf=(1, 68, 40, 20, 0, 0, 10, 0),
      env=(0, 127, 102, 0, 102, 0, 70, 0), vca=(104, 0, 0), chorus=LUSH),
    T("Kick Hit", dco=(3, 0, 90, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(0, 56, 10, 30, 0, 0, 4, 0), env=HIT,
      vca=(127, 2, 0)),
    T("Robot Talk", dco=(1, 60, 0, 0, 0, 2), wave=(3, 2, 0, 0, 0, 70, 120), vcf=(2, 60, 100, 0, 0, 90, 8, 0),
      env=HELD, vca=(96, 0, 0), lfo=(104, 0)),
]
