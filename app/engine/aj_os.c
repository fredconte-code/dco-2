/* Copyright (c) 2026 Conte Audio Lab */
/* A model of the Alpha Juno-2's behaviour, written from our own research notes: a port of the models engine.py (the
 * tick, `$0800`), env.py (the envelope, `$0D62`) and control.py (the MIDI interrupt `$2975`, the queue consumer
 * `$0281`, the tone load `$2CB2`), reproducing the same results step by step. No Roland code is used here. Those
 * models equal the OS in the 8031 emulator; tools/check_firmware.py checks this port
 * against them tick by tick, and tests/test_engine.c keeps a checksum of that comparison. Mono mode and chord memory
 * are not modelled: a mono-on message only turns all notes off. */
#include "aj_engine.h"
#include "aj_libc.h"

/* internal RAM */
enum {
    QUEUE = 0x80, QUEUE_END = 0x9C, QUEUE_WRITE = 0x1E, QUEUE_READ = 0x1F, LAST_STATUS = 0x53,
    TARGET = 0xC8, KEY = 0xCF, VELOCITY = 0xDC, FREE = 0xD5,
    GATES = 0x54, KEYS = 0x55, ENV_FLAGS = 0x24, ATTACK_DONE = 0x25, T2_DONE = 0x26,
    FLAGS_20 = 0x20, FLAGS_21 = 0x21, FLAGS_22 = 0x22, DIRS = 0x23, HOLD_FLAGS = 0x27, FLAGS_28 = 0x28,
    FLAGS_29 = 0x29, MODE = 0x2A, FLAGS_2E = 0x2E, SWITCHES = 0x2F, WAVES = 0x30, RANGES = 0x31, CHORUS_RATE = 0x32,
    TONE = 0x33, MODULATION = 0x72, PORTA_TIME = 0x6C, VOLUME = 0x71, BENDER = 0x73, AFTERTOUCH = 0x74,
    PRESET_BEND = 0x6F, PROGRAM = 0x7B, TONE_NUMBER = 0x7C, PITCH = 0x5F, LEVEL = 0xE8, OUTPUT = 0xF4
};
/* the queue's control entries */
enum { ALL_NOTES_OFF = 0xB0, HOLD_ON = 0xB2, HOLD_OFF = 0xB3, POLY_ON = 0xB4, MONO_ON = 0xB5 };
#define LOWEST_PITCH 0x3BB6    /* the pitch (note.fraction) that is the word table's semitone 0 */
#define SEMITONES 0x6B

static int bit(const uint8_t *ram, int a, int b) { return ram[a] >> b & 1; }

static void setbit(uint8_t *ram, int a, int b, int on)
{
    if (on)
        ram[a] = (uint8_t)(ram[a] | 1 << b);
    else
        ram[a] = (uint8_t)(ram[a] & ~(1 << b));
}

static int w16(const uint8_t *ram, int hi, int lo) { return ram[hi] << 8 | ram[lo]; }

static void put16(uint8_t *ram, int hi, int lo, int v)
{
    ram[hi] = (uint8_t)(v >> 8);
    ram[lo] = (uint8_t)v;
}

int aj_rom_from_image(aj_rom_t *rom, const uint8_t *img, uint32_t n)
{
    int i;
    if (n != AJ_ROM_BYTES)
        return -1;
    for (i = 0; i < 128; i++) {
        rom->time[i] = (uint16_t)(img[0x3519 + 2 * i] << 8 | img[0x3519 + 2 * i + 1]);
        rom->curve[i] = img[0x33B9 + i];
        rom->porta[i] = img[0x3485 + i];
    }
    for (i = 0; i < 107; i++) {
        rom->word[i] = (uint16_t)(img[0x31F8 + 2 * i] << 8 | img[0x31F8 + 2 * i + 1]);
        rom->slope[i] = (uint16_t)(img[0x32DB + 2 * i] << 8 | img[0x32DB + 2 * i + 1]);
    }
    memcpy(rom->preset, img + 0x3800, sizeof rom->preset);
    rom->has_presets = 1;
    return 0;
}

/* ------------------------------------------------------------------ the envelope (env.py) --- */

static int target(int level) { return level << 8 | ((2 * level + 1) & 0xFF); }

/* T' in 8 bits (`$0F0E`): 0 when it is 0 or negative, else 1-127 */
static int scaled_time(int t, int key_follow, int note)
{
    int r3 = key_follow << 4;
    int a = (((r3 >> 2) & 0x3F) - ((r3 * note) >> 8)) & 0xFF;
    int r = (a + t) & 0xFF;
    if ((a ^ r) & (t ^ r) & 0x80)
        return 127;
    if (r == 0 || (r & 0x80))
        return 0;
    return r;
}

/* `$0EF1`: the 16 x 16 product's top half, without the low partial product */
static int env_mul(int level, int k)
{
    int lh = level >> 8, ll = level & 0xFF, kh = k >> 8, kl = k & 0xFF;
    return (kh * lh + ((ll * kh) >> 8) + ((kl * lh) >> 8)) & 0xFFFF;
}

