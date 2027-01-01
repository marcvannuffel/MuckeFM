/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Two builds of one of our instruments, the same playing over minutes: every sample, every voice's state and every part's memory equal after
 * each block, whatever is silent at the time (synth_same.c and kiesel_same.c play one voice or one part; this one plays two parts with all
 * their voices, as the host does).     plugin-same old.so new.so [SEED [RUNS]]     (tools/check/plugin_same.sh)
 * A run, some 40 s of sound: a factory preset or random values; then by chance, at every block: notes, chords, slides, releases, steals and
 * retriggers (the host's keep), values moved, each level down to 0 and up again after a while, other presets while it plays or rests, rests
 * of 1 .. 8 s, the transport stopped (every key off) and started, the track turned to the instrument anew; the host's pitch, fine tuning,
 * cutoff, shape and amplitude at random, still and moving. */
#include "kreisel_sdk.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PARTS 2
typedef struct { const engine_t *e; const KPlugin *p; track_t t[PARTS]; voice_t v[PARTS][NVOICE]; uint64_t mem[PARTS][K_PART_MEM / 8]; int post[PARTS]; } Side;
static Side S[2];
static int cur;
static void *pm(const void *t) { int i; for (i = 0; i < PARTS; i++) if (t == &S[cur].t[i]) return S[cur].mem[i]; return 0; }
static KHostApi host;
static uint32_t rs;
static uint32_t rnd(uint32_t n) { rs = rs * 1664525u + 1013904223u; return (uint32_t)(((uint64_t)(rs ^ rs >> 15) * n) >> 32); }
#define BOTH(...) do { for (cur = 0; cur < 2; cur++) { Side *s = &S[cur]; __VA_ARGS__; } } while (0)
static const KEngine *D;
static void put(int q, int k, int x) { BOTH(s->t[q].p[P_E0 + k] = (int16_t)x); }
static int pick(const KParamDesc *q)
{
    const int r = (int)rnd(4);
    return r == 0 ? q->def : r == 1 ? (rnd(2) ? q->max : q->min) : q->min + (int)rnd((uint32_t)(q->max - q->min + 1));
}
static void values(int q) { static const int E[4] = {P_ATK, P_DEC, P_SUS, P_REL}; int k; for (k = 0; k < D->nparams; k++) put(q, k, pick(&D->edit[k])); for (k = 0; k < 4; k++) { const int x = (int)rnd(128); BOTH(s->t[q].p[E[k]] = (int16_t)x); } }
static unsigned long words, unread;
static void preset(int q, const KPreset *f)   /* LABEL=V ..., over the defaults */
{
    const char *w = f->set;
    int k;
    for (k = 0; k < D->nparams; k++) put(q, k, D->edit[k].def);
    while (*w) {
        char a[24] = "", b[24] = "";
        int n = 0, ok = 0;
        sscanf(w, " %23[^= ]=%23[^ ]%n", a, b, &n);
        if (!n) break;
        for (k = 0; k < D->nparams; k++) if (!strcmp(a, D->edit[k].label)) {
            int x = atoi(b), j;
            if (D->edit[k].names) for (j = 0; D->edit[k].names[j]; j++) if (!strcmp(b, D->edit[k].names[j])) x = D->edit[k].min + j;
            put(q, k, clamp(x, D->edit[k].min, D->edit[k].max)); ok = 1;
        }
        if (!ok && a[1]) unread++;
        words++; w += n;
        while (*w == ' ') w++;
    }
}
static uint32_t age;
static void strike(int q, int i, int note, int vel)   /* kreisel_audio.c voice_start */
{
    BOTH(
        voice_t *v = &s->v[q][i];
        const int sounding = v->active && v->stage != 0, held = sounding && v->gate && v->stage < 3;
        voice_t o = *v;
        int k;
        v->note = (uint8_t)note; v->vel = (uint8_t)vel; v->legato = (uint8_t)held; v->gate = 1; v->active = 1; v->stage = 1; v->age = age;
        v->pitch16 = v->pitch_cur = note * 16; v->fine = 0;
        if (!sounding) v->env = v->env_out = 0;
        if (s->e->note_on) s->e->note_on(&s->t[q], v);
        if (sounding && !s->e->sampled) {
            for (k = 0; k < 3; k++) v->ph[k] = o.ph[k];
            for (k = 0; k < 8; k++) if (k != 2 && k != 3 && (s->e->keep >> k & 1)) v->s[k] = o.s[k];
        });
    age++;
}
int main(int argc, char **argv)
{
    const uint32_t seed = argc > 3 ? (uint32_t)strtoul(argv[3], 0, 0) : 1u, runs = argc > 4 ? (uint32_t)strtoul(argv[4], 0, 0) : 20u;
    unsigned long long samples = 0, loud = 0, notes = 0, steals = 0, rests = 0, zeros = 0, back = 0, stops = 0, pres = 0, hash = 14695981039346656037ull;
    uint32_t run;
    int i, k = 0, q, nv, np;
    const KPluginExt *x;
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
    D = S[0].p->desc; x = S[0].p->ext; np = x ? x->npresets : 0;
    nv = S[0].e->poly ? S[0].e->poly : NVOICE;
    for (run = 0; run < runs; run++) {
        int b, rest[PARTS] = {0, 0}, lev[PARTS] = {-1, -1}, was[PARTS] = {0, 0}, until[PARTS] = {0, 0}, trem[PARTS] = {32767, 32767}, move[PARTS] = {0, 0}, bend = 0, fine = 0;
        int32_t cut = 0, shp = 64 << 8;
        rs = seed * 0x9E3779B9u + run * 7919u;
        for (q = 0; q < PARTS; q++) {
            BOTH(memset(&s->t[q], 0, sizeof s->t[q]); memset(s->v[q], 0, sizeof s->v[q]); memset(s->mem[q], 0, sizeof s->mem[q]); s->post[q] = 0);
            values(q);
            if (np) preset(q, &x->presets[(run * PARTS + (uint32_t)q + seed * 5u) % (uint32_t)np]);
        }
        for (b = 0; b < 55000; b++) for (q = 0; q < PARTS; q++) {
            int32_t o[2][CTL];
            int n;
            if (!rnd(300)) { k = (int)rnd((uint32_t)D->nparams); put(q, k, pick(&D->edit[k])); }
            if (lev[q] < 0 && !rnd(1500)) {   /* a value (a level, a mix, any) to its lowest, for a while, and back where it was */
                lev[q] = k = (int)rnd((uint32_t)D->nparams); was[q] = S[0].t[q].p[P_E0 + k]; until[q] = b + 20 + (int)rnd(3000);
                put(q, k, D->edit[k].min < 0 ? 0 : D->edit[k].min); zeros++;
            } else if (lev[q] >= 0 && b >= until[q]) { put(q, lev[q], was[q]); lev[q] = -1; back++; }
            if (np && !rnd(rest[q] ? 1200 : 6000)) { preset(q, &x->presets[rnd((uint32_t)np)]); lev[q] = -1; pres++; }
            if (!rnd(9000)) { values(q); lev[q] = -1; }
            if (!rnd(30000)) BOTH(memset(s->v[q], 0, sizeof s->v[q]); memset(s->mem[q], 0, sizeof s->mem[q]); s->post[q] = 0);
            if (!rnd(400)) { bend = (int)rnd(65) - 32; fine = (int)rnd(200) - 100; }
            if (!rnd(300)) { move[q] = !rnd(3); if (rnd(2)) { cut = 0; shp = 64 << 8; } else { cut = (int32_t)rnd(65536) - 32768; shp = (int32_t)rnd(128 << 8); } }
            if (move[q]) { trem[q] = (int)rnd(32768); cut = clamp(cut + (int32_t)rnd(1001) - 500, -32768, 32767); } else if (!rnd(300)) trem[q] = rnd(3) ? 32767 : rnd(2) ? 0 : (int)rnd(32768);
            if (rest[q]) rest[q]--;
            else if (!rnd(4000)) { rest[q] = 1400 + (int)rnd(9600); rests++; BOTH(for (i = 0; i < NVOICE; i++) s->v[q][i].gate = 0); }
            else if (!rnd(50)) {   /* notes: one or a chord; a free voice, else one that sounds (a steal), at times the same one again */
                const int c = nv > 1 && !rnd(3) ? 2 + (int)rnd((uint32_t)nv) : 1, root = rnd(6) ? 24 + (int)rnd(60) : (int)rnd(128);
                for (k = 0; k < c; k++) {
                    int w = (int)rnd((uint32_t)nv);
                    for (i = 0; i < nv; i++) if (!S[0].v[q][i].active) w = i;
                    if (S[0].v[q][w].active) steals++;
                    strike(q, w, D->drum ? (int)rnd(8) : clamp(root + k * (3 + (int)rnd(3)), 0, 127), 1 + (int)rnd(127)); notes++;
                }
            } else if (!rnd(70)) { i = (int)rnd((uint32_t)nv); BOTH(s->v[q][i].gate = 0; if (s->v[q][i].stage && s->v[q][i].stage < 3) s->v[q][i].stage = 3); }
            else if (!rnd(5000)) { stops++; rest[q] = (int)rnd(900); BOTH(for (i = 0; i < NVOICE; i++) { s->v[q][i].gate = 0; }); }
            else if (!rnd(6000)) BOTH(for (i = 0; i < NVOICE; i++) if (s->v[q][i].active) s->v[q][i].stage = 4);   /* (given up by the host: its own fade) */
            for (n = 0, i = 0; i < nv; i++) n += S[0].v[q][i].active;
            BOTH(
                memset(o[cur], 0, sizeof o[cur]);
                if (s->e->block) s->e->block(&s->t[q]);
                for (i = 0; i < nv; i++) {
                    voice_t *v = &s->v[q][i];
                    vmod_t m;
                    int32_t ev;
                    if (!v->active) continue;
                    ev = v->stage == 4 ? v->env_out / 2 : 32767;
                    if (v->stage == 4 && ev < 40) { v->active = 0; v->stage = 0; v->env = v->env_out = 0; continue; }
                    if (s->e->amp) ev = s->e->amp(&s->t[q], v, ev);
                    memset(&m, 0, sizeof m);
                    m.envq15 = ev; m.amp0 = v->env_out; m.amp1 = mulq15(mulq15(ev, (int32_t)v->vel * 258), trem[q]); v->env_out = m.amp1;
                    m.pitch16 = clamp(v->pitch_cur + bend, 0, 2047); m.fine = fine; m.inc = pitch_inc((uint32_t)m.pitch16); m.shape = shp; m.cutoff = cut;
                    s->e->render(&s->t[q], v, o[cur], CTL, &m);
                }
                if (s->e->post && (n || s->post[q])) s->post[q] = s->e->post(&s->t[q], o[cur], CTL) != 0);
            samples += CTL;
            for (i = 0; i < CTL; i++) { hash = (hash ^ (uint32_t)o[1][i]) * 1099511628211ull; loud += o[0][i] > 300 || o[0][i] < -300; }
            if (memcmp(o[0], o[1], sizeof o[0]) || S[0].post[q] != S[1].post[q] || memcmp(S[0].v[q], S[1].v[q], sizeof S[0].v[q])) goto differs;
            if (D->drum || !(b & 15)) {   /* (the lanes' memory names its voice by its address: that word apart) */
                const uint8_t *m0 = (const uint8_t *)S[0].mem[q], *m1 = (const uint8_t *)S[1].mem[q];
                for (k = 0; k < (int)K_PART_MEM; k += 8) if (memcmp(m0 + k, m1 + k, 8)) {
                    uint64_t a0, a1;
                    memcpy(&a0, m0 + k, 8); memcpy(&a1, m1 + k, 8);
                    if (a1 - a0 != (uint64_t)((uint8_t *)&S[1] - (uint8_t *)&S[0])) goto differs;
                }
            }
            continue;
        differs:
            printf("DIFFERENT: seed %u run %u block %d part %d\n", seed, run, b, q);
            return 1;
        }
    }
    printf("same: seed %u, %u runs, %.0f s of a part, %.0f %% sounding, %llu notes, %llu on a sounding voice, %llu rests, %llu stops, %llu values to 0, %llu back, %llu presets (%lu words, %lu not its own), %016llx\n",
           seed, runs, (double)samples / FS, 100.0 * (double)loud / (double)(samples ? samples : 1), notes, steals, rests, stops, zeros, back, pres, words, unread, hash);
    return 0;
}
