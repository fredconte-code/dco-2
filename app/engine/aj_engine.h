/* Copyright (c) 2026 Conte Audio Lab */
/* DCO-2's engine: the Alpha Juno-2's OS (v2.5U) and a model of its voice board. Portable C99, no platform calls: the
 * FM-1 app and the host tools both drive it.
 *
 * Exact (aj_os.c, a port of the models engine.py, env.py and control.py, which equal the OS in the 8031
 * emulator): the sound engine's tick on the OS's own 256 bytes of internal RAM (LFOs, delay, portamento, envelopes,
 * every CV and DCO word), the MIDI receive interrupt, the note queue's voice allocation and hold, the tone load. The
 * tables come from the user's own OS ROM (aj_rom_from_image).
 *
 * Modelled (aj_voice.c, marked MODEL where a constant is a choice): the MB87123 DCO's waves (mb87123.py), the IR3R05
 * VCF (ir3r05.py, fitted to recordings) and VCA, the HPF (hpf.py, exact for the schematic's parts), the chorus. */
#pragma once
#include <stdint.h>

#define AJ_VOICES 6
#define AJ_TONES 64
#define AJ_TONE_BYTES 31       /* the packed tone record, as the ROM keeps its presets (tools/tone.py) */
#define AJ_ROM_BYTES 0x4000    /* the OS EPROM */
#define AJ_DAC_CHANNELS 16

/* ------------------------------------------------------------------ the OS's tables --- */
typedef struct {
    uint16_t time[128];        /* $3519: envelope and LFO time coefficients */
    uint8_t curve[128];        /* $33B9: a 0-127 response curve (depths, volume) */
    uint8_t porta[128];        /* $3485: portamento time to rate */
    uint16_t word[107];        /* $31F8: the DCO word at each semitone */
    uint16_t slope[107];       /* $32DB: the difference to the next semitone */
    uint8_t preset[AJ_TONES][AJ_TONE_BYTES];   /* $3800: the 64 preset tones */
    int has_presets;
} aj_rom_t;

/* the tables of a 16 KiB OS image; -1 when n is not 16 KiB */
int aj_rom_from_image(aj_rom_t *rom, const uint8_t *img, uint32_t n);

/* ------------------------------------------------------------------ the OS (aj_os.c) --- */
/* What one half of the main loop wrote: every DAC channel (12-bit; 11 and 12, voices D and E's VCAs, from before the
 * tick), the DCO words, $C00C twice (early in the tick and halfway), the wave switches and the latch. */
typedef struct {
    uint16_t dac[AJ_DAC_CHANNELS];
    uint16_t word[AJ_VOICES];
    uint8_t pw[2];
    uint8_t c00e, c00f;        /* SUB << 5 | SAW << 2 | PULSE; RANGE << 4 | SUB LEVEL << 2 | NOISE LEVEL */
    uint8_t latch;             /* $D000: bit 4 CHORUS, bits 5-6 HPF, bits 0-3 LEDs */
} aj_writes_t;

typedef struct {
    uint8_t ram[256];          /* the 80C32's internal RAM, at the OS's own addresses (rea.md) */
    const aj_rom_t *rom;
    const uint8_t (*memory)[AJ_TONE_BYTES];   /* the 64 memory tones (programs 0-63); 0: none */
} aj_os_t;

/* RAM addresses the app reads or sets */
enum {
    AJ_RAM_MODE = 0x2A,        /* bit 2 portamento on, bit 5 mono (not modelled: the queue stays poly) */
    AJ_RAM_SWITCHES = 0x2F,    /* bit 6 CHORUS; 0-5 the ENV MODEs */
    AJ_RAM_WAVES = 0x30,
    AJ_RAM_RANGES = 0x31,
    AJ_RAM_CHORUS_RATE = 0x32,
    AJ_RAM_TONE = 0x33,        /* $33-$51: the record's bytes 0-30, bit 7 cleared */
    AJ_RAM_PORTA_TIME = 0x6C,
    AJ_RAM_MASTER_TUNE = 0x6E, /* 0x80: A4 = 442.0 Hz on the TUNE display; 0x6C: 440.0 */
    AJ_RAM_PRESET_BEND = 0x6F,
    AJ_RAM_VOLUME = 0x71,
    AJ_RAM_PROGRAM = 0x7B,     /* bit 7: a program change waits */
    AJ_RAM_TONE_NUMBER = 0x7C,
    AJ_RAM_GATES = 0x54,
    AJ_RAM_KEY = 0xCF,         /* + v: the voice's key (bit 7 released) */
    AJ_RAM_VELOCITY = 0xDC,
    AJ_RAM_LEVEL = 0xE8        /* + 2v: the envelope level, low byte first */
};

