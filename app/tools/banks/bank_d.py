# Copyright (c) 2026 Conte Audio Lab
"""Bank D: SYNTH POP. The synth-pop and new wave of the 1980s: bright polysynth chords and brass, stabs, sequenced
and octave basses, thin and fat leads, string machines and choirs, bells, marimba and plucked keys, and electronic
drum-like hits. Eight families of eight, numbered as the panel's 11..88."""
from __future__ import annotations

from tone_kit import FAST_CHORUS, LUSH, VIBRATO, T

TITLE = "SYNTH POP"
THEME = ("The synth-pop and new wave of the 1980s: bright polysynth chords and brass, stabs, sequenced and octave "
         "basses, thin and fat leads, string machines and choirs, bells, marimba and plucked keys, and electronic "
         "drum-like hits.")

BASS = (2, 0, 0, 0, 0, 2)                # 16', no vibrato
HIGH = (0, 0, 0, 0, 0, 2)                # 4', no vibrato

TONES = [
    # 11..18: polysynth chords
    T("Neon Poly", wave=(2, 1, 0, 0, 0, 0, 0), vcf=(1, 76, 12, 40, 0, 0, 8, 0), env=(0, 127, 70, 96, 84, 90, 60, 0),
      chorus=LUSH, vca=(100, 0, 0)),
    T("Pop Chord", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 66, 15, 55, 2, 0, 8, 2), env=(0, 127, 65, 80, 84, 70, 57, 0),
      chorus=FAST_CHORUS, vca=(96, 0, 0)),
    T("Hollow Ply", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 84, 8, 20, 0, 0, 8, 0), env=(2, 127, 73, 100, 86, 100, 61, 0),
      chorus=LUSH, vca=(96, 0, 0)),
    T("Wide PWM", wave=(3, 1, 0, 0, 0, 64, 64), vcf=(1, 78, 8, 24, 0, 0, 8, 0), env=(4, 127, 73, 100, 86, 100, 64, 0),
      chorus=LUSH, vca=(96, 0, 0)),
    T("Mellow Ply", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 60, 5, 30, 0, 0, 8, 0), env=(10, 127, 73, 100, 86, 100, 64, 0),
      chorus=LUSH),
    T("Glass Ply", wave=(2, 4, 0, 0, 0, 0, 0), vcf=(2, 92, 5, 10, 0, 0, 8, 0), env=(0, 127, 80, 96, 90, 96, 64, 0),
      chorus=(1, 90)),
    T("Pluck Poly", vcf=(1, 52, 20, 70, 0, 0, 8, 0), env=(0, 127, 57, 30, 73, 20, 57, 0), vca=(110, 1, 0),
      chorus=LUSH),
    T("Rise Poly", wave=(3, 1, 0, 0, 0, 50, 50), vcf=(1, 44, 15, 60, 0, 0, 8, 0),
      env=(86, 127, 90, 110, 96, 110, 72, 0), chorus=LUSH, vca=(92, 1, 0)),

    # 21..28: synth brass
    T("Pop Brass", dco=(1, 12, 0, 0, 0, 2), vcf=(1, 54, 12, 72, 0, 0, 7, 4), env=(30, 127, 60, 100, 80, 92, 48, 0),
      chorus=LUSH, lfo=VIBRATO, vca=(122, 0, 4)),
    T("Bold Brass", dco=(1, 12, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 52, 18, 76, 0, 0, 7, 4),
      env=(26, 127, 56, 100, 80, 92, 45, 0), chorus=(1, 90), lfo=VIBRATO, vca=(90, 0, 4)),
    T("Brass Rise", vcf=(1, 44, 15, 70, 0, 0, 7, 0), env=(80, 127, 86, 110, 92, 110, 57, 0), chorus=LUSH,
      vca=(110, 1, 0)),
    T("Brs Punch", vcf=(1, 52, 20, 80, 2, 0, 7, 0), env=(20, 127, 52, 64, 70, 56, 40, 0), vca=(124, 2, 0),
      chorus=LUSH),
    T("Horn Stack", dco=(1, 10, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 30, 0), vcf=(1, 56, 10, 60, 0, 0, 7, 2),
      env=(38, 127, 64, 100, 84, 96, 50, 0), chorus=LUSH, lfo=VIBRATO, vca=(96, 0, 0)),
    T("Mellow Brs", dco=(1, 10, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 48, 5, 50, 0, 0, 6, 4),
      env=(45, 127, 70, 100, 86, 100, 57, 0), chorus=LUSH, lfo=VIBRATO, vca=(90, 0, 4)),
    T("Bright Brs", dco=(1, 12, 0, 0, 0, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(1, 62, 20, 70, 0, 0, 8, 4),
      env=(24, 127, 56, 100, 80, 90, 45, 0), chorus=FAST_CHORUS, lfo=VIBRATO),
    T("Low Brass", dco=(2, 10, 0, 0, 0, 2), wave=(0, 1, 1, 2, 0, 0, 0), vcf=(1, 54, 15, 70, 0, 0, 6, 4),
      env=(34, 127, 60, 100, 80, 92, 48, 0), lfo=VIBRATO, vca=(124, 0, 4)),

    # 31..38: stabs
    T("Big Stab", wave=(1, 1, 1, 2, 0, 0, 0), vcf=(1, 58, 20, 70, 0, 0, 8, 0), env=(0, 127, 57, 0, 64, 0, 45, 0),
      chorus=LUSH),
    T("Brass Stab", vcf=(1, 52, 18, 80, 0, 0, 8, 0), env=(10, 127, 57, 0, 64, 0, 40, 0), chorus=LUSH),
    T("PWM Stab", wave=(3, 0, 0, 0, 0, 70, 90), vcf=(1, 64, 10, 50, 0, 0, 8, 0), env=(0, 127, 55, 0, 62, 0, 40, 0),
      chorus=FAST_CHORUS),
    T("Reso Jab", vcf=(1, 50, 70, 70, 0, 0, 8, 0), env=(0, 127, 52, 0, 60, 0, 38, 0), vca=(124, 0, 0)),
    T("Hollow Pop", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 70, 30, 50, 0, 0, 8, 0), env=(0, 127, 50, 0, 58, 0, 38, 0),
      chorus=LUSH),
    T("Noise Stab", wave=(0, 1, 0, 0, 2, 0, 0), vcf=(1, 62, 30, 60, 0, 0, 8, 0), env=(0, 127, 48, 0, 56, 0, 38, 0)),
    T("Velo Hit", vcf=(1, 54, 20, 80, 2, 0, 8, 6), env=(0, 127, 55, 0, 62, 0, 40, 0), vca=(110, 2, 0),
      chorus=LUSH),
    T("Dip Stab", dco=(1, 0, 30, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 60, 20, 60, 0, 0, 8, 0),
      env=(0, 127, 50, 0, 58, 0, 40, 0)),

    # 41..48: sequenced and octave basses
    T("Seq Bass", dco=BASS, wave=(2, 1, 0, 0, 0, 0, 0), vcf=(1, 56, 30, 60, 0, 0, 6, 0),
      env=(0, 127, 50, 30, 64, 20, 30, 0), vca=(127, 1, 0)),
    T("Octave Bs", dco=BASS, wave=(0, 1, 0, 3, 0, 0, 0), vcf=(1, 54, 15, 50, 0, 0, 6, 0),
      env=(0, 127, 57, 60, 73, 50, 30, 0), vca=(116, 1, 0)),
    T("Narrow Bs", dco=BASS, wave=(2, 0, 1, 2, 0, 0, 0), vcf=(1, 56, 20, 40, 0, 0, 6, 0),
      env=(0, 127, 60, 70, 80, 60, 30, 0), vca=(118, 1, 0)),
    T("Pump Bass", dco=BASS, wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 46, 50, 80, 0, 0, 6, 0),
      env=(0, 127, 45, 0, 57, 0, 25, 0), vca=(127, 1, 0)),
    T("Square Bs", dco=BASS, wave=(1, 0, 0, 3, 0, 0, 0), vcf=(1, 50, 10, 40, 0, 0, 6, 0),
      env=(0, 127, 60, 70, 80, 60, 30, 0), vca=(118, 1, 0)),
    T("Zap Bass", dco=(2, 0, 24, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 56, 30, 40, 0, 0, 6, 0),
      env=(0, 127, 40, 0, 50, 0, 30, 0), vca=(116, 1, 0)),
    T("Click Bass", dco=BASS, wave=(0, 1, 0, 2, 1, 0, 0), vcf=(1, 48, 30, 70, 0, 0, 6, 0),
      env=(0, 127, 38, 30, 57, 20, 30, 0), vca=(118, 1, 0)),
    T("Round Bass", dco=BASS, wave=(0, 2, 0, 2, 0, 0, 0), vcf=(1, 52, 25, 40, 0, 0, 6, 0),
      env=(0, 127, 60, 60, 80, 50, 30, 0), vca=(118, 1, 0)),

    # 51..58: thin and fat leads
    T("Thin Lead", dco=(1, 26, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(2, 90, 5, 10, 0, 0, 8, 0),
      env=(0, 127, 57, 110, 80, 110, 45, 0), lfo=VIBRATO),
    T("Thick Lead", dco=(1, 22, 0, 0, 0, 2), wave=(1, 1, 0, 3, 0, 0, 0), vcf=(1, 74, 20, 40, 0, 0, 8, 2),
      env=(0, 127, 60, 100, 80, 96, 45, 0), chorus=(1, 100), lfo=VIBRATO, vca=(96, 0, 0)),
    T("Pipe Lead", dco=(1, 24, 0, 0, 0, 2), wave=(1, 0, 0, 0, 1, 0, 0), vcf=(1, 62, 5, 10, 0, 0, 8, 0),
      env=(30, 127, 60, 110, 80, 110, 50, 0), lfo=(98, 50)),
    T("Chirp Lead", dco=(1, 20, 20, 0, 0, 2), wave=(3, 1, 0, 0, 0, 40, 0), vcf=(1, 82, 15, 0, 0, 0, 8, 0),
      env=(0, 127, 30, 0, 40, 0, 30, 0), vca=(100, 1, 0), lfo=VIBRATO),
    T("Buzz Lead", dco=(1, 24, 0, 0, 0, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(1, 80, 30, 30, 0, 0, 8, 2),
      env=(0, 127, 57, 110, 80, 100, 45, 0), lfo=VIBRATO, vca=(120, 0, 0)),
    T("Wah Lead", dco=(1, 20, 0, 0, 0, 2), vcf=(1, 48, 60, 70, 0, 0, 8, 0), env=(56, 127, 73, 64, 80, 50, 45, 0),
      vca=(120, 1, 0), lfo=VIBRATO),
    T("Vox Lead", dco=(1, 24, 0, 0, 0, 2), wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 66, 70, 10, 0, 0, 8, 0),
      env=(10, 127, 60, 110, 80, 110, 50, 0), lfo=VIBRATO),
    T("Pulse Solo", dco=(1, 20, 0, 0, 0, 2), wave=(3, 0, 0, 0, 0, 40, 100), vcf=(1, 78, 10, 20, 0, 0, 8, 2),
      env=(0, 127, 57, 110, 80, 100, 45, 0), chorus=(1, 90), lfo=VIBRATO),

    # 61..68: string machines and choirs
    T("Ensemble", dco=(1, 8, 0, 0, 0, 2), vcf=(2, 88, 0, 6, 0, 0, 6, 0), env=(64, 127, 80, 110, 90, 110, 72, 0),
      chorus=FAST_CHORUS, lfo=(98, 60)),
    T("Bright Ens", dco=(1, 8, 0, 0, 0, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(2, 96, 0, 0, 0, 0, 8, 0),
      env=(56, 127, 80, 110, 90, 110, 72, 0), chorus=(1, 120), lfo=(98, 60)),
    T("Thin Str", dco=(1, 8, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(3, 90, 0, 0, 0, 0, 8, 0),
      env=(64, 127, 80, 110, 90, 110, 72, 0), chorus=FAST_CHORUS, lfo=(98, 60)),
    T("Pulse Str", wave=(3, 0, 0, 0, 0, 60, 80), vcf=(2, 80, 0, 10, 0, 0, 6, 0), env=(64, 127, 80, 110, 90, 110, 72, 0),
      chorus=FAST_CHORUS),
    T("Cello Ens", dco=(2, 8, 0, 0, 0, 2), wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 70, 0, 10, 0, 0, 6, 0),
      env=(70, 127, 80, 110, 90, 110, 72, 0), chorus=FAST_CHORUS, lfo=(98, 60)),
    T("Aah Choir", dco=(1, 10, 0, 0, 0, 2), wave=(0, 1, 0, 0, 0, 0, 0), vcf=(1, 76, 40, 10, 0, 8, 4, 0),
      env=(80, 127, 86, 110, 92, 110, 80, 0), chorus=FAST_CHORUS, lfo=(70, 0), vca=(120, 0, 0)),
    T("Ooh Choir", dco=(1, 10, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 60, 50, 6, 0, 4, 4, 0),
      env=(86, 127, 86, 110, 92, 110, 80, 0), chorus=FAST_CHORUS, lfo=(72, 0)),
    T("Breath Vox", dco=(1, 10, 0, 0, 0, 2), wave=(2, 2, 0, 0, 1, 0, 0), vcf=(1, 70, 40, 10, 0, 6, 4, 0),
      env=(86, 127, 86, 110, 92, 110, 80, 0), chorus=FAST_CHORUS, lfo=(68, 0)),

    # 71..78: bells, marimba and plucked keys
    T("Pop Bell", dco=HIGH, wave=(1, 5, 0, 0, 0, 0, 0), vcf=(2, 104, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 82, 0, 96, 0, 86, 4), chorus=(1, 70)),
    T("Tine Bell", dco=HIGH, wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 90, 20, 20, 0, 0, 8, 0),
      env=(0, 127, 78, 0, 92, 0, 80, 6), chorus=LUSH),
    T("Wood Mrmb", dco=HIGH, wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 58, 10, 50, 0, 0, 8, 0),
      env=(0, 127, 40, 0, 56, 0, 40, 8)),
    T("Xylo Synth", dco=HIGH, wave=(2, 0, 0, 0, 0, 0, 0), vcf=(2, 80, 0, 40, 0, 0, 8, 0),
      env=(0, 127, 34, 0, 48, 0, 34, 8)),
    T("Music Box", dco=HIGH, wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 100, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 70, 0, 86, 0, 70, 4), chorus=(1, 60)),
    T("Pluck Keys", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 56, 15, 70, 2, 0, 8, 0), env=(0, 127, 60, 0, 80, 0, 57, 6),
      vca=(110, 2, 0), chorus=LUSH),
    T("Pizz Synth", vcf=(1, 60, 10, 50, 0, 0, 8, 0), env=(0, 127, 34, 0, 48, 0, 34, 4), chorus=LUSH),
    T("Chime Keys", wave=(3, 4, 0, 0, 0, 90, 0), vcf=(1, 96, 0, 0, 0, 0, 8, 0), env=(0, 127, 80, 20, 92, 10, 72, 4),
      chorus=FAST_CHORUS),

    # 81..88: electronic drum-like hits
    T("Syn Kick", dco=(2, 0, 90, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 70, 0, 50, 0, 0, 0, 0),
      env=(0, 127, 40, 0, 52, 0, 40, 0), vca=(127, 0, 0)),
    T("Syn Snare", dco=(1, 0, 30, 0, 0, 2), wave=(2, 0, 0, 0, 3, 0, 0), vcf=(2, 90, 0, 10, 0, 0, 0, 0),
      env=(0, 127, 45, 0, 56, 0, 45, 0)),
    T("Syn Tom Lo", dco=(2, 0, 40, 0, 0, 2), wave=(1, 0, 0, 0, 1, 0, 0), vcf=(1, 68, 20, 30, 0, 0, 4, 0),
      env=(0, 127, 60, 0, 72, 0, 60, 0), vca=(124, 0, 0)),
    T("Syn Tom Hi", dco=(1, 0, 40, 0, 0, 2), wave=(1, 0, 0, 0, 1, 0, 0), vcf=(1, 66, 20, 30, 0, 0, 4, 0),
      env=(0, 127, 57, 0, 70, 0, 57, 0)),
    T("Clap Noise", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(2, 84, 30, 10, 0, 0, 0, 0), env=(0, 127, 40, 0, 52, 0, 48, 0)),
    T("Tight Hat", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(3, 110, 0, 0, 0, 0, 0, 0), env=(0, 127, 20, 0, 30, 0, 20, 0)),
    T("Loose Hat", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(3, 108, 0, 0, 0, 0, 0, 0), env=(0, 127, 56, 0, 70, 0, 56, 0)),
    T("Zap Drum", dco=(1, 0, 100, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 90, 10, 0, 0, 0, 8, 0),
      env=(0, 127, 45, 0, 56, 0, 45, 0)),
]
