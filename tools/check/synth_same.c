/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Two builds of one of our mono synths (Stier, Mops, Mutter), the same playing: every sample equal, bit for bit (a change made for speed must
 * not be heard). Kiesel, a drum with its lanes, has its own: kiesel_same.c.
 *   synth-same old.so new.so [SEED [RUNS]]
 * Each run: a fresh part, random values (their ends more often) and a random ENV 1, notes over the whole keyboard with random
 * strengths, slides, releases, bends and fine tuning, values moved while a note holds, the host's modulation at random. */
#include "kreisel_sdk.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const engine_t *e; const KPlugin *p; track_t t; voice_t v; uint64_t mem[K_PART_MEM / 8]; } Side;
static Side S[2];
static int cur;
static void *pm(const void *part) { (void)part; return S[cur].mem; }
static KHostApi host;
static uint32_t rs;
static uint32_t rnd(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (uint32_t)(((uint64_t)(rs ^ rs >> 15) * n) >> 32); }
static int16_t pick(const KParamDesc *q)
{
    const int r = (int)rnd(4);
    return (int16_t)(r == 0 ? q->def : r == 1 ? (rnd(2) ? q->max : q->min) : q->min + (int)rnd((uint32_t)(q->max - q->min + 1)));
}
#define BOTH(...) do { for (cur = 0; cur < 2; cur++) { Side *s = &S[cur]; __VA_ARGS__; } } while (0)

int main(int argc, char **argv)
{
    static const int env[4] = {P_ATK, P_DEC, P_SUS, P_REL};
    const uint32_t seed = argc > 3 ? (uint32_t)strtoul(argv[3], 0, 0) : 1u, runs = argc > 4 ? (uint32_t)strtoul(argv[4], 0, 0) : 400u;
    unsigned long long samples = 0, loud = 0, notes = 0;
    uint32_t run;
    int i, k;
    if (argc < 3) return 2;
    memset(&host, 0, sizeof host); host.size = sizeof host; host.part_mem = pm;
    for (i = 0; i < 2; i++) {
        void *h = dlopen(argv[1 + i], RTLD_NOW | RTLD_LOCAL);
        kreisel_plugin_fn f = h ? (kreisel_plugin_fn)dlsym(h, KREISEL_PLUGIN_ENTRY) : 0;
        const KPlugin *p = f ? f() : 0;
        if (!p) { printf("%s: %s\n", argv[1 + i], dlerror()); return 2; }
        S[i].p = p; S[i].e = (const engine_t *)p->dsp;
        if (p->ext && p->ext->attach) p->ext->attach(&host);
    }
    for (run = 0; run < runs; run++) {
        const int np = S[0].p->desc->nparams, blocks = 1500;
        int b, bend = 0, fine = 0;
        rs = seed * 0x9E3779B9u + run * 7919u;
        BOTH(memset(&s->t, 0, sizeof s->t); memset(&s->v, 0, sizeof s->v); memset(s->mem, 0, sizeof s->mem));
        for (k = 0; k < np; k++) { const int16_t x = pick(&S[0].p->desc->edit[k]); BOTH(s->t.p[P_E0 + k] = x); }
        for (k = 0; k < 4; k++) { const int16_t x = (int16_t)rnd(128); BOTH(s->t.p[env[k]] = x); }
        for (b = 0; b < blocks; b++) {
            int32_t o[2][CTL];
            const int32_t cut = rnd(4) ? 0 : (int32_t)rnd(65536) - 32768, trem = rnd(8) ? 32767 : (int32_t)rnd(32768);
            if (!rnd(40)) { const int16_t x = pick(&S[0].p->desc->edit[k = (int)rnd((uint32_t)np)]); BOTH(s->t.p[P_E0 + k] = x); }
            if (!rnd(200)) { bend = (int)rnd(65) - 32; fine = (int)rnd(200) - 100; }
            if (!rnd(60) || !b) {   /* a note, or a slide to one */
                const int key = rnd(6) ? 24 + (int)rnd(60) : (int)rnd(128), vel = 1 + (int)rnd(127), leg = S[0].v.gate && rnd(2);
                notes++;
                BOTH(s->v.note = (uint8_t)key; s->v.vel = (uint8_t)vel; s->v.gate = 1; s->v.legato = (uint8_t)leg; s->v.pitch16 = s->v.pitch_cur = key * 16;
                     if (!s->v.active) { s->v.active = 1; s->v.stage = 1; s->v.age++; }
                     if (s->e->note_on) s->e->note_on(&s->t, &s->v));
            } else if (!rnd(90)) BOTH(s->v.gate = 0);
            if (!S[0].v.active && !S[1].v.active) continue;
            BOTH(
                vmod_t m;
                const int32_t ev = s->e->amp ? s->e->amp(&s->t, &s->v, 32767) : 32767;
                memset(o[cur], 0, sizeof o[cur]);
                if (s->e->block) s->e->block(&s->t);
                memset(&m, 0, sizeof m);
                m.envq15 = ev; m.amp0 = s->v.env_out; m.amp1 = mulq15(mulq15(ev, (int32_t)s->v.vel * 258), trem); s->v.env_out = m.amp1;
                m.pitch16 = s->v.pitch_cur + bend; m.fine = fine; m.inc = pitch_inc((uint32_t)clamp(m.pitch16, 0, 2047)); m.shape = 64 << 8; m.cutoff = cut;
                if (s->v.active) s->e->render(&s->t, &s->v, o[cur], CTL, &m);
                if (s->e->post) s->e->post(&s->t, o[cur], CTL));
            samples += CTL;
            for (i = 0; i < CTL; i++) if (o[0][i] > 300 || o[0][i] < -300) loud++;
            if (memcmp(o[0], o[1], sizeof o[0]) || memcmp(&S[0].v, &S[1].v, sizeof(voice_t)) || memcmp(S[0].mem, S[1].mem, sizeof S[0].mem)) {
                for (i = 0; i < CTL - 1 && o[0][i] == o[1][i]; i++) {}
                printf("DIFFERENT: seed %u run %u block %d key %d sample %d: %d %d\n", seed, run, b, S[0].v.note, i, o[0][i], o[1][i]);
                return 1;
            }
        }
    }
    printf("same: seed %u, %u runs, %llu samples (%.0f %% sounding), %llu notes\n", seed, runs, samples,
           100.0 * (double)loud / (double)(samples ? samples : 1), notes);
    return 0;
}