void aj_os_init(aj_os_t *os, const aj_rom_t *rom, const uint8_t (*memory)[AJ_TONE_BYTES]);   /* as after boot */
/* the MIDI receive interrupt, one channel message (the channel already matched): 2 or 3 bytes */
void aj_os_receive(aj_os_t *os, uint8_t status, uint8_t d1, uint8_t d2);
/* one half of the main loop: voices D and E's VCAs, the queue, a program change waiting, the wave switches and the
 * latch, then the sound engine's tick */
void aj_os_half_loop(aj_os_t *os, aj_writes_t *w);
/* parts of it, for the tests and the app */
void aj_os_tick(aj_os_t *os, aj_writes_t *w);
void aj_os_process_queue(aj_os_t *os);
void aj_os_load_tone(aj_os_t *os, const uint8_t rec[AJ_TONE_BYTES], int preset);   /* $2CB2: envelopes restart */
void aj_os_set_tone(aj_os_t *os, const uint8_t rec[AJ_TONE_BYTES]);   /* the same unpacking, for an edit: no restart */
int aj_os_voices_on(const aj_os_t *os);                  /* voices whose envelope is above zero or gate on */

/* one voice's envelope as the tick runs it ($0D62), for the screens: the tone's T1-T4, L1-L3 and KEY FOLLOW from its
 * record, the key's note as the OS keeps it (MIDI note + 4), gate the key down (no hold). Start from all zero (a
 * note on) */
typedef struct {
    uint16_t level;            /* 0 .. 0x7FFF */
    uint8_t attack_done, t2_done;
} aj_env_t;
void aj_env_step(const aj_rom_t *rom, aj_env_t *e, const uint8_t rec[AJ_TONE_BYTES], int gate, int note);

/* ------------------------------------------------------------------ the voice board (aj_voice.c) --- */
#define AJ_RATE 88200          /* the voices' rate: twice the output's */
#define AJ_OUT_RATE 44100      /* the FM-1's: one half-band decimator after the voice mix */
#define AJ_TICK_CYCLES_A 4018  /* the two halves of the main loop, in machine cycles (1 us at 12 MHz): the */
#define AJ_TICK_CYCLES_B 4108  /* emulator's most common lengths (the panel's code moves them by a few cycles) */
#define AJ_CHUNK 64            /* output samples rendered together */

/* The pitch scale: a word is an increment at the DCO's 12 MHz clock, 2^27 a cycle at 8'. The OS ROM's word for A4
 * at the default tune, 4944, is then 442.0 Hz, as the TUNE display says. */
#define AJ_HZ_PER_WORD_8 (12.0e6f / 134217728.0f)

typedef struct {
    float fc_at_cv_0, cv_per_octave;      /* the cutoff law (ir3r05.py) */
    float k_at_cv_0, k_per_full_scale, k_max;
    float cv_smooth_ms;                   /* MODEL: the CV sample-and-holds' smoothing */
    float chorus_min_ms, chorus_max_ms;   /* MODEL: the BBDs' delay range */
    float chorus_wet;                     /* MODEL: the wet signal's level against the dry */
    float hz_per_word_8;
} aj_model_t;
extern aj_model_t aj_model;

/* The MB87123's waves (mb87123.py): the wave registers and $C00C are common to the six voices, so the wave's shape is
 * one table of breakpoints over the 10-bit counter, rebuilt when they change. Each voice reads it band-limited: the
 * waves are piecewise linear in the counter, so each jump gets a polyBLEP and each change of slope a polyBLAMP (one
 * sample of latency). */
#define AJ_MAX_BREAKS 80
typedef struct {
    uint32_t pos;              /* the counter position, 10 bits on top of 22 fraction bits */
    float jump, slope;         /* the value's jump; the slope's change, per count */
} aj_break_t;

typedef struct {
    uint8_t c00e, c00f, pw;
    uint8_t pulse, saw, sub;   /* the registers' fields */
    float sub_level, noise_level;
    int nbreak;
    aj_break_t brk[AJ_MAX_BREAKS];
} aj_wave_t;

typedef struct {
    uint32_t phase;            /* the counter, 10 bits on top of 22 fraction bits */
    uint32_t inc;
    int next;                  /* the next breakpoint's index */
    float prev;                /* the previous sample, still taking corrections */
} aj_dco_t;

typedef struct {
    float s[4];                /* the four one-pole stages' states (TPT) */
    float hp_x, hp_y;          /* the 6 Hz coupling high-pass (C20 into R23 + R24) */
} aj_vcf_t;

typedef struct {
    aj_dco_t dco;
    aj_vcf_t vcf;
    float vcf_cv, res_cv;      /* smoothed CVs (DAC steps) */
    float gain, gain_target;   /* the VCA, smoothed every sample */
    float g, k;                /* the filter's coefficient and feedback */
} aj_voice_t;

typedef struct {
    float b[3], a[3];          /* the HPF's biquad (hpf.py bilinear) at AJ_OUT_RATE */
    float x1, x2, y1, y2;
} aj_hpf_t;

