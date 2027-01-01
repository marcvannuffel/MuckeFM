/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* NEBEL: a polyphonic pad engine, a string machine and ensemble pad in the manner of the divide-down string machines of the late
 * 1970s, as a Fune engine plugin (docs/PLUGIN_SDK.md in Fune). Our own design and code. Integer only, so it runs on the FM-1 (no
 * FPU, no divider: no divide anywhere in the DSP; the polyBLEP's reciprocal and every curve come from tables,
 * tools/gen_nebel_tables.py). Up to six voices a track (the device's), plus one ensemble a track.
 *
 * A voice, per sample at the host's rate:
 *   OSC 1: a saw (polyBLEP on its wrap) in the register OCT (16' 8' 4'), and from it a SUB square an octave down, divided down
 *   from OSC 1's wraps (it shares OSC 1's edge correction: one reciprocal, one branch); OSC 2: a saw or a pulse (WAV2; the pulse's
 *   width wanders with a slow LFO of the voice's own, PWM, plus the host's SHP modulation), at an interval INTV (-12, 0, +7, +12
 *   semitones) from OSC 1. DTUN spreads OSC 1 and OSC 2 apart (each half the cents, in opposite directions); DRFT a slow random
 *   pitch drift of the voice (as old dividers' and VCOs' tuning wandered), on OSC 1 and, halved and inverted, on OSC 2.
 *   -> mixer (OSC 1 fixed, LV2, SUB) -> two one-pole low-passes (12 dB/oct, no resonance: the soft top of a string machine), the
 *   cutoff from BRIT, the keyboard (KTRK, around C4), the filter contour x FENV and the host's cutoff modulation, ramped across
 *   each block -> VCA (the amplitude contour, the velocity as VEL says) -> the part's sum.
 * Two contours, both once a block in the amp hook:
 *   - amplitude: the engine's own ATK DCY SUS REL (EDIT): an RC-like attack (charging towards 1.3, cut at 1.0) of 2 ms .. 12 s, an
 *     exponential decay to SUS of 5 ms .. 20 s and release of 8 ms .. 25 s (to -60 dB). The amp hook holds the host's envelope open
 *     while it sounds (as Mops does) and returns the contour, so the host's ENV DEST routings see it.
 *   - filter: the track's ENV 1 page (A D S R) with the host's own laws (ENV_LIN / ENV_EXP), times FENV (up to +5 octaves).
 * Once a part, after its voices (the SDK's post stage, interface 1.5; the delay in the part's memory, KHostApi.part_mem):
 *   LOW (a one-pole low cut) -> ENSEMBLE: one 512-sample delay line (11.6 ms) read by three taps, each swept by a slow (~0.6 Hz)
 *   and a fast (~5.8 Hz) sine, the three a third of a cycle apart (MODE I: the slow one only; II: both, the classic string
 *   ensemble; III: both, deeper); RATE scales both rates (x 0.33 .. 3), ENS sets the wet share and the depth. Mono (a track's
 *   chain is mono in Fune). The post stage rings on 20 blocks after the voices stop (the delay's length), then rests.
 *
 * Voice state: ph[0] OSC 1, ph[1] OSC 2 (both free running from a phase of their own: no comb at the attack); s[0] s[1] the
 * two low-pass stages (Q8 over the signal); s[2] the amplitude contour (Q24); s[3] flags: the two attack phases, the SUB's half;
 * s[4] the filter contour (Q24); s[5] the drift; s[6] the PWM LFO's phase; s[7] the low-pass coefficient at the last block's end
 * (0: none yet). keep 0xF3: a retrigger keeps the filter, the filter contour, the drift, the LFO and the coefficient (the host
 * never restores s[2] s[3]: note_on keeps the amplitude where it is, so a retrigger swells from there, no click). The plugin's
 * own RAM: the drift's noise generator, the host pointer (8 bytes). */
#include <stddef.h>
#include "kreisel_sdk.h"
#define MFM_SM_OWN                         /* (Nebel 8) its smoothed values live in its own part (Part) */
#include "../common/mfm_smooth.h"
#include "nebel_tables.h"

/* (MuckeFM 0.8.0) the order of the frame's rows: SEL the filter, the contour, the ensemble; EDIT the oscillators, their mix
 * (songs and presets find a value by its label: a new order loads them as they were; edit[] is written by these names) */
enum { N_BRIT, N_LOW, N_FENV, N_KTRK, N_ATK, N_DCY, N_SUS, N_REL, N_ENS, N_RATE, N_MODE, N_VEL,
       N_OCT, N_WAV2, N_INTV, N_DTUN, N_LV2, N_SUB, N_PWM, N_DRFT, N_N };
#define P(k) (t->p[P_E0 + (k)])
#define NB_ONE (1 << 24)
#define NB_TOP 21810381                    /* the attack's target: 1.3 (it is cut at 1.0) */
#define NB_END (1 << 13)                   /* the amplitude contour's end in its release: -66 dB */
#define F_ATK 1                            /* s[3]: the amplitude contour is in its attack */
#define F_FATK 2                           /* the filter contour is in its attack */
#define F_SUB 4                            /* the SUB square's half (high) */
#define D127(x) (((x) * 258) >> 15)        /* x / 127 without a divide */
#define NB_G1 11000                        /* the mixer's gains, Q15: OSC 1, LV2 and SUB at most (their sum stays under 1) */
#define NB_G2 11000
#define NB_GS 9000
#define NB_OUT 2100                        /* the voice's output level, Q12 (VOICE_FS's scale on top) */

static int32_t nb_seed = 0x6A09E667;       /* the drift's noise (xorshift32): one for all parts */
static const KHostApi *host;
static void nebel_attach(const KHostApi *h) { host = h; }

/* The part's memory (KHostApi.part_mem, interface 1.5): the ensemble's line, and (Nebel 8) BRIT and LOW as the DSP reads them,
 * gliding to the stored values (~120 ms, mfm_smooth.h); a new note takes them at once */
#define NB_DL 512                         /* the delay line: 11.6 ms */
#define NB_DM (NB_DL - 1)
#define NB_TAIL 20                        /* blocks the post stage rings on after its input falls silent (the line is 16) */
typedef struct {
    int16_t buf[NB_DL];                   /* the line, at half the sum's scale */
    uint32_t ls, lf;                      /* the slow and the fast LFO's phases */
    int32_t d[3];                         /* the taps' delays at the last block's end, Q16 samples (0: none yet) */
    int32_t lp;                           /* the low cut's low-pass (Q8 over the signal) */
    int32_t wlp;                          /* (MuckeFM) the delay line's top cut (Q8 over the signal) */
    uint16_t wr, tail;
    int32_t zb, zl;                       /* (Nebel 8) BRIT and LOW as the DSP reads them, Q16 */
    int32_t lb, ll;                       /* BRIT and LOW as stored a block ago (a jump: there at once, mfm_glide) */
    uint8_t rb, rl;                       /* 0: take BRIT, LOW at once (a new note; the part just taken: zeroed) */
} Part;                                   /* 1076 bytes, under K_PART_MEM */
static Part *nb_part(const void *t)
{
    return host && host->size >= offsetof(KHostApi, part_mem) + sizeof host->part_mem && host->part_mem ?
           (Part *)host->part_mem(t) : 0;
}

/* the polyBLEP's reciprocal at a pitch (1/16 semitone, 0 .. 2047): 2^42 / pitch_inc(p), from the top octave's table shifted as
 * pitch_inc shifts (no divide); x = ((ph >> 12) * rcp) >> 15 is then ph / inc in Q15 */
static uint32_t nb_rcp(int32_t p)
{
    const uint32_t i = (uint32_t)clamp(p, 0, 2047) + 64u, o = (i * 21846u) >> 22;
    return (uint32_t)NEBEL_RCP[i - o * 192u] << (10u - o);
}

/* the polyBLEP correction near a saw's wrap (0 elsewhere): subtract it from the plain saw (Q15, a fall of 65536 at the wrap). Out of
 * line: the loops call it only beside a wrap (nb_near: a taken branch costs the FM-1 as much as three multiplies) */
#define NB_RARE(x) __builtin_expect(!!(x), 0)
static inline int nb_near(uint32_t ph, uint32_t inc) { return ph + inc < inc + inc; }   /* (within a step of it; inc < 2^31) */
static __attribute__((noinline)) int32_t nb_blep(uint32_t ph, uint32_t inc, uint32_t rcp)
{
    int32_t x;
    if (ph < inc) {                                   /* just after the wrap */
        x = (int32_t)(((ph >> 12) * rcp) >> 15);
        if (x > 32767) x = 32767;
        return x + x - ((x * x) >> 15) - 32768;
    }
    if (~ph < inc) {                                  /* just before it */
        x = (int32_t)((((~ph) >> 12) * rcp) >> 15);
        if (x > 32767) x = 32767;
        return ((x * x) >> 15) - x - x + 32768;
    }
    return 0;
}
static inline int32_t nb_saw(uint32_t ph, uint32_t inc, uint32_t rcp)
{
    const int32_t y = (int32_t)(ph >> 16) - 32768;
    return NB_RARE(nb_near(ph, inc)) ? y - nb_blep(ph, inc, rcp) : y;
}

/* The voice's loops: a pass each for OSC 1 with the SUB, OSC 2, the low-pass with the VCA, over a block's buffer (in one loop most
 * values went to the stack and back every sample). n samples, n even (the host's blocks: CTL) */
/* OSC 1 and the SUB: one edge correction for both (the SUB flips at OSC 1's wraps). gs the SUB's level, *half its half (1 high); the phase after it */
static __attribute__((noinline)) uint32_t nb_osc1(int32_t *y, uint32_t ph, uint32_t u, uint32_t rcp, int32_t gs, int *half, uint32_t n)
{
    int32_t sub;
    if (!*half) gs = -gs;
    sub = 32767 * gs;
#define NB_O1 do {                                                                                \
        int32_t x = ((int32_t)(ph >> 16) - 32768) * NB_G1 + sub;                                  \
        if (NB_RARE(nb_near(ph, u))) {                                                            \
            const int32_t c = nb_blep(ph, u, rcp);                                                \
            x -= c * NB_G1;                                                                       \
            if (ph < u) x += c * gs;                                                              \
            else { x -= c * gs; gs = -gs; sub = -sub; *half ^= 1; }   /* (it wraps with this step) */ \
        }                                                                                         \
        *y++ = x;                                                                                 \
        ph += u;                                                                                  \
    } while (0)
    do { NB_O1; NB_O1; } while (n -= 2);
#undef NB_O1
    return ph;
}
static __attribute__((noinline)) void nb_osc2(int32_t *y, uint32_t ph, uint32_t u, uint32_t rcp, int pulse, uint32_t pw, int32_t g, uint32_t n)
{
    if (pulse) do { *y++ += ((nb_saw(ph, u, rcp) - nb_saw(ph + pw, u, rcp)) >> 1) * g; ph += u; } while (--n);
    else do {
        *y++ += nb_saw(ph, u, rcp) * g; ph += u;
        *y++ += nb_saw(ph, u, rcp) * g; ph += u;
    } while (n -= 2);
}
/* two one-poles (Q8 over the signal), the VCA */
static __attribute__((noinline)) void nb_lp(int32_t *out, const int32_t *x, int32_t *s, int32_t g, int32_t dg, int32_t a, int32_t da, uint32_t n)
{
    int32_t y1 = s[0], y2 = s[1];
#define NB_LP do {                                                                                \
        y1 += (((*x++ >> 15) - (y1 >> 8)) * g) >> 6;                                              \
        y2 += (((y1 >> 8) - (y2 >> 8)) * g) >> 6;                                                 \
        *out++ += ((y2 >> 8) * a) >> 15;                                                          \
        g += dg; a += da;                                                                         \
    } while (0)
    do { NB_LP; NB_LP; } while (n -= 2);
#undef NB_LP
    s[0] = y1; s[1] = y2;
}

