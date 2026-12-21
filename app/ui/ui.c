/* Copyright (c) 2026 Conte Audio Lab */
/* The screens, in the JU-2's panel: black, the sections' names on grey bars, light grey keys, red for what is on
 * (the LEDs, WRITE), white curves, and the amber dot-matrix LCD with the tone and the parameter in it.
 *
 * MAIN    the LCD (the tone; the parameter, its number and value), and a view for its section: the DCO's wave as the
 *         chip model makes it, the HPF and VCF's response, the envelope as the OS runs it, the LFO, or the section's
 *         values as faders (an on/off one, CHORUS, as its key)
 * GRID    the 36 parameters by their number, under the JU-2's sections
 * ENV     the envelope large, its eight settings, the three ENV MODEs
 * GLOBAL  master tune, MIDI channel, velocity curve, portamento and its time, hold, stereo, restore bank,
 *         Ableton Link, the presets' extras
 * ARP     the arpeggiator: mode, range, tempo (or MIDI clock's), division, gate, latch
 * SEQ     the Euclidean sequencer: four tracks as rows of steps with the playhead, and the clock row
 * CHORD   chord mode: key, scale, chord, voicing
 *
 * ui_prepare computes the curves once a frame; ui_draw then draws any band of rows. */
#include "ui.h"

#include "aj_libc.h"
#include "aj_math.h"
#include "gfx.h"
#include "splash.h"

#define C_BG RGB(18, 18, 19)                /* the panel */
#define C_HEAD RGB(10, 10, 11)
#define C_EDGE RGB(54, 54, 56)
#define C_BOX RGB(7, 7, 8)                   /* the views' windows */
#define C_BOX_EDGE RGB(64, 64, 66)
#define C_GRID RGB(36, 36, 38)
#define C_CELL RGB(30, 30, 32)
#define C_CELL_SEL RGB(46, 46, 48)
#define C_BAR_TOP RGB(96, 96, 98)            /* the sections' bars */
#define C_BAR_FOOT RGB(60, 60, 62)
#define C_KEY_TOP RGB(178, 178, 180)         /* the keys */
#define C_KEY_FOOT RGB(122, 122, 124)
#define C_KEY_TEXT RGB(28, 28, 30)
#define C_RED RGB(232, 46, 38)               /* WRITE, the LEDs, the selection */
#define C_RED_DARK RGB(150, 24, 20)
#define C_LED_OFF RGB(70, 18, 16)
#define C_TEXT RGB(232, 232, 234)
#define C_GREY RGB(150, 150, 154)
#define C_DIM RGB(90, 90, 94)
#define C_CURVE RGB(240, 240, 242)
#define C_FILL RGB(38, 38, 40)
#define C_AMBER RGB(244, 184, 84)            /* the LCD's colour, for values on the panel */
#define C_LCD_TOP RGB(238, 184, 92)          /* the LCD: amber backlight, dark dots */
#define C_LCD_FOOT RGB(214, 152, 56)
#define C_LCD_ON RGB(46, 30, 12)
#define C_BEZEL RGB(4, 4, 5)
#define C_BLACK RGB(0, 0, 0)

#define HEAD_H 20
#define VIEW_X 4
#define VIEW_Y 89
#define VIEW_W 232
#define VIEW_H 118
#define PLOT_X 10
#define PLOT_W 220
#define LCD_CHARS 16

/* ------------------------------------------------------------------ frame state --- */
static struct {
    uint8_t eg[PLOT_W];          /* the envelope's shape (0..255) */
    int eg_mark[5];              /* stage boundaries in pixels */
    int8_t resp[PLOT_W];         /* HPF and VCF response, dB (clipped -60..+20) */
    float fc;
    int fc_x;
    int16_t wave[PLOT_W];        /* the DCO's wave, -127..127 */
    int view;
    char title[32], info[32];
} fr;

enum { VIEW_WAVE, VIEW_FILTER, VIEW_EG, VIEW_LFO, VIEW_TEXT };

static void int_text(int v, char *o)
{
    char t[12];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do
        t[n++] = (char)('0' + v % 10);
    while ((v /= 10) && n < 11);
    if (neg)
        *o++ = '-';
    while (n)
        *o++ = t[--n];
    *o = 0;
}

static void cat(char *d, const char *s)
{
    while (*d)
        d++;
    while ((*d++ = *s++) != 0)
        ;
}

static void cat_int(char *d, int v)
{
    char t[12];
    int_text(v, t);
    cat(d, t);
}

static void fixed1(float v, char *o)           /* v >= 0 with one decimal */
{
    int i = (int)(v * 10.0f + 0.5f);
    char t[3] = {'.', 0, 0};
    int_text(i / 10, o);
    t[1] = (char)('0' + i % 10);
    cat(o, t);
}

/* ------------------------------------------------------------------ curves --- */
#define EG_SIM 2400            /* ticks: about ten seconds a phase */
#define EG_STILL 12            /* ticks without a change: the level has settled */

/* the envelope as the OS runs it on one voice (aj_env_step), the key held until it settles, then released; each
 * stage's width grows as the root of its length, the sustain a fixed part. Cached: run again when the tone's
 * envelope changes */
