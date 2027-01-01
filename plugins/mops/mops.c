/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MOPS: a monophonic three-oscillator synth voice in the manner of the classic 1970 portable monosynth, as a Fune engine plugin
 * (docs/PLUGIN_SDK.md in Fune). Integer only, so it runs on the FM-1 (no FPU, no divider: no divide anywhere in the DSP, not even a
 * block's; the polyBLEP's reciprocal comes from a table). Version 1 is a first model after the original's panel; times, ranges and
 * curves are approximations (plugins/mops/README.md).
 *
 * Signal path, per sample at twice the host's rate (the two samples summed):
 *   OSC 1, OSC 2, OSC 3 (each a range 32' .. 2' and a waveform: triangle, saw, square, narrow pulse, OSC 3 also a reverse saw;
 *   polyBLEP on every edge), OSC 2 and OSC 3 detuned in cents; white or pink-ish noise -> mixer (OSC 1 on or off, OSC 2, OSC 3
 *   and the noise at levels) -> a soft clip (the mixer driven hard saturates, as the original's) -> resonance make-up -> tanh ->
 *   4-pole ladder low-pass (EMPH as feedback from the last stage, scaled with the cutoff so that it self-oscillates near the top
 *   at any cutoff up to 10 kHz; the cutoff from CUT, the keyboard
 *   (KTRK: off, 1/3, 2/3, full), the filter contour x CAMT, OSC 3's modulation and the host's cutoff modulation) -> VCA (the
 *   loudness contour) -> the host.
 * Two contours, attack / decay to a sustain level, the original's ADS: the filter contour from FATK FDCY FSUS, the loudness
 * contour from the track's ENV 1 page (A D S; R above 0 is the DECAY switch: both contours then release with their decay's time,
 * else in 8 ms). Single triggering: a note that comes while the last is held (voice_t.legato) restarts no contour, it only glides.
 * GLID is a portamento on every note while the voice still sounds (a one-pole on the pitch), none from silence.
 * OSC 3 in its LO range is no longer heard: it is the modulation source, free running at 0.2 .. 20 Hz (DET3), its waveform WAV3.
 * MOD sends it to the filter (MOD > 0, up to +-3 octaves) or to the pitch of OSC 1 and OSC 2 (MOD < 0, up to +-1 octave,
 * a square law: fine vibrato at the start), once a block, ramped across the block.
 * The original has no velocity: the amp hook undoes the host's.
 *
 * State: ph[0] ph[1] ph[2] the three oscillators' phases (OSC 3's is the LFO's in LO); s[0] s[1] s[4] s[5] the ladder's stages (MFM_LQ bits under the signal),
 * s[6] the filter contour, s[7] the loudness contour (Q24), all kept over a retrigger (keep). The host restores ph[] and the kept
 * s[] after note_on, never s[2] s[3]; note_on sees them as they were and keeps them: s[2] the pink noise's filter, s[3] the
 * glided pitch (1/16 semitone, Q16, 28 bits; 0: none yet) with the attack flags in bits 28 (filter contour) and 29 (loudness).
 * The white noise's generator is the plugin's own (4 bytes of RAM, all parts). Mono (poly 1). The voice lives while a key is
 * held or the loudness contour sounds: the amp hook holds the host's envelope open meanwhile (as Stier does). */
#include "kreisel_sdk.h"
#include "../common/mfm_drift.h"
#include "../common/mfm_ladder.h"
#include "../common/mfm_smooth.h"
#include "mops_tables.h"

/* (MuckeFM 0.8.0) the order of the frame's rows: SEL the filter, its contour, the mixer; EDIT the oscillators (songs and presets
 * find a value by its label: a new order loads them as they were; edit[] is written by these names) */
enum { M_CUT, M_EMPH, M_CAMT, M_KTRK, M_FATK, M_FDCY, M_FSUS, M_GLID, M_LV2, M_LV3, M_NOIS, M_MOD,
       M_OCT1, M_WAV1, M_OCT2, M_WAV2, M_DET2, M_OCT3, M_WAV3, M_DET3, M_N };
enum { W_TRI, W_SAW, W_RSAW, W_SQR, W_PLS, W_OFF };     /* the waveforms, as the DSP knows them */
#define P(k) (t->p[P_E0 + (k)])
#define MOPS_ONE (1 << 24)
#define MOPS_IN 14                         /* the ladder's input at a quarter of the mix: headroom for the resonance in the tanh */
#define MOPS_PW 0x20000000u                /* the narrow pulse: 12.5 % */
#define MOPS_OCT_MAX ((MOPS_G_N - 2) * 16)
#define MOPS_P_MAX (2046 << 16)            /* the highest pitch (1/16 semitone Q16): pitch_inc's table and one above it */
#define MOPS_PMASK 0x0FFFFFFF              /* s[3]: the glided pitch; above it the attack flags */
#define F_FATK (1 << 28)
#define F_LATK (1 << 29)
#define D127(x) (((x) * 258) >> 15)        /* x / 127 without a divide: 258 / 32768 = 1 / 127.0 */

