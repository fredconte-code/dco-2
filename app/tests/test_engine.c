/* Copyright (c) 2026 Conte Audio Lab */
/* Engine tests, without Roland's data. The OS port: the checksum of the test session on the synthetic image, the one
 * the Python models give (tools/check_firmware.py, which compares them half loop by half loop). The voice board: the
 * Python models' values (mb87123.py, hpf.py, ir3r05.py) and the synth's behaviour. The tone's record: tone.py's. The
 * tables and tones of our own: what tools/gen_tables.py promises, through the OS's arithmetic. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aj_params.h"
#include "aj_tables.h"
#include "aj_testdata.h"

static int failures;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static uint8_t img[AJ_ROM_BYTES];
static aj_event_t ev[1 << 15];
static aj_rom_t rom;
static aj_synth_t synth;

static void test_os_matches_python(void)
{
    /* check_firmware.py: 23,044 half loops, every one equal to control.py and engine.py */
    uint32_t crc = aj_run_session(img, 64, ev, (int)(sizeof ev / sizeof ev[0]), 0);
    CHECK(crc == 0x37DD2412u, "session checksum %08X, the models' 37DD2412", crc);
}

static void test_rom(void)
{
    CHECK(aj_rom_from_image(&rom, img, AJ_ROM_BYTES - 1) == -1, "a short image is refused");
    CHECK(aj_rom_from_image(&rom, img, AJ_ROM_BYTES) == 0, "the image is taken");
    CHECK(rom.word[0] == 127 && rom.slope[0] == 8, "word table: %u %u", rom.word[0], rom.slope[0]);
}

static void test_hpf(void)
{
    /* hpf.bilinear(setting, 44100) */
    static const float REF[4][5] = {
        {-0.72068258f, -0.0491095455f, 0.671573035f, -0.555514057f, -0.401222772f},
        {-0.7069436f, -1.4138872f, -0.7069436f, 1.4138872f, 0.4138872f},
        {-0.695237237f, 0.0f, 0.695237237f, -0.552994561f, -0.400179985f},
        {-0.670891177f, 0.0f, 0.670891177f, -0.48411761f, -0.371672697f},
    };
    int s, i;
    for (s = 0; s < 4; s++) {
        float b[3], a[3], got[5];
        aj_hpf_coefs(s, 44100.0f, b, a);
        got[0] = b[0], got[1] = b[1], got[2] = b[2], got[3] = a[1], got[4] = a[2];
        for (i = 0; i < 5; i++)
            CHECK(fabsf(got[i] - REF[s][i]) < 2e-5f, "HPF %d coefficient %d: %g, hpf.py %g", s, i, got[i], REF[s][i]);
    }
}

static void test_laws(void)
{
    /* ir3r05.py */
    CHECK(fabsf(aj_cutoff_hz(0) - 11.2f) < 1e-4f, "cutoff at CV 0: %g", aj_cutoff_hz(0));
    CHECK(fabsf(aj_cutoff_hz(360) - 22.4f) < 1e-4f, "cutoff at CV 360: %g", aj_cutoff_hz(360));
    CHECK(fabsf(aj_cutoff_hz(4095) / 29746.387f - 1.0f) < 1e-5f, "cutoff at full scale: %g", aj_cutoff_hz(4095));
    CHECK(aj_feedback(0) == 1.0f && fabsf(aj_feedback(2048) - 2.25f) < 1e-6f, "feedback");
    CHECK(fabsf(aj_feedback(4095) - 3.49939f) < 1e-4f, "feedback at full scale: %g", aj_feedback(4095));
    CHECK(fabsf(aj_dco_hz(4944, 1) - 442.03f) < 1e-2f, "the OS ROM's A4 word: %g", aj_dco_hz(4944, 1));
    CHECK(fabsf(aj_dco_hz(4944, 3) - 110.507f) < 1e-2f && fabsf(aj_dco_hz(4944, 0) - 884.06f) < 1e-2f, "ranges");
}

