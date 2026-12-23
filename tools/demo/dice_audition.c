/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Song Dice heard: a song a way, with MuckeFM's own instruments, to a WAV, and what it measures: the whole, each track alone (dB RMS while the
 * voice's part plays), how much is under 150 Hz.   dice_audition OUTDIR PLUGIN_DIR SEED GENRE [BARS] */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_plugin_load.h"
#include "kreisel_song.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "demo_common.h"
static float *play(int bars, int solo, int *fr)
{
    static KAudio au;
    float *b;
    int i, t;
    *fr = (int)(44100.0 * 60.0 / g.bpm * 4 * bars);
    b = calloc((size_t)*fr * 2 + 2048, sizeof *b);
    g.master = 100; g.mute = 0; g.solo = 0; g.playing = 0; g.chain_play = 0; g.scene_now = g.scene_next = -1;
    for (t = 0; t < 4; t++) if (solo >= 0 && t != solo) g.mute |= (uint8_t)(1u << t);
    k_audio_init(&au, 44100); k_audio_sync(&au, &g);
    g.playing = 1; g.chain_play = 1; k_audio_sync(&au, &g);
    for (i = 0; i < *fr; i += 735) k_audio_render(&au, b + 2 * i, (size_t)(*fr - i < 735 ? *fr - i : 735));
    return b;
}
static double rms(const float *b, int n) { double s = 0; int i; for (i = 0; i < 2 * n; i++) s += (double)b[i] * b[i]; return 10 * log10(s / (2.0 * n) + 1e-12); }
int main(int argc, char **argv)
{
    static const char *SO[5] = {"plaits.so", "taurus.so", "mops.so", "nebel.so", "dfam.so"};
    const int seed = atoi(argv[3]), ge = atoi(argv[4]), bars = argc > 5 ? atoi(argv[5]) : 16;
    int i, w, t, fr;
    char p[512];
    for (i = 0; i < 5; i++) { snprintf(p, sizeof p, "%s/%s", argv[2], SO[i]); if (k_plugin_load_file(p) < 0) { fprintf(stderr, "%s refused\n", p); return 1; } }
    for (w = 0; w < K_DICE_WAYS; w++) {
        static const uint8_t AT[9] = {0, 3, 6, 10, 14, 16, 19, 22, 28}, NT[9] = {67, 70, 72, 67, 65, 67, 70, 74, 63};
        float *b, pk = 0; double all, tr[4], lo = 0, tot = 0, l = 0;
        k_init(&g);
        g.dice.genre = (uint8_t)ge; g.dice.way = (uint8_t)w;
        for (i = 0; i < 5; i++) g.dice.seed[i] = (uint32_t)(seed * 7919 + i * 131 + w);
        for (i = 0; i < 9; i++) { g.dice.ev[i].at = AT[i]; g.dice.ev[i].note = NT[i]; g.dice.ev[i].len = (uint8_t)(1 + i % 3); }
        g.dice.n_ev = 9; g.dice.nch = 3; g.dice.ch[0] = 57; g.dice.ch[1] = 60; g.dice.ch[2] = 64;
        if (getenv("DICE_PLAYED")) {   /* four bars sung, a beat tapped, its snares and hats a little off (1), the same on the 16ths (2) */
            static const uint8_t A2[9] = {32, 35, 38, 42, 48, 50, 54, 58, 60}, N2[9] = {76, 74, 72, 69, 72, 74, 76, 79, 76};
            for (i = 0; i < 9; i++) { g.dice.ev[9 + i].at = A2[i]; g.dice.ev[9 + i].note = N2[i]; g.dice.ev[9 + i].len = (uint8_t)(1 + i % 3); }
            g.dice.n_ev = 18; g.dice.bars = 4; g.dice.tight = getenv("DICE_PLAYED")[0] == '2';
            for (i = 0; i < 2; i++) { g.dice.hit[0][i] = 0x0401; g.dice.hit[1][i] = 0x1210; g.dice.hit[2][i] = 0x4B4C; }
            for (i = 0; i < 32; i++) g.dice.nud[i] = (int8_t)(i % 4 == 0 ? 2 : i % 2 ? 4 : 1);
        }
        k_dice_make(&g);
        if (getenv("DICE_FX")) { g.dice.on = K_DICE_ROLL; k_dice_fx(&g, -1, ge, (uint32_t)atoi(getenv("DICE_FX")) * 7717u + 1u); g.dice.on = 0; }   /* other effects on it */
        { uint8_t f[4096]; const size_t n = k_song_save(&g, f, sizeof f); if (!n || n > 3584) { printf("SLOT %zu\n", n); return 1; }
          if (getenv("KRS_OUT")) { FILE *o; snprintf(p, sizeof p, "%s/%d%d.krs", argv[1], ge, w); if ((o = fopen(p, "wb"))) { fwrite(f, 1, n, o); fclose(o); } } }   /* (for tools/profile) */
        if (getenv("DICE_SOLO")) {   /* one track alone, to a WAV: DICE_SOLO=0 the drums */
            b = play(bars, atoi(getenv("DICE_SOLO")), &fr); snprintf(p, sizeof p, "%s/%d%d_%s_%d.wav", argv[1], ge, w, k_dice_genre(ge), seed); for (i = 0; p[i]; i++) if (p[i] == ' ') p[i] = '-';
            wav(p, b, fr); free(b); continue;
        }
        if (getenv("DICE_LEVELS")) {   /* only the tracks, a line each: role, engine, sound, its level on the mixer, RMS, peak */
            for (t = 0; t < 4; t++) {
                b = play(6, t, &fr); for (i = 0, pk = 0; i < 2 * fr; i++) if (fabsf(b[i]) > pk) pk = fabsf(b[i]);
                printf("%s|%d|%d|%d|%.1f|%.1f|%d\n", k_dice_role(&g, t), (int)k_engine_uid(g.sound[t]), g.factory[t] & 31, g.params[t][K_PAGE_MIXER][0], rms(b, fr), 20 * log10(pk + 1e-9), ge); free(b); }
            continue;
        }
        if (bars > 40) g.chain_pos = 0;
        b = play(bars, -1, &fr);
        all = rms(b, fr);
        for (i = 0; i < 2 * fr; i++) if (fabsf(b[i]) > pk) pk = fabsf(b[i]);
        for (i = 0; i < fr; i++) { const double m = b[2 * i] + b[2 * i + 1]; l += (m - l) * 0.0211; lo += l * l; tot += m * m; }
        snprintf(p, sizeof p, "%s/%d%d_%s_%s_%d.wav", argv[1], ge, w, k_dice_genre(ge), k_dice_way(ge, w), seed);
        for (i = 0; p[i]; i++) if (p[i] == ' ') p[i] = '-';
        wav(p, b, fr); free(b);
        for (t = 0; t < 4; t++) { b = play(8, t, &fr); tr[t] = rms(b, fr); free(b); }
        printf("%-9s %-9s %3d bpm all %5.1f pk %5.1f low %3.0f%% | drums %5.1f bass %5.1f %-10s %-6s %5.1f %-10s %-6s %5.1f %s\n", k_dice_genre(ge), k_dice_way(ge, w), g.bpm, all, 20 * log10(pk + 1e-9),
               100 * lo / (tot + 1e-9), tr[0], tr[1], g.preset_name[1], k_dice_role(&g, 2), tr[2], g.preset_name[2], k_dice_role(&g, 3), tr[3], g.preset_name[3]);
    }
    return 0;
}
