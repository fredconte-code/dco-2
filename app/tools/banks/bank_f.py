# Copyright (c) 2026 Conte Audio Lab
"""Bank F: AMBIENT. Ambient and new age: slowly evolving pads and long drones, glassy bells, breathy choirs, soft
keys and gentle arpeggio sounds, wind, water, rain and space from the noise source, slow LFO movement and chorus.
Eight families of eight, numbered as the panel's 11..88."""
from __future__ import annotations

from tone_kit import FAST_CHORUS, LUSH, VIBRATO, T

TITLE = "AMBIENT"
THEME = ("Ambient and new age: slowly evolving pads and long drones, glassy bells, breathy choirs, soft keys and "
         "gentle arpeggios, wind, water, rain and space from the noise source, slow LFO movement and chorus.")

SLOW_CHORUS = (1, 60)                    # 0.33 Hz: a wide, slow sway

TONES = [
    # 11..18: evolving pads
    T("Morning", wave=(3, 1, 0, 0, 0, 50, 45), vcf=(1, 48, 20, 50, 0, 0, 6, 0),
      env=(96, 127, 104, 90, 110, 80, 92, 0), chorus=LUSH),
    T("Tide Pad", wave=(3, 0, 0, 0, 0, 70, 45), vcf=(1, 62, 25, 10, 0, 25, 6, 0), lfo=(35, 0),
      env=(88, 127, 92, 110, 99, 110, 90, 0), chorus=LUSH),
    T("Halo", wave=(1, 2, 0, 0, 0, 0, 0), vcf=(2, 90, 10, 0, 0, 0, 8, 0), env=(90, 127, 99, 110, 104, 110, 92, 0),
      chorus=SLOW_CHORUS),
    T("Slow Bloom", vcf=(1, 36, 40, 70, 0, 0, 6, 0), env=(100, 127, 110, 60, 110, 60, 96, 0), vca=(100, 1, 0),
      chorus=LUSH),
    T("Nebula", wave=(0, 3, 0, 0, 0, 60, 30), vcf=(1, 74, 15, 10, 0, 15, 6, 0), lfo=(30, 0),
      env=(86, 127, 92, 110, 99, 110, 92, 0), chorus=LUSH),
    T("Aurora", wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 58, 30, 12, 0, 30, 6, 0), lfo=(38, 0),
      env=(90, 127, 96, 110, 99, 110, 92, 0), chorus=FAST_CHORUS),
    T("Drift Pad", dco=(1, 14, 0, 0, 0, 2), wave=(3, 1, 0, 0, 0, 40, 35), vcf=(1, 66, 10, 15, 0, 0, 6, 0),
      lfo=(42, 0), env=(84, 127, 92, 110, 99, 110, 90, 0), chorus=SLOW_CHORUS),
    T("Dusk Fade", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 92, 15, 40, 1, 0, 6, 0), env=(72, 127, 110, 40, 110, 40, 96, 0),
      vca=(88, 1, 0), chorus=LUSH),

    # 21..28: drones and long tones
    T("Earth Hum", dco=(3, 0, 0, 0, 0, 2), wave=(1, 0, 4, 2, 0, 0, 0), vcf=(0, 66, 30, 0, 0, 20, 4, 0), lfo=(25, 0),
      vca=(122, 0, 0), env=(90, 127, 0, 127, 0, 127, 92, 0)),
    T("Om Drone", dco=(2, 0, 0, 0, 0, 2), wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 64, 85, 0, 0, 25, 4, 0), lfo=(28, 0),
      vca=(118, 0, 0), env=(90, 127, 0, 127, 0, 127, 92, 0), chorus=SLOW_CHORUS),
    T("Bowed Drn", dco=(2, 10, 0, 0, 0, 2), wave=(0, 1, 1, 2, 0, 0, 0), vcf=(0, 76, 20, 20, 0, 10, 4, 0), lfo=(45, 0),
      env=(96, 127, 104, 110, 104, 110, 96, 0), chorus=LUSH, vca=(127, 0, 0)),
    T("Deep Void", dco=(3, 0, 0, 0, 0, 2), wave=(0, 1, 4, 3, 0, 0, 0), vcf=(0, 44, 40, 10, 0, 15, 4, 0), lfo=(20, 0),
      env=(92, 127, 99, 120, 99, 120, 99, 0)),
    T("Shimmer", wave=(3, 0, 0, 0, 0, 80, 60), vcf=(2, 84, 10, 0, 0, 0, 6, 0), env=(84, 127, 0, 127, 0, 127, 92, 0),
      vca=(108, 0, 0), chorus=FAST_CHORUS),
    T("Throat", dco=(2, 0, 0, 0, 0, 2), wave=(0, 1, 1, 2, 0, 0, 0), vcf=(0, 70, 88, 0, 0, 30, 4, 0), lfo=(32, 0),
      vca=(127, 0, 0), env=(80, 127, 0, 127, 0, 127, 92, 0)),
    T("Reed Hum", dco=(2, 0, 0, 0, 0, 2), wave=(1, 0, 1, 3, 0, 0, 0), vcf=(1, 64, 15, 0, 0, 0, 4, 0),
      vca=(112, 0, 0), env=(80, 127, 0, 127, 0, 127, 92, 0), chorus=LUSH),
    T("Monolith", dco=(2, 0, 0, 0, 0, 2), wave=(0, 4, 1, 3, 0, 0, 0), vcf=(0, 66, 40, 30, 0, 12, 4, 0), lfo=(24, 0),
      env=(99, 127, 110, 90, 110, 90, 99, 0), chorus=SLOW_CHORUS, vca=(127, 0, 0)),

    # 31..38: glassy bells
    T("Crystal", dco=(0, 0, 0, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(3, 108, 10, 0, 0, 0, 8, 0),
      env=(0, 127, 92, 0, 104, 0, 99, 4), chorus=SLOW_CHORUS),
    T("Ice Bell", dco=(0, 0, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(2, 90, 60, 20, 0, 0, 8, 0),
      env=(0, 127, 90, 0, 100, 0, 96, 4), chorus=LUSH),
    T("Chime", dco=(0, 0, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 104, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 96, 0, 104, 0, 99, 6), chorus=SLOW_CHORUS),
    T("Glass Harp", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(2, 96, 20, 10, 0, 0, 8, 0), env=(0, 127, 96, 40, 104, 0, 96, 4),
      chorus=FAST_CHORUS),
    T("Temple", wave=(0, 5, 0, 0, 0, 0, 0), vcf=(2, 96, 10, 0, 0, 0, 8, 0), env=(0, 127, 99, 0, 110, 0, 104, 2),
      chorus=SLOW_CHORUS),
    T("Bowl", wave=(2, 4, 0, 0, 0, 0, 0), dco=(1, 10, 0, 0, 0, 2), vcf=(2, 92, 30, 0, 0, 0, 8, 0), lfo=(55, 0),
      env=(10, 127, 104, 30, 110, 0, 104, 2), chorus=LUSH),
    T("Celesta", dco=(0, 0, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 80, 0, 30, 0, 0, 8, 0),
      env=(0, 127, 80, 0, 90, 0, 86, 6)),
    T("Star Bell", dco=(0, 0, 8, 0, 0, 2), wave=(2, 4, 0, 0, 0, 0, 0), vcf=(3, 104, 20, 0, 0, 0, 8, 0),
      env=(0, 127, 90, 0, 104, 0, 99, 4), chorus=FAST_CHORUS),

    # 41..48: choirs and breath
    T("Aah Voices", dco=(1, 12, 0, 0, 0, 2), wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 74, 35, 10, 0, 0, 4, 0),
      env=(80, 127, 86, 110, 92, 110, 84, 0), chorus=FAST_CHORUS, lfo=(96, 60)),
    T("Ooh Voices", dco=(1, 12, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 60, 25, 10, 0, 0, 4, 0),
      env=(80, 127, 86, 110, 92, 110, 84, 0), chorus=FAST_CHORUS, lfo=(96, 60)),
    T("Breath Air", wave=(1, 0, 0, 0, 1, 0, 0), vcf=(1, 70, 15, 10, 0, 0, 6, 0), env=(84, 127, 92, 110, 99, 110, 88, 0),
      chorus=LUSH),
    T("Airy Voice", wave=(0, 2, 0, 0, 2, 0, 0), vcf=(2, 80, 20, 10, 0, 0, 6, 0), env=(86, 127, 92, 110, 99, 110, 88, 0),
      chorus=FAST_CHORUS, lfo=(94, 70), dco=(1, 10, 0, 0, 0, 2)),
    T("Vox Mist", wave=(3, 0, 0, 0, 1, 60, 50), vcf=(1, 68, 20, 10, 0, 0, 6, 0), env=(88, 127, 96, 110, 99, 110, 90, 0),
      chorus=LUSH),
    T("Hum Choir", wave=(1, 0, 1, 1, 0, 0, 0), vcf=(1, 52, 20, 10, 0, 0, 6, 0), env=(84, 127, 90, 110, 99, 110, 88, 0),
      chorus=FAST_CHORUS, lfo=VIBRATO, dco=(1, 10, 0, 0, 0, 2)),
    T("Angels", dco=(0, 10, 0, 0, 0, 2), wave=(2, 2, 0, 0, 0, 0, 0), vcf=(3, 90, 20, 0, 0, 0, 6, 0),
      env=(92, 127, 99, 110, 104, 110, 96, 0), chorus=FAST_CHORUS, lfo=(96, 80)),
    T("Whisper", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 64, 115, 10, 0, 0, 15, 0), env=(80, 127, 90, 110, 99, 110, 88, 0),
      chorus=LUSH),

    # 51..58: soft keys
    T("Soft EP", wave=(0, 5, 0, 0, 0, 0, 0), vcf=(1, 54, 0, 50, 2, 0, 8, 0), env=(0, 127, 80, 50, 104, 0, 72, 6),
      vca=(110, 2, 0), chorus=LUSH),
    T("Dream Keys", wave=(1, 2, 0, 0, 0, 0, 0), vcf=(1, 64, 10, 40, 0, 0, 8, 0), env=(0, 127, 86, 50, 104, 30, 80, 4),
      chorus=FAST_CHORUS),
    T("Felt Piano", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 50, 0, 40, 2, 0, 8, 0), env=(0, 127, 72, 40, 96, 0, 64, 6),
      vca=(115, 2, 0)),
    T("Glow Keys", wave=(3, 0, 0, 0, 0, 50, 55), vcf=(1, 60, 10, 40, 0, 0, 8, 0), env=(0, 127, 84, 60, 99, 40, 80, 4),
      chorus=LUSH),
    T("Soft Vibe", dco=(1, 6, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 72, 0, 20, 0, 0, 8, 0),
      env=(0, 127, 90, 0, 99, 0, 84, 4), chorus=(1, 120), lfo=(100, 0)),
    T("Toy Chimes", dco=(0, 0, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(1, 96, 0, 0, 0, 0, 8, 0),
      env=(0, 127, 72, 0, 86, 0, 80, 6)),
    T("Warm Keys", wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 52, 5, 40, 2, 0, 8, 0), env=(0, 127, 80, 50, 99, 20, 72, 4),
      vca=(110, 2, 0), chorus=LUSH),
    T("Pad Keys", wave=(1, 1, 0, 0, 0, 0, 0), vcf=(1, 58, 10, 50, 0, 0, 8, 0), env=(0, 127, 72, 50, 99, 90, 86, 2),
      chorus=LUSH),

    # 61..68: gentle arpeggio and pluck sounds
    T("Soft Pick", vcf=(1, 50, 25, 70, 2, 0, 8, 0), env=(0, 127, 52, 0, 72, 0, 64, 4), vca=(124, 2, 0), chorus=LUSH),
    T("Drip Arp", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 52, 80, 60, 0, 0, 8, 0), env=(0, 127, 48, 0, 64, 0, 64, 4),
      chorus=LUSH, vca=(122, 0, 0)),
    T("Glass Pick", dco=(0, 0, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(2, 90, 20, 10, 0, 0, 8, 0),
      env=(0, 127, 64, 0, 80, 0, 72, 4), chorus=SLOW_CHORUS, vca=(122, 0, 0)),
    T("Soft Arp", wave=(3, 0, 0, 0, 0, 40, 50), vcf=(1, 58, 15, 40, 0, 0, 8, 0), env=(0, 127, 60, 0, 76, 0, 64, 4),
      chorus=LUSH, vca=(122, 0, 0)),
    T("Echo Pluck", wave=(0, 2, 0, 0, 0, 0, 0), vcf=(1, 60, 30, 50, 0, 0, 8, 0), env=(0, 127, 64, 0, 84, 0, 80, 4),
      chorus=FAST_CHORUS, vca=(122, 0, 0)),
    T("Kalimba", dco=(0, 0, 0, 0, 0, 2), wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 64, 20, 30, 0, 0, 8, 0),
      env=(0, 127, 52, 0, 72, 0, 60, 8), vca=(122, 0, 0)),
    T("Lyre", wave=(2, 2, 0, 0, 0, 0, 0), vcf=(1, 72, 10, 30, 0, 0, 8, 0), env=(0, 127, 72, 0, 92, 0, 86, 6),
      chorus=LUSH),
    T("Bubble", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 48, 110, 50, 0, 0, 8, 0), env=(0, 127, 45, 0, 60, 0, 56, 4),
      chorus=SLOW_CHORUS, vca=(122, 0, 0)),

    # 71..78: wind, water, rain and storm from the noise source
    T("Breeze", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 90, 60, 0, 0, 40, 0, 0), lfo=(30, 0), vca=(127, 0, 0),
      env=(90, 127, 99, 127, 0, 127, 99, 0)),
    T("Gale", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 70, 110, 0, 0, 70, 0, 0), lfo=(45, 0),
      env=(80, 127, 99, 127, 0, 127, 99, 0)),
    T("Rainfall", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(3, 104, 20, 0, 0, 10, 0, 0), lfo=(110, 0),
      env=(72, 127, 99, 127, 0, 127, 99, 0)),
    T("Surf", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(0, 66, 30, 0, 0, 70, 0, 0), lfo=(25, 0),
      env=(80, 127, 99, 127, 0, 127, 104, 0)),
    T("Stream", wave=(0, 0, 0, 0, 2, 0, 0), vcf=(1, 80, 90, 0, 0, 40, 0, 0), lfo=(90, 0),
      env=(64, 127, 99, 127, 0, 127, 92, 0)),
    T("Solar Wind", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(1, 40, 100, 80, 0, 0, 0, 0), vca=(110, 1, 0),
      env=(100, 127, 110, 40, 110, 40, 99, 0)),
    T("Thunder", wave=(0, 0, 0, 0, 3, 0, 0), vcf=(0, 40, 30, 30, 0, 0, 0, 0), env=(10, 127, 104, 0, 110, 0, 104, 0),
      vca=(120, 0, 0)),
    T("Cave Drips", wave=(1, 0, 0, 0, 0, 0, 0), dco=(0, 0, 0, 0, 0, 2), vcf=(1, 64, 100, 40, 0, 0, 8, 0),
      env=(0, 127, 40, 0, 52, 0, 64, 6), chorus=SLOW_CHORUS, vca=(122, 0, 0)),

    # 81..88: space and slow motion
    T("Starfield", dco=(0, 0, 0, 0, 0, 2), wave=(3, 0, 0, 0, 0, 80, 70), vcf=(2, 86, 20, 0, 0, 25, 6, 0), lfo=(40, 0),
      env=(86, 127, 99, 110, 104, 110, 96, 0), chorus=(1, 127)),
    T("Orbit", dco=(1, 30, 0, 0, 0, 2), wave=(1, 2, 0, 0, 0, 0, 0), vcf=(1, 76, 20, 0, 0, 20, 6, 0), lfo=(36, 0),
      env=(80, 127, 92, 110, 99, 110, 92, 0), chorus=LUSH),
    T("Pulsar", wave=(1, 0, 0, 0, 0, 0, 0), vcf=(1, 56, 60, 0, 0, 60, 6, 0), lfo=(80, 0), vca=(104, 0, 0),
      env=(64, 127, 0, 127, 0, 127, 86, 0), chorus=LUSH),
    T("Moonrise", dco=(1, 0, 30, 1, 0, 2), wave=(3, 1, 0, 0, 0, 40, 40), vcf=(1, 72, 10, 0, 0, 0, 6, 0),
      env=(0, 127, 100, 0, 100, 0, 90, 0), vca=(90, 1, 0), chorus=LUSH),
    T("Comet", dco=(0, 0, 40, 0, 0, 2), wave=(0, 1, 0, 0, 1, 0, 0), vcf=(1, 70, 30, 40, 0, 0, 8, 0),
      env=(0, 127, 99, 0, 104, 0, 99, 0), chorus=FAST_CHORUS),
    T("Satellite", dco=(0, 20, 0, 0, 0, 2), wave=(2, 0, 0, 0, 0, 0, 0), vcf=(2, 90, 20, 0, 0, 0, 8, 0),
      lfo=(115, 0), env=(0, 127, 86, 60, 99, 40, 86, 0), chorus=LUSH),
    T("Zero G", dco=(1, 20, 0, 0, 0, 2), wave=(0, 3, 0, 0, 0, 80, 40), vcf=(1, 78, 15, 0, 0, 0, 6, 0), lfo=(30, 0),
      env=(86, 127, 96, 110, 99, 110, 96, 0), chorus=(1, 127)),
    T("Horizon", dco=(2, 0, 0, 0, 0, 2), wave=(0, 1, 1, 1, 0, 0, 0), vcf=(1, 50, 80, 60, 0, 10, 4, 0), lfo=(20, 0),
      vca=(127, 1, 0),
      env=(104, 127, 110, 50, 110, 50, 99, 0), chorus=LUSH),
]
