/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Every factory preset of MuckeFM's instruments played alone, to listen to and to measure (tools/preset-audit.sh):
 * two bars of a line in sixteenths (a drum machine's sequence for Mutter), then two bars held (a chord for Nebel), 128 BPM.
 *   preset_audit OUT_DIR PLUGIN_DIR  ->  OUT_DIR/<engine>-<nn>-<name>.wav, and a line a preset: RMS, peak, the share of the
 *   spectrum under 150 Hz and over 4 kHz (a rough brightness), each half (line, held) */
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

/* one-pole splits: the energy under ~150 Hz, over ~4 kHz, of a mono signal */
static void bands(const float *x, int n, double *lo, double *hi, double *all)
{
    const float cl = 1.f - expf(-2.f * 3.14159265f * 150.f / 44100.f), ch = 1.f - expf(-2.f * 3.14159265f * 4000.f / 44100.f);
    float l = 0, h = 0;
    int i;
    *lo = *hi = *all = 0;
    for (i = 0; i < n; i++) {
        const float m = 0.5f * (x[2 * i] + x[2 * i + 1]);
        l += cl * (m - l); h += ch * (m - h);
        *lo += (double)l * l; *hi += (double)(m - h) * (m - h); *all += (double)m * m;
    }
}

int main(int argc, char **argv)
{
    static const char *SO[] = {"dfam.so", "taurus.so", "mops.so", "nebel.so"};
    static const char *TAG[] = {"mutter", "stier", "mops", "nebel"};
    const char *out = argc > 1 ? argv[1] : ".";
    int idx[4], e, n, i;
    for (e = 0; e < 4; e++) {
        char p[512];
        snprintf(p, sizeof p, "%s/%s", argc > 2 ? argv[2] : ".", SO[e]);
        if ((idx[e] = k_plugin_load_file(p)) < 0) { fprintf(stderr, "%s refused (%d)\n", p, idx[e]); return 1; }
    }
    for (e = 0; e < 4; e++) {
        const uint32_t uid = k_engine_uid(idx[e]);
        for (n = 0; n < k_factory_count(uid); n++) {
            const int bars = 4, fr = (int)(44100.0 * 60.0 / 128.0 * 4 * bars) + 44100, half = (int)(44100.0 * 60.0 / 128.0 * 8);
            float *buf = calloc((size_t)fr * 2, sizeof(float));
            double s2 = 0, lo, hi, all, lo2, hi2, all2;
            float pk = 0;
            char path[600], nm[40];
            int t, s;
            k_init(&g);
            for (t = 0; t < 4; t++) for (i = 0; i < 4; i++) { k_roll_fill(&g, t, i, 0, 60); memset(k_lanes_mut(&g, t, i), 0, sizeof(uint16_t) * K_LANES); }
            g.sound[0] = idx[e];
            k_factory_apply(&g, 0, n);
            g.bpm = 128;
            for (t = 1; t < 4; t++) g.params[t][K_PAGE_MIXER][0] = 0;
            k_pattern_set(&g, 0, 0);
            if (e == 0) {   /* Mutter: a drum machine's sequence, the kick-ish low steps on the quarters */
                static const int NT[16] = {36, 48, 43, 48, 36, 51, 43, 55, 36, 48, 43, 46, 36, 51, 48, 55};
                for (s = 0; s < 16; s++) k_roll_add(&g, 0, 0, s, NT[s], 1, s % 4 == 0 ? 127 : s % 2 ? 90 : 105);
            } else {        /* a minor line, an accent and a slide or two */
                static const int NT[16] = {33, 33, 45, 33, 36, 33, 43, 33, 33, 45, 33, 40, 31, 33, 45, 38};
                const int o = e == 3 ? 24 : e == 2 ? 12 : 0;
                for (s = 0; s < 16; s++) k_roll_add(&g, 0, 0, s, NT[s] + o, s == 11 ? 2 : 1, s % 4 == 2 ? 127 : 100);
            }
            /* bar 2 (the pattern's second half is the same line): bars 3-4 a held note, a chord on Nebel */
            k_pattern_set(&g, 0, 1);
            if (e == 0) { for (s = 0; s < 16; s += 2) k_roll_add(&g, 0, 1, s, s % 8 ? 43 : 36, 1, s % 8 ? 96 : 127); }
            else if (e == 3) { k_roll_add(&g, 0, 1, 0, 57, 14, 100); k_roll_add(&g, 0, 1, 0, 60, 14, 100); k_roll_add(&g, 0, 1, 0, 64, 14, 100); }
            else k_roll_add(&g, 0, 1, 0, 33 + (e == 2 ? 12 : 0), 14, 100);
            g.scene[0][0] = 0; g.scene[1][0] = 1;
            g.chain[0].scene = 0; g.chain[0].bars = 2; g.chain[1].scene = 1; g.chain[1].bars = 2;
            g.master = 100;
            k_audio_init(&a, 44100); k_audio_sync(&a, &g);
            g.playing = 1; g.chain_play = 1; k_audio_sync(&a, &g);
            for (i = 0; i < fr; i += 735) {
                const int m = fr - i < 735 ? fr - i : 735;
                if (i >= fr - 44100 && g.playing) { g.playing = 0; k_audio_sync(&a, &g); }
                k_audio_render(&a, buf + 2 * i, (size_t)m);
            }
            for (i = 0; i < 2 * fr; i++) { s2 += (double)buf[i] * buf[i]; if (fabsf(buf[i]) > pk) pk = fabsf(buf[i]); }
            bands(buf, half, &lo, &hi, &all);
            bands(buf + 2 * half, fr - half - 44100, &lo2, &hi2, &all2);
            snprintf(nm, sizeof nm, "%s", k_factory_name(uid, n));
            for (i = 0; nm[i]; i++) if (nm[i] == ' ' || nm[i] == '/') nm[i] = '_';
            snprintf(path, sizeof path, "%s/%s-%02d-%s.wav", out, TAG[e], n + 1, nm);
            wav(path, buf, fr);
            printf("%-7s %2d %-13s rms %6.1f  peak %5.1f | line rms %6.1f lo %3.0f%% hi %4.1f%% | held rms %6.1f lo %3.0f%% hi %4.1f%%\n",
                   TAG[e], n + 1, k_factory_name(uid, n), 10 * log10(s2 / (2.0 * fr) + 1e-30), 20 * log10(pk + 1e-12),
                   10 * log10(all / half + 1e-30), 100 * lo / (all + 1e-30), 100 * hi / (all + 1e-30),
                   10 * log10(all2 / (fr - half - 44100) + 1e-30), 100 * lo2 / (all2 + 1e-30), 100 * hi2 / (all2 + 1e-30));
            free(buf);
        }
    }
    return 0;
}
