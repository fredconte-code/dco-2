/* Copyright (c) 2026 Conte Audio Lab */
/* DCO-2 for the FM-1: fm1-base's contract (app.h) around the instrument (ui/aj_app.c), the engine (engine/aj_os.c,
 * engine/aj_voice.c) and the screens (ui/ui.c). Part of fm1-base's unity build, after the platform: plat.h, gfx.c
 * (cv_px, cv_begin, cv_blit), announce.c and lib/touch.h are in scope. The engine and the screens are separate units
 * (fm1.toml o2).
 *
 * Threads: app_render runs in the audio interrupt. It takes MIDI in itself (performance messages straight to the
 * engine) and the UI's commands through aj_app's queue; everything else is the main loop's.
 *
 * GLOBAL's LINK turns the Wi-Fi on (MODE AUTO: the networks kept, a new one given over USB) and joins Ableton Link.
 * With a peer in the session the main loop schedules the session's clock (ui/link_clock.c), and the render gives it
 * to the arpeggiator and the sequencer as MIDI clock, dropping MIDI's own meanwhile; the session's start and stop
 * play and stop the sequencer, as MIDI's do.
 *
 * The engine plays the tables of the player's own OS ROM when one is loaded (ui/romload.c, from the page), and its
 * own (engine/aj_tables.h) when none is; a developer's build may carry a ROM (engine/aj_data.h). While the loader
 * changes the flash, the engine stops: silent, the loader's progress on the screen. */
#include "aj_app.h"
#include "aj_data.h"
#include "aj_tables.h"
#include "beam.h"
#include "link_clock.h"
#include "romload.h"
#include "splash.h"
#include "ui.h"

static aj_synth_t synth;
static aj_app_t aj;
static float render_buf[APP_BLOCK], render_right[APP_BLOCK];
static volatile int stopped = 1;         /* the flash is changing: silent, the loader's progress */
static int own_rom;                      /* playing the tables of our own: no ROM loaded nor built in */
static volatile int32_t midi_program = -1;   /* a program change from MIDI in, for the main loop */
static volatile int32_t midi_bank = -1;      /* and a bank select (CC 0) */
static uint32_t beam_t0;                 /* the power-on beam's start (plat_ms) */
static uint32_t splash_until;            /* the boot screen stays up until then (plat_ms); 0 once it is gone */
static int beam_on;
typedef char beam_fits_the_panel[(BEAM_NB == NB && BEAM_NKEYS == NKEYS) ? 1 : -1];

#define BAND_ROWS 40                     /* the screen in six strips through gfx.c's canvas */
#define SPLASH_HOLD_MS 1500u             /* the boot screen kept this much longer at power-on (it plays meanwhile) */
#define FULL_SCALE 8388607.0f            /* the render's 24 bits */

/* ------------------------------------------------------------------ the player's ROM --- */
/* the ROM loader's 20 KiB at the data area's start, below the store's objects (APP_STORE_MAP, from 0xCA000) */
#define RL_BASE 0x97000u
typedef char rl_fits_the_data_area[(RL_BASE >= PLAT_DATA_LO && RL_BASE + RL_SIZE <= 0xCA000u) ? 1 : -1];
static const uint8_t *rom_fl_read(uint32_t off) { return plat_data(RL_BASE + off); }
static int rom_fl_erase(uint32_t off) { return plat_data_erase(RL_BASE + off); }
static int rom_fl_write(uint32_t off, const void *src, uint32_t n) { return plat_data_write(RL_BASE + off, src, n); }
static const rl_flash_t FLASH = {rom_fl_read, rom_fl_erase, rom_fl_write};
static rl_t loader;
static aj_rom_t rom;                     /* the engine's tables, read from the image */
static uint32_t load_shown = ~0u;        /* the loading screen's last offset drawn */

/* the ROM to play: the player's in the flash, else the build's (a developer's), else the tables of our own */
static void find_rom(void)
{
    const uint8_t *img;
    own_rom = 0;
    if (rl_rom(&FLASH, &rom))
        return;
    img = aj_rom_image_builtin();
    if (img && rl_os_ok(img) && aj_rom_from_image(&rom, img, AJ_ROM_BYTES) == 0)
        return;
    rom = AJ_OWN_ROM;
    own_rom = 1;
}

