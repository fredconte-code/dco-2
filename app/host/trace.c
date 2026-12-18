/* Copyright (c) 2026 Conte Audio Lab */
/* The OS part of the engine, traced: trace [--rom ROM.bin] [--tones N] [--image OUT.bin]
 * Runs the test session (tests/aj_testdata.h) on the user's OS ROM, or on the synthetic image without one, and prints
 * the RAM the boot leaves, then per half loop the MIDI received before it and what it left: the RAM and the writes.
 * tools/check_firmware.py runs the Python models on the same and compares. --image writes the image used. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aj_testdata.h"

static uint8_t img[AJ_ROM_BYTES];
static aj_event_t ev[1 << 15];

static void hex(const uint8_t *p, int n)
{
    int i;
    for (i = 0; i < n; i++)
        printf("%02X", p[i]);
}

static void each(uint32_t half, const aj_os_t *os, const aj_writes_t *w, const aj_event_t *e, int ne)
{
    int i, k;
    if (!w && !ne) {
        printf("init ");
        hex(os->ram, 256);
        printf("\n");
        return;
    }
    if (!w) {
        for (i = 0; i < ne; i++) {
            printf("midi %u ", half);
            for (k = 0; k < e[i].n; k++)
                printf("%02X", e[i].b[k]);
            printf("\n");
        }
        return;
    }
    printf("half %u ", half);
    hex(os->ram, 256);
    printf(" ");
    for (i = 0; i < 16; i++)
        printf("%s%03X", i ? "," : "", w->dac[i]);
    printf(" ");
    for (i = 0; i < 6; i++)
        printf("%s%04X", i ? "," : "", w->word[i]);
    printf(" %02X,%02X %02X %02X %02X\n", w->pw[0], w->pw[1], w->c00e, w->c00f, w->latch);
}

int main(int argc, char **argv)
{
    const char *rom = 0, *out = 0;
    int tones = 64, i;
    uint32_t crc;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--rom") && i + 1 < argc)
            rom = argv[++i];
        else if (!strcmp(argv[i], "--tones") && i + 1 < argc)
            tones = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--image") && i + 1 < argc)
            out = argv[++i];
        else {
            fprintf(stderr, "usage: trace [--rom ROM.bin] [--tones N] [--image OUT.bin]\n");
            return 2;
        }
    }
    if (rom) {
        FILE *f = fopen(rom, "rb");
        size_t n = f ? fread(img, 1, sizeof img, f) : 0;
        if (!f || n != sizeof img || fgetc(f) != EOF) {
            fprintf(stderr, "trace: %s is not a 16 KiB OS ROM\n", rom);
            return 1;
        }
        fclose(f);
    } else {
        aj_synthetic_image(img);
    }
    if (out) {
        FILE *f = fopen(out, "wb");
        if (!f || fwrite(img, 1, sizeof img, f) != sizeof img || fclose(f)) {
            fprintf(stderr, "trace: cannot write %s\n", out);
            return 1;
        }
    }
    setvbuf(stdout, 0, _IOLBF, 0);
    crc = aj_run_session(img, tones, ev, (int)(sizeof ev / sizeof ev[0]), each);
    printf("crc %08X\n", crc);
    return 0;
}
