/* Copyright (c) 2026 Conte Audio Lab */
/* The voice board, driven by what the OS writes (aj_os.c): the MB87123 DCO (mb87123.py), the IR3R05 VCF and VCA
 * (ir3r05.py), the HPF (hpf.py) and the chorus, at AJ_RATE, the main loop's two halves at their own lengths in machine
 * cycles; then one half-band decimator to AJ_OUT_RATE. The constants that are choices, not measurements, are in
 * aj_model and marked MODEL. */
#include "aj_engine.h"
#include "aj_libc.h"
#include "aj_math.h"

aj_model_t aj_model = {
    11.2f, 360.0f,             /* ir3r05.py: the cutoff at CV 0, DAC steps per octave */
    1.0f, 2.5f, 3.98f,         /* ir3r05.py: the feedback at CV 0, per full scale, its ceiling */
    1.0f,                      /* MODEL: the CVs' sample-and-hold smoothing, ms */
    1.7f, 5.3f,                /* MODEL: the BBDs' delay range, ms (a Juno-60's; the JU-2's clock law is unknown) */
    0.8f,                      /* MODEL: the chorus's wet level against the dry */
    AJ_HZ_PER_WORD_8_DISPLAY,  /* the pitch scale: the TUNE display's (rea.md, "Pitch") */
};

#define US 1000000             /* until_tick's units a sample: us x AJ_RATE */
#define FRAC 22                /* the counter's fraction bits */
#define VCA_FULL 4095.0f
#define VOLUME_FULL 3048.0f    /* DAC 14 at full volume without aftertouch: 127 x 0xC0 >> 3 */
#define OUT_GAIN 0.06f         /* MODEL: the mix at the FM-1's full scale (the loudest preset, a six-note chord, ~ 0.9) */
#define NOISE_HZ 46875u        /* MODEL: the noise bit's rate, 12 MHz / 256 */

/* ------------------------------------------------------------------ laws --- */

float aj_cutoff_hz(float vcf_cv) { return aj_model.fc_at_cv_0 * aj_exp2f(vcf_cv / aj_model.cv_per_octave); }

float aj_feedback(float res_cv)
{
    float k = aj_model.k_at_cv_0 + aj_model.k_per_full_scale * res_cv / 4096.0f;
    return k < aj_model.k_max ? k : aj_model.k_max;
}

/* the 4-pole loop's passband, 1 / (1 + k), made 1 at the lowest resonance: more resonance thins the bass, as in an
 * OTA ladder (MODEL: the recordings' frame gains could not separate it, ir3r05.py) */
float aj_passband_gain(float res_cv) { return (1.0f + aj_model.k_at_cv_0) / (1.0f + aj_feedback(res_cv)); }

float aj_dco_hz(uint16_t word, int range_code)
{
    static const float octave[4] = {2.0f, 1.0f, 0.5f, 0.25f};   /* 4' 8' 16' 32' */
    return (float)word * aj_model.hz_per_word_8 * octave[range_code & 3];
}

/* ------------------------------------------------------------------ the HPF (hpf.py) --- */

#define R11 27e3f
#define R16 1e6f
#define R17 1e6f
#define R18 47e3f
#define R19 10e3f
#define R20 47e3f
#define C5 0.015e-6f
#define C6 0.0047e-6f
#define C7 0.1e-6f
#define C10 100e-12f