typedef struct {
    int t1, l1, t2, l2, t3, l3, t4, key_follow;
} env_params_t;

typedef struct {
    int level, attack_done, t2_done;
} env_state_t;

static void env_attack(const aj_rom_t *rom, env_state_t *s, const env_params_t *p, int note)
{
    int goal = target(p->l1), ts = scaled_time(p->t1, p->key_follow, note);
    if (ts) {
        int nw = s->level + ((~rom->time[ts] & 0xFFFF) >> 1);
        if (nw > 0xFFFF)
            nw = 0x8000 | (nw & 0xFF);
        if (nw < goal) {
            s->level = nw;
            return;
        }
    }
    s->level = goal;
    s->attack_done = 1;
}

static void env_t2(const aj_rom_t *rom, env_state_t *s, const env_params_t *p, int note)
{
    int goal = target(p->l2), ts = scaled_time(p->t2, p->key_follow, note);
    if (ts) {
        int step = (~rom->time[ts] & 0xFFFF) >> 1, nw;
        if (s->level >= goal) {
            nw = s->level - step;
            if (nw < 0)
                nw = 0;
            if (nw >= goal) {
                s->level = nw;
                return;
            }
        } else {
            nw = s->level + step;
            if (nw > 0xFFFF)
                nw = 0x8000 | (nw & 0xFF);
            if (nw < goal) {
                s->level = nw;
                return;
            }
        }
    }
    s->level = goal;
    s->t2_done = 1;
}

static void env_tick(const aj_rom_t *rom, env_state_t *s, const env_params_t *p, int gate, int note)
{
    if (!s->attack_done) {
        if (gate)
            env_attack(rom, s, p, note);
        else
            s->level = env_mul(s->level, rom->time[scaled_time(p->t4, p->key_follow, note)]);
    } else if (!s->t2_done) {
        env_t2(rom, s, p, note);
    } else {
        int goal = target(p->l3), k = rom->time[scaled_time(p->t3, p->key_follow, note)];
        if (s->level >= goal)
            s->level = (goal + env_mul(s->level - goal, k)) & 0xFFFF;
        else
            s->level = (goal - env_mul(goal - s->level, k)) & 0xFFFF;
    }
}

void aj_env_step(const aj_rom_t *rom, aj_env_t *e, const uint8_t rec[AJ_TONE_BYTES], int gate, int note)
{
    env_params_t p;
    env_state_t s;
    p.t1 = rec[14] & 0x7F, p.l1 = rec[15] & 0x7F, p.t2 = rec[16] & 0x7F, p.l2 = rec[17] & 0x7F;
    p.t3 = rec[18] & 0x7F, p.l3 = rec[19] & 0x7F, p.t4 = rec[20] & 0x7F, p.key_follow = rec[2] >> 4;
    if (!gate)                                  /* the key up: its stages forgotten, as the tick does ($25, $26) */
        e->attack_done = e->t2_done = 0;
    s.level = e->level, s.attack_done = e->attack_done, s.t2_done = e->t2_done;
    env_tick(rom, &s, &p, gate, note);
    e->level = (uint16_t)s.level, e->attack_done = (uint8_t)s.attack_done, e->t2_done = (uint8_t)s.t2_done;
}

/* ------------------------------------------------------------------ the tick (engine.py) --- */

static int dac_7bit(int v) { return (129 * v >> 2) & 0xFFF; }
static int dac_16bit(int x) { return (x >> 3) & 0xFFF; }

/* the triangles' step: the complement of the time table's entry for 127 - rate * scale / 256 */
static int rate_step(const aj_rom_t *rom, int rate, int scale)
{
    int t = (0x7F - (rate * scale >> 8)) & 0xFF;
    return ~rom->time[((t << 1) & 0xFF) >> 1] & 0xFFFF;
}

static int vca(const uint8_t *ram, int v)
{
    if (bit(ram, SWITCHES, 0)) {               /* gate mode: velocity (or full) while the key is down */
        int x = bit(ram, SWITCHES, 1) ? ram[VELOCITY + v] : 0x7F;
        int hi = ((x >> 1) | 0x40) + x, lo = (x & 1) * 128 + x;
        int val = ((hi << 8 | lo) >> 4) & 0xFFF;
        return (ram[ENV_FLAGS] >> v & 1) ? val : 0;
    }
    {
        int level = w16(ram, LEVEL + 1 + 2 * v, LEVEL + 2 * v), o, s;
        if (!bit(ram, SWITCHES, 1))
            return (level >> 3) & 0xFFF;
        o = w16(ram, OUTPUT + 1 + 2 * v, OUTPUT + 2 * v);
        s = (((level >> 1) + o) & 0xFFFF) >> 1;
        s = ((s + o) & 0xFFFF) >> 1;
        return (s >> 2) & 0xFFF;
    }
}