static void test_wave_levels(void)
{
    /* mb87123.level summed over the counter, weighted by (c mod 7) + 1 */
    static const struct {
        uint8_t e, f, pw;
        float sum;
    } REF[] = {
        {0x04, 0x10, 0, 2037.0f}, {0x01, 0x10, 0, 2043.0f}, {0x02, 0x10, 0, 1020.0f}, {0x03, 0x10, 64, 1532.0f},
        {0x03, 0x10, 201, 432.0f}, {0x08, 0x10, 0, 1273.253906f}, {0x0C, 0x10, 77, 1633.164062f},
        {0x10, 0x10, 0, 1084.382812f}, {0x14, 0x1C, 0, 2719.011719f}, {0x23, 0x1C, 130, 2027.0f},
        {0x47, 0x18, 15, 4635.666667f}, {0x8B, 0x14, 254, 1967.253906f}, {0xA5, 0x1C, 3, 5104.0f},
        {0xBF, 0x1F, 9, 2987.0f},
    };
    unsigned r;
    for (r = 0; r < sizeof REF / sizeof REF[0]; r++) {
        aj_wave_t w;
        float sum = 0.0f;
        uint32_t c;
        aj_wave_set(&w, REF[r].e, REF[r].f, REF[r].pw);
        for (c = 0; c < 1024; c++)
            sum += aj_wave_level(&w, c) * (float)(c % 7 + 1);
        CHECK(fabsf(sum - REF[r].sum) < 2e-3f, "wave %02X %02X pw %u: %g, mb87123.py %g", REF[r].e, REF[r].f,
              REF[r].pw, sum, REF[r].sum);
    }
}

/* the share of a signal's energy in its first harmonics, f0 being `cycles` in the n samples (exact DFT bins) */
static float harmonic_purity(const float *x, int n, int cycles, int harmonics)
{
    double total = 0.0, harm = 0.0, mean = 0.0;
    int i, h;
    for (i = 0; i < n; i++)
        mean += x[i];
    mean /= n;
    for (i = 0; i < n; i++)
        total += (x[i] - mean) * (x[i] - mean);
    for (h = 1; h <= harmonics; h++) {
        double re = 0.0, im = 0.0, w = 2.0 * 3.14159265358979 * h * cycles / n;
        for (i = 0; i < n; i++) {
            re += (x[i] - mean) * cos(w * i);
            im += (x[i] - mean) * sin(w * i);
        }
        harm += 2.0 * (re * re + im * im) / n;
    }
    return (float)(harm / total);
}

static void test_dco(void)
{
    /* the counter's whole cycle (1024 counts, the lowest sub) 65 times in 8192 samples, 126.03 samples a cycle: the
     * harmonics sit on exact bins and the aliases between them. The band-limited waves keep far less aliasing than
     * the naive ones, and the same mean. */
    static float bl[8192], nv[8192];
    static const uint8_t REGS[][3] = {{0x04, 0x10, 0}, {0x01, 0x10, 0}, {0x03, 0x10, 90}, {0x0C, 0x10, 90},
                                      {0x14, 0x10, 0}, {0x0B, 0x1C, 40}};
    unsigned r;
    int i, up;
    for (r = 0; r < sizeof REGS / sizeof REGS[0]; r++) {
        aj_wave_t w;
        aj_dco_t d;
        double mb = 0.0, mn = 0.0;
        float pb, pn;
        memset(&d, 0, sizeof d);
        aj_wave_set(&w, REGS[r][0], REGS[r][1], REGS[r][2]);
        d.inc = 65u << 19;                     /* 8.125 counts a sample */
        aj_dco_start(&d, &w);
        aj_dco_next(&d, &w);                   /* the one sample of latency */
        for (i = 0; i < 8192; i++) {
            nv[i] = aj_wave_level(&w, d.phase >> 22);
            bl[i] = aj_dco_next(&d, &w);
            mb += bl[i], mn += nv[i];
        }
        pb = harmonic_purity(bl, 8192, 65, 63);
        pn = harmonic_purity(nv, 8192, 65, 63);
        CHECK(fabs(mb - mn) / 8192.0 < 0.004, "wave %02X: means %g and %g", REGS[r][0], mb / 8192.0, mn / 8192.0);
        CHECK(1.0f - pb < 0.1f * (1.0f - pn), "wave %02X: aliasing %.2e of the band-limited wave, %.2e of the naive",
              REGS[r][0], 1.0f - pb, 1.0f - pn);
    }
    {                                          /* the pitch: one saw reset a cycle */
        aj_wave_t w;
        aj_dco_t d;
        float cycles = 8192.0f * aj_dco_hz(30000, 1) / AJ_RATE;
        memset(&d, 0, sizeof d);
        aj_wave_set(&w, 0x04, 0x10, 0);
        d.inc = (uint32_t)(aj_dco_hz(30000, 1) * (256.0f * 4194304.0f / AJ_RATE));
        aj_dco_start(&d, &w);
        for (i = 0; i < 8192; i++)
            bl[i] = aj_dco_next(&d, &w);
        for (up = 0, i = 2; i < 8192; i++)
            up += bl[i] < bl[i - 2] - 0.6f && !(bl[i - 1] < bl[i - 3] - 0.6f);
        CHECK(fabsf((float)up - cycles) <= 1.0f, "saw cycles %d, expected %g", up, cycles);
    }
}