/* the s-domain transfer function's coefficients, s^2 s 1: -Zf(s) Y(s), Zf = R18 / (1 + s R18 C10) */
static void hpf_analog(int setting, float num[3], float den[3])
{
    float yn1, yn0, yd1, yd0;                  /* Y = (yn1 s + yn0) / (yd1 s + yd0) */
    if (setting == 0) {                        /* X0 (1/R20) and Y0's low-pass, R11-C7-R19 */
        yn1 = R11 * R19 * C7, yn0 = R11 + R19 + R20;
        yd1 = R20 * R11 * R19 * C7, yd0 = R20 * (R11 + R19);
    } else if (setting == 1) {
        yn1 = 0.0f, yn0 = 1.0f, yd1 = 0.0f, yd0 = R20;
    } else {                                   /* C into R (to ground) and R20 */
        float c = setting == 2 ? C5 : C6, r = setting == 2 ? R16 : R17;
        yn1 = c, yn0 = 0.0f, yd1 = R20 * c, yd0 = R20 / r + 1.0f;
    }
    num[0] = 0.0f, num[1] = -R18 * yn1, num[2] = -R18 * yn0;
    den[0] = R18 * C10 * yd1, den[1] = R18 * C10 * yd0 + yd1, den[2] = yd0;
}

void aj_hpf_coefs(int setting, float rate, float b[3], float a[3])
{
    float num[3], den[3], k = 2.0f * rate, kk = k * k, a0;
    hpf_analog(setting & 3, num, den);
    a0 = den[0] * kk + den[1] * k + den[2];
    b[0] = (num[0] * kk + num[1] * k + num[2]) / a0;
    b[1] = (2.0f * num[2] - 2.0f * num[0] * kk) / a0;
    b[2] = (num[0] * kk - num[1] * k + num[2]) / a0;
    a[0] = 1.0f;
    a[1] = (2.0f * den[2] - 2.0f * den[0] * kk) / a0;
    a[2] = (den[0] * kk - den[1] * k + den[2]) / a0;
}

static float hpf_step(aj_hpf_t *h, float x)
{
    float y = h->b[0] * x + h->b[1] * h->x1 + h->b[2] * h->x2 - h->a[1] * h->y1 - h->a[2] * h->y2;
    h->x2 = h->x1, h->x1 = x, h->y2 = h->y1, h->y1 = y;
    return y;
}

/* ------------------------------------------------------------------ the DCO (mb87123.py) --- */

static int cbit(uint32_t c, int k) { return (int)(c >> k & 1); }

/* the wave on a stretch where the counter's bits are those of c and the PWM gate is `gate`: const + saw_on x ramp */
static float wave_const(const aj_wave_t *w, uint32_t c, int gate, int *saw_on)
{
    int b4 = cbit(c, 4), b5 = cbit(c, 5), b6 = cbit(c, 6), b7 = cbit(c, 7), b8 = cbit(c, 8), b9 = cbit(c, 9);
    int pulse = 0, saw = 0, sub = 0;
    switch (w->pulse) {
    case 1: pulse = b7; break;
    case 2: pulse = b7 & b6; break;
    case 3: pulse = b7 & gate; break;
    default: break;
    }
    switch (w->saw) {
    case 1: saw = 1; break;
    case 2: saw = b6; break;
    case 3: saw = gate; break;
    case 4: saw = b4; break;
    case 5: saw = b6 & b4; break;
    default: break;
    }
    switch (w->sub) {
    case 0: sub = b8; break;
    case 1: sub = b8 & b7; break;
    case 2: sub = b8 & b6; break;
    case 3: sub = b8 & b5; break;
    case 4: sub = b9; break;
    case 5: sub = b9 & b8; break;
    default: break;
    }
    *saw_on = saw;
    return (float)pulse + (float)sub * w->sub_level;
}

/* the PWM gate at a position in half counts: high from pw / 2 counts into each half cycle on */
static int gate_at(const aj_wave_t *w, uint32_t half_counts) { return (int)(half_counts % 256u) >= (int)w->pw; }

float aj_wave_level(const aj_wave_t *w, uint32_t counter)
{
    int saw;
    float k;
    counter &= 0x3FF;
    k = wave_const(w, counter, gate_at(w, counter * 2u), &saw);
    return k + (float)saw * (float)(counter & 0xFF) / 256.0f;
}

