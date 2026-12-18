/* Copyright (c) 2026 Conte Audio Lab */
/* Render one of the OS ROM's preset tones to a stereo WAV: render ROM.bin TONE NOTES SECONDS GATE OUT.wav
 * TONE 11..88 (the ROM's presets, bank A), NOTES comma-separated MIDI notes (a chord, velocity 100), GATE the seconds
 * the keys are held. Prints the CPU time the render took per second of audio. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aj_engine.h"
#include "hostio.h"

static aj_synth_t synth;
static uint8_t img[AJ_ROM_BYTES];
static aj_rom_t rom;

int main(int argc, char **argv)
{
    int tone, notes[16], nn = 0, i;
    float secs, gate, *l, *r;
    uint32_t n, gate_n, at;
    char *tok;
    FILE *f;
    clock_t t0;
    if (argc != 7) {
        fprintf(stderr, "usage: render ROM.bin TONE NOTES SECONDS GATE OUT.wav\n");
        return 2;
    }
    f = fopen(argv[1], "rb");
    if (!f || fread(img, 1, sizeof img, f) != sizeof img || aj_rom_from_image(&rom, img, sizeof img)) {
        fprintf(stderr, "render: %s is not a 16 KiB OS ROM\n", argv[1]);
        return 1;
    }
    fclose(f);
    tone = atoi(argv[2]);
    if (tone / 10 < 1 || tone / 10 > 8 || tone % 10 < 1 || tone % 10 > 8) {
        fprintf(stderr, "render: tone 11..88\n");
        return 2;
    }
    for (tok = strtok(argv[3], ","); tok && nn < 16; tok = strtok(0, ","))
        notes[nn++] = atoi(tok);
    secs = (float)atof(argv[4]);
    gate = (float)atof(argv[5]);
    n = (uint32_t)(secs * AJ_OUT_RATE);
    gate_n = (uint32_t)(gate * AJ_OUT_RATE);
    l = calloc(n, sizeof *l);
    r = calloc(n, sizeof *r);
    if (!l || !r)
        return 1;
    aj_synth_init(&synth, &rom, 0);
    aj_synth_tone(&synth, rom.preset[(tone / 10 - 1) * 8 + tone % 10 - 1], 1);
    t0 = clock();
    for (i = 0; i < nn; i++)
        aj_synth_midi(&synth, 0x90, (uint8_t)notes[i], 100);
    for (at = 0; at < n;) {
        uint32_t c = at < gate_n ? gate_n - at : n - at;
        if (c > n - at)
            c = n - at;
        aj_synth_render_lr(&synth, l + at, r + at, c);
        at += c;
        if (at == gate_n)
            for (i = 0; i < nn; i++)
                aj_synth_midi(&synth, 0x80, (uint8_t)notes[i], 0);
    }
    {
        float peak = 0.0f;
        for (at = 0; at < n; at++) {
            if (l[at] > peak || -l[at] > peak)
                peak = l[at] > 0.0f ? l[at] : -l[at];
            if (r[at] > peak || -r[at] > peak)
                peak = r[at] > 0.0f ? r[at] : -r[at];
        }
        printf("peak %.3f; %.1f ms of CPU a second of audio\n", peak,
               1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC / secs);
    }
    if (wav_write_lr(argv[6], l, r, n, AJ_OUT_RATE)) {
        fprintf(stderr, "render: cannot write %s\n", argv[6]);
        return 1;
    }
    return 0;
}
