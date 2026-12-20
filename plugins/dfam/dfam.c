/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MUTTER: a percussion voice in the manner of a semi-modular analogue drum synth with two VCOs and a ladder filter, as a Fune
 * engine plugin (docs/PLUGIN_SDK.md in Fune). Integer only, so it runs on the FM-1 (no FPU). Version 1 is a first model: the
 * signal path and the controls follow the original's panel; times, ranges and curves are approximations still to be measured
 * against recordings (plugins/dfam/README.md).
 *
 * Signal path, per sample at twice the host's rate (the two samples averaged):
 *   VCO 1 (triangle or square) --FM (linear, through zero)--> VCO 2 (triangle or square), VCO 2 hard-synced to VCO 1 if SYNC
 *   mixer: VCO 1, VCO 2, white noise -> input gain (resonance make-up) -> tanh -> 4-pole ladder (resonance as feedback from the
 *   last stage), low-pass = the last stage, high-pass = the binomial sum of the stages; noise also moves the cutoff (NMOD)
 *   -> VCA (its own envelope: attack fast or slow, then an exponential decay) -> the host (its velocity scales the level).
 * Three envelopes, all struck at each note and running free whatever the note's length (the original is trigger-based):
 *   VCO EG (pitch, decay VDCY, depth EG1 / EG2 per VCO), VCF EG (cutoff, decay FDCY, depth VEG), VCA EG (attack ATK, decay
 *   ADCY). The velocity sets the height of all three (manual: it "sets the amplitude of all three envelope generators").
 * With FRQ at 0 a VCO plays the host's note (C4 = C4). The sequencer's pitch (the host's note, relative to C4) goes to both VCOs, none or VCO 2 only (SEQP), as the panel's switch.
 *
 * State: ph[0] ph[1] the two VCOs' phases; s[0] s[1] s[4] s[5] the ladder's stages (MFM_LQ bits under the signal), s[2] VCO EG, s[3] VCF EG with the VCA's
 * attack flag in bit 30 (DFAM_ATK), s[6] VCA EG, s[7] the noise's seed. (The host restores ph[] and the kept s[] after note_on
 * on a retrigger, never s[2] s[3]: what note_on must set lives there, so a retrigger re-runs the attack.) The envelopes are Q24. Mono (poly 1): each note restarts the one voice;
 * the ladder, the VCA's level and the noise are kept (keep), so a retrigger does not click. The voice lives as long as the VCA
 * sounds: the amp hook holds the host's envelope open meanwhile (as Mini does). */
#include "kreisel_sdk.h"
#include "../common/mfm_drift.h"
#include "../common/mfm_ladder.h"
#include "../common/mfm_smooth.h"
#include "dfam_tables.h"

/* (MuckeFM 0.8.0) the order of the frame's rows, all on SEL: the VCOs, their tone, the mix, the filter, the envelopes (songs and
 * presets find a value by its label: a new order loads them as they were; edit[] is written by these names) */
enum { D_FRQ1, D_EG1, D_FRQ2, D_EG2, D_VDCY, D_FM, D_SYNC, D_SEQP, D_WAVE, D_LV1, D_LV2, D_NOIS,
       D_CUT, D_RES, D_MODE, D_FDCY, D_VEG, D_NMOD, D_ATK, D_ADCY, D_N };
#define P(k) (t->p[P_E0 + (k)])
#define DFAM_ONE (1 << 24)
#define DFAM_ATK (1 << 30)               /* in s[3]: the VCA's attack runs */
#define DFAM_Y (1 << (17 + MFM_LQ))      /* a guard on the ladder's stages (MFM_LQ bits under the signal: mfm_ladder.h) */
#define DFAM_DRIVE 8                     /* the mixer drives the ladder's input: high levels saturate it, as on the original
                                            (fitted to recorded DFAM kicks: spectral centroid 240-400 Hz, refs: REFERENZEN.md) */
#define DFAM_OCT_MAX ((DFAM_G_N - 2) * 16)
#define D127(x) (((x) * 258) >> 15)        /* x / 127 without a divide (the FM-1 has no divider): 258 / 32768 = 1 / 127.0 */

