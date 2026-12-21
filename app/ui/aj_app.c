/* Copyright (c) 2026 Conte Audio Lab */
/* The instrument around the engine (aj_app.h): banks, editing, WRITE / COMPARE, controls, settings and SysEx. */
#include "aj_app.h"

#include "aj_tables.h"

#include "aj_libc.h"

#define SETTINGS_MAGIC 0x444F5331u     /* "DOS1" */
#define BANK_MAGIC 0x444F4231u         /* "DOB1" */
#define WRITE_WINDOW_MS 3000u
#define EDIT_COMPARE_MS 500u           /* EDIT held this long: COMPARE */
#define SAY_MS 1400u
#define TX_DUMP_AT 4                   /* this many values changed at once: an APR, not IPRs */
#define TUNE_DEFAULT 0x80              /* the OS's after a reset */
#define PORTA_TIME_DEFAULT 0x14

static const int KNOB_PARAM[4] = {P_CUTOFF, P_RESO, P_VCF_ENV, P_LFO_RATE};
/* LFO and FX step through these */
static const int LFO_PARAMS[4] = {P_LFO_RATE, P_LFO_DELAY, P_DCO_LFO, P_VCF_LFO};
static const int FX_PARAMS[2] = {P_CHORUS, P_CHORUS_RATE};
#define TRANSPOSE_MAX 12                       /* KEY TRANSPOSE: an octave either way */
#define TRANSPOSE_WAIT 99                      /* set_transpose: the next key sets it */
#define HOME_PARAM P_CUTOFF                     /* the start screen's: the VCF's section */

int aj_program_number(int index) { return (index / 8 + 1) * 10 + index % 8 + 1; }

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static int in_list(const int *list, int n, int param)   /* its index, -1 not there */
{
    int i;
    for (i = 0; i < n; i++)
        if (list[i] == param)
            return i;
    return -1;
}

/* ------------------------------------------------------------------ queue --- */
static void push(aj_app_t *a, int type, int x, int y, int z)
{
    uint32_t h = a->q_head, next = (h + 1) % AJ_CMDQ;
    if (next == a->q_tail)
        return;                                    /* full: dropped (the UI never sends this many in 6 ms) */
    a->q[h].type = (uint8_t)type;
    a->q[h].a = (uint8_t)x;
    a->q[h].b = (uint8_t)y;
    a->q[h].c = (uint8_t)z;
    a->q_head = next;
}

/* a program to the engine: its values, then CMD_LOAD (the OS's tone load: the envelopes start again) or none (an
 * edit's change: COMPARE, a SysEx load) */
static void push_program(aj_app_t *a, const aj_program_t *p, int load)
{
    int i;
    for (i = 0; i < AJ_NPARAM; i++)
        push(a, CMD_PARAM, i, p->p[i], 0);
    if (load)
        push(a, CMD_LOAD, 0, 0, 0);
}

/* ------------------------------------------------------------------ audio thread --- */
static void synth_emit(void *ctx, int note, int velocity)
{
    aj_synth_t *s = ctx;
    aj_synth_midi(s, velocity ? 0x90 : 0x80, (uint8_t)note, (uint8_t)velocity);
}

static void seq_emit(void *ctx, int note, int velocity) { synth_emit(((aj_app_t *)ctx)->synth, note, velocity); }

/* what chord mode plays (a chord, or the note itself): to the arpeggiator when it is on, else to the synth */
static void chord_out(void *ctx, int note, int velocity)
{
    aj_app_t *a = ctx;
    if (a->arp.on)
        arp_note(&a->arp, note, velocity);
    else
        synth_emit(a->synth, note, velocity);
}

static void seq_tick(void *ctx) { arp_clock(&((aj_app_t *)ctx)->arp); }   /* the arpeggiator in time with it */

static void seq_cfg(seq_t *s, int field, int v)   /* field: track x NSEQF + SEQF_*, or the clock row's */
{
    if (field < SEQ_TRACKS * NSEQF) {
        seq_track_t *t = &s->cfg.t[field / NSEQF];
        switch (field % NSEQF) {
        case SEQF_STEPS: t->steps = (uint8_t)v; break;
        case SEQF_PULSES: t->pulses = (uint8_t)v; break;
        case SEQF_ROTATE: t->rotate = (uint8_t)v; break;
        default: t->note = (uint8_t)v; break;
        }
    } else if (field == SEQ_TRACKS * NSEQF + SEQC_DIV) {
        s->cfg.div = (uint8_t)v;
    } else {
        s->cfg.gate = (uint8_t)v;
    }
}

/* a note from the keys or MIDI: while the sequencer runs (the arpeggiator off), a key transposes it (a release still
 * goes on: a note held from before ends); else through chord mode to the arpeggiator when it is on, else the synth */
static void note_route(aj_app_t *a, int note, int velocity)   /* velocity 0: off */
{
    if (!a->arp.on && a->seq.running && velocity)
        seq_key(&a->seq, note);
    else
        chord_note(&a->chord, note, velocity);
}

static void chord_cfg(chord_cfg_t *c, int field, int v)
{
    switch (field) {
    case CHORDF_KEY: c->key = (uint8_t)v; break;
    case CHORDF_SCALE: c->scale = (uint8_t)v; break;
    case CHORDF_TYPE: c->type = (uint8_t)v; break;
    default: c->voicing = (uint8_t)v; break;
    }
}

static void arp_cfg(arp_t *r, int field, int v)
{
    switch (field) {
    case ARPF_MODE: r->cfg.mode = (uint8_t)v; break;
    case ARPF_RANGE: r->cfg.range = (uint8_t)v; break;
    case ARPF_TEMPO: r->cfg.bpm = (uint8_t)v; break;
    case ARPF_DIV: r->cfg.div = (uint8_t)v; break;
    case ARPF_GATE: r->cfg.gate = (uint8_t)v; break;
    default: arp_set_latch(r, v); break;
    }
}

void aj_app_clock_align(aj_app_t *a)
{
    arp_start(&a->arp);
    seq_start(&a->seq);
}

static void transport(aj_app_t *a, int on)       /* audio thread: an external start or stop, the sequencer's PLAY */
{
    seq_set_running(&a->seq, on);
    a->transport_on = on;
    a->transport_n = a->transport_n + 1u;
}

void aj_app_midi_audio(aj_app_t *a, uint8_t st, uint8_t d1, uint8_t d2)
{
    switch (st >= 0xF0 ? st : st & 0xF0) {
    case 0xF8: arp_clock(&a->arp); seq_clock(&a->seq); return;
    case 0xFA:
    case 0xFB:
        arp_start(&a->arp);
        transport(a, 1);
        return;
    case 0xFC:
        arp_stop(&a->arp);
        transport(a, 0);
        return;
    case 0x90: note_route(a, d1, d2); return;
    case 0x80: note_route(a, d1, 0); return;
    case 0xC0: return;                             /* the app's (its banks), never the OS's memory and presets */
    case 0xB0:
        if (d1 == 0)                               /* bank select: the app's too */
            return;
        if (d1 == 7) {                             /* the volume: the app's, with MASTER (aj_app_master) */
            a->volume = a->told_volume = d2 & 0x7F;
            return;
        }
        if (d1 == 120 || d1 == 123)                /* all sound off, all notes off */
            arp_clear(&a->arp);
        if (d1 == 120)
            d1 = 123;                              /* (the OS knows all notes off only) */
        break;
    default:
        if (st >= 0xF0)
            return;
        break;
    }
    aj_synth_midi(a->synth, st, d1, d2);
}

