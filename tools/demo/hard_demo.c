/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "BETON", the fourth version, written anew (F, 146 BPM): hard industrial techno, an original composition of MuckeFM's (in
 * the manner of the genre, quoting no record): only MuckeFM's own instruments. Kiesel a driven kick with a long tail, a wall of rides and hats,
 * the snare in a big room; Stier the rumble that runs through under it, pushed away by each kick (the scenes' Live FX Duck); Mops no
 * melody but a resonance screaming on one note, then a low one; Mutter metal in sixteenths, swelling and falling.
 * Built and saved as the other demos are (tools/make-demo.sh).
 *   hard_demo OUT.krs OUT.wav PLUGIN_DIR */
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
    const char *krs = argc > 1 ? argv[1] : "mucke-hard.krs", *out = argc > 2 ? argv[2] : "mucke-hard.wav";
    static const char *SO[4] = {"plaits.so", "taurus.so", "mops.so", "dfam.so"};
    static const char *const NAME[4] = {"PRESSE", "GROLLEN", "SCHREI", "BLECH"};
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
    snprintf(g.song_name, sizeof g.song_name, "BETON");
    g.bpm = 146; g.swing = 0;

    sound(KIES, "");
    lane(KIES, BD, "TONE=46 DCAY=70 CHAR=90 TUNE=-3 LVL=110");
    lane(KIES, B2, "TONE=84 DCAY=88 CHAR=124 TUNE=-1 LVL=127");     /* the kick: hard, its tail nearly to the next one */
    lane(KIES, SD, "TONE=58 DCAY=66 CHAR=118 TUNE=-2 LVL=108");
    lane(KIES, S2, "TONE=66 DCAY=40 CHAR=124 TUNE=5 LVL=74");
    lane(KIES, CH, "TONE=64 DCAY=20 CHAR=100 TUNE=0 LVL=58");
    lane(KIES, OH, "TONE=60 DCAY=62 CHAR=110 TUNE=-1 LVL=74");      /* the ride: noisy, long */
    lane(KIES, LT, "TONE=60 DCAY=50 CHAR=100 TUNE=-4 LVL=92");
    lane(KIES, RS, "TONE=78 DCAY=26 CHAR=110 TUNE=-3 LVL=66");
    fx(KIES, 0, FX_DIST, 72, 56, 56);
    mixer(KIES, 82, 50, 10, 0);
    sound(STIR, "OCT=-1 INTV=0 BEAT=14 BAL=64 WAVE=S+Q DRV=127 GLID=10 LVL=127 CUT=50 EMPH=26 CAMT=22 KTRK=Full FATK=6 FDCY=50 FSUS=50 REL=1 LATK=6 LDCY=40 LSUS=120");
    fx(STIR, 0, FX_DIST, 80, 40, 60);
    mixer(STIR, 72, 50, 8, 0);
    sound(MOPS, "OCT1=8' WAV1=Saw OCT2=16' WAV2=Sqr DET2=18 OCT3=4' WAV3=Pls DET3=-16 LV2=120 LV3=90 NOIS=20 MOD=0 CUT=50 EMPH=116 CONT=64 KTRK=1/3 FATK=0 FDCY=36 FSUS=24 GLID=22");
    fx(MOPS, 0, FX_DIST, 92, 60, 78);
    fx(MOPS, 1, FX_CRUSH, 46, 52, 40);
    g.params[MOPS][K_PAGE_LFO][0] = 6; g.params[MOPS][K_PAGE_LFO][1] = 1; g.params[MOPS][K_PAGE_LFO][5] = 20;   /* (slow: the scream opens over many bars) */
    mixer(MOPS, 60, 46, 26, 22);
    sound(MUTT, "SEQP=1+2 WAVE=S/S SYNC=1 FRQ1=5 FRQ2=26 EG1=10 EG2=56 VDCY=44 LV1=70 LV2=120 FM=110 NOIS=50 NMOD=40 CUT=70 RES=76 MODE=LP VEG=56 FDCY=40 ATK=Fast ADCY=54");
    fx(MUTT, 0, FX_DIST, 62, 60, 50);
    fx(MUTT, 1, FX_CRUSH, 40, 60, 46);
    g.params[MUTT][K_PAGE_LFO][0] = 12; g.params[MUTT][K_PAGE_LFO][1] = 0; g.params[MUTT][K_PAGE_LFO][5] = 18;
    mixer(MUTT, 82, 58, 44, 10);
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 78; g.params[t][K_PAGE_BUS1][1] = 74; g.params[t][K_PAGE_BUS1][2] = 36; }   /* the hall */
    for (t = STIR; t <= MUTT; t++) g.params[t][K_PAGE_SCL][0] = 5;   /* the key: F */

    hits(0, B2, "X...X...X...X...");  hits(0, CH, "..x...x...x...x.");  hits(0, RS, ".......x.......x");
    hits(1, B2, "X...X...X...X..x");  hits(1, OH, "..X.o.X.o.X.o.X.");  hits(1, CH, "xoxoxoxoxoxoxoxx");  hits(1, SD, "....X.......X...");  hits(1, S2, ".......o..o....o");
    hits(2, OH, "..X...X...X...X.");  hits(2, CH, "ooxoooxoooxoooxo");  hits(2, SD, "............X...");  hits(2, LT, "X...............");
    hits(3, B2, "X...X...X.X.XXXX");  hits(3, SD, "o...o...x.x.xxXX");  hits(3, OH, "..x...x...x...x.");
    k_pattern_set(&g, DRUM, 0);

    {   /* the rumble: A through, every sixteenth but the kick's, B the same leaning on the flat second, C one long growl, D climbing */
        static const int8_t P[4][16] = {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1}, {0}, {0, 0, 0, 0, 1, 1, 1, 1, 3, 3, 3, 3, 5, 5, 6, 6}};
        static const Nt C[] = {{1, 41, 16, 118, 0}, {0, 0, 0, 0, 0}};
        int p;
        for (p = 0; p < 4; p++) for (i = 0; p != 2 && i < 16; i++) if (i % 4) k_roll_add(&g, STIR, p, i, 41 + P[p][i], 1, i % 4 == 2 ? 124 : 108);
        notes(STIR, 2, C);
        talk(STIR, 2, "1122334455667788");
    }
    {   /* the scream: A one note, a low one at the end, B busier, C the high one, hardly a note any more, D a siren through the build */
        static const Nt A[] = {{3, 65, 1, 118, 0}, {4, 65, 1, 90, 0}, {7, 65, 2, 124, 0}, {11, 65, 1, 118, 0}, {12, 65, 1, 90, 0}, {15, 59, 2, 127, 0}, {0, 0, 0, 0, 0}};
        static const Nt B[] = {{1, 65, 1, 112, 0}, {3, 65, 1, 120, 0}, {4, 66, 1, 96, 0}, {6, 65, 1, 108, 0}, {7, 65, 2, 124, 0}, {10, 53, 1, 120, 0}, {11, 65, 1, 118, 0}, {13, 66, 2, 124, 0}, {15, 59, 2, 127, 0}, {0, 0, 0, 0, 0}};
        static const Nt C[] = {{3, 89, 2, 112, 0}, {7, 89, 1, 100, 0}, {11, 90, 3, 118, 0}, {15, 83, 2, 110, 0}, {0, 0, 0, 0, 0}};
        static const Nt D[] = {{1, 65, 8, 112, 0}, {9, 66, 8, 120, 0}, {0, 0, 0, 0, 0}};
        notes(MOPS, 0, A); notes(MOPS, 1, B); notes(MOPS, 2, C); notes(MOPS, 3, D);
        talk(MOPS, 3, "2233445566778899");
    }
    {   /* the metal: A sixteenths swelling to the middle of each half and falling, B sparse, off the beat, C the swell alone, faster up */
        static const uint8_t VA[16] = {0, 50, 66, 84, 40, 96, 112, 70, 0, 56, 74, 92, 44, 104, 122, 80}, VC[16] = {30, 36, 42, 50, 56, 62, 70, 78, 84, 90, 96, 102, 108, 114, 120, 127};
        static const Nt B[] = {{3, 65, 1, 116, 0}, {7, 72, 1, 96, 0}, {10, 65, 1, 84, 0}, {11, 65, 1, 120, 0}, {15, 59, 1, 112, 0}, {0, 0, 0, 0, 0}};
        for (i = 0; i < 16; i++) { if (VA[i]) k_roll_add(&g, MUTT, 0, i, i % 8 == 6 ? 72 : i % 4 == 1 ? 60 : 65, 1, VA[i]); k_roll_add(&g, MUTT, 2, i, 60 + i / 2, 1, VC[i]); }
        notes(MUTT, 1, B);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);
    {
        static const char *const SC[16] = {   /* a letter a track, '-' a rest */
            "---B", "C--B",           /*  1- 2 the hall: metal, then the rides */
            "A--B", "AA-B",           /*  3- 4 the kick, the rumble under it */
            "BA-A", "BB-A",           /*  5- 6 the wall: rides, hats, snare, metal in sixteenths */
            "BAAA", "BBBA",           /*  7- 8 the scream */
            "-C-B", "CCCB",           /*  9-10 the break: one long growl, the high scream */
            "CDDC", "D-DC",           /* 11-12 the build; its last bar rolls */
            "AABB", "BBBA",           /* 13-14 the drop, dry and hard first */
            "BACA", "BBCA"};          /* 15-16 the high one over the wall */
        static const KChainEntry CH[] = {{0, 2}, {1, 4}, {2, 4}, {3, 8}, {4, 3}, {5, 1}, {4, 3}, {5, 1}, {6, 3}, {7, 1}, {6, 3}, {7, 1}, {14, 3}, {15, 1},
                                         {8, 4}, {9, 4}, {10, 7}, {11, 1},
                                         {12, 4}, {6, 3}, {7, 1}, {13, 4}, {14, 3}, {15, 1}, {6, 3}, {13, 1}, {14, 3}, {15, 1},
                                         {4, 4}, {3, 4}, {2, 4}, {0, 2}};
        int s;
        for (s = 0; s < 16; s++) for (t = 0; t < 4; t++) g.scene[s][t] = (uint8_t)(SC[s][t] == '-' ? K_SCENE_REST : SC[s][t] - 'A');
#define SFX(sc, eff, dep, rt, tg) (g.scene_fx[sc].mask |= (uint16_t)(1u << (eff)), g.scene_fx[sc].depth[eff] = (dep), g.scene_fx[sc].rate = (rt), g.scene_fx[sc].target = (tg))
        for (s = 0; s < 16; s++) if (SC[s][0] == 'A' || SC[s][0] == 'B') SFX(s, LFX_DUCK, 60, LFX_R4, LFX_T_NODRUM);   /* the kick pushes everything away */
        SFX(10, LFX_HIGH, 65, LFX_R4, LFX_T_ALL);
        SFX(11, LFX_ROLL, 100, LFX_R8, LFX_T_ALL); SFX(11, LFX_HIGH, 85, LFX_R8, LFX_T_ALL);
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
