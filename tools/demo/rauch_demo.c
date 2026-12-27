/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "RAUCH" (27 Dec 2026): trip hop, D minor, 80 BPM: a slow, dusty break, a bass out of dub, trembling strings, one lonely voice.
 * An original composition of MuckeFM's, MuckeFM's instruments only: Kiesel (the break, its snare a little late), Stier (the bass), Mops (the voice),
 * Nebel (the strings, a chord every bar or half). A the verse, B the bridge, C a hole in the drums. The how-to film 03 builds its song out of the patterns.
 *   rauch_demo OUT.krs OUT.wav PLUGIN_DIR */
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
#include "demo_common.h"

/* a note on a track of half speed: its step an eighth; late: the sixteenth after it */
static void note(int t, int pat, int step, int len, int n, int vel, int late)
{
    k_roll_add(&g, t, pat, step, n, len, vel); if (late) k_step_fx_set(&g, t, pat << 4 | step, 0, 6);
}
static void chord(int pat, int step, int len, const char *n, int vel) { for (; *n; n++) k_roll_add(&g, NEBL, pat, step, *n, len, vel); }

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "rauch.krs", *out = argc > 2 ? argv[2] : "rauch.wav";
    static const char *SO[4] = {"plaits.so", "taurus.so", "mops.so", "nebel.so"};
    int idx[4], t, i;
    for (t = 0; t < 4; t++) {
        char p[512];
        snprintf(p, sizeof p, "%s/%s", argc > 3 ? argv[3] : ".", SO[t]);
        if ((idx[t] = k_plugin_load_file(p)) < 0) { fprintf(stderr, "%s refused (%d)\n", p, idx[t]); return 1; }
    }
    k_init(&g);
    for (t = 0; t < 4; t++) {
        g.sound[t] = idx[t];
        for (i = 0; i < K_PATTERNS; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
    }
    snprintf(g.song_name, sizeof g.song_name, "RAUCH");
    {
        static const char *const NAME[4] = {"BREAK", "BASS", "VOICE", "STRINGS"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    g.bpm = 80; g.swing = 30;

    /* the sounds */
    sound(KIES, "");
    lane(KIES, BD, "TUNE=-1 DCAY=48 CHAR=78 TONE=46 LVL=122");
    lane(KIES, SD, "TUNE=-2 DCAY=52 CHAR=78 TONE=46 LVL=96");
    lane(KIES, CH, "TONE=46 DCAY=24 CHAR=66 LVL=46");
    lane(KIES, OH, "TONE=42 DCAY=54 CHAR=70 LVL=40");
    lane(KIES, RS, "TUNE=-5 TONE=54 DCAY=38 CHAR=30 LVL=46");
    lane(KIES, LT, "TUNE=-4 DCAY=60 LVL=70");
    g.lane_out[KIES][SD][1] = 20; g.lane_out[KIES][RS][2] = 52; g.lane_out[KIES][RS][1] = 20;   /* the snare in a small room, the rim into the echo */
    preset(STIR, "Dub Sub");   tweak(STIR, "OCT=0 WAVE=Saw BEAT=3 BAL=40 DRV=76 CUT=36 EMPH=22 CAMT=34 KTRK=Half FATK=6 FDCY=60 FSUS=40 LATK=8 LDCY=80 LSUS=96 GLID=22 LVL=127");
    /* the voice: a reed in a smoky room. Two narrow pulses, a filter that stays where it is as the notes move (its nose), breath, some dirt; it swells,
     * and trembles only when a note is held */
    preset(MOPS, "Lead");      tweak(MOPS, "OCT1=8' WAV1=Pls OCT2=8' WAV2=Pls DET2=3 LV2=62 LV3=0 NOIS=-44 MOD=0 CUT=72 EMPH=58 CONT=20 KTRK=1/3 FATK=44 FDCY=70 FSUS=70 GLID=24");
    g.params[MOPS][K_PAGE_ENV1][0] = 26; g.params[MOPS][K_PAGE_ENV1][1] = 60; g.params[MOPS][K_PAGE_ENV1][2] = 104; g.params[MOPS][K_PAGE_ENV1][3] = 0;
    g.params[MOPS][K_PAGE_LFO][0] = 87; g.params[MOPS][K_PAGE_LFO][3] = 74; g.params[MOPS][K_PAGE_LFO][4] = 2;
    preset(NEBL, "Saiten");    tweak(NEBL, "BRIT=64 ENS=118 SUB=18 ATK=30 REL=70 LOW=44 FENV=20");
    for (t = STIR; t <= NEBL; t++) { g.params[t][K_PAGE_SCL][0] = 2; g.params[t][K_PAGE_SCL][5] = 1; }   /* the key: D; a step an eighth, a pattern two bars */
    g.params[NEBL][K_PAGE_LFO][0] = 4; g.params[NEBL][K_PAGE_LFO][5] = 14;
    g.params[KIES][K_PAGE_MIXER][0] = 100; g.params[STIR][K_PAGE_MIXER][0] = 77; g.params[MOPS][K_PAGE_MIXER][0] = 85; g.params[NEBL][K_PAGE_MIXER][0] = 92;
    g.params[MOPS][K_PAGE_MIXER][1] = 56; g.params[MOPS][K_PAGE_MIXER][2] = 46; g.params[MOPS][K_PAGE_MIXER][3] = 34;
    g.params[NEBL][K_PAGE_MIXER][1] = 42; g.params[NEBL][K_PAGE_MIXER][2] = 40; g.params[NEBL][K_PAGE_MIXER][3] = 10;
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 54; g.params[t][K_PAGE_BUS1][1] = 58; g.params[t][K_PAGE_BUS1][2] = 40; g.params[t][K_PAGE_BUS2][0] = 50; g.params[t][K_PAGE_BUS2][1] = 48; }
    { KVal *m = g.params[0][K_PAGE_MASTER]; m[0] = 46; m[1] = 55; m[2] = 0; m[3] = 80; }   /* the master: all of it pressed together, the break pushing */
#define FX(t, slot, type, a, b, mix) (g.params[t][K_PAGE_FX][4 * (slot)] = (type), g.params[t][K_PAGE_FX][4 * (slot) + 1] = (a), g.params[t][K_PAGE_FX][4 * (slot) + 2] = (b), g.params[t][K_PAGE_FX][4 * (slot) + 3] = (mix))
    FX(KIES, 0, 1, 58, 36, 55);    /* DIST: dirt under the drums */
    FX(MOPS, 0, 1, 56, 66, 50);    /* DIST: the reed's rasp */
    FX(NEBL, 0, 11, 46, 48, 100);  /* TREMOLO: the strings tremble */
    FX(NEBL, 1, 13, 22, 36, 26);   /* NOISE: the dust of an old record */
    for (t = 0; t < 3; t++) { g.params[t][K_PAGE_FX][4] = 16; g.params[t][K_PAGE_FX][7] = 100; }   /* the channel strip */

    /* the break: A, B the bridge's, C with a hole */
    hits(0, BD, "X......x..X....."); hits(0, SD, "....X....o..X..o"); hits(0, CH, "x.oxx.o.x.oxx.o."); hits(0, OH, "..............o."); hits(0, RS, "......o.........");
    hits(1, BD, "X..x......X..x.."); hits(1, SD, "....X..o....X..o"); hits(1, CH, "x.o.x.oxx.o.x.ox"); hits(1, RS, ".........o....o.");
    hits(2, BD, "X.........x....."); hits(2, SD, "....X.......XooX"); hits(2, RS, "......x.........");
    k_chance_set(&g, KIES, 0, 6, K_COND_2_2); k_chance_set(&g, KIES, 0, 9, K_COND_2_2); k_chance_set(&g, KIES, 0, 15, K_COND_1_2); k_chance_set(&g, KIES, 1, 9, K_COND_2_2);
    {   /* the snare's ghosts: far softer than its strokes */
        static const uint8_t GH[][2] = {{0, 9}, {0, 15}, {1, 7}, {1, 15}, {2, 13}, {2, 14}}; const int k = param_index(KIES, "LVL");
        for (i = 0; i < 6; i++) k_lock_set(&g, KIES, GH[i][0] << 4 | GH[i][1], SD, k, 40);
    }
    for (i = 0; i < 3; i++) { k_step_fx_set(&g, KIES, i << 4 | 4, SD, 1); k_step_fx_set(&g, KIES, i << 4 | 12, SD, 1); }   /* the snare a twelfth of a step late */
    k_pattern_set(&g, DRUM, 0);

    /* the bass: D and its neighbours, then B flat and A; the bridge G, E, A */
    note(STIR, 0, 0, 3, 38, 118, 0); note(STIR, 0, 3, 1, 38, 90, 1); note(STIR, 0, 5, 1, 45, 100, 0); note(STIR, 0, 6, 1, 41, 96, 0); note(STIR, 0, 7, 1, 40, 88, 0);
    note(STIR, 0, 8, 3, 34, 118, 0); note(STIR, 0, 11, 1, 34, 88, 1); note(STIR, 0, 12, 2, 33, 112, 0); note(STIR, 0, 15, 1, 36, 96, 0);
    note(STIR, 1, 0, 3, 43, 118, 0); note(STIR, 1, 3, 1, 43, 90, 1); note(STIR, 1, 5, 2, 38, 100, 0); note(STIR, 1, 8, 3, 40, 114, 0); note(STIR, 1, 12, 2, 33, 114, 0); note(STIR, 1, 15, 1, 37, 100, 0);
    /* the voice: it asks, falls, and leaves room */
    note(MOPS, 0, 1, 2, 57, 96, 1); note(MOPS, 0, 3, 3, 64, 112, 0); note(MOPS, 0, 6, 2, 62, 96, 0); note(MOPS, 0, 9, 1, 58, 92, 0); note(MOPS, 0, 10, 2, 57, 104, 0); note(MOPS, 0, 12, 3, 61, 108, 0);
    note(MOPS, 1, 2, 2, 62, 100, 0); note(MOPS, 1, 4, 3, 69, 116, 0); note(MOPS, 1, 8, 2, 67, 104, 0); note(MOPS, 1, 10, 1, 64, 96, 0); note(MOPS, 1, 11, 4, 61, 108, 0);
    /* the strings: D minor nine; B flat major seven, A seven with a flat nine; the bridge: G minor nine, E half diminished, A seven */
    {
        static const char DM[] = {53, 57, 60, 64, 0}, BB[] = {53, 57, 58, 62, 0}, AA[] = {52, 55, 58, 61, 0}, GM[] = {53, 57, 58, 62, 67, 0}, EH[] = {52, 55, 58, 62, 67, 0}, A2[] = {55, 57, 61, 64, 70, 0};
        chord(0, 0, 8, DM, 96); chord(0, 8, 4, BB, 96); chord(0, 12, 4, AA, 104);
        chord(1, 0, 8, GM, 104); chord(1, 8, 4, EH, 104); chord(1, 12, 4, A2, 112);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);
    {
        enum { O = K_SCENE_REST };
        static const uint8_t SC[8][4] = {
            {O, O, O, 0},   /* 1 the strings, the dust */
            {0, 0, O, O},   /* 2 break and bass */
            {0, 0, O, 0},   /* 3 the verse */
            {0, 0, 0, 0},   /* 4 the verse with the voice */
            {1, 1, O, 1},   /* 5 the bridge */
            {1, 1, 1, 1},   /* 6 the bridge with the voice */
            {2, O, O, 0},   /* 7 a hole */
            {O, 0, 0, 0},   /* 8 no drums */
        };
        static const KChainEntry CH[] = {{0, 4}, {1, 4}, {2, 4}, {3, 8}, {6, 2}, {4, 4}, {5, 4}, {7, 4}, {3, 8}, {5, 8}, {6, 2}, {2, 4}, {0, 4}};
        int s;
        for (s = 0; s < 8; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
        for (i = 0; i < (int)(sizeof CH / sizeof CH[0]); i++) g.chain[i] = CH[i];
        g.chain_loop = 0;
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
        g.master = 100;
        for (i = 0; i < k_chain_len(&g); i++) bars += g.chain[i].bars;
        fr = (int)(44100.0 * 60.0 / g.bpm * 4 * bars) + 2 * 44100;
        buf = calloc((size_t)fr * 2, sizeof(float));
        if (getenv("SOLO")) { const int so = atoi(getenv("SOLO")); for (t = 0; t < 4; t++) if (t != so) g.params[t][K_PAGE_MIXER][0] = 0; }   /* (analysis) */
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