static void eg_curve(const aj_rom_t *rom, const aj_program_t *p)
{
    static uint8_t key[9], sim[2][EG_SIM];
    static int have, len[2], stage_end[3], sustain;
    uint8_t rec[AJ_TONE_BYTES], k[9];
    int i, x, n[5], edge[6];
    float w[5], total = 0.0f, acc = 0.0f;
    memcpy(k, &p->p[P_T1], 8);
    k[8] = (uint8_t)(rom != 0);
    if (!have || memcmp(k, key, sizeof k) != 0) {
        aj_env_t e;
        int t, still = 0;
        memcpy(key, k, sizeof key);
        have = 1;
        aj_program_encode(p, rec);
        memset(&e, 0, sizeof e);
        stage_end[0] = stage_end[1] = 0;
        for (t = 0; t < EG_SIM; t++) {             /* key held */
            uint16_t before = e.level;
            aj_env_step(rom, &e, rec, 1, 64);
            sim[0][t] = (uint8_t)(e.level >> 7);
            if (e.attack_done && !stage_end[0])
                stage_end[0] = t + 1;
            if (e.t2_done && !stage_end[1])
                stage_end[1] = t + 1;
            still = e.t2_done && e.level == before ? still + 1 : 0;
            if (still >= EG_STILL)
                break;
        }
        len[0] = t < EG_SIM ? t + 1 : EG_SIM;
        stage_end[2] = len[0];
        for (i = 0; i < 2; i++)
            if (!stage_end[i])
                stage_end[i] = len[0];
        sustain = sim[0][len[0] - 1];
        for (t = 0; t < EG_SIM; t++) {             /* released */
            aj_env_step(rom, &e, rec, 0, 64);
            sim[1][t] = (uint8_t)(e.level >> 7);
            if (e.level == 0)
                break;
        }
        len[1] = t < EG_SIM ? t + 1 : EG_SIM;
    }
    n[0] = stage_end[0];
    n[1] = stage_end[1] - stage_end[0];
    n[2] = stage_end[2] - stage_end[1];
    n[4] = len[1];
    for (i = 0; i < 5; i++) {
        w[i] = i == 3 ? 0.0f : aj_sqrtf((float)n[i]) + 2.0f;
        total += w[i];
    }
    w[3] = total * 0.22f;
    total += w[3];
    edge[0] = 0;
    for (i = 0; i < 5; i++) {
        acc += w[i];
        edge[i + 1] = (int)(acc / total * PLOT_W + 0.5f);
        fr.eg_mark[i] = edge[i + 1];
    }
    for (x = 0; x < PLOT_W; x++) {
        int s = 0, span, from, count, idx;
        const uint8_t *seq;
        while (s < 4 && x >= edge[s + 1])
            s++;
        if (s == 3) {
            fr.eg[x] = (uint8_t)sustain;
            continue;
        }
        span = edge[s + 1] - edge[s] > 0 ? edge[s + 1] - edge[s] : 1;
        seq = s == 4 ? sim[1] : sim[0];
        from = s == 4 ? 0 : s == 0 ? 0 : stage_end[s - 1];
        count = s == 4 ? len[1] : len[0];
        idx = from + (x - edge[s]) * n[s] / span;
        fr.eg[x] = seq[idx < count ? idx : count - 1];
    }
}

/* |H| of a biquad at f (Hz) */
static float biquad_gain(const float b[3], const float a[3], float f)
{
    float w = 6.2831853f * f / (float)AJ_OUT_RATE, c1 = aj_cosf(w), s1 = aj_sinf(w), c2 = aj_cosf(2.0f * w),
          s2 = aj_sinf(2.0f * w);
    float nr = b[0] + b[1] * c1 + b[2] * c2, ni = -(b[1] * s1 + b[2] * s2);
    float dr = a[0] + a[1] * c1 + a[2] * c2, di = -(a[1] * s1 + a[2] * s2);
    return aj_sqrtf((nr * nr + ni * ni) / (dr * dr + di * di + 1e-20f));
}

/* the HPF, then the VCF at the cutoff and resonance alone (no envelope, LFO or key follow): the OS's CVs (129 x / 4)
 * through the fitted laws (aj_cutoff_hz, aj_feedback), the passband as the engine has it */
static void filter_curve(const aj_program_t *p)
{
    float hb[3], ha[3], k = aj_feedback((float)(129 * p->p[P_RESO] >> 2)), k0 = aj_feedback(0.0f);
    int x;
    aj_hpf_coefs(p->p[P_HPF], (float)AJ_OUT_RATE, hb, ha);
    fr.fc = aj_cutoff_hz((float)(129 * p->p[P_CUTOFF] >> 2));
    fr.fc_x = (int)(aj_logf(fr.fc / 20.0f) / aj_logf(1000.0f) * (PLOT_W - 1));
    for (x = 0; x < PLOT_W; x++) {
        float f = 20.0f * aj_powf(1000.0f, (float)x / (PLOT_W - 1)), w = f / fr.fc;
        /* (1 + k0) / |(1 + jw)^4 + k|: (1 + jw)^2 = (1 - w^2) + 2jw */
        float re2 = 1.0f - w * w, im2 = 2.0f * w;
        float re4 = re2 * re2 - im2 * im2 + k, im4 = 2.0f * re2 * im2;
        float g = (1.0f + k0) * biquad_gain(hb, ha, f < 20000.0f ? f : 20000.0f);
        float db = 10.0f * aj_log10f(g * g / (re4 * re4 + im4 * im4 + 1e-12f) + 1e-12f);
        fr.resp[x] = (int8_t)(db > 20.0f ? 20 : db < -60.0f ? -60 : (int)db);
    }
}

/* the wave as the chip model gives it: two periods of the saw and the pulses (512 counts), or one of the sub two
 * octaves down (1,024) when it sounds; PW at its setting (the PWM's centre when it sweeps), the sub at its level */
static void wave_curve(const aj_program_t *p)
{
    static aj_wave_t w;
    uint8_t c00e = (uint8_t)(p->p[P_SUB] << 5 | p->p[P_SAW] << 2 | p->p[P_PULSE]);
    uint8_t c00f = (uint8_t)(p->p[P_DCO_RANGE] << 4 | p->p[P_SUB_LEVEL] << 2 | p->p[P_NOISE]);
    int depth = (p->p[P_PW_DEPTH] << 1) & 0xFF, pw = p->p[P_PWM_RATE] ? (0x7F * depth) >> 8 : depth, x;
    int span = p->p[P_SUB] >= 4 && p->p[P_SUB_LEVEL] ? 1024 : 512;
    float v[PLOT_W], lo = 1e9f, hi = -1e9f;
    aj_wave_set(&w, c00e, c00f, (uint8_t)pw);
    for (x = 0; x < PLOT_W; x++) {
        v[x] = aj_wave_level(&w, (uint32_t)(x * span / PLOT_W));
        lo = v[x] < lo ? v[x] : lo;
        hi = v[x] > hi ? v[x] : hi;
    }
    if (hi - lo < 1e-6f) {                         /* nothing on: a line at the centre */
        lo -= 1.0f;
        hi += 1.0f;
    }
    for (x = 0; x < PLOT_W; x++)
        fr.wave[x] = (int16_t)((v[x] - lo) / (hi - lo) * 254.0f - 127.0f);
}

