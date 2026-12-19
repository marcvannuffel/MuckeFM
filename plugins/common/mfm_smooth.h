/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Knob smoothing for MuckeFM's instruments (Mops, Stier, Mutter; Nebel keeps its values in its own part): a filter value the DSP
 * reads (the cutoff, the emphasis, the contour's amount) follows its stored value through a one-pole once a block, a time
 * constant of ~120 ms, instead of jumping with each detent (Mops' CUT moves ~0.9 semitones a detent: a sweep was heard as steps).
 * Only the DSP's path to the value changes: what is stored, and what a note started at a value sounds like, stay as they were.
 * A new note (not a slide) and a part the engine has just taken start at the values at once, so a recalled sound, a song's
 * values and a step's lock sound as stored; so does a value that jumps while a note holds (a lock on a slide: MFM_SM_JUMP);
 * a knob turned while a note holds glides. (The SDK tells an engine its values, not why they changed: a recalled value within
 * MFM_SM_JUMP of the one before glides to it, ~120 ms.)
 * The state lives in the part's memory (engine_t.mem, KHostApi.part_mem: interface 1.5), zeroed by the host when the track takes
 * the engine; no plugin RAM but the host's pointer. An older host without it: the values are taken as they are, as before. */
#ifndef MFM_SMOOTH_H
#define MFM_SMOOTH_H
#include <stddef.h>
#define MFM_SM_N 3
#define MFM_SM_K 395                       /* Q16 a block: 1 - exp(-32 / 44100 / 0.12 s) */
#define MFM_SM_LAND 2048                   /* Q16: nearer than 1/32 of a step, it is there (and lands exactly) */
#define MFM_SM_RAM (sizeof(void *))        /* the plugin's own RAM for it: the host's pointer */
#define MFM_SM_JUMP 24                     /* a stored value that moves more than this from one block to the next jumped (a step's
                                            * lock, also on a slide; a sound recalled): there at once. Smaller moves glide: a knob
                                            * moves up to 8 a detent when accelerated, two detents in one pass of the knobs 16, a
                                            * MIDI CC a unit or two. So a lock or a recall of 24 or less glides too (~120 ms), and
                                            * a recorded sweep of small steps plays slightly smoothed */

/* one value a block on towards v (an integer value as stored), Q16; last: v at the block before; at_once: there now */
static inline int32_t mfm_glide(int32_t *z, int32_t *last, int32_t v, int at_once)
{
    const int32_t g = v << 16, d = g - *z, j = v - *last;
    *last = v;
    if (j > MFM_SM_JUMP || j < -MFM_SM_JUMP) at_once = 1;
    *z = at_once || (d < MFM_SM_LAND && d > -MFM_SM_LAND) ? g : *z + mulsh_32(d, MFM_SM_K, 16);
    return *z;
}
/* D127(v * scale) of a smoothed value z (Q16), with 8 bits more: exactly D127(v * scale) << 8 .. + 255 once it has landed, so
 * `>> 8` gives what the plain value gave (|scale| up to 66000: (z >> 8) * scale stays in 32 bits) */
static inline int32_t mfm_d127(int32_t z, int32_t scale) { return mulsh_32((z >> 8) * scale, 258, 15); }

/* The part's memory, for an engine that keeps nothing else there. (An engine with a part of its own, as Nebel, defines
 * MFM_SM_OWN and keeps its values there with mfm_glide.) */
#ifndef MFM_SM_OWN
typedef struct {
    int32_t z[MFM_SM_N];                   /* the values as the DSP reads them, Q16 */
    int32_t last[MFM_SM_N];                /* the stored values a block ago */
    int32_t run;                           /* 0: take the values at once (a new note; a part just taken: the host zeroes it) */
} MfmSmooth;
static const KHostApi *mfm_host;
static void mfm_attach(const KHostApi *h) { mfm_host = h; }
static MfmSmooth *mfm_sm(const void *t)
{
    return mfm_host && mfm_host->size >= offsetof(KHostApi, part_mem) + sizeof mfm_host->part_mem && mfm_host->part_mem ?
           (MfmSmooth *)mfm_host->part_mem(t) : 0;
}
/* a new note (not a slide): the next block takes the values at once */
static void mfm_sm_snap(const void *t)
{
    MfmSmooth *q = mfm_sm(t);
    if (q) q->run = 0;
}
/* the part's n values (n <= MFM_SM_N) one block on: v[] as stored, z[] out (Q16; returned); without the part's memory z = v */
static const int32_t *mfm_sm_step(const void *t, const int32_t *v, int32_t *z, int n)
{
    MfmSmooth *q = mfm_sm(t);
    int i;
    for (i = 0; i < n; i++) z[i] = q ? mfm_glide(&q->z[i], &q->last[i], v[i], !q->run) : v[i] << 16;
    if (q) q->run = 1;
    return z;
}
#endif
#endif
