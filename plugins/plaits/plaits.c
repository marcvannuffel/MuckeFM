/* SPDX-License-Identifier: MIT
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM)
 * The drum models are integer ports of Mutable Instruments Plaits (plaits/dsp/drums: analog_bass_drum.h,
 * synthetic_bass_drum.h, analog_snare_drum.h, synthetic_snare_drum.h, hi_hat.h; plaits/dsp/fx/overdrive.h; stmlib's Svf,
 * OnePole, SoftClip), Copyright 2016 Emilie Gillet (emilie.o.gillet@gmail.com), MIT licence: plugins/plaits/LICENSE.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy,
 * modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software
 * is furnished to do so, subject to the following conditions: The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 * ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE. */
/* KIESEL: a drum kit after Mutable Instruments Plaits (MIT), as a Fune engine plugin that is a drum (docs/PLUGIN_SDK.md in Fune:
 * a synth whose descriptor says drum; K_PLUG_DRUM itself is the host's own kit, it carries no DSP). Eight lanes, each one of
 * Plaits' drum models at its own setting:
 *   BD analog bass drum   B2 synthetic bass drum   SD analog snare   S2 synthetic snare
 *   CH hi-hat, short      OH hi-hat, long (a CH hit closes it)   LT analog bass drum tuned up (a tom)   RS analog snare tuned up
 *   (a rim)
 * Each lane has its own TONE DCAY CHAR TUNE LVL (the host keeps a drum's first ten values a lane). TONE, DCAY and CHAR are
 * Plaits' TIMBRE, MORPH and HARMONICS; at 64 (their default) a lane plays its own setting (LANES below), 0 and 127 reach
 * Plaits' ends. TUNE moves the lane's note (+-24 semitones); the velocity is Plaits' ACCENT.
 *
 * Integer only (the FM-1 has no FPU and no divider): signals Q24 (1.0 = 2^24), coefficients Q28 / Q30; every exp, rational
 * curve and reciprocal seed is a table (tools/gen_kiesel_tables.py), reciprocals are refined by Newton steps, so nothing
 * divides, not even at the note. Each model runs Plaits' own loop at 44.1 kHz with its times kept in seconds (Plaits runs at
 * 48 kHz: its few per-sample constants are kept as they are, so those smoothers sit 9 % lower; see README.md).
 *
 * State: each lane is one Plaits voice, mono as on the module: its state lives in the part's memory (a slot a lane, KHostApi
 * part_mem); a new hit on a lane takes the lane's slot over from the voice that played it (that voice falls silent: the
 * resonators ring on into the new hit, as Plaits retriggers). The voice lives while its lane sounds (the amp hook holds the
 * host's envelope open, as Mutter does). */
#include <stddef.h>
#include "kreisel_sdk.h"
#include "plaits_tables.h"

enum { E_TONE, E_DCAY, E_CHAR, E_TUNE, E_LVL, E_DENS, E_N };   /* (DENS, MuckeFM: the lane's density, a hit's chance) */
enum { M_ABD, M_SBD, M_ASD, M_SSD, M_HH };
#define P(k) (t->p[P_E0 + (k)])
#define NLANE 8
#define ONE (1 << 24)            /* a signal's 1.0 */
#define Q30 (1 << 30)
#define F16(x) ((int32_t)((x) * 65536.0 + 0.5))                 /* constants only: folded by the compiler, no float reaches the code */
#define F24(x) ((int32_t)((x) * 16777216.0 + ((x) < 0 ? -0.5 : 0.5)))
#define F28(x) ((int32_t)((x) * 268435456.0 + 0.5))
#define F30(x) ((int32_t)((x) * 1073741824.0 + 0.5))
#define KS_QUIET 1700            /* -80 dB re 1.0 */
#define KS_QUIET_BLOCKS 48       /* quiet blocks in a row that end a lane (35 ms: past half a period of 15 Hz) */
#define KS_LIFE (FS * 12)        /* a lane ends after 12 s whatever it does */

/* ------------------------------------------------------------------------------------------------ integer helpers --- */
/* (x c) >> s for 16 <= s <= 32 (s a constant), from 32-bit products (no 64-bit multiply: on the FM-1 each is a call). Above
 * s = 24 the low halves' product is left out (an error under 2^(32 - s) LSB: 16 at Q28, 4 at Q30). Valid while the result fits */
static inline int32_t mq(int32_t x, int32_t c, int s)
{
    const int32_t xh = x >> 16, ch = c >> 16;
    const int32_t xl = (int32_t)((uint32_t)x & 0xFFFFu), cl = (int32_t)((uint32_t)c & 0xFFFFu);
    int32_t y = (int32_t)((uint32_t)(xh * ch) << (32 - s)) + ((xh * cl) >> (s - 16)) + ((xl * ch) >> (s - 16));
    if (s <= 24) y += (int32_t)(((uint32_t)xl * (uint32_t)cl) >> s);
    return y;
}
/* x c >> 16 for 0 <= c < 65536 (a gain or a smoother's coefficient, Q16): the host's two-product helper */
static inline int32_t mc(int32_t x, int32_t c) { return mulsh_32(x, (uint32_t)c, 16); }
/* mq(x, c, 24) for 0 <= c < 65536: the same bits from two products */
static inline int32_t lvl24(int32_t x, int32_t c) { return (((x >> 16) * c) >> 8) + (int32_t)((((uint32_t)x & 0xFFFFu) * (uint32_t)c) >> 24); }
static inline int32_t iabs(int32_t x) { return x < 0 ? -x : x; }

/* u / (1 + u), u >= 0 Q24 -> Q24 (table: 1/64 steps below 4, 1/4 steps to 68, then held) */
static inline int32_t sat(int32_t u)
{
    uint32_t i, f;
    const uint16_t *T;
    if (u < 4 * ONE) { i = (uint32_t)u >> 18; f = ((uint32_t)u >> 2) & 0xFFFFu; T = KS_SAT_A; }
    else {
        const uint32_t w = (uint32_t)(u - 4 * ONE);
        i = w >> 22; f = (w >> 6) & 0xFFFFu; T = KS_SAT_B;
        if (i > 255u) return (int32_t)T[256] << 8;
    }
    return ((int32_t)T[i] << 8) + (((int32_t)T[i + 1] - (int32_t)T[i]) * (int32_t)(f >> 8));
}
static inline int32_t ssat(int32_t x) { return x < 0 ? -sat(-x) : sat(x); }   /* x / (1 + |x|) */
/* stmlib SoftClip: x (27 + x^2) / (27 + 9 x^2), +-1 beyond +-3 (Q24) */
static inline int32_t softclip3(int32_t x)
{
    const int32_t a = iabs(x);
    int32_t y;
    if (a >= 3 * ONE) y = ONE;
    else {
        const uint32_t pos = (((uint32_t)a >> 10) * 21845u) >> 6;   /* the index Q16: |x| 256 / 3 */
        const uint32_t i = pos >> 16, f = (pos >> 1) & 0x7FFFu;
        y = ((int32_t)KS_SOFT[i] + ((((int32_t)KS_SOFT[i + 1] - (int32_t)KS_SOFT[i]) * (int32_t)f) >> 15)) << 9;
    }
    return x < 0 ? -y : y;
}
/* Plaits' analog BD diode: x, or below 0: 0.7 2x / (1 + |2x|) */
static inline int32_t diode(int32_t x) { return x >= 0 ? x : -mc(sat(-2 * x), F16(0.7)); }

