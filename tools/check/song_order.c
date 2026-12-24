/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* A song and a user preset written with one build of our instruments load with the same values under another (their values in
 * another order, moved between SEL and EDIT): songs, presets and step locks find a value by its label. tools/check/song_order.sh
 * builds the plugins of a git ref (old) and of the work tree (new) and runs, linked with Fune's core:
 *   song-order save <old plugin dir> <dir>    each instrument on track 1, every value set apart, a lock on step 1 for each value;
 *                                             <dir>/<uid>.song, <uid>.preset and <uid>.txt (label value lock, as the old build had them)
 *   song-order load <new plugin dir> <dir>    loads each and compares by label; exit 0 only when every value and lock is the same */
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_plugin.h"
#include "kreisel_plugin_load.h"
#include "kreisel_song.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const UID[] = {"mutr", "mops", "nebl", "stir", "kies"};
static uint8_t buf[1 << 17];
static KApp app;

#define PLACE(u, en) ((u) ? 1 : (en)->nparams - 4)   /* (Mutter's VEG, Nebel's KTRK: moved in 0.8.36) */
static int engine_of(const char *u) { return k_engine_find(K_UID(u[0], u[1], u[2], u[3])); }
static int value_for(const KParamDesc *d, int i) { const int span = d->max - d->min + 1; return d->min + (i * 37 + 11) % (span > 0 ? span : 1); }
static int lock_for(const KParamDesc *d, int i) { const int span = d->max - d->min + 1; return d->min + (i * 53 + 5) % (span > 0 ? span : 1); }
static int lock_of(const KApp *a, int k)
{
    const int s = k_lock_find(a, 0, 0, 0, k);
    return s < 0 ? -9999 : a->locks[s].v;
}
static int value_of(const KApp *a, int i) { return k_is_drum(a, 0) ? a->plug_lane[0][3][i] : a->params[0][K_PAGE_SOUND][4 + i]; }

static int wr(const char *path, const uint8_t *b, size_t n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    fwrite(b, 1, n, f); fclose(f);
    return 1;
}
static size_t rd(const char *path, uint8_t *b, size_t cap)
{
    FILE *f = fopen(path, "rb");
    size_t n;
    if (!f) return 0;
    n = fread(b, 1, cap, f); fclose(f);
    return n;
}

static int save(const char *dir)
{
    unsigned u;
    for (u = 0; u < sizeof UID / sizeof UID[0]; u++) {
        const int e = engine_of(UID[u]);
        const KEngine *en;
        char path[512];
        FILE *t;
        size_t n;
        int i, l;
        if (e < 0) { printf("FAIL save: no %s\n", UID[u]); return 1; }
        en = k_engine_at(e);
        k_init(&app);
        k_track_engine(&app, 0, e);
        if (en->drum) app.plug_lane_uid[0] = en->uid;   /* (a drum: its lanes' own values are the ones kept) */
        for (i = 0; i < en->nparams; i++) {
            app.params[0][K_PAGE_SOUND][4 + i] = value_for(&en->edit[i], i);
            for (l = 0; l < K_LANES; l++) app.plug_lane[0][l][i] = value_for(&en->edit[i], i + l);
            if (!k_lock_set(&app, 0, 0, 0, i, lock_for(&en->edit[i], i))) { printf("FAIL save: lock %s %d\n", UID[u], i); return 1; }
        }
        app.params[0][K_PAGE_LFO][K_LFO_TO] = (KVal)(K_LFO_TO_ENG + PLACE(u, en));   /* (what names a value by its place: the LFO's target, a MIDI CC) */
        if (!en->drum) (void)k_cc_map_set(&app, 0, 20, K_PAGE_SOUND, PLACE(u, en));
        snprintf(path, sizeof path, "%s/%s.place", dir, UID[u]);
        if (!(t = fopen(path, "w"))) return 1;
        fprintf(t, "%s\n", en->edit[PLACE(u, en)].label); fclose(t);
        snprintf(path, sizeof path, "%s/%s.txt", dir, UID[u]);
        if (!(t = fopen(path, "w"))) return 1;
        for (i = 0; i < en->nparams; i++) fprintf(t, "%s %d %d\n", en->edit[i].label, value_of(&app, i), lock_of(&app, i));
        fclose(t);
        n = k_song_save(&app, buf, sizeof buf);
        snprintf(path, sizeof path, "%s/%s.song", dir, UID[u]);
        if (!n || !wr(path, buf, n)) { printf("FAIL save: song %s\n", UID[u]); return 1; }
        n = k_preset_save(&app, 0, "ORDER", buf, sizeof buf);
        snprintf(path, sizeof path, "%s/%s.preset", dir, UID[u]);
        if (!n || !wr(path, buf, n)) { printf("FAIL save: preset %s\n", UID[u]); return 1; }
        printf("saved %s: %d values (page2 %d)\n", UID[u], en->nparams, en->page2);
    }
    return 0;
}

