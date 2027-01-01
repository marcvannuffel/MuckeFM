/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* STIER: a monophonic bass voice in the manner of the Moog Taurus I bass pedal synthesizer (1975), as a Fune engine plugin
 * (docs/PLUGIN_SDK.md in Fune). Integer only, so it runs on the FM-1 (no FPU, no divider). Version 1 is a first model: the
 * signal path and the controls follow what we could confirm of the original's panel; times, ranges and curves are assumptions
 * (plugins/taurus/README.md).
 *
 * Signal path, per sample at twice the host's rate (the two samples summed):
 *   VCO 1 and VCO 2 (sawtooth, or square: WAVE), VCO 2 at an interval (INTV) and detuned by BEAT cents -> balance (BAL)
 *   -> drive (DRV: a soft clip, the original's "distorted sawtooth") -> resonance make-up -> tanh -> 4-pole ladder low-pass
 *   (EMPH as feedback from the last stage; the cutoff from CUT, the keyboard (KTRK), the filter contour x CAMT and the host's
 *   cutoff modulation) -> VCA (the loudness contour) x LVL -> the host.
 * Two contours, each attack / decay to a sustain level / release (Moog style: REL On releases with the decay's time, Off in 8 ms).
 * Single triggering: a note that comes while the last is held (voice_t.legato) restarts no contour, it only glides. GLID is a
 * portamento on every note while the voice still sounds (a one-pole on the pitch, as a Moog's glide), none from silence.
 * The original has no velocity: VEL 0 undoes the host's (the amp hook), 127 lets it through.
 *
 * State: ph[0] ph[1] the two VCOs' phases, ph[2] the glided pitch (1/16 semitone, Q16; 0: none yet); s[0] s[1] s[4] s[5] the
 * ladder's stages, s[6] the filter contour, s[7] the loudness contour (Q24), all kept over a retrigger (keep); s[2] the flags
 * (bit 0 the filter contour's attack runs, bit 1 the loudness contour's), set by note_on (s[2] is never kept by the host).
 * Mono (poly 1). The voice lives while a key is held or the loudness contour sounds: the amp hook holds the host's envelope
 * open meanwhile (as Mutter does). */
#include "kreisel_sdk.h"
#include "../common/mfm_drift.h"
#include "../common/mfm_ladder.h"
#include "../common/mfm_smooth.h"
#include "taurus_tables.h"

/* (MuckeFM 0.8.0) the order of the frame's rows: SEL the filter, its contour, the VCOs; EDIT the drive, the loudness contour
 * (songs and presets find a value by its label: a new order loads them as they were; edit[] is written by these names) */
enum { T_CUT, T_EMPH, T_CAMT, T_KTRK, T_FATK, T_FDCY, T_FSUS, T_REL, T_OCT, T_INTV, T_BEAT, T_BAL,
       T_WAVE, T_DRV, T_GLID, T_LVL, T_LATK, T_LDCY, T_LSUS, T_VEL, T_N };
#define P(k) (t->p[P_E0 + (k)])
#define TAU_ONE (1 << 24)
#ifndef TAU_IN
#define TAU_IN 14                          /* the ladder's input at a quarter of the mix: headroom for the resonance in the tanh */
#endif
#define TAU_OCT_MAX ((TAU_G_N - 2) * 16)
#define TAU_P_MAX (2046 << 16)              /* the highest pitch (1/16 semitone Q16): pitch_inc's table and one above it */
#define D127(x) (((x) * 258) >> 15)          /* x / 127 without a divide: 258 / 32768 = 1 / 127.0 */
#define F_FATK 1u
#define F_LATK 2u

/* the phase increment at a pitch in 1/16 semitone, Q16: the host's table between its 1/16 semitones, interpolated */
static uint32_t tau_inc(int32_t pq)
{
    const int32_t p = clamp(pq, 0, TAU_P_MAX), i = p >> 16;
    const uint32_t a = pitch_inc((uint32_t)i), b = pitch_inc((uint32_t)i + 1u);
    return a + (uint32_t)mulsh_32((int32_t)(b - a), (uint32_t)(p & 0xFFFF), 16);
}

/* the ladder's coefficient at a cutoff in octaves over 20 Hz (Q8), interpolated in 1/16 octaves */
static int32_t tau_g(int32_t oct)
{
    const int32_t o = clamp(oct, 0, TAU_OCT_MAX), i = o >> 4, f = o & 15;
    return TAU_G[i] + (((TAU_G[i + 1] - TAU_G[i]) * f) >> 4);
}

/* a contour one block on: attack (a linear rise to the top), decay to the sustain level, release to 0 (all Q24) */
static int32_t tau_env(int32_t e, uint32_t *fl, uint32_t bit, uint32_t atk, uint32_t dcy, int32_t sus, int gate, uint32_t rel)
{
    if (!gate) { *fl &= ~bit; return mulsh_32(e, rel, 16); }
    if (*fl & bit) {
        e += (int32_t)atk;
        if (e >= TAU_ONE) { e = TAU_ONE; *fl &= ~bit; }
        return e;
    }
    return sus + mulsh_32(e - sus, dcy, 16);
}

static void tau_note_on(track_t *t, voice_t *v)
{
    if (!v->env_out) {   /* a voice from silence: the filter, the contours and the glide from rest (a retrigger keeps them) */
        v->s[0] = v->s[1] = v->s[4] = v->s[5] = 0;
        v->s[6] = v->s[7] = 0;
        v->ph[2] = 0;
        v->s[2] = 0;
    }
    if (!v->legato) {   /* single triggering: a legato note restarts no contour */
        v->s[2] = (int32_t)(F_FATK | F_LATK);
        mfm_sm_snap(t);   /* (MuckeFM, Stier 9) and takes CUT EMPH CAMT at once: a recalled sound, a step's lock (mfm_smooth.h) */
    }
}

/* the host's envelope: held at full while a key is held or the loudness contour sounds (the voice stays), then the voice is
 * let go. The host's velocity is undone as far as VEL says (the original has none) */
static int32_t tau_amp(track_t *t, voice_t *v, int32_t adsr)
{
    if (v->stage == 4) return adsr;                       /* (given up by the host: its own fade) */
    if (v->gate || (v->s[2] & (int32_t)F_LATK) || v->s[7] > (1 << 12)) {
        const int32_t vi = (int32_t)TAU_VINV[v->vel & 127];
        const int32_t f = vi + (((4096 - vi) * clamp(P(T_VEL), 0, 127)) >> 7);   /* Q12: 127 / vel .. 1 */
        v->env = 1 << 24;
        if (v->stage == 0) v->stage = 2;
        return 8 * f - ((f + 4095) >> 12);   /* (32767 f / 4096, which a very soft note took over 32 bits) */
    }
    v->active = 0; v->stage = 0; v->env = 0;
    return 0;
}

/* a VCO over the block, 2 n samples added into y: a saw, or a square, at the level l (Q15); the phase after it. The host's band-limited
 * waves, their edges worked out only beside a wrap */
static __attribute__((noinline)) int32_t tau_edge(uint32_t ph, uint32_t inc) { return osc_saw(ph, inc); }
static inline int32_t tau_saw(uint32_t ph, uint32_t inc) { return MFM_RARE(mfm_near(ph, inc)) ? tau_edge(ph, inc) : (int32_t)(ph >> 16) - 32768; }
static __attribute__((noinline)) int32_t tau_sq_edge(uint32_t ph, uint32_t inc, int32_t l) { return mulq15(osc_pulse(ph, inc, 0x80000000u), l); }
static __attribute__((noinline)) uint32_t tau_vco(int32_t *y, uint32_t ph, int32_t inc, int32_t di, int sq, int32_t l, uint32_t n)
{
    if (!l) return mfm_phase_on(ph, inc, di, n);
    if (sq) {   /* between its edges one of two values, at the level */
        const int32_t lo = mulq15(-16384, l), d = mulq15(16384, l) - lo;
#define TAU_SQ do { *y++ += MFM_RARE(mfm_near2(ph, (uint32_t)inc)) ? tau_sq_edge(ph, (uint32_t)inc, l) : lo + (((int32_t)ph >> 31) & d); ph += (uint32_t)inc; } while (0)
        do { TAU_SQ; TAU_SQ; inc += di; } while (--n);
#undef TAU_SQ
    } else do {
        *y++ += mulq15(tau_saw(ph, (uint32_t)inc), l); ph += (uint32_t)inc;
        *y++ += mulq15(tau_saw(ph, (uint32_t)inc), l); ph += (uint32_t)inc;
        inc += di;
    } while (--n);
    return ph;
}
/* the drive and the ladder's input level: 2 n samples */
static __attribute__((noinline)) void tau_drive(int32_t *y, int32_t gdrv, int32_t gin, uint32_t n)
{
    do {
        y[0] = (mfm_clip(((y[0] >> 1) * gdrv) >> 12) * gin) >> TAU_IN;
        y[1] = (mfm_clip(((y[1] >> 1) * gdrv) >> 12) * gin) >> TAU_IN;
        y += 2;
    } while (--n);
}

static void tau_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int gate = v->gate != 0, wave = P(T_WAVE), sq1 = wave == 2, sq2 = wave != 0;
    const int32_t bal = clamp(P(T_BAL), 0, 127);
    const int32_t l1 = bal > 64 ? (127 - bal) * 512 : 32767, l2 = bal < 64 ? bal * 512 : 32767;   /* Q15: both full at the middle */
    const uint32_t gdrv = 4096u + (uint32_t)clamp(P(T_DRV), 0, 127) * 160u;     /* the drive's gain 1 .. 6, Q12 */
    /* (MuckeFM, Stier 9) CUT EMPH CAMT as the DSP reads them: they glide to the stored values (~120 ms), a new note has them at once */
    const int32_t sv[MFM_SM_N] = {clamp(P(T_CUT), 0, 127), clamp(P(T_EMPH), 0, 127), clamp(P(T_CAMT), 0, 127)};
    int32_t zb[MFM_SM_N];
    const int32_t *z = mfm_sm_step(t, sv, zb, MFM_SM_N);
    const uint32_t k0 = (uint32_t)(mfm_d127(z[1], 18432) >> 8);              /* feedback 0 .. 4.5, Q12 (the edge of self-oscillation near the top) */
    const uint32_t gin = 4096u + (k0 >> 3);   /* (MuckeFM) a little make-up only: the bass thins as the emphasis rises, as on the original */
    uint32_t k;
    const int32_t base = mfm_d127(z[0], 2304) >> 8;                           /* 20 Hz .. 10 kHz, octaves Q8 */
    const int32_t camt = mfm_d127(z[2], 1792) >> 8;                           /* the contour: up to +7 octaves */
    const int32_t lvl = clamp(P(T_LVL), 0, 127) * 258;                       /* Q15 */
    const uint32_t rel = P(T_REL) ? 0u : TAU_REL_FAST;
    const int32_t det = P(T_INTV) * (1 << 20) + clamp(P(T_BEAT), 0, 50) * 10486;  /* VCO 2: semitones (16 << 16) + cents (1/100 of it) */
    uint32_t fl = (uint32_t)v->s[2];
    int32_t eF0 = v->s[6], eL0 = v->s[7], eF1, eL1;
    int32_t y[4] = {v->s[0], v->s[1], v->s[4], v->s[5]}, x[2 * CTL];
    int32_t p0 = (int32_t)v->ph[2], p1, i1, i2, di1, di2, g, dg, a, da;

    /* the contours over the block */
    {
        const uint32_t fd = TAU_DCY[clamp(P(T_FDCY), 0, 127)], ld = TAU_DCY[clamp(P(T_LDCY), 0, 127)];
        eF1 = tau_env(eF0, &fl, F_FATK, TAU_ATK[clamp(P(T_FATK), 0, 127)], fd, clamp(P(T_FSUS), 0, 127) * 132104, gate, rel ? rel : fd);
        eL1 = tau_env(eL0, &fl, F_LATK, TAU_ATK[clamp(P(T_LATK), 0, 127)], ld, clamp(P(T_LSUS), 0, 127) * 132104, gate, rel ? rel : ld);
    }
    /* the pitch: the host's note (with its bend and LFO) an octave switch away, glided */
    {
        const int32_t target = clamp(m->pitch16 + P(T_OCT) * 192, 0, 2046) << 16;
        if (p0 <= 0) p0 = target;                                             /* (from silence: at once) */
        p1 = p0 + mulsh_32(target - p0, TAU_GLD[clamp(P(T_GLID), 0, 127)], 16);
        if (p1 - target < 4096 && target - p1 < 4096) p1 = target;
    }
    /* the increments (half: two samples a host sample) and the cutoff at the block's ends, ramped across it */
    {
        const int32_t *dr = mfm_drift(t);   /* (MuckeFM) each VCO's drift, ~1.8 ct RMS, in pitch Q16 (1 ct = 10486) */
        const uint32_t a1 = tau_inc(p0 + dr[0]) >> 1, z1 = tau_inc(p1 + dr[0]) >> 1, a2 = tau_inc(p0 + det + dr[1]) >> 1, z2 = tau_inc(p1 + det + dr[1]) >> 1;
        const int32_t ktrk = clamp(P(T_KTRK), 0, 2);
        const int32_t key = ktrk ? ((((p1 >> 16) - 60 * 16) * 1365) >> 10) >> (2 - ktrk) : 0;   /* 1/16 st -> octaves Q8 (x 4/3) */
        const int32_t c = base + key + ((m->cutoff * 18) >> 8);                       /* + the host's: 0 .. 127 << 8 over 9 octaves */
        const int32_t c1 = c + ((camt * (eF1 >> 12)) >> 12);
        const int32_t g0 = tau_g(c + ((camt * (eF0 >> 12)) >> 12)), g1 = tau_g(c1);
        {   /* (MuckeFM) the emphasis alike over the cutoff (TAU_KC, as Mops') */
            const int32_t o = clamp(c1, 0, TAU_G_N * 16 - 17), ki = o >> 4, kf = o & 15;
            k = (k0 * (uint32_t)(TAU_KC[ki] + (((TAU_KC[ki + 1] - TAU_KC[ki]) * kf) >> 4))) >> 12;
        }
        i1 = (int32_t)a1; di1 = ((int32_t)z1 - (int32_t)a1) >> 5;
        i2 = (int32_t)a2; di2 = ((int32_t)z2 - (int32_t)a2) >> 5;
        g = g0; dg = (g1 - g0) >> 5;
        a = mulq15(eL0 >> 9, lvl); da = (mulq15(eL1 >> 9, lvl) - a) >> 5;     /* Q15 */
    }
    mfm_clear(x, 2 * n);
    v->ph[0] = tau_vco(x, v->ph[0], i1, di1, sq1, l1, n);
    v->ph[1] = tau_vco(x, v->ph[1], i2, di2, sq2, l2, n);
    tau_drive(x, (int32_t)gdrv, (int32_t)gin, n);
    mfm_ladder_run(x, y, g, dg, (int32_t)k, n);
    mfm_vca_run(out, x, a, da, m, n);
    v->ph[2] = (uint32_t)p1;
    v->s[0] = y[0]; v->s[1] = y[1]; v->s[4] = y[2]; v->s[5] = y[3];
    v->s[6] = eF1; v->s[7] = eL1; v->s[2] = (int32_t)fl;
}

static const engine_t TAU_DSP = {
    .name = "Stier",
    .note_on = tau_note_on,
    .render = tau_render,
    .amp = tau_amp,
    .poly = 1,               /* mono: every note on one voice, legato and glide */
    .keep = 0xF3,            /* s[0] s[1] s[4] s[5] the ladder, s[6] s[7] the contours */
    .mem = sizeof(MfmSmooth),   /* (Stier 9) the part's smoothed CUT EMPH CAMT (mfm_smooth.h) */
};

static const char *const WAVE_N[] = {"Saw", "S+Q", "Sqr", 0};   /* VCO 1 + VCO 2: both saw, saw + square, both square */
static const char *const KTRK_N[] = {"Off", "Half", "Full", 0};
static const KEngine TAU_DESC = {
    .name = "Stier",
    .uid = K_UID('s', 't', 'i', 'r'),
    .page_title = {"", "", ""},
    .edit = {
        [T_OCT] = {"OCT", KF_INT, -3, 1, 0, 0, "oct"},       /* the octave switch (the original: up an octave) */
        [T_INTV] = {"INTV", KF_SEMI, -12, 12, 0, 0, 0},       /* VCO 2's interval (the original sets it inside, per preset) */
        [T_BEAT] = {"BEAT", KF_INT, 0, 50, 6, 0, "ct"},       /* VCO 2 detuned against VCO 1 */
        [T_BAL] = {"BAL", KF_PCT, 0, 127, 64, 0, 0},         /* VCO 1 .. both .. VCO 2 */
        [T_WAVE] = {"WAVE", KF_ENUM, 0, 2, 0, WAVE_N, 0},
        [T_DRV] = {"DRV", KF_PCT, 0, 127, 30, 0, 0},         /* the oscillators' level into the filter: a soft clip */
        [T_GLID] = {"GLID", KF_PCT, 0, 127, 0, 0, 0},         /* glide 5 ms .. 1.5 s, 0 off */
        [T_LVL] = {"LVL", KF_PCT, 0, 127, 110, 0, 0},
        [T_CUT] = {"CUT", KF_PCT, 0, 127, 40, 0, 0},         /* 20 Hz .. 10 kHz */
        [T_EMPH] = {"EMPH", KF_PCT, 0, 127, 40, 0, 0},        /* resonance */
        [T_CAMT] = {"CAMT", KF_PCT, 0, 127, 70, 0, 0},        /* the filter contour, up to +7 octaves */
        [T_KTRK] = {"KTRK", KF_ENUM, 0, 2, 2, KTRK_N, 0},     /* the cutoff follows the note */
        [T_FATK] = {"FATK", KF_PCT, 0, 127, 10, 0, 0},        /* 1 ms .. 4 s */
        [T_FDCY] = {"FDCY", KF_PCT, 0, 127, 60, 0, 0},        /* 10 ms .. 10 s */
        [T_FSUS] = {"FSUS", KF_PCT, 0, 127, 30, 0, 0},
        [T_REL] = {"REL", KF_ONOFF, 0, 1, 1, 0, 0},          /* the DECAY switch: the release takes the decay's time, else 8 ms */
        [T_LATK] = {"LATK", KF_PCT, 0, 127, 5, 0, 0},
        [T_LDCY] = {"LDCY", KF_PCT, 0, 127, 60, 0, 0},
        [T_LSUS] = {"LSUS", KF_PCT, 0, 127, 110, 0, 0},
        [T_VEL] = {"VEL", KF_PCT, 0, 127, 0, 0, 0},          /* 0: no velocity (as the original) */
    },
    .macro = {T_CUT, T_EMPH, T_CAMT, T_GLID},      /* K1..K4 in the live mode */
    .nparams = T_N,
    .page2 = T_WAVE,                               /* (MuckeFM 0.8.0) the filter, its contour, the VCOs on SEL; the drive and the loudness contour on EDIT */
    .nomod = K_NOMOD_SHAPE | K_NO_AMP_PAGE | K_LFO_FREE,   /* (it reads the host's cutoff modulation; no ENV 1: its own two contours) */
    .gate = 1,
};

/* the original's three presets and its variable sound, as we read them (README: assumptions) */
static const KPreset TAU_PRESETS[] = {
    {"Stier", "OCT=-1 INTV=0 BEAT=9 BAL=64 WAVE=Saw DRV=70 GLID=0 CUT=30 EMPH=75 CAMT=95 KTRK=Full FATK=8 FDCY=82 FSUS=25 "
              "REL=1 LATK=4 LDCY=70 LSUS=100"},
    {"Tuba", "OCT=-1 INTV=0 BEAT=4 BAL=40 WAVE=S+Q DRV=20 GLID=0 CUT=24 EMPH=20 CAMT=55 KTRK=Full FATK=40 FDCY=60 FSUS=45 "
             "REL=1 LATK=30 LDCY=60 LSUS=115 LVL=127"},
    {"Bass", "OCT=-1 INTV=0 BEAT=3 BAL=50 WAVE=Saw DRV=35 GLID=0 CUT=28 EMPH=35 CAMT=80 KTRK=Full FATK=0 FDCY=50 FSUS=10 "
             "REL=0 LATK=0 LDCY=72 LSUS=0 LVL=127"},
    {"Posaune", "OCT=0 INTV=0 BEAT=7 BAL=64 WAVE=Saw DRV=45 GLID=20 CUT=38 EMPH=30 CAMT=70 KTRK=Full FATK=45 FDCY=65 FSUS=70 "
                "REL=1 LATK=25 LDCY=60 LSUS=120 LVL=90"},
    {"Variabel", "OCT=-1 INTV=0 BEAT=6 BAL=64 WAVE=Saw DRV=30 GLID=0 CUT=40 EMPH=40 CAMT=70 FATK=10 FDCY=60 FSUS=30 REL=1 "
                 "LATK=5 LDCY=60 LSUS=110"},
    /* the genres MuckeFM is for (techno, rumble, acid, dub, DnB and jungle, goa, electro, ambient, balearic): our own sketches */
    {"Rumble", "OCT=0 INTV=0 BEAT=9 BAL=64 WAVE=Saw DRV=72 GLID=0 LVL=127 CUT=32 EMPH=24 CAMT=20 KTRK=Full FATK=8 FDCY=30 FSUS=25 REL=1 LATK=4 LDCY=80 LSUS=118"},
    {"Dub Sub", "OCT=-1 INTV=0 BEAT=2 BAL=30 WAVE=Sqr DRV=32 GLID=0 CUT=27 EMPH=8 CAMT=25 KTRK=Full FATK=10 FDCY=45 FSUS=20 REL=1 LATK=12 LDCY=70 LSUS=110 LVL=127"},
    {"Reese", "OCT=-1 INTV=0 BEAT=28 BAL=64 WAVE=Saw DRV=55 GLID=15 CUT=36 EMPH=30 CAMT=25 KTRK=Full FATK=30 FDCY=70 FSUS=60 REL=1 LATK=6 LDCY=70 LSUS=115"},
    {"Goa Roll", "OCT=-1 INTV=0 BEAT=5 BAL=64 WAVE=Saw DRV=62 GLID=0 CUT=28 EMPH=45 CAMT=90 KTRK=Full FATK=0 FDCY=32 FSUS=0 REL=0 LATK=0 LDCY=48 LSUS=0 LVL=127"},
    {"Electro", "OCT=-1 INTV=0 BEAT=3 BAL=64 WAVE=Sqr DRV=45 GLID=10 CUT=30 EMPH=55 CAMT=85 KTRK=Full FATK=0 FDCY=45 FSUS=10 REL=1 LATK=0 LDCY=60 LSUS=90"},
    {"Blip", "OCT=0 INTV=12 BEAT=4 BAL=50 WAVE=S+Q DRV=48 GLID=0 CUT=56 EMPH=50 CAMT=60 KTRK=Full FATK=0 FDCY=25 FSUS=0 REL=0 LATK=0 LDCY=46 LSUS=0 LVL=127"},
    {"House", "OCT=-1 INTV=0 BEAT=4 BAL=50 WAVE=S+Q DRV=35 GLID=0 CUT=32 EMPH=25 CAMT=50 KTRK=Full FATK=0 FDCY=50 FSUS=30 REL=1 LATK=2 LDCY=65 LSUS=100 VEL=40 LVL=127"},
    {"Techno Bass", "OCT=-1 INTV=0 BEAT=4 BAL=64 WAVE=Saw DRV=80 GLID=0 LVL=127 CUT=26 EMPH=40 CAMT=85 KTRK=Full FATK=0 FDCY=28 FSUS=0 REL=0 LATK=0 LDCY=40 LSUS=0"},
    {"Trance Bass", "OCT=-1 INTV=12 BEAT=10 BAL=64 WAVE=Saw DRV=50 GLID=0 LVL=127 CUT=34 EMPH=30 CAMT=75 KTRK=Full FATK=0 FDCY=26 FSUS=10 REL=0 LATK=0 LDCY=36 LSUS=0"},
    {"Jungle Sub", "OCT=-1 INTV=0 BEAT=0 BAL=30 WAVE=Sqr DRV=20 GLID=35 LVL=127 CUT=28 EMPH=0 CAMT=10 KTRK=Full FATK=0 FDCY=60 FSUS=60 REL=1 LATK=0 LDCY=80 LSUS=120"},
    /* fat basses: both oscillators wide apart, driven into the filter, the contour short so the low end stays */
    {"Fat Saw", "OCT=-1 INTV=0 BEAT=18 BAL=64 WAVE=Saw DRV=105 GLID=0 LVL=76 CUT=50 EMPH=24 CAMT=45 KTRK=Full FATK=0 FDCY=60 FSUS=60 REL=1 LATK=0 LDCY=70 LSUS=120"},
    {"Fat Octave", "OCT=-1 INTV=-12 BEAT=5 BAL=50 WAVE=S+Q DRV=80 GLID=0 LVL=108 CUT=28 EMPH=12 CAMT=35 KTRK=Full FATK=0 FDCY=70 FSUS=50 REL=1 LATK=0 LDCY=80 LSUS=124"},
    {"Thick Square", "OCT=-1 INTV=0 BEAT=11 BAL=64 WAVE=Sqr DRV=95 GLID=0 LVL=127 CUT=38 EMPH=82 CAMT=88 KTRK=Full FATK=0 FDCY=26 FSUS=10 REL=0 LATK=0 LDCY=46 LSUS=60"},
    {"Drive Bass", "OCT=-1 INTV=7 BEAT=9 BAL=50 WAVE=Saw DRV=127 GLID=8 LVL=90 CUT=46 EMPH=50 CAMT=60 KTRK=Full FATK=0 FDCY=40 FSUS=35 REL=0 LATK=0 LDCY=60 LSUS=112"},
    {"Dirty Roll", "OCT=-1 INTV=0 BEAT=28 BAL=64 WAVE=Saw DRV=96 GLID=15 LVL=100 CUT=55 EMPH=78 CAMT=104 KTRK=Full FATK=0 FDCY=36 FSUS=14 REL=1 LATK=0 LDCY=70 LSUS=115 L.RATE=9 L.FLT=40"},
    /* (0.9.5) goa prog, EDM, industrial, body music, drum and bass: driven to the stop, the filter wide open or singing */
    {"Psy Gallop", "OCT=0 INTV=0 BEAT=3 BAL=64 WAVE=Saw DRV=120 GLID=0 LVL=127 CUT=40 EMPH=96 CAMT=120 KTRK=Full FATK=0 FDCY=38 FSUS=0 "
        "REL=0 LATK=0 LDCY=52 LSUS=50"},
    {"Main Stage", "OCT=-1 INTV=12 BEAT=30 BAL=64 WAVE=Saw DRV=127 GLID=0 LVL=110 CUT=84 EMPH=30 CAMT=80 KTRK=Full FATK=0 FDCY=50 FSUS=60 "
        "REL=1 LATK=0 LDCY=70 LSUS=120"},
    {"Body Punch", "OCT=-1 INTV=12 BEAT=3 BAL=80 WAVE=S+Q DRV=127 GLID=0 LVL=127 CUT=60 EMPH=74 CAMT=110 KTRK=Full FATK=0 FDCY=38 FSUS=0 "
        "REL=0 LATK=0 LDCY=56 LSUS=60"},
    {"Iron Works", "OCT=0 INTV=6 BEAT=50 BAL=64 WAVE=Sqr DRV=127 GLID=0 LVL=110 CUT=64 EMPH=110 CAMT=90 KTRK=Full FATK=0 FDCY=56 FSUS=40 "
        "REL=0 LATK=0 LDCY=70 LSUS=118 L.RATE=60 L.FLT=60"},
    {"Acid Pedal", "OCT=0 INTV=0 BEAT=0 BAL=0 WAVE=Saw DRV=127 GLID=40 LVL=88 CUT=40 EMPH=122 CAMT=120 KTRK=Full FATK=0 FDCY=50 FSUS=0 "
        "REL=0 LATK=0 LDCY=70 LSUS=100"},
    {"Neuro", "OCT=-1 INTV=0 BEAT=60 BAL=64 WAVE=S+Q DRV=127 GLID=20 LVL=110 CUT=60 EMPH=100 CAMT=30 KTRK=Full FATK=20 FDCY=70 "
        "FSUS=70 REL=1 LATK=0 LDCY=80 LSUS=127 L.RATE=50 L.FLT=80"},
};

#include "../common/mfm_pic.h"
/* (MuckeFM) the FM-1's frame: the picture over the knob band's rows, each row named. SEL: the filter, its contour, the VCOs; EDIT:
 * the drive, the loudness contour. The picture follows the row the knobs hold (KDraw.row): the filter's curve (CUT EMPH), the
 * contours (REL on: they release with their decay's time), the two VCOs' waves (WAVE, INTV, BAL), the wave driven into the clip
 * (DRV) */
static const KWidget TA_SQ_SOUND_W[] = {MFM_PICW(0), MFM_ROW("Filter", 2, T_CUT), MFM_ROW("Filt Env", 3, T_FATK), MFM_ROW("VCO", 4, T_OCT)};
static const KWidget TA_SQ_EDIT_W[] = {MFM_PICW(1), MFM_ROW("Drive", 2, T_WAVE), MFM_ROW("Amp Env", 3, T_LATK)};
static void ta_draw(const KDraw *g, int id, const int16_t *v, int n)
{
    const int row = mfm_row(g);
    MfmPen p;
    int rel;
    if (n < T_N || !mfm_pen(&p, g)) return;
    rel = v[T_REL] ? 1 : 0;
    if (id == 0 && row == 0) {   /* the filter; dotted where the contour opens it (CAMT), the key tracking a word */
        static const char *const KW[3] = {0, "KEY HALF", "KEY FULL"};
        mfm_filter(&p, mfm_pct(v[T_CUT], 127), mfm_pct(v[T_EMPH], 127), 0, 0);
        mfm_filter_mod(&p, mfm_pct(v[T_CUT], 127), mfm_pct(v[T_EMPH], 127), mfm_pct(v[T_CAMT], 127) * 6 / 10,
                       v[T_KTRK] >= 0 && v[T_KTRK] < 3 ? KW[v[T_KTRK]] : 0);
        mfm_filter_live(&p, mfm_pct(v[T_CUT], 127), mfm_pct(v[T_EMPH], 127), mfm_pct(v[T_CAMT], 127) * 6 / 10, 0);   /* (0.8.10) where the contour has it now */
    }
    else if (id == 0 && row == 1) {
        mfm_env(&p, mfm_pct(v[T_FATK], 127), mfm_pct(v[T_FDCY], 127), mfm_pct(v[T_FSUS], 127), rel ? mfm_pct(v[T_FDCY], 127) : 0);
        mfm_env_live(&p, mfm_pct(v[T_FATK], 127), mfm_pct(v[T_FDCY], 127), mfm_pct(v[T_FSUS], 127), rel ? mfm_pct(v[T_FDCY], 127) : 0, 3, 0);   /* (0.8.10) where it is now */
    }
    else if (id == 0) {   /* VCO 1 over VCO 2: their register (OCT) in cycles, VCO 2 its interval more; each as loud as BAL gives it;
                           * BEAT: VCO 2 again, faint and a little slower, drifting away from it */
        const int bal = mfm_pct(v[T_BAL], 127), c1 = v[T_OCT] < -3 ? 1 : 4 + v[T_OCT], c2x = c1 + c1 * v[T_INTV] / 12, c2 = c2x > 6 ? 6 : c2x;   /* (6 at most: the host's call budget) */
        mfm_mid(&p, 72); mfm_mid(&p, 28);
        mfm_wave(&p, v[T_WAVE] == 2 ? MFM_SQR : MFM_SAW, c1, 0, 1000, 72, 6 + 16 * (100 - bal) / 100, 128, K_COL_ACCENT);
        if (v[T_BEAT] > 0) mfm_wave(&p, v[T_WAVE] >= 1 ? MFM_SQR : MFM_SAW, c2 < 1 ? 1 : c2, 0, 1000 - v[T_BEAT] * 4, 28, 6 + 16 * bal / 100, 128, K_COL_FAINT);
        mfm_wave(&p, v[T_WAVE] >= 1 ? MFM_SQR : MFM_SAW, c2 < 1 ? 1 : c2, 0, 1000, 28, 6 + 16 * bal / 100, 128, K_COL_ACCENT);
    } else if (row == 1) {   /* the amplitude envelope; how much the velocity sets the level (VEL) a number */
        mfm_env(&p, mfm_pct(v[T_LATK], 127), mfm_pct(v[T_LDCY], 127), mfm_pct(v[T_LSUS], 127), rel ? mfm_pct(v[T_LDCY], 127) : 0);
        mfm_env_live(&p, mfm_pct(v[T_LATK], 127), mfm_pct(v[T_LDCY], 127), mfm_pct(v[T_LSUS], 127), rel ? mfm_pct(v[T_LDCY], 127) : 0, 2, 1);   /* (0.8.10) where it is now */
        if (v[T_VEL] > 0) mfm_tag(&p, 1, "VEL", mfm_pct(v[T_VEL], 127), "%", 0);
    } else {   /* the drive: the wave louder into the soft clip, its tops flattened at the dashed limits; then as loud as LVL sets it;
              * the glide (GLID) a number */
        const int kind = v[T_WAVE] == 2 ? MFM_SQR : MFM_SAW, amp = 20 + mfm_pct(v[T_DRV], 127) * 34 / 100;   /* (around 42: under the top line its words take) */
        int k;
        mfm_mid(&p, 42);
        for (k = 0; k < 1000; k += 50) {
            p.g->line(p.g, mfm_px(&p, k), mfm_py(&p, 76), mfm_px(&p, k + 20), mfm_py(&p, 76), K_COL_FAINT);
            p.g->line(p.g, mfm_px(&p, k), mfm_py(&p, 8), mfm_px(&p, k + 20), mfm_py(&p, 8), K_COL_FAINT);
        }
        for (k = 0; k <= 48; k++) {
            int y = mfm_wave_at(kind, k * 256 * 3 / 48, 128) * amp / 100;
            y = y > 34 ? 34 + (y - 34) / 4 : y < -34 ? -34 + (y + 34) / 4 : y;
            y = y * mfm_pct(v[T_LVL], 127) / 100;
            mfm_to(&p, k * 1000 / 48, 42 + y, K_COL_ACCENT, 1);
        }
        mfm_lift(&p);
        if (v[T_GLID] > 0) mfm_tag(&p, 1, "GLIDE", mfm_pct(v[T_GLID], 127), "%", 0);
    }
}
/* (MuckeFM) the pages on other screens: an oscilloscope over the knobs, four a row in edit[]'s order (the knobs take them so) */
static const KWidget TA_SOUND_W[] = {{K_W_SCOPE, K_ST_FLAT, -1, 0, 0, 4, 2, 0}, MFM_SROW(2, T_CUT), MFM_SROW(3, T_FATK), MFM_SROW(4, T_OCT)};
static const KWidget TA_EDIT_W[] = {{K_W_SCOPE, K_ST_FLAT, -1, 0, 0, 4, 2, 0}, MFM_SROW(2, T_WAVE), MFM_SROW(3, T_LATK)};
static const KLayout TA_LAYOUTS[] = {
    {K_SCR_SQUARE, K_LPAGE_SOUND, 5, 5, (uint8_t)(sizeof TA_SQ_SOUND_W / sizeof TA_SQ_SOUND_W[0]), TA_SQ_SOUND_W},
    {K_SCR_SQUARE, K_LPAGE_EDIT, 5, 4, (uint8_t)(sizeof TA_SQ_EDIT_W / sizeof TA_SQ_EDIT_W[0]), TA_SQ_EDIT_W},
    {K_SCR_ANY, K_LPAGE_SOUND, 4, 5, (uint8_t)(sizeof TA_SOUND_W / sizeof TA_SOUND_W[0]), TA_SOUND_W}, {K_SCR_ANY, K_LPAGE_EDIT, 4, 4, (uint8_t)(sizeof TA_EDIT_W / sizeof TA_EDIT_W[0]), TA_EDIT_W}};
/* (0.8.10) for the pictures (KPluginExt.live): 0 the filter contour, 1 the loudness contour (0 .. 1000), 2 the loudness's stage,
 * 3 the filter contour's (0 attack, 1 decay and sustain, 2 release) */
static int ta_live(const void *part, const void *voice, int16_t *o, int n)
{
    const voice_t *v = (const voice_t *)voice;
    uint32_t fl;
    (void)part;
    if (!v || n < 4) return 0;   /* (no ENV 1 page: nothing to say without a voice) */
    fl = (uint32_t)v->s[2];
    o[0] = mfm_q24(v->s[6]); o[1] = mfm_q24(v->s[7]);
    o[2] = (int16_t)((fl & F_LATK) ? 0 : v->gate ? 1 : 2);
    o[3] = (int16_t)((fl & F_FATK) ? 0 : v->gate ? 1 : 2);
    return 4;
}
static const KPluginExt TAU_EXT = {
    .size = sizeof(KPluginExt), .version = K_PLUGIN_EXT_VERSION,
    .attach = mfm_attach,
    .layouts = TA_LAYOUTS, .nlayouts = (uint8_t)(sizeof TA_LAYOUTS / sizeof TA_LAYOUTS[0]), .draw = ta_draw,
    .presets = TAU_PRESETS, .npresets = (uint8_t)(sizeof TAU_PRESETS / sizeof TAU_PRESETS[0]),
    .live = ta_live,
};

static const KPlugin TAU = {sizeof(KPlugin), K_PLUGIN_ABI, 20, K_PLUG_SYNTH, &TAU_DESC, &TAU_DSP,
                            FS, MFM_DRIFT_RAM + MFM_SM_RAM, 65, 0, 0, &TAU_EXT};   /* fm1-emu: ~19.2 k instructions a block, >= 60 us (measure/taurus.txt) */

KREISEL_PLUGIN_EXPORT const KPlugin *kreisel_plugin(void) { return &TAU; }
