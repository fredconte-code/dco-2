# Copyright (c) 2026 Conte Audio Lab
"""Bank C: TECHNO. Detroit and Berlin techno: stabs and chords made for long cutoff and resonance sweeps, dub
chords with slow decays, rubbery and pulsing basses, acid lines, strings of the Detroit kind, bleeps, metallic and
noise percussion, drones and industrial hits. Eight families of eight, numbered as the panel's 11..88."""
from __future__ import annotations

from tone_kit import FAST_CHORUS, LUSH, ORGAN_VCA, T

PERC = (0, 127, 34, 0, 45, 0, 34, 0)     # a hit: up at once, gone in about a tenth of a second

TITLE = "TECHNO"
THEME = ("Detroit and Berlin techno: stabs and chords for long filter sweeps, dub chords with slow decays, "
         "rubbery and pulsing basses, acid lines, Detroit strings, bleeps, metallic and noise percussion, drones "
         "and industrial hits.")

TONES = [
    # 11..18: stabs and chords, short, to sweep with CUTOFF and RESONANCE
    T("Dark Stab", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 62, 40, 70, 0, 0, 8, 0), env=(0, 127, 52, 0, 61, 0, 40, 0),
      vca=(115, 2, 0), chorus=LUSH),
    T("Hollow Jab", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 70, 30, 60, 0, 0, 8, 0), env=(0, 127, 48, 0, 57, 0, 38, 0),
      vca=(115, 2, 0), chorus=LUSH),
    T("Reso Chord", vcf=(1, 58, 80, 60, 0, 0, 8, 0), env=(0, 127, 56, 0, 64, 0, 40, 0), vca=(127, 2, 0),
      chorus=LUSH),
    T("Gate Chord", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 52, 50, 80, 0, 0, 8, 0), env=(0, 127, 60, 20, 70, 10, 30, 0),
      vca=(90, 1, 0), chorus=LUSH),
    T("Buzz Stab", wave=(0, 4, 1, 1, 0, 0, 0), vcf=(1, 66, 45, 60, 0, 0, 8, 0), env=(0, 127, 50, 0, 60, 0, 38, 0),
      vca=(115, 2, 0), chorus=(1, 100)),
    T("PWM Hit", wave=(3, 0, 0, 0, 0, 60, 90), vcf=(1, 64, 35, 60, 0, 0, 8, 0), env=(0, 127, 52, 0, 61, 0, 40, 0),
      vca=(118, 2, 0), chorus=FAST_CHORUS),
    T("Velo Chord", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 50, 55, 90, 2, 0, 8, 6), env=(0, 127, 56, 0, 64, 0, 40, 0),
      vca=(115, 2, 4), chorus=LUSH),
    T("Thin Stab", wave=(2, 1, 0, 0, 0, 0, 0), vcf=(3, 80, 40, 40, 0, 0, 8, 0), env=(0, 127, 45, 0, 52, 0, 34, 0),
      vca=(120, 2, 0), chorus=FAST_CHORUS),

    # 21..28: dub chords, dark and slow to fade
    T("Dub Chord", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 52, 35, 50, 0, 0, 6, 0), env=(0, 127, 72, 50, 96, 0, 85, 0),
      vca=(115, 0, 0), chorus=LUSH),
    T("Deep Dub", wave=(0, 1, 0, 2, 0, 0, 0), vcf=(0, 46, 30, 45, 0, 0, 6, 0), env=(0, 127, 72, 50, 99, 0, 88, 0),
      vca=(108, 0, 0), chorus=LUSH),
    T("Dub Pulse", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 54, 40, 30, 0, 30, 6, 0), env=(0, 127, 86, 40, 96, 0, 85, 0),
      lfo=(78, 0), vca=(115, 0, 0), chorus=LUSH),
    T("Fog Chord", wave=(3, 1, 0, 0, 0, 60, 40), vcf=(1, 56, 25, 40, 0, 0, 6, 0), env=(20, 127, 86, 30, 96, 0, 90, 0),
      vca=(110, 0, 0), chorus=(1, 60)),
    T("Felt Chord", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 50, 20, 40, 0, 0, 6, 0), env=(0, 127, 72, 50, 96, 0, 85, 0),
      vca=(120, 0, 0), chorus=LUSH),
    T("Dub Bloom", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 80, 40, 50, 1, 0, 6, 0), env=(0, 127, 92, 0, 99, 0, 80, 0),
      vca=(100, 1, 0), chorus=LUSH),
    T("Smoke", wave=(0, 2, 0, 0, 0, 0, 0), vcf=(2, 58, 60, 45, 0, 0, 6, 0), env=(0, 127, 72, 50, 99, 0, 90, 0),
      vca=(120, 0, 0), chorus=(1, 70)),
    T("Cave Chord", wave=(2, 1, 0, 0, 0, 0, 0), vcf=(0, 44, 20, 40, 0, 0, 6, 0), env=(10, 127, 90, 20, 99, 0, 92, 0),
      vca=(118, 0, 0), chorus=LUSH),

    # 31..38: basses, rubbery and pulsing
    T("Rubber Sub", dco=(2, 0, 0, 0, 0, 2), wave=(3, 0, 1, 3, 0, 70, 0), vcf=(1, 44, 60, 70, 0, 0, 6, 0),
      env=(0, 127, 48, 20, 60, 10, 30, 0), vca=(127, 1, 0)),
    T("Throb Bass", dco=(2, 0, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 46, 50, 0, 0, 50, 6, 0),
      lfo=(78, 0), vca=(124, 1, 0)),
    T("Fall Bass", dco=(2, 0, 30, 0, 0, 2), wave=(1, 0, 1, 3, 0, 0, 0), vcf=(1, 50, 20, 50, 0, 0, 6, 0),
      env=(0, 127, 45, 30, 57, 20, 30, 0), vca=(124, 1, 0)),
    T("Dub Bass", dco=(2, 0, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(0, 40, 10, 20, 0, 0, 4, 0),
      env=(0, 127, 57, 90, 72, 80, 30, 0), vca=(127, 0, 0)),
    T("Growl Bass", dco=(2, 0, 0, 0, 0, 2), wave=(0, 4, 1, 2, 0, 0, 0), vcf=(1, 48, 45, 50, 0, 10, 6, 0),
      env=(0, 127, 57, 40, 70, 30, 30, 0), lfo=(70, 0), vca=(122, 1, 0)),
    T("Berlin Bs", dco=(2, 0, 0, 0, 0, 2), wave=(0, 2, 0, 3, 0, 0, 0), vcf=(0, 50, 30, 55, 0, 0, 6, 0),
      env=(0, 127, 52, 40, 64, 20, 30, 0), vca=(127, 1, 0)),
    T("Pulse Bass", dco=(2, 0, 0, 0, 0, 2), wave=(2, 0, 1, 3, 0, 0, 0), vcf=(1, 56, 40, 60, 0, 0, 6, 0),
      env=(0, 127, 45, 30, 56, 20, 30, 0), vca=(127, 1, 0)),
    T("Kick Bass", dco=(2, 0, 50, 0, 0, 2), wave=(1, 0, 1, 3, 0, 0, 0), vcf=(0, 44, 10, 40, 0, 0, 4, 0),
      env=(0, 127, 40, 30, 52, 20, 30, 0), vca=(96, 1, 0)),

    # 41..48: acid and sequence lines, resonant, for the filter knob
    T("Acid Loop", dco=(2, 0, 0, 0, 0, 2), wave=(0, 1, 0, 2, 0, 0, 0), vcf=(1, 44, 100, 80, 0, 0, 6, 0),
      env=(0, 127, 52, 0, 64, 0, 30, 0), vca=(127, 1, 0)),
    T("Acid Box", dco=(2, 0, 0, 0, 0, 2), wave=(1, 0, 0, 2, 0, 0, 0), vcf=(1, 44, 100, 75, 0, 0, 6, 0),
      env=(0, 127, 52, 0, 64, 0, 30, 0), vca=(127, 1, 0)),
    T("Gurgle", dco=(2, 0, 0, 0, 0, 2), wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 36, 112, 100, 0, 0, 6, 0), env=(0, 127, 48, 0, 60, 0, 30, 0),
      vca=(127, 1, 0)),
    T("Seq Pulse", wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 62, 70, 60, 0, 0, 8, 0), env=(0, 127, 45, 0, 52, 0, 34, 0),
      vca=(127, 2, 0)),
    T("Hollow Seq", wave=(0, 2, 0, 0, 0, 0, 0), vcf=(1, 60, 80, 60, 0, 0, 8, 0), env=(0, 127, 48, 0, 56, 0, 34, 0),
      vca=(127, 2, 0)),
    T("Ping Seq", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 68, 116, 30, 0, 0, 10, 0), env=(0, 127, 40, 0, 48, 0, 30, 0),
      vca=(127, 2, 0)),
    T("Rubber Seq", wave=(3, 0, 0, 0, 0, 80, 0), vcf=(1, 50, 90, 70, 0, 0, 8, 0), env=(0, 127, 50, 10, 60, 0, 30, 0),
      vca=(110, 1, 0)),
    T("Wet Line", wave=(0, 1, 0, 0, 0, 0, 0), vcf=(1, 46, 100, 70, 0, 0, 8, 0), env=(0, 127, 60, 0, 70, 0, 40, 0),
      vca=(110, 1, 0), chorus=LUSH),

    # 51..58: strings and pads of the Detroit kind
    T("Detroit", dco=(1, 12, 0, 0, 0, 2), vcf=(2, 80, 0, 10, 0, 0, 6, 0), env=(64, 127, 80, 110, 92, 110, 76, 0),
      chorus=FAST_CHORUS, lfo=(98, 70), vca=(110, 0, 0)),
    T("Night Str", dco=(1, 10, 0, 0, 0, 2), wave=(0, 1, 0, 0, 0, 0, 0), vcf=(1, 64, 10, 10, 0, 0, 6, 0),
      env=(80, 127, 86, 110, 96, 110, 86, 0), chorus=FAST_CHORUS, lfo=(96, 80), vca=(115, 0, 0)),
    T("Hi Strings", dco=(0, 12, 0, 0, 0, 2), vcf=(2, 86, 0, 10, 0, 0, 6, 0), env=(64, 127, 80, 110, 92, 110, 76, 0),
      chorus=FAST_CHORUS, lfo=(98, 70), vca=(110, 0, 0)),
    T("Str Rise", dco=(1, 10, 0, 0, 0, 2), vcf=(2, 50, 20, 50, 0, 0, 6, 0), env=(96, 127, 99, 100, 99, 100, 86, 0),
      chorus=FAST_CHORUS, lfo=(96, 90), vca=(120, 0, 0)),
    T("Robot Str", wave=(0, 4, 0, 0, 0, 0, 0), vcf=(2, 76, 10, 10, 0, 0, 6, 0), env=(56, 127, 80, 110, 92, 110, 76, 0),
      chorus=FAST_CHORUS, vca=(110, 0, 0)),
    T("Future Pad", wave=(3, 0, 0, 0, 0, 70, 60), vcf=(1, 70, 20, 20, 0, 0, 6, 0), env=(80, 127, 92, 110, 99, 110, 86, 0),
      chorus=LUSH, vca=(110, 0, 0)),
    T("Saw Ensmbl", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(2, 74, 10, 10, 0, 0, 6, 0), env=(72, 127, 86, 110, 96, 110, 80, 0),
      chorus=FAST_CHORUS, lfo=(98, 70), dco=(1, 10, 0, 0, 0, 2), vca=(100, 0, 0)),
    T("Daybreak", wave=(3, 1, 0, 0, 0, 40, 40), vcf=(1, 46, 40, 60, 0, 0, 6, 0), env=(99, 127, 99, 110, 99, 110, 90, 0),
      chorus=LUSH, vca=(110, 0, 0)),

    # 61..68: bleeps
    T("Bleep Tone", dco=(0, 0, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 100, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 34, 0, 45, 0, 30, 0), vca=(115, 2, 0)),
    T("Blip Down", dco=(0, 0, 60, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 96, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 40, 0, 48, 0, 30, 0), vca=(115, 1, 0)),
    T("Blip Up", dco=(0, 0, 50, 1, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 96, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 40, 0, 48, 0, 30, 0), vca=(115, 1, 0)),
    T("Sine Bleep", dco=(0, 0, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 66, 0, 0, 0, 0, 15, 0),
      env=(0, 127, 45, 0, 52, 0, 34, 0), vca=(127, 2, 0)),
    T("Reso Ping", wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 72, 120, 40, 0, 0, 15, 0), env=(0, 127, 40, 0, 48, 0, 34, 0),
      vca=(127, 2, 0)),
    T("Data Trill", dco=(0, 60, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 90, 0, 0, 0, 0, 8, 0),
      lfo=(120, 0), env=(0, 127, 52, 0, 61, 0, 34, 0), vca=(115, 1, 0)),
    T("Morse", dco=(0, 0, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 110, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 0, 127, 0, 127, 10, 0), vca=(105, 1, 0)),
    T("Chirrup", dco=(0, 0, 90, 1, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 100, 20, 0, 0, 0, 8, 0),
      env=(0, 127, 30, 0, 40, 0, 30, 0), vca=(110, 1, 0)),

    # 71..78: metallic and noise percussion
    T("Synth Kick", dco=(2, 0, 100, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(0, 60, 0, 30, 0, 0, 4, 0),
      env=(0, 127, 34, 0, 48, 0, 30, 0), vca=(127, 2, 0)),
    T("Tom Fall", dco=(1, 0, 70, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 70, 0, 30, 0, 0, 6, 0),
      env=(0, 127, 45, 0, 56, 0, 40, 0), vca=(120, 2, 0)),
    T("Closed Hat", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(3, 110, 0, 0, 0, 0, 0, 0), env=(0, 127, 20, 0, 30, 0, 20, 0)),
    T("Open Hat", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(3, 108, 10, 0, 0, 0, 0, 0), env=(0, 127, 56, 0, 64, 0, 56, 0)),
    T("Noise Clap", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(2, 82, 30, 20, 0, 0, 0, 0), env=PERC, vca=(120, 0, 0)),
    T("Metal Tick", dco=(0, 0, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(3, 100, 80, 0, 0, 0, 8, 0),
      env=(0, 127, 30, 0, 40, 0, 30, 0), vca=(120, 0, 0)),
    T("Clank", wave=(2, 5, 0, 0, 1, 0, 0), vcf=(3, 90, 90, 20, 0, 0, 8, 0), env=(0, 127, 48, 0, 60, 0, 48, 0),
      vca=(120, 0, 0)),
    T("Rim Click", dco=(0, 0, 40, 0, 0, 2), wave=(2, 0, 0, 0, 1, 0, 0), vcf=(3, 96, 40, 0, 0, 0, 8, 0),
      env=(0, 127, 20, 0, 30, 0, 20, 0), vca=(124, 0, 0)),

    # 81..88: drones, textures and industrial hits
    T("Low Hum", dco=(3, 0, 0, 0, 0, 2), wave=(0, 4, 1, 3, 0, 0, 0), vcf=(1, 50, 50, 0, 0, 30, 4, 0),
      lfo=(30, 0), vca=ORGAN_VCA, chorus=(1, 50)),
    T("Machine", wave=(3, 3, 0, 0, 0, 100, 60), vcf=(1, 60, 60, 0, 0, 40, 6, 0), lfo=(45, 0),
      env=(40, 127, 57, 127, 0, 127, 64, 0), chorus=(1, 90), vca=(98, 0, 0)),
    T("Vent Hiss", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(2, 72, 90, 0, 0, 50, 0, 0), lfo=(50, 0),
      env=(72, 127, 80, 127, 0, 127, 80, 0), vca=(120, 0, 0)),
    T("Iron Hit", dco=(1, 0, 60, 0, 0, 2), wave=(1, 4, 0, 0, 2, 0, 0), vcf=(1, 80, 70, 40, 0, 0, 6, 0),
      env=(0, 127, 64, 0, 72, 0, 64, 0), vca=(120, 0, 0)),
    T("Anvil", dco=(0, 0, 0, 0, 0, 2), wave=(2, 5, 0, 0, 0, 0, 0), vcf=(3, 92, 80, 10, 0, 0, 8, 0),
      env=(0, 127, 72, 0, 86, 0, 72, 0), vca=(120, 0, 0)),
    T("Tunnel", wave=(3, 2, 0, 0, 0, 60, 30), vcf=(1, 62, 70, 30, 0, 40, 6, 0), lfo=(35, 0), chorus=(1, 50),
      env=(92, 127, 92, 127, 0, 127, 92, 0), vca=(115, 0, 0)),
    T("Wind Down", dco=(1, 0, 90, 1, 0, 2), wave=(0, 1, 1, 2, 0, 0, 0), vcf=(1, 70, 40, 0, 0, 0, 8, 0),
      env=(96, 127, 99, 127, 0, 127, 64, 0), vca=(115, 1, 0)),
    T("Rust Swell", wave=(0, 4, 0, 0, 2, 0, 0), vcf=(2, 46, 70, 70, 0, 0, 6, 0), env=(99, 127, 99, 127, 0, 127, 86, 0),
      chorus=(1, 40), vca=(127, 0, 0)),
]
