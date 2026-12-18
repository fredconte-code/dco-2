/* Copyright (c) 2026 Conte Audio Lab */
/* The tone as the player edits it: the JU-2's 36 parameters in the order of its PARAMETER dial (owner's manual,
 * parameter table) and a name of ten characters, packed into and out of the OS's tone record (tools/tone.py, the
 * MKS-50 owner's manual's TONE data format). Portable, no platform calls. */
#pragma once
#include <stdint.h>

#include "aj_engine.h"

/* the parameters by their number on the dial, less one */
enum {
    P_DCO_RANGE, P_DCO_LFO, P_DCO_ENV, P_DCO_ENV_MODE, P_DCO_AFTER, P_BEND_RANGE,
    P_PULSE, P_SAW, P_SUB, P_SUB_LEVEL, P_NOISE, P_PW_DEPTH, P_PWM_RATE,
    P_HPF, P_CUTOFF, P_RESO, P_VCF_ENV, P_VCF_ENV_MODE, P_VCF_LFO, P_VCF_KEY, P_VCF_AFTER,
    P_VCA_LEVEL, P_VCA_ENV_MODE, P_VCA_AFTER, P_CHORUS, P_CHORUS_RATE, P_LFO_RATE, P_LFO_DELAY,
    P_T1, P_L1, P_T2, P_L2, P_T3, P_L3, P_T4, P_ENV_KEY,
    AJ_NPARAM
};

#define AJ_NAME_LEN 10
typedef struct {
    uint8_t p[AJ_NPARAM];      /* as the dial shows them: 0-127, 0-15 for the four-bit ones, 0-12 BENDER RANGE */
    char name[AJ_NAME_LEN + 1];   /* the tone's charset (AJ_CHARS), space padded */
} aj_program_t;

typedef struct {
    const char *name, *group;
    uint8_t max;
} aj_param_info_t;
extern const aj_param_info_t AJ_PARAM[AJ_NPARAM];

/* the tone's 64 characters, in the record's order */
extern const char AJ_CHARS[65];   /* (and a terminating zero) */

/* the record (AJ_TONE_BYTES; a bulk dump's 32nd byte is zero) */
void aj_program_encode(const aj_program_t *p, uint8_t rec[AJ_TONE_BYTES]);
void aj_program_decode(aj_program_t *p, const uint8_t rec[AJ_TONE_BYTES]);
int aj_program_valid(const aj_program_t *p);     /* every value in range, the name in the charset */
void aj_program_init(aj_program_t *p);           /* a plain tone: a sawtooth through an open filter */
void aj_param_text(int param, int value, char *out);   /* the value as the screens show it (at most 9 characters) */

/* the APR's order (MKS-50: ALL PARAMETERS) to the dial's, and the APR's value of a parameter and back: the switches
 * as they are, the four-bit ones as 0-127 (the nibble times 8) */
extern const uint8_t AJ_APR_PARAM[AJ_NPARAM];
int aj_apr_value(int param, int value);
int aj_from_apr(int param, int apr);
