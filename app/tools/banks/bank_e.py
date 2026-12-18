# Copyright (c) 2026 Conte Audio Lab
"""Bank E: TRANCE. The trance and progressive of the 1990s: wide chorused leads, plucked arpeggio sounds, gated and
stabbed chords, rolling offbeat basses, lush breakdown pads and strings, acid lines, noise and pitch-sweep risers.
Eight families of eight, numbered as the panel's 11..88."""
from __future__ import annotations

from tone_kit import FAST_CHORUS, LUSH, ORGAN_VCA, VIBRATO, T

TITLE = "TRANCE"
THEME = ("The trance and progressive of the 1990s: wide chorused leads, plucked arpeggio sounds, gated and stabbed "
         "chords, rolling offbeat basses, lush breakdown pads and strings, acid lines, noise and pitch-sweep risers.")

HELD = (0, 127, 0, 127, 0, 127, 30, 0)     # the envelope held at full while a key is down
PAD_ENV = (86, 127, 92, 110, 99, 110, 86, 0)

TONES = [
    # 11..18: leads
    T("Wide Lead", dco=(1, 22, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 82, 18, 30, 0, 0, 8, 2),
      env=(0, 127, 60, 110, 80, 100, 57, 0), chorus=FAST_CHORUS, lfo=(100, 70), vca=(100, 0, 0)),
    T("Soar Lead", dco=(1, 20, 0, 0, 0, 2), wave=(0, 1, 1, 2, 0, 0, 0), vcf=(1, 76, 25, 40, 0, 0, 8, 2),
      env=(10, 127, 65, 105, 80, 100, 64, 0), chorus=LUSH, lfo=(98, 80)),
    T("Anthem Ld", dco=(1, 24, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 50, 85), vcf=(1, 80, 15, 30, 0, 0, 8, 2),
      env=(0, 127, 57, 110, 80, 100, 57, 0), chorus=(1, 100), lfo=VIBRATO),
    T("Hollow Ld", dco=(1, 20, 0, 0, 0, 2), wave=(3, 2, 0, 0, 0, 70, 60), vcf=(1, 78, 20, 25, 0, 0, 8, 0),
      env=(5, 127, 60, 110, 80, 105, 57, 0), chorus=LUSH, lfo=(100, 64)),
    T("Buzz Line", dco=(1, 18, 0, 0, 0, 2), wave=(0, 4, 1, 1, 0, 0, 0), vcf=(1, 76, 40, 45, 0, 0, 8, 2),
      env=(0, 127, 65, 90, 80, 80, 50, 0), chorus=(1, 95), lfo=(100, 70)),
    T("Uplift Ld", dco=(0, 22, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 84, 10, 20, 0, 0, 8, 0),
      env=(0, 127, 57, 110, 80, 105, 64, 0), chorus=FAST_CHORUS, lfo=(102, 64)),
    T("Blip Lead", dco=(1, 0, 20, 0, 0, 2), wave=(1, 1, 1, 1, 0, 0, 0), vcf=(1, 72, 30, 30, 0, 0, 8, 0),
      env=(0, 127, 30, 0, 40, 0, 50, 0), vca=(96, 1, 0), chorus=LUSH),
    T("Air Lead", dco=(1, 26, 0, 0, 0, 2), wave=(1, 0, 0, 0, 1, 0, 0), vcf=(1, 72, 10, 20, 0, 0, 8, 0),
      env=(29, 127, 65, 110, 80, 110, 64, 0), chorus=LUSH, lfo=(98, 60)),

    # 21..28: plucks and arpeggios
    T("Arp Pluck", vcf=(1, 52, 30, 75, 0, 0, 8, 0), env=(0, 127, 45, 0, 60, 0, 45, 4), chorus=LUSH,
      vca=(110, 0, 0)),
    T("Glass Arp", dco=(0, 0, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(1, 84, 10, 30, 0, 0, 8, 0),
      env=(0, 127, 57, 0, 72, 0, 57, 4), chorus=(1, 70)),
    T("PWM Pluck", wave=(3, 0, 0, 0, 0, 60, 80), vcf=(1, 54, 20, 70, 0, 0, 8, 0), env=(0, 127, 48, 0, 64, 0, 48, 4),
      chorus=LUSH),
    T("Hollow Arp", wave=(0, 2, 0, 0, 0, 0, 0), vcf=(1, 60, 35, 60, 0, 0, 8, 0), env=(0, 127, 45, 0, 57, 0, 45, 4),
      chorus=FAST_CHORUS),
    T("Reso Pluck", vcf=(1, 54, 70, 70, 0, 0, 8, 0), env=(0, 127, 40, 0, 52, 0, 40, 4)),
    T("Sub Pluck", wave=(1, 1, 1, 2, 0, 0, 0), vcf=(1, 48, 25, 70, 0, 0, 8, 0), env=(0, 127, 45, 20, 57, 10, 40, 4),
      chorus=LUSH),
    T("Soft Pluck", wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 56, 10, 50, 0, 0, 8, 0), env=(0, 127, 52, 0, 64, 0, 52, 4),
      chorus=LUSH),
    T("Key Pluck", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 50, 40, 80, 2, 0, 8, 0), env=(0, 127, 40, 0, 52, 0, 40, 6),
      vca=(110, 2, 0), chorus=LUSH),

    # 31..38: stabs and gated chords
    T("Wide Stab", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 60, 30, 60, 0, 0, 8, 0), env=(0, 127, 55, 0, 64, 0, 45, 0),
      chorus=FAST_CHORUS, vca=(110, 0, 0)),
    T("Brass Blow", dco=(1, 0, 8, 0, 0, 2), vcf=(1, 56, 20, 70, 0, 0, 8, 0), env=(0, 127, 50, 0, 60, 0, 40, 0),
      chorus=LUSH),
    T("Trance Gt", wave=(3, 1, 0, 0, 0, 60, 0), vcf=(1, 40, 20, 0, 0, 110, 8, 0), lfo=(96, 0), vca=ORGAN_VCA,
      env=HELD, chorus=LUSH),
    T("Gate 16th", wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 44, 30, 0, 0, 100, 8, 0), lfo=(112, 0), vca=ORGAN_VCA,
      env=HELD, chorus=FAST_CHORUS),
    T("Hoove Stab", dco=(1, 0, 30, 1, 0, 2), wave=(3, 3, 0, 0, 0, 90, 100), vcf=(1, 80, 10, 20, 0, 0, 8, 0),
      env=(0, 127, 57, 0, 64, 0, 45, 0), chorus=(1, 127)),
    T("Short Stab", vcf=(1, 50, 60, 70, 0, 0, 8, 0), env=(0, 127, 40, 0, 48, 0, 30, 0), chorus=LUSH),
    T("Square Hit", wave=(1, 0, 1, 2, 0, 0, 0), vcf=(1, 58, 25, 60, 0, 0, 8, 0), env=(0, 127, 52, 0, 60, 0, 40, 0),
      chorus=FAST_CHORUS),
    T("Prog Stab", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 56, 50, 55, 2, 0, 8, 0), env=(0, 127, 50, 0, 60, 0, 45, 0),
      vca=(110, 2, 0), chorus=LUSH),

    # 41..48: rolling and offbeat basses
    T("Offbeat Bs", dco=(2, 0, 0, 0, 0, 2), wave=(0, 1, 1, 2, 0, 0, 0), vcf=(0, 54, 25, 60, 0, 0, 6, 0),
      env=(0, 127, 50, 50, 64, 40, 30, 0), vca=(127, 0, 0)),
    T("Roll Bass", dco=(2, 0, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(0, 54, 20, 50, 0, 0, 6, 0),
      env=(0, 127, 45, 40, 57, 40, 30, 0), vca=(127, 0, 0)),
    T("Prog Bass", dco=(2, 0, 0, 0, 0, 2), wave=(3, 0, 1, 2, 0, 60, 0), vcf=(0, 54, 25, 50, 0, 0, 6, 0),
      env=(0, 127, 52, 50, 64, 50, 30, 0), vca=(127, 0, 0)),
    T("Pulse Low", dco=(2, 0, 0, 0, 0, 2), wave=(2, 0, 1, 3, 0, 0, 0), vcf=(0, 54, 15, 40, 0, 0, 6, 0),
      env=(0, 127, 50, 60, 64, 50, 30, 0), vca=(127, 0, 0)),
    T("Thump Bass", dco=(2, 0, 16, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(0, 50, 10, 40, 0, 0, 6, 0),
      env=(0, 127, 40, 0, 50, 0, 30, 0), vca=(124, 1, 0)),
    T("Dark Bass", dco=(2, 0, 0, 0, 0, 2), wave=(0, 1, 0, 2, 0, 0, 0), vcf=(0, 56, 20, 30, 0, 0, 6, 0),
      env=(0, 127, 57, 80, 72, 70, 30, 0), vca=(127, 0, 0)),
    T("Snarl Bass", dco=(2, 0, 0, 0, 0, 2), wave=(0, 4, 1, 2, 0, 0, 0), vcf=(0, 52, 40, 50, 0, 0, 6, 0),
      env=(0, 127, 50, 50, 64, 50, 30, 0), vca=(127, 0, 0)),
    T("Tube Bass", dco=(2, 0, 0, 0, 0, 2), wave=(0, 2, 1, 2, 0, 0, 0), vcf=(0, 56, 25, 50, 0, 0, 6, 0),
      env=(0, 127, 50, 50, 64, 50, 30, 0), vca=(127, 0, 0)),

    # 51..58: breakdown pads
    T("Breakdown", vcf=(1, 70, 15, 30, 0, 0, 6, 0), env=PAD_ENV, chorus=LUSH),
    T("Lush Pad", wave=(3, 1, 0, 0, 0, 60, 50), vcf=(1, 70, 10, 20, 0, 0, 6, 0), env=PAD_ENV, chorus=FAST_CHORUS,
      vca=(100, 0, 0)),
    T("Haze Pad", wave=(0, 1, 0, 0, 1, 0, 0), vcf=(1, 68, 20, 20, 0, 12, 6, 0), lfo=(45, 0), env=PAD_ENV,
      chorus=LUSH),
    T("Daylight", vcf=(1, 62, 20, 50, 0, 0, 6, 0), env=(96, 127, 100, 110, 100, 110, 90, 0), chorus=LUSH),
    T("Float Pad", dco=(0, 0, 0, 0, 0, 2), wave=(2, 1, 0, 0, 0, 0, 0), vcf=(1, 76, 10, 10, 0, 0, 6, 0),
      env=PAD_ENV, chorus=(1, 60)),
    T("Hollow Pad", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 70, 25, 15, 0, 0, 6, 0), env=PAD_ENV, chorus=FAST_CHORUS),
    T("Silk Pad", wave=(1, 0, 1, 1, 0, 0, 0), vcf=(1, 58, 10, 20, 0, 0, 6, 0), env=PAD_ENV, chorus=LUSH),
    T("Glow Pad", wave=(3, 0, 0, 0, 0, 80, 35), vcf=(1, 66, 30, 25, 0, 10, 6, 0), lfo=(50, 0),
      env=(92, 127, 99, 110, 99, 110, 92, 0), chorus=LUSH),

    # 61..68: strings and choirs
    T("Trance Str", dco=(1, 12, 0, 0, 0, 2), vcf=(2, 84, 0, 10, 0, 0, 6, 2), env=(64, 127, 80, 110, 92, 110, 76, 0),
      chorus=FAST_CHORUS, lfo=(98, 70)),
    T("Wide Str", dco=(1, 10, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 50, 70), vcf=(2, 80, 0, 10, 0, 0, 6, 2),
      env=(72, 127, 80, 110, 92, 110, 80, 0), chorus=FAST_CHORUS, lfo=(98, 70), vca=(100, 0, 0)),
    T("High Str", dco=(0, 12, 0, 0, 0, 2), vcf=(2, 90, 0, 10, 0, 0, 6, 2), env=(72, 127, 80, 110, 92, 110, 80, 0),
      chorus=FAST_CHORUS, lfo=(98, 70)),
    T("Deep Str", dco=(1, 10, 0, 0, 0, 2), wave=(0, 1, 0, 2, 0, 0, 0), vcf=(1, 70, 0, 10, 0, 0, 6, 2),
      env=(72, 127, 80, 110, 92, 110, 80, 0), chorus=FAST_CHORUS, lfo=(98, 70)),
    T("Trance Vox", dco=(1, 14, 0, 0, 0, 2), wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 72, 40, 10, 0, 6, 4, 0),
      env=(80, 127, 86, 110, 92, 110, 80, 0), chorus=FAST_CHORUS, lfo=(72, 0)),
    T("Vox Pad", dco=(1, 10, 0, 0, 0, 2), wave=(3, 2, 0, 0, 0, 40, 40), vcf=(1, 66, 50, 10, 0, 8, 4, 0),
      env=(86, 127, 92, 110, 99, 110, 86, 0), chorus=LUSH, lfo=(66, 0)),
    T("Str Bloom", dco=(1, 12, 0, 0, 0, 2), vcf=(2, 76, 10, 40, 0, 0, 6, 0), env=(96, 127, 100, 120, 100, 120, 80, 0),
      chorus=FAST_CHORUS, lfo=(98, 90)),
    T("Synth Pizz", wave=(0, 1, 0, 0, 0, 0, 0), vcf=(2, 60, 10, 60, 0, 0, 8, 0), env=(0, 127, 40, 0, 50, 0, 40, 6),
      chorus=FAST_CHORUS),

    # 71..78: acid lines
    T("Acid Arp", dco=(2, 0, 0, 0, 0, 2), vcf=(0, 42, 96, 90, 0, 0, 6, 0), env=(0, 127, 50, 0, 60, 0, 23, 0),
      vca=(127, 1, 0)),
    T("Acid Sq", dco=(2, 0, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(0, 42, 96, 90, 0, 0, 6, 0),
      env=(0, 127, 50, 0, 60, 0, 23, 0), vca=(127, 1, 0)),
    T("Squeak", dco=(2, 0, 0, 0, 0, 2), vcf=(0, 40, 110, 100, 0, 0, 6, 0), env=(0, 127, 45, 0, 52, 0, 23, 0),
      vca=(127, 1, 0)),
    T("Acid Top", vcf=(1, 44, 110, 80, 0, 0, 8, 0), env=(0, 127, 48, 0, 57, 0, 23, 0), vca=(127, 1, 0)),
    T("Acid Sweep", dco=(2, 0, 0, 0, 0, 2), vcf=(0, 50, 92, 30, 0, 50, 6, 0), lfo=(52, 0),
      env=(0, 127, 50, 0, 60, 0, 23, 0), vca=(127, 1, 0)),
    T("Acid Sub", dco=(2, 0, 0, 0, 0, 2), wave=(0, 1, 0, 2, 0, 0, 0), vcf=(0, 44, 90, 80, 0, 0, 6, 0),
      env=(0, 127, 50, 0, 60, 0, 23, 0), vca=(127, 1, 0)),
    T("Acid Velo", dco=(2, 0, 0, 0, 0, 2), vcf=(0, 46, 92, 100, 2, 0, 6, 0), env=(0, 127, 50, 0, 60, 0, 23, 0),
      vca=(127, 3, 0)),
    T("Acid Buzz", dco=(2, 0, 0, 0, 0, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(0, 46, 92, 85, 0, 0, 6, 0),
      env=(0, 127, 50, 0, 60, 0, 23, 0), vca=(127, 1, 0)),

    # 81..88: risers, sweeps and effects
    T("White Rise", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 20, 60, 110, 0, 0, 0, 0), env=(98, 127, 0, 127, 0, 127, 64, 0),
      vca=ORGAN_VCA),
    T("Pitch Up", dco=(1, 0, 90, 0, 0, 2), wave=(0, 1, 0, 0, 1, 0, 0), vcf=(1, 60, 30, 40, 0, 0, 8, 0),
      env=(100, 127, 0, 127, 0, 127, 64, 0), vca=ORGAN_VCA, chorus=LUSH),
    T("Pitch Drop", dco=(1, 0, 90, 0, 0, 2), wave=(0, 1, 0, 0, 0, 0, 0), vcf=(1, 60, 30, 40, 0, 0, 8, 0),
      env=(0, 127, 92, 0, 92, 0, 64, 0), vca=ORGAN_VCA, chorus=LUSH),
    T("Down Sweep", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 40, 70, 80, 0, 0, 0, 0), env=(0, 127, 95, 0, 95, 0, 72, 0),
      vca=ORGAN_VCA),
    T("Impact", dco=(2, 0, 40, 0, 0, 2), wave=(1, 0, 1, 3, 2, 0, 0), vcf=(0, 60, 10, 50, 0, 0, 0, 0),
      env=(0, 127, 80, 0, 86, 0, 80, 0), vca=(124, 0, 0)),
    T("Zap Drop", dco=(1, 0, 110, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 90, 10, 0, 0, 0, 8, 0),
      env=(0, 127, 52, 0, 52, 0, 40, 0), vca=(110, 1, 0)),
    T("Tension", dco=(1, 0, 0, 0, 0, 2), wave=(3, 3, 0, 0, 0, 100, 110), vcf=(1, 50, 50, 60, 0, 0, 8, 0),
      env=(100, 127, 0, 127, 0, 127, 72, 0), vca=(96, 1, 0), chorus=(1, 127)),
    T("Wash", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 76, 40, 0, 0, 60, 0, 0), lfo=(36, 0),
      env=(92, 127, 99, 127, 0, 127, 99, 0)),
]
