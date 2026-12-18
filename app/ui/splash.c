/* Copyright (c) 2026 Conte Audio Lab */
/* The boot screen: the DCO-2 lettering from its outline, and the DCO's waves as the chip model makes them
 * (aj_wave_level). No bitmap: every pixel is computed when its band is drawn.
 *
 * The lettering is the owner's panel drawing (not published), traced
 * into polygons: the outline of each letter, and the O's counter, filled by the even-odd rule. */
#include "splash.h"

#include "aj_engine.h"
#include "aj_math.h"
#include "gfx.h"

#define C_BG RGB(7, 7, 9)
#define C_TOP RGB(246, 246, 250)  /* the lettering's metal, lighter at the top */
#define C_FOOT RGB(150, 152, 160)
#define C_WAVE RGB(232, 232, 236) /* the panel's waveform icons: white */
#define C_DIM RGB(78, 82, 94)
#define C_SUBTITLE RGB(204, 62, 54) /* a red and a blue, the 80s panel's accents, for the two lines of text */
#define C_LABEL RGB(72, 124, 206)
#define MAKER_Y 226               /* the maker's name, small, at the foot */

#define NPOLY 6
#define NVERT 150
static const uint8_t POLY_N[NPOLY] = {34, 29, 27, 19, 7, 34};
static const int16_t POLY_V[NVERT][2] = {   /* tenths of a pixel of the panel image's lettering */
    {112, 1}, {15, 2}, {2, 8}, {2, 121}, {8, 148}, {442, 149}, {505, 151}, {535, 159}, {572, 188}, {589, 225},
    {591, 418}, {578, 444}, {558, 464}, {518, 479}, {188, 482}, {181, 478}, {178, 465}, {178, 251}, {165, 246},
    {8, 247}, {1, 258}, {0, 615}, {5, 630}, {595, 630}, {665, 606}, {708, 574}, {745, 520}, {758, 475}, {766, 205},
    {757, 135}, {735, 95}, {705, 58}, {645, 17}, {575, 1},
    {1478, 1}, {1015, 5}, {958, 19}, {902, 59}, {872, 92}, {850, 128}, {841, 155}, {836, 201}, {841, 468},
    {862, 528}, {885, 561}, {955, 613}, {1012, 630}, {1518, 631}, {1521, 491}, {1515, 478}, {1088, 480},
    {1042, 455}, {1023, 431}, {1018, 415}, {1019, 228}, {1028, 201}, {1048, 177}, {1075, 158}, {1102, 151},
    {1508, 152}, {1517, 135}, {1515, 8}, {1508, 0},
    {2038, 1}, {1738, 8}, {1672, 39}, {1646, 61}, {1614, 105}, {1593, 151}, {1589, 178}, {1585, 368}, {1592, 468},
    {1613, 531}, {1648, 573}, {1688, 606}, {1725, 625}, {1772, 632}, {2255, 626}, {2313, 601}, {2353, 568},
    {2378, 534}, {2398, 488}, {2405, 438}, {2400, 185}, {2396, 151}, {2378, 105}, {2353, 71}, {2325, 46},
    {2255, 7}, {2202, 0},
    {1852, 151}, {1825, 157}, {1792, 181}, {1770, 208}, {1762, 238}, {1760, 405}, {1769, 428}, {1798, 464},
    {1825, 479}, {1845, 482}, {2138, 480}, {2178, 476}, {2207, 455}, {2225, 415}, {2232, 245}, {2219, 205},
    {2195, 176}, {2172, 162}, {2125, 153},
    {2482, 248}, {2476, 255}, {2478, 394}, {2782, 393}, {2794, 388}, {2798, 258}, {2792, 248},   /* - */
    {2885, 3}, {2880, 15}, {2880, 145}, {2885, 152}, {3392, 155}, {3412, 160}, {3428, 175}, {3435, 211},
    {3425, 234}, {3395, 245}, {2995, 243}, {2952, 248}, {2902, 269}, {2881, 295}, {2873, 321}, {2866, 611},
    {2871, 635}, {3629, 628}, {3632, 495}, {3625, 481}, {3045, 481}, {3032, 471}, {3037, 415}, {3045, 401},
    {3062, 395}, {3535, 385}, {3585, 362}, {3606, 335}, {3614, 308}, {3618, 108}, {3609, 65}, {3580, 28},
    {3552, 7}, {3528, 3},
};

