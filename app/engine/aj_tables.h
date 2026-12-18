/* Copyright (c) 2026 Conte Audio Lab */
/* DCO-2's own tables and tones: what it plays when the player has loaded no ROM (tools/gen_tables.py,
 * tools/gen_tones.py write them). */
#pragma once
#include "aj_engine.h"
#include "aj_params.h"

extern const aj_rom_t AJ_OWN_ROM;                 /* aj_tables.c: the OS's five tables, ours; no presets */
#define AJ_OWN_NBANKS 8
extern const aj_program_t AJ_OWN_BANKS[AJ_OWN_NBANKS][AJ_TONES];  /* aj_tones.c: the build's eight banks, A .. H */