#define AJ_CHORUS_LEN 1024     /* 23 ms at AJ_OUT_RATE */
#define AJ_HB_TAPS 31          /* the half-band decimator */
#define AJ_CTL 8               /* samples between the filters' coefficient updates (11 kHz) */
#define AJ_SEGS (2 * AJ_CHUNK / AJ_CTL + 4)   /* a batch's stretches: the updates', the half loops' and $C00C's cuts */
#define AJ_WAVES 4             /* a batch's waves: the one it starts with and those the OS writes in it */

/* a stretch of a batch, as each voice renders it: what the control side had set when it began */
typedef struct {
    float g, k, gain_target;
    uint32_t inc;
} aj_vseg_t;

typedef struct {
    int16_t start, len;        /* from the batch's first sample */
    uint8_t wave;              /* the wave in force (aj_synth_t.waves) */
    uint8_t wave_new;          /* it changed as the stretch began: the counters find their next breakpoint */
    aj_vseg_t v[AJ_VOICES];
} aj_seg_t;

/* another core (app.c): start runs fn(arg) there and answers 1, or 0 when there is none; wait answers 0 once it
 * has finished, else the caller runs fn itself */
typedef struct {
    int (*start)(void (*fn)(void *), void *arg);
    int (*wait)(void);
} aj_split_t;

typedef struct {
    aj_os_t os;
    aj_writes_t w;             /* the last half loop's writes */
    aj_wave_t wave;
    aj_voice_t v[AJ_VOICES];
    uint32_t noise;            /* the shared noise bit's LFSR (MODEL: the chip's generator is unknown) */
    uint32_t noise_acc;
    float noise_bit;
    int32_t until_tick;        /* the next half loop, in (us x AJ_RATE) units */
    int32_t until_pw;          /* $C00C's second write, halfway through the tick */
    int pw_pending;
    uint8_t half;              /* 0: the loop's first half (AJ_TICK_CYCLES_A), 1: the second */
    uint8_t hpf_setting;
    int ctl_left;              /* samples to the next coefficient update */
    aj_hpf_t hpf;
    float level, level_target; /* VCA LEVEL (DAC 7) and the volume and aftertouch (DAC 14) */
    float cv_coef, gain_coef;  /* the CVs' one-pole coefficients: per update, per sample */
    float hb[2 * AJ_HB_TAPS];
    int hb_pos;
    float eng[2 * AJ_CHUNK];
    /* a batch: the control side walks the OS's timeline first (aj_seg_t), then the voices render it, the odd ones on
     * the other core when there is one, each into its own buffer, summed in voice order */
    const aj_split_t *split;
    aj_seg_t seg[AJ_SEGS];
    int nseg, nwave, batch_at;
    aj_wave_t waves[AJ_WAVES];
    float nb[2 * AJ_CHUNK];    /* the noise bit, sample by sample */
    float vb[AJ_VOICES][2 * AJ_CHUNK];
    float chorus[AJ_CHORUS_LEN];
    uint32_t chorus_pos;
    float chorus_cv;           /* DAC 15, smoothed */
    float chorus_lfo[2];       /* the chorus's sweep: DAC 15 through two poles of a tick each (its steps inaudible) */
    float chorus_lp[2];        /* the BBDs' output filters */
    float chorus_mix;          /* 0 or 1, faded */
} aj_synth_t;

void aj_synth_init(aj_synth_t *s, const aj_rom_t *rom, const uint8_t (*memory)[AJ_TONE_BYTES]);
void aj_synth_midi(aj_synth_t *s, uint8_t status, uint8_t d1, uint8_t d2);   /* channel already matched */
void aj_synth_tone(aj_synth_t *s, const uint8_t rec[AJ_TONE_BYTES], int preset);
/* stereo: the chorus's two BBDs, one on each side (the JU-2's L and R outputs); r 0: their mix into l */
void aj_synth_render_lr(aj_synth_t *s, float *l, float *r, uint32_t n);
int aj_synth_voices_on(const aj_synth_t *s);
void aj_synth_split(aj_synth_t *s, const aj_split_t *split);   /* the odd voices on another core (0: none); after init */

/* parts, for the tests */
void aj_hpf_coefs(int setting, float rate, float b[3], float a[3]);
float aj_cutoff_hz(float vcf_cv);
float aj_feedback(float res_cv);
float aj_passband_gain(float res_cv);
float aj_dco_hz(uint16_t word, int range_code);
void aj_wave_set(aj_wave_t *w, uint8_t c00e, uint8_t c00f, uint8_t pw);
float aj_wave_level(const aj_wave_t *w, uint32_t counter);   /* the naive wave at an integer counter (mb87123.level) */
void aj_dco_start(aj_dco_t *d, const aj_wave_t *w);           /* after the wave changed: find the next breakpoint */
float aj_dco_next(aj_dco_t *d, const aj_wave_t *w);           /* one band-limited sample */
float aj_vcf_step(aj_vcf_t *f, float x, float g, float k);