static float bounds[NPOLY][4];
static float word[4];             /* the whole lettering's bounds */
static int ready;

static void prepare(void)
{
    int i, k, v = 0;
    word[0] = word[1] = 1e9f;
    word[2] = word[3] = -1e9f;
    for (i = 0; i < NPOLY; v += POLY_N[i], i++) {
        bounds[i][0] = bounds[i][1] = 1e9f;
        bounds[i][2] = bounds[i][3] = -1e9f;
        for (k = 0; k < POLY_N[i]; k++) {
            float x = POLY_V[v + k][0], y = POLY_V[v + k][1];
            bounds[i][0] = x < bounds[i][0] ? x : bounds[i][0];
            bounds[i][1] = y < bounds[i][1] ? y : bounds[i][1];
            bounds[i][2] = x > bounds[i][2] ? x : bounds[i][2];
            bounds[i][3] = y > bounds[i][3] ? y : bounds[i][3];
        }
        for (k = 0; k < 4; k++)
            word[k] = k < 2 ? (bounds[i][k] < word[k] ? bounds[i][k] : word[k])
                            : (bounds[i][k] > word[k] ? bounds[i][k] : word[k]);
    }
    ready = 1;
}

/* the polygons near (x, y): whether it is inside (even-odd) and its squared distance to the nearest edge */
static void probe(float x, float y, float reach, int *inside, float *dist2)
{
    int i, k, first = 0, in = 0;
    float best = 1e18f;
    for (i = 0; i < NPOLY; first += POLY_N[i], i++) {
        int n = POLY_N[i];
        if (x < bounds[i][0] - reach || x > bounds[i][2] + reach || y < bounds[i][1] - reach || y > bounds[i][3] + reach)
            continue;
        for (k = 0; k < n; k++) {
            float ax = POLY_V[first + k][0], ay = POLY_V[first + k][1];
            float bx = POLY_V[first + (k + 1) % n][0], by = POLY_V[first + (k + 1) % n][1];
            float dx = bx - ax, dy = by - ay, t, qx, qy, d;
            if ((ay > y) != (by > y) && x < ax + (y - ay) * dx / dy)
                in = !in;
            t = ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy);
            t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
            qx = ax + t * dx - x;
            qy = ay + t * dy - y;
            d = qx * qx + qy * qy;
            best = d < best ? d : best;
        }
    }
    *inside = in;
    *dist2 = best;
}

#define LOGO_W 216                /* px */
#define LOGO_CY 70                /* px: the lettering's centre */

static void logo(void)
{
    float k;
    int x, y, left, top, h;
    if (!ready)
        prepare();
    k = (word[2] - word[0]) / LOGO_W;                   /* units a pixel */
    h = (int)((word[3] - word[1]) / k) + 1;
    left = (GFX_W - LOGO_W) / 2;
    top = LOGO_CY - h / 2;
    for (y = top - 1; y <= top + h; y++) {
        uint16_t metal = gfx_mix(C_TOP, C_FOOT, (y - top) * 256 / h);
        if (!gfx_band_hits(y, 1))
            continue;
        for (x = left - 1; x <= left + LOGO_W; x++) {
            float u = word[0] + ((float)(x - left) + 0.5f) * k, v = word[1] + ((float)(y - top) + 0.5f) * k, d2, a;
            int in;
            probe(u, v, k, &in, &d2);
            a = aj_sqrtf(d2) / k;
            a = in ? 0.5f + a : 0.5f - a;
            a = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
            if (a > 0.0f)
                gfx_pixel(x, y, gfx_mix(C_BG, metal, (int)(a * 256.0f)));
        }
    }
}

/* the lettering small (the screens' header): its coverage computed once, then blended over bg */
#define MINI_W 64
#define MINI_HMAX 20
static uint8_t mini[MINI_HMAX][MINI_W];
static int mini_h;