static int32_t mops_seed = 0x2545F491;     /* the white noise (xorshift32): one for all parts, noise needs no voice of its own */

/* the phase increment at a pitch in 1/16 semitone, Q16: the host's table between its 1/16 semitones, interpolated */
static uint32_t mops_inc(int32_t pq)
{
    const int32_t p = clamp(pq, 0, MOPS_P_MAX), i = p >> 16;
    const uint32_t a = pitch_inc((uint32_t)i), b = pitch_inc((uint32_t)i + 1u);
    return a + (uint32_t)mulsh_32((int32_t)(b - a), (uint32_t)(p & 0xFFFF), 16);
}

/* the polyBLEP's reciprocal at a pitch (1/16 semitone, Q16) for the half increment: 2^30 / (inc / 2 >> 12), no divide (the top
 * octave's from the table, shifted as pitch_inc shifts: i / 192 as pitch_inc takes it). At the 1/16 semitone under the pitch: at
 * most 0.4 % high, so x = (ph >> 12) rcp >> 15 stays under 2^31 while ph < inc */
static uint32_t mops_rcp(int32_t pq)
{
    const uint32_t i = (uint32_t)clamp(pq, 0, MOPS_P_MAX) >> 16, k = i + 64u, o = (k * 21846u) >> 22;
    return (uint32_t)MOPS_RCP[k - o * 192u] << (10u - o);
}

/* the ladder's coefficient at a cutoff in octaves over 20 Hz (Q8), interpolated in 1/16 octaves */
static int32_t mops_g(int32_t oct)
{
    const int32_t o = clamp(oct, 0, MOPS_OCT_MAX), i = o >> 4, f = o & 15;
    return MOPS_G[i] + (((MOPS_G[i + 1] - MOPS_G[i]) * f) >> 4);
}

/* the emphasis' compensation at a cutoff (Q12, 1 .. 2.3): the feedback the loop needs to sing grows with the cutoff */
static uint32_t mops_kc(int32_t oct)
{
    const int32_t o = clamp(oct, 0, MOPS_OCT_MAX), i = o >> 4, f = o & 15;
    return (uint32_t)(MOPS_KC[i] + (((MOPS_KC[i + 1] - MOPS_KC[i]) * f) >> 4));
}

/* a saw with its wrap band-limited (polyBLEP, two samples): x = the distance to the wrap in samples (Q15), from the reciprocal */
static __attribute__((noinline)) int32_t mops_edge(uint32_t ph, uint32_t inc, uint32_t rcp)   /* (within a step of the wrap) */
{
    const int32_t y = (int32_t)(ph >> 16) - 32768;
    int32_t x;
    if (ph < inc) {                                   /* just after the wrap */
        x = (int32_t)(((ph >> 12) * rcp) >> 15);
        if (x > 32767) x = 32767;
        return y - (x + x - ((x * x) >> 15) - 32768);
    }
    x = (int32_t)((((~ph) >> 12) * rcp) >> 15);       /* just before it */
    if (x > 32767) x = 32767;
    return y - (((x * x) >> 15) - x - x + 32768);
}
static inline int32_t mops_saw(uint32_t ph, uint32_t inc, uint32_t rcp) { return MFM_RARE(mfm_near(ph, inc)) ? mops_edge(ph, inc, rcp) : (int32_t)(ph >> 16) - 32768; }
static __attribute__((noinline)) int32_t mops_pls_edge(uint32_t ph, uint32_t pw, uint32_t inc, uint32_t rcp, int32_t l)
{
    return mulq15(mops_saw(ph, inc, rcp) - mops_saw(ph + pw, inc, rcp), l);
}

/* an oscillator over the block, 2 n samples added into y at the level l (Q15, 32768 as it is); the phase after it. Its samples are
 * about +-32768 (the narrow pulse -8192 .. 57344, no DC). The triangle is the plain one: its corners' alias is far down at twice
 * the rate */