static int view_for(int param)
{
    if (param == P_DCO_RANGE || (param >= P_PULSE && param <= P_PWM_RATE))
        return VIEW_WAVE;
    if (param >= P_HPF && param <= P_VCF_AFTER && param != P_VCF_ENV && param != P_VCF_ENV_MODE)
        return VIEW_FILTER;
    if (param >= P_T1 || param == P_DCO_ENV || param == P_DCO_ENV_MODE || param == P_VCF_ENV
        || param == P_VCF_ENV_MODE || param == P_VCA_ENV_MODE)
        return VIEW_EG;
    if (param == P_LFO_RATE || param == P_LFO_DELAY || param == P_DCO_LFO || param == P_VCF_LFO)
        return VIEW_LFO;
    return VIEW_TEXT;
}

void ui_prepare(const aj_app_t *a)
{
    const aj_program_t *p = aj_app_shown(a);
    const aj_rom_t *rom = a->synth->os.rom;
    char t[16];
    eg_curve(rom, p);
    fr.view = view_for(a->param);
    fr.title[0] = fr.info[0] = 0;
    switch (fr.view) {
    case VIEW_WAVE:
        wave_curve(p);
        cat(fr.title, "DCO WAVEFORM");
        aj_param_text(P_DCO_RANGE, p->p[P_DCO_RANGE], t);
        cat(fr.info, t);
        break;
    case VIEW_FILTER:
        filter_curve(p);
        cat(fr.title, "HPF  VCF");
        int_text((int)(fr.fc + 0.5f), fr.info);
        cat(fr.info, " HZ");
        break;
    case VIEW_EG:
        cat(fr.title, "ENVELOPE");
        aj_param_text(P_VCA_ENV_MODE, p->p[P_VCA_ENV_MODE], t);
        cat(fr.info, "VCA ");
        cat(fr.info, t);
        break;
    case VIEW_LFO:
        cat(fr.title, "LFO");
        cat(fr.info, "RATE ");
        cat_int(fr.info, p->p[P_LFO_RATE]);
        cat(fr.info, "  DELAY ");
        cat_int(fr.info, p->p[P_LFO_DELAY]);
        break;
    default:
        cat(fr.title, AJ_PARAM[a->param].group);
        break;
    }
}

/* ------------------------------------------------------------------ pieces --- */
/* the parameter's kind as the LCD shows it, eight characters at most */
static const char *const LCD_NAME[AJ_NPARAM] = {
    "DCO RNG",  "DCO LFO",  "DCO ENV",  "DCO MODE", "DCO AFTR", "BEND RNG", "PULSE",    "SAWTOOTH", "SUB",
    "SUB LEVL", "NOISE",    "PW/PWM",   "PWM RATE", "HPF",      "CUTOFF",   "RESO",     "VCF ENV",  "VCF MODE",
    "VCF LFO",  "VCF KEY",  "VCF AFTR", "VCA LEVL", "VCA MODE", "VCA AFTR", "CHORUS",   "CHR RATE", "LFO RATE",
    "LFO DLY",  "ENV T1",   "ENV L1",   "ENV T2",   "ENV L2",   "ENV T3",   "ENV L3",   "ENV T4",   "ENV KEY"};

/* the faders' and cells' labels, six characters at most */
static const char *const SHORT[AJ_NPARAM] = {
    "RANGE", "LFO",    "ENV",   "MODE", "AFTER", "BEND", "PULSE", "SAW",   "SUB",   "SUB LV", "NOISE", "PWM",
    "RATE",  "HPF",    "CUTOFF", "RESO", "ENV",   "MODE", "LFO",   "KEY",   "AFTER", "LEVEL",  "MODE",  "AFTER",
    "CHORUS", "RATE",  "RATE",  "DELAY", "T1",    "L1",   "T2",    "L2",    "T3",    "L3",     "T4",    "KEY"};

static int slen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

/* a line of the LCD: name at the left, value at the right, the name cut when the value needs the room */
static void lcd_item(char *t, const char *name, const char *value)
{
    int nv = slen(value), nn = slen(name), i;
    nv = nv > LCD_CHARS ? LCD_CHARS : nv;
    if (nn > LCD_CHARS - 1 - nv)
        nn = LCD_CHARS - 1 - nv < 0 ? 0 : LCD_CHARS - 1 - nv;
    for (i = 0; i < LCD_CHARS; i++)
        t[i] = ' ';
    t[LCD_CHARS] = 0;
    for (i = 0; i < nn; i++)
        t[i] = name[i];
    for (i = 0; i < nv; i++)
        t[LCD_CHARS - nv + i] = value[i];
}

/* "15 CUTOFF    127": the number too when there is room */
static void lcd_param(const aj_app_t *a, char *t)
{
    char v[24], name[24];
    int p = a->param;
    aj_param_text(p, aj_app_value(a, p), v);
    int_text(p + 1, name);
    cat(name, " ");
    cat(name, LCD_NAME[p]);
    lcd_item(t, slen(name) + 1 + slen(v) <= LCD_CHARS ? name : LCD_NAME[p], v);
}

/* "A-11  PolySynth1", as the JU-2 shows a tone (its group letter, a bank here) */
static void lcd_tone(const aj_app_t *a, char *t)
{
    const char *name = aj_app_shown(a)->name;
    int n = aj_program_number(a->prog), i;
    for (i = 0; i < LCD_CHARS; i++)
        t[i] = ' ';
    t[LCD_CHARS] = 0;
    t[0] = (char)('A' + a->bank_sel);
    t[1] = '-';
    t[2] = (char)('0' + n / 10);
    t[3] = (char)('0' + n % 10);
    for (i = 0; i < AJ_NAME_LEN && name[i]; i++)
        t[6 + i] = name[i];
}

/* the LCD: a black bezel, the amber glass lit from behind, lines of 16 dot-matrix cells */
#define LCD_LINE 17
#define LCD_Y (HEAD_H + 3)                   /* every page's LCD, under the header */
#define BODY_Y (LCD_Y + 2 * LCD_LINE + 11 + 3) /* the page under it */
static int lcd_h(int lines) { return lines * LCD_LINE + 11; }