static void gates_and_lfo_delay(aj_os_t *os)
{
    uint8_t *ram = os->ram;
    int gates = bit(ram, FLAGS_22, 3) ? (ram[ENV_FLAGS] | ram[GATES]) : ram[GATES], amount, t, s;
    ram[ENV_FLAGS] = (uint8_t)gates;
    if (gates == 0) {
        setbit(ram, DIRS, 7, 1);               /* all keys up: the next key restarts the delay */
    } else if (bit(ram, DIRS, 7)) {
        ram[DIRS] &= 0x1F;
        ram[0x58] = ram[0x59] = 0;
    }
    if (bit(ram, DIRS, 5)) {
        amount = 0xFF;
    } else {
        t = ram[0x40];
        if (!bit(ram, DIRS, 6)) {              /* the wait: a 16-bit count, (complement of k) / 4 a tick */
            int step = (~os->rom->time[t & 0x7F] & 0xFFFF) >> 2;
            put16(ram, 0x58, 0x59, (w16(ram, 0x58, 0x59) + step) & 0xFFFF);
            if (!(ram[0x58] & 0xC0)) {
                ram[0x5A] = 0;
                return;
            }
            setbit(ram, DIRS, 6, 1);
            ram[0x58] = 0;
        }
        /* the fade-in: the amount rises by 256 - k's high byte a tick, to 255 */
        s = ram[0x58] + ((0x100 - (os->rom->time[t & 0x7F] >> 8)) & 0xFF);
        ram[0x58] = (uint8_t)s;
        if (s > 0xFF) {
            setbit(ram, DIRS, 5, 1);
            amount = 0xFF;
        } else {
            amount = s;
        }
    }
    ram[0x5A] = (uint8_t)amount;
}

static void portamento(aj_os_t *os)
{
    uint8_t *ram = os->ram;
    int step = os->rom->porta[ram[PORTA_TIME] & 0x7F] << 1;
    int glide = ram[PORTA_TIME] != 0 && bit(ram, MODE, 2), v;
    for (v = 0; v < AJ_VOICES; v++) {
        int hi = PITCH + 2 * v, lo = hi + 1;
        int goal = ram[TARGET + v] & 0x7F, cur = w16(ram, hi, lo), nw = goal << 8;
        if (glide) {
            if ((cur >> 8) < goal) {
                int up = cur + step;
                if (((up >> 8) & 0xFF) < goal)      /* the high byte wraps, as in the OS */
                    nw = up & 0xFFFF;
            } else {
                int down = cur - step;
                if (down >= 0 && (down >> 8) >= goal)
                    nw = down;
            }
        }
        put16(ram, hi, lo, nw);
    }
}

static void envelopes(aj_os_t *os)
{
    uint8_t *ram = os->ram;
    env_params_t p;
    int v;
    p.t1 = ram[0x41], p.l1 = ram[0x42], p.t2 = ram[0x43], p.l2 = ram[0x44];
    p.t3 = ram[0x45], p.l3 = ram[0x46], p.t4 = ram[0x47], p.key_follow = ram[0x35] >> 4;
    for (v = 0; v < AJ_VOICES; v++) {
        int b = 1 << v, o;
        env_state_t s;
        s.level = w16(ram, LEVEL + 1 + 2 * v, LEVEL + 2 * v);
        s.attack_done = (ram[ATTACK_DONE] & b) != 0;
        s.t2_done = (ram[T2_DONE] & b) != 0;
        env_tick(os->rom, &s, &p, (ram[ENV_FLAGS] & b) != 0, ram[PITCH + 2 * v]);
        put16(ram, LEVEL + 1 + 2 * v, LEVEL + 2 * v, s.level);
        if (s.attack_done)
            ram[ATTACK_DONE] = (uint8_t)(ram[ATTACK_DONE] | b);
        if (s.t2_done)
            ram[T2_DONE] = (uint8_t)(ram[T2_DONE] | b);
        o = (s.level * ram[VELOCITY + v]) >> 8;
        put16(ram, OUTPUT + 1 + 2 * v, OUTPUT + 2 * v, o);
    }
}

static int vca_aftertouch(const aj_os_t *os)
{
    const uint8_t *ram = os->ram;
    int after = (ram[0x34] & 0x0F) * 8 * ram[AFTERTOUCH];
    int base = (~os->rom->curve[~ram[VOLUME] & 0x7F] & 0x7F) * 0xC0;
    int x = (after + base) & 0xFFFF;
    if (x & 0x8000)
        x = 0x7FFF;
    return dac_16bit(x);
}

/* `$0CA5`: the DCO's pulse width, PW/PWM DEPTH alone or swept by the PWM triangle */
static int pulse_width(const uint8_t *ram, int tri)
{
    int depth = (ram[0x38] << 1) & 0xFF, a, pw;
    if (ram[0x39] == 0)
        return depth;
    a = bit(ram, DIRS, 2) ? (0x7F - tri) & 0xFF : (0x7F + tri) & 0xFF;
    pw = (a * depth) >> 8;
    return pw ? pw : 1;
}

