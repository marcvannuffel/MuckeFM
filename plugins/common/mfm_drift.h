/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Analogue oscillator drift for MuckeFM's mono instruments (Mops, Stier, Mutter): each oscillator of each track wanders on its
 * own, a leaky random walk a block (time constant ~0.4 s, as Nebel's DRFT), about 1.8 cents RMS. The originals' VCOs are never
 * still, and two of them beat slowly against each other: part of why they sound alive, where a fixed tuning sounds like a toy.
 * The state: a small table of tracks (the part's track_t, as the host hands it), claimed on first use, the oldest given up when
 * all are taken (a track that comes back starts a new walk: inaudible). 8 x 16 bytes and the seed: the plugin's declared RAM. */
#ifndef MFM_DRIFT_H
#define MFM_DRIFT_H
#define MFM_DRIFT_SLOTS 8
#define MFM_DRIFT_RAM (MFM_DRIFT_SLOTS * (sizeof(void *) + 3 * sizeof(int32_t)) + 2 * sizeof(uint32_t))
typedef struct { const void *t; int32_t d[3]; } MfmDrift;
static MfmDrift mfm_drift_tab[MFM_DRIFT_SLOTS];
static uint32_t mfm_drift_seed = 0x2545F491u, mfm_drift_next;
/* the track's three walks, one step on (once a block); each ~ +-19000 RMS, 0 at rest */
static const int32_t *mfm_drift(const void *t)
{
    MfmDrift *s = 0;
    unsigned i;
    for (i = 0; i < MFM_DRIFT_SLOTS; i++) if (mfm_drift_tab[i].t == t) { s = &mfm_drift_tab[i]; break; }
    if (!s) {
        s = &mfm_drift_tab[mfm_drift_next++ % MFM_DRIFT_SLOTS];
        s->t = t; s->d[0] = s->d[1] = s->d[2] = 0;
    }
    for (i = 0; i < 3; i++) {
        uint32_t x = mfm_drift_seed;
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        mfm_drift_seed = x;
        s->d[i] += ((int32_t)(x >> 20) - 2048) - (s->d[i] >> 9);
    }
    return s->d;
}
#endif