/* ------------------------------------------------------------------ store --- */
/* the instrument's objects (STORE_*) as the platform's (OBJ_*): A .. D and the settings first, E .. H after BLE's */
static uint32_t store_obj(int obj)
{
    return obj < STORE_BANK_E ? OBJ_BANK_A + (uint32_t)obj : OBJ_BANK_E + (uint32_t)(obj - STORE_BANK_E);
}
typedef char store_objs_match[(STORE_SETTINGS == OBJ_SETTINGS && OBJ_BANK_E + (NSTORE - STORE_BANK_E) == OBJ_WIFI)
                              ? 1 : -1];
static int store_load(int obj, void *dst, uint32_t max) { return plat_store_load(store_obj(obj), dst, max); }
static int store_save(int obj, const void *src, uint32_t len) { return plat_store_save(store_obj(obj), src, len); }
static const aj_store_t STORE = {store_load, store_save};

/* ------------------------------------------------------------------ Ableton Link --- */
static ajl_clock_t link_clock;
#if FM1B_LINK
static const ajl_timeline_t LINK_TIMELINE = {plat_link_now, plat_link_beat_at, plat_link_time_at, plat_link_phase,
                                            plat_link_t24, plat_link_playing, plat_link_play_beat};
/* a clock taken this much before its time: the block it lands in is heard a block later, so a block and a half
 * centres it on the beat (measured on an FM-1 against Live at 120 BPM: the arpeggiator's notes on the USB recording
 * within -6..+4 ms of Link's sixteenths) */
#define LINK_LEAD_US (3u * APP_BLOCK * 1000000u / (2u * 44100u))
static int link_set = -1;                /* GLOBAL's LINK as last given to the platform */

static int link_state(int on, int peers)   /* AJ_LINK_*, from the Wi-Fi's state */
{
    char ssid[33];
    switch (on ? plat_wifi_state() : WIFI_OFF) {
    case WIFI_OFF: return AJ_LINK_OFF;
    case WIFI_CONNECTED: return peers ? AJ_LINK_FOLLOW : AJ_LINK_ALONE;
    case WIFI_FAILED: return AJ_LINK_FAILED;
    case WIFI_ON: return plat_wifi_saved(0, ssid) ? AJ_LINK_SEARCHING : AJ_LINK_NO_NET;
    default: return AJ_LINK_CONNECTING;           /* (starting, joining, asking for an address) */
    }
}

static void link_frame(void)             /* main loop */
{
    int on = aj.set.link, peers, state, bpm10;
    int32_t mpb;
    if (on != link_set) {
        link_set = on;
        plat_wifi_on(on);
        plat_link_enable(on);
    }
    peers = on && plat_link_on() ? (int)plat_link_peers() : 0;
    ajl_schedule(&link_clock, &LINK_TIMELINE, peers > 0);
    state = link_state(on, peers);
    mpb = on ? plat_link_mpb() : 0;
    bpm10 = mpb > 0 ? (int)(600000000 / mpb) : 0;
    if (state == AJ_LINK_FAILED) {                 /* (the reason, cut to the field) */
        const char *why = plat_wifi_why();
        uint32_t i;
        for (i = 0; i + 1u < sizeof aj.link_why && why[i]; i++)
            aj.link_why[i] = why[i];
        aj.link_why[i] = 0;
    }
    if (state != aj.link_state || peers != aj.link_peers || bpm10 != aj.link_bpm10) {
        aj.link_state = state;
        aj.link_peers = peers;
        aj.link_bpm10 = bpm10;
        aj.dirty = 1;
    }
}

static void link_in(void)                /* audio interrupt: the session's clocks due */
{
    int f;
    uint32_t now = plat_ticks24();
    while ((f = ajl_due(&link_clock, now, LINK_LEAD_US * PLAT_TICKS_PER_US)) != 0) {
        if (f & AJL_ALIGN)
            aj_app_clock_align(&aj);
        if (f & AJL_STOP)
            aj_app_midi_audio(&aj, 0xFC, 0, 0);
        if (f & AJL_START)
            aj_app_midi_audio(&aj, 0xFA, 0, 0);
        aj_app_midi_audio(&aj, 0xF8, 0, 0);
    }
}
#else
/* no Link where the platform has none (the .rfm1 for host apps: fm1-base's host has no Wi-Fi of its own): GLOBAL's
 * LINK stays OFF */