static __attribute__((noinline)) uint32_t mops_run(int32_t *y, uint32_t ph, int32_t inc, int32_t di, uint32_t rcp, int w, int32_t l, uint32_t n)
{
    if (w == W_OFF || !l) return mfm_phase_on(ph, inc, di, n);
#define MOPS_RUN(WAVE) do {                                                                       \
        const uint32_t u = (uint32_t)inc;                                                         \
        *y++ += WAVE; ph += u; *y++ += WAVE; ph += u;                                             \
        inc += di;                                                                                \
    } while (--n)
    if (w == W_TRI) MOPS_RUN(mulq15((int32_t)((ph ^ (uint32_t)((int32_t)ph >> 31)) >> 15) - 32768, l));   /* (osc_tri) */
    else if (w == W_SAW) MOPS_RUN(mulq15(mops_saw(ph, u, rcp), l));
    else if (w == W_RSAW) MOPS_RUN(mulq15(-mops_saw(ph, u, rcp), l));
    else if (w == W_SQR) {   /* between its edges one of two values, at the level */
        const int32_t lo = mulq15(-32768, l), d = mulq15(32768, l) - lo;
        MOPS_RUN(MFM_RARE(mfm_near2(ph, u)) ? mops_pls_edge(ph, 0x80000000u, u, rcp, l) : lo + (((int32_t)ph >> 31) & d));
    } else {   /* (the same: high in the cycle's last eighth) */
        const int32_t lo = mulq15(-(int32_t)(MOPS_PW >> 16), l), d = mulq15(65536 - (int32_t)(MOPS_PW >> 16), l) - lo;
        MOPS_RUN(MFM_RARE(mfm_near(ph, u) || mfm_near(ph + MOPS_PW, u)) ? mops_pls_edge(ph, MOPS_PW, u, rcp, l)
                 : lo + (((int32_t)(ph & (ph << 1) & (ph << 2)) >> 31) & d));
    }
#undef MOPS_RUN
    return ph;
}
/* the noise, white or pink-ish, at the level ln; the pole's state after it */
static __attribute__((noinline)) int32_t mops_noise(int32_t *y, int32_t pk, int pink, int32_t ln, uint32_t n)
{
    int32_t st = mops_seed;
    do {
        const int32_t wn = (int32_t)(noise32(&st) >> 16) - 32768;
        pk += (wn - pk) >> 6;                                                  /* (pink-ish: a pole at ~220 Hz over a quarter of the white) */
        *y++ += mulq15(pink ? pk * 6 + (wn >> 2) : wn, ln);
    } while (--n);
    mops_seed = st;
    return pk;
}
/* the mixer's clip and the ladder's input level: 2 n samples */
static __attribute__((noinline)) void mops_mix(int32_t *y, int32_t gin, uint32_t n)
{
    do {
        y[0] = (mfm_clip(y[0] >> 1) * gin) >> MOPS_IN;
        y[1] = (mfm_clip(y[1] >> 1) * gin) >> MOPS_IN;
        y += 2;
    } while (--n);
}

/* OSC 3 in LO: its plain waveform at a phase, Q15 */
static int32_t mops_lfo(uint32_t ph, int w)
{
    switch (w) {
    case W_TRI: return osc_tri(ph);
    case W_SAW: return (int32_t)(ph >> 16) - 32768;
    case W_RSAW: return 32767 - (int32_t)(ph >> 16);
    case W_SQR: return ph < 0x80000000u ? 32767 : -32767;
    default: return ph < MOPS_PW ? 32767 : -32767;
    }
}

/* a contour one block on: attack (a linear rise to the top), decay to the sustain level, release to 0 (all Q24) */
static int32_t mops_env(int32_t e, int32_t *fl, int32_t bit, uint32_t atk, uint32_t dcy, int32_t sus, int gate, uint32_t rel)
{
    if (!gate) { *fl &= ~bit; return mulsh_32(e, rel, 16); }
    if (*fl & bit) {
        e += (int32_t)atk;
        if (e >= MOPS_ONE) { e = MOPS_ONE; *fl &= ~bit; }
        return e;
    }
    return sus + mulsh_32(e - sus, dcy, 16);
}

static void mops_note_on(track_t *t, voice_t *v)
{
    if (!v->env_out) {   /* a voice from silence: the filter, the contours and the glide from rest (a retrigger keeps them) */
        v->s[0] = P(M_EMPH) >= 100 ? 8192 << MFM_LQ : 0;  /* (a grain in the ladder: near full emphasis it sings with no input) */
        v->s[1] = v->s[4] = v->s[5] = 0;
        v->s[6] = v->s[7] = 0;
        v->s[2] = v->s[3] = 0;
    }
    if (!v->legato) {   /* single triggering: a legato note restarts no contour */
        v->s[3] |= F_FATK | F_LATK;
        mfm_sm_snap(t);   /* (MuckeFM, Mops 8) and takes CUT EMPH CONT at once: a recalled sound, a step's lock (mfm_smooth.h) */
    }
}

