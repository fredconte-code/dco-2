/* Copyright (c) 2026 Conte Audio Lab */
/* A developer's build may carry their own OS ROM (tools/gen_data.py -> build/gen/aj_data_gen.c, never committed);
 * a release carries none (engine/aj_data_none.c): the player loads theirs (ui/romload.h). */
#pragma once
#include <stdint.h>

const uint8_t *aj_rom_image_builtin(void);   /* AJ_ROM_BYTES, or 0 */
