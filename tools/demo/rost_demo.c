/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "ROST" (F minor, 74 BPM, swung): a slow, dusty, dark one, an original composition of MuckeFM's (in the manner of late
 * nineties trip hop, quoting no record): only MuckeFM's own instruments. Kiesel a worn-out kit (crushed), Stier a warm dub bass with holes
 * in it, Mops a thin sliding voice out of an old radio and a muted twang, Nebel a tired string machine. The chords: Fm9 and Db in pattern A,
 * Bbm6 and a C7 with its flat ninth in B, a cluster in C.
 * The record's crackle is the NOISE insert on Mops' track, after its sound: it goes on while the track rests, far back at the track's own
 * level. Its four patterns lock the level up on their sixteen steps (a lock holds for its step): the voice in A, B and C, and D, which has
 * no note: the dust alone, loud.
 * Built and saved as the other demos are (tools/make-demo.sh).
 *   rost_demo OUT.krs OUT.wav PLUGIN_DIR */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { KIES = 0, STIR = 1, MOPS = 2, NEBL = 3 };
#define DRUM 0
enum { BD = 0, B2, SD, S2, CH, OH, LT, RS };   /* Kiesel's lanes */
enum { FX_DIST = 1, FX_FILTER = 6, FX_CRUSH = 9, FX_TREM = 11, FX_NOISE = 13 };
#include "demo_common.h"