static void nebel_note_on(track_t *t, voice_t *v)
{
    Part *q = nb_part(t);
    if (q) q->rb = q->rl = 0;   /* (Nebel 8) a new note: BRIT and LOW at once (a recalled sound, a step's lock) */
    if (!v->env_out) {   /* a voice from silence: everything from rest, the oscillators and the LFO from phases of their own */
        v->s[0] = v->s[1] = v->s[2] = v->s[4] = v->s[7] = 0;
        v->s[5] = (int32_t)(noise32(&nb_seed) >> 17) - 16384;   /* (a drift of its own from the start) */
        v->s[6] = (int32_t)(v->age * 0x9E3779B9u);
        v->ph[0] = v->age * 0x7F4A7C15u;
        v->ph[1] = v->age * 0x6C8E9CF5u + 0x40000000u;
        v->s[3] = 0;
    }
    v->s[3] |= F_ATK | F_FATK;   /* (sounding: both contours start their attack from where they are) */
}

/* both contours one block on; the host's envelope is held open while the amplitude contour sounds, then the voice is let go.
 * Returns the amplitude contour (Q15): the host multiplies the velocity in (VEL undoes it in render) */
static int32_t nebel_amp(track_t *t, voice_t *v, int32_t adsr)
{
    int32_t e = v->s[2], f = v->s[4], fl = v->s[3];
    if (v->stage == 4) return adsr;                       /* (given up by the host: its own fade) */
    if (v->gate) {
        if (fl & F_ATK) {
            e += mulsh_32(NB_TOP - e, NEBEL_ATK[clamp(P(N_ATK), 0, 127)], 16);
            if (e >= NB_ONE) { e = NB_ONE; fl &= ~F_ATK; }
        } else {
            e += mulsh_32(clamp(P(N_SUS), 0, 127) * 132104 - e, NEBEL_DCY[clamp(P(N_DCY), 0, 127)], 16);   /* (SUS 127: 2^24) */
        }
        if (fl & F_FATK) {                                /* ENV 1 as the host runs it: a linear attack, exponential D and R */
            f += (int32_t)ENV_LIN[t->p[P_ATK] & 127];
            if (f >= NB_ONE) { f = NB_ONE; fl &= ~F_FATK; }
        } else {
            f += mulq16(((int32_t)t->p[P_SUS] << 17) - f, ENV_EXP[t->p[P_DEC] & 127]);
        }
    } else {
        fl &= ~(F_ATK | F_FATK);
        e -= mulsh_32(e, NEBEL_REL[clamp(P(N_REL), 0, 127)], 16) + 1;
        f -= mulq16(f, ENV_EXP[t->p[P_REL] & 127]);
        if (e < 0) e = 0;
    }
    v->s[2] = e; v->s[3] = fl; v->s[4] = f;
    if (v->gate || e > NB_END) {
        v->env = 1 << 24;
        if (v->stage == 0) v->stage = 2;
        return e >= NB_ONE ? 32767 : e >> 9;
    }
    v->active = 0; v->stage = 0; v->env = 0;
    return 0;
}

