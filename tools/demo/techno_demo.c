/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "NACHTZUG" (second version, 14 Dec 2026) (MUCKE TECHNO; F minor, 130 BPM): only MuckeFM's own instruments, so it plays as soon as the
 * installer's step 2 put them on: Kiesel (drums), Stier (a rolling bass), Mutter (a 7-step metal line against the 16), Nebel
 * (the pad). An original composition of MuckeFM's. Scenes and a chain as a set: intro, groove, main, break, build, main.
 * Built and saved as acid_demo.c is (tools/make-demo.sh).
 *   techno_demo OUT.krs OUT.wav PLUGIN_DIR */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { KIES = 0, STIR = 1, MUTR = 2, NEBL = 3 };
#define DRUM 0
enum { BD = 0, B2, SD, S2, CH, OH, LT, RS };   /* Kiesel's lanes */
#include "demo_common.h"

#define F1 29
#define AB1 32
#define BB1 34
#define C2 36
#define DB2 37
#define EB2 39
#define F2 41
#define C3 48
#define DB3 49
#define EB3 51
#define F3 53
#define AB3 56
#define BB3 58
#define C4 60
#define R {-1, 0, 0}

static void chord(int t, int pat, int step, int len, int a, int b, int c, int vel)
{
    k_roll_add(&g, t, pat, step, a, len, vel); k_roll_add(&g, t, pat, step, b, len, vel); k_roll_add(&g, t, pat, step, c, len, vel);
}

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "mucke-techno.krs", *out = argc > 2 ? argv[2] : "mucke-techno.wav";
    static const char *SO[4] = {"plaits.so", "taurus.so", "dfam.so", "nebel.so"};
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
    snprintf(g.song_name, sizeof g.song_name, "NACHTZUG");
    {
        static const char *const NAME[4] = {"DRUMS", "ROLL BASS", "METALL", "NEBEL"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    g.bpm = 130; g.swing = 4;

    /* the sounds (second version, 14 Dec 2026: the instruments' genre presets, each drum lane its own, the mix as a club's: the kick
     * in front, the bass under it, the metal and the pad back in the room and the echo, slow LFOs for the night's motion) */
    sound(KIES, "");
    lane(KIES, BD, "TUNE=-5 DCAY=60 CHAR=40 TONE=40 LVL=80");    /* (third version: only the ghost kicks) */
    lane(KIES, B2, "TUNE=0 DCAY=78 CHAR=104 TONE=72 LVL=127");  /* the kick: the synthetic one, deep and fat (as Licht's) */
    lane(KIES, SD, "DCAY=52 CHAR=96 TONE=70 LVL=92");             /* a snap more than a snare */
    lane(KIES, S2, "DCAY=60 CHAR=110 TONE=80 LVL=88");
    lane(KIES, CH, "TONE=58 DCAY=24 CHAR=80 LVL=62 DENS=118");    /* short, darker, now and then one left out */
    lane(KIES, OH, "TONE=56 DCAY=50 CHAR=76 LVL=58");
    lane(KIES, LT, "TUNE=-2 DCAY=74 LVL=84");
    lane(KIES, RS, "TONE=70 DCAY=28 LVL=60");
    preset(STIR, "Fat Saw");   tweak(STIR, "OCT=0 CUT=44 EMPH=30 FDCY=30 FSUS=24 LDCY=44 LSUS=50 REL=0 LVL=127");   /* (third version) full, plucked: the roll */
    preset(MUTR, "Metal");     tweak(MUTR, "SEQP=2");
    preset(NEBL, "Weite");
    for (t = STIR; t <= NEBL; t++) g.params[t][K_PAGE_SCL][0] = 5;   /* the key: F */
    g.params[MUTR][K_PAGE_SCL][4] = 6;                               /* Mutter: 7 steps against the 16 */
    g.params[NEBL][K_PAGE_LFO][0] = 3; g.params[NEBL][K_PAGE_LFO][5] = 24;   /* the pad's filter breathing over ~8 bars */
    g.params[MUTR][K_PAGE_LFO][0] = 12; g.params[MUTR][K_PAGE_LFO][5] = 14;  /* the metal moving */
    g.params[KIES][K_PAGE_MIXER][0] = 96; g.params[STIR][K_PAGE_MIXER][0] = 100; g.params[MUTR][K_PAGE_MIXER][0] = 90; g.params[NEBL][K_PAGE_MIXER][0] = 94;
    g.params[MUTR][K_PAGE_MIXER][1] = 76; g.params[MUTR][K_PAGE_MIXER][2] = 24; g.params[MUTR][K_PAGE_MIXER][3] = 34;   /* the metal right, room, echo */
    g.params[NEBL][K_PAGE_MIXER][1] = 40; g.params[NEBL][K_PAGE_MIXER][2] = 64;   /* the pad left, deep in the room */
    g.params[KIES][K_PAGE_MIXER][2] = 10;
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 70; g.params[t][K_PAGE_BUS1][1] = 70; g.params[t][K_PAGE_BUS1][2] = 34; g.params[t][K_PAGE_BUS2][0] = 50; g.params[t][K_PAGE_BUS2][1] = 44; }
    for (t = 0; t < 4; t++) { g.params[t][K_PAGE_FX][4] = K_FX_TYPES - 1; g.params[t][K_PAGE_FX][7] = 100; }   /* the channel strip */

    /* the drums: A the groove, B full, C the break, D the build ('X' strong, 'o' soft: the hats' swing in the strengths) */
    hits(0, B2, "X...X...X...X...");  hits(0, CH, "o.X.o.X.o.X.o.Xo");  hits(0, RS, "...........x....");
    hits(1, B2, "X...X...X...X...");  hits(1, S2, "....X.......X...");  hits(1, OH, "..x...x...x...x.");
    hits(1, CH, "xoXoxoXoxoXoxoXo");  hits(1, RS, ".......x..x....o");  hits(1, BD, "..............o.");
    hits(2, CH, "o.X.o.X.o.X.o.XX");  hits(2, RS, "x.....x.....x...");  hits(2, LT, "..........x..x.x");  hits(2, OH, "..............x.");
    hits(3, B2, "X...X...X...X...");  hits(3, SD, "x.x.x.x.xxxxXXXX");  hits(3, CH, "xoxoxoxoxoxoXXXX");  hits(3, OH, "..x...x...x...x.");
    k_pattern_set(&g, DRUM, 0);

    /* Stier: the rolling bass (the three sixteenths after each kick) */
    {
        static const St A[16] = {R, {F1, 0, 0}, {F1, 1, 0}, {F1, 0, 0}, R, {F1, 0, 0}, {F1, 1, 0}, {F1, 0, 0},
                                 R, {F1, 0, 0}, {F1, 1, 0}, {F1, 0, 0}, R, {F1, 0, 0}, {AB1, 1, 0}, {F1, 0, 0}};
        static const St B[16] = {R, {F1, 0, 0}, {F1, 1, 0}, {F1, 0, 0}, R, {F1, 0, 0}, {AB1, 1, 0}, {F1, 0, 0},
                                 R, {F1, 0, 0}, {C2, 1, 0}, {F1, 0, 0}, R, {EB2, 0, 0}, {C2, 1, 0}, {AB1, 0, 1}};
        static const St D[16] = {{F1, 1, 0}, {F1, 0, 0}, {F1, 0, 0}, {F1, 0, 0}, {AB1, 1, 0}, {AB1, 0, 0}, {AB1, 0, 0}, {AB1, 0, 0},
                                 {C2, 1, 0}, {C2, 0, 0}, {C2, 0, 0}, {C2, 0, 0}, {EB2, 1, 0}, {EB2, 0, 0}, {F2, 1, 0}, {F2, 1, 0}};
        line(STIR, 0, A, 16, 1); line(STIR, 1, B, 16, 1); line(STIR, 3, D, 16, 1);
        k_roll_add(&g, STIR, 2, 0, F1, 8, 100); k_roll_add(&g, STIR, 2, 8, DB2, 8, 96);   /* C: the break, long notes */
    }
    /* Mutter: seven steps of metal */
    {
        static const St M[7] = {{C3, 1, 0}, R, {F3, 0, 0}, {C3, 0, 0}, R, {AB3, 1, 0}, R};
        static const St M2[7] = {{C3, 1, 0}, {EB3, 0, 0}, {F3, 0, 0}, {C3, 1, 0}, {BB3, 0, 0}, {AB3, 1, 0}, {F3, 0, 0}};
        line(MUTR, 0, M, 7, 1); line(MUTR, 1, M2, 7, 1);
    }
    /* Nebel: Fm, Db, then Fm, Eb (A); the break's long Fm (B) */
    chord(NEBL, 0, 0, 8, F3, AB3, C4, 90); chord(NEBL, 0, 8, 8, DB3, F3, AB3, 84);
    chord(NEBL, 1, 0, 16, F3, AB3, C4, 100);
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);

    /* the scenes and the chain */
    {
        enum { O = K_SCENE_REST };
        static const uint8_t SC[7][4] = {
            {0, O, 0, O},   /* 1 intro: kick, hats, the metal */
            {0, 0, 0, O},   /* 2 groove: the bass rolls in */
            {1, 0, 0, 0},   /* 3 main: full drums, the pad */
            {1, 1, 1, 0},   /* 4 main 2: the bass moves, the metal busier */
            {2, 2, O, 1},   /* 5 break: no kick, long bass, the pad open */
            {3, 3, 1, 1},   /* 6 build: the snare roll, the bass climbs; a high-pass fading in */
            {3, O, O, O},   /* 7 (third version) a bar of stutter before main 2 */
        };
        static const KChainEntry CH[] = {{0, 4}, {1, 8}, {2, 8}, {3, 8}, {4, 4}, {5, 4}, {6, 1}, {3, 8}, {2, 8}, {1, 4}};
        int s;
        for (s = 0; s < 7; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
#define SFX(sc, eff, dep, rt, tg) (g.scene_fx[sc].mask |= (uint16_t)(1u << (eff)), g.scene_fx[sc].depth[eff] = (dep), g.scene_fx[sc].rate = (rt), g.scene_fx[sc].target = (tg))
        SFX(1, LFX_DUCK, 45, LFX_R4, LFX_T_NODRUM); SFX(2, LFX_DUCK, 50, LFX_R4, LFX_T_NODRUM); SFX(3, LFX_DUCK, 55, LFX_R4, LFX_T_NODRUM);   /* the pump */
        SFX(5, LFX_HIGH, 70, LFX_R4, LFX_T_ALL);                                                   /* the build: the fade */
        SFX(6, LFX_ROLL, 100, LFX_R8, LFX_T_ALL); SFX(6, LFX_HIGH, 90, LFX_R8, LFX_T_ALL);         /* the stutter, thinning out */
#undef SFX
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
        const int bars = 57, fr = (int)(44100.0 * 60.0 / 130.0 * 4 * bars) + 44100;
        float *buf = calloc((size_t)fr * 2, sizeof(float));
        double s2 = 0; float pk = 0;
        g.master = 100;
        if (getenv("SOLO")) { const int so = atoi(getenv("SOLO")); for (t = 0; t < 4; t++) if (t != so) g.params[t][K_PAGE_MIXER][0] = 0; }   /* (analysis) */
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
