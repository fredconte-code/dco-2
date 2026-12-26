# DCO-2: firmware for the FM-1

By Conte Audio Lab. Copyright (c) 2026 Conte Audio Lab.

A six-voice DCO synthesizer after the Roland Alpha Juno-2, for the M-VAVE FM-1. It runs the instrument's own OS
arithmetic on the player's own OS ROM: no Roland data ships with it.

The engine was ported from Python reference models and reverse-engineering notes on the JU-2's OS ROM (v2.5U) and
service notes, kept in the author's research repository and not published: comments that name `engine.py`, `env.py`,
`control.py`, `mb87123.py`, `ir3r05.py`, `hpf.py` or `rea.md` refer to them. The ROM addresses given are OS 2.5U's.

**Status:** played on an FM-1, not yet released: the engine, the panel, the screens, the ROM loader, Ableton Link, the
host simulator and its scripts, and `web/`. It plays the player's OS ROM when one is loaded, and tables and eight banks of 64 tones
without it. Installed from M-VAVE's V15 and from
Felucca, and left for each of them (below).

## What is exact and what is modelled

| Part | Source |
|---|---|
| The sound engine's tick: LFO and its delay, PWM and chorus triangles, portamento, the six envelopes, pitch to DCO word, every CV | `engine/aj_os.c`, a model of the OS's `$0800` that gives the same results step by step, on the same 256 bytes of internal RAM and the tables of the user's ROM |
| MIDI in, the note queue, voice allocation (free list, retrigger, no stealing), hold, the tone load | The OS's `$2975`, `$0281`, `$2CB2`, in poly mode (mono mode and chord memory are not modelled) |
| Timing | The main loop's two halves at their lengths in machine cycles (4,018 and 4,108 us), each running the queue, a program change, the wave switches and the latch, then the tick; `$C00C` written twice a tick |
| DCO (MB87123) | A model: each wave from the bits of a 10-bit counter (pulse, saw, sub, chopped by higher bits or the PWM gate), band-limited with polyBLEP and polyBLAMP at every jump and change of slope. Pitch: the word times 12 MHz / 2^27 at 8', for a loaded ROM's words and our own |
| VCF and VCA (IR3R05) | A model: a 4-pole low-pass with feedback, the cutoff 360 DAC steps per octave from 11.2 Hz and the feedback 1 + 2.5 × the resonance CV, fitted to the factory recordings; the VCA linear in its CV |
| HPF | The schematic's four paths as biquads, exact for the parts |
| Chorus | A model: two BBD taps swept the other way from each other by the chorus LFO (DAC 15), one on each side |

The constants that are choices, not measurements, are in `aj_model` and marked `MODEL` in `engine/aj_voice.c`. The
voices run at 88.2 kHz; one half-band decimator brings the mix to the FM-1's 44.1 kHz before the HPF and the chorus.

## Controls