/* the engine's state that is not the tone: after a restart (CMD_PANIC) and at the start */
static void engine_globals(aj_app_t *a)
{
    aj_synth_t *s = a->synth;
    s->os.ram[AJ_RAM_MASTER_TUNE] = a->set.tune;
    aj_synth_midi(s, 0xB0, 5, a->set.porta_time);
    aj_synth_midi(s, 0xB0, 65, a->set.porta ? 127 : 0);
    aj_synth_midi(s, 0xB0, 64, a->hold ? 127 : 0);
}

void aj_app_audio(aj_app_t *a, float *out, float *right, uint32_t n)
{
    aj_synth_t *s = a->synth;
    while (a->q_tail != a->q_head) {
        aj_cmd_t c = a->q[a->q_tail];
        a->q_tail = (a->q_tail + 1) % AJ_CMDQ;
        switch (c.type) {
        case CMD_NOTE_ON: note_route(a, c.a, c.b); break;
        case CMD_NOTE_OFF: note_route(a, c.a, 0); break;
        case CMD_PARAM:
            if (c.a < AJ_NPARAM && a->playing.p[c.a] != c.b) {
                a->playing.p[c.a] = c.b;
                a->tone_changed = 1;
            }
            break;
        case CMD_LOAD: a->tone_load = 1; break;
        case CMD_MIDI: aj_app_midi_audio(a, c.a, c.b, c.c); break;
        case CMD_TUNE: s->os.ram[AJ_RAM_MASTER_TUNE] = c.a; break;
        case CMD_ALL_OFF: chord_clear(&a->chord); arp_clear(&a->arp); aj_synth_midi(s, 0xB0, 123, 0); break;
        case CMD_PANIC: {                          /* every voice silent now: the engine starts again, same tone */
            const aj_split_t *split = s->split;    /* (the other core's, kept) */
            chord_clear(&a->chord);
            arp_clear(&a->arp);
            seq_stop(&a->seq);
            aj_synth_init(s, s->os.rom, 0);
            aj_synth_split(s, split);
            engine_globals(a);
            a->tone_load = 1;
            break;
        }
        case CMD_HOLD: aj_synth_midi(s, 0xB0, 64, c.a ? 127 : 0); break;
        case CMD_PORTA: aj_synth_midi(s, 0xB0, 65, c.a ? 127 : 0); break;
        case CMD_PORTA_TIME: aj_synth_midi(s, 0xB0, 5, c.a); break;
        case CMD_ARP_ON: arp_set_on(&a->arp, c.a); break;
        case CMD_ARP_CFG: arp_cfg(&a->arp, c.a, c.b); break;
        case CMD_SEQ_ON:
            seq_set_running(&a->seq, c.a);
            if (!c.a && !a->seq.ext && a->arp.ext)   /* the arpeggiator followed the sequencer: its own tempo */
                arp_free(&a->arp);
            break;
        case CMD_SEQ_CFG: seq_cfg(&a->seq, c.a, c.b); break;
        case CMD_SEQ_OCTAVE: seq_octave(&a->seq, c.a - 1); break;
        case CMD_MONO: a->mono_audio = c.a; break;
        case CMD_CHORD_ON: a->chord.on = c.a; break;
        case CMD_CHORD_CFG: chord_cfg(&a->chord.cfg, c.a, c.b); break;
        default: break;
        }
    }
    if (a->tone_load || a->tone_changed) {         /* once for every change in the queue */
        uint8_t rec[AJ_TONE_BYTES];
        aj_program_encode(&a->playing, rec);
        if (a->tone_load)
            aj_synth_tone(s, rec, 0);
        else
            aj_os_set_tone(&s->os, rec);
        a->tone_load = a->tone_changed = 0;
    }
    seq_run(&a->seq, n, a->arp.cfg.bpm);
    arp_run(&a->arp, n);
    aj_synth_render_lr(s, out, a->mono_audio ? 0 : right, n);
    if (right && a->mono_audio)
        memcpy(right, out, n * sizeof *out);
}

void aj_app_panic(aj_app_t *a) { push(a, CMD_PANIC, 0, 0, 0); }

/* ------------------------------------------------------------------ store --- */
/* what a bank is before anything is written to it: A the OS ROM's 64 presets, or the build's when no ROM
 * is loaded; the others the build's */
typedef char own_banks_match[AJ_OWN_NBANKS == AJ_BANKS ? 1 : -1];

/* bank b as the build gives it, but A the ROM's presets when the ROM has them */
static void bank_defaults(aj_app_t *a, int b)
{
    const aj_rom_t *rom = a->synth->os.rom;
    int i;
    for (i = 0; i < AJ_PROGRAMS; i++) {
        if (b == 0 && rom->has_presets)
            aj_program_decode(&a->bank[i], rom->preset[i]);
        else
            a->bank[i] = AJ_OWN_BANKS[b][i];
    }
}

static int bank_obj(int b) { return b < 4 ? STORE_BANK_A + b : STORE_BANK_E + b - 4; }

static struct {
    uint32_t magic;
    uint8_t rec[AJ_PROGRAMS][32];   /* a bulk dump's records: the 31 bytes and a zero */
    uint8_t extras[AJ_PROGRAMS][PX_BYTES];   /* stored when a program has any: without them, as 1.0.0 */
} bank_buf;
#define BANK_SOUNDS __builtin_offsetof(__typeof__(bank_buf), extras)
typedef char bank_fits_an_object[sizeof bank_buf <= 3840u ? 1 : -1];

/* bank b into RAM: what the build gives, then what was written in the store over it */
static void bank_load(aj_app_t *a, int b)
{
    int i, n;
    bank_defaults(a, b);
    memset(a->extras, 0, sizeof a->extras);
    a->bank_loaded = b;
    memset(&bank_buf, 0, sizeof bank_buf);
    n = a->store.load ? a->store.load(bank_obj(b), &bank_buf, sizeof bank_buf) : -1;
    if ((n != (int)sizeof bank_buf && n != (int)BANK_SOUNDS) || bank_buf.magic != BANK_MAGIC)
        return;
    memcpy(a->extras, bank_buf.extras, sizeof a->extras);
    for (i = 0; i < AJ_PROGRAMS; i++)
        aj_program_decode(&a->bank[i], bank_buf.rec[i]);
}

static int bank_save(aj_app_t *a)               /* the bank in RAM */
{
    uint32_t i, n = BANK_SOUNDS;
    bank_buf.magic = BANK_MAGIC;
    memcpy(bank_buf.extras, a->extras, sizeof bank_buf.extras);
    for (i = 0; i < AJ_PROGRAMS; i++) {
        aj_program_encode(&a->bank[i], bank_buf.rec[i]);
        bank_buf.rec[i][31] = 0;
        if (bank_buf.extras[i][0])
            n = sizeof bank_buf;
    }
    return a->store.save ? a->store.save(bank_obj(a->bank_loaded), &bank_buf, n) : -1;
}

/* a bank back to what the build gives: its object emptied, so the programs written there are gone */
static void bank_restore(aj_app_t *a, int b)
{
    static const uint8_t none = 0;
    int ok = a->store.save && a->store.save(bank_obj(b), &none, 0) == 0;
    char t[8];
    a->write_armed = 0;
    if (ok && a->bank_loaded == b) {
        bank_load(a, b);
        aj_app_load_program(a, b, a->prog);
    }
    aj_strcpy(t, "BANK A", sizeof t);
    t[5] = (char)('A' + b);
    aj_app_say(a, t, ok ? "RESTORED" : "NOT RESTORED");
}