/* a triangle at hi:lo, rising while dir_bit is clear; at the bottom it toggles sign_bit */
static void triangle(uint8_t *ram, int hi_a, int step, int dir_bit, int sign_bit)
{
    int acc = w16(ram, hi_a, hi_a + 1);
    if (!bit(ram, DIRS, dir_bit)) {
        acc += step;
        if (acc & 0x8000) {
            setbit(ram, DIRS, dir_bit, 1);
            acc = 0x7FFF;
        }
    } else {
        acc -= step;
        if (acc < 0) {
            acc = 0;
            setbit(ram, DIRS, dir_bit, 0);
            ram[DIRS] ^= (uint8_t)(1 << sign_bit);
        }
    }
    put16(ram, hi_a, hi_a + 1, acc & 0xFFFF);
}

static int pwm_triangle(aj_os_t *os)
{
    triangle(os->ram, 0x5B, rate_step(os->rom, os->ram[0x39], 0xD0), 3, 2);
    return pulse_width(os->ram, os->ram[0x5B]);
}

/* `$0C65`: $C00C again halfway through the PWM's next step (not stored) */
static int pwm_halfway(aj_os_t *os)
{
    const uint8_t *ram = os->ram;
    int step = rate_step(os->rom, ram[0x39], 0xD0) >> 1, acc = w16(ram, 0x5B, 0x5C), hi;
    if (!bit(ram, DIRS, 3)) {
        hi = (acc + step) >> 8;
        if (hi & 0x80)
            hi = ram[0x5B];
    } else {
        int nxt = acc - step;
        hi = nxt < 0 ? ram[0x5B] : nxt >> 8;
    }
    return pulse_width(ram, hi);
}

static int chorus_triangle(aj_os_t *os)
{
    uint8_t *ram = os->ram;
    int step = rate_step(os->rom, ram[CHORUS_RATE], 0xD0) >> 2, hi = ram[0x5D], lo = ram[0x5E], lo_out;
    if (!bit(ram, DIRS, 4)) {
        int s = lo + (step & 0xFF);
        lo_out = s & 0xFF;
        ram[0x5E] = (uint8_t)lo_out;
        hi = hi + (step >> 8) + (s >> 8);
        if (hi & 0x80) {
            setbit(ram, DIRS, 4, 1);
            hi = 0x7F;
            ram[0x5E] = 0xFF;
        }
    } else {
        int d = lo - (step & 0xFF);
        lo_out = d & 0xFF;
        ram[0x5E] = (uint8_t)lo_out;
        hi = hi - (step >> 8) - (d < 0 ? 1 : 0);
        if (hi < 0) {
            hi = 0;
            ram[0x5E] = 0;
            setbit(ram, DIRS, 4, 0);
        }
    }
    ram[0x5D] = (uint8_t)hi;
    return dac_16bit((hi << 8 | lo_out) & 0xFFFF);
}

/* depth (0-127) times the LFO, signed by the LFO's half-cycle: 10 bits */
static int lfo_term(const uint8_t *ram, int depth)
{
    int m = ((depth * w16(ram, 0x56, 0x57)) >> 8 >> 4) & 0x3FF;
    return bit(ram, DIRS, 0) ? m : -m;
}

/* The tick keeps two values by direct addressing at $CA and $CC-$CD: the 80C32's timer 2 registers, not the RAM that
 * $C8 + v reaches through @R0 (the voices' target notes). Here they are the tick's locals. */

/* the pitch offset common to the six voices: master tune, LFO with its delay, modulation and aftertouch, bender;
 * *env_depth: DCO ENV MOD DEPTH through the curve ($CA) */
static int pitch_modulation(aj_os_t *os, int *env_depth)
{
    const uint8_t *ram = os->ram;
    const aj_rom_t *rom = os->rom;
    int base, mod, after, lfo, depth, x, p, bend;
    *env_depth = rom->curve[ram[0x37] & 0x7F];
    base = 0x3180 + ram[0x6E];
    mod = (ram[MODULATION] * ram[0x6D]) >> 8;
    after = ((ram[0x33] >> 4) * 8 * ram[AFTERTOUCH]) >> 8;
    lfo = (rom->curve[ram[0x36] & 0x7F] * ram[0x5A]) >> 8;
    depth = after + lfo;
    if (depth & 0x80)
        depth = 0x7F;
    depth += mod;
    if (depth & 0x80)
        depth = 0x7F;
    x = (base + lfo_term(ram, depth)) & 0xFFFF;
    p = (ram[0x35] & 0x0F) * ram[BENDER];
    bend = p + (p >> 8);
    return (bit(ram, FLAGS_22, 5) ? x + bend : x - bend) & 0xFFFF;
}

/* the cutoff, its aftertouch and LFO: the voices' common part ($CC-$CD) */
static int vcf_base(const uint8_t *ram)
{
    int cutoff = 129 * ram[0x3A] >> 2, after = (ram[0x34] >> 4) * ram[AFTERTOUCH];
    int d = (ram[0x3D] * ram[0x5A]) >> 8;
    return (cutoff + after + lfo_term(ram, d)) & 0xFFFF;
}

static int env_source(const uint8_t *ram, int which, int v) { return w16(ram, which + 1 + 2 * v, which + 2 * v); }

