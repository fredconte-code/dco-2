/* Copyright (c) 2026 Conte Audio Lab */
/* The instrument around the engine: four banks of 64 programs (the one playing in RAM), the edit buffer with WRITE
 * and COMPARE, the panel's controls, global settings, and a command queue from the UI thread to the audio thread.
 * Portable: the FM-1 app (app.c) and the host simulator (host/sim.c) give it the controls, the clock and a store. */
#pragma once
#include <stdint.h>

#include "aj_engine.h"
#include "aj_params.h"
#include "arp.h"
#include "chord.h"
#include "extras.h"
#include "seq.h"

/* the FM-1's controls (fm1-base plat.h order) */
enum { BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO, BTN_EDIT, BTN_GLO, BTN_HOME, BTN_SAVE, BTN_ARP, BTN_SEQ, BTN_PLAY, BTN_REC,
       BTN_OCTDN, BTN_OCTUP, NBTN };
enum { ENC_SELECT, ENC_ALGO, ENC_PRESET, ENC_K1, ENC_K2, ENC_K3, ENC_K4, NENC };
#define NKEY 27                /* F3 .. G5 */
#define KEY_BASE_NOTE 53

enum { PAGE_MAIN, PAGE_GRID, PAGE_ENV, PAGE_GLOBAL, PAGE_ARP, PAGE_SEQ, PAGE_CHORD, NPAGE };
enum { GLOBAL_TUNE, GLOBAL_MIDI_CH, GLOBAL_VELOCITY, GLOBAL_PORTA, GLOBAL_PORTA_TIME, GLOBAL_HOLD, GLOBAL_STEREO,
       GLOBAL_RESTORE, GLOBAL_LINK, GLOBAL_EXTRAS, NGLOBAL };   /* (each added after the others: the numbers before kept) */
/* Ableton Link as app.c finds it (aj_app_t link_state): off; on with no Wi-Fi network kept (one is given over USB or
 * the page); looking for the networks kept; joining one (or asking for its address); the last join failed (link_why
 * says why); joined and alone in its session; following a session with peers (the arpeggiator and the sequencer on
 * its clock) */
enum { AJ_LINK_OFF, AJ_LINK_NO_NET, AJ_LINK_SEARCHING, AJ_LINK_CONNECTING, AJ_LINK_FAILED, AJ_LINK_ALONE,
       AJ_LINK_FOLLOW };
enum { ARPF_MODE, ARPF_RANGE, ARPF_TEMPO, ARPF_DIV, ARPF_GATE, ARPF_LATCH, NARPF };   /* the ARP page's rows */
/* the SEQ page: a row a track, then the clock row; a track's fields (K1..K4), the clock row's (K1..K3) */
enum { SEQF_STEPS, SEQF_PULSES, SEQF_ROTATE, SEQF_NOTE, NSEQF };
enum { SEQC_TEMPO, SEQC_DIV, SEQC_GATE };
#define SEQ_ROWS (SEQ_TRACKS + 1)
enum { CHORDF_KEY, CHORDF_SCALE, CHORDF_TYPE, CHORDF_VOICING, NCHORDF };   /* the CHORD page's rows (K1..K4) */

#define AJ_BANKS 8             /* A .. H */
#define AJ_PROGRAMS 64         /* 11 .. 88 */
/* the store's objects: a bank each (64 records of 32 bytes) and the settings; E .. H came after the settings, so
 * the numbers before them are kept */
enum { STORE_BANK_A, STORE_BANK_B, STORE_BANK_C, STORE_BANK_D, STORE_SETTINGS, STORE_BANK_E, STORE_BANK_F,
       STORE_BANK_G, STORE_BANK_H, NSTORE };

typedef struct {
    int (*load)(int obj, void *dst, uint32_t max);         /* bytes loaded, < 0 none */
    int (*save)(int obj, const void *src, uint32_t len);   /* 0 ok */
} aj_store_t;

