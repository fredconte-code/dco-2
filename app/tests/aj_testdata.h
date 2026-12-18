/* Copyright (c) 2026 Conte Audio Lab */
/* What the OS's checks run on without Roland's data: a synthetic 16 KiB image (tables of the right shapes from
 * formulas of our own, and 64 tones of random bytes, so every switch and range comes up) and a seeded session of
 * MIDI per tone. host/trace.c prints the session; tools/check_firmware.py runs the Python models on the same image and
 * events, and tests/test_engine.c keeps the checksum they agree on. */
#pragma once
#include <stdint.h>

#include "aj_engine.h"
#include "aj_math.h"

static uint32_t aj_lcg(uint32_t *x)
{
    *x = *x * 1103515245u + 12345u;
    return *x >> 16;
}

static void aj_put16(uint8_t *img, int a, uint32_t v)
{
    img[a] = (uint8_t)(v >> 8);
    img[a + 1] = (uint8_t)v;
}

static void aj_synthetic_image(uint8_t img[AJ_ROM_BYTES])
{
    uint32_t x = 2502u, w[108];
    int i;
    for (i = 0; i < AJ_ROM_BYTES; i++)
        img[i] = 0;
    for (i = 0; i < 128; i++) {                 /* time: fast to slow, with the low bits jittered */
        float k = 65535.0f - 64800.0f * aj_exp2f(-(float)i / 9.0f);
        aj_put16(img, 0x3519 + 2 * i, ((uint32_t)k & 0xFFF0u) | (aj_lcg(&x) & 0xF));
        img[0x33B9 + i] = (uint8_t)(i * i / 127);                     /* curve */
        img[0x3485 + i] = (uint8_t)(1.0f + 254.0f * aj_exp2f(-(float)i / 11.0f));   /* portamento */
    }
    for (i = 0; i < 108; i++)
        w[i] = (uint32_t)(127.0f * aj_exp2f((float)i / 12.0f) + 0.5f);
    for (i = 0; i < 107; i++) {
        aj_put16(img, 0x31F8 + 2 * i, w[i]);
        aj_put16(img, 0x32DB + 2 * i, w[i + 1] - w[i]);
    }
    for (i = 0; i < AJ_TONES * AJ_TONE_BYTES; i++)
        img[0x3800 + i] = (uint8_t)aj_lcg(&x);
}

typedef struct {
    uint32_t half;             /* received before this half of the main loop */
    uint8_t n, b[3];
} aj_event_t;

#define AJ_SLOT 360            /* halves a tone plays: 1.46 s */

static int aj_add(aj_event_t *ev, int n, int max, uint32_t half, int len, int b0, int b1, int b2)
{
    if (n < max) {
        ev[n].half = half, ev[n].n = (uint8_t)len;
        ev[n].b[0] = (uint8_t)b0, ev[n].b[1] = (uint8_t)b1, ev[n].b[2] = (uint8_t)b2;
        n++;
    }
    return n;
}

/* per tone a program change (memory and presets in turn), portamento, volume, then a seeded run over a few keys (held,
 * released, struck again, more than six), hold, the controllers, all notes off, omni and local; all keys up at the
 * end. Mono on is left out (not modelled). Sorted by half. */
