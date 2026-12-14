/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's own acid demo set "MUCKE ACID" (A minor, 128 BPM), written through Fune's own API as a user would play it in,
 * then saved with k_song_save (so the file is exactly what the FM-1 reads) and rendered through Fune's mix as a WAV to listen to.
 * An original composition of MuckeFM's: no line, riff or sample taken from a record.
 *   Track 1  Kiesel (kies)  drums: A intro (kick, hats), B full, C break, D fill
 *   Track 2  Mops   (mops)  the line on the ladder, resonance high; slides (a note two steps long) glide; B carries a recorded cutoff sweep
 *   Track 3  Mutter (mutr)  an 8-step percussion sequence (the track 8 steps long against the others' 16)
 *   Track 4  Stier  (stir)  the sub bass
 *   tools/make-demo.sh  ->  web/demo/mucke-acid.krs, build/demo/mucke-acid.wav */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ACID = 1, MUTR = 2, STIR = 3 };
#define DRUM 0
enum { BD = 0, B2, SD, S2, CH, OH, LT, RS };   /* Kiesel's lanes */
#include "demo_common.h"

#define A1 33
#define G1 31
#define F1 29
#define E1 28
#define A2 45
#define G2 43
#define C3 48
#define D3 50
#define E3 52
#define G3 55
#define A3 57
#define R {-1, 0, 0}

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "mucke-acid.krs", *out = argc > 2 ? argv[2] : "mucke-acid.wav";
    static const char *SO[4] = {"plaits.so", "mops.so", "dfam.so", "taurus.so"};   /* the line on Mops: MuckeFM's own instruments only */
    int idx[4], t, i;
    for (t = 0; t < 4; t++) {
        char p[512];
        snprintf(p, sizeof p, "%s/%s", argc > 3 ? argv[3] : ".", SO[t]);
        idx[t] = k_plugin_load_file(p);
        if (idx[t] < 0) { fprintf(stderr, "%s refused (%d)\n", p, idx[t]); return 1; }
    }
    k_init(&g);
    for (t = 0; t < 4; t++) {
        g.sound[t] = idx[t];
        for (i = 0; i < 4; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
    }
    snprintf(g.song_name, sizeof g.song_name, "MUCKE ACID");
    {   /* the tracks named, as their presets (what HOME, the mixer and the live mode show) */
        static const char *const NAME[4] = {"DRUMS", "ACID LINE", "PERC SEQ", "SUB BASS"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    g.bpm = 128; g.swing = 8;

    /* the sounds (second version, 14 Dec 2026: the genre presets, each drum lane its own, the mix with the kick in front, the line
     * in the echo, its filter breathing on a slow LFO beside the recorded sweep) */
    sound(DRUM, "");
    lane(DRUM, BD, "TUNE=1 DCAY=68 CHAR=78 TONE=60 LVL=108");    /* A1-ish, punchy */
    lane(DRUM, B2, "TUNE=0 DCAY=60 CHAR=50 LVL=86");
    lane(DRUM, SD, "DCAY=56 CHAR=90 TONE=66 LVL=90");
    lane(DRUM, S2, "DCAY=62 CHAR=112 TONE=82 LVL=86");            /* the clap's place */
    lane(DRUM, CH, "TONE=88 DCAY=30 CHAR=74 LVL=80 DENS=120");
    lane(DRUM, OH, "TONE=84 DCAY=62 CHAR=74 LVL=72");
    lane(DRUM, LT, "TUNE=0 DCAY=70 LVL=82");
    lane(DRUM, RS, "TONE=100 DCAY=28 LVL=74");
    preset(ACID, "Acid Line"); tweak(ACID, "GLID=24");
    preset(MUTR, "Rim");       tweak(MUTR, "SEQP=1+2");
    preset(STIR, "Dub Sub");   tweak(STIR, "LVL=127");
    g.params[MUTR][K_PAGE_SCL][4] = 7;   /* Mutter: 8 steps, as the original's sequencer */
    for (t = ACID; t <= STIR; t++) g.params[t][K_PAGE_SCL][0] = 9;   /* the key: A (Settings' Key Global) */
    g.params[ACID][K_PAGE_LFO][0] = 5; g.params[ACID][K_PAGE_LFO][5] = 26;   /* the line's filter over ~4 bars */
    g.params[DRUM][K_PAGE_MIXER][0] = 94; g.params[ACID][K_PAGE_MIXER][0] = 92; g.params[MUTR][K_PAGE_MIXER][0] = 84; g.params[STIR][K_PAGE_MIXER][0] = 100;
    g.params[ACID][K_PAGE_MIXER][2] = 16; g.params[ACID][K_PAGE_MIXER][3] = 30;   /* the line in the room and the echo */
    g.params[MUTR][K_PAGE_MIXER][1] = 64; g.params[MUTR][K_PAGE_MIXER][2] = 22; g.params[MUTR][K_PAGE_MIXER][3] = 14;
    g.params[DRUM][K_PAGE_MIXER][2] = 8;
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 62; g.params[t][K_PAGE_BUS1][1] = 66; g.params[t][K_PAGE_BUS1][2] = 36; g.params[t][K_PAGE_BUS2][0] = 50; g.params[t][K_PAGE_BUS2][1] = 48; }
    for (t = 0; t < 4; t++) { g.params[t][K_PAGE_FX][4] = K_FX_TYPES - 1; g.params[t][K_PAGE_FX][7] = 100; }   /* KANAL, the channel strip, built in: insert 2 */

    /* the drums ('X' strong, 'o' soft) */
    hits(0, BD, "X...X...X...X...");  hits(0, CH, "o.X.o.X.o.X.o.X.");
    hits(1, BD, "X...X...X...X...");  hits(1, S2, "....X.......X...");  hits(1, OH, "..x...x...x...x.");
    hits(1, CH, "xoxoXoxoxoxoXoxo");  hits(1, RS, "...x......x....."); hits(1, B2, "...............o");
    hits(2, CH, "xoxoxoxoxoxoxoxX");  hits(2, S2, "............X...");  hits(2, LT, "..........x...xx");
    hits(3, BD, "X...X...X...X...");  hits(3, S2, "....X.......XxxX");  hits(3, OH, "..x...x...x.....");
    hits(3, CH, "xoxoxoxoxoxoxo.."); hits(3, SD, "..........x.x...");
    k_pattern_set(&g, DRUM, 0);

    /* the acid line */
    {
        static const St A[16] = {{A2, 1, 0}, {A2, 0, 0}, {A3, 0, 1}, {A2, 0, 0}, R, {C3, 1, 0}, {A2, 0, 0}, {G2, 0, 1},
                                 {A2, 0, 0}, {A2, 1, 0}, {E3, 0, 0}, {A2, 0, 1}, {D3, 0, 0}, R, {C3, 1, 1}, {G2, 0, 0}};
        static const St B[16] = {{A2, 1, 0}, {A3, 0, 1}, {G3, 0, 0}, {A2, 0, 0}, {E3, 1, 0}, {A2, 0, 1}, {C3, 0, 0}, {A2, 1, 0},
                                 {A2, 0, 0}, {G3, 1, 1}, {E3, 0, 0}, {D3, 0, 0}, {A2, 1, 0}, {C3, 0, 1}, {A2, 0, 0}, {G2, 1, 0}};
        static const St C[16] = {{A2, 1, 0}, R, R, R, R, R, {A2, 0, 0}, R, R, R, {E3, 1, 1}, {A2, 0, 0}, R, R, R, R};
        line(ACID, 0, A, 16, 1); line(ACID, 1, B, 16, 1); line(ACID, 2, C, 16, 1);
    }
    {   /* B's cutoff, moved by hand and recorded (motion recording: a lock a step), up and back */
        const int k = param_index(ACID, "CUT");
        for (i = 0; i < 16; i++) k_lock_set(&g, ACID, 1 << 4 | i, 0, k, 30 + (i < 12 ? i * 6 : (16 - i) * 18));
    }
    /* Mutter: eight steps, the pitch a step (its notes), the strength (its velocity) */
    {
        static const St M[8] = {{A2, 1, 0}, {A2, 0, 0}, {E3, 0, 0}, {A2, 1, 0}, {C3, 0, 0}, {A2, 0, 0}, {G2, 1, 0}, {D3, 0, 0}};
        static const St M2[8] = {{A3, 1, 0}, R, {E3, 0, 0}, {A2, 0, 0}, {G3, 1, 0}, R, {E3, 0, 0}, {C3, 0, 0}};
        line(MUTR, 0, M, 8, 1); line(MUTR, 1, M2, 8, 1);
    }
    /* Stier: the sub */
    {
        k_roll_add(&g, STIR, 0, 0, A1, 6, 110); k_roll_add(&g, STIR, 0, 7, A1, 3, 96); k_roll_add(&g, STIR, 0, 10, G1, 2, 96);
        k_roll_add(&g, STIR, 0, 12, F1, 2, 100); k_roll_add(&g, STIR, 0, 14, E1, 2, 100);
        k_roll_add(&g, STIR, 1, 0, A1, 14, 110); k_roll_add(&g, STIR, 1, 14, G1, 2, 96);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);

    /* the scenes and the chain */
    {
        static const uint8_t SC[6][4] = {{0, 4, 0, 4}, {1, 0, 0, 0}, {1, 1, 0, 0}, {2, 2, 1, 4}, {3, 1, 1, 1}, {1, 0, 1, 0}};
        static const KChainEntry CH[] = {{0, 4}, {1, 8}, {5, 4}, {2, 8}, {4, 1}, {3, 4}, {4, 1}, {2, 8}, {1, 4}, {4, 1}};
        int s;
        for (s = 0; s < 6; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
        for (i = 0; i < (int)(sizeof CH / sizeof CH[0]); i++) g.chain[i] = CH[i];
        g.chain_loop = 1;
    }

    /* saved as the FM-1 saves it, read back as it reads it */
    {
        static uint8_t buf[8192];
        static KApp back;
        size_t n = k_song_save(&g, buf, sizeof buf);
        FILE *f;
        if (!n || n > 3584) { fprintf(stderr, "the song does not fit a slot: %zu bytes\n", n); return 1; }
        if (k_song_load(&back, buf, n) != K_SONG_OK) { fprintf(stderr, "the song does not load back\n"); return 1; }
        f = fopen(krs, "wb");
        if (!f) { perror(krs); return 1; }
        fwrite(buf, 1, n, f); fclose(f);
        printf("%s: %zu bytes (a slot holds 3584), %d locks, chain %d entries\n", krs, n, back.n_locks, k_chain_len(&back));
    }

    /* listened to: the chain's first 41 bars (intro, A, A with Mutter's second pattern, B with the sweep, a fill) */
    {
        static KAudio a;
        const int bars = 25, fr = (int)(44100.0 * 60.0 / 128.0 * 4 * bars) + 44100;
        float *buf = calloc((size_t)fr * 2, sizeof(float));
        double s2 = 0;
        float pk = 0;
        int bar = -1;
        if (argc > 5) g.solo = (uint8_t)atoi(argv[5]);   /* (a stem: the tracks soloed, a bit each) */
        g.master = 100;
        if (getenv("SOLO")) { const int so = atoi(getenv("SOLO")); for (t = 0; t < 4; t++) if (t != so) g.params[t][K_PAGE_MIXER][0] = 0; }   /* (analysis) */
        k_audio_init(&a, 44100);
        k_audio_sync(&a, &g);
        g.playing = 1; g.chain_play = 1; g.chain_pos = 0; g.chain_bar0 = 0; g.bars_played = 0;
        k_audio_sync(&a, &g);
        for (i = 0; i < fr; i += 735) {
            const int n = fr - i < 735 ? fr - i : 735;
            if (i >= fr - 44100 && g.playing) { g.playing = 0; k_audio_sync(&a, &g); }
            k_audio_render(&a, buf + 2 * i, (size_t)n);
            if (a.bar_n != bar) bar = a.bar_n;
        }
        for (i = 0; i < 2 * fr; i++) { s2 += (double)buf[i] * buf[i]; if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]); }
        wav(out, buf, fr);
        printf("%s: %d bars, %.1f dB RMS, peak %.1f dBFS, the audio's bars %d\n", out, bars, 10 * log10(s2 / (2.0 * fr) + 1e-30), 20 * log10(pk + 1e-12), bar);
        free(buf);
    }
    return 0;
}