typedef struct {
    uint32_t magic;
    uint8_t tune;              /* the OS's MASTER TUNE ($6E): 128 is A4 = 442.0 Hz on the JU-2's display */
    uint8_t midi_ch;           /* 0 omni, 1..16 */
    int8_t velocity;           /* the keys' velocity curve, -5..+5 */
    uint8_t bank, prog;        /* the last program played */
    int8_t octave;
    uint8_t porta, porta_time; /* PORTAMENTO on, its time (0-127) */
    uint8_t mono;              /* 1: GLOBAL's STEREO off (the chorus's two sides mixed) */
    uint8_t link;              /* 1: GLOBAL's LINK on (Wi-Fi and Ableton Link) */
    uint8_t ignore;            /* 1: GLOBAL's PRESET EXTRAS off; zero in settings saved before it, what was never used */
    uint8_t rsv;
    arp_cfg_t arp;             /* the arpeggiator's settings (it starts off); its bpm is the instrument's tempo */
    seq_cfg_t seq;             /* the sequencer's pattern (it starts stopped) */
    chord_cfg_t chord;         /* chord mode's key, scale, chord and voicing (it starts off) */
    uint32_t build;            /* the firmware build that saved them: a new one (an install) starts on A11 */
} aj_settings_t;

enum { CMD_NOTE_ON, CMD_NOTE_OFF, CMD_PARAM, CMD_LOAD, CMD_MIDI, CMD_TUNE, CMD_ALL_OFF, CMD_PANIC, CMD_HOLD,
       CMD_PORTA, CMD_PORTA_TIME, CMD_ARP_ON, CMD_ARP_CFG, CMD_SEQ_ON, CMD_SEQ_CFG, CMD_SEQ_OCTAVE, CMD_MONO,
       CMD_CHORD_ON, CMD_CHORD_CFG };
typedef struct {
    uint8_t type, a, b, c;
} aj_cmd_t;
#define AJ_CMDQ 512u

typedef struct {
    aj_synth_t *synth;
    aj_store_t store;
    aj_program_t bank[AJ_PROGRAMS];   /* the bank playing (bank_loaded); the others are in the store */
    uint8_t extras[AJ_PROGRAMS][PX_BYTES];   /* and its programs' arpeggiator, sequencer and chords (ui/extras.h) */
    int bank_loaded;           /* -1 none yet */
    px_use_t use;              /* whose set.arp, .seq and .chord are: a preset's, or the player's own (what SAVE on
                                * GLOBAL stores) */
    aj_program_t edit;         /* what plays: the program as loaded, then edited */
    aj_program_t stored;       /* the slot's program, for COMPARE */
    aj_settings_t set;
    int bank_sel, prog;        /* 0..7 (A..H), 0..63 */
    int param;                 /* the selected parameter (P_*) */
    int page, global_sel, arp_sel, seq_sel, chord_sel;
    int arp_on, seq_on, chord_on;   /* the UI's view; the arpeggiator, sequencer and chords are the audio thread's */
    int edited, comparing, hold;
    uint32_t write_armed;      /* SAVE pressed once: the time; 0 none */
    int restore_bank;          /* GLOBAL's RESTORE BANK: the bank SAVE twice restores */
    uint32_t sel_down;         /* when SEL went down (ms | 1); 0 up */
    int sel_turned;            /* PRESET turned while SEL was held: its release does nothing more */
    int midi_bank;             /* the last MIDI bank select (CC 0), 0..3: a program change's bank counts from it */
    uint32_t rec_down, edit_down;   /* when REC and EDIT went down (ms | 1); 0 up */
    int rec_keyed;             /* a key pressed while REC was held set the chords' key: its release does nothing more */
    int edit_held;             /* EDIT held long enough: COMPARE toggled, its release does nothing more */
    uint32_t now;              /* ms */
    char msg[2][24];
    uint32_t msg_until;
    uint32_t prog_shown_until; /* the program's name over the parameter's, for a moment after a change */
    uint32_t keys;             /* held */
    int transpose;             /* the keys' KEY TRANSPOSE, semitones (-12..+12; not saved, as the JU-2's) */
    int ktr_wait;              /* KEY TRANSPOSE asked for: the next key sets it, and does not sound */
    int told_keys;             /* the octave and transposition the computer was last told (own frame 08); -1 tell */
    int8_t key_note[NKEY];
    int dirty;                 /* the screen needs a redraw */
    uint8_t told[AJ_NPARAM];   /* the values the computer was last told or told us (aj_app_tx) */
    char told_name[AJ_NAME_LEN + 1];
    int told_prog;             /* and the program: bank x 64 + program */
    int told_bank_sent;        /* a program to tell: its bank select sent, its program change next */
    /* the volume: MASTER's pot or MIDI's CC 7, the last that moved (CC 7 from the audio thread); told as CC 7 */
    int32_t knob;              /* MASTER where it last moved (0..4096), -1 not read yet */
    volatile uint8_t volume, told_volume;   /* 0..127; told_volume 0xFF: tell it */
    /* the render's load, for the computer (own frame 09): the longest block since it last asked (per mille of the
     * block's time, aj_app_load from the render), the platform's smoothed load (%) and its xruns (app.c's main loop) */
    volatile uint32_t load_peak;
    uint32_t load_avg, xruns;
    /* Ableton Link, from app.c's main loop (AJ_LINK_*), its peers and the session's tempo (BPM x 10) */
    int link_state, link_peers, link_bpm10;
    char link_why[24];         /* AJ_LINK_FAILED: the Wi-Fi's reason ("wrong password?") */
    /* the sequencer started or stopped by an external transport (MIDI start / stop, Link's): the audio thread counts
     * each and says which, the main loop's view (seq_on) follows it */
    volatile int transport_on;
    volatile uint32_t transport_n;
    uint32_t transport_seen;
    /* the audio thread's */
    aj_program_t playing;      /* what the engine has (CMD_PARAM, CMD_LOAD) */
    int tone_changed, tone_load;   /* encode it after the queue: as an edit (no restart), or as a load */
    int mono_audio;            /* set.mono, the audio thread's copy (CMD_MONO) */
    arp_t arp;
    seq_t seq;
    chord_t chord;
    aj_cmd_t q[AJ_CMDQ];
    volatile uint32_t q_head, q_tail;
} aj_app_t;