/* x 2^oct (oct Q16 octaves, any sign), x < 2^29, saturated at 2^30 */
static int32_t exp2_mul(int32_t x, int32_t oct)
{
    const int32_t n = oct >> 16;
    const uint32_t fr = (uint32_t)oct & 0xFFFFu, i = fr >> 8, f = fr & 255u;
    const int32_t m = KS_EXP2[i] + (((KS_EXP2[i + 1] - KS_EXP2[i]) >> 8) * (int32_t)f);   /* 2^frac, Q29 */
    int32_t y = mq(x, m, 29);
    if (n >= 0) return n >= 30 || y > (Q30 >> n) ? Q30 : y << n;
    return n <= -31 ? 0 : y >> -n;
}
#define ST(s) mc((s), 5461)                   /* semitones -> octaves, both Q16: x / 12 */
/* 1 / x for x > 0 given in Q(sx), the result in Q(sr), saturated at 2^31 - 1: a table seed and two Newton steps, no divide */
static int32_t recip(int32_t x, int sx, int sr)
{
    int32_t n = 0, sh, y, e, k;
    uint32_t i, f;
    if (x <= 0) return 0x7FFFFFFF;
    while (x < (1 << 29)) { x <<= 1; n++; }
    while (x >= (1 << 30)) { x >>= 1; n--; }
    i = (uint32_t)(x - (1 << 29)) >> 23; f = ((uint32_t)x >> 7) & 0xFFFFu;   /* x in [2^29, 2^30): 1 .. 2, Q29 */
    y = KS_RECIP[i] + mq(KS_RECIP[i + 1] - KS_RECIP[i], (int32_t)f, 16);   /* 1 / m, Q30 */
    for (k = 0; k < 2; k++) { e = mq(x, y, 29); y += mq(y, Q30 - e, 30); }
    sh = n + sx + sr - 59;
    if (sh >= 0) return sh >= 31 || y > (0x7FFFFFFF >> sh) ? 0x7FFFFFFF : y << sh;
    return sh <= -31 ? 0 : y >> -sh;
}
/* a 0 .. 1 value (Q16) from a knob: 0 -> 0, 64 -> the lane's base, 127 -> 1 */
static int32_t knob(int32_t k, int32_t base)
{
    k = clamp(k, 0, 127);
    if (k <= 64) return (base * k) >> 6;
    return base + ((((65536 - base) >> 4) * (k - 64) * 1040) >> 12);   /* (k - 64) / 63: 1040 / 65536 */
}
static inline int32_t lim16(int32_t x) { return clamp(x, 0, 65535); }   /* (a Q16 value of 1.0 as a coefficient: one LSB short) */
/* stmlib's tan approximations of pi f, f Q30 normalized (<= 0.5) -> Q28: x (1 + x^2 (a + x^2 (b ...))), x = pi f (Q28) */
static int32_t tan_dirty(int32_t f)
{
    const int32_t x = mq(f, F28(3.14159265358979), 30), x2 = mq(x, x, 28);
    return x + mq(x, mq(x2, F28(0.3736), 28), 28);
}
static int32_t tan_fast(int32_t f)
{
    const int32_t x = mq(f, F28(3.14159265358979), 30), x2 = mq(x, x, 28);
    return x + mq(x, mq(x2, F28(0.3260) + mq(x2, F28(0.1823), 28), 28), 28);
}
static int32_t tan_acc(int32_t f)
{
    const int32_t x = mq(f, F28(3.14159265358979), 30), x2 = mq(x, x, 28);
    int32_t p = F28(9.5168091e-03);
    p = F28(2.900525e-03) + mq(p, x2, 28);
    p = F28(5.33740603e-02) + mq(p, x2, 28);
    p = F28(1.333923995e-01) + mq(p, x2, 28);
    p = F28(3.333314036e-01) + mq(p, x2, 28);
    return x + mq(x, mq(x2, p, 28), 28);
}

/* ------------------------------------------------------------------------------------------- stmlib's filters --- */
typedef struct { int32_t g, rg, h, s1, s2; } Svf;      /* g, r + g Q28; h = 1 / (1 + r g + g^2) Q30; the state Q24 */
/* g Q28, r = 1 / resonance Q28 */
static void svf_set(Svf *s, int32_t g, int32_t r)
{
    s->g = g;
    s->rg = r + g;
    s->h = recip((1 << 24) + mq(r, g, 32) + mq(g, g, 32), 24, 30);   /* (1 + r g + g^2 in Q24: up to ~30 near Nyquist) */
}
/* one sample: the band-pass out, *lp the low-pass (and the high-pass: hp) */
static inline int32_t svf_tick(Svf *s, int32_t in, int32_t *lp, int32_t *hp)
{
    const int32_t h = mq(in - mq(s->s1, s->rg, 28) - s->s2, s->h, 30);
    const int32_t gh = mq(h, s->g, 28), bp = gh + s->s1;
    const int32_t gb = mq(bp, s->g, 28), l = gb + s->s2;
    s->s1 = gh + bp;
    s->s2 = gb + l;
    *lp = l; *hp = h;
    return bp;
}
/* the same on local copies (the loops keep a filter's coefficients and state in registers: through the struct, every store to the
 * output would make the compiler load them again): F names the locals F##g F##rg F##h F##s1 F##s2 */