/* the value (continuous ramp) just before (side -1) or after (+1) a position in half counts */
static float value_beside(const aj_wave_t *w, uint32_t x2, int side, int *saw)
{
    uint32_t q = (x2 * 2u + 4096u + (uint32_t)side) % 4096u;   /* in quarter counts: never on a breakpoint */
    float k = wave_const(w, q / 4u, gate_at(w, q / 2u), saw);
    float ramp = (float)((x2 % 512u)) / 512.0f;                       /* the saw: (x mod 256) / 256 */
    if (side < 0 && x2 % 512u == 0)
        ramp = 1.0f;
    return k + (float)*saw * ramp;
}

void aj_wave_set(aj_wave_t *w, uint8_t c00e, uint8_t c00f, uint8_t pw)
{
    uint32_t block, off, gate_off = pw;        /* the gate's threshold in half counts within each 128 */
    w->c00e = c00e, w->c00f = c00f, w->pw = pw;
    w->pulse = c00e & 3, w->saw = c00e >> 2 & 7, w->sub = c00e >> 5 & 7;
    w->sub_level = (float)(c00f >> 2 & 3) / 3.0f;
    w->noise_level = (float)(c00f & 3) / 3.0f;
    w->nbreak = 0;
    for (block = 0; block < 8; block++) {
        for (off = 0; off < 256; off++) {      /* half counts: multiples of 16 counts, and the gate's threshold */
            uint32_t x2 = block * 256u + off;
            int sa, sb;
            float jump, slope;
            if (off % 32u != 0 && off != gate_off)
                continue;
            jump = value_beside(w, x2, 1, &sa) - value_beside(w, x2, -1, &sb);
            slope = (float)(sa - sb) / 256.0f;
            if (jump != 0.0f || slope != 0.0f) {
                aj_break_t *b = &w->brk[w->nbreak++];
                b->pos = x2 << (FRAC - 1);
                b->jump = jump;
                b->slope = slope;
            }
        }
    }
}

void aj_dco_start(aj_dco_t *d, const aj_wave_t *w)
{
    int i;
    d->next = 0;
    for (i = 0; i < w->nbreak; i++)            /* the first breakpoint past the counter */
        if (w->brk[i].pos > d->phase) {
            d->next = i;
            return;
        }
}

float aj_dco_next(aj_dco_t *d, const aj_wave_t *w)
{
    uint32_t p0 = d->phase, p1 = p0 + d->inc, c = p1 >> FRAC;
    int saw, n;
    float cur = wave_const(w, c, gate_at(w, p1 >> (FRAC - 1)), &saw), out;
    float inc = (float)d->inc, counts = inc * (1.0f / (float)(1u << FRAC));
    cur += (float)saw * (float)(p1 & ((256u << FRAC) - 1u)) * (1.0f / (float)(256u << FRAC));
    for (n = 0; n < w->nbreak; n++) {         /* each breakpoint once at most: a sample spans fewer */
        {
            const aj_break_t *b = &w->brk[d->next];
            uint32_t dist = b->pos - p0;       /* counts to the breakpoint, past the counter's wrap */
            float t, u, m;
            if (dist - 1u >= d->inc)
                break;          /* (dist 0: passed in the last sample) */
            t = (float)(d->inc - dist) / inc;  /* the sample's time after the breakpoint, 0-1 */
            u = 1.0f - t;
            m = b->slope * counts;             /* the slope's change, per sample */
            d->prev += b->jump * 0.5f * t * t + m * t * t * t * (1.0f / 6.0f);
            cur += -b->jump * 0.5f * u * u + m * u * u * u * (1.0f / 6.0f);
            if (++d->next == w->nbreak)
                d->next = 0;
        }
    }
    d->phase = p1;
    out = d->prev;
    d->prev = cur;
    return out;
}

/* ------------------------------------------------------------------ the VCF (ir3r05.py) --- */