static void settings_defaults(aj_settings_t *s)
{
    memset(s, 0, sizeof *s);
    s->magic = SETTINGS_MAGIC;
    s->tune = TUNE_DEFAULT;
    s->porta_time = PORTA_TIME_DEFAULT;
    arp_defaults(&s->arp);
    seq_defaults(&s->seq);
    chord_defaults(&s->chord);
}

/* the extras in use, and others in their place (the audio thread told what changes) */
static px_set_t extras_now(const aj_app_t *a)
{
    px_set_t s;
    s.arp = a->set.arp;
    s.seq = a->set.seq;
    s.chord = a->set.chord;
    s.on = (uint8_t)((a->arp_on ? PX_ARP : 0) | (a->chord_on ? PX_CHORD : 0));
    return s;
}

static void set_extras(aj_settings_t *to, const px_set_t *s)
{
    to->arp = s->arp;
    to->seq = s->seq;
    to->chord = s->chord;
}

static int settings_load(aj_app_t *a)          /* 1 loaded, 0 the defaults */
{
    aj_settings_t *s = &a->set;
    int n;
    memset(s, 0, sizeof *s);
    n = a->store.load ? a->store.load(STORE_SETTINGS, s, sizeof *s) : -1;
    if (n != (int)sizeof *s || s->magic != SETTINGS_MAGIC || s->midi_ch > 16 || s->velocity < -5 || s->velocity > 5
        || s->bank >= AJ_BANKS || s->prog >= AJ_PROGRAMS || s->octave < -2 || s->octave > 2 || s->porta > 1
        || s->porta_time > 127 || s->mono > 1 || s->link > 1 || s->ignore > 1 || !arp_cfg_valid(&s->arp) || !seq_cfg_valid(&s->seq)
        || !chord_cfg_valid(&s->chord)) {
        settings_defaults(s);
        return 0;
    }
    return 1;
}

static int settings_save(aj_app_t *a)          /* with the player's own extras, not a preset's in use */
{
    const px_set_t now = extras_now(a);
    aj_settings_t to_store = a->set;
    set_extras(&to_store, px_own(&a->use, &now));
    return a->store.save ? a->store.save(STORE_SETTINGS, &to_store, sizeof to_store) : -1;
}

/* ------------------------------------------------------------------ program --- */
void aj_app_say(aj_app_t *a, const char *l1, const char *l2)
{
    aj_strcpy(a->msg[0], l1 ? l1 : "", sizeof a->msg[0]);
    aj_strcpy(a->msg[1], l2 ? l2 : "", sizeof a->msg[1]);
    a->msg_until = a->now + SAY_MS;
    a->dirty = 1;
}

static void release_keys(aj_app_t *a)
{
    int k;
    for (k = 0; k < NKEY; k++)
        if (a->keys >> k & 1u)
            push(a, CMD_NOTE_OFF, a->key_note[k], 0, 0);
    a->keys = 0;
}

static void push_extra(aj_app_t *a, int f, int v)      /* a setting by PX_*'s number: its rows' order on the pages */
{
    if (f < PX_TRACK)
        push(a, CMD_ARP_CFG, ARPF_MODE + f, v, 0);
    else if (f < PX_SEQ_DIV)
        push(a, CMD_SEQ_CFG, f - PX_TRACK, v, 0);
    else if (f < PX_KEY)
        push(a, CMD_SEQ_CFG, SEQ_TRACKS * NSEQF + SEQC_DIV + f - PX_SEQ_DIV, v, 0);
    else
        push(a, CMD_CHORD_CFG, CHORDF_KEY + f - PX_KEY, v, 0);
}

static void extras_put(aj_app_t *a, const px_set_t *s)   /* in use from now on; the sequencer plays on, or waits for PLAY */
{
    const px_set_t now = extras_now(a);
    const int turned = now.on ^ s->on;
    int f;
    if (px_same(&now, s))
        return;
    if (turned) {                                  /* what sounds now ends first: no note left on either side */
        release_keys(a);
        push(a, CMD_ALL_OFF, 0, 0, 0);
    }
    set_extras(&a->set, s);
    for (f = 0; f < PX_NFIELD; f++)
        if (px_get(&now, f) != px_get(s, f))
            push_extra(a, f, px_get(s, f));
    a->arp_on = (s->on & PX_ARP) != 0;
    a->chord_on = (s->on & PX_CHORD) != 0;
    if (turned & PX_ARP)
        push(a, CMD_ARP_ON, a->arp_on, 0, 0);
    if (turned & PX_CHORD)
        push(a, CMD_CHORD_ON, a->chord_on, 0, 0);
    a->dirty = 1;
}

static void extras_recall(aj_app_t *a)         /* the program playing: its extras, or the player's own */
{
    px_set_t live = extras_now(a), preset;
    px_arrive(&a->use, !a->set.ignore && px_unpack(a->extras[a->prog], &preset) ? &preset : 0, &live);
    extras_put(a, &live);
}

static void extras_ignore(aj_app_t *a, int on)
{
    if (a->set.ignore == on)
        return;
    a->set.ignore = (uint8_t)on;
    if (on) {
        px_set_t live = extras_now(a);
        px_leave(&a->use, &live);
        extras_put(a, &live);
    } else {
        extras_recall(a);
    }
}

int aj_app_extras(const aj_app_t *a)
{
    const px_set_t now = extras_now(a);
    px_set_t s;
    return !px_unpack(a->extras[a->prog], &s) ? 0 : px_same(&s, &now) ? 2 : 1;
}

void aj_app_load_program(aj_app_t *a, int bank, int prog)
{
    a->bank_sel = clampi(bank, 0, AJ_BANKS - 1);
    a->prog = clampi(prog, 0, AJ_PROGRAMS - 1);
    if (a->bank_loaded != a->bank_sel)
        bank_load(a, a->bank_sel);
    a->edit = a->stored = a->bank[a->prog];
    a->edited = a->comparing = 0;
    a->write_armed = 0;
    a->set.bank = (uint8_t)a->bank_sel;
    a->set.prog = (uint8_t)a->prog;
    push_program(a, &a->edit, 1);
    extras_recall(a);
    a->prog_shown_until = a->now + 1500u;
    a->dirty = 1;
}

const aj_program_t *aj_app_shown(const aj_app_t *a) { return a->comparing ? &a->stored : &a->edit; }

int aj_app_value(const aj_app_t *a, int param) { return aj_app_shown(a)->p[param]; }

static int differs(const aj_program_t *x, const aj_program_t *y)
{
    return memcmp(x->p, y->p, AJ_NPARAM) != 0 || memcmp(x->name, y->name, AJ_NAME_LEN) != 0;
}

/* the computer knows what plays now (aj_app_tx tells it only what changes after) */
static void told_all(aj_app_t *a)
{
    a->told_prog = a->bank_sel * AJ_PROGRAMS + a->prog;
    a->told_bank_sent = 0;
    memcpy(a->told, aj_app_shown(a)->p, AJ_NPARAM);
    memcpy(a->told_name, aj_app_shown(a)->name, sizeof a->told_name);
}

void aj_app_select_param(aj_app_t *a, int param)
{
    if (param >= 0 && param < AJ_NPARAM) {
        a->param = param;
        a->prog_shown_until = 0;
        a->dirty = 1;
    }
}

