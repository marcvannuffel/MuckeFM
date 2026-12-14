/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "LICHT" (D minor, 124 BPM): melodic Berlin techno, an original composition of MuckeFM's (in the manner of the
 * genre, quoting no record): only MuckeFM's own instruments. Kiesel the drums (a deep kick on the quarters, the clap on two and four,
 * open hats on the offbeats), Stier an offbeat bass on the chords' roots, Mops a simple singing lead, Nebel the chords. The chords:
 * Dm and Bb in pattern A, F and C in pattern B, half a bar each; the scenes take A and B four bars at a time. Kick and bass from the
 * first bar, the clap after four, the lead after eight.
 * Built and saved as the other demos are (tools/make-demo.sh).
 *   melodic_demo OUT.krs OUT.wav PLUGIN_DIR */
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

/* the notes */
#define C2 36
#define D2 38
#define F2 41
#define BB1 34
#define BB2 46
#define C3 48
#define D3 50
#define E3 52
#define F3 53
#define G3 55
#define A3 57
#define BB3 58
#define C4 60
#define D4 62
#define E4 64
#define F4 65
#define G4 67
#define A4 69
#define C5 72
#define R {-1, 0, 0}

static void chord(int t, int pat, int step, int len, int a, int b, int c, int vel)
{
    k_roll_add(&g, t, pat, step, a, len, vel); k_roll_add(&g, t, pat, step, b, len, vel); k_roll_add(&g, t, pat, step, c, len, vel);
}

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "licht.krs", *out = argc > 2 ? argv[2] : "licht.wav";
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
        for (i = 0; i < 4; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
    }
    snprintf(g.song_name, sizeof g.song_name, "LICHT");
    {
        static const char *const NAME[4] = {"DRUMS", "OFFBEAT", "MELODIE", "AKKORDE"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    g.bpm = 124; g.swing = 3;

    /* the sounds: a warm deep kick in front, the bass under it, the lead and the chords wide in the room and the echo */
    sound(KIES, "");
    lane(KIES, BD, "TUNE=-5 DCAY=60 CHAR=40 TONE=40 LVL=80");    /* (the ghost kicks: soft and low) */
    lane(KIES, B2, "TUNE=2 DCAY=72 CHAR=127 TONE=100 LVL=127");  /* the kick: the synthetic one, a driven sine swept down from ~110 Hz, hard and fat */
    lane(KIES, SD, "DCAY=64 CHAR=124 TONE=62 LVL=78");            /* a clap more than a snare, with hiss */
    lane(KIES, S2, "DCAY=66 CHAR=120 TONE=60 LVL=70");
    lane(KIES, CH, "TONE=68 DCAY=18 CHAR=96 LVL=58 DENS=112");   /* snappy, short, now and then one left out */
    lane(KIES, OH, "TONE=64 DCAY=44 CHAR=92 LVL=56");
    lane(KIES, LT, "TUNE=2 DCAY=70 LVL=78");
    lane(KIES, RS, "TONE=56 DCAY=26 LVL=50");
    preset(STIR, "Fat Saw");     tweak(STIR, "OCT=-1 CUT=36 FDCY=40 FSUS=30 LDCY=56 LSUS=60 REL=0 LVL=127");   /* round and plucked, an octave low: the offbeat */
    preset(MOPS, "Sunset");      tweak(MOPS, "GLID=18 CUT=54");
    preset(NEBL, "Deep Chord");  tweak(NEBL, "SUS=110 BRIT=40 ENS=100 LV2=120 SUB=50 VEL=10");   /* dull: C and D open it */
    for (t = STIR; t <= NEBL; t++) g.params[t][K_PAGE_SCL][0] = 2;   /* the key: D */
    g.params[NEBL][K_PAGE_LFO][0] = 4; g.params[NEBL][K_PAGE_LFO][5] = 18;   /* the chords' filter breathing over ~8 bars */
    g.params[MOPS][K_PAGE_LFO][0] = 6; g.params[MOPS][K_PAGE_LFO][5] = 10;   /* the lead's a little */
    g.params[KIES][K_PAGE_MIXER][0] = 116; g.params[STIR][K_PAGE_MIXER][0] = 96; g.params[MOPS][K_PAGE_MIXER][0] = 82; g.params[NEBL][K_PAGE_MIXER][0] = 84;
    g.params[MOPS][K_PAGE_MIXER][1] = 60; g.params[MOPS][K_PAGE_MIXER][2] = 34; g.params[MOPS][K_PAGE_MIXER][3] = 40;   /* the lead: room and echo */
    g.params[NEBL][K_PAGE_MIXER][1] = 42; g.params[NEBL][K_PAGE_MIXER][2] = 58;                                       /* the chords: deep in the room */
    g.params[KIES][K_PAGE_MIXER][2] = 12;
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 78; g.params[t][K_PAGE_BUS1][1] = 76; g.params[t][K_PAGE_BUS1][2] = 40; g.params[t][K_PAGE_BUS2][0] = 50; g.params[t][K_PAGE_BUS2][1] = 52; }
    for (t = 0; t < 4; t++) { g.params[t][K_PAGE_FX][4] = K_FX_TYPES - 1; g.params[t][K_PAGE_FX][7] = 100; }   /* the channel strip */

    /* the drums: A kick and hats, B full (the clap, the open hats), C the build */
    hits(0, B2, "X...X...X...X...");  hits(0, CH, "o.x.o.x.o.x.o.x.");  hits(0, OH, "..x...x...x...x.");
    hits(1, B2, "X...X...X...X...");  hits(1, SD, "....X.......X...");  hits(1, OH, "..x...x...x...x.");
    hits(1, CH, "oxoxoxoxoxoxoxox");  hits(1, RS, "..........o....x");  hits(1, BD, "...........o....");
    hits(2, B2, "X...X...X...X...");  hits(2, SD, "....x...x.x.xxXX");  hits(2, CH, "oxoxoxoxoxoxXXXX");  hits(2, OH, "..x...x...x...x.");
    hits(3, B2, "X...X...X...X...");  hits(3, BD, "...o...o...o...o");  hits(3, SD, "....x.......x...");  hits(3, CH, "xoXoxoXoxoXoxoXo");
    hits(3, OH, "..x...x...x...x.");  hits(3, RS, "...x..x....x..x.");   /* D the roller: the hats rolling, the rim syncopated, a ghost kick */
    hits(1, B2, "..............x.");  k_chance_set(&g, KIES, 1, 14, K_COND_2_4);   /* double kicks: B's in every fourth bar's second, D's every other bar */
    hits(3, B2, "..............X.");  k_chance_set(&g, KIES, 3, 14, K_COND_2_2);
    k_pattern_set(&g, DRUM, 0);

    /* Stier: the offbeat bass, the chords' roots (A: D, Bb; B: F, C), an octave's pop now and then */
    {
        static const St A[16] = {R, R, {D2, 1, 0}, {D2, 0, 0}, R, R, {D2, 1, 0}, {D3, 0, 0},
                                 R, R, {BB1, 1, 0}, {BB1, 0, 0}, R, R, {BB1, 1, 0}, {BB2, 0, 0}};
        static const St B[16] = {R, R, {F2, 1, 0}, {F2, 0, 0}, R, R, {F2, 1, 0}, {F2 + 12, 0, 0},
                                 R, R, {C2, 1, 0}, {C2, 0, 0}, R, R, {C2, 1, 0}, {C3, 0, 0}};
        static const St C[16] = {R, {D2, 0, 0}, {D2, 1, 0}, {D2, 0, 0}, R, {D2, 0, 0}, {D2, 1, 0}, {D3, 0, 0},
                                 R, {D2, 0, 0}, {D2, 1, 0}, {D2, 0, 0}, R, {D2, 0, 0}, {F2, 1, 0}, {D2, 0, 0}};   /* C the roller: three sixteenths after each kick */
        static const St D[16] = {R, {D2 - 12, 0, 0}, {D2 - 12, 1, 0}, {D2 - 12, 0, 0}, R, {D2 - 12, 0, 0}, {D2 - 12, 1, 0}, {D2 - 12, 0, 0},
                                 R, {D2 - 12, 0, 0}, {D2 - 12, 1, 0}, {D2 - 12, 0, 0}, R, {D2 - 12, 0, 0}, {D2 - 12, 1, 0}, {D2 - 12, 0, 0}};   /* D the rumble: D1 under the kick, dark and long */
        int s, kc = param_index(STIR, "CUT"), kl = param_index(STIR, "LDCY"), kv = param_index(STIR, "DRV");
        line(STIR, 0, A, 16, 1); line(STIR, 1, B, 16, 1); line(STIR, 2, C, 16, 1); line(STIR, 3, D, 16, 1);
        for (s = 0; s < 16; s++) if (D[s].note >= 0) { const int at = 3 << 4 | s; k_lock_set(&g, STIR, at, 0, kc, 22); k_lock_set(&g, STIR, at, 0, kl, 90); k_lock_set(&g, STIR, at, 0, kv, 120); }
    }
    /* Mops: the lead, one phrase over each half of the progression (it sings the chords' tones, a step down at the end) */
    {
        static const St A[16] = {{A4, 1, 0}, R, R, {F4, 0, 0}, R, R, {D4, 0, 0}, R,
                                 {F4, 1, 0}, R, R, {D4, 0, 0}, R, {C4, 0, 0}, {D4, 0, 1}, R};
        static const St B[16] = {{A4, 1, 0}, R, R, {C5, 0, 0}, R, R, {A4, 0, 0}, R,
                                 {G4, 1, 0}, R, R, {E4, 0, 0}, R, {G4, 0, 0}, {E4, 0, 1}, R};
        static const St C[16] = {{D3, 1, 0}, {D3, 0, 0}, {D4, 0, 1}, R, {F3, 0, 0}, {D3, 0, 0}, {C4, 1, 0}, {D3, 0, 0},
                                 {D3, 0, 0}, {A3, 0, 0}, {D3, 1, 1}, R, {F3, 0, 0}, {D4, 1, 0}, {C4, 0, 1}, R};   /* C the acid line */
        int s, ke = param_index(MOPS, "EMPH"), kc = param_index(MOPS, "CUT"), kn = param_index(MOPS, "CONT"), kd = param_index(MOPS, "FDCY");
        line(MOPS, 0, A, 16, 2); line(MOPS, 1, B, 16, 2); line(MOPS, 2, C, 16, 1);
        for (s = 0; s < 16; s++) if (C[s].note >= 0) {   /* the acid: its own filter on each of its steps (locks), the lead keeps its sound */
            const int at = 2 << 4 | s;
            k_lock_set(&g, MOPS, at, 0, ke, 104); k_lock_set(&g, MOPS, at, 0, kc, C[s].acc ? 34 : 24); k_lock_set(&g, MOPS, at, 0, kn, 92); k_lock_set(&g, MOPS, at, 0, kd, 30);
        }
    }
    /* Nebel: the chords, half a bar each (A: Dm, Bb; B: F, C) */
    chord(NEBL, 0, 0, 8, D3, F3, A3, 90); chord(NEBL, 0, 8, 8, BB2, D3, F3, 86);
    chord(NEBL, 1, 0, 8, F3, A3, C4, 90); chord(NEBL, 1, 8, 8, C3, E3, G3, 86);
    chord(NEBL, 2, 0, 8, D3, F3, A3, 100); chord(NEBL, 2, 8, 8, BB2, D3, F3, 96);   /* C, D: the same, opened up (locks: bright) */
    chord(NEBL, 3, 0, 8, F3, A3, C4, 100); chord(NEBL, 3, 8, 8, C3, E3, G3, 96);
    {
        const int kb = param_index(NEBL, "BRIT");
        k_lock_set(&g, NEBL, 2 << 4 | 0, 0, kb, 118); k_lock_set(&g, NEBL, 2 << 4 | 8, 0, kb, 118);
        k_lock_set(&g, NEBL, 3 << 4 | 0, 0, kb, 118); k_lock_set(&g, NEBL, 3 << 4 | 8, 0, kb, 118);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);

    /* the scenes and the chain: the groove, the lead, then the tension (the rumble, the roller, the acid), the break, the build with
     * a high-pass fade, a bar's stutter, the drop (the roller, the lead, the chords open, the pump), the outro. The scenes' Live FX
     * (MuckeFM: k_scene_store keeps the ones locked) play with them */
    {
        enum { O = K_SCENE_REST };
        static const uint8_t SC[15][4] = {
            {0, 0, O, O},   /*  1 the start: kick, hats and the bass at once */
            {1, 0, O, 0},   /*  2 groove: the clap, the chords dull (Dm, Bb) */
            {1, 1, O, 1},   /*  3 groove on F, C */
            {1, 0, 0, 0},   /*  4 the lead (Dm, Bb) */
            {1, 1, 1, 1},   /*  5 the lead (F, C) */
            {0, 3, O, O},   /*  6 the rumble: kick and hats, D1 rolling dark under them; the pump */
            {3, 2, O, O},   /*  7 the roller: rolling hats, double kicks, the bass in sixteenths; the pump */
            {3, 2, 2, O},   /*  8 the acid over the roller; the pump */
            {O, O, 0, 2},   /*  9 break: the lead over the chords opened up */
            {2, 0, O, 0},   /* 10 build: the clap rolling up, a high-pass fading in */
            {2, O, O, O},   /* 11 the bar before the drop: the drums stutter, faster and faster */
            {3, 2, 0, 2},   /* 12 the drop: the roller, the lead, the chords open; the pump */
            {3, 2, 1, 3},   /* 13 the drop on F, C */
            {3, 2, 2, 3},   /* 14 the peak: the acid with the open chords; the pump */
            {0, 0, O, 1},   /* 15 outro: kick, hats, bass, the chords dull again */
        };
        static const KChainEntry CH[] = {{0, 4}, {1, 4}, {2, 4}, {3, 4}, {4, 4}, {3, 4}, {4, 4},
                                         {5, 8}, {6, 8}, {7, 8},              /* the rumble, the roller, the acid */
                                         {8, 8}, {9, 4}, {10, 1},             /* break, build with the fade, the stutter */
                                         {11, 4}, {12, 4}, {11, 4}, {12, 4},  /* the drop */
                                         {13, 8}, {14, 4}};                   /* the peak, the outro */
        int s;
        for (s = 0; s < 15; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
#define SFX(sc, eff, dep, rt, tg) (g.scene_fx[sc].mask |= (uint16_t)(1u << (eff)), g.scene_fx[sc].depth[eff] = (dep), g.scene_fx[sc].rate = (rt), g.scene_fx[sc].target = (tg))
        SFX(5, LFX_DUCK, 75, LFX_R4, LFX_T_NODRUM); SFX(6, LFX_DUCK, 65, LFX_R4, LFX_T_NODRUM); SFX(7, LFX_DUCK, 65, LFX_R4, LFX_T_NODRUM);
        SFX(9, LFX_HIGH, 70, LFX_R4, LFX_T_ALL);                       /* the fade: the high-pass up over the build's 4 bars */
        SFX(10, LFX_ROLL, 100, LFX_R8, LFX_T_ALL); SFX(10, LFX_HIGH, 90, LFX_R8, LFX_T_ALL);   /* the stutter, thinning out to the drop */
        SFX(11, LFX_DUCK, 60, LFX_R4, LFX_T_NODRUM); SFX(12, LFX_DUCK, 60, LFX_R4, LFX_T_NODRUM); SFX(13, LFX_DUCK, 70, LFX_R4, LFX_T_NODRUM);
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
        const int bars = 93, fr = (int)(44100.0 * 60.0 / 124.0 * 4 * bars) + 44100;
        float *buf = calloc((size_t)fr * 2, sizeof(float));
        double s2 = 0; float pk = 0;
        g.master = 100;
        if (getenv("SOLO")) { const int so = atoi(getenv("SOLO")); for (t = 0; t < 4; t++) if (t != so) g.params[t][K_PAGE_MIXER][0] = 0; }   /* (analysis) */
        if (getenv("DUCK")) { k_live_set(&g, LFX_DUCK, 1, atoi(getenv("DUCK")), LFX_R4); k_live_target(&g, LFX_T_NODRUM); }   /* (to listen: the Live FX Duck, never saved) */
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