typedef struct { int step, note, len, vel; } Nt;   /* (step 1 .. 16; a note of 0 ends the list) */
static void notes(int t, int pat, const Nt *n) { for (; n->note; n++) k_roll_add(&g, t, pat, n->step - 1, n->note, n->len, n->vel); }
static void fx(int t, int slot, int type, int a, int b, int mix)
{
    KVal *p = g.params[t][K_PAGE_FX] + 4 * slot;
    p[0] = (KVal)type; p[1] = (KVal)a; p[2] = (KVal)b; p[3] = (KVal)mix;
}
static void mixer(int t, int level, int pan, int s1, int s2) { KVal *p = g.params[t][K_PAGE_MIXER]; p[0] = (KVal)level; p[1] = (KVal)pan; p[2] = (KVal)s1; p[3] = (KVal)s2; }

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "rost.krs", *out = argc > 2 ? argv[2] : "rost.wav";
    static const char *SO[4] = {"plaits.so", "taurus.so", "mops.so", "nebel.so"};
    static const char *const NAME[4] = {"STAUB", "KELLER", "SIRENE", "NEBEL"};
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
    snprintf(g.song_name, sizeof g.song_name, "ROST");
    g.bpm = 74; g.swing = 22;

    sound(KIES, "");
    lane(KIES, BD, "TONE=40 DCAY=56 CHAR=40 TUNE=-6 LVL=84");
    lane(KIES, B2, "TONE=60 DCAY=96 CHAR=106 TUNE=-5 LVL=127");   /* long and full: the kick carries the weight with the bass */
    lane(KIES, SD, "TONE=44 DCAY=58 CHAR=104 TUNE=-5 LVL=112");
    lane(KIES, S2, "TONE=38 DCAY=50 CHAR=112 TUNE=-7 LVL=70");
    lane(KIES, CH, "TONE=36 DCAY=16 CHAR=70 TUNE=-5 LVL=46");
    lane(KIES, OH, "TONE=38 DCAY=46 CHAR=74 TUNE=-6 LVL=40");
    lane(KIES, LT, "TONE=44 DCAY=70 CHAR=60 TUNE=-6 LVL=84");
    lane(KIES, RS, "TONE=40 DCAY=26 CHAR=84 TUNE=-9 LVL=56");
    fx(KIES, 0, FX_CRUSH, 46, 44, 42);
    mixer(KIES, 97, 50, 14, 4);
    /* the bass: an octave pair driven into the filter, its low end kept whole, warm above it */
    sound(STIR, "OCT=-1 INTV=12 BEAT=6 BAL=70 WAVE=S+Q DRV=124 GLID=26 LVL=127 CUT=74 EMPH=12 CAMT=24 KTRK=Full FATK=4 FDCY=58 FSUS=50 REL=1 LATK=6 LDCY=52 LSUS=118 VEL=30");
    fx(STIR, 0, FX_DIST, 58, 46, 48);
    mixer(STIR, 77, 50, 0, 10);
    sound(MOPS, "OCT1=8' WAV1=Tri OCT2=8' WAV2=Sqr DET2=14 OCT3=Lo WAV3=Tri DET3=24 LV2=84 LV3=0 NOIS=-6 MOD=-13 CUT=58 EMPH=56 CONT=28 KTRK=2/3 FATK=34 FDCY=70 FSUS=62 GLID=62");
    fx(MOPS, 0, FX_FILTER, 50, 62, 60);
    fx(MOPS, 1, FX_NOISE, 8, 80, 11);
    mixer(MOPS, 66, 54, 46, 46);
    sound(NEBL, "OCT=8' WAV2=Saw INTV=-12 DTUN=22 LV2=92 SUB=62 DRFT=70 ENS=84 RATE=34 MODE=II VEL=40 BRIT=48 KTRK=50 FENV=26 LOW=28 ATK=26 DCY=84 SUS=96 REL=84");
    fx(NEBL, 0, FX_TREM, 34, 44, 60);
    fx(NEBL, 1, FX_CRUSH, 58, 40, 34);
    g.params[NEBL][K_PAGE_LFO][0] = 12; g.params[NEBL][K_PAGE_LFO][1] = 1; g.params[NEBL][K_PAGE_LFO][5] = 14; g.params[NEBL][K_PAGE_LFO][4] = 1;
    mixer(NEBL, 94, 44, 52, 14);
    for (t = STIR; t <= NEBL; t++) g.params[t][K_PAGE_SCL][0] = 5;   /* the key: F */

    hits(0, B2, "X......x..X.....");  hits(0, SD, "....X.......X...");  hits(0, S2, ".......o.o.....o");  hits(0, CH, "x.o.x.oox.o.x.o.");  hits(0, RS, "..............o.");
    hits(1, B2, "X.........Xx....");  hits(1, SD, "....X.......X...");  hits(1, S2, "......o..o....oo");  hits(1, CH, "x.oox.o.x.o.x.oo");  hits(1, OH, "..........o.....");  hits(1, LT, "...............x");
    hits(2, B2, "X...............");  hits(2, RS, "......o.....o...");  hits(2, CH, "....o.......o...");  hits(2, LT, "..........x.....");
    hits(3, B2, "X..x......X..x..");  hits(3, SD, "....X..x....X.xX");  hits(3, S2, ".........o.o.o..");  hits(3, CH, "x.o.x.oox.......");  hits(3, OH, "......o.........");
    k_pattern_set(&g, DRUM, 0);
    {
        static const Nt A[] = {{1, 41, 4, 112}, {7, 41, 1, 74}, {9, 37, 4, 110}, {14, 39, 1, 84}, {15, 40, 1, 96}, {0, 0, 0, 0}};
        static const Nt B[] = {{1, 46, 4, 112}, {6, 46, 1, 72}, {9, 36, 4, 112}, {14, 42, 1, 88}, {16, 36, 1, 92}, {0, 0, 0, 0}};
        static const Nt C[] = {{1, 41, 7, 114}, {11, 42, 2, 96}, {14, 41, 1, 92}, {0, 0, 0, 0}};
        static const Nt D[] = {{1, 41, 3, 112}, {4, 41, 1, 72}, {7, 44, 2, 92}, {9, 47, 4, 112}, {14, 36, 3, 100}, {0, 0, 0, 0}};
        notes(STIR, 0, A); notes(STIR, 1, B); notes(STIR, 2, C); notes(STIR, 3, D);
    }
    {
        static const Nt A[] = {{3, 72, 3, 92}, {6, 73, 2, 100}, {9, 68, 5, 90}, {15, 67, 2, 84}, {0, 0, 0, 0}};
        static const Nt B[] = {{2, 65, 2, 86}, {4, 70, 4, 96}, {9, 73, 3, 104}, {12, 72, 1, 90}, {13, 64, 4, 96}, {0, 0, 0, 0}};
        static const Nt C[] = {{1, 53, 1, 110}, {4, 54, 1, 96}, {7, 53, 1, 104}, {8, 59, 2, 116}, {11, 53, 1, 96}, {13, 52, 2, 108}, {0, 0, 0, 0}};
        notes(MOPS, 0, A); notes(MOPS, 1, B); notes(MOPS, 2, C);
        for (i = 0; i < 64; i++) if (!k_lock_set(&g, MOPS, i, 0, K_LOCK_LEVEL, i < 32 ? 94 : i < 48 ? 84 : 100)) { fprintf(stderr, "no room for a lock\n"); return 1; }
    }
    {
        static const Nt A[] = {{1, 53, 8, 92}, {1, 56, 8, 92}, {1, 60, 8, 92}, {1, 67, 8, 92}, {9, 49, 8, 86}, {9, 53, 8, 86}, {9, 56, 8, 86}, {9, 60, 8, 86}, {0, 0, 0, 0}};
        static const Nt B[] = {{1, 46, 8, 92}, {1, 49, 8, 92}, {1, 53, 8, 92}, {1, 55, 8, 92}, {9, 48, 8, 94}, {9, 52, 8, 94}, {9, 58, 8, 94}, {9, 61, 8, 94}, {0, 0, 0, 0}};
        static const Nt C[] = {{1, 53, 16, 84}, {1, 54, 16, 84}, {1, 60, 16, 84}, {0, 0, 0, 0}};
        notes(NEBL, 0, A); notes(NEBL, 1, B); notes(NEBL, 2, C);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);
    {
        static const char *const SC[16] = {   /* a letter a track, '-' a rest (Mops: D the dust alone, loud) */
            "--D-", "C-DA", "--DB",           /*  1- 3 the needle down, the chords out of the dust */
            "AA-A", "BB-B", "DB-B",           /*  4- 6 the beat and the bass, the dust far back; a fill */
            "AAAA", "BBBB",                   /*  7- 8 the voice */
            "A-DA",                           /*  9 the bass out: the dust comes up */
            "CCC-", "CCCC",                   /* 10-11 the break: the twang, the cluster */
            "DA-A", "AACA", "BBCB",           /* 12-14 back in, the twang over the groove */
            "B-BB", "--DC"};                  /* 15 without the bass, 16 the end: the cluster and the dust */
        static const KChainEntry CH[] = {{0, 1}, {1, 1}, {2, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}, {3, 1}, {4, 1}, {3, 1}, {5, 1},
                                         {6, 1}, {7, 1}, {6, 1}, {7, 1}, {6, 1}, {7, 1}, {8, 1}, {5, 1},
                                         {9, 4}, {10, 3}, {11, 1},
                                         {12, 1}, {13, 1}, {12, 1}, {13, 1}, {6, 1}, {7, 1}, {6, 1}, {14, 1}, {6, 1}, {5, 1}, {3, 1}, {4, 1}, {8, 2},
                                         {1, 1}, {2, 1}, {15, 3}, {0, 1}};
        int s;
        for (s = 0; s < 16; s++) for (t = 0; t < 4; t++) g.scene[s][t] = (uint8_t)(SC[s][t] == '-' ? K_SCENE_REST : SC[s][t] - 'A');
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