/* the host's envelope: held at full while a key is held or the loudness contour sounds (the voice stays), then the voice is
 * let go. The host's velocity is undone (the original has none) */
static int32_t mops_amp(track_t *t, voice_t *v, int32_t adsr)
{
    (void)t;
    if (v->stage == 4) return adsr;                       /* (given up by the host: its own fade) */
    if (v->gate || (v->s[3] & F_LATK) || v->s[7] > (1 << 12)) {
        v->env = 1 << 24;
        if (v->stage == 0) v->stage = 2;
        return (int32_t)((32767u * MOPS_VINV[v->vel & 127]) >> 12);
    }
    v->active = 0; v->stage = 0; v->env = 0;
    return 0;
}

static const uint8_t WAV12[5] = {W_TRI, W_SAW, W_SQR, W_PLS, W_OFF};   /* WAV1 / WAV2's names to the DSP's waveforms */
static const uint16_t KTRK_Q10[4] = {0, 455, 910, 1365};               /* 1/16 st -> octaves Q8 (x 4/3, Q10) x 0, 1/3, 2/3, 1 */

static void mops_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int gate = v->gate != 0, lo = P(M_OCT3) <= 0;
    const int w1 = WAV12[clamp(P(M_WAV1), 0, 4)], w2 = WAV12[clamp(P(M_WAV2), 0, 3)], w3 = clamp(P(M_WAV3), 0, 4);
    const int32_t l2 = clamp(P(M_LV2), 0, 127) * 258, l3 = lo ? 0 : clamp(P(M_LV3), 0, 127) * 258;   /* Q15 */
    const int32_t nois = clamp(P(M_NOIS), -63, 63), ln = (nois < 0 ? -nois : nois) * 520, pink = nois < 0;   /* Q15 */
    const int on3 = l3 != 0;
    /* (MuckeFM, Mops 8) CUT EMPH CONT as the DSP reads them: they glide to the stored values (~120 ms), a new note has them at once */
    const int32_t sv[MFM_SM_N] = {clamp(P(M_CUT), 0, 127), clamp(P(M_EMPH), 0, 127), clamp(P(M_CAMT), 0, 127)};
    int32_t zb[MFM_SM_N];
    const int32_t *z = mfm_sm_step(t, sv, zb, MFM_SM_N);
    const uint32_t k0 = (uint32_t)(mfm_d127(z[1], 20480) >> 8);              /* feedback 0 .. 5, Q12 (self-oscillation from ~4) */
    const uint32_t gin = 4096u + (k0 >> 3);   /* (MuckeFM) a little make-up only: the bass thins as the emphasis rises, as on the original */
    const int32_t base = mfm_d127(z[0], 2432) >> 8;                           /* 20 Hz .. 14.5 kHz, octaves Q8 */
    const int32_t camt = mfm_d127(z[2], 1536) >> 8;                           /* the contour: up to +6 octaves */
    const int32_t mod = clamp(P(M_MOD), -63, 63);
    const int32_t *dr = mfm_drift(t);                                           /* (MuckeFM) each oscillator's drift, ~1.8 ct RMS */
    const int32_t o1 = (clamp(P(M_OCT1), 0, 4) - 2) * (192 << 16) + dr[0];     /* the ranges: 8' the note, in 1/16 semitone Q16 */
    const int32_t o2 = (clamp(P(M_OCT2), 0, 4) - 2) * (192 << 16) + clamp(P(M_DET2), -50, 50) * 10486 + dr[1];   /* + cents */
    const int32_t o3 = (clamp(P(M_OCT3), 1, 5) - 3) * (192 << 16) + clamp(P(M_DET3), -50, 50) * 10486 + dr[2];
    int32_t fl = v->s[3] & ~MOPS_PMASK, pk = v->s[2];
    int32_t eF0 = v->s[6], eL0 = v->s[7], eF1, eL1;
    int32_t y[4] = {v->s[0], v->s[1], v->s[4], v->s[5]}, x[2 * CTL];
    uint32_t ph3 = v->ph[2], r1, r2, r3;
    int32_t p0 = v->s[3] & MOPS_PMASK, p1, i1, i2, i3, di1, di2, di3, g, dg, a, da;
    uint32_t k;                                                               /* the feedback at this block's cutoff */
    int32_t mf0 = 0, mf1 = 0, mp0 = 0, mp1 = 0;                               /* OSC 3's modulation: filter (octaves Q8), pitch */

    /* the contours over the block: the filter's from its own knobs, the loudness from the track's ENV 1 (A D S, R the DECAY switch) */
    {
        const uint32_t fd = MOPS_DCY[clamp(P(M_FDCY), 0, 127)], ld = MOPS_DCY[clamp(t->p[P_DEC], 0, 127)];
        const int dcy = t->p[P_REL] > 0;
        eF1 = mops_env(eF0, &fl, F_FATK, MOPS_ATK[clamp(P(M_FATK), 0, 127)], fd, clamp(P(M_FSUS), 0, 127) * 132104, gate,
                       dcy ? fd : MOPS_REL_FAST);
        eL1 = mops_env(eL0, &fl, F_LATK, MOPS_ATK[clamp(t->p[P_ATK], 0, 127)], ld, clamp(t->p[P_SUS], 0, 127) * 132104, gate,
                       dcy ? ld : MOPS_REL_FAST);
    }
    /* OSC 3 in LO: the modulation at the block's ends (its phase runs a block on) */
    if (lo) {
        const uint32_t li = MOPS_LFO[clamp(P(M_DET3), -50, 50) + 50];
        if (mod) {
            const int32_t a0 = mops_lfo(ph3, w3), a1 = mops_lfo(ph3 + li, w3);
            if (mod > 0) { mf0 = (a0 * mod * 12) >> 15; mf1 = (a1 * mod * 12) >> 15; }   /* up to 756: ~3 octaves */
            else {
                const int32_t d = (mod * mod * 3170) >> 12;                           /* 1/16 st Q4: up to 12 semitones */
                mp0 = (a0 * d) >> 3; mp1 = (a1 * d) >> 3;                             /* -> Q16 */
            }
        }
        ph3 += li;
    }
    /* the pitch: the host's note (with its bend, LFO and fine tuning), glided */
    {
        const int32_t target = clamp((m->pitch16 << 16) + m->fine * 4431, 0, MOPS_P_MAX);   /* (fine: 1/4096 of the increment) */
        if (p0 <= 0) p0 = target;                                             /* (from silence: at once) */
        p1 = p0 + mulsh_32(target - p0, MOPS_GLD[clamp(P(M_GLID), 0, 127)], 16);
        if (p1 - target < 4096 && target - p1 < 4096) p1 = target;
    }
    /* the increments (half: two samples a host sample), the reciprocals and the cutoff at the block's ends, ramped across it */
    {
        const int32_t s0 = p0 + mp0, s1 = p1 + mp1, hi = s0 > s1 ? s0 : s1;
        const uint32_t a1 = mops_inc(s0 + o1) >> 1, z1 = mops_inc(s1 + o1) >> 1;
        const uint32_t a2 = mops_inc(s0 + o2) >> 1, z2 = mops_inc(s1 + o2) >> 1;
        const uint32_t a3 = on3 ? mops_inc(p0 + o3) >> 1 : 0, z3 = on3 ? mops_inc(p1 + o3) >> 1 : 0;
        const int32_t key = (((p1 >> 16) - 60 * 16) * KTRK_Q10[clamp(P(M_KTRK), 0, 3)]) >> 10;   /* around C4 */
        const int32_t c = base + key + ((m->cutoff * 18) >> 8);                       /* + the host's: 0 .. 127 << 8 over 9 octaves */
        const int32_t c0 = c + mf0 + ((camt * (eF0 >> 12)) >> 12), c1 = c + mf1 + ((camt * (eF1 >> 12)) >> 12);
        const int32_t g0 = mops_g(c0), g1 = mops_g(c1);
        k = (k0 * mops_kc(c1)) >> 12;                                                 /* (up to 11.5, Q12) */
        r1 = mops_rcp(hi + o1); r2 = mops_rcp(hi + o2); r3 = mops_rcp((p0 > p1 ? p0 : p1) + o3);   /* (the higher end's: x <= 1) */
        i1 = (int32_t)a1; di1 = ((int32_t)z1 - (int32_t)a1) >> 5;
        i2 = (int32_t)a2; di2 = ((int32_t)z2 - (int32_t)a2) >> 5;
        i3 = (int32_t)a3; di3 = ((int32_t)z3 - (int32_t)a3) >> 5;
        g = g0; dg = (g1 - g0) >> 5;
        a = eL0 >> 9; da = ((eL1 >> 9) - a) >> 5;                                     /* Q15 */
    }
    mfm_clear(x, 2 * n);
    v->ph[0] = mops_run(x, v->ph[0], i1, di1, r1, w1, 32768, n);
    v->ph[1] = mops_run(x, v->ph[1], i2, di2, r2, w2, l2, n);
    v->ph[2] = mops_run(x, ph3, i3, di3, r3, w3, l3, n);
    if (ln) pk = mops_noise(x, pk, pink, ln, 2 * n);
    mops_mix(x, (int32_t)gin, n);
    mfm_ladder_run(x, y, g, dg, (int32_t)k, n);
    mfm_vca_run(out, x, a, da, m, n);
    v->s[0] = y[0]; v->s[1] = y[1]; v->s[4] = y[2]; v->s[5] = y[3];
    v->s[6] = eF1; v->s[7] = eL1; v->s[2] = pk; v->s[3] = (p1 & MOPS_PMASK) | fl;
}