/* the 4-pole low-pass with feedback k, zero-delay (trapezoidal, g = tan(pi fc / rate)); out: the passband 1 / (1 + k) */
float aj_vcf_step(aj_vcf_t *f, float x, float g, float k)
{
    float G = g / (1.0f + g), b = 1.0f - G, G2 = G * G, G4 = G2 * G2, u, v;
    float S = b * (G * G2 * f->s[0] + G2 * f->s[1] + G * f->s[2] + f->s[3]);
    int i;
    u = x - k * (G4 * x + S) / (1.0f + k * G4);
    for (i = 0; i < 4; i++) {
        v = (u - f->s[i]) * G;
        u = v + f->s[i];
        f->s[i] = u + v;
    }
    return u;
}

/* ------------------------------------------------------------------ the synth --- */

static float hb_coef[AJ_HB_TAPS];

static void hb_init(void)
{
    int i, m = AJ_HB_TAPS / 2;
    for (i = 0; i < AJ_HB_TAPS; i++) {
        int n = i - m;
        float w = 0.42f - 0.5f * aj_cosf(6.28318531f * (float)i / (float)(AJ_HB_TAPS - 1)) +
                  0.08f * aj_cosf(12.5663706f * (float)i / (float)(AJ_HB_TAPS - 1));   /* Blackman */
        if (n == 0)
            hb_coef[i] = 0.5f;
        else if (n % 2 == 0)
            hb_coef[i] = 0.0f;
        else
            hb_coef[i] = aj_sinf(1.57079633f * (float)n) / (3.14159265f * (float)n) * w;
    }
}

static float one_pole_coef(float ms, float rate)
{
    return 1.0f - aj_exp2f(-1.44269504f * 1000.0f / (ms * rate));
}

void aj_synth_init(aj_synth_t *s, const aj_rom_t *rom, const uint8_t (*memory)[AJ_TONE_BYTES])
{
    int v;
    memset(s, 0, sizeof *s);
    hb_init();
    aj_os_init(&s->os, rom, memory);
    aj_wave_set(&s->wave, 0, 0x10, 0);
    for (v = 0; v < AJ_VOICES; v++)
        s->v[v].g = 0.1f, s->v[v].k = aj_model.k_at_cv_0;
    s->noise = 0x1FFFFu;
    s->hpf_setting = 0xFF;
    s->cv_coef = one_pole_coef(aj_model.cv_smooth_ms, (float)AJ_RATE / (float)AJ_CTL);
    s->gain_coef = one_pole_coef(aj_model.cv_smooth_ms, (float)AJ_RATE);
}

void aj_synth_midi(aj_synth_t *s, uint8_t status, uint8_t d1, uint8_t d2) { aj_os_receive(&s->os, status, d1, d2); }

void aj_synth_tone(aj_synth_t *s, const uint8_t rec[AJ_TONE_BYTES], int preset) { aj_os_load_tone(&s->os, rec, preset); }

int aj_synth_voices_on(const aj_synth_t *s) { return aj_os_voices_on(&s->os); }

/* The control side walks the OS's timeline and records each stretch (aj_seg_t); the counters find their next
 * breakpoint when the voices render the stretch that begins with a new wave */
static int set_pw(aj_synth_t *s, uint8_t pw)
{
    if (pw == s->wave.pw)
        return 0;
    aj_wave_set(&s->wave, s->wave.c00e, s->wave.c00f, pw);
    return 1;
}