static void compare_off(aj_app_t *a)
{
    if (a->comparing) {
        a->comparing = 0;
        push_program(a, &a->edit, 0);
    }
}

void aj_app_set_param(aj_app_t *a, int param, int value)
{
    compare_off(a);
    value = clampi(value, 0, AJ_PARAM[param].max);
    if (a->edit.p[param] == value)
        return;
    a->edit.p[param] = (uint8_t)value;
    a->edited = differs(&a->edit, &a->stored);
    a->write_armed = 0;
    push(a, CMD_PARAM, param, value, 0);
    a->dirty = 1;
}

/* the edit buffer to program `prog` of the bank playing, which plays then, with the extras as `extras` says (*given:
 * WRITE_THESE's); 0 written */
enum { WRITE_SOUND, WRITE_IN_USE, WRITE_NONE, WRITE_THESE };
static int write_program(aj_app_t *a, int prog, int extras, const px_set_t *given)
{
    char t[24] = "WRITTEN ";
    int n = aj_program_number(prog), from = a->prog;
    uint8_t *x = a->extras[prog];
    compare_off(a);
    a->prog = prog;
    a->set.prog = (uint8_t)prog;
    if (extras == WRITE_IN_USE && a->set.ignore) {     /* (ignored: those the program playing has go along) */
        if (from != prog)
            memcpy(x, a->extras[from], PX_BYTES);
    } else if (extras == WRITE_IN_USE) {
        const px_set_t now = extras_now(a);
        px_pack(x, &now);
        px_taken(&a->use);
    } else if (extras == WRITE_THESE) {
        px_pack(x, given);
    } else if (extras == WRITE_NONE || memcmp(a->bank[prog].p, a->edit.p, AJ_NPARAM) != 0) {
        memset(x, 0, PX_BYTES);                /* (another sound, from what knows nothing of them) */
    }
    if (extras == WRITE_NONE || extras == WRITE_THESE || (extras == WRITE_SOUND && from != prog))
        extras_recall(a);
    a->bank[a->prog] = a->edit;
    a->stored = a->edit;
    a->edited = 0;
    a->write_armed = 0;
    t[8] = (char)('A' + a->bank_sel);
    t[9] = (char)('0' + n / 10);
    t[10] = (char)('0' + n % 10);
    t[11] = 0;
    if (bank_save(a) == 0 && settings_save(a) == 0) {
        aj_app_say(a, t, "");
        return 0;
    }
    aj_app_say(a, "WRITE", "FAILED");
    return -1;
}

/* ------------------------------------------------------------------ controls --- */
static void set_octave(aj_app_t *a, int o)
{
    char t[3];
    release_keys(a);
    a->set.octave = (int8_t)o;
    t[0] = o < 0 ? '-' : '+';
    t[1] = (char)('0' + (o < 0 ? -o : o));
    t[2] = 0;
    aj_app_say(a, "OCTAVE", t);
}

/* KEY TRANSPOSE: the semitones, or the next key to set them (-1) */
static void set_transpose(aj_app_t *a, int semitones)
{
    char t[4];
    a->ktr_wait = 0;
    if (semitones == TRANSPOSE_WAIT) {
        a->ktr_wait = 1;
        aj_app_say(a, "KEY TRANSPOSE", "PRESS A KEY");
        return;
    }
    a->transpose = clampi(semitones, -TRANSPOSE_MAX, TRANSPOSE_MAX);
    t[0] = a->transpose < 0 ? '-' : '+';
    t[1] = (char)('0' + (a->transpose < 0 ? -a->transpose : a->transpose) / 10);
    t[2] = (char)('0' + (a->transpose < 0 ? -a->transpose : a->transpose) % 10);
    t[3] = 0;
    aj_app_say(a, "KEY TRANSPOSE", t);
}

/* the keys' octave and transposition as own frame 08 has them: octave + 2, semitones + 12 or 7F waiting */
static int keys_state(const aj_app_t *a)
{
    return (a->set.octave + 2) | (a->ktr_wait ? 0x7F : a->transpose + TRANSPOSE_MAX) << 8;
}

static void global_change(aj_app_t *a, int delta)
{
    switch (a->global_sel) {
    case GLOBAL_TUNE:
        a->set.tune = (uint8_t)clampi(a->set.tune + delta, 0, 255);
        push(a, CMD_TUNE, a->set.tune, 0, 0);
        break;
    case GLOBAL_MIDI_CH: a->set.midi_ch = (uint8_t)clampi(a->set.midi_ch + delta, 0, 16); break;
    case GLOBAL_VELOCITY: a->set.velocity = (int8_t)clampi(a->set.velocity + delta, -5, 5); break;
    case GLOBAL_PORTA:                             /* ALGO up on, down off */
        a->set.porta = delta > 0;
        push(a, CMD_PORTA, a->set.porta, 0, 0);
        break;
    case GLOBAL_PORTA_TIME:
        a->set.porta_time = (uint8_t)clampi(a->set.porta_time + delta, 0, 127);
        push(a, CMD_PORTA_TIME, a->set.porta_time, 0, 0);
        break;
    case GLOBAL_STEREO:                            /* ALGO up on, down off */
        a->set.mono = delta < 0;
        push(a, CMD_MONO, a->set.mono, 0, 0);
        break;
    case GLOBAL_LINK: a->set.link = delta > 0; break;   /* ALGO up on, down off (app.c starts the Wi-Fi) */
    case GLOBAL_EXTRAS: extras_ignore(a, delta < 0); break;   /* ALGO up on, down off */
    case GLOBAL_RESTORE:                           /* ALGO: the bank */
        a->restore_bank = clampi(a->restore_bank + delta, 0, AJ_BANKS - 1);
        a->write_armed = 0;
        break;
    case GLOBAL_HOLD:                              /* ALGO up on, down off */
    default:
        if ((delta > 0) != a->hold) {
            a->hold = delta > 0;
            push(a, CMD_HOLD, a->hold, 0, 0);
        }
        break;
    }
    a->dirty = 1;
}

/* the arpeggiator: on with the ARP page; the UI's settings, and the audio thread's copy through the queue */
static void arp_switch(aj_app_t *a, int on)
{
    release_keys(a);                               /* what sounds now ends first: no note left on either side */
    push(a, CMD_ALL_OFF, 0, 0, 0);
    a->arp_on = on;
    push(a, CMD_ARP_ON, on, 0, 0);
    aj_app_say(a, "ARP", on ? "ON" : "OFF");
}

static void arp_change(aj_app_t *a, int delta)
{
    arp_cfg_t *c = &a->set.arp;
    int v;
    switch (a->arp_sel) {
    case ARPF_MODE: v = c->mode = (uint8_t)clampi(c->mode + delta, 0, ARP_NMODE - 1); break;
    case ARPF_RANGE: v = c->range = (uint8_t)clampi(c->range + delta, 1, ARP_RANGE_MAX); break;
    case ARPF_TEMPO: v = c->bpm = (uint8_t)clampi(c->bpm + delta, ARP_BPM_MIN, ARP_BPM_MAX); break;
    case ARPF_DIV: v = c->div = (uint8_t)clampi(c->div + delta, 0, ARP_NDIV - 1); break;
    case ARPF_GATE: v = c->gate = (uint8_t)clampi(c->gate + 5 * delta, ARP_GATE_MIN, ARP_GATE_MAX); break;
    default: v = c->latch = delta > 0; break;
    }
    push(a, CMD_ARP_CFG, a->arp_sel, v, 0);
}