static void lcd(int y, int lines, const char *l1, const char *l2)
{
    int glass = lines * LCD_LINE + 5, gx = 16, gw = 208, i;
    if (!gfx_band_hits(y, lcd_h(lines)))
        return;
    gfx_rect(4, y, 232, lcd_h(lines), C_BEZEL);
    gfx_frame(4, y, 232, lcd_h(lines), C_EDGE);
    for (i = 0; i < glass; i++)
        gfx_rect(gx, y + 3 + i, gw, 1, gfx_mix(C_LCD_TOP, C_LCD_FOOT, i * 256 / glass));
    for (i = 0; i < lines; i++) {
        int ly = y + 3 + 4 + i * LCD_LINE;
        uint16_t bg = gfx_mix(C_LCD_TOP, C_LCD_FOOT, (ly - y - 3 + 7) * 256 / glass);
        gfx_lcd(gx + (gw - (LCD_CHARS * 12 - 2)) / 2, ly, i ? l2 : l1, LCD_CHARS, C_LCD_ON, gfx_mix(bg, C_LCD_ON, 20),
                2);
    }
}

/* the page's LCD: a message, else the two lines given */
static void page_lcd(const aj_app_t *a, const char *l1, const char *l2)
{
    if (a->msg_until)
        lcd(LCD_Y, 2, a->msg[0], a->msg[1]);
    else
        lcd(LCD_Y, 2, l1, l2);
}

/* a round LED, 5 px, at level 0..256 (a glow round it when lit) */
static void led(int x, int y, int level, uint16_t bg)
{
    uint16_t c = gfx_mix(C_LED_OFF, RGB(255, 70, 56), level);
    if (level > 64) {
        uint16_t g = gfx_mix(bg, C_RED, level / 5);
        gfx_rect(x - 1, y, 7, 5, g);
        gfx_rect(x, y - 1, 5, 7, g);
    }
    gfx_rect(x + 1, y, 3, 5, c);
    gfx_rect(x, y + 1, 5, 3, c);
    if (level > 64)
        gfx_pixel(x + 1, y + 1, gfx_mix(c, C_TEXT, 140));
}

static void header(const aj_app_t *a, const char *title)
{
    const uint8_t *ram = a->synth->os.ram;
    int i;
    if (!gfx_band_hits(0, HEAD_H))
        return;
    gfx_rect(0, 0, GFX_W, HEAD_H, C_HEAD);
    gfx_rect(0, HEAD_H - 1, GFX_W, 1, C_EDGE);
    gfx_text(6, 7, title, C_TEXT, 1);
    for (i = 0; i < AJ_VOICES; i++) {          /* the voices, lit by their envelope */
        int lvl = (ram[AJ_RAM_LEVEL + 2 * i] | ram[AJ_RAM_LEVEL + 2 * i + 1] << 8) >> 6;
        led(108 + i * 9, 8, lvl > 8 ? (lvl > 255 ? 256 : lvl + 1) : 0, C_HEAD);
    }
    splash_logo(170, 4, C_HEAD);
}

/* a section's name on its grey bar, as over the panel's sections */
static void bar(int x, int y, int w, const char *s)
{
    int i;
    if (!gfx_band_hits(y, 11))
        return;
    for (i = 0; i < 11; i++)
        gfx_rect(x, y + i, w, 1, gfx_mix(C_BAR_TOP, C_BAR_FOOT, i * 256 / 11));
    gfx_text_center(x + w / 2, y + 2, s, C_TEXT, 1);
}

/* a key: light grey, or red (WRITE); with an LED (0 off, 1 on) or none (-1) */
static void key(int x, int y, int w, int h, const char *s, int lit_led, int red)
{
    int i, shift = lit_led >= 0 ? 4 : 0;
    for (i = 0; i < h; i++)
        gfx_rect(x, y + i, w, 1,
                 red ? gfx_mix(RGB(250, 78, 66), C_RED_DARK, i * 256 / h) : gfx_mix(C_KEY_TOP, C_KEY_FOOT, i * 256 / h));
    gfx_frame(x, y, w, h, C_BLACK);
    if (lit_led >= 0)
        led(x + 5, y + (h - 5) / 2, lit_led ? 256 : 0, C_KEY_FOOT);
    gfx_text_center(x + w / 2 + shift, y + (h - 7) / 2, s, red ? C_TEXT : C_KEY_TEXT, 1);
}

static void bottom_row(const aj_app_t *a)
{
    char t[12];
    if (!gfx_band_hits(212, 24))
        return;
    aj_strcpy(t, "BANK A", sizeof t);
    t[5] = (char)('A' + a->bank_sel);
    key(4, 212, 50, 24, t, -1, 0);
    key(57, 212, 52, 24, "PORTA", a->set.porta, 0);
    key(112, 212, 44, 24, "HOLD", a->hold, 0);
    if (a->write_armed)
        key(159, 212, 44, 24, "WRITE", -1, (a->now / 200u) & 1u);
    else if (a->comparing)
        key(159, 212, 44, 24, "CMPR", -1, 1);
    else
        key(159, 212, 44, 24, "EDIT", -1, a->edited);
    t[0] = a->set.octave < 0 ? '-' : '+';
    t[1] = (char)('0' + (a->set.octave < 0 ? -a->set.octave : a->set.octave));
    t[2] = 0;
    key(206, 212, 30, 24, t, -1, a->set.octave != 0);
}

/* a fader as on the panel: its label, the slot with its scale, the cap at the value, the value under it */
static void fader(int cx, int top, int h, int param, int v, int sel)
{
    int slot = top + 12, sh = h - 26, y, i;
    char t[16];
    gfx_text_center(cx, top, SHORT[param], sel ? C_TEXT : C_GREY, 1);
    for (i = 0; i <= 8; i++) {
        y = slot + i * (sh - 1) / 8;
        gfx_rect(cx - 10, y, 5, 1, C_DIM);
        gfx_rect(cx + 6, y, 5, 1, C_DIM);
    }
    gfx_rect(cx - 1, slot - 2, 3, sh + 4, C_BLACK);
    y = slot + (sh - 1) - v * (sh - 1) / AJ_PARAM[param].max;
    for (i = 0; i < 7; i++)
        gfx_rect(cx - 7, y - 3 + i, 15, 1, gfx_mix(C_KEY_TOP, RGB(60, 60, 62), i * 256 / 7));
    gfx_rect(cx - 7, y, 15, 1, sel ? C_RED : C_TEXT);
    aj_param_text(param, v, t);
    if (gfx_text_w(t, 1) > 36)
        int_text(v, t);
    gfx_text_center(cx, top + h - 8, t, sel ? C_AMBER : C_GREY, 1);
}

