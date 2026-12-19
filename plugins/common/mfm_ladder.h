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
#endif
