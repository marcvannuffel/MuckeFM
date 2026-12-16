/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "SPIRALE" (E, Phrygian with the major third, 142 BPM): progressive goa, an original composition of MuckeFM's (in the
 * manner of the genre, quoting no record): only MuckeFM's own instruments. Kiesel the drums, Stier the rolling bass between the kicks, Mops
 * the line (its filter locked step by step, a slow LFO over it), Mutter a modular sequence of twelve steps against everyone's sixteen: the
 * two meet again every three bars. The builds rise through the scenes' Live FX (a high-pass, their last bar a roll).
 * Built and saved as the other demos are (tools/make-demo.sh).
 *   goa_demo OUT.krs OUT.wav PLUGIN_DIR */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { KIES = 0, STIR = 1, MOPS = 2, MUTT = 3 };
#define DRUM 0
enum { BD = 0, B2, SD, S2, CH, OH, LT, RS };   /* Kiesel's lanes */
enum { FX_DIST = 1, FX_GAIN = 5, FX_FILTER = 6, FX_CRUSH = 9, FX_PHASER = 10 };
#include "demo_common.h"

typedef struct { int step, note, len, vel, cut; } Nt;   /* (step 1 .. 16; a note of 0 ends the list; cut: its filter, locked; 0 none) */
static void notes(int t, int pat, const Nt *n)
{
    for (; n->note; n++) {
        int s;
        k_roll_add(&g, t, pat, n->step - 1, n->note, n->len, n->vel);
        for (s = n->step - 1; n->cut && s < n->step - 1 + n->len && s < 16; s++)
            if (!k_lock_set(&g, t, pat << 4 | s, 0, param_index(t, "CUT"), n->cut)) { fprintf(stderr, "no room for a lock\n"); exit(1); }
    }
}
/* a long note's filter, a digit a step: 0 shut .. 9 open */
static void talk(int t, int pat, const char *cut16)
{
    int s;
    for (s = 0; s < 16; s++) if (cut16[s] != '.' && !k_lock_set(&g, t, pat << 4 | s, 0, param_index(t, "CUT"), 24 + (cut16[s] - '0') * 9)) { fprintf(stderr, "no room for a lock\n"); exit(1); }
}
static void fx(int t, int slot, int type, int a, int b, int mix) { KVal *p = g.params[t][K_PAGE_FX] + 4 * slot; p[0] = (KVal)type; p[1] = (KVal)a; p[2] = (KVal)b; p[3] = (KVal)mix; }
static void mixer(int t, int level, int pan, int s1, int s2) { KVal *p = g.params[t][K_PAGE_MIXER]; p[0] = (KVal)level; p[1] = (KVal)pan; p[2] = (KVal)s1; p[3] = (KVal)s2; }

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "spirale.krs", *out = argc > 2 ? argv[2] : "spirale.wav";
    static const char *SO[4] = {"plaits.so", "taurus.so", "mops.so", "dfam.so"};
    static const char *const NAME[4] = {"PULS", "ROLLER", "SPIRALE", "MODULAR"};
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
        snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    snprintf(g.song_name, sizeof g.song_name, "SPIRALE");
    g.bpm = 142; g.swing = 0;

    sound(KIES, "");
    lane(KIES, BD, "TONE=50 DCAY=40 CHAR=60 TUNE=0 LVL=70");
    lane(KIES, B2, "TONE=76 DCAY=64 CHAR=106 TUNE=0 LVL=127");      /* short: the bass rolls in between */
    lane(KIES, SD, "TONE=60 DCAY=48 CHAR=104 TUNE=2 LVL=92");
    lane(KIES, S2, "TONE=60 DCAY=40 CHAR=112 TUNE=4 LVL=84");
    lane(KIES, CH, "TONE=70 DCAY=12 CHAR=84 TUNE=3 LVL=48");
    lane(KIES, OH, "TONE=68 DCAY=36 CHAR=84 TUNE=2 LVL=66");
    lane(KIES, LT, "TONE=54 DCAY=50 CHAR=70 TUNE=4 LVL=80");
    lane(KIES, RS, "TONE=72 DCAY=22 CHAR=84 TUNE=4 LVL=56");
    mixer(KIES, 98, 50, 6, 0);
    sound(STIR, "OCT=-1 INTV=0 BEAT=5 BAL=58 WAVE=S+Q DRV=116 GLID=0 LVL=127 CUT=58 EMPH=30 CAMT=62 KTRK=Full FATK=0 FDCY=44 FSUS=20 REL=0 LATK=0 LDCY=72 LSUS=70");
    fx(STIR, 0, FX_DIST, 50, 48, 40);
    mixer(STIR, 84, 50, 0, 0);
    sound(MOPS, "OCT1=8' WAV1=Saw OCT2=8' WAV2=Saw DET2=9 OCT3=4' WAV3=Sqr DET3=-6 LV2=90 LV3=30 NOIS=0 MOD=0 CUT=44 EMPH=92 CONT=72 KTRK=2/3 FATK=0 FDCY=34 FSUS=10 GLID=18");
    fx(MOPS, 0, FX_DIST, 40, 56, 34);
    fx(MOPS, 1, FX_PHASER, 12, 46, 34);
    g.params[MOPS][K_PAGE_LFO][0] = 8; g.params[MOPS][K_PAGE_LFO][1] = 1; g.params[MOPS][K_PAGE_LFO][5] = 12;   /* (slow: the line opens and shuts over many bars) */
    mixer(MOPS, 78, 46, 24, 44);
    sound(MUTT, "SEQP=1+2 FRQ1=0 FRQ2=7 EG1=6 EG2=30 VDCY=40 WAVE=S/T LV1=90 LV2=100 NOIS=4 FM=64 SYNC=0 CUT=58 RES=88 MODE=LP VEG=70 FDCY=38 NMOD=6 ATK=Fast ADCY=58");
    fx(MUTT, 0, FX_PHASER, 20, 40, 30);
    g.params[MUTT][K_PAGE_LFO][0] = 14; g.params[MUTT][K_PAGE_LFO][1] = 0; g.params[MUTT][K_PAGE_LFO][5] = 16;
    g.params[MUTT][K_PAGE_SCL][4] = 12 - 1;   /* twelve steps */
    mixer(MUTT, 86, 60, 30, 40);
    for (t = STIR; t <= MUTT; t++) g.params[t][K_PAGE_SCL][0] = 4;   /* the key: E */

    hits(0, B2, "X...X...X...X...");  hits(0, CH, "..x...x...x...x.");
    hits(1, B2, "X...X...X...X...");  hits(1, SD, "....X.......X...");  hits(1, OH, "..X...X...X...X.");  hits(1, CH, "x.xxx.xxx.xxx.xx");  hits(1, RS, "...x.....x....x.");
    hits(2, CH, "x.xxx.xxx.xxx.xx");  hits(2, RS, "...x..x...x..x..");
    hits(3, B2, "X...X...X.X.XXXX");  hits(3, S2, "x...x...x.x.xxXX");  hits(3, OH, "..x...x...x...x.");
    k_pattern_set(&g, DRUM, 0);

    {   /* the bass: three sixteenths after each kick; A on the root, B turns on the flat second and the third, C held notes, D an octave up and down */
        static const int8_t P[4][12] = {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 1, 1, 1, 4, 4, 1}, {0}, {0, 0, 12, 0, 0, 12, 0, 0, 12, 1, 1, 10}};
        static const Nt C[] = {{1, 40, 16, 112, 0}, {0, 0, 0, 0, 0}};
        int p;
        for (p = 0; p < 4; p++) for (i = 0; p != 2 && i < 12; i++) k_roll_add(&g, STIR, p, i / 3 * 4 + 1 + i % 3, 40 + P[p][i], 1, i % 3 == 2 ? 122 : i % 3 ? 112 : 100);
        notes(STIR, 2, C);
        for (i = 0; i < 16; i++) { k_lock_set(&g, STIR, 2 << 4 | i, 0, param_index(STIR, "LSUS"), 110); k_lock_set(&g, STIR, 2 << 4 | i, 0, K_LOCK_LEVEL, 78); }   /* (the long note sounds on, the track's level down for it) */
    }
    {   /* the line: A circles the root, B comes down from above, C the voice over it, D the spiral up in threes */
        static const uint8_t A[16] = {64, 64, 76, 64, 65, 64, 68, 64, 71, 64, 72, 71, 68, 65, 64, 62}, B[16] = {76, 64, 77, 64, 76, 74, 72, 71, 72, 64, 71, 64, 68, 65, 68, 71},
                             D[16] = {64, 68, 71, 65, 69, 72, 68, 71, 76, 71, 76, 80, 76, 80, 83, 88};
        static const Nt C[] = {{1, 76, 5, 108, 60}, {7, 77, 2, 104, 64}, {9, 80, 4, 112, 70}, {13, 77, 2, 104, 64}, {15, 74, 2, 108, 58}, {0, 0, 0, 0, 0}};
        for (i = 0; i < 16; i++) { k_roll_add(&g, MOPS, 0, i, A[i], 1, i % 4 == 2 ? 124 : 100); k_roll_add(&g, MOPS, 1, i, B[i], 1, i % 4 == 2 ? 124 : 100); k_roll_add(&g, MOPS, 3, i, D[i], 1, i % 3 ? 100 : 122); }
        notes(MOPS, 2, C);
        talk(MOPS, 0, "0120123012342321"); talk(MOPS, 1, "4232343234543423"); talk(MOPS, 3, "0011223344556677");
    }
    {   /* Mutter: the modular sequence (twelve steps): A sparse, B full, C three long drops of the break */
        static const Nt A[] = {{1, 64, 1, 120, 0}, {4, 71, 1, 96, 0}, {6, 65, 1, 104, 0}, {9, 76, 1, 112, 0}, {11, 68, 1, 92, 0}, {0, 0, 0, 0, 0}};
        static const Nt B[] = {{1, 64, 1, 122, 0}, {2, 76, 1, 84, 0}, {3, 65, 1, 100, 0}, {4, 71, 1, 108, 0}, {6, 68, 1, 100, 0}, {7, 64, 1, 120, 0}, {8, 77, 1, 88, 0}, {9, 72, 1, 110, 0}, {11, 71, 1, 96, 0}, {12, 68, 1, 106, 0}, {0, 0, 0, 0, 0}};
        static const Nt C[] = {{1, 52, 1, 124, 0}, {7, 53, 1, 112, 0}, {10, 64, 1, 90, 0}, {0, 0, 0, 0, 0}};
        notes(MUTT, 0, A); notes(MUTT, 1, B); notes(MUTT, 2, C);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);
    {
        static const char *const SC[16] = {   /* a letter a track, '-' a rest */
            "---A", "C--A",           /*  1- 2 the modular alone, the hats */
            "A--A", "AA-A", "BB-A",   /*  3- 5 the kick, the bass, the groove */
            "BAAA", "BBBA",           /*  6- 7 the line and its turn */
            "BA-B",                   /*  8 the modular full */
            "-C-C", "-CCC",           /*  9-10 the break: a held bass, the voice */
            "C-DA", "D-DB",           /* 11-12 the build: the spiral, a high-pass rising; its last bar rolls */
            "BDAB", "BDBB",           /* 13-14 the drop, all of it */
            "BACA", "BBCB"};          /* 15-16 the voice over the groove */
        static const KChainEntry CH[] = {{0, 4}, {1, 4}, {2, 4}, {3, 4}, {4, 4}, {3, 1}, {5, 3}, {6, 1}, {5, 3}, {6, 1}, {7, 4}, {5, 3}, {6, 1},
                                         {8, 4}, {9, 8}, {10, 7}, {11, 1},
                                         {12, 3}, {13, 1}, {12, 3}, {13, 1}, {14, 3}, {15, 1}, {14, 3}, {15, 1}, {12, 3}, {13, 1}, {12, 3}, {13, 1},
                                         {7, 4}, {4, 4}, {2, 4}, {1, 4}};
        int s;
        for (s = 0; s < 16; s++) for (t = 0; t < 4; t++) g.scene[s][t] = (uint8_t)(SC[s][t] == '-' ? K_SCENE_REST : SC[s][t] - 'A');
#define SFX(sc, eff, dep, rt, tg) (g.scene_fx[sc].mask |= (uint16_t)(1u << (eff)), g.scene_fx[sc].depth[eff] = (dep), g.scene_fx[sc].rate = (rt), g.scene_fx[sc].target = (tg))
        SFX(10, LFX_HIGH, 60, LFX_R4, LFX_T_ALL);
        SFX(11, LFX_ROLL, 100, LFX_R8, LFX_T_ALL); SFX(11, LFX_HIGH, 80, LFX_R8, LFX_T_ALL);
#undef SFX
        if (sizeof CH / sizeof CH[0] > K_CHAIN) { fprintf(stderr, "the chain is too long\n"); return 1; }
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
        int bars = 0, fr;
        float *buf;
        double s2 = 0; float pk = 0;
        for (i = 0; i < k_chain_len(&g); i++) bars += g.chain[i].bars;
        fr = (int)(44100.0 * 60.0 / g.bpm * 4 * bars) + 2 * 44100;
        buf = calloc((size_t)fr * 2 + 2048, sizeof(float));
        g.master = 100; g.chain_loop = 0;
        if (getenv("SOLO")) { const int so = atoi(getenv("SOLO")); for (t = 0; t < 4; t++) if (t != so) k_mute_toggle(&g, t); }   /* (analysis) */
        k_audio_init(&a, 44100); k_audio_sync(&a, &g);
        g.playing = 1; g.chain_play = 1; k_audio_sync(&a, &g);
        for (i = 0; i < fr; i += 735) {
            const int n = fr - i < 735 ? fr - i : 735;
            if (i >= fr - 2 * 44100 && g.playing) { g.playing = 0; k_audio_sync(&a, &g); }
            k_audio_render(&a, buf + 2 * i, (size_t)n);
        }
        for (i = 0; i < 2 * fr; i++) { s2 += (double)buf[i] * buf[i]; if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]); }
        wav(out, buf, fr);
        printf("%s: %d bars, %.1f dB RMS, peak %.1f dBFS\n", out, bars, 10 * log10(s2 / (2.0 * fr) + 1e-30), 20 * log10(pk + 1e-12));
        free(buf);
    }
    return 0;
}
