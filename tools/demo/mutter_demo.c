/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* MuckeFM's demo set "VIER MUETTER" (D minor, 118 BPM): four tracks of the same engine, Mutter (a drum and sequencer synth after
 * the DFAM), each a voice of a percussion piece, each its own length (8, 7, 6, 5 steps) so the four drift against each other and
 * meet again every 840 steps. An original composition of MuckeFM's. Built and saved as acid_demo.c is (tools/make-demo.sh).
 *   mutter_demo OUT.krs OUT.wav PLUGIN_DIR */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DRUM 0
#include "demo_common.h"

#define D2 38
#define F2 41
#define A2 45
#define C3 48
#define D3 50
#define F3 53
#define A3 57
#define R {-1, 0, 0}

int main(int argc, char **argv)
{
    const char *krs = argc > 1 ? argv[1] : "vier-muetter.krs", *out = argc > 2 ? argv[2] : "vier-muetter.wav";
    char p[512];
    int mutter, t, i;
    snprintf(p, sizeof p, "%s/dfam.so", argc > 3 ? argv[3] : ".");
    if ((mutter = k_plugin_load_file(p)) < 0) { fprintf(stderr, "%s refused (%d)\n", p, mutter); return 1; }
    k_init(&g);
    for (t = 0; t < 4; t++) {
        g.sound[t] = mutter;
        for (i = 0; i < 4; i++) k_roll_fill(&g, t, i, 0, 60);
    }
    snprintf(g.song_name, sizeof g.song_name, "4 MUETTER");
    g.bpm = 118; g.swing = 12;
    {
        static const char *const NAME[4] = {"KICK", "SNARE", "METALL", "BASS"};
        for (t = 0; t < 4; t++) snprintf(g.preset_name[t], sizeof g.preset_name[t], "%s", NAME[t]);
    }
    /* the four voices (Mutter's own presets, a little moved) */
    sound(0, "SEQP=1+2 FRQ1=0 EG1=58 VDCY=68 WAVE=T/T LV1=127 LV2=0 NOIS=0 FM=0 EG2=0 CUT=90 RES=0 VEG=60 FDCY=40 NMOD=0 ATK=Fast ADCY=80");
    sound(1, "SEQP=1+2 FRQ1=19 EG1=25 VDCY=50 LV1=90 LV2=0 NOIS=120 NMOD=30 CUT=100 VEG=30 FDCY=45 ADCY=58");
    sound(2, "SEQP=2 WAVE=S/S SYNC=1 FRQ1=19 FRQ2=31 EG2=40 VDCY=55 LV1=60 LV2=110 FM=40 MODE=HP CUT=70 RES=60 ADCY=50");
    sound(3, "SEQP=1+2 FRQ1=-12 FRQ2=-12 EG1=0 EG2=0 WAVE=S/T LV1=110 LV2=90 CUT=55 RES=70 VEG=70 FDCY=55 ATK=Slow ADCY=80");
    {   /* the lengths: 8 7 6 5 */
        static const int LEN[4] = {8, 7, 6, 5};
        for (t = 0; t < 4; t++) g.params[t][K_PAGE_SCL][4] = (KVal)(LEN[t] - 1);
    }
    for (t = 0; t < 4; t++) { g.params[t][K_PAGE_SCL][0] = 2; g.params[t][K_PAGE_FX][4] = K_FX_TYPES - 1; g.params[t][K_PAGE_FX][7] = 100; }   /* D; the channel strip */
    g.params[0][K_PAGE_MIXER][0] = 92; g.params[1][K_PAGE_MIXER][0] = 80; g.params[2][K_PAGE_MIXER][0] = 72; g.params[3][K_PAGE_MIXER][0] = 84;
    g.params[1][K_PAGE_MIXER][1] = 40; g.params[2][K_PAGE_MIXER][1] = 64;   /* the snare a little left, the metal right */
    g.params[2][K_PAGE_MIXER][2] = 30; g.params[1][K_PAGE_MIXER][3] = 18;   /* the metal in the room, the snare in the delay */
    {
        static const St K_A[8] = {{D2, 1, 0}, R, R, R, {D2, 0, 0}, R, {D2, 0, 0}, R};
        static const St K_B[8] = {{D2, 1, 0}, R, {D2, 0, 0}, R, {D2, 1, 0}, R, {D2, 0, 0}, {D2, 0, 0}};
        static const St S_A[7] = {R, R, {D3, 1, 0}, R, R, R, {D3, 0, 0}};
        static const St S_B[7] = {R, {D3, 0, 0}, {D3, 1, 0}, R, {D3, 0, 0}, R, {D3, 1, 0}};
        static const St M_A[6] = {{A3, 1, 0}, R, {F3, 0, 0}, R, {C3, 0, 0}, R};
        static const St M_B[6] = {{A3, 1, 0}, {F3, 0, 0}, {D3, 0, 0}, {A3, 0, 0}, {C3, 1, 0}, {F3, 0, 0}};
        static const St B_A[5] = {{D2, 1, 0}, R, {F2, 0, 0}, R, {A2, 0, 0}};
        static const St B_B[5] = {{D2, 1, 0}, {D2, 0, 0}, {F2, 0, 0}, {C3, 1, 0}, {A2, 0, 0}};
        line(0, 0, K_A, 8, 1); line(0, 1, K_B, 8, 1); line(1, 0, S_A, 7, 1); line(1, 1, S_B, 7, 1);
        line(2, 0, M_A, 6, 1); line(2, 1, M_B, 6, 1); line(3, 0, B_A, 5, 2); line(3, 1, B_B, 5, 1);
    }
    for (t = 0; t < 4; t++) k_pattern_set(&g, t, 0);
    {
        static const uint8_t SC[6][4] = {{0, 4, 4, 4}, {0, 0, 4, 4}, {0, 0, 0, 4}, {0, 0, 0, 0}, {1, 1, 1, 1}, {4, 1, 1, 0}};
        static const KChainEntry CH[] = {{0, 2}, {1, 2}, {2, 4}, {3, 8}, {4, 8}, {5, 2}, {4, 8}, {3, 4}};
        int s;
        for (s = 0; s < 6; s++) for (t = 0; t < 4; t++) g.scene[s][t] = SC[s][t];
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
        const int bars = 24, fr = (int)(44100.0 * 60.0 / 118.0 * 4 * bars) + 44100;
        float *buf = calloc((size_t)fr * 2, sizeof(float));
        double s2 = 0; float pk = 0;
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