static uint32_t dfam_inc(int32_t p16) { return cents_inc(clamp(p16, 0, 2047), 0, 0); }

/* the ladder's coefficient at a cutoff in octaves over 20 Hz (Q8), interpolated in 1/16 octaves */
static int32_t dfam_g(int32_t oct)
{
    const int32_t o = clamp(oct, 0, DFAM_OCT_MAX), i = o >> 4, f = o & 15;
    return DFAM_G[i] + (((DFAM_G[i + 1] - DFAM_G[i]) * f) >> 4);
}

static void dfam_note_on(track_t *t, voice_t *v)
{
    mfm_sm_snap(t);                      /* (MuckeFM, Mutter 14) each hit takes CUT RES VEG at once: a step's lock, a recalled sound (mfm_smooth.h) */
    if (!v->env_out) {   /* a voice from silence: the filter and the VCA from rest (a retrigger keeps them: keep) */
        v->s[0] = v->s[1] = v->s[4] = v->s[5] = 0;
        v->s[6] = 0;
        v->s[7] = (int32_t)(0x9E3779B9u ^ (v->age * 2654435761u));
        if (!v->s[7]) v->s[7] = 1;
    }
    v->s[2] = DFAM_ONE;                  /* the VCO and VCF envelopes jump to the top: decay-only */
    v->s[3] = DFAM_ONE | DFAM_ATK;       /* and the VCA's attack starts, from where it is */
}

/* the host's envelope: held at full while the VCA sounds (the voice stays), then the voice is let go */
static int32_t dfam_amp(track_t *t, voice_t *v, int32_t adsr)
{
    (void)t;
    if (v->stage == 4) return adsr;                       /* (given up by the host: its own fade) */
    if ((v->s[3] & DFAM_ATK) || v->s[6] > (1 << 12)) {
        v->env = 1 << 24;
        if (v->stage == 0) v->stage = 2;
        return 32767;   /* (the host multiplies by the velocity: that is the VCA EG's height, as on the original) */
    }
    v->active = 0; v->stage = 0; v->env = 0;
    return 0;
}