static void test_vcf(void)
{
    /* the 4-pole loop: 1 / (1 + k) at DC; 1 / |k - 4| at the cutoff (prewarped: the analogue's value) */
    static const float KS[] = {1.0f, 2.25f, 3.5f};
    unsigned i;
    for (i = 0; i < 3; i++) {
        aj_vcf_t f;
        float k = KS[i], g = aj_tanf(3.14159265f * 1000.0f / AJ_RATE), peak = 0.0f, y = 0.0f;
        int n;
        memset(&f, 0, sizeof f);
        for (n = 0; n < 20000; n++)
            y = aj_vcf_step(&f, 1.0f, g, k);
        CHECK(fabsf(y - 1.0f / (1.0f + k)) < 1e-4f, "k %g: DC gain %g", k, y);
        memset(&f, 0, sizeof f);
        for (n = 0; n < 60000; n++) {
            y = aj_vcf_step(&f, aj_sinf(6.28318531f * 1000.0f * (float)n / AJ_RATE), g, k);
            if (n > 40000 && fabsf(y) > peak)
                peak = fabsf(y);
        }
        CHECK(fabsf(peak - 1.0f / fabsf(k - 4.0f)) < 0.01f / fabsf(k - 4.0f), "k %g: gain at fc %g, expected %g", k,
              peak, 1.0f / fabsf(k - 4.0f));
    }
}

/* a plain tone: saw at 8', cutoff open, the envelope at full while held, a short release, HPF flat */
static void plain_tone(uint8_t rec[AJ_TONE_BYTES], int chorus)
{
    memset(rec, 0, AJ_TONE_BYTES);
    rec[7] = 127;                              /* VCF CUTOFF */
    rec[11] = 127;                             /* VCA LEVEL */
    rec[15] = rec[17] = rec[19] = 127;         /* L1 L2 L3 */
    rec[20] = 50;                              /* T4 */
    rec[16] |= 0x80;                           /* b12: SAWTOOTH 1 */
    rec[20] |= 0x80;                           /* b16: HPF 1 */
    rec[22] |= 0x80;                           /* b18: DCO RANGE 8' */
    if (chorus)
        rec[4] |= 0x80;                        /* b00: CHORUS */
}

static float rms(const float *x, int n)
{
    double s = 0.0;
    int i;
    for (i = 0; i < n; i++)
        s += (double)x[i] * x[i];
    return (float)sqrt(s / n);
}