static void seq_switch(aj_app_t *a, int on)
{
    a->seq_on = on;
    push(a, CMD_SEQ_ON, on, 0, 0);
    aj_app_say(a, "SEQ", on ? "PLAY" : "STOP");
}

static void chord_switch(aj_app_t *a, int on)
{
    release_keys(a);                               /* what sounds now ends first, as a note or as a chord */
    push(a, CMD_ALL_OFF, 0, 0, 0);
    a->chord_on = on;
    push(a, CMD_CHORD_ON, on, 0, 0);
    aj_app_say(a, "CHORDS", on ? "ON" : "OFF");
}

static void rec_tap(aj_app_t *a)                   /* on, with its page; on its page, off; elsewhere, its page */
{
    if (!a->chord_on) {
        chord_switch(a, 1);
        a->page = PAGE_CHORD;
    } else if (a->page == PAGE_CHORD) {
        chord_switch(a, 0);
        a->page = PAGE_MAIN;
    } else {
        a->page = PAGE_CHORD;
    }
}

static void chord_change(aj_app_t *a, int field, int delta)
{
    static const int N[NCHORDF] = {12, CHORD_NSCALE, CHORD_NTYPE, CHORD_NVOICING};
    chord_cfg_t *c = &a->set.chord;
    uint8_t *f = field == CHORDF_KEY ? &c->key : field == CHORDF_SCALE ? &c->scale : field == CHORDF_TYPE ? &c->type
                                                                                                       : &c->voicing;
    int v = field == CHORDF_KEY ? ((*f + delta) % 12 + 12) % 12 : clampi(*f + delta, 0, N[field] - 1);
    *f = (uint8_t)v;
    a->chord_sel = field;
    push(a, CMD_CHORD_CFG, field, v, 0);
}

/* REC held, a key: the chords' key (chord mode on, its page shown); the key does not sound */
static void chord_key(aj_app_t *a, int note)
{
    static const char *const NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    a->set.chord.key = (uint8_t)(note % 12);
    push(a, CMD_CHORD_CFG, CHORDF_KEY, a->set.chord.key, 0);
    a->rec_keyed = 1;
    if (!a->chord_on)
        chord_switch(a, 1);
    a->page = PAGE_CHORD;
    a->chord_sel = CHORDF_KEY;
    aj_app_say(a, "KEY", NAME[a->set.chord.key]);
}

static void compare_toggle(aj_app_t *a)
{
    if (!a->edited && !a->comparing) {
        aj_app_say(a, "COMPARE", "NOT EDITED");
    } else {
        a->comparing = !a->comparing;
        push_program(a, a->comparing ? &a->stored : &a->edit, 0);
        aj_app_say(a, "COMPARE", a->comparing ? "STORED" : "EDITED");
    }
}

static void seq_push_track(aj_app_t *a, int track)
{
    const seq_track_t *t = &a->set.seq.t[track];
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_STEPS, t->steps, 0);
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_PULSES, t->pulses, 0);
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_ROTATE, t->rotate, 0);
    push(a, CMD_SEQ_CFG, track * NSEQF + SEQF_NOTE, t->note, 0);
}

static void seq_change(aj_app_t *a, int field, int delta)   /* field: SEQF_* on a track's row, SEQC_* on the clock's */
{
    seq_cfg_t *c = &a->set.seq;
    if (a->seq_sel < SEQ_TRACKS) {
        seq_track_t *t = &c->t[a->seq_sel];
        switch (field) {
        case SEQF_STEPS:
            t->steps = (uint8_t)clampi(t->steps + delta, 1, SEQ_STEPS_MAX);
            t->pulses = (uint8_t)clampi(t->pulses, 0, t->steps);
            t->rotate = (uint8_t)clampi(t->rotate, 0, t->steps - 1);
            break;
        case SEQF_PULSES: t->pulses = (uint8_t)clampi(t->pulses + delta, 0, t->steps); break;
        case SEQF_ROTATE: t->rotate = (uint8_t)((t->rotate + delta % t->steps + t->steps) % t->steps); break;
        default: t->note = (uint8_t)clampi(t->note + delta, 0, 127); break;
        }
        seq_push_track(a, a->seq_sel);
        return;
    }
    switch (field) {
    case SEQC_TEMPO:
        a->set.arp.bpm = (uint8_t)clampi(a->set.arp.bpm + delta, ARP_BPM_MIN, ARP_BPM_MAX);
        push(a, CMD_ARP_CFG, ARPF_TEMPO, a->set.arp.bpm, 0);
        break;
    case SEQC_DIV:
        c->div = (uint8_t)clampi(c->div + delta, 0, ARP_NDIV - 1);
        push(a, CMD_SEQ_CFG, SEQ_TRACKS * NSEQF + SEQC_DIV, c->div, 0);
        break;
    case SEQC_GATE:
        c->gate = (uint8_t)clampi(c->gate + 5 * delta, ARP_GATE_MIN, ARP_GATE_MAX);
        push(a, CMD_SEQ_CFG, SEQ_TRACKS * NSEQF + SEQC_GATE, c->gate, 0);
        break;
    default: break;
    }
}

void aj_app_enc(aj_app_t *a, int enc, int delta)
{
    if (!delta)
        return;
    a->dirty = 1;
    switch (enc) {
    case ENC_PRESET:
        if (a->sel_down) {                         /* SEL held: the bank, the same program number in it */
            a->sel_turned = 1;
            aj_app_load_program(a, a->bank_sel + delta, a->prog);
        } else {
            aj_app_load_program(a, a->bank_sel, a->prog + delta);
        }
        break;
    case ENC_SELECT:
        if (a->page == PAGE_GLOBAL)
            a->global_sel = clampi(a->global_sel + delta, 0, NGLOBAL - 1);
        else if (a->page == PAGE_ARP)
            a->arp_sel = clampi(a->arp_sel + delta, 0, NARPF - 1);
        else if (a->page == PAGE_SEQ)
            a->seq_sel = clampi(a->seq_sel + delta, 0, SEQ_ROWS - 1);
        else if (a->page == PAGE_CHORD)
            a->chord_sel = clampi(a->chord_sel + delta, 0, NCHORDF - 1);
        else                                       /* the JU-2's PARAMETER dial: 1 .. 36 */
            aj_app_select_param(a, clampi(a->param + delta, 0, AJ_NPARAM - 1));
        break;
    case ENC_ALGO:
        if (a->page == PAGE_GLOBAL)
            global_change(a, delta);
        else if (a->page == PAGE_ARP)
            arp_change(a, delta);
        else if (a->page == PAGE_SEQ)
            seq_change(a, a->seq_sel < SEQ_TRACKS ? SEQF_PULSES : SEQC_TEMPO, delta);
        else if (a->page == PAGE_CHORD)
            chord_change(a, a->chord_sel, delta);
        else
            aj_app_set_param(a, a->param, a->edit.p[a->param] + delta);
        break;
    default:
        if (enc < ENC_K1 || enc > ENC_K4)
            break;
        if (a->page == PAGE_SEQ) {
            seq_change(a, enc - ENC_K1, delta);
        } else if (a->page == PAGE_CHORD) {
            chord_change(a, enc - ENC_K1, delta);
        } else {
            int p = KNOB_PARAM[enc - ENC_K1];
            aj_app_select_param(a, p);
            aj_app_set_param(a, p, a->edit.p[p] + delta);
        }
        break;
    }
}

