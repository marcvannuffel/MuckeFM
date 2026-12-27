/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "KELLER" (27 Dec 2026): minimal techno, E minor, 125 BPM: a kick and a plucked bass that answers itself, then the hat. An original composition of MuckeFM's, MuckeFM's instruments
 * only: Kiesel (a deep kick, a soft hat, and between them a small talk of tuned wood and skin, in the bass's gaps), Stier (the bass, the hook),
 * Mutter (a struck pipe, a bar of twelve steps against everyone's sixteen), Nebel (a wide pad over four bars, breathing with the kick, a brighter
 * stab in it now and then). Made to be played live: scene by scene a little more, 9 the break, 12 the drop (the how-to film 02 plays it so).
 *   keller_demo OUT.krs OUT.wav PLUGIN_DIR */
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

#define E2 40
#define G2 43
#define A2 45
#define B2N 47
#define D3 50
#define E3 52
#define G3 55
#define B3 59
#define D4 62
#define FS4 66
#define E4 64
#define G4 67
#define A3 57
#define C4 60
#define C3 48
#define R {-1, 0, 0}

static void pad(int pat, int step, int len, const char *n, int vel)   /* the notes, as many as there are */
{
    for (; *n; n++) k_roll_add(&g, NEBL, pat, step, *n, len, vel);
}
/* a stab in the pad: a quarter's step moved off the beat (nudge in twelfths of a quarter), its filter open for it, its start hard */
static void stab(int pat, int step, int nudge, const char *n, int vel, int brit, int cond)
{
    pad(pat, step, 1, n, vel); k_step_fx_set(&g, NEBL, pat << 4 | step, 0, nudge & 15);
    k_lock_set(&g, NEBL, pat << 4 | step, 0, param_index(NEBL, "BRIT"), brit); k_lock_set(&g, NEBL, pat << 4 | step, 0, param_index(NEBL, "ATK"), 0);
    if (cond) k_chance_set(&g, NEBL, pat, step, cond);
}
/* a lane's value step by step: '.' as the lane has it, a letter: 'm' the lane's own, a letter up or down `by` */
static void vary(int pat, int ln, const char *label, int by, const char *w)
{
    const int k = param_index(KIES, label), base = g.plug_lane[KIES][ln][k]; int s;
    for (s = 0; s < 16; s++) if (w[s] != '.' && w[s] != 'm' && !k_lock_set(&g, KIES, pat << 4 | s, ln, k, base + (w[s] - 'm') * by)) { fprintf(stderr, "no room for a lock\n"); exit(1); }
}

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "keller.krs", *out = argc > 2 ? argv[2] : "keller.wav";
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
        for (i = 0; i < K_PATTERNS; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
    }
    snprintf(g.song_name, sizeof g.song_name, "KELLER");
    {
        static const char *const NAME[4] = {"DRUMS", "BASS", "PIPE", "PAD"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    g.bpm = 125; g.swing = 8;

    /* the sounds: a kick with a long low tail and little click, everything else dry and dark, the hats alone on top */
    sound(KIES, "");
    lane(KIES, BD, "TUNE=-5 DCAY=52 CHAR=30 TONE=34 LVL=66");     /* the ghost kicks */
    lane(KIES, B2, "TUNE=-2 DCAY=88 CHAR=98 TONE=80 LVL=127");    /* the kick */
    lane(KIES, SD, "TUNE=-3 DCAY=44 CHAR=10 TONE=48 LVL=62");     /* a skin, E3 */
    lane(KIES, RS, "TUNE=-3 DCAY=40 CHAR=6 TONE=70 LVL=54");      /* wood, G4 */
    lane(KIES, LT, "TUNE=-5 DCAY=50 CHAR=40 LVL=66");             /* a low drum, E2 */
    lane(KIES, S2, "DCAY=50 CHAR=108 TONE=52 LVL=66");            /* a clap, seldom, in the room */
    lane(KIES, CH, "TONE=58 DCAY=14 CHAR=110 LVL=36");            /* a shaker */
    lane(KIES, OH, "TONE=61 DCAY=40 CHAR=84 LVL=74");             /* the open hat between the kicks */
    g.lane_out[KIES][RS][2] = 46; g.lane_out[KIES][RS][1] = 14;   /* the wood into the echo, the skin and the clap into the room: the kick stays dry */
    g.lane_out[KIES][SD][1] = 26; g.lane_out[KIES][LT][1] = 16; g.lane_out[KIES][S2][1] = 60; g.lane_out[KIES][S2][2] = 24;
    preset(STIR, "Dub Sub");   tweak(STIR, "OCT=0 WAVE=Saw BEAT=3 BAL=40 DRV=84 CUT=38 EMPH=40 CAMT=50 KTRK=Half FATK=0 FDCY=44 FSUS=10 LATK=2 LDCY=58 LSUS=60 REL=0 LVL=127");
    preset(MUTR, "Dub Tom");   tweak(MUTR, "FRQ1=12 FRQ2=19 EG1=8 EG2=6 VDCY=40 LV1=70 LV2=100 NOIS=6 FM=44 CUT=70 RES=58 VEG=44 FDCY=40 ADCY=58");
    preset(NEBL, "Weite");     tweak(NEBL, "INTV=0 DTUN=22 LV2=110 SUB=26 DRFT=46 ENS=112 RATE=40 MODE=III VEL=44 BRIT=62 KTRK=60 FENV=22 LOW=54 ATK=44 DCY=90 SUS=116 REL=78");
    for (t = STIR; t <= NEBL; t++) g.params[t][K_PAGE_SCL][0] = 4;   /* the key: E */
    g.params[NEBL][K_PAGE_LFO][0] = 3; g.params[NEBL][K_PAGE_LFO][5] = 26;   /* the chord's filter breathing over ~8 bars */
    g.params[MUTR][K_PAGE_LFO][0] = 5; g.params[MUTR][K_PAGE_LFO][5] = 10;   /* the toms' a little */
    g.params[KIES][K_PAGE_MIXER][0] = 87; g.params[STIR][K_PAGE_MIXER][0] = 96; g.params[MUTR][K_PAGE_MIXER][0] = 87; g.params[NEBL][K_PAGE_MIXER][0] = 97;
    g.params[KIES][K_PAGE_MIXER][2] = 2;
    g.params[MUTR][K_PAGE_MIXER][1] = 78; g.params[MUTR][K_PAGE_MIXER][2] = 26; g.params[MUTR][K_PAGE_MIXER][3] = 34;   /* the pipe: to the right, some echo */
    g.params[NEBL][K_PAGE_MIXER][1] = 58; g.params[NEBL][K_PAGE_MIXER][2] = 58; g.params[NEBL][K_PAGE_MIXER][3] = 22;   /* the pad: a big room */
    g.params[MUTR][K_PAGE_SCL][4] = 11; g.params[NEBL][K_PAGE_SCL][5] = 2;   /* the pipe twelve steps long; the pad a step a quarter, sixteen of them four bars */
    for (t = 0; t < K_TRACKS; t++) { g.params[t][K_PAGE_BUS1][0] = 60; g.params[t][K_PAGE_BUS1][1] = 88; g.params[t][K_PAGE_BUS1][2] = 34; g.params[t][K_PAGE_BUS2][0] = 50; g.params[t][K_PAGE_BUS2][1] = 62; }
    for (t = 0; t < 4; t++) { g.params[t][K_PAGE_FX][4] = 16; g.params[t][K_PAGE_FX][7] = 100; }   /* the channel strip */
    { KVal *f = g.params[NEBL][K_PAGE_FX]; f[0] = 17; f[1] = 0; f[2] = 42; f[3] = 62; }   /* the pad makes room for the kick, and swells back */

    /* the drums ('X' strong, 'o' soft): A the kick alone, a ghost before the next bar; B with the hat and the talk; C the build; D full; E the talk
     * without the hat; F the drop's second half. The talk stands where the bass rests; a letter a step tunes it (E minor) */
#define KICK(p) hits(p, B2, "X...X...X...X...")
#define TALK(p) hits(p, RS, "...x.o...x......"), vary(p, RS, "TUNE", 1, "...q.m...j......"), hits(p, SD, "..........x..o.."), vary(p, SD, "TUNE", 1, ".............p..")
    KICK(0); hits(0, BD, "...............o"); k_chance_set(&g, KIES, 0, 15, K_COND_2_2);
    KICK(4); TALK(4); hits(4, LT, "..............o."); k_chance_set(&g, KIES, 4, 13, K_COND_1_2); k_chance_set(&g, KIES, 4, 14, K_COND_2_2); k_chance_set(&g, KIES, 4, 5, K_COND_2_2);
    KICK(1); TALK(1); hits(1, OH, "..x...x...x...x."); vary(1, OH, "DCAY", 3, "..k...p...i...r."); k_chance_set(&g, KIES, 1, 13, K_COND_1_2); k_chance_set(&g, KIES, 1, 5, K_COND_2_2);
    KICK(2); hits(2, OH, "..x...x...x...x."); hits(2, SD, "...o..o..o.oxoxx"); vary(2, SD, "TUNE", 1, "...m..m..p.prtyy"); hits(2, RS, ".....o.o..xoxxxX"); vary(2, RS, "TUNE", 1, ".....m.m..qqqtty");
    KICK(3); TALK(3); hits(3, OH, "..x...x...x...x."); vary(3, OH, "DCAY", 3, "..k...p...i...r."); hits(3, CH, "oo.oo..oo..oo..o"); hits(3, LT, "......x........x"); vary(3, LT, "TUNE", 1, "...............p");
    hits(3, S2, "............o..."); k_chance_set(&g, KIES, 3, 13, K_COND_1_2); k_chance_set(&g, KIES, 3, 15, K_COND_2_2); k_chance_set(&g, KIES, 3, 5, K_COND_75);
    KICK(5); hits(5, OH, "..x...x...x...x."); vary(5, OH, "DCAY", 3, "..k...p...i...r."); hits(5, CH, "oo.oo..oo..oo..o"); hits(5, RS, ".x.x.o...x.x...."); vary(5, RS, "TUNE", 1, ".m.q.m...j.m....");
    hits(5, SD, "..........x..x.x"); vary(5, SD, "TUNE", 1, ".............p.t"); hits(5, LT, "......x...o....."); hits(5, S2, "............o..."); k_chance_set(&g, KIES, 5, 11, K_COND_2_2); k_chance_set(&g, KIES, 5, 15, K_COND_2_2); k_chance_set(&g, KIES, 5, 1, K_COND_1_2);
#undef KICK
#undef TALK
    k_pattern_set(&g, DRUM, 0);

    /* Stier: the hook, never on a kick: E low, and once a bar an answer up high. Two bars long: some steps are the first bar's, some the second's */
    {
        static const St A[16] = {R, R, {E2, 1, 0}, R, R, R, {E2, 1, 0}, {E2, 0, 0}, R, R, R, {D3, 1, 0}, R, {E2, 0, 0}, {G2, 1, 0}, {E2, 0, 0}};
        static const St B[16] = {R, {E2, 0, 0}, {E2, 1, 0}, R, R, R, {E2, 1, 0}, {G2, 0, 0}, R, {B2N, 0, 0}, R, {D3, 1, 0}, R, {E2, 0, 0}, {A2, 1, 0}, {G2, 0, 0}};
        static const St C[16] = {R, {E2, 0, 0}, {E2, 1, 0}, {E2, 0, 0}, R, {E2, 0, 0}, {E2, 1, 0}, {E2, 0, 0}, R, {E2, 0, 0}, {E2, 0, 0}, {D3, 1, 0}, R, {E2, 0, 0}, {G2, 1, 0}, {E2, 0, 0}};
        line(STIR, 0, A, 16, 1); line(STIR, 1, B, 16, 1); line(STIR, 2, C, 16, 1);
        k_chance_set(&g, STIR, 0, 13, K_COND_2_2); k_chance_set(&g, STIR, 0, 14, K_COND_1_2); k_chance_set(&g, STIR, 1, 9, K_COND_2_2); k_chance_set(&g, STIR, 1, 13, K_COND_1_2);
    }
    /* Mutter: the pipe, twelve steps against sixteen: it comes round to the same place every three bars. A a few strokes, B more, C the break, thin */
    {
        static const St A[12] = {R, {B2N, 1, 0}, R, R, {E3, 0, 0}, R, R, R, {G2, 0, 0}, R, R, R};
        static const St B[12] = {R, {B2N, 1, 0}, R, {D3, 0, 0}, {E3, 0, 0}, R, R, {B2N, 0, 0}, {G2, 1, 0}, R, {E3, 0, 0}, R};
        static const St C[12] = {{E3, 0, 0}, R, R, R, R, {B2N, 0, 0}, R, R, R, {G3, 0, 0}, R, R};
        line(MUTR, 0, A, 12, 1); line(MUTR, 1, B, 12, 1); line(MUTR, 2, C, 12, 1);
        k_chance_set(&g, MUTR, 0, 8, K_COND_75); k_chance_set(&g, MUTR, 1, 3, K_COND_50); k_chance_set(&g, MUTR, 1, 10, K_COND_2_2); k_chance_set(&g, MUTR, 2, 9, K_COND_2_2);
    }
    /* Nebel, four bars: A E minor nine (two bars), C major seven, back; C the break: a chord a bar, five notes, opening; D the drop: A higher and brighter */
    {
        static const char EM[] = {G3, B3, D4, FS4, 0}, CM[] = {G3, B3, C4, E4, 0}, DS[] = {A3, B3, D4, FS4, 0};
        static const char E5[] = {E3, B3, D4, FS4, G4, 0}, C5[] = {C3, G3, B3, D4, E4, 0}, A5[] = {A2, G3, B3, C4, E4, 0}, B5[] = {B2N, FS4, A3, D4, E4, 0};
        static const char S1[] = {D4, G4, 0}, S2_[] = {E4, G4, 0};
        const int kb = param_index(NEBL, "BRIT");
        pad(0, 0, 8, EM, 84); pad(0, 8, 8, CM, 84); stab(0, 1, -3, S1, 118, 84, 0); stab(0, 5, -3, S1, 112, 78, K_COND_1_2); stab(0, 9, -3, S2_, 118, 84, 0);
        pad(2, 0, 4, E5, 122); pad(2, 4, 4, C5, 122); pad(2, 8, 4, A5, 124); pad(2, 12, 4, B5, 127);
        k_lock_set(&g, NEBL, 2 << 4 | 0, 0, kb, 58); k_lock_set(&g, NEBL, 2 << 4 | 4, 0, kb, 66); k_lock_set(&g, NEBL, 2 << 4 | 8, 0, kb, 74); k_lock_set(&g, NEBL, 2 << 4 | 12, 0, kb, 84);
        { int q; for (q = 0; q < 16; q += 4) k_lock_set(&g, NEBL, 2 << 4 | q, 0, K_LOCK_LEVEL, 100), k_lock_set(&g, NEBL, 2 << 4 | q, 0, param_index(NEBL, "LOW"), 24); }   /* the break is the pad's: up, and with its low end */
        pad(3, 0, 8, EM, 104); pad(3, 8, 4, CM, 104); pad(3, 12, 4, DS, 104);
        stab(3, 1, -3, S1, 124, 96, 0); stab(3, 2, 6, S1, 108, 84, 0); stab(3, 5, -3, S1, 120, 92, 0); stab(3, 9, -3, S2_, 124, 96, 0); stab(3, 13, -3, S1, 124, 98, 0);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);

    /* the scenes and the chain */
    {
        enum { O = K_SCENE_REST };
        static const uint8_t SC[14][4] = {
            {0, O, O, O},   /*  1 the kick */
            {0, 0, O, O},   /*  2 the bass comes in */
            {4, 0, 0, O},   /*  3 the talk between the kicks, the pipe */
            {1, 0, 0, 0},   /*  4 the hat; the pad */
            {1, 1, 0, 0},   /*  5 the bass answers more */
            {3, 1, 1, O},   /*  6 full drums, no pad; the pump */
            {3, 2, 1, 0},   /*  7 the bass rolls; the pump */
            {0, 0, O, O},   /*  8 kick and bass alone again */
            {O, O, 2, 2},   /*  9 the break: the pad alone, a chord a bar, the pipe */
            {2, 0, 2, 2},   /* 10 the build: wood and skin rolling up, a high-pass fading in */
            {2, O, O, O},   /* 11 the bar before the drop: a roll */
            {3, 0, 1, 3},   /* 12 the drop */
            {5, 1, 1, 3},   /* 13 the drop, everyone answering more */
            {4, 0, 0, 0},   /* 14 the way out */
        };
        static const KChainEntry CH[] = {{0, 4}, {1, 8}, {2, 4}, {3, 8}, {4, 8}, {5, 8}, {6, 8}, {7, 4}, {8, 8}, {9, 4}, {10, 1}, {11, 8}, {12, 8}, {6, 8}, {5, 4}, {13, 8}, {0, 2}};
        int s;
        for (s = 0; s < 14; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
#define SFX(sc, eff, dep, rt, tg) (g.scene_fx[sc].mask |= (uint16_t)(1u << (eff)), g.scene_fx[sc].depth[eff] = (dep), g.scene_fx[sc].rate = (rt), g.scene_fx[sc].target = (tg))
        SFX(5, LFX_DUCK, 45, LFX_R4, LFX_T_NODRUM); SFX(6, LFX_DUCK, 50, LFX_R4, LFX_T_NODRUM);
        SFX(9, LFX_HIGH, 70, LFX_R4, LFX_T_ALL); SFX(10, LFX_ROLL, 100, LFX_R8, LFX_T_ALL); SFX(10, LFX_HIGH, 90, LFX_R8, LFX_T_ALL);
        SFX(11, LFX_DUCK, 50, LFX_R4, LFX_T_NODRUM); SFX(12, LFX_DUCK, 45, LFX_R4, LFX_T_NODRUM);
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
