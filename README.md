# DCO-2

A six-voice DCO synthesizer for the M-VAVE FM-1, after the Roland Alpha Juno-2. Open source (GPL-3.0), by Conte Audio
Lab.

<p align="center">
  <a href="https://youtu.be/MmgTXiFtHLM"><img src="https://img.youtube.com/vi/MmgTXiFtHLM/maxresdefault.jpg" width="640" alt="Watch the DCO-2 film on YouTube"></a>
</p>

<p align="center">
  <img src="docs/card.png" height="300" alt="DCO-2 on the FM-1's screen, playing A-11">
  <img src="docs/editor.png" height="300" alt="DCO-2's editor page: the panel, its faders, levers and envelope, live with the FM-1">
</p>

- **Modelled on the Alpha Juno-2**: its envelopes, LFO, portamento and pitch worked out step by step, a model of the
  DCO chip with its pulse, sawtooth, PWM variants, sub-oscillator and noise, the IR3R05 filter,
  the HPF and the chorus, and the panel's 36 parameters, numbered as the JU-2's, on the FM-1's screen.
- **Plays out of the box** on tables of its own, or on the tables of your own Alpha Juno-2, its OS ROM loaded once
  from the page. **No Roland ROM comes with it.**
- **512 tones** in eight banks of 64: A CLASSIC A, B CLASSIC B, C TECHNO, D SYNTH POP, E TRANCE, F AMBIENT,
  G NIGHT SCORE and H STUDIO.
- **Made to play**: an arpeggiator, a four-track Euclidean sequencer, chord mode (one key, a whole chord in the key
  you set), velocity and aftertouch, MIDI over USB and Bluetooth.
- **Ableton Link over Wi-Fi**: the arpeggiator and the sequencer on the session's tempo and beat, started and stopped
  with it, next to Live or any Link app on the same network.
- **A page for it**, <https://fredconte-code.github.io/dco-2/>: the panel as an editor that follows the FM-1 as you
  play, the banks to install, tones (`.syx`, APRs and bulk dumps) in and out, the ROM loader and the Wi-Fi network
  for Link.

## Install

1. Download the latest `dco2-X.Y.Z.fwsc` from the [releases](https://github.com/fredconte-code/dco-2/releases/latest).
2. Install it with the [FM-1 Firmware Hub](https://thefirmwarehub.com/) or any FM-1 installer. The package carries the
   update loader: to go back, install M-VAVE's firmware (V15) or another one the same way.
3. Play. It starts on A-11. For an Alpha Juno-2's own tables, open the page in Chrome or Edge with the FM-1 on USB,
   pick your OS ROM image (16 KiB, OS 2.4 or 2.5) on the ROM tab and press Load.

Installing another firmware may erase the loaded ROM and the tones you wrote: back your banks up on the page first.

## On the FM-1

| Control | Does |
|---|---|
| Keys, OCT- / OCT+ | Play; shift by octaves |
| PRESET | Tone 11..88 in the bank |
| SEL | Bank A..H: a tap, the next; held, PRESET chooses |
| SELECT / ALGO | The parameter by the JU-2's PARAMETER dial (1..36), and its value |
| K1 K2 K3 K4 | Cutoff, resonance, VCF ENV, LFO RATE |
| HOME / EDIT / ENV | The start screen, the parameter grid, the envelope; EDIT held: COMPARE |
| LFO / FX | The LFO and the chorus parameters |
| SAVE | WRITE: twice within 3 s |
| ARP / SEQ / PLAY | The arpeggiator; the sequencer's page; start and stop the sequencer |
| REC | Chord mode; held, a key sets the key |
| GLO | Tune, MIDI channel, velocity curve, portamento, hold, stereo chorus, restore bank, Ableton Link |

MIDI follows the JU-2's implementation (notes, bend, modulation, aftertouch, portamento, hold, its APR and IPR SysEx),
with bank select and program change for the eight banks, and the arpeggiator and sequencer follow MIDI clock. Every
control, parameter and message is in [app/README.md](app/README.md).

## Ableton Link

1. On the page's Link tab, with the FM-1 on USB, pick your network and type its password, once. The FM-1 joins 2.4 GHz
   WPA2 networks (not 5 GHz, open or WPA3-only ones) and keeps up to four.
2. On the FM-1, GLO: ABLETON LINK on. It says SEARCHING, CONNECTING, then ON, or how many peers it follows; if it
   fails, why (a wrong password, the network not found).
3. Turn Link on in Live, or any Link app on the same network. ARP and SEQ play on the session's beat (their tempo says
   LINK); with Start Stop Sync on in Live, its transport starts the sequencer on the bar line, with its clips, and
   stops it.

On a Mac, the firewall must let Live take incoming connections, or Live never sees the FM-1. DCO-2 times its notes
for its own output, as Link asks of every app; a computer whose speakers lag more than they report (a MacBook's own,
by about 10 ms) sounds a little late against it.

## Build

```sh
git clone --recursive https://github.com/fredconte-code/dco-2
cd dco-2
sh tests/run_tests.sh                       # the engine, the simulator, the page (cc, node, python3)
base/tools/setup_toolchain.sh --only jieli,ac79-sdk,python   # once: fm1-base's pinned toolchain
./build.sh                                  # app/build/dco2.fwsc
./build.sh --release 1.0.0                  # app/build/dco2-1.0.0.fwsc
```

The toolchain is JieLi's (Linux x86-64; on macOS it runs in Docker). Releases are built and signed on GitHub from a
`vX.Y.Z` tag by the shared FM-1 builder (`.github/workflows/release.yml`); the page deploys from `app/web` on every
push to `main` (`pages.yml`). [app/README.md](app/README.md) covers the engine, what is exact and what is modelled,
the host simulator and the layout.

| Path | What |
|---|---|
| `app/` | The firmware, an [fm1-base](https://github.com/charlesvestal/fm1-base) app, and its page (`app/web/`) |
| `base/` | fm1-base, a git submodule (with felucca-bsp in `base/bsp/`) |
| `build.sh` | Runs `base/tools/build.py app` |
| `tests/run_tests.sh` | The tests, as CI and the release builder run them |
| `fmhub.json`, `firmware.json` | The firmware described for the Firmware Hub |

## Thanks

To [goolkey](https://www.instagram.com/goolkey/) (lo-fi man), who tried DCO-2 with an OS ROM loaded and told us that the whole
keyboard played a semitone up: fixed in 1.1.1.

To Olaf Bussmann, who found why the editor's Link tab found no networks with ABLETON LINK off: fixed in the online editor.

## Licence

GPL-3.0-only ([LICENSE](LICENSE)), by Conte Audio Lab. Built on fm1-base (MPL-2.0); [LICENSING.md](LICENSING.md)
says where each part comes from.

DCO-2 is not affiliated with Roland or M-VAVE. Roland and Alpha Juno are Roland Corporation's trademarks, named here
only to say what this firmware plays.