/* one half of the main loop, and what it wrote taking effect; 1 if the wave changed */
static int half_loop(aj_synth_t *s)
{
    aj_writes_t *w = &s->w;
    int v, hpf, changed = 0;
    aj_os_half_loop(&s->os, w);
    if (w->c00e != s->wave.c00e || w->c00f != s->wave.c00f || w->pw[0] != s->wave.pw) {
        aj_wave_set(&s->wave, w->c00e, w->c00f, w->pw[0]);
        changed = 1;
    }
    for (v = 0; v < AJ_VOICES; v++) {
        float hz = aj_dco_hz(w->word[v], w->c00f >> 4);
        s->v[v].dco.inc = (uint32_t)(hz * (256.0f * (float)(1u << FRAC) / (float)AJ_RATE));
    }
    s->level_target = (VCA_FULL - (float)w->dac[7]) / VCA_FULL * (float)w->dac[14] / VOLUME_FULL;   /* MODEL */
    hpf = w->latch >> 5 & 3;
    if (hpf != s->hpf_setting) {
        s->hpf_setting = (uint8_t)hpf;
        aj_hpf_coefs(hpf, (float)AJ_OUT_RATE, s->hpf.b, s->hpf.a);
    }
    s->until_tick += (int32_t)(s->half ? AJ_TICK_CYCLES_B : AJ_TICK_CYCLES_A) * AJ_RATE;
    s->until_pw = s->until_tick / 2;
    s->pw_pending = 1;
    s->half ^= 1;
    return changed;
}

/* the filters' coefficients and the VCAs' targets, from the CVs (smoothed: MODEL) */
static void control(aj_synth_t *s)
{
    const aj_writes_t *w = &s->w;
    float c = s->cv_coef, nyq = 0.4f * (float)AJ_RATE;
    int v;
    s->level += (s->level_target - s->level) * c;
    for (v = 0; v < AJ_VOICES; v++) {
        aj_voice_t *x = &s->v[v];
        float fc;
        x->vcf_cv += ((float)w->dac[v] - x->vcf_cv) * c;
        x->res_cv += ((float)w->dac[6] - x->res_cv) * c;
        fc = aj_cutoff_hz(x->vcf_cv);
        if (fc > nyq)
            fc = nyq;
        x->g = aj_tanf(3.14159265f * fc / (float)AJ_RATE);
        x->k = aj_feedback(x->res_cv);
        x->gain_target = (float)w->dac[8 + v] / VCA_FULL * s->level * (1.0f + aj_model.k_at_cv_0);
    }
    s->chorus_cv += ((float)w->dac[15] - s->chorus_cv) * c;
}

/* one voice over the batch, into its own buffer */
static void voice_render(aj_synth_t *s, int v)
{
    const float hp = 1.0f / (1.0f + 6.28318531f * 5.98f / (float)AJ_RATE);   /* C20 2.2 uF into R23 + R24 */
    const float gc = s->gain_coef;
    aj_voice_t *x = &s->v[v];
    int j, i;
    for (j = 0; j < s->nseg; j++) {
        const aj_seg_t *sg = &s->seg[j];
        const aj_vseg_t *c = &sg->v[v];
        const aj_wave_t *w = &s->waves[sg->wave];
        const float *nb = s->nb + sg->start;
        float *out = s->vb[v] + sg->start, nz = w->noise_level, g = c->g, k = c->k;
        int len = sg->len;
        if (sg->wave_new)
            aj_dco_start(&x->dco, w);
        x->dco.inc = c->inc;
        if (c->gain_target == 0.0f && x->gain < 1e-6f) {   /* silent: keep the counter moving */
            x->dco.phase += x->dco.inc * (uint32_t)len;
            aj_dco_start(&x->dco, w);
            x->gain = 0.0f;
            x->dco.prev = 0.0f;
            for (i = 0; i < len; i++)
                out[i] = 0.0f;
            continue;
        }
        for (i = 0; i < len; i++) {
            float y = aj_dco_next(&x->dco, w) + nz * nb[i], hy;
            hy = hp * (x->vcf.hp_y + y - x->vcf.hp_x);
            x->vcf.hp_x = y, x->vcf.hp_y = hy;
            x->gain += (c->gain_target - x->gain) * gc;
            out[i] = aj_vcf_step(&x->vcf, hy, g, k) * x->gain;
        }
    }
}

/* every other voice from the first (0: the even ones, 1: the odd ones) */
static void voices_from(aj_synth_t *s, int first)
{
    int v;
    for (v = first; v < AJ_VOICES; v += 2)
        voice_render(s, v);
}