static const engine_t MOPS_DSP = {
    .name = "Mops",
    .note_on = mops_note_on,
    .render = mops_render,
    .amp = mops_amp,
    .poly = 1,               /* mono: every note on one voice, legato and glide */
    .keep = 0xF3,            /* s[0] s[1] s[4] s[5] the ladder, s[6] s[7] the contours */
    .mem = sizeof(MfmSmooth),   /* (Mops 8) the part's smoothed CUT EMPH CONT (mfm_smooth.h) */
};

static const char *const RNG_N[] = {"32'", "16'", "8'", "4'", "2'", 0};
static const char *const RNG3_N[] = {"Lo", "32'", "16'", "8'", "4'", "2'", 0};
static const char *const WAV1_N[] = {"Tri", "Saw", "Sqr", "Pls", "Off", 0};
static const char *const WAV2_N[] = {"Tri", "Saw", "Sqr", "Pls", 0};
static const char *const WAV3_N[] = {"Tri", "Saw", "RSaw", "Sqr", "Pls", 0};
static const char *const KTRK_N[] = {"Off", "1/3", "2/3", "Full", 0};
static const KEngine MOPS_DESC = {
    .name = "Mops",
    .uid = K_UID('m', 'o', 'p', 's'),
    .page_title = {"", "", ""},
    .edit = {
        [M_OCT1] = {"OCT1", KF_ENUM, 0, 4, 2, RNG_N, 0},      /* OSC 1's range */
        [M_WAV1] = {"WAV1", KF_ENUM, 0, 4, 1, WAV1_N, 0},     /* Off: OSC 1 out of the mixer */
        [M_OCT2] = {"OCT2", KF_ENUM, 0, 4, 2, RNG_N, 0},
        [M_WAV2] = {"WAV2", KF_ENUM, 0, 3, 1, WAV2_N, 0},
        [M_DET2] = {"DET2", KF_INT, -50, 50, 7, 0, "ct"},     /* OSC 2 against OSC 1 */
        [M_OCT3] = {"OCT3", KF_ENUM, 0, 5, 2, RNG3_N, 0},     /* Lo: OSC 3 is the modulation source, not heard */
        [M_WAV3] = {"WAV3", KF_ENUM, 0, 4, 0, WAV3_N, 0},
        [M_DET3] = {"DET3", KF_INT, -50, 50, -5, 0, "ct"},    /* in Lo: the rate, 0.2 .. 20 Hz (0: 2 Hz) */
        [M_LV2] = {"LV2", KF_PCT, 0, 127, 100, 0, 0},        /* the mixer (OSC 1 at full when on) */
        [M_LV3] = {"LV3", KF_PCT, 0, 127, 0, 0, 0},
        [M_NOIS] = {"NOIS", KF_BIPCT, -63, 63, 0, 0, 0},      /* > 0 white, < 0 pink-ish */
        [M_MOD] = {"MOD", KF_BIPCT, -63, 63, 0, 0, 0},       /* OSC 3 in Lo: > 0 to the filter, < 0 to the pitch */
        [M_CUT] = {"CUT", KF_PCT, 0, 127, 45, 0, 0},         /* 20 Hz .. 14.5 kHz */
        [M_EMPH] = {"EMPH", KF_PCT, 0, 127, 20, 0, 0},        /* resonance, self-oscillation near the top */
        [M_CAMT] = {"CONT", KF_PCT, 0, 127, 40, 0, 0},        /* the filter contour, up to +6 octaves */
        [M_KTRK] = {"KTRK", KF_ENUM, 0, 3, 2, KTRK_N, 0},     /* the cutoff follows the note */
        [M_FATK] = {"FATK", KF_PCT, 0, 127, 10, 0, 0},        /* 1 ms .. 10 s */
        [M_FDCY] = {"FDCY", KF_PCT, 0, 127, 60, 0, 0},        /* 4 ms .. 30 s */
        [M_FSUS] = {"FSUS", KF_PCT, 0, 127, 50, 0, 0},
        [M_GLID] = {"GLID", KF_PCT, 0, 127, 0, 0, 0},         /* glide 3 ms .. 3 s, 0 off */
    },
    .macro = {M_CUT, M_EMPH, M_CAMT, M_GLID},      /* K1..K4 in the live mode: CUT EMPH CONT GLID */
    .nparams = M_N,
    .page2 = M_OCT1,                               /* (MuckeFM 0.8.0) the filter, its contour, the mixer on SEL; the oscillators on EDIT */
    .nomod = K_NOMOD_SHAPE | K_LFO_FREE,           /* (it reads the host's cutoff modulation; the LFO runs free across notes) */
};