static void test_synth(void)
{
    static float l[AJ_OUT_RATE], r[AJ_OUT_RATE];
    uint8_t rec[AJ_TONE_BYTES];
    int i, cross = 0, first = -1, last = -1;
    float hz, want, jump = 0.0f;
    aj_synth_init(&synth, &rom, 0);
    plain_tone(rec, 0);
    aj_synth_tone(&synth, rec, 0);
    aj_synth_render_lr(&synth, l, r, 4410);
    CHECK(rms(l, 4410) < 1e-4f, "silent before a note: %g", rms(l, 4410));
    aj_synth_midi(&synth, 0x90, 69, 100);
    aj_synth_render_lr(&synth, l, r, AJ_OUT_RATE);
    CHECK(rms(l + 4410, 22050) > 0.01f, "a held note sounds: %g", rms(l + 4410, 22050));
    for (i = 0; i < AJ_OUT_RATE; i++) {
        CHECK(l[i] == l[i] && fabsf(l[i]) < 1.0f, "sample %d: %g", i, l[i]);
        if (l[i] != l[i] || fabsf(l[i]) >= 1.0f)
            break;
        CHECK(l[i] == r[i], "chorus off: both sides equal");
        if (l[i] != r[i])
            break;
    }
    for (i = 4410; i < AJ_OUT_RATE; i++)
        if (fabsf(l[i] - l[i - 2]) > jump)
            jump = fabsf(l[i] - l[i - 2]);
    jump *= 0.5f;
    for (i = 4410; i < AJ_OUT_RATE; i++)       /* the saw's resets (inverted by the HPF's stage) */
        if (fabsf(l[i] - l[i - 2]) > jump && (last < 0 || i - last > 20)) {
            if (first < 0)
                first = i;
            last = i, cross++;
        }
    hz = (float)(cross - 1) * AJ_OUT_RATE / (float)(last - first);
    want = aj_dco_hz(synth.w.word[0], 1);
    CHECK(fabsf(hz / want - 1.0f) < 0.002f, "pitch %g Hz, the word's %g", hz, want);
    CHECK(aj_synth_voices_on(&synth) == 1, "one voice: %d", aj_synth_voices_on(&synth));
    aj_synth_midi(&synth, 0x80, 69, 0);
    aj_synth_render_lr(&synth, l, r, AJ_OUT_RATE);
    aj_synth_render_lr(&synth, l, r, AJ_OUT_RATE);
    CHECK(rms(l + 22050, 22050) < 1e-3f, "released: %g", rms(l + 22050, 22050));

    plain_tone(rec, 1);                        /* the chorus: the two sides differ */
    aj_synth_tone(&synth, rec, 0);
    aj_synth_midi(&synth, 0x90, 60, 100);
    aj_synth_midi(&synth, 0x90, 64, 100);
    aj_synth_render_lr(&synth, l, r, AJ_OUT_RATE);
    {
        float d[4410];
        for (i = 0; i < 4410; i++)
            d[i] = l[AJ_OUT_RATE - 4410 + i] - r[AJ_OUT_RATE - 4410 + i];
        CHECK(rms(d, 4410) > 0.005f, "chorus on: the sides differ by %g", rms(d, 4410));
    }
}

/* The voices split between two cores give the same samples as one core: a stand-in for the other core runs the odd
 * voices at wait (after the even ones), and refuses one start in three (the caller runs them itself) */
static void (*split_fn)(void *);
static void *split_arg;
static int split_calls;
static int split_start(void (*fn)(void *), void *arg)
{
    if (++split_calls % 3 == 0)
        return 0;
    split_fn = fn, split_arg = arg;
    return 1;
}
static int split_wait(void)
{
    split_fn(split_arg);
    return 0;
}
static const aj_split_t SPLIT = {split_start, split_wait};

static void test_split(void)
{
    static aj_synth_t two;
    static float l1[AJ_OUT_RATE], r1[AJ_OUT_RATE], l2[AJ_OUT_RATE], r2[AJ_OUT_RATE];
    static const uint8_t notes[6] = {36, 48, 55, 60, 64, 67};
    uint8_t rec[AJ_TONE_BYTES];
    uint32_t seed = 12345u;
    int t, i, n, same = 1, heard = 0;
    aj_synth_init(&synth, &rom, 0);
    aj_synth_init(&two, &rom, 0);
    aj_synth_split(&two, &SPLIT);
    for (t = 0; t < 4 && same; t++) {
        for (i = 0; i < AJ_TONE_BYTES; i++) {  /* a random tone: pulse widths, PWM, the waves the OS rewrites */
            seed = seed * 1664525u + 1013904223u;
            rec[i] = (uint8_t)(seed >> 24);
        }
        aj_synth_tone(&synth, rec, 0);
        aj_synth_tone(&two, rec, 0);
        for (i = 0; i < 6; i++) {
            aj_synth_midi(&synth, 0x90, notes[i], (uint8_t)(40 + 15 * i));
            aj_synth_midi(&two, 0x90, notes[i], (uint8_t)(40 + 15 * i));
        }
        for (i = 0; i < AJ_OUT_RATE; i += n) {  /* blocks of odd lengths: batches cut anywhere */
            n = 37 + 11 * (i / 37 % 5);
            if (n > AJ_OUT_RATE - i)
                n = AJ_OUT_RATE - i;
            aj_synth_render_lr(&synth, l1 + i, r1 + i, (uint32_t)n);
            aj_synth_render_lr(&two, l2 + i, r2 + i, (uint32_t)n);
        }
        same = memcmp(l1, l2, sizeof l1) == 0 && memcmp(r1, r2, sizeof r1) == 0;
        CHECK(same, "tone %d: two cores' samples differ from one's", t);
        if (rms(l1, AJ_OUT_RATE) > 1e-3f)
            heard++;
        for (i = 0; i < 6; i++) {
            aj_synth_midi(&synth, 0x80, notes[i], 0);
            aj_synth_midi(&two, 0x80, notes[i], 0);
        }
    }
    CHECK(heard >= 2, "the random tones sound: %d of 4", heard);
    CHECK(split_calls > 100, "the other core used: %d batches", split_calls);
}

