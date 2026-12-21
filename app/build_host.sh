#!/bin/sh
# Copyright (c) 2026 Conte Audio Lab
# Build the host tools into build/: the simulator (sim), the engine tests (test_engine) and the panel's tests (arp,
# seq, chord, extras, beam, Link's clock), the OS trace (trace, for the research's tools/check_firmware.py) and the renderer (render, on the
# user's own OS ROM). With ALPHAJUNO_DATA set to the material folder, the simulator has the developer's OS ROM built
# in (tools/gen_data.py -> build/gen/aj_data_gen.c, never committed); without it, its own tables until one is loaded.
set -e
cd "$(dirname "$0")"
CC="${CC:-cc}"
mkdir -p build/gen
DATA=engine/aj_data_none.c
if [ -n "$ALPHAJUNO_DATA" ]; then
    python3 tools/gen_data.py build/gen/aj_data_gen.c "$ALPHAJUNO_DATA/roms/raw/Roland_Alpha_Juno-2_v2.5U_IC24.BIN" \
        >/dev/null
    DATA=build/gen/aj_data_gen.c
fi
FLAGS="-O2 -std=c99 -Wall -Wextra -Wshadow -ffp-contract=off -Iengine -Iui -Itests -Ihost"
ENGINE="engine/aj_os.c engine/aj_voice.c engine/aj_params.c engine/aj_tables.c engine/aj_tones.c"
UI="ui/gfx.c ui/aj_app.c ui/arp.c ui/seq.c ui/chord.c ui/extras.c ui/ui.c ui/splash.c ui/beam.c ui/romload.c"
$CC $FLAGS -o build/sim host/sim.c host/hostio.c $ENGINE $UI $DATA -lm
$CC $FLAGS -o build/test_engine tests/test_engine.c $ENGINE -lm
$CC $FLAGS -o build/trace host/trace.c $ENGINE
$CC $FLAGS -o build/render host/render.c host/hostio.c $ENGINE
$CC $FLAGS -o build/test_beam tests/test_beam.c ui/beam.c
$CC $FLAGS -o build/test_arp tests/test_arp.c ui/arp.c
$CC $FLAGS -o build/test_seq tests/test_seq.c ui/seq.c ui/arp.c
$CC $FLAGS -o build/test_chord tests/test_chord.c ui/chord.c
$CC $FLAGS -o build/test_extras tests/test_extras.c ui/extras.c ui/arp.c ui/seq.c ui/chord.c
$CC $FLAGS -o build/test_link tests/test_link.c ui/link_clock.c
echo "built: build/sim build/test_engine build/trace build/render build/test_beam build/test_arp build/test_seq" \
     "build/test_chord build/test_extras build/test_link ($DATA)"