| Control | Does |
|---|---|
| Keys | Play (velocity from the keys' sensing, curve on GLO); OCT- / OCT+ shift by octaves; the page's KEY TRANSPOSE, then a key, plays from that key as from middle C |
| PRESET | Tone 11..88 in the current bank |
| SEL | The bank: eight of 64 tones, A..H: A CLASSIC A, B CLASSIC B, C TECHNO, D SYNTH POP, E TRANCE, F AMBIENT, G NIGHT SCORE, H STUDIO, each until written over; with a ROM loaded, A holds its presets. A tap, the next bank (H then A); held, PRESET chooses it |
| SELECT | Parameter, by the JU-2's PARAMETER dial (1..36) |
| ALGO | The selected parameter's value; the ENV MODE parameters show the JU-2's words (ENV, ENV INV, GATE DYN...) |
| K1 K2 K3 K4 | Cutoff, resonance, VCF ENV, LFO RATE |
| HOME | The start screen from anywhere: the main page with CUTOFF selected, in the JU-2's panel: the amber LCD (the tone as the JU-2 shows it, `A-11  PolySynth1`; the parameter, its number and value) and a live view of its section (the DCO's wave over a cycle, the filter's response with the HPF, the envelope, the LFO, or the section's faders) |
| EDIT | The parameter grid. Held half a second: COMPARE, the stored tone against the edit |
| ENV | The envelope's page; ENV again steps T1, L1, T2, L2, T3, L3, T4, KEY FOLLOW |
| LFO, FX | Step through LFO RATE, LFO DELAY, DCO LFO, VCF LFO; CHORUS, CHORUS RATE |
| SAVE | WRITE: twice within 3 s stores the edit and its extras (below) in the current slot, from any page but GLO, where it saves the settings |
| ARP, SEQ, PLAY, REC | The arpeggiator, the Euclidean sequencer and chord mode, as DWGS-8000's (`ui/arp.c`, `ui/seq.c`, `ui/chord.c`) |
| GLO | Master tune (the JU-2's display: 442.0 Hz at the middle), MIDI channel, velocity curve, portamento and its time, hold, stereo chorus, restore bank (SAVE twice), Ableton Link and PRESET EXTRAS (below) |
| MIDI | Notes, pitch bend, modulation, aftertouch, CC 5 and 65 (portamento), CC 64 (hold), to the OS as the JU-2 takes them. Bank select (CC 0, 0..7: A..H) and program change (0..63 in that bank, 64..127 the next) are the app's: they never reach the OS, whose program change loads its own presets. Volume is the app's too: the MASTER knob or CC 7, whichever moved last, told to the computer as CC 7 |
| SysEx (USB) | The JU-2's: APR (a whole tone, 36 parameters and the name) and IPR (one parameter) into the edit, BENDER RANGE as 0-12 (1.1.1 and before sent it times 8, which is still read); DCO-2's (`F0 7D 44 43`): `06` asks for the edit as an APR, `07 PP` writes the edit to tone PP of the current bank (reply `7E 00` done, `7E 01` failed), `08 OO TT` sets the keys' octave (`OO` 0..4: -2..+2) and KEY TRANSPOSE (`TT` 0..24: -12..+12 semitones, `7F` the next key sets it), told back the same way; `09` asks for the render's load (the longest block since the last ask, per mille of its time; the platform's smoothed load, %; xruns); the extras' (below): `F0 7D 44 43 0A PP` asks for tone PP's extras in the current bank (`7F`: the ones in use) and `F0 7D 44 43 0A 7F 01 ..` puts extras in use; `F0 7D 44 43 0B PP` writes the edit with the extras in use, as SAVE does, `0B PP 00` with none, `0B PP 01 ..` with the ones given (answered `0B PP 00` done, `01` failed); the ROM loader's (`ui/romload.h`, commands 01..05). Out, as the panel changes: an IPR for one value, an APR when several change at once (COMPARE) or the name does, bank select and program change when another tone plays |
| Power-on | The LED beam (`ui/beam.c`) and the boot screen: the DCO-2 lettering over the DCO's eight waves |

The eight banks are one flash object each (`DOB1`, 64 records of 32 bytes; A..D at 0xD4000..0xDA000, E..H at
0xCC000..0xD2000), the settings one (`DOS1`, 0xFC000), the Wi-Fi networks kept one (fm1-base's record, 0xCA000); the loaded OS ROM sits at 0x97000 (`ui/romload.c`: 16 KiB checked by CRC-32 and by its tables,
JU-2 OS 2.4 or 2.5; the JU-1's and MKS-50's are refused).

Without a ROM the OS reads tables of our own (`engine/aj_tables.c`, written by `tools/gen_tables.py`). The eight banks
(`tools/banks/bank_a.py` .. `bank_h.py`, each tone the init tone and its changes) are the build's tones (C .. H written
by recipe; `tools/tone_kit.py` has the parameters and what their values sound like), written by `tools/gen_tones.py` as
`engine/aj_tones.c` and the page's `web/banks/`. The tables are shapes of our own, not read from or fitted to a ROM:
envelope and LFO times log-linear between a few chosen points (an attack of 4 ms to 25 s, the LFO from 0.02 to 15 Hz), a
square-law depth curve, portamento from 25 ms to 6 s an octave, and equal-tempered DCO words with A4 where the JU-2's OS
puts it (442.0 Hz at the middle of the master tune, 440.0 at 0x6C). `tools/test_gen.py` checks their shape and that the
C and JSON are up to date.

## The presets' extras

Each tone keeps the arpeggiator, the sequencer, the chords and the tempo beside its sound (`ui/extras.c`: 27 bytes a
tone, after the 64 tones in the bank's own object). Choosing the tone brings them back: the arpeggiator and the chords
on if they were, the sequencer's pattern waiting for PLAY, or taken over if the sequencer runs; nothing starts by itself.
The tempo counts unless Link or a MIDI clock leads. A tone without extras plays with the player's own settings again,
as they were before a tone's came; those are what SAVE on GLOBAL keeps. GLO's PRESET EXTRAS off leaves every tone's
aside. `07 PP` (1.0.0's page) writes the tone alone: its place's extras stay only while the tone is the same.

**1.0.0's banks and settings** are read as they are, and a bank is stored in 1.0.0's format for as long as none of its
tones has extras; the settings always are. A bank with extras is not recognised by 1.0.0: going back to it, the build's
tones show in its place. Back the banks up on the page first.

**The files.** `.calpreset` (a provisional name) is for all of Conte Audio Lab's synths: SysEx messages in a row, the first
with the synth's name, then each preset's sound as the synth itself sends it and a record with its extras
(`web/calpreset.mjs`). `.syx` has the sounds alone. The page reads both and refuses another synth's.

**On an FM-1** (2026-12-18): installed over 1.0.0, with four tones written by it, every tone of the eight banks read back the
same; extras saved over SysEx and on ARP's page came back on changing tones and after a restart; a bank went through the
page to a `.calpreset` and back, the same. The flash is erased in windows of 1 ms (`FM1B_ERASE_SLICED`), so a SAVE is not
heard: no late block in saves with the sequencer running, with six voices held and under the arpeggiator.

**The pitch on an FM-1** (2026-12-26): with the OS ROM 2.5 loaded, 1.1.0 played A4 at 467 Hz, a semitone up; updated to 1.1.1,
the ROM kept, seven notes from C3 to G5 are within 2 cents of A4 = 442.0 Hz, on the USB recording. Without a ROM, both
play the same.

## Ableton Link

GLOBAL's ABLETON LINK turns on the Wi-Fi (fm1-base's own stack: 2.4 GHz, WPA2) and joins Link sessions on the network
(fm1-base's `link/`). The arpeggiator and the sequencer then run on the session's clock: `ui/link_clock.c` turns its
timeline into MIDI clocks, 24 a beat, scheduled from the main loop ahead of time and taken in the render a block and a
half before each one's time (the block is heard a block later, so the notes centre on the beat). The first clock lines
up with the session's next bar; a session that starts plays from the bar line it starts on, where Live starts its clips
(pressed mid-bar, the next one), one that stops sends a stop; a timeline that jumps by more than a beat lines up again.
While a session leads, MIDI clock in is ignored. The GLOBAL row says OFF, NO NETWORK (none kept), SEARCHING, CONNECTING,
FAILED (why, on the LCD: a wrong password, not found), ON (no peers) or how many peers it follows; with peers, ARP's and
SEQ's tempo rows say LINK and the LCD the session's tempo.

The network is joined from the page's Link tab (`web/wifi.mjs`: fm1-base's Wi-Fi frames, `F0 7D 4C 57`, the ones
`tools/fm1_remote.py wifi` sends), once: fm1-base keeps up to four, the WPA2 key and not the password. Measured on an
FM-1 against Live at 120 BPM: the arpeggiator's notes on the USB recording within -6..+4 ms of Link's sixteenths;
through a MacBook's own speakers Live's metronome sounded about 7 ms later than the FM-1, the speakers' latency the
Mac does not report. Link on costs 33 KB of flash and the Wi-Fi's RAM; with it off, the render's load is the same.

## The page

`web/` is a static page over Web MIDI (Chrome or Edge) on the owner's drawing of the panel (`brand/panel-dco2.jpg`
in the material folder): `tools/panel_art.py` takes from it what moves (fader caps, levers, lit LEDs, the envelope's
curve) into `web/parts/`, letters in what DCO-2 has otherwise (eight GROUP keys for the banks A..H, COMPARE, four ENV
MODE positions, knobs for BEND, the aftertouches and VCF KEY, DCO-2 for the JU-2's name) in the drawing's Helvetica,
and writes `web/panel.jpg`; `web/layout.mjs` says where each control is on it, and the page puts the moving parts
there. It edits the edit buffer with the MKS-50's APR and IPR and follows the FM-1's panel (its IPRs, APRs, bank
selects and program changes; the dial turns with a value turned there); PARAMETER SELECT, VALUE / NAME and TONE
MODIFY choose what the dial turns, as the JU-2's do, and the name is typed on the LCD. VOLUME and PORTAMENTO send
CC 7 and CC 65, and VOLUME follows the FM-1's (its MASTER knob or the last CC 7, whichever moved last, told as CC 7);
OCT TRANSPOSE and KEY TRANSPOSE are the FM-1's own (for its keys and for a MIDI keyboard played through the page, and
they follow its OCT buttons); CHORD MEMORY acts on that keyboard. The other tabs load
the player's OS ROM (`web/romsysex.mjs`), send and save tones and groups (`web/calpreset.mjs`: `.calpreset` with the extras, or APRs and bulk dumps, `.syx`), install the own
banks and join the Wi-Fi network for Ableton Link (above; `tests/wifi.mjs` checks its frames, `tests/linktab.mjs` the tab against a stand-in FM-1). `web/params.mjs` holds the parameters and the MIDI; `tests/params.mjs` checks them against the engine and the
screens. `tools/web_assets.py` writes `web/lcdfont.mjs` from the firmware's LCD font. Serve it with
`python3 -m http.server -d web`.

## Build and test

```sh
./run_tests.sh          # the FM-1's freestanding compile check, the generators, the page's tables, the host build, the engine tests
ALPHAJUNO_DATA=<material folder> ./run_tests.sh   # also renders a preset of the user's OS ROM
./build/render ROM.bin 11 48,55,60,64,67,72 4 2.5 out.wav   # a preset tone, a chord held 2.5 s, stereo
```

```sh
./build/sim tests/basic.txt OUT     # a script: keys, encoders, buttons, MIDI, SysEx, screenshots, WAVs (host/sim.c)
```

`tests/romload.txt` starts on the own tables; the other scripts start by loading the stand-in OS ROM that
`tests/rom_frames.mjs` writes (the synthetic image's table shapes, one tone in all 64 presets), so they run without
Roland data; `tests/romload_real.txt` loads the user's. `tests/extras.mjs` (with `tests/test_extras.c`) checks the presets'
extras: 1.0.0's banks and settings, the panel, a restart, SysEx and a bank through a `.calpreset`.

`build/trace` prints what the OS part does, half loop by half loop, on a synthetic image (tables of our own shapes
and random tones) or on a ROM; `tests/test_engine.c` keeps the checksum of that session, the value the reference
models give.

## Build for the FM-1

With fm1-base checked out at `B` (its toolchain set up as the repository's README says) and Docker running:

```sh
uv run -q --project $B python $B/tools/build.py .          # build/dco2.fwsc, identity FM-1_250200
uv run -q --project $B python $B/tools/fm1_install.py build/dco2.fwsc
```

`build_host.sh` with `ALPHAJUNO_DATA` set writes `build/gen/aj_data_gen.c`, which builds the developer's own OS ROM
in (`tools/gen_data.py`); a loaded ROM takes precedence. A build to share must come from a tree without it.

The render runs on both cores (`cpu2 = true`), as DWGS-8000's: for each block the control side walks the OS's
timeline and records each stretch's coefficients, pitches and waves, then the second core renders the odd voices
while the first renders the even ones; the mix adds them in voice order, so the samples are the same as one core's
(`tests/test_engine.c` checks it). A unit whose second core misreads falls back to one (`cpu2_fallback = true`).
Measured on the FM-1 at 360 MHz (own frame 09): six voices held take 50 % of the block's time at the most, 56 % on
the heaviest tone and under tone changes, 51 % with 25 notes a second stealing voices, 24 % idle; no xruns. With the
OS ROM loaded (bank A its presets), 60 % at the most under tone changes, 58 % held, 32 % idle; no xruns.
Release 1.0.0 (with Link, Wi-Fi off) on 2026-12-17, after the round trip below (loads as with the OS ROM): 61 % at
the most under tone changes, 58 % held, 51 % with fast notes stealing voices, 33 % idle; no xruns.

Installed over M-VAVE's V15 (FM-1_015) and over Felucca (FM-1_918), and left for each of them: the USB device is
"DCO-2" by "Conte Audio Lab", and the installer finds FM-1_250200 after the restart. The banks are the store's objects,
two 4 KiB sectors each (`APP_STORE_MAP` in `app.h`). V15 writes over bank A's sectors (0xD4000): coming back from it,
bank A's tones were gone and B .. H were kept. After Felucca all eight were kept. Back the banks up on the page before
installing another firmware, and keep the OS ROM's file: these tests ran without a ROM loaded.
Installed over DWGS-8000 (FM-1_2668, no ROMs of its own loaded): the OS ROM loaded before it was still in the flash
and checked out, and banks B .. H read back the same as the build's, all 64 tones each.
Release 1.0.0 (FM-1_2502010000), on 2026-12-17: installed over DWGS-8000 1.1.1, left for it with the cable pulled
midway and the install run again (it resumed and finished), then installed over it again; the USB device is
"DCO-2" by "Conte Audio Lab".

## Open items

- The tones of banks C .. H were written by recipe and level-checked on the host; they are still to be voiced by ear on an FM-1.
- Mono mode and chord memory (the OS's, not DWGS-8000's chord mode) are not modelled.
- The VCA's law and the chorus's depth are models to check against recordings.
