/* Copyright (c) 2026 Conte Audio Lab */
/* The tone's parameters and its record (aj_params.h): a port of tools/tone.py's encode and decode. */
#include "aj_params.h"

#include "aj_libc.h"

const aj_param_info_t AJ_PARAM[AJ_NPARAM] = {
    {"RANGE", "DCO", 3},          {"LFO DEPTH", "DCO", 127},   {"ENV DEPTH", "DCO", 127},
    {"ENV MODE", "DCO", 3},       {"AFTERTOUCH", "DCO", 15},   {"BEND RANGE", "DCO", 12},
    {"PULSE", "WAVE", 3},         {"SAWTOOTH", "WAVE", 5},     {"SUB", "WAVE", 5},
    {"SUB LEVEL", "WAVE", 3},     {"NOISE LEVEL", "WAVE", 3},  {"PW/PWM DEPTH", "WAVE", 127},
    {"PWM RATE", "WAVE", 127},    {"HPF", "HPF", 3},           {"CUTOFF", "VCF", 127},
    {"RESONANCE", "VCF", 127},    {"ENV DEPTH", "VCF", 127},   {"ENV MODE", "VCF", 3},
    {"LFO DEPTH", "VCF", 127},    {"KEY FOLLOW", "VCF", 15},   {"AFTERTOUCH", "VCF", 15},
    {"LEVEL", "VCA", 127},        {"ENV MODE", "VCA", 3},      {"AFTERTOUCH", "VCA", 15},
    {"CHORUS", "CHORUS", 1},      {"CHORUS RATE", "CHORUS", 127}, {"LFO RATE", "LFO", 127},
    {"LFO DELAY", "LFO", 127},    {"T1", "ENV", 127},          {"L1", "ENV", 127},
    {"T2", "ENV", 127},           {"L2", "ENV", 127},          {"T3", "ENV", 127},
    {"L3", "ENV", 127},           {"T4", "ENV", 127},          {"KEY FOLLOW", "ENV", 15},
};

const char AJ_CHARS[65] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -";

/* bytes 0-2: two four-bit parameters each, high nibble first */
static const uint8_t NIBBLE[3][2] = {{P_DCO_AFTER, P_VCF_KEY}, {P_VCF_AFTER, P_VCA_AFTER}, {P_ENV_KEY, P_BEND_RANGE}};
/* bytes 3-20: one seven-bit parameter each */
static const uint8_t SEVEN[18] = {P_DCO_LFO, P_DCO_ENV, P_PW_DEPTH, P_PWM_RATE, P_CUTOFF, P_RESO, P_VCF_ENV,
                                  P_VCF_LFO, P_VCA_LEVEL, P_LFO_RATE, P_LFO_DELAY, P_T1, P_L1, P_T2, P_L2, P_T3,
                                  P_L3, P_T4};
/* the switch bits b00-b22, in bit 7 of bytes 4-26, most significant first: the parameter and its width */
static const uint8_t SWITCH[11][2] = {{P_CHORUS, 1},   {P_DCO_ENV_MODE, 2}, {P_VCF_ENV_MODE, 2}, {P_VCA_ENV_MODE, 2},
                                      {P_SUB, 3},      {P_SAW, 3},          {P_PULSE, 2},        {P_HPF, 2},
                                      {P_DCO_RANGE, 2}, {P_SUB_LEVEL, 2},   {P_NOISE, 2}};

const uint8_t AJ_APR_PARAM[AJ_NPARAM] = {
    P_DCO_ENV_MODE, P_VCF_ENV_MODE, P_VCA_ENV_MODE, P_PULSE, P_SAW, P_SUB, P_DCO_RANGE, P_SUB_LEVEL, P_NOISE, P_HPF,
    P_CHORUS, P_DCO_LFO, P_DCO_ENV, P_DCO_AFTER, P_PW_DEPTH, P_PWM_RATE, P_CUTOFF, P_RESO, P_VCF_LFO, P_VCF_ENV,
    P_VCF_KEY, P_VCF_AFTER, P_VCA_LEVEL, P_VCA_AFTER, P_LFO_RATE, P_LFO_DELAY, P_T1, P_L1, P_T2, P_L2, P_T3, P_L3,
    P_T4, P_ENV_KEY, P_CHORUS_RATE, P_BEND_RANGE,
};

/* the APR/IPR scaling set: the five aftertouch/key-follow depths travel in the top bits of a 0-127
   field. BEND RANGE is nibble-packed in the tone record (NIBBLE above) but travels raw in the APR,
   0-12 semitones, per Roland's MIDI implementation -- it is not in this set. */
static int apr_scaled(int param)
{
    return param == P_DCO_AFTER || param == P_VCF_KEY || param == P_VCF_AFTER || param == P_VCA_AFTER
           || param == P_ENV_KEY;
}

int aj_apr_value(int param, int value) { return apr_scaled(param) ? value << 3 : value; }

int aj_from_apr(int param, int apr)
{
    /* a BEND RANGE past 12 is from DCO-2 1.0.0 to 1.1.1, which sent it shifted too (2 as 16): their files keep it */
    int shifted = apr_scaled(param) || (param == P_BEND_RANGE && apr > AJ_PARAM[P_BEND_RANGE].max);
    int v = shifted ? apr >> 3 : apr;
    return v > AJ_PARAM[param].max ? AJ_PARAM[param].max : v;
}

