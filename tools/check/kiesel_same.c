/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Two builds of Kiesel, the same hits: every sample equal, bit for bit (a change made for speed must not be heard).
 *   kiesel-same old.so new.so [SEED [RUNS]]
 * Each run: a fresh part, random values (their ends more often), random hits on all eight lanes with random strengths, the values
 * moved while the lanes ring, the host's modulation (cutoff, shape, the envelope) at random, hits that cut a ringing lane, the closed
 * hat over the open one; now and then a long tail. Block by block the voices' output, the amp hook and the voices' state. */
#include "kreisel_sdk.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NV 8
typedef struct { const engine_t *e; const KPlugin *p; track_t t; voice_t v[NV]; uint64_t mem[K_PART_MEM / 8]; } Side;
static Side S[2];
static int cur;
static void *pm(const void *part) { (void)part; return S[cur].mem; }
static KHostApi host;
static uint32_t rs;
static uint32_t rnd(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (uint32_t)(((uint64_t)(rs ^ rs >> 15) * n) >> 32); }

int main(int argc, char **argv)
{
    static const uint8_t notes[8] = {36, 35, 38, 40, 42, 46, 45, 37};
    const uint32_t seed = argc > 3 ? (uint32_t)strtoul(argv[3], 0, 0) : 1u, runs = argc > 4 ? (uint32_t)strtoul(argv[4], 0, 0) : 400u;
    unsigned long long samples = 0, loud = 0, hits[8] = {0};
    uint32_t run;
    int i, k;
    if (argc < 3) return 2;
    memset(&host, 0, sizeof host); host.size = sizeof host; host.part_mem = pm;
    for (i = 0; i < 2; i++) {
        void *h = dlopen(argv[1 + i], RTLD_NOW | RTLD_LOCAL);
        const KPlugin *(*get)(void) = h ? (const KPlugin *(*)(void))dlsym(h, "kreisel_plugin") : 0;
        const KPlugin *p = get ? get() : 0;
        if (!p) { printf("%s: %s\n", argv[1 + i], dlerror()); return 2; }
        S[i].p = p; S[i].e = (const engine_t *)p->dsp;
        if (p->ext && p->ext->attach) p->ext->attach(&host);
    }
    for (run = 0; run < runs; run++) {
        const int np = S[0].p->desc->nparams, busy = 4 + (int)rnd(60), blocks = rnd(12) ? 1400 : 9000;
        int b;
        rs = seed * 0x9E3779B9u + run * 7919u;
        for (i = 0; i < 2; i++) { memset(&S[i].t, 0, sizeof S[i].t); memset(S[i].v, 0, sizeof S[i].v); memset(S[i].mem, 0, sizeof S[i].mem); }
        for (k = 0; k < np; k++) {
            const KParamDesc *q = &S[0].p->desc->edit[k];
            const int r = (int)rnd(4), v = r == 0 ? q->def : r == 1 ? (rnd(2) ? q->max : q->min) : q->min + (int)rnd((uint32_t)(q->max - q->min + 1));
            S[0].t.p[P_E0 + k] = S[1].t.p[P_E0 + k] = (int16_t)v;
        }
        for (b = 0; b < blocks; b++) {
            if (b < blocks - 700 && !rnd(24)) {   /* a value moved */
                const KParamDesc *q = &S[0].p->desc->edit[k = (int)rnd((uint32_t)np)];
                S[0].t.p[P_E0 + k] = S[1].t.p[P_E0 + k] = (int16_t)(q->min + (int)rnd((uint32_t)(q->max - q->min + 1)));
            }
            if (b < blocks - 700 && !rnd((uint32_t)busy)) {   /* a hit: any voice, any lane */
                const int l = (int)rnd(8), w = (int)rnd(NV), vel = rnd(5) ? 1 + (int)rnd(127) : 127;
                hits[l]++;
                for (cur = 0; cur < 2; cur++) {
                    voice_t *v = &S[cur].v[w];
                    v->note = notes[l]; v->vel = (uint8_t)vel; v->gate = 1; v->active = 1; v->stage = 1;
                    v->pitch16 = v->pitch_cur = notes[l] * 16;
                    S[cur].e->note_on(&S[cur].t, v);
                }
            }
            for (k = 0; k < NV; k++) {
                int32_t o[2][CTL];
                vmod_t m;
                const int32_t cut = rnd(3) ? 0 : (int32_t)rnd(65536) - 32768, shp = rnd(3) ? 64 << 8 : (int32_t)rnd(128 << 8);
                if (!S[0].v[k].active && !S[1].v[k].active) continue;
                for (cur = 0; cur < 2; cur++) {
                    voice_t *v = &S[cur].v[k];
                    const int32_t env = S[cur].e->amp(&S[cur].t, v, 32767);
                    memset(o[cur], 0, sizeof o[cur]);
                    memset(&m, 0, sizeof m);
                    m.envq15 = env; m.amp0 = v->env_out; m.amp1 = mulq15(env, (int32_t)v->vel * 258); v->env_out = m.amp1;
                    m.pitch16 = v->pitch_cur; m.inc = pitch_inc((uint32_t)m.pitch16); m.shape = shp; m.cutoff = cut;
                    if (v->active) S[cur].e->render(&S[cur].t, v, o[cur], CTL, &m);
                }
                samples += CTL;
                for (i = 0; i < CTL; i++) if (o[0][i] > 300 || o[0][i] < -300) loud++;
                if (memcmp(o[0], o[1], sizeof o[0]) || memcmp(&S[0].v[k], &S[1].v[k], sizeof(voice_t))) {
                    for (i = 0; i < CTL - 1 && o[0][i] == o[1][i]; i++) {}
                    printf("DIFFERENT: seed %u run %u block %d note %d sample %d: %d %d\n", seed, run, b, S[0].v[k].note, i, o[0][i], o[1][i]);
                    return 1;
                }
            }
        }
    }
    printf("same: seed %u, %u runs, %llu samples (%.0f %% sounding), hits", seed, runs, samples, 100.0 * (double)loud / (double)(samples ? samples : 1));
    for (i = 0; i < 8; i++) printf(" %llu", hits[i]);
    printf("\n");
    return 0;
}
