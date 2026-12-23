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

/* The block in passes (Stier, Mops): the oscillators and the drive write a buffer of 2 CTL samples (twice the rate), then the ladder,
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
        const int32_t u_ = softclip(*in++ - (((y4 >> MFM_LQ) * k) >> 12));                        \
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
 * 65535: voice_amp's bound holds by itself. The host's ramp mostly stands still while a note holds: one amplitude then) */
static __attribute__((noinline, unused)) void mfm_vca_run(int32_t *out, const int32_t *x, int32_t a, int32_t da, const vmod_t *m, uint32_t n)
{
    const int32_t amp = m->amp0, flat = amp == m->amp1;
    uint32_t i;
    for (i = 0; i < n; i++) {
        const int32_t s = mulq15(soft_knee(x[i] << 1, 49152), a < 0 ? 0 : a);   /* (x 2 the two samples' sum: back from the quarter in) */
        out[i] += flat ? mulq15(mulq15(s, amp), VOICE_FS) : voice_amp(s, m, i);
        a += da;
    }
}
/* is a phase within one step of its wrap, on either side? (inc < 2^31) */
static inline int mfm_near(uint32_t ph, uint32_t inc) { return ph + inc < inc + inc; }
/* an oscillator's phase after n host samples of two steps each, the step moving by di a host sample: it runs on unheard */
static inline uint32_t mfm_phase_on(uint32_t ph, int32_t inc, int32_t di, uint32_t n) { return ph + 2u * n * (uint32_t)inc + (uint32_t)di * (n * (n - 1u)); }
#endif