/* ------------------------------------------------------------------ the tables of our own --- */
#define TICK_S ((AJ_TICK_CYCLES_A + AJ_TICK_CYCLES_B) / 2e6)

/* a tone's loudest sample in a C major chord held 3 s (a low C alone at 16' and 32') */
#define HEARD 0.01f                     /* a tone's peak, of full scale, that counts as heard */

static float own_peak(const uint8_t rec[AJ_TONE_BYTES])
{
    static aj_synth_t syn;
    static float l[4410], r[4410];
    float pk = 0.0f;
    int i, k, low;
    aj_program_t p;
    aj_program_decode(&p, rec);
    low = p.p[P_DCO_RANGE] >= 2;
    aj_synth_init(&syn, &AJ_OWN_ROM, 0);
    aj_synth_tone(&syn, rec, 0);
    aj_synth_midi(&syn, 0x90, low ? 36 : 60, 100);
    if (!low) {
        aj_synth_midi(&syn, 0x90, 64, 100);
        aj_synth_midi(&syn, 0x90, 67, 100);
    }
    for (k = 0; k < 100 && pk <= HEARD; k++) {   /* up to 10 s: A-52 swells in over 3 s */
        aj_synth_render_lr(&syn, l, r, 4410);
        for (i = 0; i < 4410; i++)
            if (fabsf(l[i]) > pk)
                pk = fabsf(l[i]);
    }
    return pk;
}

static void own_tone(aj_program_t *p, uint8_t rec[AJ_TONE_BYTES], int lfo_rate, int dco_lfo)
{
    aj_program_init(p);
    p->p[P_LFO_RATE] = (uint8_t)lfo_rate;
    p->p[P_DCO_LFO] = (uint8_t)dco_lfo;
    aj_program_encode(p, rec);
}

/* voice A's word after a note settles, at a master tune, on a ROM's tables */
static int settled_word(const aj_rom_t *tables, int note, int tune)
{
    static aj_os_t os;
    aj_writes_t w;
    aj_program_t p;
    uint8_t rec[AJ_TONE_BYTES];
    int i;
    aj_os_init(&os, tables, 0);
    os.ram[AJ_RAM_MASTER_TUNE] = (uint8_t)tune;
    own_tone(&p, rec, 64, 0);
    aj_os_load_tone(&os, rec, 0);
    aj_os_receive(&os, 0x90, (uint8_t)note, 100);
    for (i = 0; i < 20; i++)
        aj_os_half_loop(&os, &w);
    return w.word[0];
}

static int own_word(int note, int tune) { return settled_word(&AJ_OWN_ROM, note, tune); }

/* A loaded OS ROM plays in the same key as our own tables (issue #4: it sounded a semitone up). The stand-in's words
 * start at 127, as the JU-2's do, and round from there: within 15 cents of the ROM's. */
static void test_rom_pitch(void)
{
    static const int NOTES[] = {36, 53, 60, 69, 84};
    unsigned i;
    for (i = 0; i < sizeof NOTES / sizeof NOTES[0]; i++) {
        float own = aj_dco_hz((uint16_t)own_word(NOTES[i], 0x80), 1);
        float image = aj_dco_hz((uint16_t)settled_word(&rom, NOTES[i], 0x80), 1);
        float cents = 1200.0f * log2f(image / own);
        CHECK(fabsf(cents) < 15.0f, "note %d: %.2f Hz on a ROM, %.2f on our tables (%.0f cents)", NOTES[i], image, own,
              cents);
    }
}

