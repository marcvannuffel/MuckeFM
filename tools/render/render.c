/* SPDX-License-Identifier: MPL-2.0 */
/* render: play one of our engine plugins outside Fune, with chosen parameters and notes, into a WAV (16-bit mono).
 * Built per plugin by tools/render.sh (the plugin's C file included). A simple host: one track, its voices, the amp hook,
 * the block of 32 samples; no LFO, no host envelopes beyond a gate (the engines here bring their own).
 *   render OUT.wav MS "t:note:vel:len,..." [NAME=value ...]   (times in ms; NAME a parameter's label, case-insensitive)
 * A= D= S= R= (0 .. 100, as the ENV 1 page and the presets write them; 50 each by default, as a factory preset starts) set the
 * track's ENV 1 values the engine may read (t->p[P_ATK ..], in the host's 0 .. 127: A quadratic, the others linear). */
#include PLUGIN_C
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define NV 6
static track_t T;
static voice_t V[NV];
static uint8_t partmem[K_PART_MEM] __attribute__((aligned(8)));
static void *pm(const void *p) { (void)p; return partmem; }

static void wav(const char *path, const int16_t *s, uint32_t n)
{
    FILE *f = fopen(path, "wb");
    uint32_t b = n * 2, v;
    if (!f) { perror(path); exit(1); }
    fwrite("RIFF", 1, 4, f); v = 36 + b; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); { uint16_t a = 1, c = 1, ba = 2, bits = 16; uint32_t r = 44100, br = 88200;
    fwrite(&a, 2, 1, f); fwrite(&c, 2, 1, f); fwrite(&r, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); }
    fwrite("data", 1, 4, f); fwrite(&b, 4, 1, f); fwrite(s, 2, n, f); fclose(f);
}

int main(int argc, char **argv)
{
    const KPlugin *P = kreisel_plugin();
    const KEngine *d = P->desc;
    const engine_t *e = (const engine_t *)P->dsp;
    uint32_t ms, nblk, b, i, k;
    int16_t *pcm;
    struct { int t, note, vel, len; } ev[256];
    int nev = 0, j;
    char *tok, *spec;
    static KHostApi host;
    if (argc < 4) { fprintf(stderr, "render OUT.wav MS \"t:note:vel:len,...\" [NAME=value ...]\n"); return 2; }
    ms = (uint32_t)atoi(argv[2]);
    for (k = 0; k < d->nparams; k++) T.p[P_E0 + k] = d->edit[k].def;
    T.p[P_ATK] = 32; T.p[P_DEC] = T.p[P_SUS] = T.p[P_REL] = 64;   /* (ENV 1 at 50 each: the host's env_quad / env_lin) */
    for (j = 4; j < argc; j++) {
        char *eq = strchr(argv[j], '=');
        int found = 0;
        if (!eq) continue;
        *eq = 0;
        for (k = 0; k < d->nparams; k++) if (!strcasecmp(d->edit[k].label, argv[j])) {
            int v = atoi(eq + 1), i;
            const char *const *nm = d->edit[k].names;   /* (a choice by its name, as a preset says it: OCT1=8', WAVE=Saw) */
            if (nm) for (i = 0; nm[i]; i++) if (!strcasecmp(nm[i], eq + 1)) { v = d->edit[k].min + i; break; }
            T.p[P_E0 + k] = (int16_t)v; found = 1;
        }
        if (!found && argv[j][0] && !argv[j][1] && strchr("ADSRadsr", argv[j][0])) {   /* ENV 1, as the host converts it */
            const int v = atoi(eq + 1) < 0 ? 0 : atoi(eq + 1) > 100 ? 100 : atoi(eq + 1), w = strchr("Aa", argv[j][0]) ? 0 : 1 + (int)(strchr("DSRdsr", argv[j][0]) - "DSRdsr") % 3;
            T.p[P_ATK + w] = (int16_t)(w ? (v * 127 + 50) / 100 : (v * v * 127 + 5000) / 10000); found = 1;
        }
        if (!found) { fprintf(stderr, "no parameter %s\n", argv[j]); return 2; }
    }
    spec = strdup(argv[3]);
    for (tok = strtok(spec, ","); tok && nev < 256; tok = strtok(0, ","))
        if (sscanf(tok, "%d:%d:%d:%d", &ev[nev].t, &ev[nev].note, &ev[nev].vel, &ev[nev].len) == 4) nev++;
    host.size = sizeof host; host.version = K_HOST_API_VERSION; host.fs = 44100; host.cost = 120; host.voices = NV; host.part_mem = pm;
    if (P->size > offsetof(KPlugin, ext) && P->ext && P->ext->attach) P->ext->attach(&host);
    nblk = (ms * 44100u / 1000u + CTL - 1) / CTL;
    pcm = calloc(nblk * CTL, 2);
    for (b = 0; b < nblk; b++) {
        const int now = (int)((uint64_t)b * CTL * 1000 / 44100);
        int32_t out[CTL];
        memset(out, 0, sizeof out);
        for (j = 0; j < nev; j++) {
            voice_t *v;
            if (ev[j].t + ev[j].len == now) for (i = 0; i < NV; i++) if (V[i].note == ev[j].note && V[i].gate) { V[i].gate = 0; V[i].stage = 3; }
            if (ev[j].t != now) continue;
            v = &V[0];
            if (e->poly != 1) for (i = 0; i < NV; i++) if (!V[i].active) { v = &V[i]; break; }
            v->legato = (uint8_t)(e->poly == 1 && v->gate);
            v->note = (uint8_t)ev[j].note; v->vel = (uint8_t)ev[j].vel; v->gate = 1; v->active = 1; v->stage = 1; v->age = (uint32_t)(b + 1);
            v->pitch16 = v->pitch_cur = ev[j].note * 16;
            if (e->note_on) e->note_on(&T, v);
        }
        if (e->block) e->block(&T);
        for (i = 0; i < NV; i++) {
            voice_t *v = &V[i];
            vmod_t m;
            int32_t env;
            if (!v->active) continue;
            env = v->gate ? 32767 : 0;
            if (e->amp) env = e->amp(&T, v, env);
            if (!v->active) continue;
            memset(&m, 0, sizeof m);
            m.amp0 = v->env_out; m.amp1 = mulq15(env, (int32_t)v->vel * 258); v->env_out = m.amp1;
            m.pitch16 = v->pitch_cur; m.inc = pitch_inc((uint32_t)m.pitch16); m.shape = 64 << 8; m.envq15 = env;
            e->render(&T, v, out, CTL, &m);
            if (!e->amp && !v->gate) v->active = 0;
        }
        if (e->post) e->post(&T, out, CTL);
        for (i = 0; i < CTL; i++) { int32_t s = out[i]; pcm[b * CTL + i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s); }
    }
    wav(argv[1], pcm, nblk * CTL);
    return 0;
}