void splash_logo(int x0, int y0, uint16_t bg)
{
    int x, y;
    if (!mini_h) {
        float k;
        if (!ready)
            prepare();
        k = (word[2] - word[0]) / MINI_W;
        mini_h = (int)((word[3] - word[1]) / k) + 1;
        mini_h = mini_h > MINI_HMAX ? MINI_HMAX : mini_h;
        for (y = 0; y < mini_h; y++)
            for (x = 0; x < MINI_W; x++) {
                float u = word[0] + ((float)x + 0.5f) * k, v = word[1] + ((float)y + 0.5f) * k, d2, a;
                int in;
                probe(u, v, k, &in, &d2);
                a = aj_sqrtf(d2) / k;
                a = in ? 0.5f + a : 0.5f - a;
                mini[y][x] = (uint8_t)(a < 0.0f ? 0 : a > 1.0f ? 255 : (int)(a * 255.0f));
            }
    }
    if (!gfx_band_hits(y0, mini_h))
        return;
    for (y = 0; y < mini_h; y++) {
        uint16_t metal = gfx_mix(C_TOP, C_FOOT, y * 256 / mini_h);
        for (x = 0; x < MINI_W; x++)
            if (mini[y][x])
                gfx_pixel(x0 + x, y0 + y, gfx_mix(bg, metal, mini[y][x]));
    }
}

#define CELL_W 24
#define CELL_H 18
#define CELL_GAP 4
#define WAVES_Y 150

/* one wave as the chip gives it: two periods (512 counts; the saw and the pulses repeat every 256), each column lit
 * from its lowest to its highest level (joined to the last) */
static void wave(uint8_t c00e, int x0, int y0)
{
    static aj_wave_t w;
    int c, prev = -1;
    aj_wave_set(&w, c00e, 1u << 4, 0x80);   /* 8', no sub nor noise, PW at the middle */
    for (c = 0; c < CELL_W; c++) {
        int j, lo = CELL_H, hi = -1, t;
        for (j = c * 512 / CELL_W; j < (c + 1) * 512 / CELL_W; j++) {
            int yy = (int)((1.0f - aj_wave_level(&w, (uint32_t)j)) * (CELL_H - 1) + 0.5f);
            lo = yy < lo ? yy : lo;
            hi = yy > hi ? yy : hi;
        }
        if (prev >= 0) {
            lo = prev < lo ? prev : lo;
            hi = prev > hi ? prev : hi;
        }
        prev = (int)((1.0f - aj_wave_level(&w, (uint32_t)((c + 1) * 512 / CELL_W - 1))) * (CELL_H - 1) + 0.5f);
        for (t = lo; t <= hi; t++)
            gfx_pixel(x0 + c, y0 + t, C_WAVE);
    }
}

static void waves(void)
{
    static const char *const NAME[8] = {"P1", "P2", "P3", "S1", "S2", "S3", "S4", "S5"};
    int i;
    const int span = 8 * CELL_W + 7 * CELL_GAP, x_first = (GFX_W - span) / 2;
    if (!gfx_band_hits(WAVES_Y, CELL_H + 14))
        return;
    for (i = 0; i < 8; i++) {
        int x0 = x_first + i * (CELL_W + CELL_GAP);
        wave((uint8_t)(i < 3 ? i + 1 : (i - 2) << 2), x0, WAVES_Y);   /* PULSE 1-3, SAWTOOTH 1-5 */
        gfx_text_center(x0 + CELL_W / 2, WAVES_Y + CELL_H + 4, NAME[i], C_LABEL, 1);
    }
}

void splash_draw(uint16_t *px, int y0, int h)
{
    gfx_band(px, y0, h);
    gfx_rect(0, y0, GFX_W, h, C_BG);
    logo();
    gfx_text_center(GFX_W / 2, LOGO_CY + 34, "SIX-VOICE DCO SYNTHESIZER", C_SUBTITLE, 1);
    waves();
    gfx_text_center(GFX_W / 2, MAKER_Y, "CONTE AUDIO LAB", C_DIM, 1);
}