/* an on/off parameter (CHORUS) as the panel's key: its label, the key with its LED lit while on, ON or OFF on it */
static void onoff(int cx, int top, int h, int param, int v, int sel)
{
    char t[8];
    gfx_text_center(cx, top, SHORT[param], sel ? C_TEXT : C_GREY, 1);
    aj_param_text(param, v, t);
    key(cx - 21, top + (h - 24) / 2, 42, 24, t, v != 0, 0);
    if (sel)
        gfx_frame(cx - 23, top + (h - 24) / 2 - 2, 46, 28, C_RED);
}

/* ------------------------------------------------------------------ views --- */
static int eg_y(int x, int y0, int h) { return y0 + h - 1 - fr.eg[x] * (h - 1) / 255; }

/* the envelope: its fill, the line, a node at each stage's end (as the panel's drawing) */
static void plot_eg(int y0, int h)
{
    int x, i, node[6];
    node[0] = 0;
    for (i = 0; i < 4; i++) {
        node[i + 1] = fr.eg_mark[i] < PLOT_W ? fr.eg_mark[i] : PLOT_W - 1;
        gfx_rect(PLOT_X + node[i + 1], y0, 1, h, C_GRID);
    }
    node[5] = PLOT_W - 1;
    for (x = 0; x < PLOT_W; x++) {
        int y = eg_y(x, y0, h);
        gfx_rect(PLOT_X + x, y + 1, 1, y0 + h - 1 - y, C_FILL);
    }
    for (x = 1; x < PLOT_W; x++)
        gfx_line(PLOT_X + x - 1, eg_y(x - 1, y0, h), PLOT_X + x, eg_y(x, y0, h), C_CURVE);
    for (i = 0; i < 6; i++) {
        int nx = PLOT_X + node[i], ny = eg_y(node[i] > 0 ? node[i] - 1 : 0, y0, h);
        gfx_rect(nx - 1, ny - 2, 3, 5, C_CURVE);
        gfx_rect(nx - 2, ny - 1, 5, 3, C_CURVE);
    }
}

static void view(const aj_app_t *a)
{
    const aj_program_t *p = aj_app_shown(a);
    int x, top = VIEW_Y + 14, h = VIEW_H - 20, mid = top + h / 2, i;
    if (!gfx_band_hits(VIEW_Y, VIEW_H))
        return;
    gfx_rect(VIEW_X, VIEW_Y, VIEW_W, VIEW_H, C_BOX);
    gfx_frame(VIEW_X, VIEW_Y, VIEW_W, VIEW_H, C_BOX_EDGE);
    gfx_text_right(VIEW_X + VIEW_W - 6, VIEW_Y + 4, fr.info, C_GREY, 1);
    switch (fr.view) {
    case VIEW_WAVE:
        for (i = 1; i < 4; i++)
            gfx_rect(PLOT_X, top + i * h / 4, PLOT_W, 1, C_GRID);
        gfx_rect(PLOT_X + PLOT_W / 2, top, 1, h, C_GRID);
        for (x = 1; x < PLOT_W; x++)
            gfx_line(PLOT_X + x - 1, mid - fr.wave[x - 1] * (h / 2 - 2) / 127, PLOT_X + x,
                     mid - fr.wave[x] * (h / 2 - 2) / 127, C_CURVE);
        break;
    case VIEW_FILTER: {
        int zero = top + h * 20 / 80;                   /* +20 dB at the top, -60 at the bottom */
        for (i = 0; i < 4; i++)                         /* 20, 200, 2k, 20k */
            gfx_rect(PLOT_X + i * (PLOT_W - 1) / 3, top, 1, h, C_GRID);
        gfx_rect(PLOT_X, zero, PLOT_W, 1, C_DIM);
        for (x = 0; x < PLOT_W; x++) {
            int y1 = top + (20 - fr.resp[x]) * h / 80;
            gfx_rect(PLOT_X + x, y1, 1, top + h - y1, C_FILL);
        }
        if (fr.fc_x >= 0 && fr.fc_x < PLOT_W)
            gfx_rect(PLOT_X + fr.fc_x, top, 1, h, C_RED);
        for (x = 1; x < PLOT_W; x++)
            gfx_line(PLOT_X + x - 1, top + (20 - fr.resp[x - 1]) * h / 80, PLOT_X + x, top + (20 - fr.resp[x]) * h / 80,
                     C_CURVE);
        gfx_text(PLOT_X + 2, top + h - 9, "20", C_DIM, 1);
        gfx_text(PLOT_X + (PLOT_W - 1) / 3 + 2, top + h - 9, "200", C_DIM, 1);
        gfx_text(PLOT_X + 2 * (PLOT_W - 1) / 3 + 2, top + h - 9, "2K", C_DIM, 1);
        break;
    }
    case VIEW_EG:
        plot_eg(top + 2, h - 4);
        break;
    case VIEW_LFO: {                                    /* the triangle, faded in over its delay */
        int cycles = 1 + p->p[P_LFO_RATE] / 16, fade = p->p[P_LFO_DELAY] * (PLOT_W / 2) / 127, prev = -1;
        gfx_rect(PLOT_X, mid, PLOT_W, 1, C_GRID);
        if (fade)
            gfx_rect(PLOT_X + fade, top, 1, h, C_RED);
        for (x = 0; x < PLOT_W; x++) {
            int ph = x * cycles * 256 / PLOT_W & 255, tri = ph < 128 ? 2 * ph - 128 : 383 - 2 * ph, y;
            int amt = fade && x < fade ? x * 256 / fade : 256;
            y = mid - tri * amt / 256 * (h / 2 - 4) / 128;
            if (prev >= 0)
                gfx_line(PLOT_X + x - 1, prev, PLOT_X + x, y, C_CURVE);
            prev = y;
        }
        break;
    }
    default: {                                          /* the section's values as its faders */
        int list[AJ_NPARAM], n = 0, w;
        for (i = 0; i < AJ_NPARAM; i++)
            if (aj_streq(AJ_PARAM[i].group, AJ_PARAM[a->param].group))
                list[n++] = i;
        w = VIEW_W / (n > 3 ? n : 3);
        for (i = 0; i < n; i++)
            (AJ_PARAM[list[i]].max == 1 ? onoff : fader)(VIEW_X + (VIEW_W - n * w) / 2 + i * w + w / 2, VIEW_Y + 8,
                                                         VIEW_H - 12, list[i], p->p[list[i]], list[i] == a->param);
        break;
    }
    }
}