/* the player's own OS ROM (a developer's check, run_tests.sh): A4 where its TUNE display says */
static void test_real_rom_pitch(const char *path)
{
    static uint8_t os[AJ_ROM_BYTES];
    static aj_rom_t real;
    FILE *f = fopen(path, "rb");
    int ok = f && fread(os, 1, sizeof os, f) == sizeof os && aj_rom_from_image(&real, os, sizeof os) == 0;
    if (f)
        fclose(f);
    CHECK(ok, "%s is not a 16 KiB OS ROM", path);
    if (ok) {
        float a4 = aj_dco_hz((uint16_t)settled_word(&real, 69, 0x80), 1);
        float a4_440 = aj_dco_hz((uint16_t)settled_word(&real, 69, 0x6C), 1);
        CHECK(fabsf(a4 - 442.0f) < 0.3f, "the OS ROM's A4: %.2f Hz, the display's 442.0", a4);
        CHECK(fabsf(a4_440 - 440.0f) < 0.3f, "the OS ROM's A4 at master tune 6Ch: %.2f Hz, 440.0", a4_440);
    }
}

static void test_own_tables(void)
{
    static aj_os_t os;
    aj_writes_t w;
    aj_program_t p;
    aj_env_t e;
    uint8_t rec[AJ_TONE_BYTES];
    int i, ticks, up = 0, prev = 0, words[2000];
    double mean = 0.0, hz;
    float a4 = aj_dco_hz((uint16_t)own_word(69, 0x80), 1), a4_440 = aj_dco_hz((uint16_t)own_word(69, 0x6C), 1);
    float a5 = aj_dco_hz((uint16_t)own_word(81, 0x80), 1), c4 = aj_dco_hz((uint16_t)own_word(60, 0x80), 1);
    CHECK(fabsf(a4 - 442.0f) < 0.15f, "A4 at the default tune: %.2f Hz, the display's 442.0", a4);
    CHECK(fabsf(a4_440 - 440.0f) < 0.15f, "A4 at master tune 6Ch: %.2f Hz, the display's 440.0", a4_440);
    CHECK(fabsf(1200.0f * log2f(a5 / a4) - 1200.0f) < 2.0f, "an octave: %.1f cents", 1200.0f * log2f(a5 / a4));
    CHECK(fabsf(1200.0f * log2f(a4 / c4) - 900.0f) < 2.0f, "C4 to A4: %.1f cents", 1200.0f * log2f(a4 / c4));

    /* LFO RATE 100: the vibrato's 5.6 Hz (gen_tables.py TIME_ANCHORS, tone_kit.py) */
    aj_os_init(&os, &AJ_OWN_ROM, 0);
    own_tone(&p, rec, 100, 127);
    aj_os_load_tone(&os, rec, 0);
    aj_os_receive(&os, 0x90, 69, 100);
    for (i = 0; i < 400; i++)                      /* (the delay is 0: the LFO is in at once) */
        aj_os_half_loop(&os, &w);
    for (i = 0; i < 2000; i++) {
        aj_os_half_loop(&os, &w);
        words[i] = w.word[0];
        mean += words[i] / 2000.0;
    }
    for (i = 1; i < 2000; i++) {
        int above = words[i] > mean;
        up += above && !prev;
        prev = above;
    }
    hz = up / (2000 * TICK_S);
    CHECK(hz > 5.3 && hz < 5.9, "LFO RATE 100: %.2f Hz, 5.6 wanted", hz);

    /* T1 80: the attack takes 0.92 s */
    own_tone(&p, rec, 64, 0);
    p.p[P_T1] = 80;
    aj_program_encode(&p, rec);
    memset(&e, 0, sizeof e);
    for (ticks = 0; ticks < 2000 && !e.attack_done; ticks++)
        aj_env_step(&AJ_OWN_ROM, &e, rec, 1, 64);
    CHECK(fabs(ticks * TICK_S - 0.92) < 0.05, "T1 80: %.3f s, 0.92 wanted", ticks * TICK_S);

    for (i = 0; i < AJ_OWN_NBANKS * AJ_TONES; i++) { /* the banks' tones: valid, through the record and back, heard */
        const aj_program_t *own = &AJ_OWN_BANKS[i / AJ_TONES][i % AJ_TONES];
        aj_program_t back;
        CHECK(aj_program_valid(own), "own tone %c%d is not valid", 'A' + i / AJ_TONES, i % AJ_TONES);
        aj_program_encode(own, rec);
        aj_program_decode(&back, rec);
        CHECK(!memcmp(back.p, own->p, sizeof back.p) && !memcmp(back.name, own->name, 10),
              "own tone %c%d changes through its record", 'A' + i / AJ_TONES, i % AJ_TONES);
        CHECK(own_peak(rec) > HEARD, "tone %c%d (%.10s) is not heard in 10 s", 'A' + i / AJ_TONES, i % AJ_TONES,
              own->name);
    }
}

