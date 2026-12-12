/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* KANAL: a mixer's channel strip as a Fune insert effect (docs/PLUGIN_SDK.md, Effects): a three-band EQ as on a DJ mixer
 * (LOW MID HIGH, each a kill at 0, 0 dB at 50, +6 dB at 100; the bands split at 250 Hz and 2.5 kHz) and after it a one-knob
 * DJ filter (FILT: 50 off, turned left a low-pass down to 50 Hz, right a high-pass up to 9 kHz) with its resonance (RES).
 * Every value at 50 leaves the sound as it is, bit for bit (the host starts an insert's values at 50); MuckeFM's Fune sets the
 * insert's MIX to 100 when KANAL is chosen (Fune patch 0005: an EQ mixed with its dry signal would comb).
 * Parameters (an insert keeps them 0 .. 100; set_param gets 0 .. 32767): 0 FILT, 1 LOW, 2 MID, 3 HIGH, 4 RES.
 * Integer only (the FM-1 has no FPU): Q15 coefficients from kanal_tables.h (tools/gen_kanal_tables.py), 32-bit products only,
 * no division. The bands: a Linkwitz-Riley crossover (24 dB an octave, as a DJ mixer's isolator) at 250 Hz and 2.5 kHz, the low
 * band through the upper split's allpass, so at 0 dB they add back to the input's level at every frequency (its phase turned;
 * all at 50, the EQ is left out altogether). The filters are TPT state-variable filters (Zavalishin), stable however fast a value turns. */
#include "kreisel_sdk.h"
#include "kreisel_effect.h"
#include "kanal_tables.h"

#define SH 8   /* the signal inside, Q15 << 8: headroom for the states, room under them for quiet tails */

typedef struct { int32_t ic1, ic2; } Svf;
typedef struct {
    Svf x[7], dj;   /* the crossover: x[0..2] split at 250 Hz, x[3..5] the rest at 2.5 kHz, x[6] the low's allpass at 2.5 kHz */
    int32_t g[3], gt[3];   /* the bands' gains now and wanted, Q14 (eased a block at a time) */
    uint8_t filt, res, flat, dj_on;
} Kanal;

/* x * c >> 15 for a Q15 coefficient c (-32767 .. 32767) in two 32-bit products (no 64-bit multiply: the FM-1's is out of line) */
static inline int32_t mq(int32_t x, int32_t c) { return (x >> 15) * c + (((x & 0x7FFF) * c) >> 15); }

/* one sample of a TPT SVF with coefficients a[3]; *lp, *bp out (hp = x - k bp - lp) */
static inline void svf_tick(Svf *f, const uint16_t *a, int32_t x, int32_t *lp, int32_t *bp)
{
    const int32_t v3 = x - f->ic2;
    const int32_t v1 = mq(f->ic1, a[0]) + mq(v3, a[1]);
    const int32_t v2 = f->ic2 + mq(f->ic1, a[1]) + mq(v3, a[2]);
    f->ic1 = 2 * v1 - f->ic1;
    f->ic2 = 2 * v2 - f->ic2;
    *lp = v2; *bp = v1;
}

/* the same with a[2] = g (a3 = g a2, two products: a crossover's a3 alone would be too coarse in Q15 at 250 Hz) */
static inline void xo_tick(Svf *f, const uint16_t *a, int32_t x, int32_t *lp, int32_t *bp)
{
    const int32_t v3 = x - f->ic2, t = mq(v3, a[1]);
    const int32_t v1 = mq(f->ic1, a[0]) + t;
    const int32_t v2 = f->ic2 + mq(f->ic1, a[1]) + mq(t, a[2]);
    f->ic1 = 2 * v1 - f->ic1;
    f->ic2 = 2 * v2 - f->ic2;
    *lp = v2; *bp = v1;
}
static int pct(int32_t v) { v = v < 0 ? 0 : v > 32767 ? 32767 : v; return (int)((v * 100 + 16384) >> 15); }   /* 0 .. 100 */

static void k_flat(Kanal *s) { s->flat = s->gt[0] == 16384 && s->gt[1] == 16384 && s->gt[2] == 16384 && s->g[0] == 16384 && s->g[1] == 16384 && s->g[2] == 16384; }

static void kanal_set(void *st, unsigned id, int32_t v)
{
    Kanal *s = (Kanal *)st;
    const int p = pct(v);
    switch (id) {
    case 0: {
        const int on = KANAL_DJ[p][0][1] != 0;
        if (on && !s->dj_on) s->dj.ic1 = s->dj.ic2 = 0;   /* (from off: from rest) */
        if (on && s->dj_on && (p < 50) != (s->filt < 50)) s->dj.ic1 = s->dj.ic2 = 0;   /* (low-pass to high-pass in one turn) */
        s->filt = (uint8_t)p; s->dj_on = (uint8_t)on;
        break;
    }
    case 1: case 2: case 3: s->gt[id - 1] = KANAL_GAIN[p]; k_flat(s); break;
    case 4: s->res = (uint8_t)((p * (KANAL_NRES - 1) + 50) / 100); break;
    default: break;
    }
}
static void kanal_reset(void *st)
{
    Kanal *s = (Kanal *)st;
    int i;
    for (i = 0; i < 7; i++) s->x[i].ic1 = s->x[i].ic2 = 0;
    s->dj.ic1 = s->dj.ic2 = 0;
    s->g[0] = s->gt[0]; s->g[1] = s->gt[1]; s->g[2] = s->gt[2];
    k_flat(s);
}
static void kanal_init(void *st, void *mem, uint32_t fs)
{
    Kanal *s = (Kanal *)st;
    (void)mem; (void)fs;
    s->gt[0] = s->gt[1] = s->gt[2] = 16384;
    s->filt = 50; s->res = 0; s->dj_on = 0;
    kanal_reset(st);
}
static void kanal_process(void *st, const int32_t *in, int32_t *out, unsigned n)
{
    Kanal *s = (Kanal *)st;
    unsigned i, b;
    int32_t g0, g1, g2;
    if (s->flat && !s->dj_on) { if (out != in) for (i = 0; i < n; i++) out[i] = in[i]; for (i = 0; i < 7; i++) s->x[i].ic1 = s->x[i].ic2 = 0; return; }
    for (b = 0; b < 3; b++) { const int32_t d = s->gt[b] - s->g[b]; s->g[b] += d > 4 || d < -4 ? d >> 2 : d; }   /* eased: ~3 blocks */
    g0 = s->g[0]; g1 = s->g[1]; g2 = s->g[2];
    {
        const uint16_t *dj = KANAL_DJ[s->filt][s->res];
        const int32_t kq = KANAL_K[s->res];
        const int hp = s->filt > 50, eq = !s->flat, djon = s->dj_on;
        for (i = 0; i < n; i++) {
            int32_t x = in[i], y, lp, bp;
            if (x > (1 << 22)) x = 1 << 22; else if (x < -(1 << 22)) x = -(1 << 22);   /* (a wild input: kept inside the headroom) */
            x <<= SH;
            y = x;
            if (eq) {   /* Linkwitz-Riley, 24 dB an octave: low + mid + high is the input through an allpass (flat) */
                int32_t a, h, low, rest, mid, high;
                xo_tick(&s->x[0], KANAL_XLO, x, &lp, &bp); h = x - 2 * mq(bp, KANAL_XK) - lp;
                xo_tick(&s->x[1], KANAL_XLO, lp, &low, &bp);
                xo_tick(&s->x[2], KANAL_XLO, h, &a, &bp); rest = h - 2 * mq(bp, KANAL_XK) - a;
                xo_tick(&s->x[3], KANAL_XHI, rest, &lp, &bp); h = rest - 2 * mq(bp, KANAL_XK) - lp;
                xo_tick(&s->x[4], KANAL_XHI, lp, &mid, &bp);
                xo_tick(&s->x[5], KANAL_XHI, h, &a, &bp); high = h - 2 * mq(bp, KANAL_XK) - a;
                xo_tick(&s->x[6], KANAL_XHI, low, &a, &bp); low = low - 4 * mq(bp, KANAL_XK);   /* (the low's allpass, as the rest's split turned it) */
                y = 2 * (mq(low, g0) + mq(mid, g1) + mq(high, g2));   /* (gains Q14) */
            }
            if (djon) {
                svf_tick(&s->dj, dj, y, &lp, &bp);
                y = hp ? y - 2 * mq(bp, kq) - lp : lp;
            }
            out[i] = y >> SH;
        }
    }
}
static size_t kanal_mem(uint32_t fs) { (void)fs; return 0; }

static const char *const NAMES[] = {"FILT", "LOW", "MID", "HIGH", "RES"};
static const KEffectDSP KANAL_DSP = {"KANAL", sizeof(Kanal), kanal_mem, 5, NAMES, kanal_init, kanal_process, kanal_reset, kanal_set};

static const KEngine KANAL_DESC = {
    .name = "KANL",
    .uid = K_UID('k', 'a', 'n', 'l'),
    .page_title = {"", "", ""},
    .edit = {
        {"FILT", KF_CENTER, 0, 100, 50, 0, 0},
        {"LOW", KF_CENTER, 0, 100, 50, 0, 0},
        {"MID", KF_CENTER, 0, 100, 50, 0, 0},
        {"HIGH", KF_CENTER, 0, 100, 50, 0, 0},
        {"RES", KF_PCT, 0, 100, 0, 0, 0},
    },
    .macro = {0, 1, 2, 3},
    .nparams = 5,
    .page2 = 4,
};

/* The insert's tables: FILT LOW MID HIGH on the knobs' row (the FM-1's K1 .. K4), under them the picture, RES and MIX */
#define KN(k, x, y, w, h) {K_W_KNOB, 0, k, x, y, w, h, 0}
static const KWidget SQUARE_W[] = {
    KN(0, 0, 0, 1, 2), KN(1, 1, 0, 1, 2), KN(2, 2, 0, 1, 2), KN(3, 3, 0, 1, 2),
    {K_W_PICTURE, K_ST_FLAT, 0, 0, 2, 2, 1, 0}, {K_W_VALUE, 0, 4, 2, 2, 1, 1, 0}, {K_W_VALUE, 0, K_WP_MIX, 3, 2, 1, 1, 0},
};
static const KWidget SMALL_W[] = {
    {K_W_PICTURE, K_ST_FLAT, 0, 0, 0, 2, 1, 0},
    {K_W_SLIDER, K_ST_FLAT, 0, 2, 0, 1, 1, 0}, {K_W_SLIDER, K_ST_FLAT, 1, 3, 0, 1, 1, 0}, {K_W_SLIDER, K_ST_FLAT, 2, 4, 0, 1, 1, 0},
    {K_W_SLIDER, K_ST_FLAT, 3, 5, 0, 1, 1, 0}, {K_W_SLIDER, K_ST_FLAT, 4, 6, 0, 1, 1, 0},
};
static const KWidget LARGE_W[] = {
    {K_W_PICTURE, K_ST_FLAT | K_ST_FRAME, 0, 0, 0, 5, 2, 0},
    KN(0, 0, 2, 1, 2), KN(1, 1, 2, 1, 2), KN(2, 2, 2, 1, 2), KN(3, 3, 2, 1, 2), KN(4, 4, 2, 1, 2),
};
static const KLayout LAYOUTS[] = {
    {K_SCR_SQUARE, K_LPAGE_FX, 4, 3, 7, SQUARE_W},
    {K_SCR_SMALL, K_LPAGE_FX, 7, 1, 6, SMALL_W},
    {K_SCR_LARGE, K_LPAGE_FX, 5, 4, 6, LARGE_W},
};

/* picture 0: the three bands as steps around the 0 dB line (a kill to the floor), the filter's slope at its side */
static void kanal_draw(const KDraw *g, int id, const int16_t *val, int n)
{
    const int mid = g->h / 2, amp = g->h / 2 - 2, col = g->lit ? K_COL_ACCENT : K_COL_MID, w3 = g->w / 3;
    int b, y[3];
    if (id != 0 || g->w < 12 || g->h < 6 || n < 4) return;
    g->line(g, 0, mid, g->w - 1, mid, K_COL_FAINT);
    for (b = 0; b < 3; b++) {
        const int v = val[1 + b] < 0 ? 0 : val[1 + b] > 100 ? 100 : val[1 + b];
        y[b] = v == 0 ? g->h - 1 : v < 50 ? mid + (50 - v) * amp / 50 : mid - (v - 50) * amp / 100;   /* (the cut deeper than the boost) */
        g->line(g, b * w3, y[b], b == 2 ? g->w - 1 : (b + 1) * w3 - 1, y[b], col);
        if (b) g->line(g, b * w3, y[b - 1], b * w3, y[b], col);
    }
    {
        const int f = val[0] < 0 ? 0 : val[0] > 100 ? 100 : val[0];
        if (f <= 46) { const int x = (f * (g->w - 1)) / 46; g->line(g, x, mid, g->w - 1, g->h - 1, K_COL_TEXT); }   /* a low-pass */
        else if (f >= 54) { const int x = ((f - 54) * (g->w - 1)) / 46; g->line(g, 0, g->h - 1, x, mid, K_COL_TEXT); }   /* a high-pass */
    }
}

static const KPluginExt KANAL_EXT = {sizeof(KPluginExt), K_PLUGIN_EXT_VERSION, 0, LAYOUTS,
                                     (uint8_t)(sizeof LAYOUTS / sizeof LAYOUTS[0]), kanal_draw, 0, 0, "Kanalzug"};
static const KPlugin KANAL = {sizeof(KPlugin), K_PLUGIN_ABI, 1, K_PLUG_EFFECT, &KANAL_DESC, &KANAL_DSP,
                              44100, sizeof(Kanal), 25, 0, 0, &KANAL_EXT};   /* (cost: ~90 32-bit products a sample with the EQ and the filter on, an estimate until measured; 0 when all at 50) */

KREISEL_PLUGIN_EXPORT const KPlugin *kreisel_plugin(void) { return &KANAL; }