#define DF_W2(ph, inc) (sq2 ? osc_pulse((ph), (inc), 0x80000000u) : osc_tri_bl((ph), (inc)))   /* VCO 2's wave (inc 0: plain) */
static void dfam_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int32_t seqp = P(D_SEQP), seq16 = m->pitch16 - 60 * 16;
    const int32_t b1 = 60 * 16 + P(D_FRQ1) * 16 + (seqp == 0 ? seq16 : 0);
    const int32_t b2 = 60 * 16 + P(D_FRQ2) * 16 + (seqp != 1 ? seq16 : 0);
    const int32_t vq = (int32_t)v->vel;                                       /* the velocity: the height of all three EGs */
    const int32_t eg1 = D127(D127(P(D_EG1) * 960) * vq), eg2 = D127(D127(P(D_EG2) * 960) * vq);     /* +- 60 semitones, in 1/16 */
    /* (MuckeFM, Mutter 14) CUT RES VEG as the DSP reads them: within a hit they glide to the stored values (~120 ms) */
    const int32_t sv[MFM_SM_N] = {P(D_CUT), P(D_RES), P(D_VEG)};
    int32_t zb[MFM_SM_N];
    const int32_t *z = mfm_sm_step(t, sv, zb, MFM_SM_N);
    /* the velocity scales the VCF EG: +- 8 octaves, Q8 (gliding: VEG x velocity with 8 bits more; landed: as it always was) */
    const int32_t egf = (z[2] & 0xFFFF) ? mulsh_32(mulsh_32((z[2] >> 8) * vq, 258, 15) * 2048, 258, 15) >> 8 : D127(D127((z[2] >> 16) * vq) * 2048);
    /* the host's cutoff modulation (LFO FLT, ENV 2, ENV DEST: 0 .. 127 << 8, CUT's own scale), without the host's accent (velocity over
     * 100 opens the filter with its envelope, which this one holds open: a constant brightening, where the velocity already scales
     * VEG here, as on the original). kreisel_audio.c's own formula, taken off again */
    const int32_t acc = v->vel > 100 ? (m->envq15 * ((((int32_t)v->vel - 100) * 8 * 7282) >> 16)) >> 7 : 0;   /* (x / 9 for x <= 216, exactly: no divide) */
    const int32_t base = (mfm_d127(z[0], 2551) >> 8) + (((m->cutoff - acc) * 2551) >> 15);   /* 20 Hz .. 20 kHz, octaves Q8 */
    const uint32_t k0 = (uint32_t)(mfm_d127(z[1], 20480) >> 8);           /* feedback 0 .. 5, Q12: self-oscillates from ~80 % (manual: past 3 o'clock) */
    const uint32_t gin = 4096u + (k0 >> 3);   /* (MuckeFM) a little make-up only: the ladder thins the bass as the resonance rises, as the
                                               * original's does (it was + k / 2, which hid that) */
    uint32_t k;
    const int32_t l1 = P(D_LV1) * 258, l2 = P(D_LV2) * 258, ln = P(D_NOIS) * 258, nmod = P(D_NMOD) * 258;
    const int32_t fm = clamp(P(D_FM) + ((m->shape - (64 << 8)) >> 8), 0, 127) * 516;   /* 0 .. 2.0, Q15; the host's shape modulation
                                                                                 * (LFO SHP, ENV 2) moves the FM amount */
    const int sq1 = (P(D_WAVE) & 1) != 0, sq2 = (P(D_WAVE) & 2) != 0, sync = P(D_SYNC) != 0, hp = P(D_MODE) != 0;
    int32_t atk = v->s[3] & DFAM_ATK;
    int32_t eV0 = v->s[2], eF0 = v->s[3] & ~DFAM_ATK, eA0 = v->s[6], eV1, eF1, eA1;
    int32_t y1 = v->s[0], y2 = v->s[1], y3 = v->s[4], y4 = v->s[5], seed = v->s[7];
    uint32_t ph1 = v->ph[0], ph2 = v->ph[1], i;
    int32_t i1, i2, di1, di2, g, dg, a, da, sp = 0;   /* sp: the sync jump's tail for the next sample */

    /* the envelopes over the block. The velocity also shortens the decays (manual: it is a voltage on the EGs' amplitude and
     * decay time): at full velocity the knob's time, lower down up to 24 steps shorter (about 3.7 x; the amount is an assumption) */
    const int32_t vd = D127((vq - 127) * 24);
    eV1 = mulsh_32(eV0, DFAM_DCY[clamp(P(D_VDCY) + vd, 0, 127)], 16);
    eF1 = mulsh_32(eF0, DFAM_DCY[clamp(P(D_FDCY) + vd, 0, 127)], 16);
    if (atk) {
        eA1 = eA0 + (P(D_ATK) ? DFAM_ATK_SLOW : DFAM_ATK_FAST);
        if (eA1 >= DFAM_ONE) { eA1 = DFAM_ONE; atk = 0; }
    } else {
        eA1 = mulsh_32(eA0, DFAM_DCY[clamp(P(D_ADCY) + vd, 0, 127)], 16);
    }
    /* the pitches (half increments: two samples a host sample) and the cutoff at the block's ends, ramped across it */
    {
        const uint32_t a1 = dfam_inc(b1 + ((eg1 * (eV0 >> 12)) >> 12)) >> 1, z1 = dfam_inc(b1 + ((eg1 * (eV1 >> 12)) >> 12)) >> 1;
        const uint32_t a2 = dfam_inc(b2 + ((eg2 * (eV0 >> 12)) >> 12)) >> 1, z2 = dfam_inc(b2 + ((eg2 * (eV1 >> 12)) >> 12)) >> 1;
        const int32_t c1 = base + ((egf * (eF1 >> 12)) >> 12);
        const int32_t g0 = dfam_g(base + ((egf * (eF0 >> 12)) >> 12)), g1 = dfam_g(c1);
        /* (MuckeFM) the feedback a loop needs to sing grows with the cutoff (DFAM_KC, as Mops'): the same RES sings alike over the
         * range. HP: below ~1 kHz less of it (manual: at full resonance the HP self-oscillates only from about 1 kHz up) */
        {
            const int32_t o = clamp(c1, 0, DFAM_G_N * 16 - 17), ki = o >> 4, kf = o & 15;
            uint32_t kc = (uint32_t)(DFAM_KC[ki] + (((DFAM_KC[ki + 1] - DFAM_KC[ki]) * kf) >> 4));
            if (hp && c1 < 1445) kc = (kc * (uint32_t)(3072 + clamp(c1 - 1189, 0, 256) * 4)) >> 12;   /* (500 Hz .. 1 kHz: 3/4 .. 1) */
            k = (k0 * kc) >> 12;
        }
        const int32_t *dr = mfm_drift(t);   /* (MuckeFM) each VCO's drift, ~1.7 ct RMS: x (1 + d / 4096 / 4681), 1 ct = 2.367 / 4096 */
        const int32_t f1 = (dr[0] * 7) >> 15, f2 = (dr[1] * 7) >> 15;
        i1 = (int32_t)(a1 + (uint32_t)((int32_t)(a1 >> 12) * f1)); di1 = ((int32_t)(z1 + (uint32_t)((int32_t)(z1 >> 12) * f1)) - i1) >> 5;
        i2 = (int32_t)(a2 + (uint32_t)((int32_t)(a2 >> 12) * f2)); di2 = ((int32_t)(z2 + (uint32_t)((int32_t)(z2 >> 12) * f2)) - i2) >> 5;
        g = g0; dg = (g1 - g0) >> 5;
        a = eA0 >> 9; da = ((eA1 >> 9) - a) >> 5;          /* Q15 */
    }
    for (i = 0; i < n; i++) {
        int32_t acc = 0, j, s;
        for (j = 0; j < 2; j++) {
            const uint32_t u1 = (uint32_t)i1, u2 = (uint32_t)i2;
            const int32_t o1 = sq1 ? osc_pulse(ph1, u1, 0x80000000u) : osc_tri_bl(ph1, u1);
            const int32_t nz = (int32_t)(noise32(&seed) >> 16) - 32768;
            const int32_t f = ((o1 >> 1) * fm) >> 14;                      /* VCO 1 into VCO 2's frequency, +- 2.0 */
            const uint32_t c2 = u2 > 0x3FFFFFFFu ? 0x3FFFFFFFu : u2;
            /* (MuckeFM) VCO 2's increment as FM moves it: its edges smoothed for that one (the plain increment let the FM alias),
             * and never below zero (an analogue core stalls, it does not run backwards) */
            const int64_t e2 = (int64_t)u2 + (int64_t)(int32_t)(c2 >> 15) * f;
            const uint32_t ue2 = e2 < 0 ? 0u : e2 > 0x7FFFFFFF ? 0x7FFFFFFFu : (uint32_t)e2;
            int32_t o2 = sp ? DF_W2(ph2, 0) + sp : DF_W2(ph2, ue2);       /* (just after a sync: its plain value and the jump's tail) */
            const uint32_t nx = ph1 + u1;
            int32_t ge, x, mix;
            sp = 0;
            if (sync && nx < ph1) {   /* VCO 1 wraps before the next sample: VCO 2 starts again at the same fraction, the jump band-limited */
                const int32_t u = sync_frac(nx, u1);
                const uint32_t pj = ph2 + (uint32_t)(((uint64_t)ue2 * (uint32_t)(32768 - u)) >> 15);
                int32_t pre;
                sync_blep(DF_W2(0u, 0) - DF_W2(pj, 0), u, &pre, &sp);
                o2 += pre;
                ph2 = (uint32_t)(((uint64_t)ue2 * (uint32_t)u) >> 15);
            } else ph2 += ue2;
            ph1 = nx;
            mix = mulq15(o1, l1) + mulq15(o2, l2) + mulq15(nz, ln);
            ge = g + (((g >> 1) * ((nz * nmod) >> 15)) >> 14);            /* the noise moves the cutoff */
            ge = clamp(ge, 0, 62000);
            x = softclip(mulsh_32(mix * DFAM_DRIVE, gin, 12) - mulsh_32(y4 >> MFM_LQ, k, 12));
            y1 += mfm_lad((x << MFM_LQ) - y1, (uint32_t)ge);
            y2 += mfm_lad(y1 - y2, (uint32_t)ge);
            y3 += mfm_lad(y2 - y3, (uint32_t)ge);
            y4 += mfm_lad(y3 - y4, (uint32_t)ge);
            y1 = clamp(y1, -DFAM_Y, DFAM_Y); y2 = clamp(y2, -DFAM_Y, DFAM_Y);
            y3 = clamp(y3, -DFAM_Y, DFAM_Y); y4 = clamp(y4, -DFAM_Y, DFAM_Y);
            acc += hp ? x + ((-4 * y1 + 6 * y2 - 4 * y3 + y4) >> MFM_LQ) : y4 >> MFM_LQ;
        }
        s = soft_knee(acc >> 1, 49152);                                  /* (the two samples' mean: the saturated ladder peaks near
                                                                            full scale, -3 dBFS after the voice level) */
        s = clamp(s, -65535, 65535);
        s = mulq15(s, a < 0 ? 0 : a);                                       /* the VCA */
        out[i] += voice_amp(s, m, i);
        i1 += di1; i2 += di2; g += dg; a += da;
    }
    v->ph[0] = ph1; v->ph[1] = ph2;
    v->s[0] = y1; v->s[1] = y2; v->s[4] = y3; v->s[5] = y4;
    v->s[2] = eV1; v->s[3] = eF1 | atk; v->s[6] = eA1; v->s[7] = seed;
}

