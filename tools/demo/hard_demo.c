/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "BETON" (hard warehouse techno; G minor, 145 BPM), the installer's first song: only MuckeFM's own
 * instruments: Kiesel (the drums), Stier (the rumble under the kick), Mutter (five steps of metal against the 16), Mops (a short,
 * nasty stab). An original composition of MuckeFM's, in the style, quoting no record. Scenes and a chain as a set: intro, rumble,
 * metal, main, break, build, main. Built and saved as acid_demo.c is (tools/make-demo.sh).
 *   hard_demo OUT.krs OUT.wav PLUGIN_DIR */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { KIES = 0, STIR = 1, MUTR = 2, MOPS = 3 };
#define DRUM 0
enum { BD = 0, B2, SD, S2, CH, OH, LT, RS };   /* Kiesel's lanes */
#include "demo_common.h"

#define G1 31
#define BB1 34
#define C2 36
#define D2 38
#define F2 41
#define G2 43
#define F3 53
#define G3 55
#define A3 57
#define BB3 58
#define C4 60
#define D4 62
#define R {-1, 0, 0}

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "mucke-hard.krs", *out = argc > 2 ? argv[2] : "mucke-hard.wav";
    static const char *SO[4] = {"plaits.so", "taurus.so", "dfam.so", "mops.so"};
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
        static const char *const NAME[4] = {"DRUMS", "RUMBLE", "METALL", "STAB"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    g.bpm = 145; g.swing = 0;

    /* the sounds */
    sound(KIES, "");
    sound(STIR, "OCT=0 BEAT=4 WAVE=0 DRV=110 LVL=127 CUT=26 EMPH=58 CAMT=40 FDCY=22 LSUS=70");
    sound(MUTR, "SEQP=2 WAVE=S/S SYNC=1 FRQ1=34 FRQ2=47 EG2=30 VDCY=22 LV1=40 LV2=120 FM=88 MODE=HP CUT=84 RES=80 ADCY=26");
    sound(MOPS, "OCT1=8' WAV1=Saw OCT2=4' WAV2=Saw DET2=14 OCT3=16' WAV3=Saw DET3=-11 LV2=100 LV3=95 NOIS=0 MOD=0 CUT=46 EMPH=72 "
                "CONT=95 KTRK=2/3 FATK=0 FDCY=28 FSUS=0 GLID=0");
    g.params[MOPS][K_PAGE_ENV1][0] = 0; g.params[MOPS][K_PAGE_ENV1][1] = 34; g.params[MOPS][K_PAGE_ENV1][2] = 0; g.params[MOPS][K_PAGE_ENV1][3] = 24;   /* A D S R: short */
    for (t = STIR; t <= MOPS; t++) g.params[t][K_PAGE_SCL][0] = 7;   /* the key: G */
    g.params[MUTR][K_PAGE_SCL][4] = 4;                               /* Mutter: 5 steps against the 16 */
    g.params[KIES][K_PAGE_MIXER][0] = 104; g.params[STIR][K_PAGE_MIXER][0] = 88; g.params[MUTR][K_PAGE_MIXER][0] = 72; g.params[MOPS][K_PAGE_MIXER][0] = 88;
    g.params[MUTR][K_PAGE_MIXER][1] = 30; g.params[MUTR][K_PAGE_MIXER][3] = 34;   /* the metal left, in the delay */
    g.params[MOPS][K_PAGE_MIXER][2] = 46; g.params[MOPS][K_PAGE_MIXER][3] = 40;   /* the stab in the hall and the delay */
    for (t = 0; t < 4; t++) { g.params[t][K_PAGE_FX][4] = K_FX_TYPES - 1; g.params[t][K_PAGE_FX][7] = 100; }   /* the channel strip */

    /* the drums: A the main, B the intro, C the break, D the build */
    hits(0, BD, "X...X...X...X...");  hits(0, B2, "...o...o...o..oo");  hits(0, SD, "....x.......x...");
    hits(0, CH, "xoooxoooxoooxooo");  hits(0, OH, "..X...X...X...X.");  hits(0, RS, "......x.......x.");
    hits(1, BD, "X...X...X...X...");  hits(1, CH, "..x...x...x...x.");  hits(1, RS, "...x......x.....");
    hits(2, CH, "x.x.x.x.x.x.xxxx");  hits(2, RS, "x..x..x..x..x...");  hits(2, LT, "......x.......xx");  hits(2, OH, "..x.......x.....");
    hits(3, BD, "X...X...X...X...");  hits(3, SD, "x...x...x.x.xxxx");  hits(3, CH, "xxxxxxxxxxxxxxxx");  hits(3, S2, "........xxxxXXXX");
    k_pattern_set(&g, DRUM, 0);

    /* Stier: the rumble, the three sixteenths after each kick */
    {
        static const St A[16] = {R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0},
                                 R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}};
        static const St B[16] = {R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, R, {G1, 0, 0}, {BB1, 1, 0}, {G1, 0, 0},
                                 R, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, R, {F2, 0, 0}, {D2, 1, 0}, {BB1, 0, 1}};
        static const St D[16] = {{G1, 1, 0}, {G1, 0, 0}, {G1, 1, 0}, {G1, 0, 0}, {BB1, 1, 0}, {BB1, 0, 0}, {BB1, 1, 0}, {BB1, 0, 0},
                                 {C2, 1, 0}, {C2, 0, 0}, {C2, 1, 0}, {C2, 0, 0}, {D2, 1, 0}, {D2, 1, 0}, {F2, 1, 0}, {G2, 1, 0}};
        line(STIR, 0, A, 16, 1); line(STIR, 1, B, 16, 1); line(STIR, 3, D, 16, 1);
        k_roll_add(&g, STIR, 2, 0, G1, 16, 90);   /* C: the break, one long note growling */
    }
    /* Mutter: five steps of metal */
    {
        static const St M[5] = {{G3, 1, 0}, R, {D4, 0, 0}, {G3, 0, 0}, R};
        static const St M2[5] = {{G3, 1, 0}, {BB3, 0, 0}, {D4, 1, 0}, {G3, 0, 0}, {F3, 0, 0}};
        line(MUTR, 0, M, 5, 1); line(MUTR, 1, M2, 5, 1);
    }
    /* Mops: the stab, off the beat (A), wider (B, the break), every eighth in the build (C) */
    {
        static const St A[16] = {R, R, {G3, 1, 0}, R, R, {G3, 0, 0}, R, R, R, R, {BB3, 1, 0}, R, R, {F3, 0, 0}, R, R};
        static const St C[16] = {{G3, 1, 0}, R, {G3, 0, 0}, R, {G3, 1, 0}, R, {BB3, 0, 0}, R, {C4, 1, 0}, R, {C4, 0, 0}, R, {D4, 1, 0}, R, {D4, 1, 0}, R};
        line(MOPS, 0, A, 16, 1); line(MOPS, 2, C, 16, 1);
        k_roll_add(&g, MOPS, 1, 0, G3, 3, 127); k_roll_add(&g, MOPS, 1, 6, BB3, 3, 110); k_roll_add(&g, MOPS, 1, 12, A3, 4, 100);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);

    /* the scenes and the chain */
    {
        enum { O = K_SCENE_REST };
        static const uint8_t SC[7][4] = {
            {1, O, O, O},   /* 1 intro: kick and hats */
            {0, 0, O, O},   /* 2 rumble: the full groove, the rumble under it */
            {0, 0, 0, O},   /* 3 metal: Mutter's five steps */
            {0, 1, 1, 0},   /* 4 main: the stab, the rumble moves */
            {2, 2, 0, 1},   /* 5 break: no kick, the rumble growls, the stab wide */
            {3, 3, 1, 2},   /* 6 build: the snare roll, the rumble climbs, the stab on every eighth */
            {0, 0, 1, 0},   /* 7 main 2 */
        };
        static const KChainEntry CH[] = {{0, 4}, {1, 8}, {2, 8}, {3, 16}, {4, 8}, {5, 4}, {3, 16}, {6, 8}, {1, 4}};
        int s;
        for (s = 0; s < 7; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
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
        const int bars = 48, fr = (int)(44100.0 * 60.0 / 145.0 * 4 * bars) + 44100;
        float *buf = calloc((size_t)fr * 2, sizeof(float));
        double s2 = 0; float pk = 0;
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