static void link_frame(void) {}
static void link_in(void) {}
#endif

/* ------------------------------------------------------------------ audio --- */
static void midi_in(void)                /* audio interrupt */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint8_t st = (uint8_t)(pkt >> 8), d1 = (uint8_t)(pkt >> 16 & 0x7F), d2 = (uint8_t)(pkt >> 24 & 0x7F);
        if (st == 0xF8 || st == 0xFA || st == 0xFB || st == 0xFC) {   /* clock and transport, unless Link leads */
            if (!link_clock.active)
                aj_app_midi_audio(&aj, st, 0, 0);
            continue;
        }
        if (st >= 0xF0 || st < 0x80)
            continue;
        if (aj.set.midi_ch && (st & 0x0F) != aj.set.midi_ch - 1u)
            continue;
        if ((st & 0xF0) == 0xC0)
            midi_program = d1;
        else if ((st & 0xF0) == 0xB0 && d1 == 0)   /* bank select: for the program change after */
            midi_bank = d2;
        else
            aj_app_midi_audio(&aj, st, d1, d2);   /* notes through the arpeggiator when it is on */
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, t0;
    float gain = (float)aj_app_gain_q12(&aj) * (FULL_SCALE / 4096.0f);   /* MASTER or CC 7 (aj_app_master) */
    (void)master_q12;
    if (stopped || n > APP_BLOCK) {
        uint32_t pkt;
        int port;
        while (plat_midi_in(&pkt, &port))    /* (MIDI in drained: nothing plays it) */
            ;
        for (i = 0; i < 2 * n; i++)
            lr[i] = 0;
        return;
    }
    t0 = plat_ticks24();
    link_in();
    midi_in();
    aj_app_audio(&aj, render_buf, render_right, n);
    for (i = 0; i < n; i++) {
        lr[2 * i] = (int32_t)(render_buf[i] * gain);
        lr[2 * i + 1] = (int32_t)(render_right[i] * gain);
    }
    /* its time against the block's (n frames at 44.1 kHz), in per mille: us * 44100 / (n * 1000) */
    if (n)
        aj_app_load(&aj, (plat_ticks24() - t0) / PLAT_TICKS_PER_US * 441u / (n * 10u));
}

static void start(void);
static void screen_reset(void);

/* the loader's frames (ui/romload.c): silent while the flash changes, and playing the new ROM after */
static int loader_sysex(const uint8_t *p, uint32_t n)
{
    uint8_t reply[RL_REPLY + 2];
    int ev, r = rl_sysex(&loader, p, n, reply + 1, &ev);
    if (r < 0)
        return 0;
    if (ev == RL_EV_STOP || ev == RL_EV_REMOVED) {
        stopped = 1;
        load_shown = ~0u;
    }
    reply[0] = 0xF0;
    reply[1 + r] = 0xF7;
    plat_sysex_send(reply, (uint32_t)r + 2u);
    if (ev == RL_EV_LOADED || (stopped && !loader.receiving)) {   /* loaded, removed or failed: what the flash holds */
        start();
        screen_reset();
    }
    return 1;
}

int app_sysex(const uint8_t *p, uint32_t n)      /* main loop */
{
    uint8_t reply[AJ_SYSEX_APR];
    int r;
    if (loader_sysex(p, n))
        return 1;
    if (stopped)
        return 0;
    r = aj_app_sysex(&aj, p, n, reply);
    if (r > 0)
        plat_sysex_send(reply, (uint32_t)r);
    return r >= 0;
}

void app_panic(void)
{
    if (!stopped)
        aj_app_panic(&aj);                   /* (through the queue: the audio thread's next block) */
}