static const engine_t DFAM_DSP = {
    .name = "Mutter",
    .note_on = dfam_note_on,
    .render = dfam_render,
    .amp = dfam_amp,
    .poly = 1,
    .keep = 0xF3,            /* s[0] s[1] s[4] s[5] the ladder, s[6] the VCA, s[7] the noise */
    .mem = sizeof(MfmSmooth),   /* (Mutter 14) the part's smoothed CUT RES VEG (mfm_smooth.h) */
};

static const char *const SEQP_N[] = {"1+2", "Aus", "2", 0};
static const char *const WAVE_N[] = {"T/T", "S/T", "T/S", "S/S", 0};   /* VCO 1 / VCO 2: triangle or square */
static const char *const MODE_N[] = {"LP", "HP", 0};
static const char *const ATK_N[] = {"Fast", "Slow", 0};
static const KEngine DFAM_DESC = {
    .name = "Mutter",
    .uid = K_UID('m', 'u', 't', 'r'),
    .page_title = {"", "", ""},
    .edit = {
        [D_SEQP] = {"SEQP", KF_ENUM, 0, 2, 0, SEQP_N, 0},      /* the sequencer's pitch to VCO 1+2, none, VCO 2 */
        [D_VDCY] = {"VDCY", KF_PCT, 0, 127, 40, 0, 0},         /* VCO EG decay */
        [D_FRQ1] = {"FRQ1", KF_SEMI, -60, 60, 0, 0, 0},       /* +- 5 octaves (manual: a ten-octave range) */
        [D_EG1] = {"EG1", KF_BIPCT, -127, 127, 30, 0, 0},     /* VCO EG to VCO 1 */
        [D_FRQ2] = {"FRQ2", KF_SEMI, -60, 60, 7, 0, 0},
        [D_EG2] = {"EG2", KF_BIPCT, -127, 127, 10, 0, 0},
        [D_FM] = {"FM", KF_PCT, 0, 127, 20, 0, 0},           /* VCO 1 to VCO 2 */
        [D_SYNC] = {"SYNC", KF_ONOFF, 0, 1, 0, 0, 0},          /* VCO 2 hard-synced to VCO 1 */
        [D_WAVE] = {"WAVE", KF_ENUM, 0, 3, 0, WAVE_N, 0},      /* VCO 1, VCO 2: triangle or square */
        [D_LV1] = {"LV1", KF_PCT, 0, 127, 100, 0, 0},
        [D_LV2] = {"LV2", KF_PCT, 0, 127, 70, 0, 0},
        [D_NOIS] = {"NOIS", KF_PCT, 0, 127, 10, 0, 0},
        [D_CUT] = {"CUT", KF_PCT, 0, 127, 70, 0, 0},
        [D_RES] = {"RES", KF_PCT, 0, 127, 40, 0, 0},
        [D_MODE] = {"MODE", KF_ENUM, 0, 1, 0, MODE_N, 0},
        [D_VEG] = {"VEG", KF_BIPCT, -127, 127, 60, 0, 0},     /* VCF EG depth (its height x velocity) */
        [D_FDCY] = {"FDCY", KF_PCT, 0, 127, 50, 0, 0},         /* VCF EG decay */
        [D_NMOD] = {"NMOD", KF_PCT, 0, 127, 0, 0, 0},          /* noise to the cutoff */
        [D_ATK] = {"ATK", KF_ENUM, 0, 1, 0, ATK_N, 0},        /* VCA EG attack */
        [D_ADCY] = {"ADCY", KF_PCT, 0, 127, 55, 0, 0},         /* VCA EG decay */
    },
    .macro = {D_CUT, D_VEG, D_FM, D_ADCY},          /* K1..K4 in the live mode: cutoff, VCF EG, FM, VCA decay */
    .nparams = D_N,
    .page2 = D_N,                                   /* (MuckeFM 0.8.0) all twenty on SEL, five rows (the frame's map); no EDIT */
    .nomod = K_NO_AMP_PAGE | K_LFO_FREE,  /* (no ENV 1: its own three envelopes; the LFO and ENV 2 reach the cutoff and the FM) */
    .gate = 1,
};