/* voice v's cutoff CV (channel v): the common part, the envelope (or velocity), the key follow */
static int vcf(const uint8_t *ram, int base, int v)
{
    int mode3 = bit(ram, SWITCHES, 3), mode2 = bit(ram, SWITCHES, 2);
    int x = base, k, kf;
    if (mode3 && mode2) {                       /* velocity alone */
        x += ((ram[VELOCITY + v] >> 1) * ram[0x3C]) >> 2;
    } else {
        int src = env_source(ram, mode3 ? OUTPUT : LEVEL, v), d = mode3 ? ram[0x3C] : ram[0x3C] >> 1;
        int e = ((src * d) >> 8) >> 1;
        x = mode2 ? x - e : x + e;
    }
    x &= 0xFFFF;
    k = w16(ram, PITCH + 2 * v, PITCH + 1 + 2 * v) - 0x4000;
    kf = (((k < 0 ? -k : k) * ((ram[0x33] & 0x0F) * 8)) >> 8) >> 2;
    x = (k < 0 ? x - kf : x + kf) & 0xFFFF;
    if (x & 0xC000)
        return 0;
    if (x & 0x3000)
        return 0xFFF;
    return x;
}

static void voices(aj_os_t *os, int pitch_mod, int env_depth, int vcf_common, aj_writes_t *w)
{
    const uint8_t *ram = os->ram;
    int dco_src = bit(ram, SWITCHES, 5) ? OUTPUT : LEVEL;
    int dco_depth = bit(ram, SWITCHES, 5) ? env_depth : env_depth >> 1, v;
    for (v = 0; v < AJ_VOICES; v++) {
        int e = (env_source(ram, dco_src, v) * dco_depth) >> 8;
        int mod = bit(ram, SWITCHES, 4) ? pitch_mod - e : pitch_mod + e;
        int note = w16(ram, PITCH + 2 * v, PITCH + 1 + 2 * v);
        int p = (int)((unsigned)(note + mod) & 0xFFFF) - LOWEST_PITCH, n, frac;
        if (p < 0)
            p = 0;
        if ((p >> 8) >= SEMITONES)
            p = (SEMITONES - 1) << 8 | 0xFF;
        n = p >> 8, frac = p & 0xFF;
        w->word[v] = (uint16_t)(os->rom->word[n] + ((os->rom->slope[n] * frac) >> 8));
        if (v < 2)
            w->dac[8 + v] = (uint16_t)vca(ram, v);
        w->dac[v] = (uint16_t)vcf(ram, vcf_common, v);
    }
}

void aj_os_tick(aj_os_t *os, aj_writes_t *w)
{
    uint8_t *ram = os->ram;
    int pitch_mod, env_depth;
    w->dac[13] = (uint16_t)vca(ram, 5);         /* voice F's VCA first, from the previous tick's envelope */
    gates_and_lfo_delay(os);
    portamento(os);
    w->dac[6] = (uint16_t)dac_7bit(ram[0x3B]);  /* resonance */
    envelopes(os);
    w->dac[7] = (uint16_t)dac_7bit(~ram[0x3E] & 0x7F);   /* VCA level, inverted */
    ram[GATES] &= ram[KEYS];
    if (!bit(ram, FLAGS_22, 3)) {
        ram[ATTACK_DONE] &= ram[KEYS];
        ram[T2_DONE] &= ram[KEYS];
    }
    w->dac[14] = (uint16_t)vca_aftertouch(os);
    w->pw[0] = (uint8_t)pwm_triangle(os);
    pitch_mod = pitch_modulation(os, &env_depth);
    w->dac[15] = (uint16_t)chorus_triangle(os);
    voices(os, pitch_mod, env_depth, vcf_base(ram), w);
    triangle(ram, 0x56, rate_step(os->rom, ram[0x3F], 0xF5), 1, 0);   /* the LFO */
    w->pw[1] = (uint8_t)pwm_halfway(os);
    w->dac[10] = (uint16_t)vca(ram, 2);
}

/* ------------------------------------------------------------------ MIDI in (control.py) --- */

static int next_slot(int r) { return r + 1 == QUEUE_END ? QUEUE : r + 1; }

static int fold_note(int note)                 /* folded by octaves into 12-108, then + 4 */
{
    if (note < 12)
        note += 12;
    while (note >= 109)
        note -= 12;
    return note + 4;
}

/* append to the ring, all or nothing: the interrupt drops a message that would reach the read pointer */
static void enqueue(uint8_t *ram, const uint8_t *entry, int n)
{
    int slots[3], w = ram[QUEUE_WRITE], i;
    for (i = 0; i < n; i++) {
        slots[i] = w;
        w = next_slot(w);
        if (w == ram[QUEUE_READ])
            return;
    }
    for (i = 0; i < n; i++)
        ram[slots[i]] = entry[i];
    ram[QUEUE_WRITE] = (uint8_t)w;
}

static void enqueue1(uint8_t *ram, uint8_t b) { enqueue(ram, &b, 1); }