static void odd_job(void *arg) { voices_from((aj_synth_t *)arg, 1); }   /* on the other core when there is one */

static void batch_begin(aj_synth_t *s, int at)
{
    s->nseg = 0;
    s->nwave = 1;
    s->waves[0] = s->wave;
    s->batch_at = at;
}

/* the batch's voices, then their mix into s->eng (in voice order, as one loop over them would add them) */
static void batch_render(aj_synth_t *s, int end)
{
    int i, v, n = end - s->batch_at, away;
    float *out = s->eng + s->batch_at;
    if (n <= 0)
        return;
    away = s->split && s->split->start(odd_job, s);
    voices_from(s, 0);
    if (!away || s->split->wait() != 0)
        odd_job(s);
    for (i = 0; i < n; i++) {
        float acc = 0.0f;
        for (v = 0; v < AJ_VOICES; v++)
            acc += s->vb[v][i];
        out[i] = acc;
    }
}

/* the stretch [done, done + len) as the voices will render it, and the noise bit under it */
static void record(aj_synth_t *s, int done, int len, int wave_new)
{
    aj_seg_t *sg = &s->seg[s->nseg++];
    float *nb = s->nb + (done - s->batch_at);
    int i, v;
    sg->start = (int16_t)(done - s->batch_at);
    sg->len = (int16_t)len;
    sg->wave = (uint8_t)(s->nwave - 1);
    sg->wave_new = (uint8_t)wave_new;
    for (v = 0; v < AJ_VOICES; v++) {
        const aj_voice_t *x = &s->v[v];
        sg->v[v].g = x->g;
        sg->v[v].k = x->k;
        sg->v[v].gain_target = x->gain_target;
        sg->v[v].inc = x->dco.inc;
    }
    for (i = 0; i < len; i++) {
        s->noise_acc += NOISE_HZ;
        if (s->noise_acc >= AJ_RATE) {
            s->noise_acc -= AJ_RATE;
            s->noise = (s->noise >> 1) ^ (-(s->noise & 1u) & (1u << 16 | 1u << 13));   /* 17-bit LFSR */
            s->noise_bit = (float)(s->noise & 1u);
        }
        nb[i] = s->noise_bit;
    }
}

/* engine samples until m are in s->eng */
static void engine_render(aj_synth_t *s, int m)
{
    int done = 0;
    batch_begin(s, 0);
    while (done < m) {
        int len = m - done, t, wave_new = 0;
        if (s->nseg == AJ_SEGS || s->nwave == AJ_WAVES) {   /* (a batch is a chunk unless the OS writes often) */
            batch_render(s, done);
            batch_begin(s, done);
        }
        if (s->until_tick <= 0)
            wave_new |= half_loop(s);
        if (s->pw_pending && s->until_pw <= 0) {
            s->pw_pending = 0;
            wave_new |= set_pw(s, s->w.pw[1]);
        }
        if (s->ctl_left <= 0) {
            control(s);
            s->ctl_left = AJ_CTL;
        }
        if (wave_new)
            s->waves[s->nwave++] = s->wave;
        t = (s->until_tick + US - 1) / US;
        if (t < len)
            len = t;
        if (s->pw_pending) {
            t = (s->until_pw + US - 1) / US;
            if (t < len)
                len = t;
        }
        if (s->ctl_left < len)
            len = s->ctl_left;
        record(s, done, len, wave_new);
        done += len;
        s->ctl_left -= len;
        s->until_tick -= len * US;
        s->until_pw -= len * US;
    }
    batch_render(s, m);
}

void aj_synth_split(aj_synth_t *s, const aj_split_t *split) { s->split = split; }

static float soft_clip(float x)               /* the output stage, past full scale only in the loudest chords */
{
    if (x > 1.5f)
        return 1.0f;
    if (x < -1.5f)
        return -1.0f;
    return x - x * x * x * (4.0f / 27.0f);
}