#include "mops_presets.h"
#include "../common/mfm_pic.h"

/* (MuckeFM) its pages on the FM-1's frame: the picture over the knob band's rows, each row named. SEL: the filter, its contour,
 * the mixer; EDIT: OSC 1 and 2, OSC 3. The picture follows the row the knobs hold (KDraw.row): the filter's curve from CUT and
 * EMPH, the contour from FATK FDCY FSUS, the mixer's levels, the oscillators' waves. Other screens: the host's vanilla view */
static const KWidget MOPS_SOUND_W[] = {MFM_PICW(0), MFM_ROW("Filter", 2, M_CUT), MFM_ROW("Contour", 3, M_FATK), MFM_ROW("Mixer", 4, M_LV2)};
static const KWidget MOPS_EDIT_W[] = {MFM_PICW(1), MFM_ROW("Osc 1+2", 2, M_OCT1), MFM_ROW("Osc 3", 3, M_DET2)};
static const KLayout MOPS_LAYOUTS[] = {
    {K_SCR_SQUARE, K_LPAGE_SOUND, 5, 5, (uint8_t)(sizeof MOPS_SOUND_W / sizeof MOPS_SOUND_W[0]), MOPS_SOUND_W},
    {K_SCR_SQUARE, K_LPAGE_EDIT, 5, 4, (uint8_t)(sizeof MOPS_EDIT_W / sizeof MOPS_EDIT_W[0]), MOPS_EDIT_W},
};
static void mops_draw(const KDraw *g, int id, const int16_t *v, int n)
{
    static const uint8_t W1[4] = {MFM_TRI, MFM_SAW, MFM_SQR, MFM_PLS}, W3[5] = {MFM_TRI, MFM_SAW, MFM_RSAW, MFM_SQR, MFM_PLS};
    const int row = mfm_row(g);
    MfmPen p;
    if (n < M_N || !mfm_pen(&p, g)) return;
    if (id == 0) {
        if (row == 0) {   /* the filter; dotted where the contour opens it (CONT), the key tracking a word */
            static const char *const KW[4] = {0, "KEY 1/3", "KEY 2/3", "KEY FULL"};
            mfm_filter(&p, mfm_pct(v[M_CUT], 127), mfm_pct(v[M_EMPH], 127), 0, 0);
            mfm_filter_mod(&p, mfm_pct(v[M_CUT], 127), mfm_pct(v[M_EMPH], 127), mfm_pct(v[M_CAMT], 127) * 6 / 10,
                           v[M_KTRK] >= 0 && v[M_KTRK] < 4 ? KW[v[M_KTRK]] : 0);
            mfm_filter_live(&p, mfm_pct(v[M_CUT], 127), mfm_pct(v[M_EMPH], 127), mfm_pct(v[M_CAMT], 127) * 6 / 10, 0);   /* (0.8.10) where the contour has it now */
        }
        else if (row == 1) {   /* the contour; the glide (GLID) a number */
            mfm_env(&p, mfm_pct(v[M_FATK], 127), mfm_pct(v[M_FDCY], 127), mfm_pct(v[M_FSUS], 127), 0);
            mfm_env_live(&p, mfm_pct(v[M_FATK], 127), mfm_pct(v[M_FDCY], 127), mfm_pct(v[M_FSUS], 127), 0, 3, 0);   /* (0.8.10) where the contour is now */
            if (v[M_GLID] > 0) mfm_tag(&p, 1, "GLIDE", mfm_pct(v[M_GLID], 127), "%", 0);
        }
        else {   /* the mixer, a bar over each knob: OSC 2, OSC 3, the noise, the modulation (OSC 1 has no level) */
            const char *const NM[4] = {"2", "3", v[M_NOIS] < 0 ? "pink" : v[M_NOIS] > 0 ? "white" : "N", v[M_MOD] < 0 ? "pitch" : v[M_MOD] > 0 ? "filter" : "M"};   /* (NOIS: < 0 pink-ish, > 0 white; MOD: < 0 to the pitch, > 0 to the filter) */
            const int L[4] = {mfm_pct(v[M_LV2], 127), mfm_pct(v[M_LV3], 127), mfm_pct(v[M_NOIS] < 0 ? -v[M_NOIS] : v[M_NOIS], 63),
                              mfm_pct(v[M_MOD] < 0 ? -v[M_MOD] : v[M_MOD], 63)};
            mfm_bars_live(&p, 4, L, NM, 1);   /* (0.8.10) as loud as each sounds now */
        }
        return;
    }
    if (row == 0) {   /* OSC 1 over OSC 2, each its range's cycles (32' one .. 2' five); OSC 1 Off: its line flat */
        mfm_mid(&p, 75); mfm_mid(&p, 25);
        if (v[M_WAV1] >= 0 && v[M_WAV1] < 4) mfm_wave(&p, W1[v[M_WAV1]], 1 + (v[M_OCT1] & 7) % 5, 0, 1000, 75, 20, 32, K_COL_ACCENT);
        mfm_wave(&p, W1[v[M_WAV2] & 3], 1 + (v[M_OCT2] & 7) % 5, 0, 1000, 25, 20, 32, K_COL_ACCENT);
    } else {   /* OSC 3: heard (DET3 its detune: again, faint and drifting from it), or in Lo the modulation's slow wave (DET3 its
                * rate: more cycles); OSC 2's detune (DET2) a number */
        const int lo = v[M_OCT3] <= 0, w3 = W3[v[M_WAV3] >= 0 && v[M_WAV3] < 5 ? v[M_WAV3] : 0], d3 = v[M_DET3] < 0 ? -v[M_DET3] : v[M_DET3];
        const int cyc = lo ? 1 + (v[M_DET3] + 50) / 26 : 1 + (v[M_OCT3] - 1) % 5;
        mfm_mid(&p, 42);   /* (under the top line its words take) */
        if (!lo && d3) mfm_wave(&p, w3, cyc, v[M_DET3] < 0 ? d3 * 4 : 0, v[M_DET3] > 0 ? 1000 - d3 * 4 : 1000, 42, 34, 32, K_COL_FAINT);   /* (up: it runs ahead, down: it lags) */
        mfm_wave(&p, w3, cyc, 0, 1000, 42, 34, 32, K_COL_ACCENT);
        if (lo) mfm_word(&p, "LFO");
        mfm_tag(&p, 1, "DET2", v[M_DET2], "ct", 1);
    }
}

