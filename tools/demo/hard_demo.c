/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "BETON" (dark rumble techno; G minor, 143 BPM), the installer's first song, only MuckeFM's own instruments:
 * Mutter is the whole drum machine, as a DFAM in such a set: the kick on the quarters and pitched percussion between them in one
 * sequence, pitch and velocity a step (a softer step: lower and shorter envelopes, as the original's velocity does); Stier the
 * rumble rolling in the sixteenths after each kick; Mops an acid line (one saw, the resonance up, a short contour, slides), a slow
 * free LFO opening its filter over the bars; Nebel a dark pad in the intro and the breaks. An original composition of MuckeFM's,
 * after the dynamics of the genre (dark, the sub always there, almost no top; breaks without the kick), quoting no record.
 * Built and saved as acid_demo.c is (tools/make-demo.sh).
 *   hard_demo OUT.krs OUT.wav PLUGIN_DIR */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { MUTR = 0, STIR = 1, MOPS = 2, NEBL = 3 };
#define DRUM 0
#include "demo_common.h"

#define G1 31
#define AB1 32
#define BB1 34
#define C2 36
#define D2 38
#define EB2 39
#define F2 41
#define G2 43
#define AB2 44
#define BB2 46
#define C3 48
#define D3 50
#define EB3 51
#define F3 53
#define G3 55
#define AB3 56
#define BB3 58
#define C4 60
#define D4 62
#define F4 65
#define G4 67
#define R {-1, 0, 0}

/* a factory preset by its name, then a few values over it ("LABEL=value ...", as sound() takes them, without its reset) */
static void preset(int t, const char *name)
{
    const uint32_t uid = k_engine_uid(g.sound[t]);
    int n;
    for (n = 0; n < k_factory_count(uid); n++)
        if (!strcmp(k_factory_name(uid, n), name)) { k_factory_apply(&g, t, n); return; }
    fprintf(stderr, "no preset %s on track %d\n", name, t + 1);
    exit(1);
}
static void tweak(int t, const char *set)
{
    const KEngine *e = k_engine_at(g.sound[t]);
    const char *w = set;
    while (*w) {
        char lab[8], val[12];
        int a = 0, b = 0, k, n;
        while (*w == ' ') w++;
        if (!*w) break;
        while (*w && *w != '=' && a < 7) lab[a++] = *w++;
        lab[a] = 0;
        if (*w == '=') w++;
        while (*w && *w != ' ' && b < 11) val[b++] = *w++;
        val[b] = 0;
        k = param_index(t, lab);
        g.params[t][K_PAGE_SOUND][4 + k] = (KVal)atoi(val);
        if (e->edit[k].fmt == KF_ENUM && e->edit[k].names)
            for (n = 0; e->edit[k].names[n]; n++) if (!strcmp(e->edit[k].names[n], val)) g.params[t][K_PAGE_SOUND][4 + k] = (KVal)n;
    }
}
/* a drum-machine step: a note at a velocity (0: none) */
typedef struct { int note, vel; } Hit;
static void hitline(int t, int pat, const Hit *h)
{
    int s;
    for (s = 0; s < 16; s++) if (h[s].vel) k_roll_add(&g, t, pat, s, h[s].note + (h[s].note > G1 ? 5 : 0), 1, h[s].vel);   /* (the percussion up
                                                 * by the fifth the kick went down: FRQ1 -5 lowers every step) */
}
static void chord(int t, int pat, int step, int len, const int *notes, int n, int vel)
{
    int i;
    for (i = 0; i < n; i++) k_roll_add(&g, t, pat, step, notes[i], len, vel);
}

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "mucke-hard.krs", *out = argc > 2 ? argv[2] : "mucke-hard.wav";
    static const char *SO[4] = {"dfam.so", "taurus.so", "mops.so", "nebel.so"};
    int idx[4], t, i;
    for (t = 0; t < 4; t++) {
        char p[512];
        snprintf(p, sizeof p, "%s/%s", argc > 3 ? argv[3] : ".", SO[t]);
        if ((idx[t] = k_plugin_load_file(p)) < 0) { fprintf(stderr, "%s refused (%d)\n", p, idx[t]); return 1; }
    }
    k_init(&g);
    for (t = 0; t < 4; t++) {
        g.sound[t] = idx[t];
        for (i = 0; i < 4; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
    }
    snprintf(g.song_name, sizeof g.song_name, "BETON");
    {
        static const char *const NAME[4] = {"MASCHINE", "RUMBLE", "SAEURE", "NEBEL"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    g.bpm = 143; g.swing = 0;

    /* the sounds: the instruments' own presets, a few values over them */
    preset(MUTR, "Kick");  tweak(MUTR, "NOIS=6 FM=10 LV2=14 FRQ2=7 FRQ1=-5 EG1=66 VDCY=70 CUT=66 RES=20 ADCY=90 VEG=50");   /* the kick deep and long (160 Hz falling
                                                 * to ~45 Hz, its tail a third of a beat), a little VCO 2 and noise for the percussion */
    preset(STIR, "Stier"); tweak(STIR, "OCT=0 DRV=64 CUT=26 EMPH=24 CAMT=20 FDCY=30 LVL=127 LSUS=118 LDCY=80 REL=1");   /* low, driven, long: the rumble */
    sound(MOPS, "OCT1=8' WAV1=Saw LV2=0 LV3=0 NOIS=0 MOD=0 CUT=26 EMPH=100 CONT=86 KTRK=1/3 FATK=0 FDCY=34 FSUS=0 GLID=30");   /* the acid */
    g.params[MOPS][K_PAGE_ENV1][0] = 0; g.params[MOPS][K_PAGE_ENV1][1] = 60; g.params[MOPS][K_PAGE_ENV1][2] = 85; g.params[MOPS][K_PAGE_ENV1][3] = 12;
    preset(NEBL, "Dunkel"); tweak(NEBL, "BRIT=30 ENS=100");
    for (t = STIR; t <= NEBL; t++) g.params[t][K_PAGE_SCL][0] = 7;   /* the key: G */
    {   /* the LFOs, free over the notes: Mops' filter opening and closing over ~8 bars, Mutter's a little */
        const KParamDesc *d = k_page_desc(K_PAGE_LFO);
        g.params[MOPS][K_PAGE_LFO][0] = 4; g.params[MOPS][K_PAGE_LFO][5] = 34; (void)d;
        g.params[MUTR][K_PAGE_LFO][0] = 10; g.params[MUTR][K_PAGE_LFO][5] = 8;
    }
    /* the mixer: loud and low; the percussion and the acid into the room and the echo, the pad deep in the room */
    g.params[MUTR][K_PAGE_MIXER][0] = 100; g.params[STIR][K_PAGE_MIXER][0] = 100; g.params[MOPS][K_PAGE_MIXER][0] = 78; g.params[NEBL][K_PAGE_MIXER][0] = 72;
    g.params[MUTR][K_PAGE_MIXER][2] = 22; g.params[MOPS][K_PAGE_MIXER][2] = 26; g.params[MOPS][K_PAGE_MIXER][3] = 30; g.params[NEBL][K_PAGE_MIXER][2] = 70;
    g.params[MOPS][K_PAGE_MIXER][1] = 42; g.params[NEBL][K_PAGE_MIXER][1] = 58;
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 70; g.params[t][K_PAGE_BUS1][1] = 72; g.params[t][K_PAGE_BUS1][2] = 30; g.params[t][K_PAGE_BUS2][0] = 50; g.params[t][K_PAGE_BUS2][1] = 46; }
    for (t = 0; t < 4; t++) { g.params[t][K_PAGE_FX][4] = K_FX_TYPES - 1; g.params[t][K_PAGE_FX][7] = 100; }   /* the channel strip */

    /* Mutter: A the main (the kick on the quarters, the percussion between), B without the kick (intro, breaks), C the build (the
     * kick every beat, the percussion rolling up), D the outro */
    {
        static const Hit A[16] = {{G1, 127}, {G3, 84}, {0, 0}, {BB3, 58}, {G1, 127}, {D4, 92}, {0, 0}, {G3, 70},
                                  {G1, 127}, {F4, 86}, {0, 0}, {BB3, 58}, {G1, 127}, {D4, 92}, {G3, 52}, {G4, 76}};
        static const Hit B[16] = {{0, 0}, {G3, 84}, {G3, 40}, {BB3, 58}, {0, 0}, {D4, 92}, {0, 0}, {G3, 70},
                                  {0, 0}, {F4, 86}, {G3, 40}, {BB3, 58}, {0, 0}, {D4, 92}, {G3, 52}, {G4, 76}};
        static const Hit C[16] = {{G1, 127}, {G3, 60}, {G3, 66}, {BB3, 70}, {G1, 127}, {BB3, 72}, {C4, 76}, {D4, 80},
                                  {G1, 127}, {D4, 84}, {F4, 88}, {F4, 92}, {G1, 127}, {G4, 100}, {G4, 110}, {G4, 120}};
        static const Hit D[16] = {{G1, 127}, {0, 0}, {0, 0}, {BB3, 50}, {G1, 127}, {0, 0}, {0, 0}, {G3, 60},
                                  {G1, 127}, {0, 0}, {0, 0}, {BB3, 50}, {G1, 127}, {D4, 70}, {0, 0}, {0, 0}};
        hitline(MUTR, 0, A); hitline(MUTR, 1, B); hitline(MUTR, 2, C); hitline(MUTR, 3, D);
    }
    /* Stier: A the rumble, the three sixteenths after each kick; B the break's drone; C the build climbing */
    {
        static const St A[16] = {R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0},
                                 R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, R, {G1, 0, 0}, {G1, 1, 0}, {AB1, 0, 0}};
        static const St C[16] = {R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, R, {BB1, 0, 0}, {BB1, 1, 0}, {BB1, 0, 0},
                                 R, {C2, 0, 0}, {C2, 1, 0}, {C2, 0, 0}, R, {D2, 0, 0}, {F2, 1, 0}, {G2, 1, 0}};
        line(STIR, 0, A, 16, 1); line(STIR, 2, C, 16, 1);
        k_roll_add(&g, STIR, 1, 0, G1, 16, 100);
    }
    /* Mops: the acid, A and a busier B (slides: into the next note, legato, gliding) */
    {
        static const St A[16] = {{G2, 0, 0}, R, {G3, 1, 0}, {G2, 0, 0}, {BB2, 0, 1}, R, {G2, 0, 0}, {F3, 1, 0},
                                 {G2, 0, 0}, {G2, 0, 0}, {D3, 1, 0}, R, {G2, 0, 1}, {AB2, 0, 0}, {G3, 1, 0}, R};
        static const St B[16] = {{G2, 0, 0}, {G3, 1, 0}, R, {G2, 0, 1}, {C3, 0, 0}, {BB2, 0, 0}, {G3, 1, 0}, R,
                                 {G2, 0, 0}, R, {F3, 1, 1}, {G3, 0, 0}, {D3, 0, 0}, R, {BB2, 1, 1}, {AB2, 0, 0}};
        line(MOPS, 0, A, 16, 1); line(MOPS, 1, B, 16, 1);
    }
    /* Nebel: Gm (A), Eb (B), a bar each, long */
    {
        static const int GM[3] = {G3, BB3, D4}, EBM[4] = {EB3, G3, BB3, D4};
        chord(NEBL, 0, 0, 16, GM, 3, 90); chord(NEBL, 1, 0, 16, EBM, 4, 84);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);

    /* the scenes and the chain */
    {
        enum { O = K_SCENE_REST };
        static const uint8_t SC[8][4] = {
            {1, O, O, 0},   /* 1 intro: the percussion, the pad */
            {0, 0, O, O},   /* 2 the kick and the rumble */
            {0, 0, 0, O},   /* 3 the acid comes in */
            {0, 0, 1, 0},   /* 4 main: the acid busier, the pad under it */
            {1, 1, 0, 1},   /* 5 break: no kick, the rumble a drone, the pad on Eb */
            {2, 2, 1, 1},   /* 6 build: the kick on every beat, the percussion and the rumble climbing */
            {0, 0, 1, O},   /* 7 main 2: dry and hard */
            {3, 0, O, 0},   /* 8 outro */
        };
        static const KChainEntry CH[] = {{0, 8}, {1, 8}, {2, 8}, {3, 16}, {4, 8}, {5, 4}, {6, 16}, {3, 8}, {7, 8}};
        int s;
        for (s = 0; s < 8; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
        for (i = 0; i < (int)(sizeof CH / sizeof CH[0]); i++) g.chain[i] = CH[i];
        g.chain_loop = 1;
    }
    {
        static uint8_t buf[8192];
        static KApp back;
        const size_t n = k_song_save(&g, buf, sizeof buf);
        FILE *f;
        if (!n || n > 3584 || k_song_load(&back, buf, n) != K_SONG_OK) { fprintf(stderr, "the song does not fit or load: %zu bytes\n", n); return 1; }
        if (!(f = fopen(krs, "wb"))) { perror(krs); return 1; }
        fwrite(buf, 1, n, f); fclose(f);
        printf("%s: %zu bytes, chain %d entries\n", krs, n, k_chain_len(&back));
    }
    {
        static KAudio a;
        const int bars = 76, fr = (int)(44100.0 * 60.0 / 143.0 * 4 * bars) + 44100;
        float *buf = calloc((size_t)fr * 2, sizeof(float));
        double s2 = 0; float pk = 0;
        g.master = 100;   /* (the render as heard at the top of MASTER: the song file keeps none) */
        if (getenv("SOLO")) { const int so = atoi(getenv("SOLO")); for (t = 0; t < 4; t++) if (t != so) g.params[t][K_PAGE_MIXER][0] = 0; }   /* (analysis: one track alone) */
        k_audio_init(&a, 44100); k_audio_sync(&a, &g);
        g.playing = 1; g.chain_play = 1; k_audio_sync(&a, &g);
        for (i = 0; i < fr; i += 735) {
            const int n = fr - i < 735 ? fr - i : 735;
            if (i >= fr - 44100 && g.playing) { g.playing = 0; k_audio_sync(&a, &g); }
            k_audio_render(&a, buf + 2 * i, (size_t)n);
        }
        for (i = 0; i < 2 * fr; i++) { s2 += (double)buf[i] * buf[i]; if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]); }
        wav(out, buf, fr);
        printf("%s: %d bars, %.1f dB RMS, peak %.1f dBFS\n", out, bars, 10 * log10(s2 / (2.0 * fr) + 1e-30), 20 * log10(pk + 1e-12));
        free(buf);
    }
    return 0;
}
