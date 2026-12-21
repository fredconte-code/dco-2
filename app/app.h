/* Copyright (c) 2026 Conte Audio Lab */
/* DCO-2 for the FM-1: the app's half of the contract with fm1-base (its template's app.h, MPL-2.0 platform).
 * This directory is the fm1-base app: base/tools/build.py app (see README.md). */
#pragma once
#include <stdint.h>
#include "plat.h"

/* the flash erased in windows of about 1 ms with the sound on between them: presets are saved while the sequencer plays */
#ifndef FM1B_ERASE_SLICED
#define FM1B_ERASE_SLICED 1
#endif
#define APP_NAME "DCO-2"
#define APP_SPLASH_RGB RGB(255, 84, 64)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
#define APP_BLE_AT_BOOT 1
#define APP_SYSEX                        /* the MKS-50's tone SysEx over USB (APR, IPR) and ours, and the ROM loader's
                                          * (ui/romload.h) */
int app_sysex(const uint8_t *p, uint32_t n);
#define APP_SPLASH                       /* the boot screen: the DCO-2 lettering over the DCO's waves (ui/splash.c) */
void app_splash(void);

/* the store: banks A .. D (64 tone records each) and the settings (ui/aj_app.h STORE_*), the panel calibration and
 * Bluetooth's pairings (the platform's), then banks E .. H, then the Wi-Fi networks kept with their mode (the
 * platform's, PLAT_WIFI_STORE_SIZE: Ableton Link's network); each added after the others, so the numbers before them
 * are kept; two 4 KiB sectors each. The ROM loader's region is at the data area's start (app.c RL_BASE) */
enum { OBJ_BANK_A, OBJ_BANK_B, OBJ_BANK_C, OBJ_BANK_D, OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_BANK_E, OBJ_BANK_F,
       OBJ_BANK_G, OBJ_BANK_H, OBJ_WIFI, OBJ_NOBJ };
#define APP_STORE_MAP {0xD4000u, 0xD6000u, 0xD8000u, 0xDA000u, 0xFC000u, 0xDC000u, 0xDE000u, \
                       0xCC000u, 0xCE000u, 0xD0000u, 0xD2000u, 0xCA000u}

/* the contract: the platform calls these */
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks (fm1-base host/plat_host.c "expect"): program, param, value, page, voices, rom */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