/* (0.8.10) for the pictures (KPluginExt.live): 0 the filter contour, 1 the loudness contour (0 .. 1000), 2 the loudness's stage,
 * 3 the filter contour's (0 attack, 1 decay and sustain, 2 release) */
static int mops_live(const void *part, const void *voice, int16_t *o, int n)
{
    const voice_t *v = (const voice_t *)voice;
    (void)part;
    if (!v) return mfm_live_env1(o, n, 0, 1, 0, 0);   /* (its loudness contour: its own laws, MOPS_ATK MOPS_DCY) */
    if (n < 4) return 0;
    o[0] = mfm_q24(v->s[6]); o[1] = mfm_q24(v->s[7]);
    o[2] = (int16_t)((v->s[3] & F_LATK) ? 0 : v->gate ? 1 : 2);
    o[3] = (int16_t)((v->s[3] & F_FATK) ? 0 : v->gate ? 1 : 2);
    return mfm_live_env1(o, n, 4, 1, 0, o[1]);   /* (ENV 1: the loudness contour) */
}
static const KPluginExt MOPS_EXT = {
    .size = sizeof(KPluginExt), .version = K_PLUGIN_EXT_VERSION,
    .attach = mfm_attach,
    .layouts = MOPS_LAYOUTS, .nlayouts = (uint8_t)(sizeof MOPS_LAYOUTS / sizeof MOPS_LAYOUTS[0]), .draw = mops_draw,
    .presets = MOPS_PRESETS, .npresets = (uint8_t)(sizeof MOPS_PRESETS / sizeof MOPS_PRESETS[0]),
    .long_name = "Mops",
    .live = mops_live,
};

static const KPlugin MOPS = {sizeof(KPlugin), K_PLUGIN_ABI, 16, K_PLUG_SYNTH, &MOPS_DESC, &MOPS_DSP,
                             FS, 4 + MFM_DRIFT_RAM + MFM_SM_RAM, 85, 0, 0, &MOPS_EXT};   /* ram: the noise's generator, the drift's table, the host's pointer. cost: Mops 3 ~22.6 k at the defaults (>= 71 us, measure/mops.txt), declared 85. Before (Mops 2): ~18.5 k
                                                             * instructions a block at the defaults (>= 58 us), ~22.6 k with all three
                                                             * oscillators square, the noise on (>= 71 us): declared the heavy case */

KREISEL_PLUGIN_EXPORT const KPlugin *kreisel_plugin(void) { return &MOPS; }