static void mode_message(uint8_t *ram, int ctrl, int value)
{
    if (ctrl == 0x7A) {                         /* local */
        if (bit(ram, FLAGS_22, 0)) {
            if (value == 0)
                setbit(ram, FLAGS_20, 1, 1);
            else if (value == 0x7F)
                setbit(ram, FLAGS_20, 1, 0);
        }
        return;
    }
    if (ctrl == 0x7C || ctrl == 0x7D) {         /* omni off, on */
        if (value)
            return;
        setbit(ram, FLAGS_20, 6, ctrl == 0x7C);
    } else if (ctrl == 0x7E || ctrl == 0x7F) {  /* mono, poly */
        setbit(ram, FLAGS_22, 4, 0);
        if (ctrl == 0x7F && value)
            return;
        setbit(ram, FLAGS_20, 5, !(ctrl == 0x7E && value == 1));
    } else {                                    /* all notes off (123), counted with omni off */
        setbit(ram, FLAGS_22, 4, 0);
        if (bit(ram, FLAGS_20, 4) && value == 0)
            enqueue1(ram, ALL_NOTES_OFF);
        return;
    }
    setbit(ram, FLAGS_20, 4, bit(ram, FLAGS_20, 6));
    enqueue1(ram, bit(ram, FLAGS_20, 5) ? POLY_ON : MONO_ON);
}

/* the receive switches of the MIDI function ($28: bit 0 portamento, 1 volume, 2 program change, 3 modulation,
 * 4 hold, 6 bender, 7 aftertouch; a set bit ignores the message) */
void aj_os_receive(aj_os_t *os, uint8_t status, uint8_t d1, uint8_t d2)
{
    uint8_t *ram = os->ram;
    int st = status & 0xF0;
    if (st == 0x80 || st == 0x90) {
        uint8_t e[3];
        e[0] = (uint8_t)st, e[1] = (uint8_t)fold_note(d1 & 0x7F), e[2] = (uint8_t)(d2 & 0x7F);
        enqueue(ram, e, 3);
    } else if (st == 0xB0) {
        if (d1 >= 0x7A)
            mode_message(ram, d1, d2);
        else if (d1 == 0x40) {
            if (!bit(ram, FLAGS_28, 4))
                enqueue1(ram, (d2 & 0x40) ? HOLD_ON : HOLD_OFF);
        } else if (d1 == 0x41) {
            if (!bit(ram, FLAGS_28, 0))
                setbit(ram, FLAGS_21, 2, (d2 & 0x40) != 0);
        } else if (d1 == 0x01) {
            if (!bit(ram, FLAGS_28, 3))
                ram[MODULATION] = d2;
        } else if (d1 == 0x05) {
            if (!bit(ram, FLAGS_28, 0))
                ram[PORTA_TIME] = d2;
        } else if (d1 == 0x07) {
            if (!bit(ram, FLAGS_28, 1))
                ram[VOLUME] = d2;
        }
    } else if (st == 0xC0) {
        if (!bit(ram, FLAGS_28, 2))
            ram[PROGRAM] = (uint8_t)(d1 | 0x80);
    } else if (st == 0xD0) {
        if (!bit(ram, FLAGS_28, 7))
            ram[AFTERTOUCH] = d1;
    } else if (st == 0xE0 && !bit(ram, FLAGS_28, 6)) {
        int up = d2 >> 6 & 1, mag = ((d2 << 2) | (d1 >> 5)) & 0xFF;
        ram[BENDER] = (uint8_t)(up ? mag : mag ^ 0xFF);
        setbit(ram, FLAGS_22, 5, up);
    }
}

/* ------------------------------------------------------------------ the queue consumer --- */

/* $22.3, hold: MIDI hold ($27.1), or the panel's pedal ($27.0) unless local is off ($20.1) */
static void hold_switch(uint8_t *ram)
{
    setbit(ram, FLAGS_22, 3, bit(ram, HOLD_FLAGS, 1) || (!bit(ram, FLAGS_20, 1) && bit(ram, HOLD_FLAGS, 0)));
}

/* $2A.2, portamento: the MIDI switch ($21.2), or the panel's ($2E.5) unless local is off */
static void portamento_switch(uint8_t *ram)
{
    setbit(ram, MODE, 2, bit(ram, FLAGS_21, 2) || (!bit(ram, FLAGS_20, 1) && bit(ram, FLAGS_2E, 5)));
}

/* `$2C38`: with portamento on, once every voice is free the free list goes back to voices 1-6 */
static void portamento_voice_order(uint8_t *ram)
{
    int v;
    if (bit(ram, MODE, 2) && ram[FREE + AJ_VOICES - 1] && !bit(ram, FLAGS_2E, 4)) {
        setbit(ram, FLAGS_2E, 4, 1);
        for (v = 0; v < AJ_VOICES; v++)
            ram[FREE + v] = (uint8_t)(v + 1);
        ram[FREE + AJ_VOICES] = 0;
    }
}

static void retrigger(uint8_t *ram, int v)    /* the attack restarts on a voice that sounds, or while holding */
{
    int mask = 1 << v;
    if (bit(ram, FLAGS_22, 3) || (ram[GATES] & mask)) {
        ram[ATTACK_DONE] &= (uint8_t)~mask;
        ram[T2_DONE] &= (uint8_t)~mask;
    }
}