/* build: the firmware's build (fm1-base's FM1B_BUILD): the first start of a new one, after an install, plays A11 */
void aj_app_init(aj_app_t *a, aj_synth_t *synth, const aj_store_t *store, uint32_t build);
void aj_app_time(aj_app_t *a, uint32_t ms);
void aj_app_enc(aj_app_t *a, int enc, int delta);
void aj_app_button(aj_app_t *a, int btn, int down);
void aj_app_key(aj_app_t *a, int key, int down, int velocity);
void aj_app_midi(aj_app_t *a, uint8_t status, uint8_t d1, uint8_t d2);   /* MIDI in (the thread that owns the UI) */
/* the MASTER pot's position (0..4096, main loop): a turn past its jitter sets the volume, as a CC 7 does (the last of
 * the two wins); the render's gain from it, MASTER's square law (aj_app_gain_q12: 0..4096) */
void aj_app_master(aj_app_t *a, uint32_t pos);
/* a render that took permille of its block's time (the render's thread): the longest is kept for own frame 09 */
void aj_app_load(aj_app_t *a, uint32_t permille);
uint32_t aj_app_gain_q12(const aj_app_t *a);
/* MIDI in on the audio thread, the channel already checked: notes (to the arpeggiator when it is on), the other
 * performance messages (CC 7: the volume, aj_app_master), and MIDI clock for the arpeggiator and the sequencer; start
 * and continue play the sequencer from its first step, stop stops it (an external transport, as PLAY) */
void aj_app_midi_audio(aj_app_t *a, uint8_t status, uint8_t d1, uint8_t d2);
/* the audio thread: the arpeggiator's and the sequencer's clocks counted from here (a bar line of an external clock,
 * Link's when it takes over), without starting or stopping anything */
void aj_app_clock_align(aj_app_t *a);