static const int16_t INTV_16[4] = {-192, 0, 112, 192};   /* OSC 2's interval: -12, 0, +7, +12 semitones in 1/16 semitone */

/* (Nebel 8) once a block and part, before its voices: BRIT a block on towards its stored value (a new note: at once) */
static void nebel_block(track_t *t)
{
    Part *q = nb_part(t);
    if (!q) return;
    mfm_glide(&q->zb, &q->lb, clamp(P(N_BRIT), 0, 127), !q->rb);
    q->rb = 1;
}

static void nebel_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int pulse = P(N_WAV2) != 0;
    const int32_t g2 = D127(clamp(P(N_LV2), 0, 127) * NB_G2), gs = D127(clamp(P(N_SUB), 0, 127) * NB_GS);
    const int32_t p1 = clamp(m->pitch16 + (clamp(P(N_OCT), 0, 2) - 1) * 192, 0, 2047);
    const int32_t p2 = clamp(p1 + INTV_16[clamp(P(N_INTV), 0, 3)], 0, 2047);
    const int32_t kd = (clamp(P(N_DTUN), 0, 50) * 1212) >> 10;         /* half the cents each way, 1/4096 (1 ct = 2.367 / 4096) */
    uint32_t u1, u2, r1, r2, pw = 0x80000000u;
    int32_t g, dg, a, da, dr, y[CTL];
    int sub = (v->s[3] & F_SUB) != 0;

    /* the drift: a leaky random walk a block (time constant ~0.4 s), DRFT up to ~3.5 ct of spread */
    {
        int32_t d = v->s[5];
        d += ((int32_t)(noise32(&nb_seed) >> 20) - 2048) - (d >> 9);
        v->s[5] = d;
        dr = ((d >> 8) * clamp(P(N_DRFT), 0, 127)) >> 11;
    }
    /* the increments: the host's pitch (bend, LFO and tuning in it; its fine residual too) in OSC 1's register and OSC 2's
     * interval, detuned apart, drifting */
    u1 = pitch_inc((uint32_t)p1); u1 += (uint32_t)((int32_t)(u1 >> 12) * (m->fine - kd + dr));
    u2 = pitch_inc((uint32_t)p2); u2 += (uint32_t)((int32_t)(u2 >> 12) * (m->fine + kd - (dr >> 1)));
    r1 = nb_rcp(p1); r2 = nb_rcp(p2);
    /* the pulse's width: its own slow LFO (~0.5 Hz, a little different for each voice), PWM deep, plus the host's SHP */
    if (pulse) {
        const int32_t lfo = osc_tri((uint32_t)v->s[6]);
        int32_t w = ((lfo * clamp(P(N_PWM), 0, 127)) >> 7) + ((m->shape - (64 << 8)) >> 1);
        w = clamp(w, -32767, 32767);
        pw = 0x80000000u + (uint32_t)(w * 55000);                         /* 8 % .. 92 % */
        v->s[6] = (int32_t)((uint32_t)v->s[6] + 1558000u + (v->age & 7u) * 90000u);
    }
    /* the cutoff, 1/16 octaves over 30 Hz: BRIT 120 Hz .. 15 kHz, the keyboard around C4, the filter contour, the host's */
    {
        const int32_t kt = ((((m->pitch16 - 60 * 16) * 683) >> 13) * clamp(P(N_KTRK), 0, 127)) >> 7;
        const int32_t fe = ((v->s[4] >> 12) * clamp(P(N_FENV), 0, 127) * 80) >> 19;   /* up to +5 octaves */
        /* (Nebel 8) BRIT as it glides (nebel_block), 1/16 octaves with 8 bits more, between the table's points while it moves;
         * landed, the table's point as it always was */
        const Part *q = nb_part(t);
        const int32_t zb = q && q->rb ? q->zb : clamp(P(N_BRIT), 0, 127) << 16, bq = mfm_d127(zb, 112), bf = (zb & 0xFFFF) ? bq & 255 : 0;
        const int32_t c = clamp(32 + (bq >> 8) + kt + fe + (m->cutoff >> 8), 0, NEBEL_G_N - 1);
        const int32_t g1 = c < NEBEL_G_N - 1 ? NEBEL_G[c] + (((NEBEL_G[c + 1] - NEBEL_G[c]) * bf) >> 8) : NEBEL_G[c];
        g = v->s[7] ? v->s[7] : g1;
        dg = (g1 - g) >> 5;
        v->s[7] = g1;
    }
    /* the VCA: the host's ramp (contour x velocity x its tremolo), the velocity undone as far as VEL says, at the voice's level */
    {
        const int32_t vmax = (int32_t)v->vel * 258, vel = clamp(P(N_VEL), 0, 127);
        const int32_t velc = 4096 + ((((int32_t)NEBEL_VINV[v->vel & 127] - 4096) * (127 - vel)) >> 7);
        const int32_t a0 = (clamp(m->amp0, 0, vmax) * velc) >> 12, a1 = (clamp(m->amp1, 0, vmax) * velc) >> 12;
        a = (((a0 * VOICE_FS) >> 15) * NB_OUT) >> 12;
        da = (((((a1 * VOICE_FS) >> 15) * NB_OUT) >> 12) - a) >> 5;
    }
    v->ph[0] = nb_osc1(y, v->ph[0], u1, r1, gs, &sub, n);
    if (g2) nb_osc2(y, v->ph[1], u2, r2, pulse, pw, g2, n);
    v->ph[1] += n * u2;                                                   /* (LV2 0: it runs on unheard) */
    nb_lp(out, y, v->s, g, dg, a, da, n);
    v->s[3] = (v->s[3] & ~F_SUB) | (sub ? F_SUB : 0);
}