static int load(const char *dir)
{
    unsigned u;
    int bad = 0;
    for (u = 0; u < sizeof UID / sizeof UID[0]; u++) {
        const int e = engine_of(UID[u]);
        const KEngine *en;
        char path[512], lab[32];
        FILE *t;
        size_t n;
        int v, lk, i, found = 0, pass;
        if (e < 0) { printf("FAIL load: no %s\n", UID[u]); return 1; }
        en = k_engine_at(e);
        for (pass = 0; pass < 2; pass++) {   /* the song, then the preset (no locks: a preset has none) */
            k_init(&app);
            snprintf(path, sizeof path, "%s/%s.%s", dir, UID[u], pass ? "preset" : "song");
            n = rd(path, buf, sizeof buf);
            if (pass) k_track_engine(&app, 0, e);
            if (!n || (pass ? k_preset_load(&app, 0, buf, n) : k_song_load(&app, buf, n)) != K_SONG_OK || app.sound[0] != e) {
                printf("FAIL %s: %s not loaded\n", UID[u], path); bad++; continue;
            }
            snprintf(path, sizeof path, "%s/%s.place", dir, UID[u]);
            if ((t = fopen(path, "r"))) {
                const int to = app.params[0][K_PAGE_LFO][K_LFO_TO] - K_LFO_TO_ENG; int pg = -1, idx = -1;
                if (fscanf(t, "%31s", lab) != 1) lab[0] = 0;
                fclose(t);
                if (to < 0 || strcmp(en->edit[to].label, lab)) { printf("FAIL %s: the LFO goes to %s, was %s\n", UID[u], to < 0 ? "-" : en->edit[to].label, lab); bad++; }
                if (!pass && !en->drum && (!k_cc_target(&app, 0, 20, &pg, &idx) || strcmp(en->edit[idx + (pg == K_PAGE_EDIT ? en->page2 : 0)].label, lab))) { printf("FAIL %s: CC 20 no longer on %s\n", UID[u], lab); bad++; }
            }
            snprintf(path, sizeof path, "%s/%s.txt", dir, UID[u]);
            if (!(t = fopen(path, "r"))) return 1;
            found = 0;
            while (fscanf(t, "%31s %d %d", lab, &v, &lk) == 3) {
                for (i = 0; i < en->nparams && strcmp(en->edit[i].label, lab); i++) {}
                if (i == en->nparams) { printf("FAIL %s: %s gone\n", UID[u], lab); bad++; continue; }
                found++;
                if (value_of(&app, i) != v) { printf("FAIL %s %s: %s %d, was %d\n", UID[u], pass ? "preset" : "song", lab, value_of(&app, i), v); bad++; }
                if (!pass && lock_of(&app, i) != lk) { printf("FAIL %s song: %s's lock %d, was %d\n", UID[u], lab, lock_of(&app, i), lk); bad++; }
            }
            fclose(t);
        }
        printf("%s: %d values compared (page2 %d)\n", UID[u], found, en->page2);
    }
    printf(bad ? "song-order: %d FAILED\n" : "song-order: OK\n", bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    static const KDeviceCaps desk = {44100u, 1u << 22, 20000u, K_AUDIO_VOICES, K_NEED_FLOAT};
    if (argc != 4) { fprintf(stderr, "usage: song-order save|load <plugin dir> <dir>\n"); return 2; }
    k_plugin_set_caps(&desk);
    printf("plugins: %d\n", k_plugin_load_dir(argv[2]));
    return !strcmp(argv[1], "save") ? save(argv[3]) : load(argv[3]);
}
