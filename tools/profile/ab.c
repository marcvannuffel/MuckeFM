/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* The same sound and the same pictures? Built once against each of two Fune trees with the FM-1's own settings (ab.sh), run alike, the lines
 * compared: each holds the hash of every sample (and the meters) and of every picture of one round.
 *   ab PLUGIN_DIR songs SONG.krs ...     each scene of a demo song, as it is and with values turned
 *   ab PLUGIN_DIR fuzz FROM ROUNDS       songs of every kind, instruments, effects, lanes' EQ, sends, pans at random; the panel played, a picture a step
 *   ab PLUGIN_DIR board FROM ROUNDS      Song Dice: its board and the screens beside it, what the FM-1 measures at random */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_engine.h"
#include "kreisel_fx.h"
#include "kreisel_plugin.h"
#include "kreisel_plugin_load.h"
#include "kreisel_save.h"
#include "kreisel_song.h"
#include "draw.h"
#include "gfx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static KApp a;
static KAudio au;
static KCursorVisual shown;
static uint32_t now, R;
static uint64_t ha, hp;
static long nz, pics, engs[64], fxs[64], eqs;
static uint8_t disk[2][32][4096];
static size_t disk_n[2][32];
static long d_read(void *c, int kind, int slot, uint8_t *p, size_t cap) { (void)c; kind = kind != 0; if (slot > 31 || !disk_n[kind][slot] || disk_n[kind][slot] > cap) return 0; memcpy(p, disk[kind][slot], disk_n[kind][slot]); return (long)disk_n[kind][slot]; }
static int d_write(void *c, int kind, int slot, const uint8_t *p, size_t n) { (void)c; kind = kind != 0; if (slot > 31 || n > 4096) return -1; memcpy(disk[kind][slot], p, n); disk_n[kind][slot] = n; return 0; }
static unsigned rn(unsigned n) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return (R >> 3) % n; }
static void mix(uint64_t *h, const void *p, size_t n)
{
    const uint8_t *b = p;
    uint64_t x = *h;
    while (n--) { x ^= *b++; x *= 1099511628211ull; }
    *h = x;
}
static void run(int blocks)
{
    static int32_t o[2 * 441];
    int i;
    while (blocks--) {
        KNoteEv e;
        now += 10; k_tick(&a, now); k_audio_sync(&au, &a);
        while (k_take_note(&a, &e)) k_audio_note(&au, e.track, e.note, e.vel, e.vel > 0);
        k_audio_render_s32(&au, o, 441); k_audio_song_follow(&au, &a);
        if (a.playing && au.current_step >= 0) { a.step = au.current_step; a.beat = (au.current_step / 4) & 3; }
        mix(&ha, o, sizeof o);
        for (i = 0; i < 882; i++) nz += o[i] != 0;
    }
}
static void picture(void)
{
    const GCanvas *c;
    k_set_out_peak(&a, au.pk_out[0], au.pk_out[1], now);
    k_audio_take_peaks(&au, &a, now, 0);
    mix(&ha, a.lane_pk, sizeof a.lane_pk); mix(&ha, a.gr_t, sizeof a.gr_t); mix(&ha, &a.gr_m, 1);
    ui_draw(&a, &shown, now);
    c = ui_draw_canvas();
    mix(&hp, c->px, (size_t)(c->w * c->h) * sizeof c->px[0]);
    pics++;
}
static void act(int t, int x, int y) { k_dispatch(&a, (KAction){(KActionType)t, x, y, now}); }
static void some_values(int t, int all)
{
    const KEngine *e = k_engine_at(a.sound[t]);
    int i, l, s;
    for (i = 0; i < e->nparams; i++) if (all || !rn(4)) a.params[t][K_PAGE_SOUND][4 + i] = (KVal)(e->edit[i].min + (int)rn((unsigned)(e->edit[i].max - e->edit[i].min + 1)));
    a.params[t][K_PAGE_MIXER][0] = (KVal)(40 + rn(61)); a.params[t][K_PAGE_MIXER][1] = (KVal)(rn(2) ? 50 : rn(101));
    for (i = 2; i < 4; i++) a.params[t][K_PAGE_MIXER][i] = (KVal)(rn(2) ? 0 : rn(101));
    for (s = 0; s < K_FX_SLOTS; s++) {
        const int ty = rn(3) ? (int)rn((unsigned)k_effect_count() + 1u) : 0;
        int k;
        a.params[t][K_PAGE_FX][s * 4] = (KVal)ty; fxs[ty]++;
        for (k = 0; k < 2 + K_FX_EXTRA_PER_SLOT; k++) a.params[t][K_PAGE_FX][k_fx_store_param(s, k)] = (KVal)rn(101);
        a.params[t][K_PAGE_FX][s * 4 + 3] = (KVal)(rn(3) ? 100 : rn(101));
    }
    for (l = 0; l < K_LANES; l++) {
        for (i = 0; i < 3; i++) { a.lane_eq[t][l][i] = (KVal)(rn(2) ? 0 : (int)rn(128) - 64); eqs += a.lane_eq[t][l][i] != 0; }
        a.lane_out[t][l][0] = (KVal)rn(3);
        for (i = 1; i < 3; i++) a.lane_out[t][l][i] = (KVal)(rn(3) ? 0 : rn(101));
    }
    if (!rn(3)) a.params[t][K_PAGE_SCL][6] = (KVal)rn(3);   /* (LOWS: the lows past the inserts) */
    engs[a.sound[t] & 63]++;
}
static void steps(int t)
{
    int i, l;
    if (k_is_drum(&a, t)) { for (l = 0; l < K_LANES; l++) k_lanes_mut(&a, t, a.pattern[t])[l] = (uint16_t)(rn(65536) & rn(65536)); }
    else for (i = 0; i < 10; i++) k_roll_add(&a, t, a.pattern[t], (int)rn(16), 24 + (int)rn(72), 1 + (int)rn(6), 1 + (int)rn(127));
}
static int held[128];
static void letgo(void) { int i; for (i = 0; i < 61; i++) if (held[i]) { if (i < 27) act(K_ACT_KEY, i, 0); else if (i < 60) act(K_ACT_PAGE_GROUP_UP, i - 40, 0); else act(K_ACT_HOME_UP, 0, 0); held[i] = 0; } }
static void press(void)
{
    const unsigned k = rn(100);
    if (k < 26) { const int id = (int)rn(27); if (held[id]) { act(K_ACT_KEY, id, 0); held[id] = 0; } else { act(K_ACT_KEY, id, (int)(1 + rn(127)) << 8 | 1); held[id] = 1; } }
    else if (k < 50) { const int g = (int)rn(K_GROUP_COUNT); if (held[40 + g]) { act(K_ACT_PAGE_GROUP_UP, g, 0); held[40 + g] = 0; } else { act(K_ACT_PAGE_GROUP_DOWN, g, 0); held[40 + g] = 1; } }
    else if (k < 55) { if (held[60]) act(K_ACT_HOME_UP, 0, 0); else act(K_ACT_HOME_DOWN, 0, 0); held[60] = !held[60]; }
    else if (k < 72) act(K_ACT_KNOB_TURN, (int)rn(4), rn(2) ? (int)rn(5) + 1 : -(int)rn(5) - 1);
    else if (k < 82) act(K_ACT_SELECT_DELTA, rn(2) ? 1 : -1, 0);
    else if (k < 86) act(K_ACT_TYPE_DELTA, rn(2) ? 1 : -1, 0);
    else if (k < 89) act(K_ACT_SOUND_DELTA, rn(2) ? 1 : -1, 0);
    else if (k < 92) act(K_ACT_OCTAVE_DELTA, rn(2) ? 1 : -1, 0);
    else if (k < 94) act(K_ACT_SAVE, 0, 0);
    else if (k < 96) act(K_ACT_REC, 0, 0);
    else if (!a.playing || !rn(3)) act(K_ACT_PLAY, 0, 0);
    if (rn(5) == 0) letgo();
}
static void line(const char *what, int n)
{
    printf("%s %d sound %016llx pictures %016llx (%ld samples not 0, %ld pictures)\n", what, n, (unsigned long long)ha, (unsigned long long)hp, nz, pics);
    fflush(stdout);
    ha = hp = 14695981039346656037ull; nz = pics = 0;
}
int main(int argc, char **argv)
{
    static const KStore st = {d_read, d_write, 0, 0, 0, 0, 0};
    int w, h, i, t, r;
    if (argc < 4) return 2;
    fprintf(stderr, "plugins: %d\n", k_plugin_load_dir(argv[1]));
    for (i = 0; i < k_profile_count(); i++) { const KProfile *p = k_profile_at(i); k_profile_size(p, &w, &h); if (w == 240 && h == 240) break; }
    if (i >= k_profile_count() || !ui_draw_init(k_profile_at(i), K_THEME_DARK)) return 1;
    k_init(&a); k_set_shown(&a, k_profile_at(i)->shown); k_set_layout(&a, k_profile_layout(k_profile_at(i)));
    k_store_set(&st);
    ha = hp = 14695981039346656037ull;
    if (!strcmp(argv[2], "songs")) {
        for (r = 3; r < argc; r++) {
            static uint8_t b[8192];
            FILE *f = fopen(argv[r], "rb");
            const size_t n = f ? fread(b, 1, sizeof b, f) : 0;
            int s, turned;
            if (f) fclose(f);
            for (turned = 0; turned < 2; turned++) {
                R = 77u + (uint32_t)r;
                if (k_song_load(&a, b, n) != K_SONG_OK) { printf("%s: not loaded\n", argv[r]); return 1; }
                k_audio_init(&au, 44100); k_audio_sync(&au, &a); act(K_ACT_PLAY, 0, 0);
                for (s = 0; s < K_SCENES; s++) {
                    if (!k_scene_used(&a, s)) continue;
                    k_scene_launch(&a, s, now);
                    if (turned) { a.bpm = (KVal)(70 + rn(120)); for (t = 0; t < K_TRACKS; t++) if (rn(2)) some_values(t, 0); }
                    for (i = 0; i < 70; i++) { run(5); if (i % 3 == 0) picture(); }
                }
                if (a.playing) act(K_ACT_PLAY, 0, 0);
                run(100);
                line(argv[r], turned);
            }
        }
    } else if (!strcmp(argv[2], "board")) {
        const int from = atoi(argv[3]), rounds = argc > 4 ? atoi(argv[4]) : 20;
        for (r = from; r < from + rounds; r++) {
            static int32_t wave[512];
            R = (uint32_t)r * 2246822519u | 1u; for (i = 0; i < 5; i++) rn(2);
            k_init(&a); a.clock_ms = now; memset(held, 0, sizeof held); a.tool_rng = R; k_audio_init(&au, 44100); k_dice_start(&a, now);
            for (i = 0; i < 420; i++) {
                KMeter *const m = &a.meter;
                if (!a.dice.on && !rn(12)) { letgo(); k_dice_start(&a, now); }
                if (i % 3 == 0) { if (rn(4)) { const int id = (int)rn(27); if (held[id]) act(K_ACT_KEY, id, 0); else act(K_ACT_KEY, id, (int)(1 + rn(127)) << 8 | 1); held[id] = !held[id]; } else press(); }
                m->batt = (uint16_t)rn(40000); m->knob = (uint16_t)rn(33000); m->press = (uint16_t)rn(33000); m->load = (uint16_t)(rn(6) ? rn(9300) : 9300 + rn(700)); m->loop = (uint16_t)rn(60000);
                m->pk[0] = (uint16_t)rn(40000); m->pk[1] = (uint16_t)rn(40000); m->btn = (uint16_t)(rn(3) ? 32768 : rn(65536)); m->rounds = rn(3000); m->clk = rn(1u << 28); m->wave = wave;
                for (t = 0; t < 3; t++) m->pin[t] = rn(1u << 28);
                run(1 + (int)rn(4)); picture();
            }
            letgo();
            line("board", r);
        }
    } else {
        const int from = atoi(argv[3]), rounds = argc > 4 ? atoi(argv[4]) : 100;
        for (r = from; r < from + rounds; r++) {
            R = (uint32_t)r * 2654435761u | 1u; for (i = 0; i < 5; i++) rn(2);
            k_init(&a); a.clock_ms = now; memset(held, 0, sizeof held);
            if (r % 3 == 1) k_song_clear(&a);
            if (r % 3 == 2) { a.dice.genre = (uint8_t)rn(9); a.dice.way = (uint8_t)rn((unsigned)k_dice_ways(a.dice.genre)); for (i = 0; i < 5; i++) a.dice.seed[i] = rn(1u << 28); k_dice_make(&a); memset(&a.dice, 0, sizeof a.dice); }
            a.tool_rng = R; a.song_from = 0; a.song_changed = 0;
            k_audio_init(&au, 44100);
            if (r % 3 != 2 || rn(3) == 0)
                for (t = 0; t < K_TRACKS; t++) { k_track_engine(&a, t, (t + r) % 3 ? (int)rn((unsigned)k_engine_count()) : K_ENGINE_COUNT - 1); steps(t); }
            for (t = 0; t < K_TRACKS; t++) some_values(t, r & 1);
            a.bpm = (KVal)(60 + rn(140)); a.master = (KVal)(rn(4) ? 30 + rn(71) : rn(2) ? 100 : rn(20)); a.set_v[K_SET_STEREO] = (uint8_t)(rn(2) ? 0 : rn(3));
            for (i = 0; i < 8; i++) a.params[0][K_PAGE_MASTER][i] = (KVal)(r % 2 ? 0 : rn(101));
            if (r % 2) { a.params[0][K_PAGE_MASTER][3] = 100; for (i = 4; i < 8; i++) a.params[0][K_PAGE_MASTER][i] = 50; }
            act(K_ACT_PLAY, 0, 0);
            for (i = 0; i < 150; i++) {
                press(); run(1 + (int)rn(6)); picture();
                if (i % 30 == 29) { t = (int)rn(K_TRACKS); some_values(t, 0); a.bpm = (KVal)(60 + rn(140)); }
            }
            letgo();
            line("round", r);
        }
        fprintf(stderr, "instruments on tracks:"); for (i = 0; i < k_engine_count(); i++) fprintf(stderr, " %s %ld", k_engine_at(i)->name, engs[i]);
        fprintf(stderr, "\neffects:"); for (i = 0; i <= k_effect_count(); i++) fprintf(stderr, " %d:%ld", i, fxs[i]);
        fprintf(stderr, "\nlanes' EQ values: %ld\n", eqs);
    }
    return 0;
}