/* ---------------------------------------------------------------------------------------- the ensemble (once a part) --- */
/* (the part's memory, its line and the rest: above, beside the host's pointer) */

/* the modes: centre delay, the slow and the fast sweep's depth, in samples Q8 (44.1 samples a ms); the longest tap,
 * 8 + 2.5 + 0.4 ms = 481 samples, stays inside the line */
static const int32_t ENS_C[3] = {309 * 256, 309 * 256, 353 * 256};
static const int32_t ENS_S[3] = {88 * 256, 70 * 256, 110 * 256};
static const int32_t ENS_F[3] = {0, 11 * 256, 18 * 256};

static uint32_t nebel_post(track_t *t, int32_t *out, uint32_t n)
{
    Part *q = nb_part(t);
    const int32_t ens = clamp(P(N_ENS), 0, 127), mode = clamp(P(N_MODE), 0, 2);
    int32_t glow;                                                         /* the low cut, Q15 */
    const int32_t gd = 4096 - ens * 28, gw = ens * 24;   /* dry, wet (Q12; the wet is three taps at half scale). (MuckeFM) ENS at the
                                                        * top almost all delayed (an eighth dry), as the string machines' ensemble */
    int32_t d0, d1, d2, s0, s1, s2, lp, wlp, any = 0;
    uint32_t wr, i;
    if (!q) return 0;
    {   /* (Nebel 8) LOW as it glides to its stored value (a new note: at once), between the table's values while it moves */
        const int32_t zl = mfm_glide(&q->zl, &q->ll, clamp(P(N_LOW), 0, 127), !q->rl), li = zl >> 16, lf = (zl >> 8) & 255;
        glow = (li < 127 ? NEBEL_LOW[li] + (((NEBEL_LOW[li + 1] - NEBEL_LOW[li]) * lf) >> 8) : NEBEL_LOW[li]) >> 1;
        q->rl = 1;
    }
    /* the LFOs a block on; each tap's delay at the block's end, ramped from the last */
    {
        const uint32_t mul = NEBEL_EMUL[clamp(P(N_RATE), 0, 127)];
        const int32_t sc = 64 + (ens >> 1);                                  /* the depth with ENS: 1/2 .. 1 (Q7) */
        const int32_t ds = (ENS_S[mode] >> 7) * sc, df = (ENS_F[mode] >> 7) * sc;
        int32_t dn[3], k;
        q->ls += ((1869957u >> 8) * mul) >> 4;                               /* 0.6 Hz (2^32 a cycle, a block) */
        q->lf += ((18076251u >> 8) * mul) >> 4;                              /* 5.8 Hz */
        for (k = 0; k < 3; k++) {
            const uint32_t o = (uint32_t)k * 0x55555555u;                   /* a third of a cycle apart */
            dn[k] = (ENS_C[mode] + ((sine_i(q->ls + o) * ds) >> 15) + ((sine_i(q->lf + o) * df) >> 15)) << 8;   /* Q16 */
            if (!q->d[k]) q->d[k] = dn[k];
        }
        d0 = q->d[0]; d1 = q->d[1]; d2 = q->d[2];
        s0 = (dn[0] - d0) >> 5; s1 = (dn[1] - d1) >> 5; s2 = (dn[2] - d2) >> 5;
        q->d[0] = dn[0]; q->d[1] = dn[1]; q->d[2] = dn[2];
    }
    lp = q->lp; wlp = q->wlp; wr = q->wr;
    for (i = 0; i < n; i++) {
        int32_t x = out[i], w, r, a, b, f;
        any |= x;
        if (glow) { lp += ((x - (lp >> 8)) * glow) >> 7; x -= lp >> 8; }    /* LOW: a one-pole high-pass */
        q->buf[wr] = (int16_t)clamp(x >> 1, -32768, 32767);
        d0 += s0; d1 += s1; d2 += s2;
        r = (int32_t)(wr - ((uint32_t)d0 >> 16)) & NB_DM; f = (d0 >> 8) & 255; a = q->buf[r]; b = q->buf[(r - 1) & NB_DM];
        w = a + (((b - a) * f) >> 8);
        r = (int32_t)(wr - ((uint32_t)d1 >> 16)) & NB_DM; f = (d1 >> 8) & 255; a = q->buf[r]; b = q->buf[(r - 1) & NB_DM];
        w += a + (((b - a) * f) >> 8);
        r = (int32_t)(wr - ((uint32_t)d2 >> 16)) & NB_DM; f = (d2 >> 8) & 255; a = q->buf[r]; b = q->buf[(r - 1) & NB_DM];
        w += a + (((b - a) * f) >> 8);
        wlp += ((((w << 8) - wlp) >> 9) * 23700) >> 6;   /* (MuckeFM) the bucket-brigade lines' top cut, ~9 kHz (one pole; 32 bits: |w| < 2^17) */
        w = wlp >> 8;
        out[i] = (x * gd + w * gw) >> 12;
        wr = (wr + 1u) & NB_DM;
    }
    q->lp = lp; q->wlp = wlp; q->wr = (uint16_t)wr;
    if (any) q->tail = NB_TAIL;
    else if (q->tail) q->tail--;
    return q->tail != 0;
}

