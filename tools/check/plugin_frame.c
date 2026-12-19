/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Our instruments on the FM-1's display frame (tools/check-plugins.sh runs it on each plugin's desktop build):
 *   plugin-frame plugin.so ...
 * For each plugin: SOUND (a drum's DRUM) and EDIT, where the page has values, have a table for the square screen (K_SCR_SQUARE),
 * the first one the host takes. Its knobs are the page's values, each once, in edit[]'s order, so the knob band's rows of four
 * are whole rows; each row is named by a label before its first knob (1 .. 9 letters, ASCII, none twice on the page). The table
 * has a picture (K_W_PICTURE, KPluginExt.draw): drawn into the frame's picture (224 x 100 and 224 x 80), for each row and, on a
 * drum, each lane, it draws something, inside its frame, in fewer calls than the host's budget, and a page of more than one row
 * shows each row its own picture (a drum: the lanes differ). Exit status 0 only when every plugin passes. */
#include "kreisel_sdk.h"
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#define BUDGET 300   /* (the host allows 400 a frame) */

static int fails;
static void fail(const char *who, const char *what, int a, int b)
{
    printf("  FAIL %s: %s (%d %d)\n", who, what, a, b);
    fails++;
}

/* a recorder for the picture's calls */
typedef struct { int calls, out, drawn; uint32_t hash; } Rec;
static Rec rec;
static void mix(int v) { rec.hash = (rec.hash ^ (uint32_t)v) * 16777619u; }
static void r_fill(const KDraw *g, int x, int y, int w, int h, int col)
{
    rec.calls++;
    if (w <= 0 || h <= 0) return;
    if (x < 0 || y < 0 || x + w > g->w || y + h > g->h) rec.out++;
    rec.drawn++; mix(x); mix(y); mix(w); mix(h); mix(col);
}
static void r_line(const KDraw *g, int x0, int y0, int x1, int y1, int col)
{
    rec.calls++;
    if (x0 < 0 || y0 < 0 || x1 < 0 || y1 < 0 || x0 >= g->w || x1 >= g->w || y0 >= g->h || y1 >= g->h) rec.out++;
    rec.drawn++; mix(x0); mix(y0); mix(x1); mix(y1); mix(col);
}
static int r_text(const KDraw *g, int x, int y, const char *s, int col)
{
    const int w = (int)strlen(s) * 6;
    rec.calls++;
    if (x < 0 || y < 0 || x + w > g->w || y + g->text_h > g->h) rec.out++;
    rec.drawn++; mix(x); mix(y); mix(col);
    return x + w;
}
static int r_text_w(const KDraw *g, const char *s) { (void)g; return (int)strlen(s) * 6; }
static int r_scope(const KDraw *g, int8_t *dst, int n) { int i; (void)g; for (i = 0; i < n; i++) dst[i] = (int8_t)((i * 37) & 63); return n; }

static uint32_t draw_once(const KPlugin *p, int id, int w, int h, int row, int lane, const int16_t *v)
{
    KDraw g;
    memset(&g, 0, sizeof g);
    g.size = sizeof g; g.version = K_DRAW_VERSION; g.w = (int16_t)w; g.h = (int16_t)h; g.screen = K_SCR_SQUARE; g.lit = 1; g.text_h = 10;
    g.fill = r_fill; g.line = r_line; g.text = r_text; g.text_w = r_text_w; g.scope = r_scope;
    g.row = (int8_t)row; g.lane = (int8_t)lane;
    memset(&rec, 0, sizeof rec); rec.hash = 2166136261u;
    p->ext->draw(&g, id, v, p->desc->nparams);
    return rec.hash;
}

/* one page: lp the layout page, base .. base + n - 1 its values in edit[] */
static void page(const KPlugin *p, int lp, int base, int n, const char *who)
{
    const KPluginExt *x = p->ext;
    const KLayout *L = 0;
    const int rows = (n + 3) / 4, drum = p->desc->drum;
    char names[8][16];
    int16_t v[K_ENGINE_PARAMS];
    uint32_t first = 0;
    int i, k, next = base, pic = -1, distinct = 0;
    for (i = 0; x && i < x->nlayouts; i++)
        if ((x->layouts[i].screens & K_SCR_SQUARE) && x->layouts[i].page == lp) { L = &x->layouts[i]; break; }
    if (!L) { fail(who, "no table for the square screen", lp, 0); return; }
    memset(names, 0, sizeof names);
    {   const char *last = "";
        for (k = 0; k < L->n; k++) {
            const KWidget *w = &L->w[k];
            if (w->kind == K_W_LABEL) { last = w->text ? w->text : ""; continue; }
            if (w->kind == K_W_PICTURE) { pic = w->param; continue; }
            if (w->kind != K_W_KNOB) continue;
            if (w->param != next) { fail(who, "knobs not the page's values in edit[]'s order", w->param, next); return; }
            if ((next - base) % 4 == 0) snprintf(names[(next - base) / 4], sizeof names[0], "%s", last);
            next++;
        }
    }
    if (next != base + n) fail(who, "knobs do not cover the page", next - base, n);
    for (i = 0; i < rows && i < 8; i++) {
        const size_t len = strlen(names[i]);
        if (len < 1 || len > 9) fail(who, "a row without a name (1 .. 9 letters)", i, (int)len);
        if (!len) continue;
        for (k = 0; k < (int)len; k++) if (names[i][k] < 32 || names[i][k] > 126) { fail(who, "a row's name not ASCII", i, k); break; }
        for (k = 0; k < i; k++) if (!strcmp(names[i], names[k])) fail(who, "two rows named alike", i, k);
        printf("    row %d: %s\n", i, names[i]);
    }
    if (pic < 0 || !x->draw) { fail(who, "no picture (K_W_PICTURE with a draw)", pic, 0); return; }
    for (i = 0; i < p->desc->nparams; i++) v[i] = p->desc->edit[i].def;
    for (i = 0; i < rows; i++) {
        int lane, hh[2] = {100, 80};
        for (lane = drum ? 0 : -1; lane < (drum ? 8 : 0); lane++)
            for (k = 0; k < 2; k++) {
                const uint32_t h = draw_once(p, pic, 224, hh[k], i, lane, v);
                if (!rec.drawn) fail(who, "the picture draws nothing (row, lane)", i, lane);
                if (rec.out) fail(who, "the picture leaves its frame (row, lane)", i, lane);
                if (rec.calls > BUDGET) fail(who, "the picture takes too many calls (row, calls)", i, rec.calls);
                if (k) continue;
                if (i == 0 && lane <= 0) first = h;
                else if (h != first) distinct = 1;
            }
    }
    if ((rows > 1 || drum) && !distinct) fail(who, "the picture is the same for every row (and lane)", rows, drum);
    {   /* each value at its ends (the others at their defaults): still inside its frame, within the budget, on every row and lane */
        int q, end, bad = 0;
        for (q = 0; q < p->desc->nparams && !bad; q++)
            for (end = 0; end < 2 && !bad; end++) {
                v[q] = end ? p->desc->edit[q].max : p->desc->edit[q].min;
                for (i = 0; i < rows && !bad; i++) {
                    int lane;
                    for (lane = drum ? 0 : -1; lane < (drum ? 8 : 0) && !bad; lane++) {
                        draw_once(p, pic, 224, 80, i, lane, v);
                        if (rec.out || rec.calls > BUDGET) { fail(who, "a value at its end: the picture leaves its frame or its budget (value, row)", q, i); bad = 1; }
                    }
                }
                v[q] = p->desc->edit[q].def;
            }
    }
    printf("    picture %d: ok\n", pic);
}

int main(int argc, char **argv)
{
    int a;
    for (a = 1; a < argc; a++) {
        void *h = dlopen(argv[a], RTLD_NOW | RTLD_LOCAL);
        const KPlugin *(*entry)(void);
        const KPlugin *p;
        if (!h) { fail(argv[a], "dlopen", 0, 0); continue; }
        *(void **)&entry = dlsym(h, "kreisel_plugin");
        p = entry ? entry() : 0;
        if (!p || !p->desc) { fail(argv[a], "no plugin", 0, 0); continue; }
        if (p->kind == K_PLUG_EFFECT) continue;
        printf("%s (%s)\n", p->desc->name, argv[a]);
        if (p->desc->drum) page(p, K_LPAGE_DRUM, 0, p->desc->page2, "DRUM");
        else page(p, K_LPAGE_SOUND, 0, p->desc->page2, "SOUND");
        if (p->desc->page2 < p->desc->nparams) page(p, K_LPAGE_EDIT, p->desc->page2, p->desc->nparams - p->desc->page2, "EDIT");
    }
    printf(fails ? "plugin-frame: %d FAILED\n" : "plugin-frame: OK\n", fails);
    return fails != 0;
}