/* SysEx. The MKS-50's (the JU-2's, MIDI implementation): ALL PARAMETERS (APR: F0 41 35 0n 23 20 01, the 36 values in
 * the APR's order, the ten characters of the name, F7) into the edit buffer; INDIVIDUAL PARAMETER (IPR: F0 41 36 0n 23
 * 20 01, then pairs of the APR's parameter number and its value, F7). Our own (7D 44 43, after the ROM loader's
 * commands): 06 the edit buffer asked for (answered with its APR), 07 PP the edit buffer written to program PP (0-63)
 * of the bank playing (answered 7D 44 43 7E 00 written, or 01 not), 08 OO TT the keys' octave (OO: -2..+2 as 0..4)
 * and KEY TRANSPOSE (TT: -12..+12 semitones as 0..24, or 7F: the next key sets it), 09 the render's load asked for
 * (answered 7D 44 43 09, the longest block since the last ask in per mille of its time and the xruns, 14 bits each
 * low seven first, between them the platform's smoothed load in %; the longest starts again).
 * A preset's extras, as 01 ON VALUE(2) x 28 (ON PX_ARP + PX_CHORD, the values by PX_*'s numbers, high seven first):
 *   0A PP            those of program PP (0-63) of the bank playing, or with 7F the ones in use, asked for: answered
 *                    7D 44 43 0A PP then them, or zeros when it has none
 *   0A 7F 01 ON ..   these in use from now on (answered the same)
 *   0B PP [..]       the edit buffer written to program PP, which then plays: with the extras in use, as SAVE; with 00,
 *                    none; with 01 ON .., these. Answered 7D 44 43 0B PP 00 written, or 01 not
 * 07 writes the tone alone: the extras stay while the sound is the one they came with */
#define AJ_SYSEX_APR 54u       /* F0 41 35 0n 23 20 01, 46 bytes, F7 */
#define AJ_SYSEX_MAX (9u + 2u * PX_NFIELD)   /* the longest, a preset's extras */
#define AJ_IN_USE 0x7F         /* own frame 0A: the extras in use, not a program's */
#define AJ_SYSEX_IPR 10u
/* p: the bytes between F0 and F7. The reply's length written to out (F0 .. F7, at most AJ_SYSEX_MAX bytes), 0 none,
 * -1 a frame that is neither the MKS-50's nor ours, or not on our channel */
int aj_app_sysex(aj_app_t *a, const uint8_t *p, uint32_t n, uint8_t *out);
/* the panel's changes for the computer, from the main loop: the next message due into out (at most AJ_SYSEX_APR
 * bytes), its length, 0 none. An IPR for one value changed; an APR when several changed at once or the name; when
 * another program plays, a bank select (Bn 00 bank) then a program change (Cn program); the volume, as CC 7 (Bn 07 v),
 * when MASTER moves (and once after the edit buffer is asked for); the keys' octave and transposition as our 08 when
 * they change (from the computer too: what the FM-1 took). What the computer sent is not otherwise told back */
int aj_app_tx(aj_app_t *a, uint8_t *out);
void aj_app_audio(aj_app_t *a, float *out, float *right, uint32_t n);  /* the audio thread: the queue, then render
                                                                        * (right 0: mono into out) */
void aj_app_panic(aj_app_t *a);                                          /* every voice silent, at the next block */
void aj_app_say(aj_app_t *a, const char *l1, const char *l2);
void aj_app_select_param(aj_app_t *a, int param);
void aj_app_set_param(aj_app_t *a, int param, int value);
void aj_app_load_program(aj_app_t *a, int bank, int prog);
const aj_program_t *aj_app_shown(const aj_app_t *a);                     /* as it plays (COMPARE: the stored) */
int aj_app_value(const aj_app_t *a, int param);
int aj_app_extras(const aj_app_t *a);                                    /* the program's: 0 none, 1 others than those
                                                                          * in use, 2 those in use */
int aj_app_lit_buttons(const aj_app_t *a);                               /* the buttons to light, bit BTN_* */
int aj_program_number(int index);                                        /* 0..63 -> 11..88 */