#include "dfam_presets.h"
#include "../common/mfm_pic.h"
/* (MuckeFM) the FM-1's frame: all twenty values on SEL, five named rows (the frame's map over the picture): the VCOs, their tone,
 * the mix, the filter, the envelopes. The picture follows the row the knobs hold (KDraw.row): the two VCOs' waves falling in
 * pitch with their envelope (FRQ, EG, VDCY), the VCO envelope's fall (VDCY; SYNC said), the mixer's levels, the filter's curve
 * (CUT RES MODE), the VCA's hit (ATK ADCY) */
static const KWidget DF_SQ_SOUND_W[] = {MFM_PICW(0), MFM_ROW("Osc", 2, D_FRQ1), MFM_ROW("Tone", 3, D_VDCY), MFM_ROW("Mix", 4, D_WAVE),
                                        MFM_ROW("Filter", 5, D_CUT), MFM_ROW("Env", 6, D_VEG)};
/* a VCO's wave across the picture around mid, its pitch falling from frq + eg with the VCO envelope (vdcy) */
static void df_chirp(MfmPen *p, int sq, int frq, int eg, int vdcy, int mid, int amp)
{
    const int f = 228 + vdcy * 26 / 127, base = 8 + (frq + 60) / 6;   /* (the envelope's fall a point; the pitch: 8 .. 28 a point) */
    int k, e = 256, ph = 0, last = 0;
    mfm_mid(p, mid);
    for (k = 0; k <= 64; k++) {
        int inc = base + eg * e / 400, v;
        inc = inc < 2 ? 2 : inc > 64 ? 64 : inc;
        v = mfm_wave_at(sq ? MFM_SQR : MFM_TRI, ph, 128);
        if (sq && k && v != last) mfm_to(p, k * 1000 / 64, mid + last * amp / 100, K_COL_ACCENT, 1);
        mfm_to(p, k * 1000 / 64, mid + v * amp / 100, K_COL_ACCENT, 1);
        last = v; ph = (ph + inc) & 255; e = e * f >> 8;
    }
    mfm_lift(p);
}
static void df_draw(const KDraw *g, int id, const int16_t *v, int n)
{
    const int row = mfm_row(g);
    MfmPen p;
    (void)id;
    if (n < D_N || !mfm_pen(&p, g)) return;
    if (row == 0) {   /* VCO 1 over VCO 2 */
        df_chirp(&p, v[D_WAVE] == 1 || v[D_WAVE] == 3, v[D_FRQ1], v[D_EG1], v[D_VDCY], 74, 22);
        df_chirp(&p, v[D_WAVE] >= 2, v[D_FRQ2], v[D_EG2], v[D_VDCY], 26, 22);
    } else if (row == 1) {   /* the VCO envelope: the pitch falling (an exponential, VDCY its speed), FM dotted under it */
        int k, e = 256;
        const int f = 228 + v[D_VDCY] * 26 / 127, fm = mfm_pct(v[D_FM], 127);
        mfm_grid(&p);
        for (k = 0; k <= 40; k++) { mfm_to(&p, k * 25, 8 + 88 * e / 256, K_COL_ACCENT, 1); e = e * f >> 8; }
        mfm_lift(&p);
        for (k = 0; k < 20; k++) mfm_dot(&p, k * 50 + 25, 4 + (k & 1 ? fm / 10 : 0), fm ? K_COL_ACCENT : K_COL_FAINT);
        if (v[D_SYNC]) mfm_word(&p, "SYNC");
        if (v[D_SEQP] == 1) mfm_word_r(&p, "SEQ OFF"); else if (v[D_SEQP] == 2) mfm_word_r(&p, "SEQ VCO 2");   /* (SEQP: 1+2 the default) */
    } else if (row == 2) {   /* a bar over each knob; over WAVE, VCO 1 over VCO 2 as it sets them */
        static const char *const NM[4] = {0, "1", "2", "N"};
        const int L[4] = {0, mfm_pct(v[D_LV1], 127), mfm_pct(v[D_LV2], 127), mfm_pct(v[D_NOIS], 127)};
        mfm_bars_live(&p, 4, L, NM, 1);   /* (0.8.10) as loud as each sounds now (the VCA's hit) */
        mfm_wave(&p, v[D_WAVE] == 1 || v[D_WAVE] == 3 ? MFM_SQR : MFM_TRI, 2, 40, 210, 72, 14, 128, K_COL_ACCENT);
        mfm_wave(&p, v[D_WAVE] >= 2 ? MFM_SQR : MFM_TRI, 2, 40, 210, 38, 14, 128, K_COL_ACCENT);
    } else if (row == 3) {   /* the filter; dotted where its envelope (VEG) opens it, its decay (FDCY) a number */
        mfm_filter(&p, mfm_pct(v[D_CUT], 127), mfm_pct(v[D_RES], 127), v[D_MODE] == 1, 0);
        if (v[D_MODE] == 1) mfm_word(&p, "HP");
        else if (v[D_VEG] > 0) {
            mfm_filter_mod(&p, mfm_pct(v[D_CUT], 127), mfm_pct(v[D_RES], 127), mfm_pct(v[D_VEG], 127) * 6 / 10, 0);
            mfm_filter_live(&p, mfm_pct(v[D_CUT], 127), mfm_pct(v[D_RES], 127), mfm_pct(v[D_VEG], 127) * 6 / 10, 0);   /* (0.8.10) where its envelope has it now */
        }
        mfm_tag(&p, 1, "DCY", mfm_pct(v[D_FDCY], 127), "%", 0);
    } else {   /* the level's envelope; dotted the filter's (VEG high, FDCY long), ragged by the noise on the cutoff (NMOD) */
        const int h = mfm_pct(v[D_VEG] < 0 ? -v[D_VEG] : v[D_VEG], 127), f = 228 + v[D_FDCY] * 26 / 127, nm = mfm_pct(v[D_NMOD], 127);
        int k, e = 256;
        uint32_t s = 0x9E3779B9u;
        mfm_env(&p, v[D_ATK] ? 30 : 0, mfm_pct(v[D_ADCY], 127), -1, -1);
        mfm_env_live(&p, v[D_ATK] ? 30 : 0, mfm_pct(v[D_ADCY], 127), -1, -1, 2, 1);   /* (0.8.10) where the hit is now */
        for (k = 0; k < 40; k++) {
            int y = 4 + h * 88 / 100 * e / 256;
            s = s * 1103515245u + 12345u;
            y += ((int)(s >> 24) - 128) * nm / 1000;
            mfm_dot(&p, k * 25 + 12, y < 2 ? 2 : y > 98 ? 98 : y, K_COL_MID);
            e = e * f >> 8;
        }
        mfm_tag(&p, 1, "VEG", v[D_VEG] * 100 / 64, "%", 1);   /* (as the host shows a KF_BIPCT: x 100 / 64) */
    }
    mfm_steps(&p);   /* (0.8.10) the step playing, along the foot (each hit is one) */
}
/* (MuckeFM) the page on other screens: an oscilloscope over the knobs, four a row in edit[]'s order (the knobs take them so) */
static const KWidget DF_SOUND_W[] = {{K_W_SCOPE, K_ST_FLAT, -1, 0, 0, 4, 2, 0}, MFM_SROW(2, 0), MFM_SROW(3, 4), MFM_SROW(4, 8), MFM_SROW(5, 12), MFM_SROW(6, 16)};
static const KLayout DF_LAYOUTS[] = {
    {K_SCR_SQUARE, K_LPAGE_SOUND, 5, 7, (uint8_t)(sizeof DF_SQ_SOUND_W / sizeof DF_SQ_SOUND_W[0]), DF_SQ_SOUND_W},
    {K_SCR_ANY, K_LPAGE_SOUND, 4, 7, (uint8_t)(sizeof DF_SOUND_W / sizeof DF_SOUND_W[0]), DF_SOUND_W}};