static const engine_t NEBEL_DSP = {
    .name = "Nebel",
    .note_on = nebel_note_on,
    .render = nebel_render,
    .amp = nebel_amp,
    .mem = sizeof(Part),
    .post = nebel_post,
    .block = nebel_block,     /* (Nebel 8) BRIT gliding, once a part and block */
    .keep = 0xF3,            /* s[0] s[1] the low-pass, s[4] the filter contour, s[5] the drift, s[6] the PWM LFO, s[7] its coefficient */
};

static const char *const OCT_N[] = {"16'", "8'", "4'", 0};
static const char *const WAV2_N[] = {"Saw", "Puls", 0};
static const char *const INTV_N[] = {"-12", "0", "+7", "+12", 0};
static const char *const MODE_N[] = {"I", "II", "III", 0};
static const KEngine NEBEL_DESC = {
    .name = "Nebel",
    .uid = K_UID('n', 'e', 'b', 'l'),
    .page_title = {"", "", ""},
    .edit = {
        [N_OCT] = {"OCT", KF_ENUM, 0, 2, 1, OCT_N, 0},       /* the voice's register */
        [N_WAV2] = {"WAV2", KF_ENUM, 0, 1, 0, WAV2_N, 0},     /* OSC 2: saw or pulse */
        [N_INTV] = {"INTV", KF_ENUM, 0, 3, 1, INTV_N, "st"},  /* OSC 2 against OSC 1 */
        [N_DTUN] = {"DTUN", KF_INT, 0, 50, 12, 0, "ct"},      /* OSC 1 and OSC 2 apart */
        [N_LV2] = {"LV2", KF_PCT, 0, 127, 100, 0, 0},        /* OSC 2's level (OSC 1 fixed) */
        [N_SUB] = {"SUB", KF_PCT, 0, 127, 30, 0, 0},         /* the square an octave under OSC 1 */
        [N_PWM] = {"PWM", KF_PCT, 0, 127, 50, 0, 0},         /* the pulse's width sweep (WAV2 Puls) */
        [N_DRFT] = {"DRFT", KF_PCT, 0, 127, 30, 0, 0},        /* a slow random drift of each voice's pitch */
        [N_ENS] = {"ENS", KF_PCT, 0, 127, 90, 0, 0},         /* the ensemble: wet share and depth */
        [N_RATE] = {"RATE", KF_PCT, 0, 127, 64, 0, 0},        /* its speed, x 0.33 .. 3 */
        [N_MODE] = {"MODE", KF_ENUM, 0, 2, 1, MODE_N, 0},     /* I slow sweep, II slow + fast (strings), III deeper */
        [N_VEL] = {"VEL", KF_PCT, 0, 127, 40, 0, 0},         /* the velocity's share of the level */
        [N_BRIT] = {"BRIT", KF_PCT, 0, 127, 75, 0, 0},        /* the low-pass, 120 Hz .. 15 kHz */
        [N_KTRK] = {"KTRK", KF_PCT, 0, 127, 64, 0, 0},        /* the cutoff follows the key */
        [N_FENV] = {"FENV", KF_PCT, 0, 127, 20, 0, 0},        /* ENV 1 (the filter contour) to the cutoff, up to +5 octaves */
        [N_LOW] = {"LOW", KF_PCT, 0, 127, 20, 0, 0},         /* the part's low cut, off, 20 .. 800 Hz */
        [N_ATK] = {"ATK", KF_PCT, 0, 127, 60, 0, 0},         /* 2 ms .. 12 s */
        [N_DCY] = {"DCY", KF_PCT, 0, 127, 80, 0, 0},         /* 5 ms .. 20 s */
        [N_SUS] = {"SUS", KF_PCT, 0, 127, 110, 0, 0},
        [N_REL] = {"REL", KF_PCT, 0, 127, 75, 0, 0},         /* 8 ms .. 25 s */
    },
    .macro = {N_BRIT, N_ENS, N_ATK, N_REL},        /* K1..K4 in the live mode */
    .nparams = N_N,
    .page2 = N_OCT,                                /* (MuckeFM 0.8.0) the filter, the contour, the ensemble on SEL; the oscillators and their mix on EDIT */
    .nomod = K_LFO_FREE,                           /* (MuckeFM: the LFO runs free across notes) */
};

