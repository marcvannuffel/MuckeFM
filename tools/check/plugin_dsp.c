/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Our instruments' DSP, played directly (tools/check-plugins.sh runs it on each plugin's desktop build):
 *   plugin-dsp plugin.so ...
 * A host of our own around the engine (a part with its values, one voice, a part's memory, the amp hook, block and post), so
 * the numbers are the DSP's alone. Checked:
 * - the ladder (Mops, Stier, Mutter) at its lowest cutoff: it makes no DC of its own on a held note (its mean against its level), and when the input
 *   stops while the note holds the filter rings out to silence (no state left hanging);
 * - knob smoothing (Mops, Stier, Mutter: CUT; Nebel: BRIT): a knob turned fast while a note holds moves the sound over
 *   ~100 ms, not in a block, and lands where the new value sounds; a jump of the stored value (a lock, also on a slide note; a
 *   recall) and a new note (not a slide) have the value at once (MFM_SM_JUMP).
 * Exit status 0 only when every check passes. */
#include "kreisel_sdk.h"
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define MS(x) ((x) * 441 / 10)            /* samples in x ms */
#define NMAX (44100 * 4)

static int fails;
static uint64_t mem[K_PART_MEM / 8];
static void *pm(const void *part) { (void)part; return mem; }
static KHostApi host;

typedef struct {
    const KPlugin *p;
    const engine_t *e;
    track_t t;
    voice_t v;
    float out[NMAX];
    int n;
} Run;
static Run R, Q;   /* (big: static) */

static int find(const Run *r, const char *label)
{
    int k;
    for (k = 0; k < r->p->desc->nparams; k++) if (!strcmp(r->p->desc->edit[k].label, label)) return k;
    printf("  (no %s on %s)\n", label, r->p->desc->name);
    return -1;
}
static void set(Run *r, const char *label, int value)
{
    const int k = find(r, label);
    if (k >= 0) r->t.p[P_E0 + k] = (int16_t)value;
}
/* values a plugin's checks set over its defaults (a label and a value each, 0 ends them) */
static const char *xl[10];
static int xv[10];

/* a fresh part (its memory zeroed, as the host does when the track takes the engine) at the engine's defaults; the track's ENV 1 a gate */
static void fresh(Run *r, const KPlugin *p)
{
    int k;
    memset(&r->t, 0, sizeof r->t); memset(&r->v, 0, sizeof r->v); memset(mem, 0, sizeof mem);
    r->p = p; r->e = (const engine_t *)p->dsp; r->n = 0;
    for (k = 0; k < p->desc->nparams; k++) r->t.p[P_E0 + k] = p->desc->edit[k].def;
    r->t.p[P_ATK] = 0; r->t.p[P_DEC] = 64; r->t.p[P_SUS] = 127; r->t.p[P_REL] = 0;
    for (k = 0; k < 10 && xl[k]; k++) set(r, xl[k], xv[k]);
}
static void note(Run *r, int key, int legato)
{
    r->v.note = (uint8_t)key; r->v.vel = 100; r->v.gate = 1; r->v.legato = (uint8_t)legato; r->v.pitch16 = r->v.pitch_cur = key * 16;
    if (!r->v.active) { r->v.active = 1; r->v.stage = 1; r->v.age++; }
    if (r->e->note_on) r->e->note_on(&r->t, &r->v);
}
/* ms more of the part's output */
static void play(Run *r, int ms)
{
    const int end = r->n + MS(ms);
    while (r->n < end && r->n + CTL <= NMAX) {   /* (to the end of the last block that starts before it) */
        int32_t o[CTL];
        uint32_t i;
        memset(o, 0, sizeof o);
        if (r->v.active) {
            vmod_t m;
            const int32_t env = r->e->amp ? r->e->amp(&r->t, &r->v, 32767) : 32767;
            if (r->e->block) r->e->block(&r->t);
            memset(&m, 0, sizeof m);
            m.envq15 = env; m.amp0 = r->v.env_out; m.amp1 = mulq15(env, (int32_t)r->v.vel * 258); r->v.env_out = m.amp1;
            m.pitch16 = r->v.pitch_cur; m.inc = pitch_inc((uint32_t)m.pitch16); m.shape = 64 << 8;
            if (r->v.active) r->e->render(&r->t, &r->v, o, CTL, &m);
        }
        if (r->e->post) r->e->post(&r->t, o, CTL);
        for (i = 0; i < CTL; i++) r->out[r->n + (int)i] = (float)o[i];
        r->n += CTL;
    }
}

static double mean(const Run *r, int a, int b) { double s = 0; int i; for (i = MS(a); i < MS(b); i++) s += r->out[i]; return s / (MS(b) - MS(a)); }
static double rms(const Run *r, int a, int b) { double s = 0; int i; for (i = MS(a); i < MS(b); i++) s += (double)r->out[i] * r->out[i]; return sqrt(s / (MS(b) - MS(a))); }
static double peak(const Run *r, int a, int b) { double s = 0; int i; for (i = MS(a); i < MS(b); i++) if (fabs(r->out[i]) > s) s = fabs(r->out[i]); return s; }
/* the brightness: the level of the first difference (a 6 dB/oct tilt) over the level, in dB */
static double bright(const Run *r, int a, int b)
{
    double s = 0;
    int i;
    for (i = MS(a) + 1; i < MS(b); i++) { const double d = (double)r->out[i] - r->out[i - 1]; s += d * d; }
    return 10 * log10(s / (MS(b) - MS(a)) + 1e-9) - 20 * log10(rms(r, a, b) + 1e-9);   /* (against the level: the tilt alone) */
}
static void check(int ok, const char *who, const char *what, double a, double b)
{
    printf("  %s %s: %s (%.2f %.2f)\n", ok ? "ok  " : "FAIL", who, what, a, b);
    if (!ok) fails++;
}

/* the ladder: no DC of its own on a held note at a low cutoff, and a tail that dies when the input stops */
static void ladder(const KPlugin *p, const char *cut, const char *res, const char *camt, int key,
                   const char *const *mute, double tail)
{
    const char *who = p->desc->name;
    /* CUT at its bottom (~20 Hz, below the note), no emphasis, no contour: what comes out is mostly what the ladder keeps of the
     * input's low end, and a DC it makes itself shows as a mean as large as the level (before Mops 8, Stier 9, Mutter 14) */
    fresh(&R, p); set(&R, cut, 0); set(&R, res, 0); set(&R, camt, 0);
    note(&R, key, 0); play(&R, 1500);
    {
        const double mn = mean(&R, 500, 1500), lv = rms(&R, 500, 1500);
        check(fabs(mn) <= 0.05 * lv + 64.0, who, "the ladder adds no DC to a held note at a low cutoff (mean, rms)", mn, lv);
    }
    if (mute) {   /* the input off (WAV1 Off, the levels 0), the note held: the filter's state rings out */
        int k;
        for (k = 0; mute[k]; k++) set(&R, mute[k], mute[k][0] == 'W' ? 4 : 0);
        play(&R, 300);
        check(peak(&R, 1700, 1800) <= tail, who, "the tail dies when the input stops (peak 200 ms on, the VCA still open; before)", peak(&R, 1700, 1800),
              peak(&R, 1400, 1500));
    }
}

/* smoothing: CUT (or BRIT) from lo to hi while a note holds; then a new note after a change */
static void smooth(const KPlugin *p, const char *cut, int lo, int hi, int key)
{
    const char *who = p->desc->name;
    double b0, b1, b2, bq, bh, bn;
    int v;
    /* the references: the new value all along, the note held (bh) or struck again at 1 s (bn) */
    fresh(&Q, p); set(&Q, cut, hi);
    note(&Q, key, 0); play(&Q, 1800);
    bq = bright(&Q, 1500, 1800); bh = bright(&Q, 1003, 1043);
    fresh(&Q, p); set(&Q, cut, hi);
    note(&Q, key, 0); play(&Q, 1000); note(&Q, key, 0); play(&Q, 800);
    bn = bright(&Q, 1003, 1043);
    /* a knob turned fast while the note holds: two units every two blocks, lo to hi in ~45 ms */
    fresh(&R, p); set(&R, cut, lo);
    note(&R, key, 0); play(&R, 1000);
    for (v = lo + 2; v <= hi; v += 2) { set(&R, cut, v); play(&R, 1); }
    set(&R, cut, hi); play(&R, 800);
    b0 = bright(&R, 900, 1000); b1 = bright(&R, 1000, 1008); b2 = bright(&R, 1500, 1800);
    check(b2 - b0 > 3.0 && b1 - b0 < 0.25 * (b2 - b0), who, "a knob turned while a note holds moves the sound slowly (first 8 ms, of the whole, dB)",
          b1 - b0, b2 - b0);
    check(fabs(b2 - bq) < 1.0, who, "and lands where the new value is (dB)", b2, bq);
    /* a fast flick: 16 at a time (two accelerated detents in one pass of the knobs, 8 each), still a turn: it glides */
    fresh(&R, p); set(&R, cut, lo);
    note(&R, key, 0); play(&R, 1000);
    for (v = lo + 16; v < hi; v += 16) { set(&R, cut, v); play(&R, 1); }
    set(&R, cut, hi); play(&R, 800);
    b0 = bright(&R, 900, 1000); b1 = bright(&R, 1000, 1008); b2 = bright(&R, 1500, 1800);
    check(b2 - b0 > 3.0 && b1 - b0 < 0.25 * (b2 - b0), who, "a fast flick (16 a step) glides too (first 8 ms, of the whole, dB)",
          b1 - b0, b2 - b0);
    /* a lock of 30 (over MFM_SM_JUMP) while the note holds: there at once */
    {
        double bl;
        fresh(&Q, p); set(&Q, cut, lo + 30);
        note(&Q, key, 0); play(&Q, 1100);
        bl = bright(&Q, 1003, 1043);
        fresh(&R, p); set(&R, cut, lo);
        note(&R, key, 0); play(&R, 1000);
        set(&R, cut, lo + 30); play(&R, 100);
        b1 = bright(&R, 1003, 1043);
        check(fabs(b1 - bl) < 1.0, who, "a lock of 30 is there at once (40 ms from 3 ms on, the same all along, dB)", b1, bl);
    }
    /* the stored value jumps while the note holds (a step's lock on a slide, a sound recalled): there within a block */
    fresh(&R, p); set(&R, cut, lo);
    note(&R, key, 0); play(&R, 1000);
    set(&R, cut, hi); play(&R, 800);
    b1 = bright(&R, 1003, 1043);
    check(fabs(b1 - bh) < 1.5, who, "a jump of the stored value (a lock, a recall) is there at once (40 ms from 3 ms on, the same all along, dB)", b1, bh);
    fresh(&R, p); set(&R, cut, lo);
    note(&R, key, 0); play(&R, 1000);
    set(&R, cut, hi); note(&R, key, 1); play(&R, 800);
    b1 = bright(&R, 1003, 1043);
    {   /* (Mutter strikes every note, a slide too: its reference is the struck one) */
        const double bs = strcmp(who, "Mutter") ? bh : bn;
        check(fabs(b1 - bs) < 1.5, who, "a slide note with a lock has it at once (40 ms from 3 ms on, dB)", b1, bs);
    }
    /* the value changed as the note is struck again: the new note has it at once */
    fresh(&R, p); set(&R, cut, lo);
    note(&R, key, 0); play(&R, 1000);
    set(&R, cut, hi); note(&R, key, 0); play(&R, 800);
    b1 = bright(&R, 1003, 1043);
    check(fabs(b1 - bn) < 1.5, who, "a new note has the new value at once (its first 40 ms, the same with the value all along, dB)", b1, bn);
}

int main(int argc, char **argv)
{
    int a;
    memset(&host, 0, sizeof host);
    host.size = sizeof host; host.version = K_HOST_API_VERSION; host.fs = 44100; host.voices = 1; host.part_mem = pm;
    for (a = 1; a < argc; a++) {
        void *h = dlopen(argv[a], RTLD_NOW | RTLD_LOCAL);
        kreisel_plugin_fn f = h ? (kreisel_plugin_fn)dlsym(h, KREISEL_PLUGIN_ENTRY) : 0;
        const KPlugin *p = f ? f() : 0;
        const char *nm;
        if (!p || !p->dsp) { printf("%s: not loaded\n", argv[a]); fails++; continue; }
        nm = p->desc->name;
        if (p->ext && p->ext->attach) p->ext->attach(&host);
        memset(xl, 0, sizeof xl);
        if (!strcmp(nm, "Mops")) {
            static const char *const MUTE[] = {"WAV1", "LV2", "LV3", "NOIS", 0};
            printf("%s\n", nm);
            xl[0] = "KTRK"; xv[0] = 0; xl[1] = "LV2"; xv[1] = 0;   /* (one oscillator: no beat to move the measures) */
            ladder(p, "CUT", "EMPH", "CONT", 45, MUTE, 16.0);   /* (under -72 dB: the rounding's dead band; before: stuck at the DC, ~2300) */
            smooth(p, "CUT", 45, 105, 57);
        } else if (!strcmp(nm, "Stier")) {
            printf("%s\n", nm);
            xl[0] = "LSUS"; xv[0] = 127; xl[1] = "BAL"; xv[1] = 0;   /* (VCO 1 alone: no beat) */
            ladder(p, "CUT", "EMPH", "CAMT", 33, 0, 0);   /* (Stier's input never stops: DC only) */
            smooth(p, "CUT", 40, 100, 45);
        } else if (!strcmp(nm, "Mutter")) {
            static const char *const MUTE[] = {"LV1", "NOIS", 0};
            printf("%s\n", nm);
            xl[0] = "ADCY"; xv[0] = 127; xl[1] = "VEG"; xv[1] = 0;   /* (steady: no pitch sweep, no FM, no noise) */
            xl[2] = "EG1"; xv[2] = 0; xl[3] = "EG2"; xv[3] = 0; xl[4] = "FM"; xv[4] = 0; xl[5] = "NOIS"; xv[5] = 0; xl[6] = "NMOD"; xv[6] = 0; xl[7] = "LV2"; xv[7] = 0; xl[8] = "WAVE"; xv[8] = 3;   /* (one VCO, a square: no beat) */
            ladder(p, "CUT", "RES", "VEG", 36, MUTE, 2.0);    /* (before: stuck at -6, ~-80 dB; now 0) */
            smooth(p, "CUT", 50, 127, 48);
        } else if (!strcmp(nm, "Nebel")) {
            printf("%s\n", nm);
            xl[0] = "ATK"; xv[0] = 0; xl[1] = "DRFT"; xv[1] = 0;   /* (no drift: the measures stay put) */
            smooth(p, "BRIT", 20, 110, 60);
        }
    }
    printf(fails ? "plugin-dsp: %d FAILED\n" : "plugin-dsp: all passed\n", fails);
    return fails != 0;
}