static int aj_script(aj_event_t *ev, int max, int tones)
{
    int n = 0, i;
    for (i = 0; i < tones; i++) {
        uint32_t x = 7u + 31u * (uint32_t)i, t0 = (uint32_t)i * AJ_SLOT + 2u, t;
        int keys[9], held[9] = {0}, k;
        n = aj_add(ev, n, max, t0, 2, 0xC0, i % 2 == 0 ? i % 64 : 64 + (i * 7) % 64, 0);
        n = aj_add(ev, n, max, t0 + 1, 3, 0xB0, 0x41, i % 3 == 1 ? 0x7F : 0x00);
        n = aj_add(ev, n, max, t0 + 1, 3, 0xB0, 0x05, (int)(aj_lcg(&x) % 128));
        n = aj_add(ev, n, max, t0 + 2, 3, 0xB0, 0x07, 40 + (int)(aj_lcg(&x) % 88));
        for (k = 0; k < 9; k++)
            keys[k] = 36 + (int)(aj_lcg(&x) % 60);
        keys[7] = 5, keys[8] = 127;            /* two that the interrupt folds */
        for (t = t0 + 6; t < t0 + AJ_SLOT - 70; t += 1 + aj_lcg(&x) % 9) {
            uint32_t r = aj_lcg(&x) % 100;
            k = (int)(aj_lcg(&x) % 9);
            if (r < 40) {
                n = aj_add(ev, n, max, t, 3, 0x90, keys[k], 1 + (int)(aj_lcg(&x) % 127));
                held[k] = 1;
            } else if (r < 62) {
                n = aj_add(ev, n, max, t, 3, aj_lcg(&x) % 2 ? 0x80 : 0x90, keys[k], 0);
                held[k] = 0;
            } else if (r < 67) {
                n = aj_add(ev, n, max, t, 3, 0xB0, 0x40, aj_lcg(&x) % 2 ? 0x7F : 0x00);
            } else if (r < 74) {
                n = aj_add(ev, n, max, t, 3, 0xB0, 0x01, (int)(aj_lcg(&x) % 128));
            } else if (r < 81) {
                /* drawn in order: C leaves the order of a call's arguments open, and gcc and clang differ */
                int lo = (int)(aj_lcg(&x) % 128), hi = (int)(aj_lcg(&x) % 128);
                n = aj_add(ev, n, max, t, 3, 0xE0, lo, hi);
            } else if (r < 88) {
                n = aj_add(ev, n, max, t, 2, 0xD0, (int)(aj_lcg(&x) % 128), 0);
            } else if (r < 91) {
                n = aj_add(ev, n, max, t, 3, 0xB0, 0x41, aj_lcg(&x) % 2 ? 0x7F : 0x00);
            } else if (r < 93) {
                n = aj_add(ev, n, max, t, 3, 0xB0, 0x7B, 0);
            } else if (r < 95) {
                n = aj_add(ev, n, max, t, 3, 0xB0, aj_lcg(&x) % 2 ? 0x7C : 0x7D, 0);
            } else if (r < 97) {
                n = aj_add(ev, n, max, t, 3, 0xB0, 0x7A, aj_lcg(&x) % 2 ? 0x7F : 0x00);
            } else {
                n = aj_add(ev, n, max, t, 3, 0xB0, 0x7F, 0);   /* poly on: all notes off */
            }
        }
        t = t0 + AJ_SLOT - 60;
        for (k = 0; k < 9; k++)
            if (held[k])
                n = aj_add(ev, n, max, t, 3, 0x80, keys[k], 0);
        n = aj_add(ev, n, max, t + 1, 3, 0xB0, 0x40, 0x00);
        n = aj_add(ev, n, max, t + 1, 3, 0xB0, 0x7A, 0x7F);
        n = aj_add(ev, n, max, t + 2, 3, 0xB0, 0x01, 0x00);
        n = aj_add(ev, n, max, t + 2, 3, 0xE0, 0x00, 0x40);
        n = aj_add(ev, n, max, t + 2, 2, 0xD0, 0x00, 0);
    }
    return n;
}

/* the CRC-32 (zlib's) of what each half loop leaves: the RAM, then the writes */
static uint32_t aj_crc(uint32_t crc, const uint8_t *p, int n)
{
    int i, k;
    crc = ~crc;
    for (i = 0; i < n; i++) {
        crc ^= p[i];
        for (k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xEDB88320u & -(crc & 1u));
    }
    return ~crc;
}

static uint32_t aj_crc_half(uint32_t crc, const aj_os_t *os, const aj_writes_t *w)
{
    uint8_t b[16 * 2 + 6 * 2 + 5];
    int i;
    for (i = 0; i < 16; i++)
        b[2 * i] = (uint8_t)w->dac[i], b[2 * i + 1] = (uint8_t)(w->dac[i] >> 8);
    for (i = 0; i < 6; i++)
        b[32 + 2 * i] = (uint8_t)w->word[i], b[33 + 2 * i] = (uint8_t)(w->word[i] >> 8);
    b[44] = w->pw[0], b[45] = w->pw[1], b[46] = w->c00e, b[47] = w->c00f, b[48] = w->latch;
    crc = aj_crc(crc, os->ram, 256);
    return aj_crc(crc, b, (int)sizeof b);
}

/* the session on an image: the CRC of every half loop's state. each(): the boot's RAM (half ~0, no writes), the
 * events received before a half (no writes), the half's state (no events) */
static uint32_t aj_run_session(const uint8_t img[AJ_ROM_BYTES], int tones, aj_event_t *ev, int max,
                               void (*each)(uint32_t half, const aj_os_t *os, const aj_writes_t *w, const aj_event_t *e,
                                            int ne))
{
    static aj_rom_t rom;
    static aj_os_t os;
    aj_writes_t w;
    int n = aj_script(ev, max, tones), j = 0;
    uint32_t half, crc = 0, halves = (uint32_t)tones * AJ_SLOT + 4;
    aj_rom_from_image(&rom, img, AJ_ROM_BYTES);
    aj_os_init(&os, &rom, rom.preset);          /* the memory tones: the image's presets too */
    if (each)
        each(0xFFFFFFFFu, &os, 0, 0, 0);
    for (half = 0; half < halves; half++) {
        int j0 = j;
        while (j < n && ev[j].half == half) {
            aj_os_receive(&os, ev[j].b[0], ev[j].b[1], ev[j].b[2]);
            j++;
        }
        if (each && j > j0)
            each(half, &os, 0, ev + j0, j - j0);
        aj_os_half_loop(&os, &w);
        crc = aj_crc_half(crc, &os, &w);
        if (each)
            each(half, &os, &w, 0, 0);
    }
    return crc;
}