static int char_index(char c)
{
    int i;
    for (i = 0; i < 64; i++)
        if (AJ_CHARS[i] == c)
            return i;
    return -1;
}

void aj_program_encode(const aj_program_t *p, uint8_t rec[AJ_TONE_BYTES])
{
    int i, k, bit = 0, rate = p->p[P_CHORUS_RATE];
    memset(rec, 0, AJ_TONE_BYTES);
    for (i = 0; i < 3; i++)
        rec[i] = (uint8_t)((p->p[NIBBLE[i][0]] & 0x0F) << 4 | (p->p[NIBBLE[i][1]] & 0x0F));
    for (i = 0; i < 18; i++)
        rec[3 + i] = (uint8_t)(p->p[SEVEN[i]] & 0x7F);
    for (i = 0; i < 11; i++) {
        int width = SWITCH[i][1], v = p->p[SWITCH[i][0]];
        for (k = width - 1; k >= 0; k--, bit++)
            rec[4 + bit] |= (uint8_t)((v >> k & 1) << 7);
    }
    for (i = 0; i < AJ_NAME_LEN; i++) {
        int c = char_index(p->name[i]);
        rec[21 + i] |= (uint8_t)(c < 0 ? 62 : c);    /* (a character outside the set: a space) */
    }
    for (k = 0; k < 4; k++)
        rec[27 + k] |= (uint8_t)((rate >> (2 * k) & 1) << 6 | (rate >> (2 * k + 1) & 1) << 7);
}

void aj_program_decode(aj_program_t *p, const uint8_t rec[AJ_TONE_BYTES])
{
    int i, k, bit = 0, rate = 0;
    for (i = 0; i < 3; i++) {
        p->p[NIBBLE[i][0]] = (uint8_t)(rec[i] >> 4);
        p->p[NIBBLE[i][1]] = (uint8_t)(rec[i] & 0x0F);
    }
    for (i = 0; i < 18; i++)
        p->p[SEVEN[i]] = (uint8_t)(rec[3 + i] & 0x7F);
    for (i = 0; i < 11; i++) {
        int v = 0;
        for (k = 0; k < SWITCH[i][1]; k++, bit++)
            v = v << 1 | rec[4 + bit] >> 7;
        p->p[SWITCH[i][0]] = (uint8_t)v;
    }
    for (k = 0; k < 4; k++)
        rate |= (rec[27 + k] >> 6 & 1) << (2 * k) | (rec[27 + k] >> 7 & 1) << (2 * k + 1);
    p->p[P_CHORUS_RATE] = (uint8_t)(rate & 0x7F);
    for (i = 0; i < AJ_NPARAM; i++)          /* a record may hold more than the dial shows (SAWTOOTH 6, 7) */
        if (p->p[i] > AJ_PARAM[i].max)
            p->p[i] = AJ_PARAM[i].max;
    for (i = 0; i < AJ_NAME_LEN; i++)
        p->name[i] = AJ_CHARS[rec[21 + i] & 0x3F];
    p->name[AJ_NAME_LEN] = 0;
}

int aj_program_valid(const aj_program_t *p)
{
    int i;
    for (i = 0; i < AJ_NPARAM; i++)
        if (p->p[i] > AJ_PARAM[i].max)
            return 0;
    for (i = 0; i < AJ_NAME_LEN; i++)
        if (char_index(p->name[i]) < 0)
            return 0;
    return p->name[AJ_NAME_LEN] == 0;
}

void aj_program_init(aj_program_t *p)
{
    static const uint8_t INIT[AJ_NPARAM] = {
        1, 0, 0, 0, 0, 2,           /* 8', no modulation, bender 2 */
        0, 1, 0, 0, 0, 0, 0,        /* the sawtooth alone */
        1, 127, 0, 0, 0, 0, 0, 0,   /* HPF flat, the filter open */
        110, 0, 0, 0, 64, 64, 0,    /* VCA level, ENV mode; chorus off */
        0, 127, 40, 100, 40, 90, 30, 0,
    };
    memcpy(p->p, INIT, sizeof p->p);
    aj_strcpy(p->name, "INIT TONE ", sizeof p->name);
}

static void number(int v, char *o)
{
    char t[4];
    int n = 0;
    do
        t[n++] = (char)('0' + v % 10);
    while ((v /= 10) && n < 3);
    while (n)
        *o++ = t[--n];
    *o = 0;
}

void aj_param_text(int param, int value, char *out)
{
    static const char *const RANGE[4] = {"4'", "8'", "16'", "32'"};
    static const char *const DCO_MODE[4] = {"ENV", "ENV INV", "ENV DYN", "INV DYN"};
    static const char *const VCF_MODE[4] = {"ENV", "ENV INV", "ENV DYN", "DYNAMICS"};
    static const char *const VCA_MODE[4] = {"ENV", "GATE", "ENV DYN", "GATE DYN"};
    const char *s = 0;
    switch (param) {
    case P_DCO_RANGE: s = RANGE[value & 3]; break;
    case P_DCO_ENV_MODE: s = DCO_MODE[value & 3]; break;
    case P_VCF_ENV_MODE: s = VCF_MODE[value & 3]; break;
    case P_VCA_ENV_MODE: s = VCA_MODE[value & 3]; break;
    case P_CHORUS: s = value ? "ON" : "OFF"; break;
    case P_PWM_RATE: s = value ? 0 : "MANUAL"; break;
    default: break;
    }
    if (s)
        aj_strcpy(out, s, 10);
    else
        number(value, out);
}