/* the engine and the instrument on the ROM found; none: silent, the loading screen */
/* The second core renders the odd voices (aj_synth_split), as DWGS-8000's: six voices are most of one core's time */
static void (*core2_fn)(void *);
static void *core2_arg;
static void core2_job(uint32_t unused)
{
    (void)unused;
    core2_fn(core2_arg);
}
static int core2_start(void (*fn)(void *), void *arg)
{
    if (!plat_cpu2_on())
        return 0;
    core2_fn = fn;
    core2_arg = arg;
    return plat_cpu2_run(core2_job, 0);
}
static int core2_wait(void) { return plat_cpu2_wait(); }
static const aj_split_t CORE2 = {core2_start, core2_wait};

static void start(void)
{
    stopped = 1;                             /* (the render reads nothing from here on) */
    find_rom();
    aj_synth_init(&synth, &rom, 0);
    aj_synth_split(&synth, &CORE2);
    aj_app_init(&aj, &synth, &STORE, FM1B_BUILD);
    stopped = 0;
}

void app_init(void)
{
    ajl_init(&link_clock);
    rl_init(&loader, &FLASH);
    plat_cpu2_set(1);                        /* (or one core: the render does it all, core2_start answering 0) */
    start();
}

/* ------------------------------------------------------------------ UI --- */
void app_say(const char *a, const char *b)
{
    char t[48];
    uint32_t i = 0;
    if (!stopped)
        aj_app_say(&aj, a, b);
    if (ann_on()) {                          /* and to a screen reader (announce.c) */
        while (a && *a && i < 22u)
            t[i++] = *a++;
        t[i++] = ' ';
        while (b && *b && i < 46u)
            t[i++] = *b++;
        t[i] = 0;
        ann_say(t, 0, ANN_NOW);
    }
}

/* the power-on beam across the LEDs (ui/beam.c) while it runs, then 0: the instrument's lights again */
static int beam_lights(uint32_t now)
{
    beam_t b;
    if (!beam_on)
        return 0;
    if (beam_at(now - beam_t0, &b)) {
        plat_lights(b.lit_b, b.lit_k, b.dim_b, b.dim_k, 2);
        plat_lights_mid(b.mid_b, b.mid_k);
        return 1;
    }
    beam_on = 0;
    plat_lights_mid(0, 0);
    plat_lights(0, 0, 0, 0, 0);
    return 0;
}

/* the panel's changes to the editor page (aj_app_tx): SysEx, and a bank select, a program change or the volume, over
 * USB while a computer reads */
static void tell_computer(void)
{
    uint8_t m[AJ_SYSEX_APR];
    int i, r;
    for (i = 0; i < 8 && !stopped && plat_sysex_room() >= AJ_SYSEX_APR; i++) {
        if ((r = aj_app_tx(&aj, m)) <= 0)
            break;
        if (m[0] == 0xF0)
            plat_sysex_send(m, (uint32_t)r);
        else                                 /* a controller or a program change: CIN = its status's top nibble */
            plat_midi_send((uint32_t)m[0] >> 4 | (uint32_t)m[0] << 8 | (uint32_t)m[1] << 16
                               | (r > 2 ? (uint32_t)m[2] << 24 : 0u), TO_USB);
    }
}

static uint32_t keys_held, btn_held;
static int8_t velocity_curve = 99;

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    if (velocity_curve != aj.set.velocity) {
        velocity_curve = aj.set.velocity;
        touch_curve(velocity_curve);
    }
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(keys_held & bit))
            aj_app_key(&aj, (int)k, 1, touch_vel(k));
        else if (!(keys & bit) && (keys_held & bit))
            aj_app_key(&aj, (int)k, 0, 0);
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if ((btn & bit) != (btn_held & bit))
            aj_app_button(&aj, (int)k, (btn & bit) != 0);
    }
    for (k = 0; k < NE; k++)
        if ((e = plat_enc((int)k)) != 0)
            aj_app_enc(&aj, (int)k, e);
    if (midi_bank >= 0) {                    /* before the program change it came with */
        int32_t b = midi_bank;
        midi_bank = -1;
        aj_app_midi(&aj, (uint8_t)(0xB0 | (aj.set.midi_ch ? aj.set.midi_ch - 1 : 0)), 0, (uint8_t)b);
    }
    if (midi_program >= 0) {                 /* (its channel checked in the render) */
        int32_t p = midi_program;
        midi_program = -1;
        aj_app_midi(&aj, (uint8_t)(0xC0 | (aj.set.midi_ch ? aj.set.midi_ch - 1 : 0)), (uint8_t)p, 0);
    }
    keys_held = keys;
    btn_held = btn;
    aj_app_master(&aj, plat_master());
    aj.load_avg = plat_cpu_pct();
    aj.xruns = plat_xruns();
    aj_app_time(&aj, plat_ms());
    link_frame();
    tell_computer();
    if (!beam_lights(plat_ms())) {
        plat_glow(1);
        plat_leds((uint32_t)aj_app_lit_buttons(&aj), keys);
    }
}