#include "nebel_presets.h"
#include "../common/mfm_pic.h"
/* (MuckeFM) the FM-1's frame: the picture over the knob band's rows, each row named. SEL: the filter, the contour, the ensemble;
 * EDIT: the oscillators, their mix. The picture follows the row the knobs hold (KDraw.row): the filter's band (LOW and BRIT),
 * the contour, the ensemble's three voices apart, OSC 1 over OSC 2 (its interval), OSC 2, the sub and the drift as loud as they
 * are set */
static const KWidget NB_SQ_SOUND_W[] = {MFM_PICW(0), MFM_ROW("Filter", 2, N_BRIT), MFM_ROW("Env", 3, N_ATK), MFM_ROW("Ensemble", 4, N_ENS)};
static const KWidget NB_SQ_EDIT_W[] = {MFM_PICW(1), MFM_ROW("Osc", 2, N_OCT), MFM_ROW("Mix", 3, N_LV2)};
static void nb_draw(const KDraw *g, int id, const int16_t *v, int n)
{
    const int row = mfm_row(g), pic = id == 0 ? (row == 0 ? 3 : row == 1 ? 4 : 2) : (row == 0 ? 0 : 1);   /* (0 osc, 1 mix, 2 ensemble, 3 filter, 4 contour) */
    MfmPen p;
    if (n < N_N || !mfm_pen(&p, g)) return;
    if (pic >= 3) {
        if (pic == 3) {   /* the filter; dotted where ENV 1 opens it (FENV), the key tracking (KTRK) a number */
            mfm_filter(&p, mfm_pct(v[N_BRIT], 127), 0, 0, mfm_pct(v[N_LOW], 127));
            mfm_filter_mod(&p, mfm_pct(v[N_BRIT], 127), 0, mfm_pct(v[N_FENV], 127) * 6 / 10, 0);
            mfm_filter_live(&p, mfm_pct(v[N_BRIT], 127), 0, mfm_pct(v[N_FENV], 127) * 6 / 10, 0);   /* (0.8.10) where ENV 1 has it now */
            if (v[N_KTRK] > 0) mfm_tag(&p, 1, "KEY", mfm_pct(v[N_KTRK], 127), "%", 0);
        } else {
            mfm_env(&p, mfm_pct(v[N_ATK], 127), mfm_pct(v[N_DCY], 127), mfm_pct(v[N_SUS], 127), mfm_pct(v[N_REL], 127));
            mfm_env_live(&p, mfm_pct(v[N_ATK], 127), mfm_pct(v[N_DCY], 127), mfm_pct(v[N_SUS], 127), mfm_pct(v[N_REL], 127), 2, 1);   /* (0.8.10) where it is now */
        }
        return;
    }
    if (pic == 0) {   /* OSC 1 (a saw, its register's cycles) over OSC 2 (its interval: x 1/2, 1, 3/2, 2) */
        const int c1 = 2 + (v[N_OCT] & 3) % 3, c2 = c1 * (1 + (v[N_INTV] & 3)) / 2;
        mfm_mid(&p, 72); mfm_mid(&p, 28);
        if (v[N_DTUN] > 0) mfm_wave(&p, MFM_SAW, c1, 0, 1000 - v[N_DTUN] * 4, 72, 20, 128, K_COL_FAINT);   /* (DTUN: OSC 1 again, drifting) */
        mfm_wave(&p, MFM_SAW, c1, 0, 1000, 72, 20, 128, K_COL_ACCENT);
        mfm_wave(&p, v[N_WAV2] ? MFM_PLS : MFM_SAW, c2 < 1 ? 1 : c2, 0, 1000, 28, 20, 128, K_COL_ACCENT);
    } else if (pic == 1) {   /* OSC 2 (its pulse's width from PWM), the sub an octave under, the drift: each as loud as set */
        const int pw = 32 + mfm_pct(v[N_PWM], 127) * 190 / 100;
        mfm_mid(&p, 83); mfm_mid(&p, 50); mfm_mid(&p, 17);
        if (!v[N_WAV2]) mfm_wave(&p, MFM_PLS, 4, 0, 1000, 83, 1 + mfm_pct(v[N_LV2], 127) * 13 / 100, pw, K_COL_FAINT);   /* (PWM sets the pulse: faint while OSC 2 is the saw) */
        mfm_wave(&p, v[N_WAV2] ? MFM_PLS : MFM_SAW, 4, 0, 1000, 83, 1 + mfm_pct(v[N_LV2], 127) * 13 / 100, pw, K_COL_ACCENT);
        mfm_wave(&p, MFM_SQR, 2, 0, 1000, 50, 1 + mfm_pct(v[N_SUB], 127) * 13 / 100, 128, K_COL_ACCENT);
        mfm_wave(&p, MFM_SINE, 1, 0, 1000, 17, 1 + mfm_pct(v[N_DRFT], 127) * 13 / 100, 128, K_COL_ACCENT);
    } else {   /* the ensemble: three voices of one slow wave, apart by its depth (ENS) and its mode, as fast as RATE */
        const int cyc = 1 + mfm_pct(v[N_RATE], 127) / 40, off = 8 + mfm_pct(v[N_ENS], 127) * (2 + (v[N_MODE] & 3)) / 8, amp = 10 + mfm_pct(v[N_ENS], 127) / 4;
        int j, k;
        mfm_mid(&p, 50);
        for (j = 2; j >= 0; j--) {   /* (the first voice last: on top) */
            for (k = 0; k <= 24; k++) mfm_to(&p, k * 1000 / 24, 50 + mfm_wave_at(MFM_SINE, k * 256 * cyc / 24 + j * off, 128) * amp / 100, j ? K_COL_LINE : K_COL_ACCENT, j ? 0 : 1);
            mfm_lift(&p);
        }
        if (v[N_VEL] > 0) mfm_tag(&p, 1, "VEL", mfm_pct(v[N_VEL], 127), "%", 0);   /* (VEL: the velocity's share of the level) */
    }
}
/* the pages on other screens: an oscilloscope over the knobs, four a row in edit[]'s order (the knobs take them so) */
#define NB_KN(k, x, y) {K_W_KNOB, 0, k, x, y, 1, 1, 0}
static const KWidget NB_SOUND_W[] = {
    {K_W_SCOPE, K_ST_FLAT, -1, 0, 0, 4, 2, 0},     /* the oscilloscope: the track's sound */
    NB_KN(0, 0, 2), NB_KN(1, 1, 2), NB_KN(2, 2, 2), NB_KN(3, 3, 2),
    NB_KN(4, 0, 3), NB_KN(5, 1, 3), NB_KN(6, 2, 3), NB_KN(7, 3, 3),
    NB_KN(8, 0, 4), NB_KN(9, 1, 4), NB_KN(10, 2, 4), NB_KN(11, 3, 4),
};
static const KWidget NB_EDIT_W[] = {
    {K_W_SCOPE, K_ST_FLAT, -1, 0, 0, 4, 2, 0},
    NB_KN(12, 0, 2), NB_KN(13, 1, 2), NB_KN(14, 2, 2), NB_KN(15, 3, 2),
    NB_KN(16, 0, 3), NB_KN(17, 1, 3), NB_KN(18, 2, 3), NB_KN(19, 3, 3),
};
static const KLayout NB_LAYOUTS[] = {
    {K_SCR_SQUARE, K_LPAGE_SOUND, 5, 5, (uint8_t)(sizeof NB_SQ_SOUND_W / sizeof NB_SQ_SOUND_W[0]), NB_SQ_SOUND_W},
    {K_SCR_SQUARE, K_LPAGE_EDIT, 5, 4, (uint8_t)(sizeof NB_SQ_EDIT_W / sizeof NB_SQ_EDIT_W[0]), NB_SQ_EDIT_W},
    {K_SCR_ANY, K_LPAGE_SOUND, 4, 5, (uint8_t)(sizeof NB_SOUND_W / sizeof NB_SOUND_W[0]), NB_SOUND_W},
    {K_SCR_ANY, K_LPAGE_EDIT, 4, 4, (uint8_t)(sizeof NB_EDIT_W / sizeof NB_EDIT_W[0]), NB_EDIT_W},
};
/* (0.8.10) for the pictures (KPluginExt.live): 0 the filter contour (ENV 1), 1 the amplitude contour (0 .. 1000), 2 the amplitude's
 * stage, 3 the filter contour's (0 attack, 1 decay and sustain, 2 release) */