/* (0.8.10) for the pictures (KPluginExt.live): 0 the VCF envelope, 1 the VCA's, 2 the VCA's stage (0 its attack, 1 the decay),
 * 3 the VCF's (1: it only falls), 4 the VCO envelope (0 .. 1000) */
static int df_live(const void *part, const void *voice, int16_t *o, int n)
{
    const voice_t *v = (const voice_t *)voice;
    (void)part;
    if (!v) return 0;   /* (no ENV 1 page: nothing to say without a voice) */
    if (n < 5) return 0;
    o[0] = mfm_q24(v->s[3] & ~DFAM_ATK); o[1] = mfm_q24(v->s[6]);
    o[2] = (int16_t)((v->s[3] & DFAM_ATK) ? 0 : 1); o[3] = 1; o[4] = mfm_q24(v->s[2]);
    return 5;
}
static const KPluginExt DFAM_EXT = {
    sizeof(KPluginExt), K_PLUGIN_EXT_VERSION, mfm_attach, DF_LAYOUTS, (uint8_t)(sizeof DF_LAYOUTS / sizeof DF_LAYOUTS[0]), df_draw,
    DFAM_PRESETS, (uint8_t)(sizeof DFAM_PRESETS / sizeof DFAM_PRESETS[0]), "Mutter", 0, df_live,
};
static const KPlugin DFAM = {sizeof(KPlugin), K_PLUGIN_ABI, 19, K_PLUG_SYNTH, &DFAM_DESC, &DFAM_DSP,
                             FS, MFM_DRIFT_RAM + MFM_SM_RAM, 80, 0, 0, &DFAM_EXT};   /* fm1-emu (2026-12-19, measure-plugin.sh's
                                       * keys, the engine picked with its Seq Bass sound, checked on the screen): ~22.6 k instructions a
                                       * block, >= 71 us (Mutter 13 and 14 alike); declared 80 (a lower bound: room). (The ~11.5 k of before was an older image) */

KREISEL_PLUGIN_EXPORT const KPlugin *kreisel_plugin(void) { return &DFAM; }