static float chorus_tap(const aj_synth_t *s, float delay)
{
    float p = (float)s->chorus_pos - delay;
    int i;
    float f;
    while (p < 0.0f)
        p += (float)AJ_CHORUS_LEN;
    i = (int)p;
    f = p - (float)i;
    return s->chorus[i & (AJ_CHORUS_LEN - 1)] * (1.0f - f) + s->chorus[(i + 1) & (AJ_CHORUS_LEN - 1)] * f;
}

void aj_synth_render_lr(aj_synth_t *s, float *l, float *r, uint32_t n)
{
    const float lp = 1.0f - aj_exp2f(-1.44269504f * 6.28318531f * 9000.0f / (float)AJ_OUT_RATE);   /* MODEL */
    const float fade = 1.0f - aj_exp2f(-1.44269504f * 1000.0f / (20.0f * (float)AJ_OUT_RATE));
    const float ms = (float)AJ_OUT_RATE / 1000.0f;
    /* DAC 15 steps once a tick: the delay following it in steps would click at the tick's rate (fast CHORUS RATE
     * most), so the sweep goes through two poles of a tick's length (MODEL: the S/H and its RC) */
    const float sweep = 1.0f - aj_exp2f(-1.44269504f * 1000.0f / (4.0f * (float)AJ_OUT_RATE));
    while (n) {
        uint32_t c = n < AJ_CHUNK ? n : AJ_CHUNK, i;
        engine_render(s, (int)(2 * c));
        for (i = 0; i < c; i++) {
            float acc = 0.0f, x, on, tri, a, b, d0, d1;
            int j;
            s->hb_pos = (s->hb_pos + 1) % AJ_HB_TAPS;
            s->hb[s->hb_pos] = s->hb[s->hb_pos + AJ_HB_TAPS] = s->eng[2 * i];
            s->hb_pos = (s->hb_pos + 1) % AJ_HB_TAPS;
            s->hb[s->hb_pos] = s->hb[s->hb_pos + AJ_HB_TAPS] = s->eng[2 * i + 1];
            for (j = 0; j < AJ_HB_TAPS; j++)   /* the newest AJ_HB_TAPS, oldest first */
                acc += hb_coef[j] * s->hb[s->hb_pos + 1 + j];
            x = hpf_step(&s->hpf, acc) * OUT_GAIN;
            on = (s->w.latch >> 4 & 1) ? 1.0f : 0.0f;
            s->chorus_mix += (on - s->chorus_mix) * fade;
            s->chorus_pos = (s->chorus_pos + 1) & (AJ_CHORUS_LEN - 1);
            s->chorus[s->chorus_pos] = x;
            s->chorus_lfo[0] += (s->chorus_cv - s->chorus_lfo[0]) * sweep;
            s->chorus_lfo[1] += (s->chorus_lfo[0] - s->chorus_lfo[1]) * sweep;
            tri = s->chorus_lfo[1] / 4095.0f;  /* the chorus LFO (DAC 15); B swept the other way (MODEL) */
            d0 = (aj_model.chorus_min_ms + (aj_model.chorus_max_ms - aj_model.chorus_min_ms) * tri) * ms;
            d1 = (aj_model.chorus_max_ms - (aj_model.chorus_max_ms - aj_model.chorus_min_ms) * tri) * ms;
            s->chorus_lp[0] += (chorus_tap(s, d0) - s->chorus_lp[0]) * lp;
            s->chorus_lp[1] += (chorus_tap(s, d1) - s->chorus_lp[1]) * lp;
            a = x + s->chorus_mix * aj_model.chorus_wet * s->chorus_lp[0];
            b = x + s->chorus_mix * aj_model.chorus_wet * s->chorus_lp[1];
            if (r) {
                l[i] = soft_clip(a);
                r[i] = soft_clip(b);
            } else {
                l[i] = soft_clip(0.5f * (a + b));
            }
        }
        l += c;
        if (r)
            r += c;
        n -= c;
    }
}