static void page_toggle(aj_app_t *a, int page) { a->page = a->page == page ? PAGE_MAIN : page; }

/* a button that steps through a list of parameters: the first, then the next on each press */
static void step_params(aj_app_t *a, const int *list, int n)
{
    int i = in_list(list, n, a->param);
    a->page = PAGE_MAIN;
    aj_app_select_param(a, list[i < 0 ? 0 : (i + 1) % n]);
}

static void save_pressed(aj_app_t *a)
{
    char t[24];
    if (a->page == PAGE_GLOBAL && a->global_sel == GLOBAL_RESTORE) {   /* twice: the bank restored */
        if (a->write_armed && a->now - a->write_armed < WRITE_WINDOW_MS) {
            bank_restore(a, a->restore_bank);
        } else {
            a->write_armed = a->now ? a->now : 1;
            aj_strcpy(t, "RESTORE BANK A?", sizeof t);
            t[13] = (char)('A' + a->restore_bank);
            aj_app_say(a, t, "SAVE AGAIN");
            a->msg_until = a->now + WRITE_WINDOW_MS;
        }
    } else if (a->page == PAGE_GLOBAL) {
        int ok = settings_save(a) == 0;
        aj_app_say(a, ok ? "SETTINGS" : "SAVE", ok ? "SAVED" : "FAILED");
    } else if (a->write_armed && a->now - a->write_armed < WRITE_WINDOW_MS) {
        write_program(a, a->prog, WRITE_IN_USE, 0);
    } else {
        int n = aj_program_number(a->prog);
        a->write_armed = a->now ? a->now : 1;
        aj_strcpy(t, "WRITE TO ", sizeof t);
        t[9] = (char)('A' + a->bank_sel);
        t[10] = (char)('0' + n / 10);
        t[11] = (char)('0' + n % 10);
        t[12] = '?';
        t[13] = 0;
        aj_app_say(a, t, "SAVE AGAIN");
        a->msg_until = a->now + WRITE_WINDOW_MS;
    }
}

void aj_app_button(aj_app_t *a, int btn, int down)
{
    a->dirty = 1;
    /* SEL: a tap, the next bank; held, PRESET chooses one (aj_app_enc). REC: a tap, chord mode; held, a key sets the
     * chords' key (aj_app_key). EDIT: a tap, the grid; held 0.5 s, COMPARE (aj_app_time). They act on release */
    if (btn == BTN_SEL) {
        if (down) {
            a->sel_down = a->now | 1u;
            a->sel_turned = 0;
        } else if (a->sel_down) {
            a->sel_down = 0;
            if (!a->sel_turned)
                aj_app_load_program(a, (a->bank_sel + 1) % AJ_BANKS, a->prog);
        }
        return;
    }
    if (btn == BTN_REC || btn == BTN_EDIT) {
        uint32_t *at = btn == BTN_REC ? &a->rec_down : &a->edit_down;
        if (down) {
            *at = a->now | 1u;
            if (btn == BTN_REC)
                a->rec_keyed = 0;
            else
                a->edit_held = 0;
        } else if (*at) {
            *at = 0;
            if (btn == BTN_REC && !a->rec_keyed)
                rec_tap(a);
            else if (btn == BTN_EDIT && !a->edit_held)
                page_toggle(a, PAGE_GRID);
        }
        return;
    }
    if (!down)
        return;
    switch (btn) {
    case BTN_HOME:                                 /* the start screen: FX and LFO leave their section on MAIN */
        a->page = PAGE_MAIN;
        aj_app_select_param(a, HOME_PARAM);
        break;
    case BTN_GLO: page_toggle(a, PAGE_GLOBAL); break;
    case BTN_ENV:                                  /* the envelope's page; again, its next setting */
        if (a->page == PAGE_ENV && a->param >= P_T1)
            aj_app_select_param(a, a->param == P_ENV_KEY ? P_T1 : a->param + 1);
        else if (a->param < P_T1)
            aj_app_select_param(a, P_T1);
        a->page = PAGE_ENV;
        break;
    case BTN_LFO: step_params(a, LFO_PARAMS, 4); break;
    case BTN_FX: step_params(a, FX_PARAMS, 2); break;
    case BTN_SAVE: save_pressed(a); break;
    case BTN_ARP:                                  /* on, with its page; on its page, off; elsewhere, its page */
        if (!a->arp_on) {
            arp_switch(a, 1);
            a->page = PAGE_ARP;
        } else if (a->page == PAGE_ARP) {
            arp_switch(a, 0);
            a->page = PAGE_MAIN;
        } else {
            a->page = PAGE_ARP;
        }
        break;
    case BTN_SEQ: page_toggle(a, PAGE_SEQ); break;   /* the sequencer's page; PLAY starts and stops it */
    case BTN_PLAY: seq_switch(a, !a->seq_on); break;
    case BTN_OCTDN:
    case BTN_OCTUP: {
        int dir = btn == BTN_OCTUP ? 1 : -1, o = a->set.octave + dir;
        if (a->seq_on && !a->arp_on) {             /* the sequencer transposing: its octave, not the keys' */
            push(a, CMD_SEQ_OCTAVE, dir + 1, 0, 0);
            break;
        }
        if (o >= -2 && o <= 2)
            set_octave(a, o);
        break;
    }
    default:
        break;
    }
}

void aj_app_key(aj_app_t *a, int key, int down, int velocity)
{
    uint32_t bit;
    if (key < 0 || key >= NKEY)
        return;
    bit = 1u << key;
    if (down && a->rec_down) {                     /* REC held: the chords' key, not a note (nor its release) */
        chord_key(a, KEY_BASE_NOTE + key);
    } else if (down && a->ktr_wait) {              /* KEY TRANSPOSE: the key from middle C, not a note either */
        set_transpose(a, KEY_BASE_NOTE + key - 60);
    } else if (down && !(a->keys & bit)) {
        int note = KEY_BASE_NOTE + key + 12 * a->set.octave + a->transpose;
        a->keys |= bit;
        a->key_note[key] = (int8_t)note;
        push(a, CMD_NOTE_ON, note, clampi(velocity, 1, 127), 0);
    } else if (!down && (a->keys & bit)) {
        a->keys &= ~bit;
        push(a, CMD_NOTE_OFF, a->key_note[key], 0, 0);
    }
    a->dirty = 1;
}

void aj_app_midi(aj_app_t *a, uint8_t st, uint8_t d1, uint8_t d2)
{
    if (st == 0xF8 || st == 0xFA || st == 0xFB || st == 0xFC) {   /* MIDI clock and transport */
        push(a, CMD_MIDI, st, 0, 0);
        return;
    }
    if (st >= 0xF0)
        return;
    if (a->set.midi_ch && (st & 0x0F) != a->set.midi_ch - 1)
        return;
    if ((st & 0xF0) == 0xB0 && d1 == 0) {          /* bank select: A .. H (0 .. 7) for the program changes after */
        if (d2 < AJ_BANKS)
            a->midi_bank = d2;
        return;
    }
    if ((st & 0xF0) == 0xC0) {                     /* program change: 0..63 in the bank selected, 64..127 the next */
        aj_app_load_program(a, a->midi_bank + (d1 >> 6), d1 & 63);
        told_all(a);                               /* the sender knows (and asks for the dump it wants) */
        return;
    }
    push(a, CMD_MIDI, st, d1, d2);
}