static void release_voice(uint8_t *ram, int v)   /* the key bit cleared, the voice appended to the free list */
{
    int r = FREE;
    ram[KEYS] &= (uint8_t)~(1 << v);
    while (ram[r])
        r++;
    ram[r] = (uint8_t)(v + 1);
}

static void shift_free(uint8_t *ram, int r)    /* remove the entry at r: the rest moves down, with the zero */
{
    for (;;) {
        ram[r] = ram[r + 1];
        if (ram[r] == 0)
            return;
        r++;
    }
}

static void note_on(uint8_t *ram, int note, int vel)
{
    int v = -1, k;
    if (!bit(ram, MODE, 2)) {                   /* portamento off: the same note takes its voice again */
        for (k = 0; k < AJ_VOICES; k++) {
            if (ram[KEY + k] == note) {         /* still held */
                retrigger(ram, k);
                ram[VELOCITY + k] = (uint8_t)vel;
                return;
            }
            if (ram[KEY + k] == (note | 0x80)) {   /* released, still sounding */
                int r = FREE;
                ram[KEY + k] = (uint8_t)note;
                if (!(ram[TARGET + k] & 0x80)) {
                    retrigger(ram, k);
                    ram[VELOCITY + k] = (uint8_t)vel;
                    return;
                }
                while (ram[r] != k + 1)
                    r++;
                shift_free(ram, r);
                v = k;
                break;
            }
        }
    }
    if (v < 0) {
        if (ram[FREE] == 0)                     /* every voice held: the note is dropped */
            return;
        v = ram[FREE] - 1;
        shift_free(ram, FREE);
        ram[KEY + v] = (uint8_t)note;
        ram[TARGET + v] = (uint8_t)(note | 0x80);
        setbit(ram, FLAGS_2E, 4, 0);
    }
    retrigger(ram, v);
    ram[GATES] |= (uint8_t)(1 << v);
    ram[KEYS] |= (uint8_t)(1 << v);
    ram[VELOCITY + v] = (uint8_t)vel;
}

static void note_off(uint8_t *ram, int note)
{
    int v;
    for (v = 0; v < AJ_VOICES; v++) {
        if (ram[KEY + v] == note) {
            ram[KEY + v] = (uint8_t)(note | 0x80);
            if (ram[TARGET + v] & 0x80)
                release_voice(ram, v);
            return;
        }
    }
}

static void all_notes_off(uint8_t *ram)
{
    int v;
    for (v = 0; v < AJ_VOICES; v++) {
        if (!(ram[KEY + v] & 0x80)) {
            ram[KEY + v] |= 0x80;
            if (ram[TARGET + v] & 0x80)
                release_voice(ram, v);
        }
    }
}

/* a control entry; 0 when the consumer returns to the main loop after it */
static int control_entry(uint8_t *ram, int entry)
{
    if (entry == ALL_NOTES_OFF) {
        all_notes_off(ram);
    } else if (entry == HOLD_ON) {
        if (!bit(ram, FLAGS_22, 3)) {
            ram[GATES] &= ram[KEYS];
            ram[ATTACK_DONE] &= ram[KEYS];
            ram[T2_DONE] &= ram[KEYS];
            ram[ENV_FLAGS] &= ram[KEYS];
        }
        setbit(ram, HOLD_FLAGS, 1, 1);
        hold_switch(ram);
    } else if (entry == HOLD_OFF) {
        setbit(ram, HOLD_FLAGS, 1, 0);
        hold_switch(ram);
    } else if (entry == POLY_ON || entry == MONO_ON) {   /* mono is not modelled: both stay poly */
        all_notes_off(ram);
    } else {
        return 0;
    }
    return 1;
}

void aj_os_process_queue(aj_os_t *os)
{
    uint8_t *ram = os->ram;
    while (ram[QUEUE_READ] != ram[QUEUE_WRITE]) {
        int r = ram[QUEUE_READ], note, vel, status;
        if (ram[r] & 0x80) {
            ram[LAST_STATUS] = ram[r];
            r = next_slot(r);
            if (ram[LAST_STATUS] >= 0xB0) {
                ram[QUEUE_READ] = (uint8_t)r;
                if (!control_entry(ram, ram[LAST_STATUS]))
                    return;
                continue;
            }
        }
        note = ram[r];
        r = next_slot(r);
        vel = ram[r];
        ram[QUEUE_READ] = (uint8_t)next_slot(r);
        status = ram[LAST_STATUS];
        if (status == 0x80 || (status == 0x90 && vel == 0))
            note_off(ram, note);
        else if (status == 0x90)
            note_on(ram, note, vel);
    }
}

/* ------------------------------------------------------------------ the tone --- */