static int cmp_float(const void *a, const void *b)
{
    float x = *(const float *)a, y = *(const float *)b;
    return (x > y) - (x < y);
}

/* the chorus at its fastest on a held PWM saw (the rave tone): no clicks where DAC 15 steps (once a tick). The
 * loudest second difference in each 5 ms stays near the median's: a delay that jumped each tick put spikes 15 times it */
static void test_chorus_smooth(void)
{
    static aj_synth_t syn;
    static float l[44100], r[44100], win[600];
    aj_program_t p;
    uint8_t rec[AJ_TONE_BYTES];
    float med, top = 0.0f;
    int i, k, n = 0;
    aj_program_init(&p);
    p.p[P_DCO_RANGE] = 2;
    p.p[P_PULSE] = 3;
    p.p[P_SAW] = 3;
    p.p[P_PW_DEPTH] = 100;
    p.p[P_PWM_RATE] = 100;
    p.p[P_CUTOFF] = 90;
    p.p[P_CHORUS] = 1;
    p.p[P_CHORUS_RATE] = 127;
    aj_program_encode(&p, rec);
    aj_synth_init(&syn, &AJ_OWN_ROM, 0);
    aj_synth_tone(&syn, rec, 0);
    aj_synth_midi(&syn, 0x90, 48, 100);
    aj_synth_render_lr(&syn, l, r, 44100);                 /* (the chorus fading in) */
    for (k = 0; k < 3; k++) {
        aj_synth_render_lr(&syn, l, r, 44100);
        for (i = 0; i + 220 <= 44100 && n < 600; i += 220, n++) {
            float m = 0.0f;
            int j;
            for (j = i + 2; j < i + 220; j++) {
                float d = fabsf(l[j] - 2.0f * l[j - 1] + l[j - 2]);
                if (d > m)
                    m = d;
            }
            win[n] = m;
            if (m > top)
                top = m;
        }
    }
    qsort(win, (size_t)n, sizeof win[0], cmp_float);
    med = win[n / 2];
    CHECK(top < 3.0f * med, "chorus at rate 127: a spike %.1f times the median", top / med);
}

static void test_math(void)
{
    float x;
    for (x = -20.0f; x < 20.0f; x += 0.37f)
        CHECK(fabsf(aj_exp2f(x) / exp2f(x) - 1.0f) < 1e-6f, "exp2 %g", x);
    for (x = 0.01f; x < 1.4f; x += 0.01f)
        CHECK(fabsf(aj_tanf(x) / tanf(x) - 1.0f) < 2e-6f, "tan %g", x);
}

/* the record against tools/tone.py's encode (the stand-in tone of tests/rom_frames.mjs), both ways; every valid
 * program back from its record; the APR's order a permutation of the dial's */
