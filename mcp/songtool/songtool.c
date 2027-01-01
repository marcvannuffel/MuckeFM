/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* The MCP server's song tool: Fune's core (no screen, no sound out) and MuckeFM's five instruments as WebAssembly, so a song file
 * from the FM-1 can be read and changed exactly as the device would (the same code): its engines, every value by its page and
 * card name, notes, drum lanes, scenes, the chain, tempo. Built by mcp/build-songtool.sh; used by mcp/src/song.js.
 * Every answer that is more than a number is JSON in one buffer (st_json), valid until the next call. */
#include "kreisel.h"
#include "kreisel_song.h"
#include "kreisel_engine.h"
const char *ui_item_name(const KApp *a, KPage page, int i);   /* (kreisel_label.h: its fx_name is not ours) */
#include "kreisel_plugin.h"
#include <emscripten/emscripten.h>
#include <stdio.h>
#include <string.h>

const KPlugin *kplug_x_dfam(void);
const KPlugin *kplug_x_taurus(void);
const KPlugin *kplug_x_plaits(void);
const KPlugin *kplug_x_mops(void);
const KPlugin *kplug_x_nebel(void);

static KApp app;
static char out[65536];
static int olen;
static uint8_t io[8192];

static void o(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void o(const char *fmt, ...)
{
    va_list v;
    if (olen >= (int)sizeof out - 1) return;
    va_start(v, fmt);
    olen += vsnprintf(out + olen, sizeof out - (size_t)olen, fmt, v);
    va_end(v);
    if (olen > (int)sizeof out - 1) olen = (int)sizeof out - 1;
}
static void ostr(const char *s)   /* a JSON string */
{
    o("\"");
    for (; s && *s; s++) {
        if (*s == '"' || *s == '\\') o("\\%c", *s);
        else if ((unsigned char)*s < 32) o(" ");
        else o("%c", *s);
    }
    o("\"");
}
static int track_ok(int t) { return t >= 0 && t < K_TRACKS; }

EMSCRIPTEN_KEEPALIVE const char *st_json(void) { return out; }
EMSCRIPTEN_KEEPALIVE uint8_t *st_io(void) { return io; }
EMSCRIPTEN_KEEPALIVE int st_io_cap(void) { return (int)sizeof io; }

EMSCRIPTEN_KEEPALIVE int st_init(void)
{
    static int done;
    if (!done) {
        done = 1;
        k_plugin_register(kplug_x_dfam()); k_plugin_register(kplug_x_taurus()); k_plugin_register(kplug_x_plaits());
        k_plugin_register(kplug_x_mops()); k_plugin_register(kplug_x_nebel());
    }
    k_init(&app);
    return k_engine_count();
}
/* the song in io (n bytes) into the app: K_SONG_OK (0) or why not */
EMSCRIPTEN_KEEPALIVE int st_load(int n) { return k_song_load(&app, io, (size_t)n); }
/* the app as a song file into io: its bytes (0: it does not fit) */
EMSCRIPTEN_KEEPALIVE int st_save(void) { return (int)k_song_save(&app, io, sizeof io); }

static const char *const PAGE_NAME[] = {"home", "step", "drum", "roll", "song", "sound", "env1", "env2", "envdest", "fx", "mixer", "bus1", "bus2",
                                        "lfo", "arp", "scale", "clock", "tracks", "edit"};

/* the engines this tool knows (Fune's built-in ones and MuckeFM's five), with their uid and whether they are a drum kit */
EMSCRIPTEN_KEEPALIVE const char *st_engines(void)
{
    int i;
    olen = 0; out[0] = 0;
    o("[");
    for (i = 0; i < k_engine_count(); i++) {
        const KEngine *e = k_engine_at(i);
        const uint32_t u = k_engine_uid(i);
        o("%s{\"index\":%d,\"name\":", i ? "," : "", i); ostr(e->name);
        o(",\"uid\":\"%c%c%c%c\",\"drum\":%s,\"muckefm\":%s,\"params\":%d", (char)(u >> 24), (char)(u >> 16), (char)(u >> 8), (char)u,
          e->drum ? "true" : "false", i >= K_ENGINE_COUNT ? "true" : "false", e->nparams);
        if (e->drum) {
            int k;
            o(",\"lanes\":[");
            for (k = 0; k < K_LANES; k++) { o(k ? "," : ""); ostr(e->lanes[k] ? e->lanes[k] : ""); }
            o("]");
        }
        o("}");
    }
    o("]");
    return out;
}

/* (MuckeFM) pattern p of track t has a note or a drum step (E .. H are listed only then) */
static int pat_used(int t, int p)
{
    int l;
    if (app.steps[t][p]) return 1;
    if (k_is_drum(&app, t)) for (l = 0; l < K_LANES; l++) if (k_lanes(&app, t, p)[l]) return 1;
    return 0;
}
static void notes_json(int t, int p)
{
    int i, first = 1;
    o("[");
    for (i = 0; i < K_ROLL_NOTES; i++) {
        const KNote *n = &app.roll[t][i];
        if (!n->len || (n->at >> 4) != p) continue;
        o("%s{\"step\":%d,\"note\":%d,\"len\":%d,\"vel\":%d}", first ? "" : ",", (n->at & 15) + 1, n->note, n->len, n->vel);
        first = 0;
    }
    o("]");
}
static void lanes_json(int t, int p)
{
    const int keep = app.pattern[t];
    const uint16_t *l;
    int k, s;
    k_pattern_set(&app, t, p);   /* (the pattern in hand's lanes are lane_on: swapped in) */
    l = app.lane_on[t];
    o("[");
    for (k = 0; k < K_LANES; k++) {
        char row[17];
        for (s = 0; s < 16; s++) {
            const int on = l[k] >> s & 1, st = on ? k_lane_strength(&app, t, p, k, s) : 1;
            row[s] = !on ? '.' : st == 2 ? 'X' : st == 0 ? 'o' : 'x';
        }
        row[16] = 0;
        o("%s\"%s\"", k ? "," : "", row);
    }
    o("]");
    k_pattern_set(&app, t, keep);
}

/* the song: name, tempo, the tracks (engine, name, length, the patterns' notes or lanes), the scenes and the chain */
EMSCRIPTEN_KEEPALIVE const char *st_describe(int with_patterns)
{
    int t, p, s, i;
    olen = 0; out[0] = 0;
    o("{\"name\":"); ostr(app.song_name);
    o(",\"bpm\":%d,\"swing\":%d,\"tracks\":[", app.bpm, app.swing);
    for (t = 0; t < K_TRACKS; t++) {
        const int e = app.sound[t];
        const uint32_t miss = app.missing[t].uid;
        o("%s{\"track\":%d,\"engine\":", t ? "," : "", t + 1); ostr(e >= 0 && e < k_engine_count() ? k_engine_at(e)->name : "?");
        o(",\"preset\":"); ostr(app.preset_name[t]);
        o(",\"drum\":%s,\"length\":%d,\"pattern\":\"%c\"", k_is_drum(&app, t) ? "true" : "false", app.params[t][K_PAGE_SCL][4] + 1, 'A' + app.pattern[t]);
        if (miss) o(",\"missing\":\"%c%c%c%c\"", (char)(miss >> 24), (char)(miss >> 16), (char)(miss >> 8), (char)miss);
        if (with_patterns) {
            o(",\"patterns\":{");
            for (p = 0; p < K_PATTERNS; p++) {   /* (A .. D always; E .. H when one has something) */
                if (p >= 4 && !pat_used(t, p)) continue;
                o("%s\"%c\":", p ? "," : "", 'A' + p);
                if (k_is_drum(&app, t)) lanes_json(t, p); else notes_json(t, p);
            }
            o("}");
        }
        o("}");
    }
    o("],\"scenes\":[");
    {
        int first = 1;
        for (s = 0; s < K_SCENES; s++) {
            if (app.scene[s][0] == K_SCENE_FREE) continue;
            o("%s{\"scene\":%d,\"tracks\":\"", first ? "" : ",", s + 1);
            for (t = 0; t < K_TRACKS; t++) o("%c", app.scene[s][t] == K_SCENE_REST ? '-' : 'A' + app.scene[s][t]);
            o("\"}");
            first = 0;
        }
    }
    o("],\"chain\":[");
    for (i = 0; i < k_chain_len(&app); i++) o("%s{\"scene\":%d,\"bars\":%d}", i ? "," : "", app.chain[i].scene + 1, app.chain[i].bars);
    o("],\"chain_loop\":%s}", app.chain_loop ? "true" : "false");
    return out;
}

static int page_of(const char *name)
{
    int i;
    for (i = 0; i < (int)(sizeof PAGE_NAME / sizeof PAGE_NAME[0]); i++) if (!strcmp(PAGE_NAME[i], name)) return i;
    return -1;
}
/* how many places page pg of the track in hand has (0.9.5: a drum's EDIT is its lane's mixer, LVL LOW MID HIGH, FX PAN BUS1 BUS2: k_page_count knows) */
static int places(int pg)
{
    return pg == K_PAGE_MIXER || pg == K_PAGE_BUS1 || pg == K_PAGE_BUS2 ? 4 : k_page_count(&app, (KPage)pg);
}
static int skip(int pg, int i) { return k_lane_row(&app) >= 0 && (pg == K_PAGE_SOUND || pg == K_PAGE_EDIT) && (k_param_ref(&app, (KPage)pg, i).view & K_V_DEAD) != 0; }
/* a value's card name; the ones a page shows without a card name get one here (the mixer's strip, an insert's effect and mix) */
static const char *label_of(int pg, int i, const KParamProps *pr)
{
    static const char *const MIX[4] = {"LEVEL", "PAN", "SEND1", "SEND2"};
    static const char *const FXN[2][2] = {{"FX1", "MIX1"}, {"FX2", "MIX2"}};
    static const char *const BUS[2][4] = {{"SIZE", "DCY", "TONE", "RTN"}, {"TIME", "FB", "TONE", "RTN"}};
    if (pg == K_PAGE_EDIT && k_lane_row(&app) >= 0) { const char *l = ui_item_name(&app, K_PAGE_EDIT, i); return l[0] ? l : 0; }
    if (pr->d.label && pr->d.label[0]) return pr->d.label;
    if ((pg == K_PAGE_BUS1 || pg == K_PAGE_BUS2) && i >= 0 && i < 4) return BUS[pg == K_PAGE_BUS2][i];   /* (the reverb, the delay) */
    if (pg == K_PAGE_MIXER && i >= 0 && i < 4) return MIX[i];
    if (pg == K_PAGE_ENV1 && i >= 0 && i < 4) { static const char *const ENV[4] = {"ATK", "DCY", "SUS", "REL"}; return ENV[i]; }   /* (MuckeFM: ENV 1's A D S R) */
    if (pg == K_PAGE_FX && i < 8 && (i % 4 == 0 || i % 4 == 3)) return FXN[i / 4][i % 4 == 3];
    return 0;
}
static const char *fx_name(int type) { const KPlugin *p = k_effect_at(type); return p && p->desc ? p->desc->name : "NONE"; }

/* a page's values on track t (a drum track's SOUND: lane `lane`'s): each its card name, full name, value, range and names */
EMSCRIPTEN_KEEPALIVE const char *st_params(int t, const char *page, int lane)
{
    const int pg = page_of(page);
    int i, n, first = 1;
    olen = 0; out[0] = 0;
    if (!track_ok(t) || pg < 0) { o("{\"error\":\"no such track or page\"}"); return out; }
    app.track = t;
    if (lane >= 0 && lane < K_LANES) app.cur_lane[t] = lane;
    n = places(pg);   /* (the mixer's strip: level, pan, the two sends) */
    o("[");
    for (i = 0; i < n; i++) {
        const KParamRef r = k_param_ref(&app, (KPage)pg, i);
        KParamProps pr;
        const KVal *v;
        int k;
        const char *lab;
        if (skip(pg, i) || !k_param_props(&app, r, &pr) || ((pr.flags & K_PF_NOSET) && pr.d.fmt != KF_FXTYPE) || !(lab = label_of(pg, i, &pr))) continue;
        v = k_param_at(&app, r);
        o("%s{\"i\":%d,\"label\":", first ? "" : ",", i); ostr(lab);
        if (k_tip_full(pr.d.label)) { o(",\"full\":"); ostr(k_tip_full(pr.d.label)); }
        o(",\"value\":%d,\"min\":%d,\"max\":%d,\"default\":%d", v ? *v : 0, pr.lo, pr.hi, pr.reset);
        if (pr.d.fmt == KF_FXDIV) {   /* (a note division: what the value stands for) */
            static const char *const DIV[16] = {"1/32", "1/16T", "1/32D", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4", "1/2T", "1/4D", "1/2", "1/1T", "1/2D", "1/1"};
            o(",\"is\":"); ostr(DIV[k_fx_div_index(v ? *v : 0)]);
        }
        if (pr.d.fmt == KF_ENUM && pr.d.names) {
            o(",\"names\":[");
            for (k = 0; k <= pr.hi && pr.d.names[k]; k++) { o(k ? "," : ""); ostr(pr.d.names[k]); }
            o("]");
        } else if (pr.d.fmt == KF_FXTYPE) {
            o(",\"names\":[");
            for (k = 0; k <= pr.hi && k <= k_effect_count(); k++) { o(k ? "," : ""); ostr(fx_name(k)); }
            o("]");
        } else if (pr.d.fmt == KF_ONOFF) o(",\"onoff\":true");
        if (pr.d.unit) { o(",\"unit\":"); ostr(pr.d.unit); }
        o("}");
        first = 0;
    }
    o("]");
    return out;
}
/* set value `label` (a card name, as st_params lists it) on a page of track t to v (kept within its range): 1 done, 0 no such value */
EMSCRIPTEN_KEEPALIVE int st_set(int t, const char *page, int lane, const char *label, int v)
{
    const int pg = page_of(page);
    int i, n;
    if (!track_ok(t) || pg < 0) return 0;
    app.track = t;
    if (lane >= 0 && lane < K_LANES) app.cur_lane[t] = lane;
    n = places(pg);
    for (i = 0; i < n; i++) {
        const KParamRef r = k_param_ref(&app, (KPage)pg, i);
        KParamProps pr;
        const char *lab;
        if (skip(pg, i) || !k_param_props(&app, r, &pr) || !(lab = label_of(pg, i, &pr)) || strcmp(lab, label)) continue;
        if (pr.d.fmt == KF_FXTYPE) {   /* an insert's effect: chosen outright, its values at their defaults */
            KVal *at = k_param_at(&app, r);
            if (!at || v < 0 || v > k_effect_count()) return 0;
            *at = (KVal)v;
            return 1;
        }
        return k_ref_set(&app, r, v);
    }
    return 0;
}

EMSCRIPTEN_KEEPALIVE int st_set_engine(int t, int e)
{
    if (!track_ok(t) || e < 0 || e >= k_engine_count()) return -1;
    k_track_engine(&app, t, e);
    return app.sound[t];
}
EMSCRIPTEN_KEEPALIVE void st_set_tempo(int bpm, int swing)
{
    if (bpm >= 40 && bpm <= 300) app.bpm = bpm;
    if (swing >= 0 && swing <= 100) app.swing = swing;
}
static void name_set(char *dst, const char *s)   /* A-Z 0-9 space - . (the FM-1's letters), K_NAME_LEN at most */
{
    int i, n = 0;
    for (i = 0; s[i] && n < K_NAME_LEN; i++) {
        char c = s[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '.') dst[n++] = c;
    }
    dst[n] = 0;
}
EMSCRIPTEN_KEEPALIVE void st_set_name(int t, const char *s)   /* t -1: the song's name; else track t's preset name */
{
    if (t < 0) name_set(app.song_name, s);
    else if (track_ok(t)) name_set(app.preset_name[t], s);
}
EMSCRIPTEN_KEEPALIVE void st_clear(int t, int p)   /* pattern p of track t emptied (notes or lanes) */
{
    int i;
    if (!track_ok(t) || p < 0 || p > K_PAT_M) return;
    for (i = 0; i < K_ROLL_NOTES; i++) if (app.roll[t][i].len && (app.roll[t][i].at >> 4) == p) memset(&app.roll[t][i], 0, sizeof app.roll[t][i]);
    {
        const int keep = app.pattern[t];
        k_pattern_set(&app, t, p);
        memset(app.lane_on[t], 0, sizeof app.lane_on[t]);
        memset(k_lanes_mut(&app, t, p), 0, sizeof(uint16_t) * K_LANES);
        k_pattern_set(&app, t, keep);
    }
    k_roll_fill(&app, t, p, 0, 60);
}
EMSCRIPTEN_KEEPALIVE int st_note(int t, int p, int step, int note, int len, int vel)   /* step 1..16; -1: no room */
{
    if (!track_ok(t) || p < 0 || p > K_PAT_M || step < 1 || step > 16 || note < 0 || note > 127) return -1;
    if (len < 1) len = 1;
    if (len > 16) len = 16;   /* (over the pattern's end: on from its start) */
    return k_roll_add(&app, t, p, step - 1, note, len, vel < 1 ? 100 : vel > 127 ? 127 : vel);
}
/* a drum lane of pattern p as 16 characters: '.' none, 'x' a hit, 'X' a strong one, 'o' a weak one */
EMSCRIPTEN_KEEPALIVE int st_lane(int t, int p, int lane, const char *row)
{
    int s, keep;
    if (!track_ok(t) || p < 0 || p > K_PAT_M || lane < 0 || lane >= K_LANES || strlen(row) < 16) return 0;
    keep = app.pattern[t];
    k_pattern_set(&app, t, p);
    for (s = 0; s < 16; s++) {
        const char c = row[s];
        k_lane_step_set(&app, t, lane, s, c != '.' && c != '-' && c != ' ');
        if (c == 'X') k_lane_strength_set(&app, t, p, lane, s, 2);
        else if (c == 'o') k_lane_strength_set(&app, t, p, lane, s, 0);
        else if (c == 'x') k_lane_strength_set(&app, t, p, lane, s, 1);
    }
    k_pattern_set(&app, t, keep);
    return 1;
}
/* scene s (1..16) as four characters, A-H a pattern, '-' a rest; "" frees it */
EMSCRIPTEN_KEEPALIVE int st_scene(int s, const char *cells)
{
    int t;
    if (s < 1 || s > K_SCENES) return 0;
    if (!cells[0]) { for (t = 0; t < K_TRACKS; t++) app.scene[s - 1][t] = K_SCENE_FREE; return 1; }
    if (strlen(cells) < K_TRACKS) return 0;
    for (t = 0; t < K_TRACKS; t++) {
        const char c = cells[t];
        app.scene[s - 1][t] = c >= 'A' && c < 'A' + K_PATTERNS ? (uint8_t)(c - 'A') : c >= 'a' && c < 'a' + K_PATTERNS ? (uint8_t)(c - 'a') : K_SCENE_REST;
    }
    return 1;
}
/* the chain: n entries of scene (1..16) and bars (1..16) from io (2 bytes each), looping or not */
EMSCRIPTEN_KEEPALIVE int st_chain(int n, int loop)
{
    int i;
    if (n < 0 || n > K_CHAIN) return 0;
    for (i = 0; i < K_CHAIN; i++) { app.chain[i].scene = 0; app.chain[i].bars = 0; }
    for (i = 0; i < n; i++) {
        const int s = io[2 * i], b = io[2 * i + 1];
        if (s < 1 || s > K_SCENES || b < 1 || b > K_CHAIN_BARS) return 0;
        app.chain[i].scene = (uint8_t)(s - 1); app.chain[i].bars = (uint8_t)b;
    }
    app.chain_loop = loop ? 1 : 0;
    return 1;
}
EMSCRIPTEN_KEEPALIVE void st_pattern(int t, int p) { if (track_ok(t) && p >= 0 && p <= K_PAT_M) k_pattern_set(&app, t, p); }   /* the pattern a track starts with */

/* (MuckeFM) the factory presets of track t's engine, as JSON: ["Acid Squelch", ...]; one onto the track (its name too): 0 done */
EMSCRIPTEN_KEEPALIVE const char *st_presets(int t)
{
    int n, i;
    olen = 0; out[0] = 0;
    if (!track_ok(t)) { o("[]"); return out; }
    n = k_factory_count(k_engine_uid(app.sound[t]));
    o("[");
    for (i = 0; i < n; i++) { if (i) o(","); ostr(k_factory_name(k_engine_uid(app.sound[t]), i)); }
    o("]");
    return out;
}
EMSCRIPTEN_KEEPALIVE int st_preset(int t, int n) { return track_ok(t) ? k_factory_apply(&app, t, n) : -1; }
/* (MuckeFM) MIDI CC: what each CC does on track t, its own map and the standard ones, as JSON: [{"cc":74,"page":"sound","label":"CUT",
 * "own":false}, ...]; a CC onto a value by its page and card name (an empty label takes the CC's own away): 0 done, -1 no such value,
 * -2 eight already */
static const uint8_t CC_LIST[] = {1, 5, 7, 10, 16, 17, 18, 19, 71, 72, 73, 74, 75, 76, 77, 91, 93};
static void cc_one(int t, int cc, int *first)
{
    int pg, ix, own = k_cc_target(&app, t, cc, &pg, &ix);
    KParamProps pr;
    const char *lab;
    if (!own) return;
    app.track = t;
    if (!k_param_props(&app, k_param_ref(&app, (KPage)pg, ix), &pr) || !(lab = label_of(pg, ix, &pr))) return;
    o("%s{\"cc\":%d,\"page\":", *first ? "" : ",", cc); ostr(pg >= 0 && pg < (int)(sizeof PAGE_NAME / sizeof PAGE_NAME[0]) ? PAGE_NAME[pg] : "?");
    o(",\"label\":"); ostr(lab); o(",\"own\":%s}", own == 1 ? "true" : "false");
    *first = 0;
}
EMSCRIPTEN_KEEPALIVE const char *st_cc(int t)
{
    int k, first = 1;
    unsigned j;
    olen = 0; out[0] = 0;
    if (!track_ok(t)) { o("[]"); return out; }
    o("[");
    for (k = 0; k < K_CC_MAP; k++) if (app.cc_map[t][k].cc) cc_one(t, app.cc_map[t][k].cc, &first);
    for (j = 0; j < sizeof CC_LIST; j++) {
        int mine = 0;
        for (k = 0; k < K_CC_MAP; k++) mine |= app.cc_map[t][k].cc == CC_LIST[j];
        if (!mine) cc_one(t, CC_LIST[j], &first);
    }
    o("]");
    return out;
}
EMSCRIPTEN_KEEPALIVE int st_cc_set(int t, int cc, const char *page, const char *label)
{
    static const char *const ANY[2] = {"sound", "edit"};
    int g, i, n;
    if (!track_ok(t) || cc < 1 || cc > 127) return -1;
    if (!label || !*label) return k_cc_map_set(&app, t, cc, -1, 0);
    app.track = t;
    for (g = 0; g < 2; g++) {   /* (the page given, or the engine's: SOUND, then EDIT; a value is taken where it is turned) */
        const int pg = page && *page ? (g ? -1 : page_of(page)) : page_of(ANY[g]);
        if (pg < 0) continue;
        n = pg == K_PAGE_MIXER ? 4 : k_page_count(&app, (KPage)pg);
        for (i = 0; i < n; i++) {
            const KParamRef r = k_param_ref(&app, (KPage)pg, i);
            KParamProps pr;
            const char *lab;
            if ((r.view & K_V_NOTURN) || !k_param_props(&app, r, &pr) || !(lab = label_of(pg, i, &pr)) || strcmp(lab, label)) continue;
            if (k_lane_row(&app) >= 0 && (pg == K_PAGE_SOUND || pg == K_PAGE_EDIT)) {   /* (0.9.5: a drum's is named by its place in the engine, then its FX BUS1 BUS2; k_cc_target finds its page) */
                const KEngine *e = k_engine_at(app.sound[t]);
                const int k = r.id >= K_P_LANE_OUT && r.id <= K_P_LANE_OUT_END ? e->page2 + ((e->nparams - e->page2 + 3) & ~3) + r.id - K_P_LANE_OUT : r.id >= K_P_ENG && r.id < K_P_ENG + K_ENGINE_PARAMS ? r.idx : -1;
                if (k < 0) return -1;   /* (the lane's EQ: no CC) */
                return k_cc_map_set(&app, t, cc, k < e->page2 ? K_PAGE_SOUND : K_PAGE_EDIT, k < e->page2 ? k : k - e->page2) == 0 ? 0 : -2;
            }
            return k_cc_map_set(&app, t, cc, pg, i) == 0 ? 0 : -2;
        }
    }
    if (page && !strcmp(page, "sound")) return st_cc_set(t, cc, "edit", label);   /* (shown on SOUND, turned on EDIT) */
    return -1;
}