void app_input_only(void)
{
    if (!stopped)
        input();
}

static void draw(void)
{
    uint32_t y, i;
    ui_prepare(&aj);
    for (y = 0; y < 240u; y += BAND_ROWS) {
        cv_begin(240, BAND_ROWS, C_BLACK);
        ui_draw(&aj, cv_px, (int)y, BAND_ROWS);
        for (i = 0; i < 240u * BAND_ROWS; i++)   /* the panel takes RGB565 high byte first */
            cv_px[i] = swap16(cv_px[i]);
        cv_blit(0, y);
    }
}

void app_splash(void)                    /* before app_init: the lettering over the DCO's waves */
{
    uint32_t y, i;
    for (y = 0; y < 240u; y += BAND_ROWS) {
        cv_begin(240, BAND_ROWS, C_BLACK);
        splash_draw(cv_px, (int)y, BAND_ROWS);
        for (i = 0; i < 240u * BAND_ROWS; i++)   /* the panel takes RGB565 high byte first */
            cv_px[i] = swap16(cv_px[i]);
        cv_blit(0, y);
    }
}

static void draw_loading(void)           /* the load's progress, a bar a sector at a time */
{
    uint32_t w = loader.next * 216u / RL_PAYLOAD;
    if (loader.next / RL_SECTOR == load_shown / RL_SECTOR)
        return;
    if (load_shown == ~0u)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    load_shown = loader.next;
    cv_begin(240, 60, C_BLACK);
    cv_text(12, 4, &FONT_B, "LOADING ROM", C_WHITE);
    cv_rect(12, 34, 216, 10, C_GRAY);
    cv_rect(12, 34, (int32_t)w, 10, C_WHITE);
    cv_blit(0, 90);
}

static void screen_reset(void)           /* after a load: the instrument's screens */
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    aj.dirty = 1;
}

void app_ui_init(void)                   /* at power-on, and again whenever the platform gives the screen back */
{
    static int booted;
    palette_set(2);
    if (!booted) {
        booted = 1;
        beam_t0 = plat_ms();
        beam_on = 1;
        splash_until = beam_t0 + SPLASH_HOLD_MS;
        if (!splash_until)
            splash_until = 1;
        return;
    }
    screen_reset();
}

void app_frame(void)
{
    static uint32_t last_live;
    uint32_t now = plat_ms();
    if (splash_until) {                  /* the boot screen a moment longer, the keys already playing */
        if ((int32_t)(now - splash_until) < 0) {
            if (!stopped)
                input();
            beam_lights(now);
            return;
        }
        splash_until = 0;
        screen_reset();
    }
    if (stopped) {
        beam_lights(now);
        draw_loading();
        ann_tick(now);
        return;
    }
    input();
    if ((aj_synth_voices_on(&synth) || aj.seq_on) && now - last_live >= 33u)   /* live meters, playhead: 30/s */
        aj.dirty = 1;
    if (aj.dirty) {
        last_live = now;
        aj.dirty = 0;
        draw();
    }
    ann_tick(now);
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "rom"))                /* a player's ROM: loaded, or the build's */
        *got = !stopped && !own_rom;
    else if (stopped)
        return 0;
    else if (!strcmp(what, "program"))
        *got = aj_program_number(aj.prog);
    else if (!strcmp(what, "param"))
        *got = aj.param + 1;
    else if (!strcmp(what, "value"))
        *got = aj_app_value(&aj, aj.param);
    else if (!strcmp(what, "page"))
        *got = aj.page;
    else if (!strcmp(what, "voices"))
        *got = aj_synth_voices_on(&synth);
    else
        return 0;
    return 1;
}
#endif