/* ------------------------------------------------------------------ pages --- */
/* the tone and the selected parameter, or a message */
static void param_lcd(const aj_app_t *a)
{
    char l1[LCD_CHARS + 1], l2[LCD_CHARS + 1];
    lcd_tone(a, l1);
    lcd_param(a, l2);
    page_lcd(a, l1, l2);
}

static void page_main(const aj_app_t *a)
{
    header(a, "TONE");
    param_lcd(a);
    bar(VIEW_X, BODY_Y + 3, VIEW_W, fr.title);
    view(a);
    bottom_row(a);
}

/* a cell of the grid: its number, its value; the selected one red */
static void cell(int x, int y, int w, int i, int v, int sel)
{
    char t[16];
    gfx_rect(x, y, w, 20, sel ? C_RED : C_CELL);
    int_text(i + 1, t);
    gfx_text(x + 2, y + 2, t, sel ? C_TEXT : C_DIM, 1);
    aj_param_text(i, v, t);
    if (gfx_text_w(t, 1) > w - 1)
        int_text(v, t);
    gfx_text_right(x + w - 1, y + 11, t, C_TEXT, 1);
}

static void page_grid(const aj_app_t *a)
{
    static const struct {
        const char *name;
        uint8_t row, first, n;
    } SEC[8] = {{"DCO", 0, P_DCO_RANGE, 6}, {"WAVEFORM", 1, P_PULSE, 7}, {"HPF", 2, P_HPF, 1},
                {"VCF", 2, P_CUTOFF, 7},    {"VCA", 3, P_VCA_LEVEL, 3},  {"CHORUS", 3, P_CHORUS, 2},
                {"LFO", 3, P_LFO_RATE, 2},  {"ENVELOPE", 4, P_T1, 8}};
    int k, col[5] = {0, 0, 0, 0, 0}, i;
    header(a, "PARAMETERS");
    for (k = 0; k < 8; k++) {
        int y = BODY_Y + SEC[k].row * 33, x = 4 + col[SEC[k].row] * 29;
        col[SEC[k].row] += SEC[k].n;
        if (!gfx_band_hits(y, 32))
            continue;
        bar(x, y, SEC[k].n * 29 - 1, SEC[k].name);
        for (i = 0; i < SEC[k].n; i++) {
            int p = SEC[k].first + i;
            cell(x + i * 29, y + 12, 28, p, aj_app_value(a, p), p == a->param);
        }
    }
    param_lcd(a);
}

static void page_env(const aj_app_t *a)
{
    static const struct {
        const char *name;
        uint8_t mode;
    } MODES[3] = {{"DCO ENV MODE", P_DCO_ENV_MODE}, {"VCF ENV MODE", P_VCF_ENV_MODE}, {"VCA ENV MODE", P_VCA_ENV_MODE}};
    const aj_program_t *p = aj_app_shown(a);
    int i;
    char t[16];
    header(a, "ENVELOPE");
    if (gfx_band_hits(BODY_Y, 96)) {
        gfx_rect(VIEW_X, BODY_Y, VIEW_W, 96, C_BOX);
        gfx_frame(VIEW_X, BODY_Y, VIEW_W, 96, C_BOX_EDGE);
        plot_eg(BODY_Y + 8, 82);
    }
    if (gfx_band_hits(BODY_Y + 99, 24))
        for (i = 0; i < 8; i++) {
            int x = 4 + i * 29, sel = a->param == P_T1 + i;
            gfx_rect(x, BODY_Y + 99, 28, 22, sel ? C_RED : C_CELL);
            gfx_text_center(x + 14, BODY_Y + 101, SHORT[P_T1 + i], sel ? C_TEXT : C_GREY, 1);
            int_text(p->p[P_T1 + i], t);
            gfx_text_center(x + 14, BODY_Y + 111, t, C_TEXT, 1);
        }
    for (i = 0; i < 3; i++) {
        int y = BODY_Y + 125 + i * 13, sel = a->param == MODES[i].mode;
        if (!gfx_band_hits(y, 12))
            continue;
        gfx_rect(4, y, 232, 12, sel ? C_CELL_SEL : C_CELL);
        led(9, y + 3, sel ? 256 : 0, sel ? C_CELL_SEL : C_CELL);
        gfx_text(20, y + 3, MODES[i].name, sel ? C_TEXT : C_GREY, 1);
        aj_param_text(MODES[i].mode, p->p[MODES[i].mode], t);
        gfx_text_right(230, y + 3, t, sel ? C_AMBER : C_TEXT, 1);
    }
    param_lcd(a);
}

/* a row of a settings page: its LED (lit when selected), name, and value in the LCD's amber */
static void setting_row(int y, int h, const char *name, const char *value, int sel)
{
    uint16_t bg = sel ? C_CELL_SEL : C_CELL;
    if (!gfx_band_hits(y, h))
        return;
    gfx_rect(4, y, 232, h, bg);
    led(10, y + (h - 5) / 2, sel ? 256 : 0, bg);
    gfx_text(22, y + (h - 7) / 2, name, sel ? C_TEXT : C_GREY, 1);
    gfx_text_right(229, y + (h - 14) / 2, value, sel ? C_AMBER : gfx_mix(C_BG, C_AMBER, 170), 2);
}

