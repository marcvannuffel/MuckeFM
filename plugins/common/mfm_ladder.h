/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* The ladder's stages of MuckeFM's instruments (Mops, Stier, Mutter): y += g (x - y), with g Q16 and as small as ~90 at a low
 * cutoff. They kept the signal's own units and took the product rounded down, so a difference under 65536 / g (~300 .. 700) moved
 * a stage by nothing upwards and by one downwards: each stage sat a few hundred below its input, the four together a DC of
 * thousands, at a low cutoff more than the note itself (plugin-dsp: Stier's Jungle Sub region was all DC), and with the input
 * gone the stages hung where they were. Now the stages carry MFM_LQ bits more than the signal (the input << MFM_LQ, the output and
 * the feedback >> MFM_LQ) and the product is rounded: the dead band is ~1/500 of a unit, the DC gone. */
#ifndef MFM_LADDER_H
#define MFM_LADDER_H
#define MFM_LQ 8                           /* the stages' extra bits */
/* (d g) >> 16, rounded (g < 65536; d up to 2^31: the high half in 32 bits, the low half's product under 2^32) */
static inline int32_t mfm_lad(int32_t d, uint32_t g)
{
    return (d >> 16) * (int32_t)g + (int32_t)((((uint32_t)d & 0xFFFFu) * g + 0x8000u) >> 16);
}

/* What the sample loops below leave out: taken branches. Each costs the FM-1 five to six cycles, as three multiplies, and so does a
 * value picked by a condition; so the sign goes on by xor, and what happens once a period (an edge) is a call out of line */
#define MFM_RARE(x) __builtin_expect(!!(x), 0)
/* softclip, bit for bit (kreisel_voice_dsp.c), its sign without a branch */
static inline int32_t mfm_clip(int32_t x)
{
    const int32_t m = x >> 31, a = (x ^ m) - m, i = a >> 8;
    int32_t y = TANH_Q15[256];
    if (!MFM_RARE(i >= 256)) { y = TANH_Q15[i]; y += ((TANH_Q15[i + 1] - y) * (a & 255)) >> 8; }
    return (y ^ m) - m;
}
/* a pass's buffer cleared: n samples, a multiple of 4 */
static __attribute__((noinline, unused)) void mfm_clear(int32_t *y, uint32_t n)
{
    n >>= 2;
    do { y[0] = 0; y[1] = 0; y[2] = 0; y[3] = 0; y += 4; } while (--n);
}

/* The block in passes (Stier, Mops, Mutter): the oscillators and the drive write a buffer of 2 CTL samples (twice the rate), then the ladder,
 * then the VCA. In one loop the oscillators and the ladder together wanted twice the FM-1's registers, and most values went to the
 * stack and back every sample. The same sound bit for bit (tools/check/synth_same.sh) */
#define MFM_Y (32768 << MFM_LQ)            /* the stages' bound: each moves to a point between itself and its input, and the first
                                            * one's input is softclip's (under 32768), so none ever leaves it: held to it once a
                                            * block (a voice's state from anywhere), not after every sample */
/* the ladder: x the driven input, 2 n samples; out, in x[0 .. n - 1], the two samples' sum. y the four stages, g their coefficient
 * and its step a host sample, k the feedback (Q12, up to 11.5: times a stage's 2^15 it stays in 32 bits) */
static __attribute__((noinline, unused)) void mfm_ladder_run(int32_t *x, int32_t *y, int32_t g, int32_t dg, int32_t k, uint32_t n)
{
    int32_t y1 = clamp(y[0], -MFM_Y, MFM_Y), y2 = clamp(y[1], -MFM_Y, MFM_Y), y3 = clamp(y[2], -MFM_Y, MFM_Y), y4 = clamp(y[3], -MFM_Y, MFM_Y);
    const int32_t *in = x;
#define MFM_STEP do {                                                                             \
        const int32_t u_ = mfm_clip(*in++ - (((y4 >> MFM_LQ) * k) >> 12));                        \
        y1 += mfm_lad((u_ << MFM_LQ) - y1, (uint32_t)g);                                          \
        y2 += mfm_lad(y1 - y2, (uint32_t)g);                                                      \
        y3 += mfm_lad(y2 - y3, (uint32_t)g);                                                      \
        y4 += mfm_lad(y3 - y4, (uint32_t)g);                                                      \
    } while (0)
    do {
        int32_t acc;
        MFM_STEP; acc = y4 >> MFM_LQ;
        MFM_STEP; *x++ = acc + (y4 >> MFM_LQ);
        g += dg;
    } while (--n);
#undef MFM_STEP
    y[0] = y1; y[1] = y2; y[2] = y3; y[3] = y4;
}
/* the knee over the ladder's sum, the VCA at a (Q15, its step da) and the host's amplitude, added into out. (The knee ends at
 * 65535 and a at 32768: voice_amp's bound holds by itself. The host's ramp mostly stands still while a note holds: one amplitude then.)
 * MFM_VCA_IN: the knee's input from the sum: x 2 as the two samples come a quarter in (Stier, Mops) */
#ifndef MFM_VCA_IN
#define MFM_VCA_IN(x) ((x) * 2)
#endif
static __attribute__((noinline)) int32_t mfm_knee(int32_t y) { return soft_knee(y, 49152); }   /* (over the knee) */
static __attribute__((noinline, unused)) void mfm_vca_run(int32_t *out, const int32_t *x, int32_t a, int32_t da, const vmod_t *m, uint32_t n)
{
    const int32_t amp = m->amp0, d = m->amp1 - amp;
    int32_t s, q = 0;
#define MFM_VCA_S do {                                                                            \
        s = MFM_VCA_IN(*x); x++;                                                                  \
        if (MFM_RARE((uint32_t)(s + 49152) > 98304u)) s = mfm_knee(s);                            \
        s = mulq15(s, a & ~(a >> 31));                                                            \
        a += da;                                                                                  \
    } while (0)
    if (!d) do { MFM_VCA_S; *out++ += mulq15(mulq15(s, amp), VOICE_FS); } while (--n);
    else do {   /* (amp_at, its product running on) */
        MFM_VCA_S;
        *out++ += mulq15(mulq15(s, amp + ((q + ((q >> 31) & (CTL - 1))) >> CTL_LOG2)), VOICE_FS);
        q += d;
    } while (--n);
#undef MFM_VCA_S
}
/* is a phase within one step of its wrap, on either side? (inc < 2^31) */
static inline int mfm_near(uint32_t ph, uint32_t inc) { return ph + inc < inc + inc; }
/* ... of its wrap or its half: a square's two edges, a triangle's corners (inc < 2^30; above, it may say so elsewhere too) */
static inline int mfm_near2(uint32_t ph, uint32_t inc) { return ((ph + inc) & 0x7FFFFFFFu) < inc + inc; }
/* an oscillator's phase after n host samples of two steps each, the step moving by di a host sample: it runs on unheard */
static inline uint32_t mfm_phase_on(uint32_t ph, int32_t inc, int32_t di, uint32_t n) { return ph + 2u * n * (uint32_t)inc + (uint32_t)di * (n * (n - 1u)); }
#endif
