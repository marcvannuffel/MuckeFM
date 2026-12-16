/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "BRECHER" (E minor, 174 BPM): jump-up drum and bass, an original composition of MuckeFM's (in the manner of the genre,
 * quoting no record): only MuckeFM's own instruments. Kiesel a two-step break with ghost snares, Stier the bass that talks (its filter locked
 * step by step), Mops the growl that answers it and a siren, Nebel a dark stab and the pad of the breaks. The builds rise through the
 * scenes' Live FX (a high-pass, their last bar a roll).
 * Built and saved as the other demos are (tools/make-demo.sh).
 *   dnb_demo OUT.krs OUT.wav PLUGIN_DIR */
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
    const char *krs = argc > 1 ? argv[1] : "brecher.krs", *out = argc > 2 ? argv[2] : "brecher.wav";
    static const char *SO[4] = {"plaits.so", "taurus.so", "mops.so", "nebel.so"};
    static const char *const NAME[4] = {"BREAK", "BRECHER", "KNURR", "DUNKEL"};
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
    snprintf(g.song_name, sizeof g.song_name, "BRECHER");
    g.bpm = 174; g.swing = 4;

    sound(KIES, "");
    lane(KIES, BD, "TONE=50 DCAY=40 CHAR=60 TUNE=3 LVL=84");
    lane(KIES, B2, "TONE=78 DCAY=48 CHAR=106 TUNE=4 LVL=127");     /* short and hard: the bass has the room under it */
    lane(KIES, SD, "TONE=66 DCAY=52 CHAR=96 TUNE=1 LVL=124");      /* the snare on two and four, bright */
    lane(KIES, S2, "TONE=52 DCAY=30 CHAR=110 TUNE=3 LVL=56");      /* the ghosts */
    lane(KIES, CH, "TONE=66 DCAY=14 CHAR=86 TUNE=2 LVL=54");
    lane(KIES, OH, "TONE=62 DCAY=40 CHAR=86 TUNE=1 LVL=50");
    lane(KIES, LT, "TONE=50 DCAY=56 CHAR=70 TUNE=2 LVL=84");
    lane(KIES, RS, "TONE=70 DCAY=22 CHAR=84 TUNE=3 LVL=62");
    fx(KIES, 0, FX_DIST, 34, 62, 26);
    mixer(KIES, 92, 50, 8, 0);
    sound(STIR, "OCT=-1 INTV=12 BEAT=10 BAL=52 WAVE=S+Q DRV=124 GLID=16 LVL=124 CUT=44 EMPH=56 CAMT=30 KTRK=Half FATK=0 FDCY=40 FSUS=50 REL=0 LATK=0 LDCY=60 LSUS=120");
    fx(STIR, 0, FX_DIST, 70, 56, 52);
    mixer(STIR, 73, 50, 0, 0);
    sound(MOPS, "OCT1=8' WAV1=Saw OCT2=16' WAV2=Sqr DET2=13 OCT3=4' WAV3=Saw DET3=-11 LV2=120 LV3=70 NOIS=8 MOD=0 CUT=48 EMPH=84 CONT=40 KTRK=1/3 FATK=0 FDCY=38 FSUS=30 GLID=34");
    fx(MOPS, 0, FX_DIST, 78, 50, 60);
    fx(MOPS, 1, FX_CRUSH, 40, 34, 34);
    mixer(MOPS, 66, 54, 14, 18);
    preset(NEBL, "Techno Chord"); tweak(NEBL, "BRIT=58 LOW=44 SUS=70 REL=60");
    mixer(NEBL, 93, 46, 46, 30);
    for (t = STIR; t <= NEBL; t++) g.params[t][K_PAGE_SCL][0] = 4;   /* the key: E */

    hits(0, B2, "X.........X.....");  hits(0, SD, "....X.......X...");  hits(0, S2, ".......o.o.....o");  hits(0, CH, "X.x.x.X.x.x.X.x.");
    hits(1, B2, "X..x......X.....");  hits(1, SD, "....X.......X..x");  hits(1, S2, ".o.....o.o....o.");  hits(1, CH, "X.xxx.X.x.xxX.x.");  hits(1, OH, "......x.......x.");
    hits(2, CH, "x.x.x.x.x.x.x.x.");  hits(2, RS, "...x..x....x..x.");  hits(2, BD, "X.........x.....");
    hits(3, B2, "X...X...X.X.X.X.");  hits(3, SD, "x...x...x.x.xxXX");  hits(3, CH, "x.x.x.x.xxxxxxxx");
    k_pattern_set(&g, DRUM, 0);

    {   /* the bass: A the call (short, a hole for the snare), B its turn downwards, C held and talking, D sixteenths that climb */
        static const Nt A[] = {{1, 40, 3, 120, 40}, {4, 40, 1, 110, 84}, {6, 43, 2, 116, 72}, {9, 40, 2, 120, 36}, {11, 40, 1, 110, 92}, {12, 46, 1, 118, 78}, {14, 45, 2, 112, 56}, {0, 0, 0, 0, 0}};
        static const Nt B[] = {{1, 40, 3, 120, 44}, {4, 40, 1, 110, 92}, {6, 47, 1, 116, 80}, {7, 46, 2, 116, 66}, {9, 43, 2, 120, 52}, {11, 41, 2, 118, 88}, {15, 40, 2, 124, 34}, {0, 0, 0, 0, 0}};
        static const Nt C[] = {{1, 40, 12, 120, 0}, {13, 39, 4, 120, 0}, {0, 0, 0, 0, 0}};
        static const Nt D[] = {{1, 40, 2, 120, 0}, {3, 40, 1, 100, 0}, {4, 40, 2, 112, 0}, {7, 43, 2, 116, 0}, {9, 40, 1, 120, 0}, {10, 40, 1, 100, 0}, {11, 46, 2, 118, 0}, {14, 45, 1, 110, 0}, {15, 43, 2, 116, 0}, {0, 0, 0, 0, 0}};
        notes(STIR, 0, A); notes(STIR, 1, B); notes(STIR, 2, C); notes(STIR, 3, D);
        talk(STIR, 2, "1731573117531975");
    }
    {   /* Mops: A the growl's answer, B a siren, C the growl busy */
        static const Nt A[] = {{7, 52, 2, 118, 0}, {13, 55, 1, 112, 0}, {15, 51, 2, 120, 0}, {0, 0, 0, 0, 0}};
        static const Nt B[] = {{1, 76, 4, 100, 0}, {5, 77, 4, 100, 0}, {9, 76, 4, 104, 0}, {13, 82, 4, 108, 0}, {0, 0, 0, 0, 0}};
        static const Nt C[] = {{3, 52, 1, 112, 0}, {5, 52, 2, 120, 0}, {8, 58, 1, 112, 0}, {11, 52, 1, 112, 0}, {13, 57, 2, 120, 0}, {16, 64, 1, 124, 0}, {0, 0, 0, 0, 0}};
        notes(MOPS, 0, A); notes(MOPS, 1, B); notes(MOPS, 2, C);
    }
    {   /* Nebel: A the stab, B and C the pad of the breaks (Em9, then F over E) */
        static const Nt A[] = {{4, 52, 1, 110, 0}, {4, 55, 1, 110, 0}, {4, 59, 1, 110, 0}, {10, 53, 1, 104, 0}, {10, 57, 1, 104, 0}, {10, 60, 1, 104, 0}, {0, 0, 0, 0, 0}};
        static const Nt B[] = {{1, 52, 16, 92, 0}, {1, 55, 16, 92, 0}, {1, 59, 16, 92, 0}, {1, 66, 16, 92, 0}, {0, 0, 0, 0, 0}};
        static const Nt C[] = {{1, 52, 16, 92, 0}, {1, 53, 16, 92, 0}, {1, 57, 16, 92, 0}, {1, 60, 16, 92, 0}, {0, 0, 0, 0, 0}};
        notes(NEBL, 0, A); notes(NEBL, 1, B); notes(NEBL, 2, C);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);
    {
        static const char *const SC[16] = {   /* a letter a track, '-' a rest */
            "C--B", "C--C",           /*  1- 2 the intro: hats and the pad */
            "A--B", "A--C",           /*  3- 4 the break comes in */
            "D-B-", "D---",           /*  5- 6 the build: the siren, a high-pass rising; its last bar rolls */
            "AA--", "BB--",           /*  7- 8 the drop: the call, its turn */
            "AAA-", "BBAA",           /*  9-10 answered */
            "AC--", "BDC-",           /* 11-12 the second half: the bass held and talking, the climb */
            "---B", "C-BC",           /* 13-14 the break */
            "BCC-", "BDCA"};          /* 15-16 the second drop, all of it */
        static const KChainEntry CH[] = {{0, 2}, {1, 2}, {0, 2}, {1, 2}, {2, 2}, {3, 2}, {2, 2}, {3, 2}, {4, 7}, {5, 1},
                                         {6, 1}, {7, 1}, {6, 1}, {7, 1}, {8, 1}, {9, 1}, {8, 1}, {9, 1}, {10, 1}, {11, 1}, {10, 1}, {11, 1}, {8, 1}, {9, 1}, {8, 1}, {11, 1},
                                         {12, 4}, {13, 4}, {4, 7}, {5, 1},
                                         {14, 1}, {15, 1}, {14, 1}, {15, 1}, {8, 1}, {9, 1}, {14, 1}, {15, 1}, {10, 1}, {11, 1}, {8, 1}, {9, 1}, {14, 1}, {15, 1}, {14, 1}, {15, 1},
                                         {2, 2}, {3, 2}, {0, 2}, {1, 2}};
        int s;
        for (s = 0; s < 16; s++) for (t = 0; t < 4; t++) g.scene[s][t] = (uint8_t)(SC[s][t] == '-' ? K_SCENE_REST : SC[s][t] - 'A');
#define SFX(sc, eff, dep, rt, tg) (g.scene_fx[sc].mask |= (uint16_t)(1u << (eff)), g.scene_fx[sc].depth[eff] = (dep), g.scene_fx[sc].rate = (rt), g.scene_fx[sc].target = (tg))
        SFX(4, LFX_HIGH, 70, LFX_R4, LFX_T_ALL);
        SFX(5, LFX_ROLL, 100, LFX_R8, LFX_T_ALL); SFX(5, LFX_HIGH, 85, LFX_R8, LFX_T_ALL);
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