static void unpack_tone(uint8_t *ram, const uint8_t *rec)
{
    int i, g, rate = 0;
    for (i = 0; i < 3; i++)
        ram[TONE + i] = rec[i];
    for (g = 0; g < 3; g++) {                   /* bytes 3-26: bit 7 of each, first byte highest */
        int bits = 0;
        for (i = 0; i < 8; i++) {
            int b = rec[3 + 8 * g + i];
            bits = bits << 1 | b >> 7;
            ram[TONE + 3 + 8 * g + i] = (uint8_t)(b & 0x7F);
        }
        ram[SWITCHES + g] = (uint8_t)bits;
    }
    for (i = 0; i < 4; i++) {                   /* bytes 27-30: bits 7 and 6 are c(2i+1) and c(2i) */
        int b = rec[27 + i];
        ram[TONE + 27 + i] = (uint8_t)(b & 0x3F);
        rate |= (b >> 6 & 3) << 2 * i;
    }
    ram[CHORUS_RATE] = (uint8_t)rate;
}

void aj_os_load_tone(aj_os_t *os, const uint8_t rec[AJ_TONE_BYTES], int preset)
{
    uint8_t *ram = os->ram;
    setbit(ram, FLAGS_29, 1, preset);
    unpack_tone(ram, rec);
    if (preset)                                 /* a preset takes the function's PRESET BEND */
        ram[TONE + 2] = (uint8_t)((ram[TONE + 2] & 0xF0) | (ram[PRESET_BEND] & 0x0F));
    ram[ATTACK_DONE] = ram[T2_DONE] = ram[0x2D] = 0;
    setbit(ram, FLAGS_21, 0, 0);
    setbit(ram, MODE, 3, 0);
}

void aj_os_set_tone(aj_os_t *os, const uint8_t rec[AJ_TONE_BYTES])
{
    uint8_t bend = os->ram[TONE + 2];
    unpack_tone(os->ram, rec);
    if (bit(os->ram, FLAGS_29, 1))
        os->ram[TONE + 2] = (uint8_t)((os->ram[TONE + 2] & 0xF0) | (bend & 0x0F));
}

static void take_program(aj_os_t *os)
{
    uint8_t *ram = os->ram;
    int n;
    if (!(ram[PROGRAM] & 0x80))
        return;
    n = ram[PROGRAM] & 0x7F;
    ram[TONE_NUMBER] = (uint8_t)n;
    ram[PROGRAM] = (uint8_t)n;
    if (n < AJ_TONES) {
        if (os->memory)
            aj_os_load_tone(os, os->memory[n], 0);
    } else if (os->rom->has_presets) {
        aj_os_load_tone(os, os->rom->preset[n - AJ_TONES], 1);
    }
}

static int latch(const uint8_t *ram)
{
    int b = (~ram[MODE] & 0x0F) | (ram[RANGES] & 0xC0) >> 1 | (ram[SWITCHES] & 0x40) >> 2;
    int led = bit(ram, MODE, 3) ? bit(ram, FLAGS_22, 6) : !bit(ram, MODE, 5);
    return (b & ~0x08) | led << 3;
}

/* ------------------------------------------------------------------ the main loop --- */

void aj_os_init(aj_os_t *os, const aj_rom_t *rom, const uint8_t (*memory)[AJ_TONE_BYTES])
{
    uint8_t *ram = os->ram;
    int v;
    memset(os, 0, sizeof *os);
    os->rom = rom;
    os->memory = memory;
    /* the RAM the boot leaves (the emulator after --init), less the panel's and the registers' */
    ram[QUEUE_WRITE] = ram[QUEUE_READ] = QUEUE;
    ram[FLAGS_20] = 0x70;                       /* poly, omni off */
    ram[FLAGS_22] = 0x21;                       /* the bender at its centre */
    ram[FLAGS_28] = 0x20;                       /* exclusive off: the app takes SysEx */
    ram[FLAGS_29] = 0x10;
    ram[PORTA_TIME] = 0x14;
    ram[0x6D] = 0x20;                           /* modulation depth */
    ram[0x6E] = 0x80;                           /* master tune */
    ram[PRESET_BEND] = 0x02;
    ram[VOLUME] = 0x7F;
    ram[PROGRAM] = ram[TONE_NUMBER] = 0x40;     /* preset 11, taken: the app loads the first tone */
    for (v = 0; v < AJ_VOICES; v++) {
        ram[TARGET + v] = ram[KEY + v] = 0xC0;
        ram[FREE + v] = (uint8_t)(v + 1);
    }
    ram[TARGET + AJ_VOICES] = 0xC0;
}

void aj_os_half_loop(aj_os_t *os, aj_writes_t *w)
{
    uint8_t *ram = os->ram;
    w->dac[11] = (uint16_t)vca(ram, 3);         /* `$2C7D`: voices D and E, from the last tick */
    w->dac[12] = (uint16_t)vca(ram, 4);
    portamento_switch(ram);
    aj_os_process_queue(os);
    portamento_voice_order(ram);
    take_program(os);
    w->c00e = ram[WAVES];
    w->c00f = ram[RANGES] & 0x3F;
    w->latch = (uint8_t)latch(ram);
    aj_os_tick(os, w);
}

int aj_os_voices_on(const aj_os_t *os)
{
    int v, n = 0;
    for (v = 0; v < AJ_VOICES; v++)
        if ((os->ram[ENV_FLAGS] >> v & 1) || os->ram[LEVEL + 2 * v] || os->ram[LEVEL + 1 + 2 * v])
            n++;
    return n;
}