static void test_params(void)
{
    static const uint8_t REC[AJ_TONE_BYTES] = {
        0x00, 0x00, 0x02, 0x00, 0x80, 0x00, 0x00, 0x5a, 0x1e, 0x28, 0x00, 0x6e, 0x40, 0x00, 0x00, 0x7f,
        0xa8, 0x64, 0x28, 0x5a, 0x9e, 0x12, 0x93, 0x00, 0x0d, 0x03, 0x3e, 0x08, 0x0d, 0x3e, 0x7e};
    static const uint8_t DIAL[AJ_NPARAM] = {1, 0, 0, 0, 0, 2, 0, 1, 0, 0, 0, 0, 0, 1, 90, 30, 40, 0,
                                            0, 0, 0, 110, 0, 0, 1, 64, 64, 0, 0, 127, 40, 100, 40, 90, 30, 0};
    aj_program_t p, q;
    uint8_t rec[AJ_TONE_BYTES], seen[AJ_NPARAM] = {0};
    uint32_t x = 99u;
    int i, n, bad = 0;
    aj_program_decode(&p, REC);
    CHECK(memcmp(p.p, DIAL, AJ_NPARAM) == 0 && strcmp(p.name, "STAND IN  ") == 0, "decode: tone.py's values, %s",
          p.name);
    aj_program_encode(&p, rec);
    CHECK(memcmp(rec, REC, AJ_TONE_BYTES) == 0, "encode: tone.py's record");
    for (n = 0; n < 500; n++) {
        for (i = 0; i < AJ_NPARAM; i++)
            p.p[i] = (uint8_t)(aj_lcg(&x) % (AJ_PARAM[i].max + 1u));
        for (i = 0; i < AJ_NAME_LEN; i++)
            p.name[i] = AJ_CHARS[aj_lcg(&x) % 64u];
        p.name[AJ_NAME_LEN] = 0;
        aj_program_encode(&p, rec);
        aj_program_decode(&q, rec);
        bad += !aj_program_valid(&p) || memcmp(&p, &q, sizeof p) != 0;
    }
    CHECK(bad == 0, "%d programs not the same back from their records", bad);
    aj_program_init(&p);
    CHECK(aj_program_valid(&p), "the plain tone is valid");
    for (i = 0; i < AJ_NPARAM; i++)
        seen[AJ_APR_PARAM[i]]++;
    for (i = 0, bad = 0; i < AJ_NPARAM; i++)
        bad += seen[i] != 1;
    CHECK(bad == 0, "the APR's order: every parameter once");
    CHECK(aj_apr_value(P_VCF_KEY, 15) == 120 && aj_from_apr(P_VCF_KEY, 127) == 15 && aj_from_apr(P_BEND_RANGE, 127) == 12,
          "the four-bit parameters as 0-127");
    for (i = 0, bad = 0; i <= 12; i++)
        bad += aj_apr_value(P_BEND_RANGE, i) != i || aj_from_apr(P_BEND_RANGE, i) != i
               || (i > 1 && aj_from_apr(P_BEND_RANGE, i << 3) != i);
    CHECK(bad == 0, "BEND RANGE raw, and from 2 on as 1.1.1 and before sent it: %d wrong", bad);
}

/* aj_env_step is the tick's envelope: voice A's level in the OS, a note held then released, tick by tick */
static void test_env_step(void)
{
    static aj_os_t os;
    aj_writes_t w;
    aj_env_t e;
    uint8_t rec[AJ_TONE_BYTES];
    int t, bad = 0, first = -1;
    memcpy(rec, rom.preset[5], AJ_TONE_BYTES);
    rec[2] = (uint8_t)(rec[2] | 0x50);         /* ENV KEY FOLLOW 5: the note counts */
    aj_os_init(&os, &rom, 0);
    aj_os_load_tone(&os, rec, 0);
    memset(&e, 0, sizeof e);
    aj_os_receive(&os, 0x90, 60, 100);
    for (t = 0; t < 900; t++) {
        int level;
        if (t == 600)
            aj_os_receive(&os, 0x80, 60, 0);
        aj_os_half_loop(&os, &w);
        aj_env_step(&rom, &e, rec, t <= 600, 64);   /* (the key's gate drops after the tick that took it up) */
        level = os.ram[AJ_RAM_LEVEL] | os.ram[AJ_RAM_LEVEL + 1] << 8;
        if (level != e.level && first < 0)
            first = t;
        bad += level != e.level;
    }
    CHECK(bad == 0, "%d ticks differ from the OS's envelope, the first %d", bad, first);
}

int main(int argc, char **argv)
{
    aj_synthetic_image(img);
    aj_rom_from_image(&rom, img, AJ_ROM_BYTES);
    test_os_matches_python();
    test_rom();
    test_hpf();
    test_laws();
    test_wave_levels();
    test_dco();
    test_vcf();
    test_synth();
    test_split();
    test_rom_pitch();
    if (argc > 1)
        test_real_rom_pitch(argv[1]);
    test_own_tables();
    test_chorus_smooth();
    test_math();
    test_params();
    test_env_step();
    if (failures) {
        printf("test_engine: %d failures\n", failures);
        return 1;
    }
    printf("test_engine: ok\n");
    return 0;
}