static void global_value(const aj_app_t *a, int i, char *t)
{
    switch (i) {
    case GLOBAL_TUNE:                          /* A4 as the JU-2's display shows it: 256 steps a semitone */
        fixed1(442.0f * aj_exp2f(((float)a->set.tune - 128.0f) / 3072.0f), t);
        break;
    case GLOBAL_MIDI_CH:
        if (a->set.midi_ch)
            int_text(a->set.midi_ch, t);
        else
            aj_strcpy(t, "OMNI", 24);
        break;
    case GLOBAL_VELOCITY:
        t[0] = a->set.velocity > 0 ? '+' : 0;
        t[1] = 0;
        cat_int(t + (a->set.velocity > 0), a->set.velocity);
        break;
    case GLOBAL_PORTA: aj_strcpy(t, a->set.porta ? "ON" : "OFF", 24); break;
    case GLOBAL_PORTA_TIME: int_text(a->set.porta_time, t); break;
    case GLOBAL_HOLD: aj_strcpy(t, a->hold ? "ON" : "OFF", 24); break;
    case GLOBAL_STEREO: aj_strcpy(t, a->set.mono ? "OFF" : "ON", 24); break;
    case GLOBAL_EXTRAS: aj_strcpy(t, a->set.ignore ? "OFF" : "ON", 24); break;
    case GLOBAL_LINK:
        if (!a->set.link)
            aj_strcpy(t, "OFF", 24);
        else if (a->link_state == AJ_LINK_NO_NET)
            aj_strcpy(t, "NO NETWORK", 24);
        else if (a->link_state == AJ_LINK_SEARCHING)
            aj_strcpy(t, "SEARCHING", 24);
        else if (a->link_state == AJ_LINK_CONNECTING)
            aj_strcpy(t, "CONNECTING", 24);
        else if (a->link_state == AJ_LINK_FAILED)
            aj_strcpy(t, "FAILED", 24);
        else if (a->link_state == AJ_LINK_FOLLOW) {
            int_text(a->link_peers, t);
            cat(t, a->link_peers == 1 ? " PEER" : " PEERS");
        } else
            aj_strcpy(t, "ON", 24);
        break;
    default:
        t[0] = (char)('A' + a->restore_bank);
        t[1] = 0;
        break;
    }
}

/* the session's tempo while Link leads: "120.0 BPM" */
static const char *link_tempo(const aj_app_t *a)
{
    static char t[16];
    t[0] = 0;
    cat_int(t, a->link_bpm10 / 10);
    cat(t, ".");
    cat_int(t, a->link_bpm10 % 10);
    cat(t, " BPM");
    return t;
}

#define GLOBAL_ROW 16                          /* ten rows under the LCD: (240 - BODY_Y) / 10 */
typedef char global_rows_fit[(BODY_Y + NGLOBAL * GLOBAL_ROW <= 240) ? 1 : -1];

static void page_global(const aj_app_t *a)
{
    static const char *const NAME[NGLOBAL] = {"MASTER TUNE", "MIDI CHANNEL", "VELOCITY CURVE", "PORTAMENTO",
                                              "PORTA TIME", "HOLD", "STEREO", "RESTORE BANK", "ABLETON LINK",
                                              "PRESET EXTRAS"};
    static const char *const LCD[NGLOBAL] = {"Tune", "MIDI CH", "VELOCITY", "PORTAMENTO", "PORTA TIME", "HOLD",
                                             "STEREO", "RESTORE", "LINK", "EXTRAS"};
    int i;
    char t[24], l1[LCD_CHARS + 1];
    header(a, "GLOBAL");
    for (i = 0; i < NGLOBAL; i++) {
        global_value(a, i, t);
        setting_row(BODY_Y + i * GLOBAL_ROW, GLOBAL_ROW - 2, NAME[i], t, i == a->global_sel);
    }
    global_value(a, a->global_sel, t);
    lcd_item(l1, LCD[a->global_sel], t);
    page_lcd(a, l1,
             a->global_sel == GLOBAL_TUNE      ? "A4 in Hz"
             : a->global_sel == GLOBAL_RESTORE ? "SAVE twice"
             : a->global_sel == GLOBAL_EXTRAS ? "ARP SEQ CHORDS"
             : a->global_sel == GLOBAL_LINK && a->link_state == AJ_LINK_FOLLOW ? link_tempo(a)
             : a->global_sel == GLOBAL_LINK && a->link_state == AJ_LINK_FAILED ? a->link_why
             : a->global_sel == GLOBAL_LINK && a->link_state == AJ_LINK_NO_NET ? "net: page/USB"

                                               : "SAVE: keep it");
}

static void arp_value(const aj_app_t *a, int field, char *t)
{
    static const char *const MODE[ARP_NMODE] = {"UP", "DOWN", "UP-DOWN", "ORDER", "RANDOM"};
    static const char *const DIV[ARP_NDIV] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
    const arp_cfg_t *c = &a->set.arp;
    switch (field) {
    case ARPF_MODE: aj_strcpy(t, MODE[c->mode], 24); break;
    case ARPF_RANGE:
        int_text(c->range, t);
        cat(t, " OCT");
        break;
    case ARPF_TEMPO:
        if (a->link_state == AJ_LINK_FOLLOW) {   /* (Link's clock, the session's tempo) */
            aj_strcpy(t, "LINK", 24);
        } else if (a->seq.ext) {               /* (the sequencer tracks MIDI clock, running or not) */
            aj_strcpy(t, "MIDI CLK", 24);
        } else {
            int_text(c->bpm, t);
            cat(t, " BPM");
        }
        break;
    case ARPF_DIV: aj_strcpy(t, DIV[c->div], 24); break;
    case ARPF_GATE:
        int_text(c->gate, t);
        cat(t, "%");
        break;
    default: aj_strcpy(t, c->latch ? "ON" : "OFF", 24); break;
    }
}

static void page_arp(const aj_app_t *a)
{
    static const char *const NAME[NARPF] = {"MODE", "RANGE", "TEMPO", "DIVISION", "GATE", "LATCH"};
    int i;
    char t[24], l1[LCD_CHARS + 1];
    header(a, a->arp_on ? "ARP  ON" : "ARP  OFF");
    for (i = 0; i < NARPF; i++) {
        arp_value(a, i, t);
        setting_row(BODY_Y + i * 27, 25, NAME[i], t, i == a->arp_sel);
    }
    arp_value(a, a->arp_sel, t);
    lcd_item(l1, NAME[a->arp_sel], t);
    page_lcd(a, l1, a->arp_on ? "ARP again: off" : "ARP: on");
}