/* ------------------------------------------------------------------ SysEx --- */
static int channel(const aj_app_t *a) { return a->set.midi_ch ? a->set.midi_ch - 1 : 0; }

static int apr_out(aj_app_t *a, uint8_t *out, const aj_program_t *p)
{
    static const uint8_t HEAD[7] = {0xF0, 0x41, 0x35, 0x00, 0x23, 0x20, 0x01};
    int i;
    memcpy(out, HEAD, sizeof HEAD);
    out[3] = (uint8_t)channel(a);
    for (i = 0; i < AJ_NPARAM; i++)
        out[7 + i] = (uint8_t)aj_apr_value(AJ_APR_PARAM[i], p->p[AJ_APR_PARAM[i]]);
    for (i = 0; i < AJ_NAME_LEN; i++) {
        int c;
        for (c = 0; c < 63 && AJ_CHARS[c] != p->name[i]; c++)
            ;
        out[7 + AJ_NPARAM + i] = (uint8_t)c;
    }
    out[AJ_SYSEX_APR - 1] = 0xF7;
    return AJ_SYSEX_APR;
}

static int own_head(uint8_t *out, int cmd)
{
    out[0] = 0xF0;
    out[1] = 0x7D;
    out[2] = 0x44;
    out[3] = 0x43;
    out[4] = (uint8_t)cmd;
    return 5;
}

static int own_reply(uint8_t *out, int code)
{
    own_head(out, 0x7E);
    out[5] = (uint8_t)code;
    out[6] = 0xF7;
    return 7;
}

/* an APR (its 46 bytes) into the edit buffer */
static void apr_in(aj_app_t *a, const uint8_t *d)
{
    aj_program_t prog = a->edit;
    int i;
    for (i = 0; i < AJ_NPARAM; i++)
        prog.p[AJ_APR_PARAM[i]] = (uint8_t)aj_from_apr(AJ_APR_PARAM[i], d[i] & 0x7F);
    for (i = 0; i < AJ_NAME_LEN; i++)
        prog.name[i] = AJ_CHARS[d[AJ_NPARAM + i] & 0x3F];
    compare_off(a);
    a->edit = prog;
    a->edited = differs(&a->edit, &a->stored);
    a->write_armed = 0;
    push_program(a, &a->edit, 0);
    memcpy(a->told, a->edit.p, AJ_NPARAM);
    memcpy(a->told_name, a->edit.name, sizeof a->told_name);
    aj_app_say(a, "SYSEX", "LOADED");
}

#define EXTRAS_BYTES (2u + 2u * PX_NFIELD)     /* 01 ON VALUE(2) .. */
static int extras_in(const uint8_t *p, px_set_t *s)
{
    int f;
    if (p[0] != 1 || p[1] & ~(PX_ARP | PX_CHORD))
        return 0;
    px_defaults(s);
    s->on = p[1];
    for (f = 0; f < PX_NFIELD; f++)
        if (!px_set(s, f, p[2 + 2 * f] << 7 | p[3 + 2 * f]))
            return 0;
    return 1;
}

static int extras_sysex(aj_app_t *a, const uint8_t *p, uint32_t n, uint8_t *out)   /* 0A */
{
    px_set_t s = extras_now(a);
    int i = own_head(out, 0x0A), f, has = 1;
    if (n == 5 + EXTRAS_BYTES && p[4] == AJ_IN_USE) {
        if (!extras_in(p + 5, &s))
            return 0;
        extras_put(a, &s);
        px_taken(&a->use);
    } else if (n != 5 || (p[4] >= AJ_PROGRAMS && p[4] != AJ_IN_USE)) {
        return -1;
    } else if (p[4] != AJ_IN_USE) {
        has = px_unpack(a->extras[p[4]], &s);
    }
    out[i++] = p[4];
    out[i++] = (uint8_t)has;
    out[i++] = has ? s.on : 0;
    for (f = 0; f < PX_NFIELD; f++) {
        const int v = has ? px_get(&s, f) : 0;
        out[i++] = (uint8_t)(v >> 7);
        out[i++] = (uint8_t)(v & 0x7F);
    }
    out[i++] = 0xF7;
    return i;
}

static int write_sysex(aj_app_t *a, const uint8_t *p, uint32_t n, uint8_t *out)   /* 0B */
{
    px_set_t s;
    int i = own_head(out, 0x0B), how = WRITE_IN_USE;
    if (n < 5 || p[4] >= AJ_PROGRAMS)
        return -1;
    if (n == 6 && p[5] == 0)
        how = WRITE_NONE;
    else if (n == 5 + EXTRAS_BYTES && extras_in(p + 5, &s))
        how = WRITE_THESE;
    else if (n != 5)
        return -1;
    out[i++] = p[4];
    out[i++] = write_program(a, p[4], how, &s) != 0;
    out[i++] = 0xF7;
    return i;
}

int aj_app_sysex(aj_app_t *a, const uint8_t *p, uint32_t n, uint8_t *out)
{
    uint32_t i;
    if (n >= 4 && p[0] == 0x7D && p[1] == 0x44 && p[2] == 0x43) {   /* our own */
        if (p[3] == 0x06 && n == 4) {
            a->told_volume = 0xFF;                 /* (and the volume and the keys' octave, after it) */
            a->told_keys = -1;
            return apr_out(a, out, &a->edit);
        }
        if (p[3] == 0x07 && n == 5 && p[4] < AJ_PROGRAMS) {
            return own_reply(out, write_program(a, p[4], WRITE_SOUND, 0) == 0 ? 0 : 1);
        }
        if (p[3] == 0x0A || p[3] == 0x0B)
            return p[3] == 0x0A ? extras_sysex(a, p, n, out) : write_sysex(a, p, n, out);
        if (p[3] == 0x09 && n == 4) {
            uint32_t peak = a->load_peak;
            a->load_peak = 0;
            peak = peak > 0x3FFFu ? 0x3FFFu : peak;
            own_head(out, 0x09);
            out[5] = (uint8_t)(peak & 0x7F);
            out[6] = (uint8_t)(peak >> 7);
            out[7] = (uint8_t)(a->load_avg > 127u ? 127u : a->load_avg);
            out[8] = (uint8_t)(a->xruns & 0x7F);
            out[9] = (uint8_t)(a->xruns >> 7 & 0x7F);
            out[10] = 0xF7;
            return 11;
        }
        if (p[3] == 0x08 && n == 6 && p[4] <= 4 && (p[5] <= 2 * TRANSPOSE_MAX || p[5] == 0x7F)) {   /* the keys' */
            if (p[4] - 2 != a->set.octave)
                set_octave(a, p[4] - 2);
            set_transpose(a, p[5] == 0x7F ? TRANSPOSE_WAIT : p[5] - TRANSPOSE_MAX);
            a->told_keys = -1;                     /* (told back: what the FM-1 took) */
            return 0;
        }
        return -1;
    }
    if (n < 6 || p[0] != 0x41 || (p[1] != 0x35 && p[1] != 0x36) || p[3] != 0x23 || p[4] != 0x20 || p[5] != 0x01)
        return -1;
    if (p[2] > 15 || (a->set.midi_ch && p[2] != a->set.midi_ch - 1))   /* omni (0) takes any channel */
        return -1;
    if (p[1] == 0x35) {                            /* APR */
        if (n != AJ_SYSEX_APR - 2u)
            return -1;
        apr_in(a, p + 6);
        return 0;
    }
    if ((n - 6) % 2)                               /* IPR: parameter, value pairs */
        return -1;
    for (i = 6; i < n; i += 2) {
        int param;
        if (p[i] >= AJ_NPARAM)
            return -1;
        param = AJ_APR_PARAM[p[i]];
        aj_app_set_param(a, param, aj_from_apr(param, p[i + 1] & 0x7F));
        a->told[param] = (uint8_t)aj_app_value(a, param);   /* (clamped here: told back its value) */
    }
    return 0;
}

