/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "VIER MUETTER", the second version, written anew (112 BPM, swung): four friends with their djembes at the lake, an original
 * composition of MuckeFM's. Four times the same engine, Mutter: DUN the deep drum (dundun), two djembes that talk to each other (bass,
 * tone and slap: the same drum, its filter, noise and decay locked a step), and the solo, which plays freely over them, its steps by chance.
 * The accompanists are 16, 12 and 16 steps long (three against four), as such a circle plays; nobody hits a step twice as hard.
 * Built and saved as the other demos are (tools/make-demo.sh).
 *   mutter_demo OUT.krs OUT.wav PLUGIN_DIR */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { DUN = 0, DJ1 = 1, DJ2 = 2, SOLO = 3 };
#include "demo_common.h"

static void mixer(int t, int level, int pan, int s1, int s2) { KVal *p = g.params[t][K_PAGE_MIXER]; p[0] = (KVal)level; p[1] = (KVal)pan; p[2] = (KVal)s1; p[3] = (KVal)s2; }

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "vier-muetter.krs", *out = argc > 2 ? argv[2] : "vier-muetter.wav";
    static const char *const NAME[4] = {"DUNDUN", "DJEMBE 1", "DJEMBE 2", "SOLO"};
    int idx[4], t, i;
    {   /* one engine, four tracks */
        char p[512];
        snprintf(p, sizeof p, "%s/dfam.so", argc > 3 ? argv[3] : ".");
        if ((idx[0] = k_plugin_load_file(p)) < 0) { fprintf(stderr, "%s refused (%d)\n", p, idx[0]); return 1; }
        for (t = 1; t < 4; t++) idx[t] = idx[0];
    }
    k_init(&g);
    for (t = 0; t < 4; t++) {
        g.sound[t] = idx[t];
        for (i = 0; i < 4; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
        snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    snprintf(g.song_name, sizeof g.song_name, "4 MUETTER");
    g.bpm = 112; g.swing = 26;

    /* one skin, four sizes: a sine that falls a little (the pitch of the blow), a breath of noise for the hand, the body in the filter */
    sound(DUN,  "SEQP=1+2 FRQ1=0 EG1=14 VDCY=46 WAVE=T/T LV1=127 LV2=0 NOIS=8 FM=0 EG2=0 SYNC=0 CUT=62 RES=16 MODE=LP VEG=44 FDCY=34 NMOD=0 ATK=Fast ADCY=78");
    sound(DJ1,  "SEQP=1+2 FRQ1=0 FRQ2=19 EG1=10 EG2=8 VDCY=36 WAVE=T/T LV1=120 LV2=26 NOIS=34 FM=10 SYNC=0 CUT=96 RES=20 MODE=LP VEG=52 FDCY=28 NMOD=0 ATK=Fast ADCY=60");
    sound(DJ2,  "SEQP=1+2 FRQ1=0 FRQ2=19 EG1=10 EG2=8 VDCY=36 WAVE=T/T LV1=120 LV2=30 NOIS=38 FM=14 SYNC=0 CUT=98 RES=22 MODE=LP VEG=52 FDCY=28 NMOD=0 ATK=Fast ADCY=56");
    sound(SOLO, "SEQP=1+2 FRQ1=0 FRQ2=20 EG1=12 EG2=10 VDCY=34 WAVE=T/T LV1=118 LV2=34 NOIS=40 FM=18 SYNC=0 CUT=102 RES=26 MODE=LP VEG=56 FDCY=26 NMOD=0 ATK=Fast ADCY=54");
    mixer(DUN, 90, 50, 10, 0); mixer(DJ1, 88, 30, 24, 0); mixer(DJ2, 88, 70, 24, 0); mixer(SOLO, 92, 46, 30, 8);   /* in a half circle */
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 62; g.params[t][K_PAGE_BUS1][1] = 44; g.params[t][K_PAGE_BUS1][2] = 44; g.params[t][K_PAGE_SCL][0] = 2; }   /* outside: wide, short; the water gives some back */
    g.params[DJ2][K_PAGE_SCL][4] = 12 - 1;   /* twelve steps: three against four */

    {   /* a row a pattern: B the bass (the middle of the skin), T t the tone (its edge; t soft), S s the slap, . none; the low ones also L left to ring, M m damped with the other hand */
        static const char *const ROW[4][4] = {
            {"L.....M...B.....", "L.....M.M.L...m.", "L.......b.......", "L..M..M.L..M.MMB"},
            {"L.TtS.tTM.TtS.t.", "B.TtS.TTM.TtSsTt", "b...t...b...t.t.", "S.S.TTTTS.S.TTSS"},
            {"S..T.tS..T.t....", "S.tT.tSt.TTt....", "t.....t.........", "STTSTTSTTSTT...."},
            {"........T.TTS..T", "S.TTS.TtBbTTS.S.", "TtTtTtTtSsSsSsSS", "L..S..T.T.S..TT."}};
        static const uint8_t BASE[4] = {38, 45, 48, 50};   /* D2, A2, C3, D3 */
        int p, s, room = 1;
        for (t = 0; t < 4; t++) for (p = 0; p < 4; p++) for (s = 0; s < 16; s++) {
            const char c = ROW[t][p][s];
            const int soft = c >= 'a', k = c == '.' ? 0 : soft ? c - 32 : c, at = p << 4 | s;
            if (!k) continue;
            k_roll_add(&g, t, p, s, BASE[t] + (k == 'B' || k == 'L' || k == 'M' ? 0 : k == 'T' ? 7 : 12), 1, (soft ? 62 : 104) + (s * 7 + t * 5 + p * 3) % 17);   /* (no two hands alike) */
            if (t && k == 'S' && !soft && (t != SOLO || p != 2)) room &= k_lock_set(&g, t, at, 0, param_index(t, "NOIS"), 124) && k_lock_set(&g, t, at, 0, param_index(t, "CUT"), 122);   /* the slap: the hand's crack */
            if (k == 'L' || k == 'M') room &= k_lock_set(&g, t, at, 0, param_index(t, "ADCY"), k == 'L' ? (t ? 88 : 104) : 46);   /* (how long the skin sounds) */
            if (t && (k == 'B' || k == 'L')) room &= k_lock_set(&g, t, at, 0, param_index(t, "CUT"), 60);   /* the bass: round */
        }
        if (!room) { fprintf(stderr, "no room for a lock\n"); return 1; }
        /* the solo leaves things out, never the same twice; the others a soft stroke now and then */
        for (s = 0; s < 16; s++) { if (s % 4 == 1 || s % 4 == 3) { k_chance_set(&g, SOLO, 0, s, 2); k_chance_set(&g, SOLO, 1, s, 1); } if (s % 4 == 3) k_chance_set(&g, DJ1, 1, s, 1); }
        k_chance_set(&g, SOLO, 3, 5, 2); k_chance_set(&g, SOLO, 3, 8, 2);
        k_step_fx_set(&g, SOLO, 1 << 4 | 12, 0, K_FX_MAKE(0, 3)); k_step_fx_set(&g, SOLO, 3 << 4 | 14, 0, K_FX_MAKE(0, 2)); k_step_fx_set(&g, DJ1, 3 << 4 | 15, 0, K_FX_MAKE(0, 2));   /* (rolls) */
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);
    {
        static const char *const SC[16] = {   /* a letter a drum, '-' he listens */
            "C---", "CC--",           /*  1- 2 one begins, the second finds him */
            "AC--", "AA--",           /*  3- 4 the pulse */
            "AAC-", "AAA-",           /*  5- 6 the third, in twelve */
            "AAAA", "BABA",           /*  7- 8 the solo, sparse */
            "BBBB", "BBBD",           /*  9-10 all of them */
            "DDDC",                   /* 11 the call: everyone together */
            "--AD", "C-CA",           /* 12-13 it thins out: the solo with one drum */
            "CC-B", "AAAD",           /* 14-15 and again */
            "C-C-"};                  /* 16 the end: two, softly */
        static const KChainEntry CH[] = {{0, 2}, {1, 2}, {2, 2}, {3, 4}, {4, 2}, {5, 4}, {6, 4}, {7, 4}, {8, 3}, {10, 1}, {9, 4}, {8, 3}, {10, 1},
                                         {11, 4}, {12, 4}, {13, 4}, {14, 4}, {7, 4}, {8, 3}, {10, 1}, {9, 4}, {8, 3}, {10, 1}, {5, 2}, {3, 2}, {15, 2}, {0, 2}};
        int s;
        for (s = 0; s < 16; s++) for (t = 0; t < 4; t++) g.scene[s][t] = (uint8_t)(SC[s][t] == '-' ? K_SCENE_REST : SC[s][t] - 'A');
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