static void page_chord(const aj_app_t *a)
{
    static const char *const NAME[NCHORDF] = {"KEY", "SCALE", "CHORD", "VOICING"};
    static const char *const KEY[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const chord_cfg_t *c = &a->set.chord;
    int par = c->scale == CHORD_PAR_MAJOR || c->scale == CHORD_PAR_MINOR, i;
    char l1[LCD_CHARS + 1];
    const char *sel_v = "";
    header(a, a->chord_on ? "CHORDS  ON" : "CHORDS  OFF");
    for (i = 0; i < NCHORDF; i++) {
        int y = BODY_Y + i * 40, s = i == a->chord_sel;
        const char *v = i == CHORDF_KEY ? (par ? "ANY" : KEY[c->key % 12])
                        : i == CHORDF_SCALE ? CHORD_SCALE_NAME[c->scale % CHORD_NSCALE]
                        : i == CHORDF_TYPE  ? CHORD_TYPE_NAME[c->type % CHORD_NTYPE]
                                            : CHORD_VOICING_NAME[c->voicing % CHORD_NVOICING];
        if (s)
            sel_v = v;
        setting_row(y, 37, NAME[i], v, s);
        if (gfx_band_hits(y, 37))
            gfx_text(22, y + 26, i == CHORDF_KEY ? "K1" : i == CHORDF_SCALE ? "K2" : i == CHORDF_TYPE ? "K3" : "K4",
                     C_DIM, 1);
    }
    lcd_item(l1, NAME[a->chord_sel], sel_v);
    page_lcd(a, l1, "REC+key: the KEY");
}

static void note_text(int n, char *t)       /* C4 = 60 */
{
    static const char *const NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    aj_strcpy(t, NAME[n % 12], 4);
    cat_int(t, n / 12 - 1);
}

static void seq_track_row(const aj_app_t *a, int i, int y)
{
    static const char *const LABEL[SEQ_TRACKS] = {"A", "B", "C", "D"};
    const seq_track_t *k = &a->set.seq.t[i];
    int sel = i == a->seq_sel, s, w = 196 / k->steps, now = -1;
    uint16_t bg = sel ? C_CELL_SEL : C_CELL;
    char t[24];
    if (w > 12)
        w = 12;
    if (a->seq.running && a->seq.count)
        now = (int)((a->seq.count - 1u) % k->steps);
    gfx_rect(4, y, 232, 35, bg);
    led(10, y + 5, sel ? 256 : 0, bg);
    gfx_text(22, y + 4, LABEL[i], sel ? C_TEXT : C_GREY, 1);
    int_text(k->steps, t);
    cat(t, " / ");
    cat_int(t, k->pulses);
    cat(t, "   ROT ");
    cat_int(t, k->rotate);
    gfx_text(36, y + 4, t, sel ? C_TEXT : C_GREY, 1);
    note_text(k->note, t);
    gfx_text_right(229, y + 4, t, k->pulses ? C_AMBER : C_DIM, 1);
    for (s = 0; s < k->steps; s++) {
        int x = 36 + s * w, hit = seq_hit(k, s);
        uint16_t c = hit ? (s == now ? C_TEXT : C_AMBER) : (s == now ? C_RED : C_DIM);
        gfx_rect(x, y + 16, w - 1, 14, c);
        if (!hit && s != now)
            gfx_rect(x + 1, y + 17, w - 3, 12, bg);
    }
}

static void page_seq(const aj_app_t *a)
{
    static const char *const DIV[ARP_NDIV] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
    int i, sel = a->seq_sel == SEQ_TRACKS;
    char t[40], key[8], l1[LCD_CHARS + 1];
    header(a, a->seq_on ? "SEQ  PLAY" : "SEQ  STOP");
    for (i = 0; i < SEQ_TRACKS; i++)
        if (gfx_band_hits(BODY_Y + i * 37, 35))
            seq_track_row(a, i, BODY_Y + i * 37);
    if (a->link_state == AJ_LINK_FOLLOW) {
        aj_strcpy(t, "LINK", sizeof t);
    } else if (a->seq.ext) {
        aj_strcpy(t, "MIDI CLK", sizeof t);
    } else {
        int_text(a->set.arp.bpm, t);
        cat(t, " BPM");
    }
    cat(t, " ");
    cat(t, DIV[a->set.seq.div]);
    cat(t, " ");
    cat_int(t, a->set.seq.gate);
    cat(t, "%");
    lcd_item(l1, "", t);
    if (gfx_band_hits(BODY_Y + 148, 16)) {
        char row[48];
        uint16_t bg = sel ? C_CELL_SEL : C_CELL;
        aj_strcpy(row, t, sizeof row);
        cat(row, "  KEY ");
        note_text(a->seq.key + 12, key);           /* the name only: "C0" without its "0" */
        key[aj_streq(key + 1, "0") ? 1 : 2] = 0;
        cat(row, key);
        if (a->seq.octave) {
            cat(row, a->seq.octave > 0 ? " OCT+" : " OCT");
            cat_int(row, a->seq.octave);
        }
        gfx_rect(4, BODY_Y + 148, 232, 16, bg);
        led(10, BODY_Y + 153, sel ? 256 : 0, bg);
        gfx_text(22, BODY_Y + 153, row, sel ? C_TEXT : C_GREY, 1);
    }
    if (!sel) {
        const seq_track_t *k = &a->set.seq.t[a->seq_sel];
        char name[8] = "TRACK A";
        name[6] = (char)('A' + a->seq_sel);
        int_text(k->steps, t);
        cat(t, "/");
        cat_int(t, k->pulses);
        cat(t, " ");
        note_text(k->note, key);
        cat(t, key);
        lcd_item(l1, name, t);
    }
    page_lcd(a, l1, sel ? "TEMPO  DIV  GATE" : "STP PLS ROT NOTE");
}

void ui_draw(const aj_app_t *a, uint16_t *px, int y0, int h)
{
    int i;
    gfx_band(px, y0, h);
    for (i = 0; i < GFX_W * h; i++)
        px[i] = C_BG;
    switch (a->page) {
    case PAGE_GRID: page_grid(a); break;
    case PAGE_ENV: page_env(a); break;
    case PAGE_GLOBAL: page_global(a); break;
    case PAGE_ARP: page_arp(a); break;
    case PAGE_CHORD: page_chord(a); break;
    case PAGE_SEQ: page_seq(a); break;
    default: page_main(a); break;
    }
}