#define SVF_LOCAL(F, S) int32_t F##g = (S).g, F##rg = (S).rg, F##h = (S).h, F##s1 = (S).s1, F##s2 = (S).s2
#define SVF_STORE(F, S) ((S).s1 = F##s1, (S).s2 = F##s2)
#define SVF_TICK(F, in, bp, lp, hp) do {                                                         \
        const int32_t h_ = mq((in) - mq(F##s1, F##rg, 28) - F##s2, F##h, 30), gh_ = mq(h_, F##g, 28); \
        int32_t gb_;                                                                            \
        (bp) = gh_ + F##s1; F##s1 = gh_ + (bp);                                                 \
        gb_ = mq((bp), F##g, 28); (lp) = gb_ + F##s2; F##s2 = gb_ + (lp); (hp) = h_;             \
    } while (0)
/* a filter over a block, in place: its band-pass, low-pass or high-pass out. The render loops run in short passes over the block
 * (a filter alone, what feeds it, what shapes it) and not all in one: a filter's coefficients fill half of the FM-1's registers,
 * and a loop with two of them kept most of its values on the stack, loading and storing them every sample. The same sound
 * bit for bit (tools/check/kiesel_same.sh) */
#define SVF_PASS(NAME, OUT)                                                                       \
    static __attribute__((noinline)) void NAME(Svf *m, int32_t *y, uint32_t n)                    \
    {                                                                                             \
        int32_t bp, lp, hp;                                                                       \
        SVF_LOCAL(f, *m);                                                                         \
        do { SVF_TICK(f, *y, bp, lp, hp); *y++ = OUT; } while (--n);                              \
        SVF_STORE(f, *m);                                                                         \
        (void)bp; (void)lp; (void)hp;                                                             \
    }
SVF_PASS(svf_bp, bp)
SVF_PASS(svf_lp, lp)
SVF_PASS(svf_hp, hp)
/* the block's peak */
static inline int32_t peak_of(const int32_t *y, uint32_t n)
{
    int32_t pk = 0;
    do { const int32_t x = iabs(*y++); if (x > pk) pk = x; } while (--n);
    return pk;
}
/* stmlib OnePole (trapezoidal), in its one-product form: v = (x - s) G, G = g / (1 + g); lp = v + s; s = lp + v (the same filter) */
typedef struct { int32_t G, s; } OnePole;              /* G Q30 */
static void op_set(OnePole *o, int32_t g) { o->G = mq(g, recip((1 << 28) + g, 28, 30), 28); }
static inline int32_t rnd24(uint32_t *st) { *st = *st * 1664525u + 1013904223u; return (int32_t)(*st >> 8); }   /* stmlib Random: [0, 1) */
/* a one-pole smoother (Plaits' ONE_POLE): y += c (x - y), c Q16 */
#define ONE_POLE(y, x, c) ((y) += mc((x) - (y), (c)))

/* ------------------------------------------------------------------------------------------------ the models --- */
/* Where the loops save time against a plain port (the FM-1 has some 200 instructions a sample and voice): an envelope that only
 * decays is worked out once a block (k^32) and ramped across it; a part of a model that has fallen silent (the trigger pulse,
 * the click and its noise, an FM sweep, the snare's noise) is no longer computed; the analog bass drum's resonator follows its
 * pitch every sample during the attack and every fourth sample after. Gains and smoothers are 16-bit coefficients (mx, mc),
 * the filters' coefficients 28 / 30-bit (mq). */
static inline int32_t mx(int32_t x, int32_t c, int sh) { return mulsh_32(x, (uint32_t)c, sh); }   /* x c >> sh, 0 <= c < 2^(32 - sh) */
/* the step a sample from a to b over a block (CTL = 32), rounded toward 0: a decaying envelope never passes its end (nor 0) */
static inline int32_t ramp(int32_t a, int32_t b) { return b >= a ? (b - a) >> 5 : -((a - b) >> 5); }
/* k^32 (Q30): an envelope's factor over a block */
static int32_t pow32(int32_t k) { int i; for (i = 0; i < 5; i++) k = mq(k, k, 30); return k; }
#define QUIET_IN 64              /* (Q24) under this a decaying part is taken as gone (-108 dB) */

typedef struct {   /* AnalogBassDrum + the engine's Overdrive */
    int32_t f0, q8, scale, afm, sfm, leak, tonef, pre, post, height, rdec;
    int32_t att, cnt, prem, fmrem, pulse, pulse_lp, fm_lp, retrig, lp_out, tone_lp, r, h;
    Svf res;
} Abd;
typedef struct {   /* SyntheticBassDrum */
    uint32_t inc0, phase;
    int32_t dirt, clean, fmdec, bdec, tdec, fmamt, tonef, tlevel, tr, fmon;
    int32_t pnoise, fm, fm_lp, benv, benv_lp, tenv, tenv_lp, bpw, fmpw, tone_lp, clp, chp, nlp, nhp;
    Svf click;
} Sbd;
typedef struct {   /* AnalogSnareDrum */
    int32_t nmodes, gain[5], lg0, lg1, ndec32, shellg, height;
    int32_t att, prem, pulse, pulse_lp, ne;
    Svf mode[5], noise;
} Asd;
typedef struct {   /* SyntheticSnareDrum */
    int32_t f0, ddec32, ddec16, sdec32, fmdec32, fma4, rna, rn, dlvl, slvl;
    int32_t p0, p1, damp, samp, fm, hold;
    OnePole drum_lp, snare_hp;
    Svf snare_lp;
} Ssd;
typedef struct {   /* HiHat<SquareNoise, SwingVCA, true, false> */
    uint32_t inc[6], ph[6], nf, nclk;
    int32_t edec32, noisy, env, nsample;
    Svf color, hpf;
} Hh;
typedef struct {
    const voice_t *owner;   /* the voice that plays the lane now (0: none) */
    uint32_t age, rng;
    int32_t lvl;            /* LVL, Q15 */
    uint8_t model, alive, quiet, choke;
    int32_t f0, tone, decay, harm, acc;   /* (MuckeFM) the hit's start, kept: the first block starts it again with the host's modulation */
    union { Abd abd; Sbd sbd; Asd asd; Ssd ssd; Hh hh; } u;
} Slot;
typedef struct { Slot lane[NLANE]; } Part;
typedef char ks_part_fits[sizeof(Part) <= K_PART_MEM ? 1 : -1];   /* (the part's memory holds all eight lanes) */

/* each lane: its model, its note (its pitch: Plaits' FREQUENCY) and Plaits' TIMBRE MORPH HARMONICS at 64 (Q16) */
static const struct { uint8_t model, note; uint16_t tone, decay, harm; } LANES[NLANE] = {
    {M_ABD, 32, F16(0.45), F16(0.55), F16(0.35)},   /* BD */
    {M_SBD, 33, F16(0.50), F16(0.50), F16(0.30)},   /* B2 */
    {M_ASD, 55, F16(0.45), F16(0.45), F16(0.55)},   /* SD */
    {M_SSD, 55, F16(0.35), F16(0.40), F16(0.60)},   /* S2 */
    {M_HH, 56, F16(0.65), F16(0.25), F16(0.25)},    /* CH */
    {M_HH, 56, F16(0.65), F16(0.65), F16(0.25)},    /* OH */
    {M_ABD, 45, F16(0.40), F16(0.60), F16(0.20)},   /* LT */
    {M_ASD, 70, F16(0.90), F16(0.15), F16(0.15)},   /* RS */
};
#define LANE_CH 4
#define LANE_OH 5
/* the note each lane is played with (KPlugin.lane_notes): General MIDI's. Fune's host gives a drum's voices lanes and looks the
 * lane's note up (k_plugin_lane_note); lane_of() takes a lane number (0 .. 7) too. (fune-plugin-check played the notes, not the
 * lanes, on the drum track and was silent with these: fixed in MuckeFM's Fune patch 0004) */
static const uint8_t GM_NOTES[NLANE] = {36, 35, 38, 40, 42, 46, 45, 37};
#define LANE_NOTES GM_NOTES

/* ---- analog bass drum: a pulse into a resonant band-pass (its pitch swept by the attack and by its own output), a tone low-pass,
 * the engine's overdrive */
#define ABD_PULSE 44                          /* 1 ms */
#define ABD_FMPULSE 264                       /* 6 ms */
#define ABD_PDEC F16(1.0 - 1.0 / (0.2e-3 * 44100.0))
#define ABD_PF F16(1.0 / (0.1e-3 * 44100.0))
static void abd_start(Abd *a, int32_t f0, int32_t tone, int32_t decay, int32_t harm, int32_t acc)
{
    const int32_t afm = harm >= 16384 ? 65536 : harm * 4;                              /* min(4 h, 1) */
    const int32_t sfm = clamp(harm * 4 - 65536, 0, 65536);                              /* clamp(4 h - 1) */
    int32_t drive = clamp(harm * 2 - 65536, 0, 65536), d2, pa, pb, ds, pre, post, tf;
    a->f0 = f0;
    a->q8 = exp2_mul(1500 << 8, ST(decay * 80));                                         /* q = 1500 2^(decay 80 / 12), Q8 */
    a->scale = recip(mq(f0, F30(1000.0 / 1024.0), 30), 20, 14);                          /* 0.001 / f0 (1000 f0 in Q20), Q14 */
    a->afm = mq(afm, F28(1.7), 16);                                                       /* 1.7 attack_fm_amount, Q28 */
    a->sfm = mc(sfm, F16(0.08));                                                          /* 0.08 self_fm_amount, Q16 */
    a->leak = mc(tone + F16(0.25), F16(0.08));                                            /* 0.08 (tone + 0.25), Q16 */
    tf = exp2_mul(f0, tone * 9);                                                          /* 4 f0 2^(tone 108 / 12) (Q28), <= 1 */
    a->tonef = tf >= (1 << 28) ? 65535 : lim16(tf >> 12);
    a->rdec = F16(1.0 - 1.0 / (0.05 * 44100.0));
    /* the engine's Overdrive(0.5 + 0.5 drive), drive = max(2 h - 1, 0) max(1 - 16 f0, 0) */
    drive = mc(drive, lim16(65536 - 16 * (f0 >> 14)));
    drive = 32768 + (drive >> 1);
    d2 = mc(drive, lim16(drive));
    pa = drive >> 1;
    pb = mc(mc(d2, lim16(d2)), lim16(drive)) * 24;                                        /* 24 drive^5 */
    pre = (pa + mq(pb - pa, d2, 16)) << 8;                                                /* Q24 */
    ds = 2 * drive - mc(drive, lim16(drive));                                             /* drive (2 - drive) */
    post = recip(softclip3((F16(0.33) + mq((pre >> 8) - F16(0.33), ds, 16)) << 8), 24, 24);
    a->pre = pre >> 12;                                                                   /* Q12 (<= 24) */
    a->post = post >> 10;                                                                 /* Q14 (<= 3) */
    a->height = ONE * 3 + mc(7 * ONE, lim16(acc));
    a->prem = ABD_PULSE; a->fmrem = ABD_FMPULSE;
    a->lp_out = 0;
    a->att = 1; a->cnt = 0;
    a->res.g = tan_dirty(f0);                                                             /* the resonator at f0 (it follows f) */
    a->r = recip((1 << 15) + mq(f0, a->q8, 23), 15, 30);                                  /* r = 1 / (1 + q f) */
    svf_set(&a->res, a->res.g, a->r >> 2);
    a->h = a->res.h;
}
/* the resonator follows f (Q30): g (tan, dirty); r = 1 / (1 + q f) and h = 1 / (1 + r g + g^2) by one Newton step from the last */
static __attribute__((noinline, cold)) void abd_leapt(Abd *a, int32_t f) { a->r = recip((1 << 15) + mq(f, a->q8, 23), 15, 30); }   /* (f leapt: one step would lead away from it) */
static inline __attribute__((always_inline)) void abd_follow(Abd *a, int32_t f)
{
    const int32_t g = tan_dirty(clamp(f, 0, F30(0.4)));
    int32_t e = mq((1 << 15) + mq(f, a->q8, 23), a->r, 16) << 1;
    if ((uint32_t)e > 0x60000000u) abd_leapt(a, f);
    else a->r += mq(a->r, Q30 - e, 30);
    e = mq((1 << 28) + mq(a->r, g, 30) + mq(g, g, 28), a->h, 28);
    a->h += mq(a->h, Q30 - e, 30);
    a->res.g = g; a->res.rg = g + (a->r >> 2); a->res.h = a->h;
}
static inline int32_t abd_out(Abd *a, int32_t pulse, int32_t bp)   /* the tone low-pass, the overdrive */
{
    a->tone_lp += mc(mc(pulse, a->leak) + bp - a->tone_lp, a->tonef);
    return mx(softclip3(mx(a->tone_lp, a->pre, 12)), a->post, 14);
}
static int32_t abd_render(Abd *a, int32_t *y, uint32_t n)
{
    uint32_t i;
    int32_t pk = 0, x, lp, hp, bp;
    if (a->att) {   /* the attack: the trigger pulse, the FM pulse (the resonator follows f every sample) */
        for (i = 0; i < n; i++) {
            int32_t pulse, fmp = 0, punch;
            if (a->prem) { a->prem--; pulse = a->prem ? a->height : a->height - ONE; a->pulse = pulse; }
            else { a->pulse = mc(a->pulse, ABD_PDEC); pulse = a->pulse; }
            a->pulse_lp += mc(pulse - a->pulse_lp, ABD_PF);
            pulse = diode((pulse - a->pulse_lp) + mc(pulse, F16(0.044)));
            if (a->fmrem) { a->fmrem--; fmp = ONE; a->retrig = a->fmrem ? 0 : F24(-0.8); }
            else a->retrig = mc(a->retrig, a->rdec);
            a->fm_lp += mc(fmp - a->fm_lp, ABD_PF);
            punch = F24(0.7) + diode(10 * a->lp_out - ONE);
            abd_follow(a, a->f0 + mq(a->f0, mq(a->fm_lp, a->afm, 28) + mc(punch, a->sfm), 24));
            bp = svf_tick(&a->res, mx(pulse - mc(a->retrig, F16(0.2)), a->scale, 14), &lp, &hp);
            a->lp_out = lp;
            y[i] = x = abd_out(a, pulse, bp);
            x = iabs(x); if (x > pk) pk = x;
        }
        if (!a->prem && !a->fmrem && iabs(a->pulse) < QUIET_IN && iabs(a->pulse_lp) < QUIET_IN && iabs(a->fm_lp) < QUIET_IN) a->att = 0;
        return pk;
    }
    {   /* the ring: the resonator excited by the retrigger pulse's tail, its pitch moved by its own output (every 4th sample) */
        const int32_t sc = a->scale, rdec = a->rdec, sfm = a->sfm;
        int32_t retrig = a->retrig, cnt = a->cnt;
        SVF_LOCAL(r, a->res);
        lp = a->lp_out;
        for (i = 0; i < n;) {
            uint32_t e = n;
            if (sfm) {
                if (!(cnt & 3)) {
                    abd_follow(a, a->f0 + mq(a->f0, mc(F24(0.7) + diode(10 * lp - ONE), sfm), 24));
                    rg = a->res.g; rrg = a->res.rg; rh = a->res.h;
                }
                e = i + 4u - ((uint32_t)cnt & 3u);   /* (to the next one) */
                if (e > n) e = n;
                cnt += (int32_t)(e - i);
            }
            for (; i < e; i++) {
                retrig = mc(retrig, rdec);
                SVF_TICK(r, -mx(mc(retrig, F16(0.2)), sc, 14), bp, lp, hp);
                y[i] = bp;
            }
        }
        SVF_STORE(r, a->res);
        a->retrig = retrig; a->cnt = cnt; a->lp_out = lp;
    }
    {   /* the tone low-pass, the overdrive */
        const int32_t tonef = a->tonef, pre = a->pre, post = a->post;
        int32_t tone_lp = a->tone_lp;
        for (i = 0; i < n; i++) {
            tone_lp += mc(y[i] - tone_lp, tonef);
            y[i] = x = mx(softclip3(mx(tone_lp, pre, 12)), post, 14);
            x = iabs(x); if (x > pk) pk = x;
        }
        a->tone_lp = tone_lp;
    }
    return pk;
}

/* ---- synthetic bass drum: a distorted sine swept down by an FM envelope, a click and a burst of noise, a transistor VCA */
static void sbd_start(Sbd *s, int32_t f0, int32_t tone, int32_t decay, int32_t harm, int32_t acc)
{
    const int32_t d2 = mc(decay, lim16(decay));                                           /* (Render squares its decay) */
    const int32_t dirt0 = F16(0.4) - mc(d2, F16(0.25));                                   /* the engine: 0.4 - 0.25 morph^2 */
    const int32_t fma = harm >= 32768 ? 65536 : harm * 2, fmd = clamp(harm * 2 - 65536, 0, 65536);
    const int32_t fmd2 = mc(fmd, lim16(fmd));
    const int32_t base = F16(0.008 * 44100.0);
    int32_t tf;
    s->inc0 = (uint32_t)clamp(f0, 0, F30(0.0625)) << 2;
    s->dirt = mc(dirt0, lim16(65536 - 8 * (f0 >> 14)));                                   /* dirtiness max(1 - 8 f0, 0) */
    s->clean = lim16(65536 - s->dirt);
    s->fmdec = Q30 - recip(base + mq(base, 4 * fmd2, 16), 16, 30);                        /* 1 - 1 / (0.008 (1 + 4 fmd) fs) */
    s->bdec = Q30 - exp2_mul(F30(1.0 / (0.02 * 44100.0)), -(d2 * 5));                     /* 1 - 2^(-decay 60 / 12) / (0.02 fs) */
    s->tdec = F30(1.0 - 1.0 / (0.005 * 44100.0));
    s->fmamt = mq(fma, F28(3.5), 16);                                                     /* 3.5 fm_envelope_amount, Q28 */
    tf = exp2_mul(f0, tone * 9);
    s->tonef = tf >= (1 << 28) ? 65535 : lim16(tf >> 12);
    s->tlevel = lim16(tone);
    s->fm = ONE;
    s->benv = s->tenv = F24(0.3) + mc(F24(0.7), lim16(acc));
    s->bpw = 44; s->fmpw = 57;                                                            /* 1 ms, 1.3 ms */
    s->tr = 1; s->fmon = 1;
    svf_set(&s->click, tan_fast(F30(5000.0 / 44100.0)), F28(0.5));
}
static int32_t sbd_render(Sbd *s, uint32_t *rng, int32_t *y, uint32_t n)
{
    uint32_t i;
    int32_t pk = 0, x, nz[CTL];
    const int32_t bpw0 = s->bpw, tr = s->tr;
    {   /* the phase with its noise; the FM sweep; the transient's own noise (nz) from the same generator */
        uint32_t r = *rng, phase = s->phase;
        int32_t pnoise = s->pnoise;
        const int32_t dirt = s->dirt;
        for (i = 0; i < n; i++) {
            r = r * 1664525u + 1013904223u;
            pnoise += mc((int32_t)(r >> 8) - (ONE >> 1) - pnoise, F16(0.002));
            if (s->fmpw) { s->fmpw--; phase = 0x40000000u; }
            else if (s->fmon) {   /* f0 (1 + 3.5 amount fm) */
                uint32_t inc;
                s->fm = mq(s->fm, s->fmdec, 30);
                inc = (uint32_t)mq((int32_t)(s->inc0 >> 1), ONE + mq(s->fm_lp, s->fmamt, 28), 24) << 1;
                phase += inc > 0x80000000u ? 0x80000000u : inc;
                s->fm_lp += mc(s->fm - s->fm_lp, F16(0.1));
            } else phase += s->inc0;
            y[i] = (int32_t)(phase + ((uint32_t)mc(pnoise, dirt) << 8));
            if (tr) { r = r * 1664525u + 1013904223u; nz[i] = (int32_t)(r >> 8); }
        }
        *rng = r; s->phase = phase; s->pnoise = pnoise;
    }
    {   /* the body: DistortedSine(phase, dirtiness) into TransistorVCA(body, gain): 3 s / (2 + |s|) + 0.3 gain, s = (body - 0.6) gain */
        const int32_t clean = s->clean, bdec = s->bdec;
        int32_t benv = s->benv, benv_lp = s->benv_lp, bpw = bpw0;
        for (i = 0; i < n; i++) {
            const uint32_t ph = (uint32_t)y[i], p24 = ph >> 8;
            const int32_t tri = (int32_t)(p24 < 0x800000u ? p24 : 0x1000000u - p24);           /* the half period, Q24 */
            const int32_t j = tri >> 15, f = (tri >> 5) & 1023;                                 /* 2 t / (1 + |t|), t = 4 q - 1 (a table) */
            const int32_t sine = (KS_DS_BD[j] << 10) + (KS_DS_BD[j + (j < 256)] - KS_DS_BD[j]) * f;
            const int32_t body = sine + mc((sine_i(ph + 0xC0000000u) << 9) - sine, clean);
            if (bpw) bpw--;
            else benv = mq(benv, bdec, 30);
            benv_lp += mc(benv - benv_lp, F16(0.1));
            x = mx(body - F24(0.6), benv_lp >> 9, 15);
            y[i] = -(3 * ssat(x >> 1) + mc(benv_lp, F16(0.3)));
        }
        s->benv = benv; s->benv_lp = benv_lp; s->bpw = bpw;
    }
    if (tr) {   /* the click and the noise, under the transient's envelope */
        int32_t lp = 0, hp, bp, bpw = bpw0;
        SVF_LOCAL(c, s->click);
        for (i = 0; i < n; i++) {
            int32_t err;
            if (bpw) bpw--;
            else s->tenv = mq(s->tenv, s->tdec, 30);
            err = (bpw ? 0 : ONE) - s->clp;
            s->clp += err > 0 ? err >> 1 : mc(err, F16(0.1));
            s->chp += mc(s->clp - s->chp, F16(0.04));
            SVF_TICK(c, s->clp - s->chp, bp, lp, hp);
            s->nlp += mc(nz[i] - s->nlp, F16(0.05));
            s->nhp += mc(s->nlp - s->nhp, F16(0.005));
            s->tenv_lp += mc(s->tenv - s->tenv_lp, F16(0.1));
            y[i] -= mc(mx(lp + s->nlp - s->nhp, s->tenv_lp >> 9, 15), s->tlevel);
        }
        SVF_STORE(c, s->click);
        (void)bp; (void)hp;
    }
    {
        const int32_t tonef = s->tonef;
        int32_t tone_lp = s->tone_lp;
        for (i = 0; i < n; i++) {
            tone_lp += mc(y[i] - tone_lp, tonef);
            y[i] = tone_lp;
            x = iabs(tone_lp); if (x > pk) pk = x;
        }
        s->tone_lp = tone_lp;
    }
    if (s->tr && !s->bpw && s->tenv < QUIET_IN && s->tenv_lp < QUIET_IN) s->tr = 0;
    if (s->fmon && !s->fmpw && (mq(s->fm, s->fmamt, 28) >> 4) < 4 && (mq(s->fm_lp, s->fmamt, 28) >> 4) < 4) s->fmon = 0;   /* (the sweep under 2^-22) */
    return pk;
}

/* ---- analog snare: a pulse into two (808) to five resonant modes, a soft clip; half-wave noise through a band-pass */
static const int32_t ASD_RATIO[5] = {F28(1.00), F28(2.00), F28(3.18), F28(4.16), F28(5.62)};
#define ASD_PDEC F16(1.0 - 1.0 / (0.1e-3 * 44100.0))
static void asd_start(Asd *s, int32_t f0, int32_t tone, int32_t decay, int32_t snappy, int32_t acc)
{
    const int32_t dxt = mq(decay, 65536 + mq(decay, decay - 65536, 16), 16);                /* decay (1 + decay (decay - 1)) */
    const int32_t q8 = exp2_mul(2000 << 8, dxt * 7);                                      /* q = 2000 2^(dxt 84 / 12), Q8 */
    const int32_t leak = mc(2 * snappy - mc(snappy, lim16(snappy)), F16(0.1));            /* 0.1 snappy (2 - snappy) */
    const int32_t sn = clamp(snappy + mc(snappy, F16(0.1)) - F16(0.05), 0, 65536);        /* then snappy = clamp(1.1 snappy - 0.05) */
    int32_t i, g[5], fn;
    /* the noise's decay: 1 - 0.0017 2^(-decay (50 + 10 snappy) / 12) (with the snappy as it came), over a block */
    s->ndec32 = pow32(Q30 - exp2_mul(F30(0.0017), -ST(mq(decay, (50 << 16) + 10 * snappy, 16))));
    s->ne = sn << 10;                                                                     /* the noise's envelope 2 x 2 snappy, Q24 */
    s->shellg = lim16(65536 - sn);
    if (tone < 43691) {   /* 808: two modes */
        const int32_t tt = tone + (tone >> 1), u = 65536 - tt;
        g[0] = F16(1.5) + ((mc(u, lim16(u)) * 9) >> 1);
        g[1] = 2 * tt + F16(0.15);
        g[2] = g[3] = g[4] = 0;
    } else {             /* "what the 808 could have been if there were extra modes" */
        int32_t tt = (tone - 43691) * 3;
        g[0] = F16(1.5) - (tt >> 1);
        g[1] = F16(2.15) - mc(tt, F16(0.7));
        for (i = 2; i < 5; i++) { g[i] = tt; tt = mc(tt, lim16(tt)); }
    }
    s->nmodes = 2;
    for (i = 0; i < 5; i++) { s->gain[i] = g[i] >> 4; if (g[i] >= 16 && i >= 2) s->nmodes = i + 1; }   /* Q12 */
    s->lg0 = mc(g[0], leak) >> 4;
    s->lg1 = mc(g[1] + g[2] + g[3] + g[4], leak) >> 4;
    for (i = 0; i < 5; i++) {
        const int32_t f = clamp(mq(f0 >> 2, ASD_RATIO[i], 28), 0, F28(0.499)) << 2;           /* min(f0 ratio, 0.499) */
        const int32_t qf = mq(clamp(f, 0, F30(0.25)), i ? q8 >> 2 : q8, 23);               /* q f, Q15 */
        svf_set(&s->mode[i], tan_fast(f), recip((1 << 15) + qf, 15, 28));                 /* resonance 1 + q f */
    }
    fn = f0 > F30(0.499 / 16.0) ? F30(0.499) : f0 * 16;
    svf_set(&s->noise, tan_fast(fn), recip((1 << 28) + mq(fn, F28(1.5), 30), 28, 28));     /* resonance 1 + 1.5 f */
    s->height = ONE * 3 + mc(7 * ONE, lim16(acc));
    s->prem = ABD_PULSE;
    s->att = 1;
}
/* a mode: its band-pass x gain (Q12) added into acc over the block; in: its excitation (0: none) */
static void asd_mode(Svf *m, const int32_t *in, int32_t gain, int32_t *acc, uint32_t n)
{
    uint32_t i;
    int32_t bp, lp, hp;
    SVF_LOCAL(f, *m);
    if (in) for (i = 0; i < n; i++) { SVF_TICK(f, in[i], bp, lp, hp); acc[i] += mx(bp, gain, 12); }
    else for (i = 0; i < n; i++) { SVF_TICK(f, 0, bp, lp, hp); acc[i] += mx(bp, gain, 12); }
    SVF_STORE(f, *m);
    (void)lp; (void)hp;
}
static int32_t asd_render(Asd *s, uint32_t *rng, int32_t *y, uint32_t n)
{
    uint32_t i;
    int32_t pk = 0, k, x, e0[CTL], e1[CTL];
    const int32_t *ex = 0;
    for (i = 0; i < n; i++) y[i] = 0;
    if (s->att) {   /* the trigger pulse: the modes' excitations (mode 1's, the others'), the exciter's leak into the shell */
        int32_t pulse = 0, plp = s->pulse_lp;
        for (i = 0; i < n; i++) {
            if (s->prem) { s->prem--; pulse = s->prem ? s->height : s->height - ONE; s->pulse = pulse; }
            else { s->pulse = mc(s->pulse, ASD_PDEC); pulse = s->pulse; }
            plp += mc(pulse - plp, F16(0.75));
            e0[i] = (pulse - plp) + mc(pulse, F16(0.006));
            e1[i] = mc(pulse, F16(0.026));
            y[i] = mx(e0[i], s->lg0, 12) + mx(e1[i], s->lg1, 12);
        }
        s->pulse_lp = plp;
        asd_mode(&s->mode[0], e0, s->gain[0], y, n);
        ex = e1;
    } else asd_mode(&s->mode[0], 0, s->gain[0], y, n);
    for (k = 1; k < s->nmodes; k++) asd_mode(&s->mode[k], ex, s->gain[k], y, n);
    {   /* the shell's soft clip, then the half-wave noise under its envelope through the band-pass */
        const int32_t ne1 = mq(s->ne, s->ndec32, 30), dne = ramp(s->ne, ne1), shg = s->shellg;
        int32_t ne = s->ne;
        if (ne >= QUIET_IN) {
            uint32_t r = *rng;
            for (i = 0; i < n; i++) {
                int32_t nz;
                r = r * 1664525u + 1013904223u;
                nz = (int32_t)(r >> 7) - ONE;
                e0[i] = nz > 0 ? mx(nz, ne >> 10, 14) : 0;
                ne += dne;
            }
            *rng = r;
            svf_bp(&s->noise, e0, n);
            for (i = 0; i < n; i++) {
                y[i] = x = e0[i] + mc(softclip3(y[i]), shg);
                x = iabs(x); if (x > pk) pk = x;
            }
        } else for (i = 0; i < n; i++) { y[i] = x = mc(softclip3(y[i]), shg); x = iabs(x); if (x > pk) pk = x; }
        s->ne = ne1;
    }
    if (s->att && !s->prem && iabs(s->pulse) < QUIET_IN && iabs(s->pulse_lp) < QUIET_IN) s->att = 0;
    return pk;
}

/* ---- synthetic snare: two distorted sines (909 style, with their reset noise) under a long envelope; low-passed noise, held */
static void ssd_start(Ssd *s, int32_t f0, int32_t fm_amount, int32_t decay, int32_t snappy, int32_t acc)
{
    const int32_t dxt = mq(decay, 65536 + mq(decay, decay - 65536, 16), 16);
    const int32_t fma = mc(fm_amount, lim16(fm_amount));                                   /* fm_amount *= fm_amount */
    const int32_t sn = clamp(snappy + mc(snappy, F16(0.1)) - F16(0.05), 0, 65536);
    int32_t i, j, fmin, fmax, rna, k;
    /* drum_decay = 1 - 2^((-dxt 72 - fm 12 + snappy 7) / 12) / (0.015 fs), snare_decay = 1 - 2^((-decay 60 - snappy 7) / 12) / (0.01 fs);
     * over a block (the drum's below 0.03 decays every other sample: k^16) */
    k = Q30 - exp2_mul(F30(1.0 / (0.015 * 44100.0)), -dxt * 6 - fma + ST(snappy * 7));
    s->ddec32 = pow32(k);
    s->ddec16 = mq(k, k, 30); for (i = 0; i < 3; i++) s->ddec16 = mq(s->ddec16, s->ddec16, 30);
    s->sdec32 = pow32(Q30 - exp2_mul(F30(1.0 / (0.01 * 44100.0)), -decay * 5 - ST(snappy * 7)));
    s->fmdec32 = pow32(F30(1.0 - 1.0 / (0.007 * 44100.0)));
    i = sn >> 9; j = i < 128 ? i + 1 : 128;                                                /* sqrt(snappy), sqrt(1 - snappy) */
    s->slvl = lim16((KS_SQRT[i] + (((KS_SQRT[j] - KS_SQRT[i]) * (sn & 511)) >> 9)) << 1);
    i = (65536 - sn) >> 9; j = i < 128 ? i + 1 : 128;
    s->dlvl = lim16((KS_SQRT[i] + (((KS_SQRT[j] - KS_SQRT[i]) * ((65536 - sn) & 511)) >> 9)) << 1);
    fmin = f0 > F30(0.05) ? F30(0.5) : f0 * 10;
    fmax = f0 > F30(0.5 / 35.0) ? F30(0.5) : f0 * 35;
    op_set(&s->snare_hp, tan_fast(fmin));
    svf_set(&s->snare_lp, tan_fast(fmax), recip(F28(0.5) + (sn << 13), 28, 28));           /* resonance 0.5 + 2 snappy */
    op_set(&s->drum_lp, tan_fast(f0 > F30(0.5 / 3.0) ? F30(0.5) : 3 * f0));
    s->f0 = f0 >> 2;                                                                      /* the phases' unit: Q28 */
    s->fma4 = fma << 14;                                                                  /* 4 fm_amount, Q28 */
    rna = clamp((F16(0.125) - (f0 >> 14)) * 8, 0, 65536);                                  /* reset noise: clamp((0.125 - f0) 8)^2 fm */
    rna = mc(mc(rna, lim16(rna)), lim16(fma));
    s->rna = rna;
    s->rn = mc(rna, F16(0.05)) << 12;                                                     /* 2 x 0.025 amount, Q28 */
    s->damp = s->samp = F24(0.3) + mc(F24(0.7), lim16(acc));
    s->fm = ONE;
    s->p0 = s->p1 = 0;
    s->hold = 1764 + ((1323 * decay) >> 16);                                              /* (0.04 + 0.03 decay) fs */
}
static inline int32_t ssd_ds(int32_t p)          /* DistortedSine: 2 t / (1 + |t|), t = (p < 0.5 ? p : 1 - p) 4 - 1.3; p Q28 */
{
    const int32_t q = p < (1 << 27) ? p : (1 << 28) - p;
    if (q >= 0 && q <= (1 << 27)) {   /* (the table over the half period; a phase sent below 0 by the reset noise: the curve) */
        const int32_t i = q >> 19, f = (q >> 9) & 1023;
        return (KS_DS_SN[i] << 10) + (KS_DS_SN[i + (i < 256)] - KS_DS_SN[i]) * f;
    }
    return 2 * ssat((q >> 2) - F24(1.3));
}
static int32_t ssd_render(Ssd *s, uint32_t *rng, int32_t *y, uint32_t n)
{
    uint32_t i, r = *rng;
    int32_t pk = 0, x, nz[CTL];
    /* the envelopes over the block: the drum's, the snare's (after its hold), the FM's */
    const int32_t d1 = mq(s->damp, s->damp > F24(0.03) ? s->ddec32 : s->ddec16, 30);
    const int32_t s1 = s->hold > 0 ? s->samp : mq(s->samp, s->sdec32, 30);
    const int32_t f1 = mq(s->fm, s->fmdec32, 30), fmon = s->fm > QUIET_IN;
    const int32_t df = ramp(s->fm, f1);
    const int32_t f0 = s->f0, fma4 = s->fma4, rnoise = s->rna > F16(0.1), rnv = s->rn;
    const int32_t dG = s->drum_lp.G, hG = s->snare_hp.G;
    const int32_t gd1 = mx(d1, s->dlvl, 16), gs1 = mx(s1 + f1, s->slvl, 16);                /* the drum's and the snare's gains */
    int32_t gd = mx(s->damp, s->dlvl, 16), gs = mx(s->samp + s->fm, s->slvl, 16);
    const int32_t dgd = ramp(gd, gd1), dgs = ramp(gs, gs1);
    int32_t fm = s->fm, p0 = s->p0, p1 = s->p1, ds_ = s->drum_lp.s, hs = s->snare_hp.s;
    for (i = 0; i < n; i++) { r = r * 1664525u + 1013904223u; nz[i] = (int32_t)(r >> 8); }
    *rng = r;
    svf_lp(&s->snare_lp, nz, n);
    s->hold = s->hold > (int32_t)n ? s->hold - (int32_t)n : 0;
    for (i = 0; i < n; i++) {
        int32_t f = f0, drum, rn = 0, v;
        gd += dgd; fm += df;
        if (fmon) f += mx(f0, mx(fma4, fm >> 9, 15) >> 14, 14);                          /* f0 (1 + 4 fm_amount fm) */
        if (rnoise) {   /* the 909's coupling: the reset noise from the two oscillators' halves */
            rn += p0 > (1 << 27) ? -rnv : rnv;
            rn += p1 > (1 << 27) ? -rnv : rnv;
            rn >>= 1;
        }
        p0 += f; p1 += mx(f, F16(1.47) >> 1, 15);
        if (rnoise) {
            if (p0 >= (1 << 28) + rn) p0 = (1 << 28) - p0;
            if (p1 >= (1 << 28) + rn) p1 = (1 << 28) - p1;
        } else {
            if (p0 >= (1 << 28)) p0 -= 1 << 28;
            if (p1 >= (1 << 28)) p1 -= 1 << 28;
        }
        drum = F24(-0.1) + mc(ssd_ds(p0), F16(0.60)) + mc(ssd_ds(p1), F16(0.25));
        drum = mx(drum, gd >> 9, 15);
        v = mq(drum - ds_, dG, 30); drum = v + ds_; ds_ = drum + v;                              /* the drum's low-pass (OnePole) */
        y[i] = drum;
    }
    for (i = 0; i < n; i++) {   /* the snare's high-pass, its envelope */
        const int32_t lp = nz[i], v = mq(lp - hs, hG, 30), h = v + hs;
        gs += dgs;
        hs = h + v;
        y[i] = x = mx(lp - h + F24(0.1), gs >> 9, 15) + y[i];
        x = iabs(x); if (x > pk) pk = x;
    }
    s->damp = d1; s->samp = s1; s->fm = f1; s->p0 = p0; s->p1 = p1; s->drum_lp.s = ds_; s->snare_hp.s = hs;
    return pk;
}

/* ---- hi-hat: six square waves (the 808's), a resonant band-pass, clocked noise mixed in, a swing VCA, a high-pass */
static const int32_t HH_RATIO[6] = {F28(1.0), F28(1.304), F28(1.466), F28(1.787), F28(1.932), F28(2.536)};
#define HH_CHOKE F30(0.98094)    /* (k^32 = 0.54: closed by a CH, gone in a few ms) */
static void hh_start(Hh *h, int32_t f0, int32_t tone, int32_t decay, int32_t noisiness, int32_t acc)
{
    int32_t i, cut, nz;
    for (i = 0; i < 6; i++) {   /* SquareNoise at 2 f0 */
        const int32_t f = clamp(mq(f0 >> 1, HH_RATIO[i], 28), 0, F28(0.499)) << 2;            /* min(2 f0 ratio, 0.499) */
        h->inc[i] = (uint32_t)f << 2;
    }
    h->edec32 = pow32(Q30 - exp2_mul(F30(0.003), -decay * 7));                            /* 1 - 0.003 2^(-decay 84 / 12), a block */
    h->env = mq(F24(1.5) + mc(F24(0.5), lim16(65536 - decay)), F16(0.3) + mc(F16(0.7), lim16(acc)), 16);
    cut = exp2_mul(F30(150.0 / 44100.0), tone * 6);                                       /* 150 Hz 2^(tone 72 / 12), <= 16 kHz */
    cut = clamp(cut, 0, F30(16000.0 / 44100.0));
    svf_set(&h->color, tan_acc(cut), recip(F28(3.0) + 3 * (tone << 12), 28, 28));         /* resonance 3 + 3 tone */
    svf_set(&h->hpf, tan_acc(cut), F28(2.0));                                             /* resonance 0.5 */
    nz = mc(noisiness, lim16(noisiness));                                                 /* noisiness *= noisiness */
    h->noisy = lim16(nz);
    if (f0 > F30(0.5 / 16.0)) h->nf = 0x80000000u;                                        /* noise_f = f0 (16 + 16 (1 - n)), <= 0.5 */
    else {
        const int32_t nf = mq(f0, (32 << 16) - 16 * nz, 16);
        h->nf = nf >= F30(0.5) ? 0x80000000u : (uint32_t)nf << 2;
    }
}
static int32_t hh_render(Hh *h, uint32_t *rng, int choke, int32_t *y, uint32_t n)
{
    uint32_t i;
    {   /* SquareNoise: the six squares' sum */
        uint32_t p0 = h->ph[0], p1 = h->ph[1], p2 = h->ph[2], p3 = h->ph[3], p4 = h->ph[4], p5 = h->ph[5];
        const uint32_t i0 = h->inc[0], i1 = h->inc[1], i2 = h->inc[2], i3 = h->inc[3], i4 = h->inc[4], i5 = h->inc[5];
        for (i = 0; i < n; i++) {
            p0 += i0; p1 += i1; p2 += i2; p3 += i3; p4 += i4; p5 += i5;
            y[i] = (int32_t)((p0 >> 31) + (p1 >> 31) + (p2 >> 31) + (p3 >> 31) + (p4 >> 31) + (p5 >> 31)) * F24(0.33) - ONE;
        }
        h->ph[0] = p0; h->ph[1] = p1; h->ph[2] = p2; h->ph[3] = p3; h->ph[4] = p4; h->ph[5] = p5;
    }
    svf_bp(&h->color, y, n);
    {   /* the clocked noise mixed in, the swing VCA */
        const int32_t e1 = mq(h->env, choke ? pow32(HH_CHOKE) : h->edec32, 30), de = ramp(h->env, e1), noisy = h->noisy;
        const uint32_t nf = h->nf;
        uint32_t r = *rng, nclk = h->nclk;
        int32_t env = h->env, ns = h->nsample;
        for (i = 0; i < n; i++) {
            const uint32_t c = nclk + nf;
            int32_t x = y[i];
            if (c < nclk) { r = r * 1664525u + 1013904223u; ns = (int32_t)(r >> 8) - (ONE >> 1); }
            nclk = c;
            x += mc(ns - x, noisy);
            env += de;
            x = x > 0 ? sat(4 * x) : -sat(-mc(x, F16(0.1)));
            y[i] = mx(x + F24(0.1), env >> 9, 15);
        }
        *rng = r; h->nclk = nclk; h->nsample = ns; h->env = e1;
    }
    svf_hp(&h->hpf, y, n);
    return peak_of(y, n);
}

/* --------------------------------------------------------------------------------------------------- the host --- */
static const KHostApi *host;
static void ks_attach(const KHostApi *h) { host = h; }
static Part *part_of(const track_t *t)
{
    if (!host || host->size < offsetof(KHostApi, part_mem) + sizeof host->part_mem || !host->part_mem) return 0;
    return (Part *)host->part_mem(t);
}
static int lane_of(const voice_t *v)
{
    int i;
    if (v->note < NLANE) return v->note;
    for (i = 0; i < NLANE; i++) if (GM_NOTES[i] == v->note) return i;
    return v->note & (NLANE - 1);
}

static void lane_start(Slot *s, int32_t tone, int32_t decay)
{
    switch (s->model - 1) {
    case M_ABD: abd_start(&s->u.abd, s->f0, tone, decay, s->harm, s->acc); break;
    case M_SBD: sbd_start(&s->u.sbd, s->f0, tone, decay, s->harm, s->acc); break;
    case M_ASD: asd_start(&s->u.asd, s->f0, tone, decay, s->harm, s->acc); break;
    case M_SSD: ssd_start(&s->u.ssd, s->f0, tone, decay, s->harm, s->acc); break;
    default: hh_start(&s->u.hh, s->f0, tone, decay, s->harm, s->acc); break;
    }
}

/* (MuckeFM, 2026-12-13) the velocity as Plaits takes its LEVEL input: the accent 1.3 v / (0.3 + v), at most 1 (voice.cc,
 * compressed_level), Q16; and, as the drums bypass Plaits' low-pass gate, no second loudness from it: ks_amp takes the host's
 * velocity back out (the hit's own accent makes it softer or harder, as on the module). Both tables made once (no divide a block) */
static uint32_t ks_acc_tab[128], ks_vinv[128];
static void ks_tables(void)
{
    int32_t i;
    if (ks_acc_tab[127]) return;
    for (i = 0; i < 128; i++) {
        const int32_t a = (int32_t)((851970 * i) / (381 + 10 * i));   /* 1.3 x 65536 x 10 / (0.3 x 127 x 10 + 10 v) */
        ks_acc_tab[i] = (uint32_t)(a > 65536 ? 65536 : a);
        ks_vinv[i] = i ? (uint32_t)(127 * 4096 / i) : 4096u;   /* 127 / v, Q12 */
    }
}
static int32_t ks_accent(int32_t vel) { ks_tables(); return (int32_t)ks_acc_tab[vel & 127]; }

static void ks_note_on(track_t *t, voice_t *v)
{
    Part *pm = part_of(t);
    const int lane = lane_of(v);
    Slot *s;
    int32_t note, f0, tone, decay, harm, acc;
    if (!pm) return;
    s = &pm->lane[lane];
    if (s->model != LANES[lane].model + 1) {   /* (first use of the slot, or another model: from rest) */
        uint32_t i;
        uint8_t *b = (uint8_t *)s;
        for (i = 0; i < sizeof *s; i++) b[i] = 0;
        s->model = (uint8_t)(LANES[lane].model + 1);
        s->rng = 0x21u + 0x9E3779B9u * (uint32_t)(lane + 1);
    }
    if (P(E_DENS) < 127) {   /* the density: a hit kept with chance DENS / 127 (the lane's own noise, so lanes do not fall together) */
        s->rng = s->rng * 1664525u + 1013904223u;
        if ((int32_t)((s->rng >> 24) & 127u) >= P(E_DENS)) return;   /* (left out: the lane rings on as it was) */
    }
    s->owner = v;   /* the lane's voice now (one that played it before falls silent: Plaits' drums are mono) */
    s->alive = 1; s->quiet = 0; s->age = 0; s->choke = 0;
    s->lvl = P(E_LVL) * 328;   /* 100 -> 1.0, Q15 */
    if (v->vel < 40) s->lvl = s->lvl * (int32_t)v->vel / 40;   /* (Kiesel 11) struck really softly: quieter too, the accent alone gives 1 to 3 dB (a new song's Weak plays 24; an older one's 64: as it was) */
    note = clamp(LANES[lane].note + P(E_TUNE), 0, 127);
    f0 = (int32_t)(pitch_inc((uint32_t)note * 16u) >> 2);   /* f / fs, Q30 */
    tone = knob(P(E_TONE), LANES[lane].tone);
    decay = knob(P(E_DCAY), LANES[lane].decay);
    harm = knob(P(E_CHAR), LANES[lane].harm);
    acc = ks_accent((int32_t)v->vel);   /* (MuckeFM) Plaits' own: LEVEL patched, 1.3 v / (0.3 + v) (voice.cc) */
    s->f0 = f0; s->tone = tone; s->decay = decay; s->harm = harm; s->acc = acc;
    lane_start(s, tone, decay);
    if (lane == LANE_CH && pm->lane[LANE_OH].alive) pm->lane[LANE_OH].choke = 1;   /* a closed hat closes the open one */
}

static Slot *slot_of(track_t *t, const voice_t *v)
{
    Part *pm = part_of(t);
    Slot *s;
    if (!pm) return 0;
    s = &pm->lane[lane_of(v)];
    return s->owner == v && s->alive ? s : 0;
}

/* the host's envelope: held at full while the lane sounds (the voice stays), then the voice is let go */
static int32_t ks_amp(track_t *t, voice_t *v, int32_t adsr)
{
    if (v->stage == 4) return adsr;
    if (slot_of(t, v)) {
        v->env = 1 << 24;
        if (v->stage == 0) v->stage = 2;
        ks_tables();
        return (int32_t)((32767u * ks_vinv[v->vel & 127]) >> 12);   /* (the host multiplies by the velocity: taken back out) */
    }
    v->active = 0; v->stage = 0; v->env = 0;
    return 0;
}

static void ks_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    Slot *s = slot_of(t, v);
    int32_t y[CTL], pk;
    uint32_t i;
    if (!s || n > CTL) return;
    if (!s->age) {   /* (MuckeFM) the hit's first block: the host's modulation (LFO, ENV 2) moves it, FLT its TONE, SHP its DECAY,
                      * each over its whole range. Without the host's accent (velocity over 100 opens the filter with its envelope,
                      * which this one holds open: the strength already sets the hit's accent here). Nothing to move: as it started */
        const int32_t accent = v->vel > 100 ? (m->envq15 * ((((int32_t)v->vel - 100) * 8 * 7282) >> 16)) >> 7 : 0;   /* (x / 9 for x <= 216, exactly: no divide) */
        const int32_t dt = (m->cutoff - accent) * 2, dd = (m->shape - (64 << 8)) * 4;
        if (dt || dd) lane_start(s, clamp(s->tone + dt, 0, 65536), clamp(s->decay + dd, 0, 65536));
    }
    switch (s->model - 1) {
    case M_ABD: pk = abd_render(&s->u.abd, y, n); break;
    case M_SBD: pk = sbd_render(&s->u.sbd, &s->rng, y, n); break;
    case M_ASD: pk = asd_render(&s->u.asd, &s->rng, y, n); break;
    case M_SSD: pk = ssd_render(&s->u.ssd, &s->rng, y, n); break;
    default: pk = hh_render(&s->u.hh, &s->rng, s->choke, y, n); break;
    }
    {   /* 1.0 -> 32768 at LVL 100: Plaits peaks near 1. The host's ramp stands still while the lane sounds (ks_amp holds it): one
         * amplitude for the block then, voice_amp's own steps otherwise */
        const int32_t lvl = s->lvl, amp = m->amp0;
        if (amp == m->amp1) for (i = 0; i < n; i++) {
            int32_t x = lvl24(y[i], lvl);
            x = x > 65535 ? 65535 : x < -65535 ? -65535 : x;
            out[i] += mulq15(mulq15(x, amp), VOICE_FS);
        }
        else for (i = 0; i < n; i++) out[i] += voice_amp(lvl24(y[i], lvl), m, i);
    }
    s->age += n;
    s->quiet = pk < KS_QUIET ? (uint8_t)(s->quiet < 255 ? s->quiet + 1 : 255) : 0;
    if ((s->quiet >= KS_QUIET_BLOCKS && s->age > 4096) || s->age > KS_LIFE) s->alive = 0;
}

static const engine_t KS_DSP = {
    .name = "Kiesel",
    .note_on = ks_note_on,
    .render = ks_render,
    .amp = ks_amp,
    .mem = sizeof(Part),
    .poly = 4,               /* four lanes sound at once (cost x voices within the FM-1's 120 us a track) */
};

static const KEngine KS_DESC = {
    .name = "Kiesel",
    .uid = K_UID('k', 'i', 'e', 's'),
    .page_title = {"", "", ""},
    .edit = {
        {"TONE", KF_PCT, 0, 127, 64, 0, 0},     /* Plaits' TIMBRE (each lane's own, 64: the lane's setting) */
        {"DCAY", KF_PCT, 0, 127, 64, 0, 0},     /* MORPH */
        {"CHAR", KF_PCT, 0, 127, 64, 0, 0},     /* HARMONICS: BD punch / FM, snares snap, hats noise */
        {"TUNE", KF_SEMI, -24, 24, 0, 0, 0},
        {"LVL", KF_PCT, 0, 127, 100, 0, 0},
        {"DENS", KF_PCT, 0, 127, 127, 0, 0},   /* the lane's density: 127 every hit, lower hits left out by chance (thinner hats live) */
    },
    .drum = 1,
    .lanes = {"BD", "B2", "SD", "S2", "CH", "OH", "LT", "RS"},
    .macro = {E_TONE, E_DCAY, E_DENS, E_TUNE},   /* (K3 the density: MuckeFM's live knobs) */
    .nparams = E_N,
    .page2 = E_N,
    .nomod = K_NO_AMP_PAGE | K_LFO_FREE | K_NOMOD_PITCH,   /* (MuckeFM: FLT and SHP move each hit; PIT none: the lanes keep their tune; no ENV 1: the lanes' own decays) */
    .gate = 1,
};

#include "../common/mfm_pic.h"
#include "kiesel_presets.h"   /* (MuckeFM 0.8.6) its kits, one for each of Groove's styles */
/* (MuckeFM) the FM-1's frame: the lanes are the host's pills (BD B2 SD ...), the picture over the knob band's two rows: TONE DCAY
 * CHAR TUNE, then LVL DENS. The picture is the lane in hand's hit (KDraw.lane): a bass drum's falling sine, a snare's tone and
 * noise, a hat's noise, its length from the lane's decay and DCAY, its pitch from the lane's note and TUNE. On the level's row the
 * hit's outline as loud as LVL, under it sixteen steps, as many lit as DENS lets through */
static const KWidget KI_SQ_W[] = {MFM_PICW(0), MFM_ROW("Tone", 2, E_TONE), {K_W_LABEL, 0, -1, 0, 3, 1, 1, "Level"}, MFM_KN(E_LVL, 1, 3), MFM_KN(E_DENS, 2, 3)};
static void ks_draw(const KDraw *g, int id, const int16_t *v, int n)
{
    const int lane = mfm_lane(g), m = LANES[lane].model, row = mfm_row(g);
    int d, f, noise, inc, k, e = 25600, ph = 0, lvl = 100, ys;
    uint32_t s = 0x2545F491u;
    MfmPen p;
    (void)id;
    if (n < E_N || !mfm_pen(&p, g)) return;   /* (before any value is read) */
    d = (LANES[lane].decay >> 9) + (v[E_DCAY] - 64) * 3 / 4;
    d = d < 0 ? 0 : d > 127 ? 127 : d;                                   /* (0 .. 127) */
    f = (m == M_HH ? 215 : 236) + d * (m == M_HH ? 40 : 18) / 127;      /* (the fall a point, /256) */
    noise = m == M_HH ? 100 : m == M_ASD || m == M_SSD ? 30 + v[E_CHAR] * 40 / 127 : 0;
    inc = 4 + (LANES[lane].note - 28) / 2 + v[E_TUNE] / 3;
    if (inc < 2) inc = 2;
    if (row == 1) {   /* the level: the hit's outline, the density's steps */
        const int top = p.h > 40 ? 82 : 76;
        lvl = mfm_pct(v[E_LVL], 127);
        for (k = 0; k < 16; k++) {
            const int on = ((k * 7 + 3) & 15) * 127 / 16 < v[E_DENS];
            const int x0 = mfm_px(&p, k * 1000 / 16), x1 = mfm_px(&p, (k + 1) * 1000 / 16);
            p.g->fill(p.g, x0 + 1, p.y + p.h - 6, x1 - x0 - 2 > 1 ? x1 - x0 - 2 : 1, 5, on ? K_COL_ACCENT : K_COL_FAINT);
        }
        for (k = 0; k <= 40; k++) {
            mfm_to(&p, k * 1000 / 40, 20 + (top - 20) * lvl / 100 * (e >> 8) / 100, K_COL_ACCENT, 1);
            e = e * f >> 8; e = e * f >> 8;   /* (two of the hit's points a step) */
        }
        mfm_lift(&p);
        return;
    }
    mfm_mid(&p, 50);
    ys = 0;
    for (k = 0; k <= 80; k++) {   /* the hit: tone and noise, falling; a bass drum's pitch falls too (its punch: CHAR); TONE: its edges
                                   * smoothed (dark) or kept (bright), as its low-pass does */
        const int a = e >> 8, sw = m == M_ABD || m == M_SBD ? a * (8 + v[E_CHAR] / 8) / 100 : 0;
        int y = mfm_wave_at(MFM_SINE, ph, 128) * (100 - noise) / 100;
        s = s * 1103515245u + 12345u;
        y += ((int)(s >> 24) - 128) * noise / 128;
        if (m == M_SBD) y = y > 60 ? 60 + (y - 60) / 3 : y < -60 ? -60 + (y + 60) / 3 : y;   /* (the synthetic one: clipped) */
        ys += (y - ys) * (12 + v[E_TONE] * 88 / 127) / 100;
        mfm_to(&p, k * 1000 / 80, 50 + ys * a / 210, K_COL_ACCENT, 1);
        ph = (ph + inc + sw) & 255;
        e = e * f >> 8;
    }
    mfm_lift(&p);
}
/* (MuckeFM) the pages on other screens: an oscilloscope over the knobs, four a row in edit[]'s order (the knobs take them so) */
static const KWidget KI_SOUND_W[] = {
    {K_W_SCOPE, K_ST_FLAT, -1, 0, 0, 4, 2, 0},   /* the oscilloscope: the track's sound */
    {K_W_KNOB, 0, 0, 0, 2, 1, 1, 0},
    {K_W_KNOB, 0, 1, 1, 2, 1, 1, 0},
    {K_W_KNOB, 0, 2, 2, 2, 1, 1, 0},
    {K_W_KNOB, 0, 3, 3, 2, 1, 1, 0},
    {K_W_KNOB, 0, 4, 0, 3, 1, 1, 0},
    {K_W_KNOB, 0, 5, 1, 3, 1, 1, 0},
};
static const KLayout KI_LAYOUTS[] = {{K_SCR_SQUARE, K_LPAGE_DRUM, 5, 4, (uint8_t)(sizeof KI_SQ_W / sizeof KI_SQ_W[0]), KI_SQ_W},
                                     {K_SCR_ANY, K_LPAGE_DRUM, 4, 4, (uint8_t)(sizeof KI_SOUND_W / sizeof KI_SOUND_W[0]), KI_SOUND_W}};
static const KPluginExt KS_EXT = {sizeof(KPluginExt), K_PLUGIN_EXT_VERSION, ks_attach, KI_LAYOUTS, (uint8_t)(sizeof KI_LAYOUTS / sizeof KI_LAYOUTS[0]), ks_draw,
    KIESEL_PRESETS, (uint8_t)(sizeof KIESEL_PRESETS / sizeof KIESEL_PRESETS[0]), "Kiesel Drums", 0};
static const KPlugin KS = {sizeof(KPlugin), K_PLUGIN_ABI, 12, K_PLUG_SYNTH, &KS_DESC, &KS_DSP,
                           FS, sizeof(void *) + 1024, 30, 0, LANE_NOTES, &KS_EXT};   /* ram: the host pointer, the accent and velocity tables */
/* cost 30: estimated, not measured (the loops' FM-1 instructions counted from the image's disassembly, executed paths, at 320 MHz:
 * a lane's ring 20 .. 33 us a block, its first milliseconds and the five-mode snare (TONE past 2/3) up to ~45; README.md) */

KREISEL_PLUGIN_EXPORT const KPlugin *kreisel_plugin(void) { return &KS; }