int aj_app_tx(aj_app_t *a, uint8_t *out)
{
    const aj_program_t *s = aj_app_shown(a);
    int ch = channel(a), prog = a->bank_sel * AJ_PROGRAMS + a->prog, i, n = 0, first = -1;
    if (prog != a->told_prog) {                    /* another program: its bank select, then its program change */
        if (!a->told_bank_sent) {
            a->told_bank_sent = 1;
            out[0] = (uint8_t)(0xB0 | ch);
            out[1] = 0;
            out[2] = (uint8_t)a->bank_sel;
            return 3;
        }
        told_all(a);
        out[0] = (uint8_t)(0xC0 | ch);
        out[1] = (uint8_t)a->prog;
        return 2;
    }
    for (i = 0; i < AJ_NPARAM; i++)
        if (a->told[i] != s->p[i]) {
            if (first < 0)
                first = i;
            n++;
        }
    if (a->told_volume != a->volume) {
        a->told_volume = a->volume;
        out[0] = (uint8_t)(0xB0 | ch);
        out[1] = 7;
        out[2] = a->volume;
        return 3;
    }
    if (a->told_keys != keys_state(a)) {
        a->told_keys = keys_state(a);
        own_head(out, 0x08);
        out[5] = (uint8_t)(a->told_keys & 0x7F);
        out[6] = (uint8_t)(a->told_keys >> 8);
        out[7] = 0xF7;
        return 8;
    }
    if (n >= TX_DUMP_AT || memcmp(a->told_name, s->name, AJ_NAME_LEN) != 0) {
        memcpy(a->told, s->p, AJ_NPARAM);
        memcpy(a->told_name, s->name, sizeof a->told_name);
        return apr_out(a, out, s);
    }
    if (!n)
        return 0;
    a->told[first] = s->p[first];
    out[0] = 0xF0;
    out[1] = 0x41;
    out[2] = 0x36;
    out[3] = (uint8_t)ch;
    out[4] = 0x23;
    out[5] = 0x20;
    out[6] = 0x01;
    for (i = 0; AJ_APR_PARAM[i] != first; i++)
        ;
    out[7] = (uint8_t)i;
    out[8] = (uint8_t)aj_apr_value(first, s->p[first]);
    out[9] = 0xF7;
    return AJ_SYSEX_IPR;
}

/* ------------------------------------------------------------------ time, lights, start --- */
void aj_app_time(aj_app_t *a, uint32_t ms)
{
    a->now = ms;
    if (a->transport_n != a->transport_seen) {     /* the sequencer started or stopped from outside */
        a->transport_seen = a->transport_n;
        if (a->seq_on != a->transport_on) {
            a->seq_on = a->transport_on;
            a->dirty = 1;
        }
    }
    if (a->msg_until && ms >= a->msg_until) {
        a->msg_until = 0;
        a->dirty = 1;
    }
    if (a->prog_shown_until && ms >= a->prog_shown_until) {
        a->prog_shown_until = 0;
        a->dirty = 1;
    }
    if (a->write_armed && ms - a->write_armed >= WRITE_WINDOW_MS)
        a->write_armed = 0;
    if (a->edit_down && !a->edit_held && ms - a->edit_down >= EDIT_COMPARE_MS) {
        a->edit_held = 1;
        compare_toggle(a);
        a->dirty = 1;
    }
}

int aj_app_lit_buttons(const aj_app_t *a)
{
    int b = 0;
    if (a->page == PAGE_MAIN)
        b |= 1 << BTN_HOME;
    if (a->page == PAGE_GRID || (a->comparing && (a->now / 250u) & 1u))
        b |= 1 << BTN_EDIT;
    if (a->page == PAGE_ENV)
        b |= 1 << BTN_ENV;
    if (a->page == PAGE_GLOBAL)
        b |= 1 << BTN_GLO;
    if (a->arp_on)
        b |= 1 << BTN_ARP;
    if (in_list(LFO_PARAMS, 4, a->param) >= 0)
        b |= 1 << BTN_LFO;
    if (in_list(FX_PARAMS, 2, a->param) >= 0)
        b |= 1 << BTN_FX;
    if (a->bank_sel)
        b |= 1 << BTN_SEL;
    if (a->edited && (!a->write_armed || (a->now / 150u) & 1u))
        b |= 1 << BTN_SAVE;
    if (a->chord_on)
        b |= 1 << BTN_REC;
    if (a->page == PAGE_SEQ)
        b |= 1 << BTN_SEQ;
    if (a->seq_on)
        b |= 1 << BTN_PLAY;
    if (a->set.octave < 0)
        b |= 1 << BTN_OCTDN;
    if (a->set.octave > 0)
        b |= 1 << BTN_OCTUP;
    return b;
}

void aj_app_init(aj_app_t *a, aj_synth_t *synth, const aj_store_t *store, uint32_t build)
{
    int loaded;
    memset(a, 0, sizeof *a);
    a->synth = synth;
    if (store)
        a->store = *store;
    loaded = settings_load(a);
    arp_init(&a->arp, synth_emit, synth);
    chord_init(&a->chord, chord_out, a);
    a->chord.cfg = a->set.chord;
    a->arp.cfg = a->set.arp;
    seq_init(&a->seq, seq_emit, seq_tick, a);
    a->seq.cfg = a->set.seq;
    a->mono_audio = a->set.mono;
    a->bank_loaded = -1;                           /* (aj_app_load_program loads it) */
    if (a->set.build != build) {                   /* a new firmware: A11, and the build kept for the next start */
        a->set.build = build;
        a->set.bank = a->set.prog = 0;
        if (loaded)
            settings_save(a);
    }
    engine_globals(a);                             /* (the audio thread is not running yet) */
    {
        const px_set_t own = extras_now(a);        /* (the program's own come with it, below) */
        px_use_init(&a->use, &own);
    }
    a->param = HOME_PARAM;
    aj_app_load_program(a, a->set.bank, a->set.prog);
    told_all(a);
    a->knob = -1;
    a->volume = a->told_volume = 127;              /* (until MASTER is read) */
    a->told_keys = -1;                             /* (the keys' octave told at the start) */
    a->prog_shown_until = 0;
    a->dirty = 1;
}

#define KNOB_JITTER 48                             /* of 4096: MASTER's reading wanders less, a turn moves more */

void aj_app_master(aj_app_t *a, uint32_t pos)
{
    int32_t p = pos > 4096u ? 4096 : (int32_t)pos;
    if (a->knob >= 0 && p - a->knob <= KNOB_JITTER && a->knob - p <= KNOB_JITTER)
        return;
    a->knob = p;
    a->volume = (uint8_t)((p * 127 + 2048) / 4096);
}

void aj_app_load(aj_app_t *a, uint32_t permille)
{
    if (permille > a->load_peak)
        a->load_peak = permille;
}

uint32_t aj_app_gain_q12(const aj_app_t *a)
{
    uint32_t v = ((uint32_t)a->volume * 4096u + 63u) / 127u;
    return v * v >> 12;
}