static int nb_live(const void *part, const void *voice, int16_t *o, int n)
{
    const voice_t *v = (const voice_t *)voice;
    (void)part;
    if (!v) return mfm_live_env1(o, n, 0, 2, 1, 0);   /* (ENV 1 sets its filter contour, by the host's laws) */
    if (n < 4) return 0;
    o[0] = mfm_q24(v->s[4]); o[1] = mfm_q24(v->s[2]);
    o[2] = (int16_t)((v->s[3] & F_ATK) ? 0 : v->gate ? 1 : 2);
    o[3] = (int16_t)((v->s[3] & F_FATK) ? 0 : v->gate ? 1 : 2);
    return mfm_live_env1(o, n, 4, 2, 1, o[0]);   /* (ENV 1: the filter contour) */
}
static const KPluginExt NEBEL_EXT = {
    sizeof(KPluginExt), K_PLUGIN_EXT_VERSION, nebel_attach, NB_LAYOUTS, (uint8_t)(sizeof NB_LAYOUTS / sizeof NB_LAYOUTS[0]), nb_draw,
    NEBEL_PRESETS, (uint8_t)(sizeof NEBEL_PRESETS / sizeof NEBEL_PRESETS[0]), "Nebel", 0, nb_live,
};

static const KPlugin NEBEL = {sizeof(KPlugin), K_PLUGIN_ABI, 17, K_PLUG_SYNTH, &NEBEL_DESC, &NEBEL_DSP,
                              FS, 8, 19, 0, 0, &NEBEL_EXT};
/* ram: the drift's generator, the host pointer (the ensemble's 1052 bytes are the part's memory, the host's). cost: fm1-emu
 * (measure/nebel.txt, chords held on ROLL): six voices and the ensemble ~30.7 k instructions a block at the defaults (>= 96 us),
 * ~34.3 k with OSC 2 a pulse and SUB, ENS, MODE III and LOW at their tops (>= 107 us); each voice ~3.5 k (heavy ~4.1 k), the
 * ensemble ~3.1 k. Declared: the heavy case over six voices, 19 us a voice (6 x 19 = 114 of the FM-1's 120): all six voices
 * play, no KPluginExt.voices cap */

KREISEL_PLUGIN_EXPORT const KPlugin *kreisel_plugin(void) { return &NEBEL; }
