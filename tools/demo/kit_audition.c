/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Kiesel's kits heard with the beat they are for (tools/kit-audition.sh): each factory preset of Kiesel on track 1, Groove's
 * main part of its style written into pattern A (Classic: Techno's), four bars at the style's tempo, the other tracks silent.
 *   kit_audition OUT_DIR PLUGIN_DIR  ->  OUT_DIR/kiesel-<nn>-<name>.wav, and a line a kit: RMS and peak */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_plugin_load.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define DRUM 0
#include "demo_common.h"

static KAudio a;

int main(int argc, char **argv)
{
    static const uint8_t BPM[8] = {130, 174, 124, 145, 118, 165, 80, 108};   /* (as Groove's STYLE_BPM) */
    char p[512];
    int ki, n, i, t;
    uint32_t uid;
    snprintf(p, sizeof p, "%s/plaits.so", argc > 2 ? argv[2] : ".");
    if ((ki = k_plugin_load_file(p)) < 0) { fprintf(stderr, "%s refused (%d)\n", p, ki); return 1; }
    uid = k_engine_uid(ki);
    for (n = 0; n < k_factory_count(uid); n++) {
        const int style = n ? n - 1 : 0, bars = 4;
        const int fr = (int)(44100.0 * 60.0 / BPM[style] * 4 * bars) + 44100;
        float *buf = calloc((size_t)fr * 2, sizeof(float));
        double s2 = 0;
        float pk = 0;
        char path[600], nm[40];
        k_init(&g);
        for (t = 0; t < 4; t++) for (i = 0; i < 4; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
        k_track_engine(&g, 0, ki);
        if (k_factory_apply(&g, 0, n)) { fprintf(stderr, "kit %d not applied\n", n); return 1; }
        g.track = 0; k_pattern_set(&g, 0, 0);
        if (!k_seq_tool(&g, K_TOOL_GROOVE, style, 1)) { fprintf(stderr, "groove %d refused\n", style); return 1; }
        g.bpm = BPM[style];
        for (t = 1; t < 4; t++) g.params[t][K_PAGE_MIXER][0] = 0;
        g.scene[0][0] = 0; g.chain[0].scene = 0; g.chain[0].bars = (uint8_t)bars;
        g.master = 100;
        k_audio_init(&a, 44100); k_audio_sync(&a, &g);
        g.playing = 1; g.chain_play = 1; k_audio_sync(&a, &g);
        for (i = 0; i < fr; i += 735) {
            const int m = fr - i < 735 ? fr - i : 735;
            if (i >= fr - 44100 && g.playing) { g.playing = 0; k_audio_sync(&a, &g); }
            k_audio_render(&a, buf + 2 * i, (size_t)m);
        }
        for (i = 0; i < 2 * fr; i++) { s2 += (double)buf[i] * buf[i]; if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]); }
        snprintf(nm, sizeof nm, "%s", k_factory_name(uid, n));
        for (i = 0; nm[i]; i++) if (nm[i] == ' ' || nm[i] == '/') nm[i] = '_';
        snprintf(path, sizeof path, "%s/kiesel-%02d-%s.wav", argc > 1 ? argv[1] : ".", n + 1, nm);
        wav(path, buf, fr);
        printf("%2d %-13s %3d BPM  rms %6.1f  peak %5.1f\n", n + 1, k_factory_name(uid, n), BPM[style],
               10 * log10(s2 / (2.0 * fr) + 1e-30), 20 * log10(pk + 1e-12));
        free(buf);
    }
    return 0;
}
