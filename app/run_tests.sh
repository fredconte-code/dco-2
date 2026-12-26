#!/bin/sh
# Copyright (c) 2026 Conte Audio Lab
# The FM-1's freestanding compile (check_device.sh), the generators, the page's tables (tests/params.mjs), Wi-Fi frames
# (tests/wifi.mjs) and Link tab (tests/linktab.mjs), the host build, the engine and panel tests, and the simulator's
# scripts on a stand-in OS ROM (tests/rom_frames.mjs: no Roland data). With ALPHAJUNO_DATA set to the material folder,
# again with the developer's OS ROM built in, the user's ROM through the loader, and a render.
set -e
cd "$(dirname "$0")"
run() {
    ./build/test_engine
    ./build/test_beam
    ./build/test_arp
    ./build/test_seq
    ./build/test_chord
    ./build/test_extras
    ./build/test_link
    mkdir -p build/test-out
    node tests/rom_frames.mjs build/test-out
    for t in romload basic banks sysex arp seq chord; do
        ./build/sim tests/$t.txt build/test-out
    done
    node tests/extras.mjs build/test-out
}
tests/check_device.sh
(cd tools && python3 -m unittest -q test_gen)
node tests/params.mjs
node tests/wifi.mjs
node tests/linktab.mjs
ALPHAJUNO_DATA= ./build_host.sh
run
if [ -n "$ALPHAJUNO_DATA" ]; then
    ROM="$ALPHAJUNO_DATA/roms/raw/Roland_Alpha_Juno-2_v2.5U_IC24.BIN"
    ./build_host.sh
    ./build/test_engine "$ROM"
    node tests/rom_frames.mjs build/test-out "$ROM"
    ./build/sim tests/romload_real.txt build/test-out
    ./build/render "$ROM" 11 48,55,60,64,67,72 3 2 build/test-out/p11.wav
fi
