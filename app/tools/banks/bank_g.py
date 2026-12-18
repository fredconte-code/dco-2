# Copyright (c) 2026 Conte Audio Lab
"""Bank G: NIGHT SCORE. Film and television scores of the 1980s: pulsing bass ostinatos, synth brass and fanfares,
string machines, eerie pads and drones, bells in the dark, chase leads, tension stabs and sound effects. Eight
families of eight, numbered as the panel's 11..88."""
from __future__ import annotations

from tone_kit import FAST_CHORUS, LUSH, ORGAN_VCA, VIBRATO, T

TITLE = "NIGHT SCORE"
THEME = ("Film and television scores of the 1980s: pulsing bass ostinatos, synth brass and fanfares, string "
         "machines, eerie pads and drones, bells in the dark, chase leads, tension stabs and sound effects.")

BASS = (2, 0, 0, 0, 0, 2)                # 16', no modulation
SLOW_WOBBLE = (40, 0)                    # 0.33 Hz, from the first moment

TONES = [
    # 11..18: pulsing bass ostinatos
    T("Dark Pulse", dco=BASS, wave=(1, 1, 1, 2, 0, 0, 0), vcf=(0, 48, 30, 60, 0, 0, 6, 0),
      env=(0, 127, 52, 30, 65, 20, 29, 0), vca=(120, 0, 0)),
    T("Ostinato", dco=BASS, wave=(0, 1, 0, 3, 0, 0, 0), vcf=(1, 44, 45, 70, 0, 0, 6, 0),
      env=(0, 127, 48, 0, 57, 0, 23, 0), vca=(120, 1, 0)),
    T("Tick Bass", dco=BASS, wave=(1, 0, 0, 3, 0, 0, 0), vcf=(1, 56, 20, 50, 0, 0, 6, 0),
      env=(0, 127, 40, 0, 48, 0, 20, 0), vca=(127, 0, 0)),
    T("Motor Bass", dco=BASS, wave=(3, 1, 0, 3, 0, 60, 90), vcf=(1, 56, 20, 40, 0, 0, 6, 0),
      env=(0, 127, 57, 60, 73, 50, 29, 0), vca=(127, 0, 0)),
    T("Heart Pump", dco=(2, 0, 40, 0, 0, 2), wave=(1, 0, 0, 3, 0, 0, 0), vcf=(0, 50, 0, 40, 0, 0, 6, 0),
      env=(0, 127, 40, 0, 48, 0, 30, 0), vca=(124, 0, 0)),
    T("Stalker", dco=BASS, wave=(0, 2, 0, 2, 0, 0, 0), vcf=(1, 46, 45, 64, 0, 0, 6, 0),
      env=(0, 127, 57, 20, 73, 10, 29, 0), vca=(127, 1, 0)),
    T("Undertow", dco=BASS, wave=(0, 1, 1, 3, 0, 0, 0), vcf=(0, 40, 20, 30, 0, 10, 6, 0), lfo=SLOW_WOBBLE,
      env=(5, 127, 65, 90, 80, 90, 40, 0), vca=(120, 0, 0)),
    T("Grit Line", dco=BASS, wave=(0, 4, 0, 3, 0, 0, 0), vcf=(1, 60, 40, 60, 0, 0, 6, 0),
      env=(0, 127, 52, 10, 65, 0, 23, 0), vca=(127, 0, 0)),

    # 21..28: synth brass and fanfares
    T("Fanfare", dco=(1, 16, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 60, 20, 64, 0, 0, 8, 4),
      env=(20, 127, 57, 100, 80, 96, 45, 0), chorus=(1, 90), lfo=VIBRATO, vca=(100, 0, 0)),
    T("Hero Brass", dco=(1, 18, 0, 0, 0, 2), wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 56, 25, 70, 0, 0, 6, 4),
      env=(34, 127, 65, 96, 86, 90, 52, 0), chorus=LUSH, lfo=VIBRATO),
    T("Low Horns", dco=(2, 12, 0, 0, 0, 2), wave=(0, 1, 0, 2, 0, 0, 0), vcf=(0, 52, 15, 60, 0, 0, 6, 4),
      env=(40, 127, 65, 100, 86, 96, 52, 0), lfo=VIBRATO, vca=(120, 0, 0)),
    T("Scoop Brs", dco=(1, 0, 20, 1, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 72, 15, 30, 0, 0, 8, 4),
      env=(0, 127, 48, 0, 57, 0, 40, 0), chorus=LUSH, vca=(100, 1, 0)),
    T("Herald", dco=(1, 20, 0, 0, 0, 2), wave=(2, 1, 0, 0, 0, 0, 0), vcf=(1, 64, 20, 60, 0, 0, 8, 4),
      env=(10, 127, 52, 100, 80, 96, 45, 0), lfo=VIBRATO),
    T("Brass Lift", dco=(1, 12, 0, 0, 0, 2), vcf=(1, 50, 15, 60, 0, 0, 6, 0),
      env=(80, 127, 86, 110, 92, 110, 65, 0), chorus=LUSH, lfo=VIBRATO),
    T("Dark Horns", wave=(3, 1, 0, 0, 0, 50, 40), vcf=(1, 50, 10, 50, 0, 0, 6, 2),
      env=(40, 127, 73, 100, 86, 100, 57, 0), chorus=LUSH),
    T("Dusk Brass", dco=(1, 12, 0, 0, 0, 2), vcf=(2, 54, 10, 50, 2, 0, 6, 4), env=(48, 127, 73, 100, 86, 100, 57, 0),
      chorus=(1, 70), lfo=(96, 80)),

    # 31..38: string machines
    T("String Box", dco=(1, 10, 0, 0, 0, 2), vcf=(2, 86, 0, 0, 0, 0, 6, 0), env=(48, 127, 80, 110, 92, 110, 72, 0),
      chorus=FAST_CHORUS, lfo=(98, 70)),
    T("Octave Str", dco=(1, 10, 0, 0, 0, 2), wave=(0, 1, 0, 2, 0, 0, 0), vcf=(2, 80, 0, 0, 0, 0, 6, 0),
      env=(56, 127, 80, 110, 92, 110, 72, 0), chorus=FAST_CHORUS, lfo=(98, 70)),
    T("High Bows", dco=(0, 10, 0, 0, 0, 2), vcf=(3, 96, 0, 0, 0, 0, 6, 0), env=(56, 127, 80, 110, 92, 110, 76, 0),
      chorus=FAST_CHORUS, lfo=(98, 70)),
    T("Slow Bows", dco=(1, 10, 0, 0, 0, 2), vcf=(2, 76, 0, 10, 0, 0, 6, 0), env=(92, 127, 92, 110, 99, 110, 86, 0),
      chorus=FAST_CHORUS, lfo=(96, 90)),
    T("Tremolando", dco=(1, 8, 0, 0, 0, 2), vcf=(2, 74, 0, 0, 0, 40, 6, 0), env=(40, 127, 80, 110, 92, 110, 72, 0),
      chorus=FAST_CHORUS, lfo=(108, 0)),
    T("Cello Haze", dco=(2, 8, 0, 0, 0, 2), vcf=(1, 76, 0, 10, 0, 0, 6, 0), env=(64, 127, 80, 110, 92, 110, 76, 0),
      chorus=FAST_CHORUS, lfo=(96, 80), vca=(127, 0, 0)),
    T("Silk Str", dco=(1, 8, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 40, 60), vcf=(2, 82, 0, 0, 0, 0, 6, 0),
      env=(64, 127, 86, 110, 92, 110, 80, 0), chorus=LUSH, lfo=(96, 80)),
    T("Bow Swell", dco=(1, 10, 0, 0, 0, 2), vcf=(2, 60, 10, 40, 0, 0, 6, 0), env=(86, 127, 99, 90, 99, 90, 80, 0),
      chorus=FAST_CHORUS, lfo=(96, 90)),

    # 41..48: eerie pads and drones
    T("Fog Bank", wave=(3, 0, 0, 0, 1, 60, 30), vcf=(1, 70, 20, 10, 0, 10, 6, 0), lfo=SLOW_WOBBLE,
      env=(92, 127, 99, 110, 99, 110, 92, 0), chorus=LUSH),
    T("Cold Room", wave=(0, 2, 0, 0, 0, 0, 0), vcf=(1, 64, 60, 0, 0, 30, 6, 0), lfo=(30, 0),
      env=(86, 127, 92, 110, 99, 110, 86, 0), chorus=(1, 60)),
    T("Dark Hum", dco=(3, 0, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(0, 56, 30, 0, 0, 20, 4, 0), lfo=(25, 0),
      env=(80, 127, 86, 127, 0, 127, 80, 0), vca=(120, 0, 0)),
    T("Ghost Pad", dco=(1, 20, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(2, 76, 70, 0, 0, 0, 6, 0), lfo=(50, 0),
      env=(86, 127, 92, 110, 99, 110, 86, 0), chorus=LUSH),
    T("Abyss", dco=(3, 0, 0, 0, 0, 2), wave=(0, 1, 0, 0, 0, 0, 0), vcf=(0, 44, 50, 20, 0, 20, 4, 0), lfo=(20, 0),
      env=(72, 127, 86, 127, 0, 127, 86, 0), vca=(124, 0, 0)),
    T("Vigil", wave=(3, 0, 0, 0, 0, 80, 35), vcf=(1, 70, 10, 10, 0, 0, 6, 0), env=(99, 127, 99, 110, 99, 110, 92, 0),
      chorus=LUSH, vca=(122, 0, 0)),
    T("Black Ice", dco=(1, 6, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(3, 90, 60, 0, 0, 0, 8, 0),
      lfo=(60, 0), env=(80, 127, 92, 110, 99, 110, 92, 0), chorus=(1, 50)),
    T("Dread", vcf=(1, 36, 70, 70, 0, 0, 6, 0), env=(90, 127, 99, 127, 0, 127, 92, 0), chorus=LUSH,
      vca=(127, 0, 0)),

    # 51..58: bells in the dark
    T("Night Bell", dco=(0, 0, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(2, 100, 40, 0, 0, 0, 8, 0),
      env=(0, 127, 86, 0, 99, 0, 92, 4), chorus=(1, 60)),
    T("Night Box", dco=(0, 0, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 96, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 73, 0, 80, 0, 73, 6), chorus=(1, 90)),
    T("Toll", wave=(2, 5, 0, 0, 0, 0, 0), vcf=(2, 96, 30, 0, 0, 0, 8, 0), env=(0, 127, 99, 0, 104, 0, 99, 2),
      chorus=(1, 50)),
    T("Frost Bell", dco=(0, 0, 0, 0, 0, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(3, 110, 20, 0, 0, 0, 8, 0),
      env=(0, 127, 80, 0, 92, 0, 86, 4), chorus=FAST_CHORUS),
    T("Glass Drop", dco=(0, 0, 15, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(2, 100, 20, 0, 0, 0, 8, 0),
      env=(0, 127, 73, 0, 86, 0, 73, 4), chorus=(1, 60)),
    T("Bell Pad", wave=(2, 4, 0, 0, 0, 0, 0), vcf=(1, 90, 10, 30, 0, 0, 8, 0), env=(0, 127, 80, 60, 92, 80, 86, 0),
      chorus=LUSH),
    T("Warped Box", dco=(0, 20, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 90, 0, 0, 0, 0, 8, 0), lfo=(70, 0),
      env=(0, 127, 73, 0, 80, 0, 73, 6), chorus=LUSH),
    T("Dark Chime", wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 70, 60, 20, 0, 0, 8, 0), env=(0, 127, 86, 0, 99, 0, 92, 4),
      chorus=(1, 60)),

    # 61..68: chase leads
    T("Chase", dco=(1, 24, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 86, 20, 20, 0, 0, 8, 2),
      env=(0, 127, 57, 110, 80, 100, 40, 0), lfo=(100, 64)),
    T("Pursuit", dco=(1, 24, 0, 0, 0, 2), wave=(3, 0, 1, 1, 0, 60, 100), vcf=(1, 82, 15, 20, 0, 0, 8, 2),
      env=(0, 127, 57, 110, 80, 100, 40, 0), lfo=(100, 64), chorus=(1, 100)),
    T("Getaway", dco=(1, 22, 0, 0, 0, 2), wave=(0, 4, 0, 0, 0, 0, 0), vcf=(1, 80, 30, 30, 0, 0, 8, 2),
      env=(0, 127, 57, 110, 80, 100, 40, 0), lfo=(100, 64)),
    T("Neon Lead", dco=(1, 26, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 76, 10, 30, 0, 0, 8, 2),
      env=(0, 127, 57, 110, 80, 100, 45, 0), lfo=(100, 64), chorus=LUSH),
    T("Squeal", dco=(1, 24, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 72, 70, 40, 0, 0, 8, 4),
      env=(0, 127, 57, 100, 80, 90, 40, 0), lfo=(100, 64), vca=(127, 0, 0)),
    T("Wire Lead", dco=(1, 22, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(2, 100, 20, 0, 0, 0, 8, 0),
      env=(0, 127, 57, 110, 80, 110, 40, 0), lfo=(100, 64), vca=(120, 0, 0)),
    T("Fast Lane", dco=(1, 20, 0, 0, 0, 2), wave=(2, 1, 1, 2, 0, 0, 0), vcf=(1, 74, 30, 50, 0, 0, 8, 2),
      env=(0, 127, 52, 90, 73, 80, 40, 0), lfo=(104, 50), chorus=(1, 100)),
    T("Hollow Run", dco=(1, 26, 0, 0, 0, 2), wave=(0, 2, 0, 1, 0, 0, 0), vcf=(1, 78, 20, 20, 0, 0, 8, 2),
      env=(10, 127, 57, 110, 80, 110, 45, 0), lfo=(98, 60)),

    # 71..78: tension stabs and hits
    T("Shock Hit", wave=(1, 1, 0, 0, 2, 0, 0), vcf=(1, 60, 30, 70, 0, 0, 8, 0), env=(0, 127, 57, 0, 65, 0, 45, 0),
      chorus=LUSH),
    T("Jolt", wave=(0, 1, 1, 2, 0, 0, 0), vcf=(1, 56, 20, 70, 2, 0, 8, 0), env=(0, 127, 48, 0, 57, 0, 40, 0),
      chorus=(1, 100), vca=(110, 2, 0)),
    T("Stinger", dco=(0, 0, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(3, 90, 30, 30, 0, 0, 8, 0),
      env=(0, 127, 57, 0, 65, 0, 45, 0), chorus=FAST_CHORUS),
    T("Low Boom", dco=(2, 0, 64, 0, 0, 2), wave=(1, 1, 0, 0, 2, 0, 0), vcf=(0, 56, 20, 50, 0, 0, 6, 0),
      env=(0, 127, 73, 0, 86, 0, 73, 0), vca=(124, 0, 0)),
    T("Dread Stab", wave=(0, 2, 0, 0, 0, 0, 0), vcf=(1, 50, 80, 60, 0, 0, 8, 0), env=(0, 127, 65, 0, 80, 0, 57, 0),
      chorus=LUSH, vca=(120, 0, 0)),
    T("Swell Cut", wave=(1, 1, 0, 0, 1, 0, 0), vcf=(1, 50, 30, 60, 0, 0, 8, 0), env=(72, 127, 40, 0, 40, 0, 20, 0),
      chorus=LUSH),
    T("Snap Hit", wave=(2, 0, 0, 0, 2, 0, 0), vcf=(2, 80, 40, 40, 0, 0, 8, 0), env=(0, 127, 34, 0, 45, 0, 34, 0)),
    T("Tension Up", dco=(1, 0, 64, 0, 0, 2), wave=(1, 1, 0, 0, 1, 0, 0), vcf=(1, 46, 50, 80, 0, 0, 8, 0),
      env=(100, 127, 100, 127, 0, 127, 40, 0), chorus=LUSH, vca=(127, 0, 0)),

    # 81..88: sound effects
    T("Raid Siren", dco=(1, 110, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 90, 0, 0, 0, 0, 8, 0), lfo=(45, 0),
      vca=ORGAN_VCA),
    T("Patrol Car", dco=(1, 80, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 96, 0, 0, 0, 0, 8, 0), lfo=(70, 0),
      vca=ORGAN_VCA),
    T("Storm Wind", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 80, 90, 0, 0, 70, 0, 0), lfo=(35, 0),
      env=(80, 127, 92, 127, 0, 127, 92, 0), vca=(127, 0, 0)),
    T("Sci Sweep", vcf=(1, 30, 100, 100, 0, 0, 8, 0), env=(80, 127, 90, 0, 90, 0, 60, 0), vca=(120, 1, 0)),
    T("Teleport", dco=(1, 40, 90, 0, 0, 2), wave=(3, 0, 0, 0, 0, 60, 100), vcf=(1, 90, 20, 0, 0, 0, 8, 0),
      lfo=(120, 0), env=(72, 127, 72, 0, 80, 0, 60, 0), vca=(110, 1, 0), chorus=(1, 127)),
    T("Sonar", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 80, 120, 0, 0, 0, 8, 0), env=(0, 127, 92, 0, 99, 0, 92, 0),
      chorus=(1, 40), vca=(120, 0, 0)),
    T("Heli", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(0, 50, 40, 0, 0, 90, 0, 0), lfo=(100, 0), vca=(127, 1, 0)),
    T("Rumble", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(0, 40, 30, 30, 0, 0, 0, 0), env=(10, 127, 92, 0, 104, 0, 99, 0),
      vca=(127, 0, 0)),
]
