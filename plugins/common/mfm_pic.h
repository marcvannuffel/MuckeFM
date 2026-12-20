/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* The pictures of MuckeFM's instruments on the FM-1's display frame (KDraw, the host's lent pen): a curve in the picture's frame,
 * a filter's curve, an envelope, a few cycles of a wave, a level's bars, a drum's hit. Integers only, no 64-bit, a few dozen calls
 * a picture (the host allows 400 a frame), nothing kept between frames (no RAM). The frame's inner box as the host draws its
 * own engines' pictures (draw_frame.c frame_inner): 8 px in at the sides, 6 at the top, 4 at the bottom; x counts 0 .. 1000
 * across it, y 0 .. 100 up it. The curve in the picture's accent (the host lends the track's colour), the rest faint. */
#ifndef MFM_PIC_H
#define MFM_PIC_H
#include "kreisel_sdk.h"
#include <stddef.h>
/* whether the host's KDraw has a field (its size, not this header's: an older host's is smaller, a newer one's larger) */
#define MFM_KD_HAS(g, f) ((g)->size >= offsetof(KDraw, f) + sizeof((g)->f))

#define MFM_NB 64   /* (0.8.10) the points a smooth run gathers before it is drawn */
typedef struct { const KDraw *g; int x, y, w, h, px, py, on; int16_t b[2 * MFM_NB]; int nb, bcol, bthick; } MfmPen;

/* the row the knobs hold (0 when the host does not say: KDraw version < 3) and the drum's lane in hand (0 when none) */
static inline int mfm_row(const KDraw *g) { return MFM_KD_HAS(g, row) && g->row > 0 ? g->row : 0; }
static inline int mfm_lane(const KDraw *g) { return MFM_KD_HAS(g, lane) && g->lane > 0 ? g->lane & 7 : 0; }
/* a stored value 0 .. max as 0 .. 100 */
static inline int mfm_pct(int v, int max) { return v <= 0 ? 0 : v >= max ? 100 : v * 100 / max; }

static inline int mfm_pen(MfmPen *p, const KDraw *g)
{
    p->g = g; p->x = 8; p->y = 6; p->w = g->w - 16; p->h = g->h - 10; p->on = 0; p->nb = 0; p->bcol = p->bthick = 0;
    return p->w >= 24 && p->h >= 16;
}
static inline int mfm_px(const MfmPen *p, int x) { x = x < 0 ? 0 : x > 1000 ? 1000 : x; return p->x + x * (p->w - 1) / 1000; }
static inline int mfm_py(const MfmPen *p, int y) { y = y < 0 ? 0 : y > 100 ? 100 : y; return p->y + p->h - 1 - y * (p->h - 1) / 100; }
/* three faint lines across (the host's own pictures have them) */
static inline void mfm_grid(const MfmPen *p)
{
    int k;
    for (k = 1; k < 4; k++) p->g->line(p->g, p->x, p->y + p->h * k / 4, p->x + p->w - 1, p->y + p->h * k / 4, K_COL_FAINT);
}
/* the middle line (a wave's zero) */
static inline void mfm_mid(const MfmPen *p, int y) { p->g->line(p->g, p->x, mfm_py(p, y), p->x + p->w - 1, mfm_py(p, y), K_COL_FAINT); }
/* the curve: a point (thick: about 2 px) or a break (mfm_lift). (0.8.10) On a host that offers KDraw.curve the points are gathered
 * in 1/16 px and drawn as one smooth curve (at a break, a change of colour or thickness, or a full buffer); else as lines (thick:
 * drawn twice, a pixel apart). A picture ends its strokes with mfm_lift */
static inline int mfm_can_curve(const KDraw *g) { return MFM_KD_HAS(g, curve) && g->version >= 5 && g->curve; }
static inline void mfm_flush(MfmPen *p)
{
    if (p->nb >= 2) p->g->curve(p->g, p->b, p->nb, p->bthick, p->bcol);
    p->nb = 0;
}
static inline void mfm_to(MfmPen *p, int x, int y, int col, int thick)
{
    const int X = mfm_px(p, x), Y = mfm_py(p, y);
    if (mfm_can_curve(p->g)) {
        const int xc = x < 0 ? 0 : x > 1000 ? 1000 : x, yc = y < 0 ? 0 : y > 100 ? 100 : y;
        const int16_t X16 = (int16_t)(p->x * 16 + 8 + xc * (p->w - 1) * 16 / 1000), Y16 = (int16_t)((p->y + p->h - 1) * 16 + 8 - yc * (p->h - 1) * 16 / 100);
        if (!p->on) mfm_flush(p);
        else if (p->nb && (col != p->bcol || thick != p->bthick || p->nb >= MFM_NB)) {   /* (a new run from the last point) */
            const int16_t lx = p->b[2 * p->nb - 2], ly = p->b[2 * p->nb - 1];
            mfm_flush(p);
            p->b[0] = lx; p->b[1] = ly; p->nb = 1;
        }
        p->b[2 * p->nb] = X16; p->b[2 * p->nb + 1] = Y16; p->nb++;
        p->bcol = col; p->bthick = thick;
    } else if (p->on) {
        p->g->line(p->g, p->px, p->py, X, Y, col);
        if (thick) p->g->line(p->g, p->px, p->py - 1, X, Y - 1, col);
    }
    p->px = X; p->py = Y; p->on = 1;
}
static inline void mfm_lift(MfmPen *p) { if (mfm_can_curve(p->g)) mfm_flush(p); p->on = 0; }
static inline void mfm_dot(const MfmPen *p, int x, int y, int col) { p->g->fill(p->g, mfm_px(p, x) - 1, mfm_py(p, y) - 1, 3, 3, col); }
/* a small word at the top left of the picture (what it shows: "LFO", "HP", "KEY FULL") */
static inline void mfm_word(const MfmPen *p, const char *s) { p->g->text(p->g, p->x, p->y, s, K_COL_MID); }
/* a word at the picture's top right */
static inline void mfm_word_r(const MfmPen *p, const char *s) { p->g->text(p->g, p->x + p->w - p->g->text_w(p->g, s), p->y, s, K_COL_MID); }
/* a word and a number at the picture's top, left (right 0) or right (right 1): "GLIDE 40%", "DET3 -6"; sign: a + before one > 0 */
static inline void mfm_tag(const MfmPen *p, int right, const char *word, int val, const char *unit, int sign)
{
    char s[24], d[8];
    int n = 0, k = 0, a = val < 0 ? -val : val;
    while (word && word[n] && n < 12) { s[n] = word[n]; n++; }
    if (n) s[n++] = ' ';
    if (val < 0) s[n++] = '-'; else if (sign && val > 0) s[n++] = '+';
    do { d[k++] = (char)('0' + a % 10); a /= 10; } while (a && k < 6);
    while (k) s[n++] = d[--k];
    while (unit && *unit && n < 23) s[n++] = *unit++;
    s[n] = 0;
    p->g->text(p->g, right ? p->x + p->w - p->g->text_w(p->g, s) : p->x, p->y, s, K_COL_MID);
}

/* a low-pass (hp: a high-pass) at cut 0 .. 100 with its resonance res 0 .. 100: flat, a bump at the cutoff, then the fall (the host's
 * curve for its own engines); lo > 0: a low cut too, at lo 0 .. 100 */
static inline void mfm_filter(MfmPen *p, int cut, int res, int hp, int lo)
{
    const int fc = 60 + cut * 8, lc = lo > 0 ? lo * 6 : -1;
    int q;
    mfm_grid(p);
    for (q = 0; q <= 40; q++) {
        const int x = q * 25, d = hp ? fc - x : x - fc, ad = d < 0 ? -d : d;
        int y = 55 + (res > 0 && ad < 120 ? res * 4 / 10 * (14400 - ad * ad) / 14400 : 0);
        if (d > 0) y -= d * d / 400 + d / 6;
        if (lc >= 0 && x < lc) y -= (lc - x) * (lc - x) / 300;
        mfm_to(p, x, y, K_COL_ACCENT, 1);
    }
    mfm_lift(p);
    mfm_dot(p, fc < 0 ? 0 : fc > 1000 ? 1000 : fc, 55 + res * 4 / 10, K_COL_ACCENT);
}
/* over mfm_filter's low-pass: where the contour opens it, a dotted curve at cut + amt (amt 0 .. 100 of the picture, 0: none), and
 * the key tracking as a word at the top (key 0: none) */
static inline void mfm_filter_mod(MfmPen *p, int cut, int res, int amt, const char *key)
{
    const int fc = 60 + (cut + amt > 100 ? 100 : cut + amt) * 8;
    int q;
    if (amt > 0)
        for (q = 1; q < 40; q++) {   /* (a dot every 25: inside the host's call budget) */
            const int x = q * 25, d = x - fc, ad = d < 0 ? -d : d;
            int y = 55 + (res > 0 && ad < 120 ? res * 4 / 10 * (14400 - ad * ad) / 14400 : 0);
            if (d > 0) y -= d * d / 400 + d / 6;
            if (y >= 0) mfm_dot(p, x, y, K_COL_MID);
        }
    if (key) mfm_word(p, key);
}
/* an envelope: attack, decay to a sustain, held, then the release (each 0 .. 100; rel < 0: none, sus < 0: an AD shape) */
static inline void mfm_env(MfmPen *p, int atk, int dcy, int sus, int rel)
{
    const int A = 4 + atk, D = 4 + dcy, H = sus >= 0 ? 40 : 0, R = rel >= 0 ? 4 + rel : 0, T = A + D + H + R, S = sus > 0 ? sus : 0;
    const int X[5] = {0, A, A + D, A + D + H, T}, Y[5] = {0, 100, S, S, 0};
    int k;
    mfm_grid(p);
    for (k = 0; k < 5; k++) {
        if ((k == 3 && !H) || (k == 4 && !R)) continue;
        mfm_to(p, X[k] * 1000 / T, Y[k], K_COL_ACCENT, 1);
    }
    mfm_lift(p);
    for (k = 1; k < 4; k++) if (k != 3 || H) mfm_dot(p, X[k] * 1000 / T, Y[k], K_COL_ACCENT);
}
/* the waves */
enum { MFM_TRI, MFM_SAW, MFM_RSAW, MFM_SQR, MFM_PLS, MFM_SINE };
/* one wave's value at a phase 0 .. 255, -100 .. 100 (MFM_PLS: its width pw 1 .. 255) */
static inline int mfm_wave_at(int kind, int ph, int pw)
{
    ph &= 255;
    switch (kind) {
    case MFM_TRI: return ph < 128 ? -100 + ph * 200 / 128 : 100 - (ph - 128) * 200 / 128;
    case MFM_SAW: return 100 - ph * 200 / 255;
    case MFM_RSAW: return -100 + ph * 200 / 255;
    case MFM_SQR: return ph < 128 ? 100 : -100;
    case MFM_PLS: return ph < pw ? 100 : -100;
    default: {   /* (a sine from a parabola a half: close enough to look at) */
        const int h = ph & 127, s = h * (128 - h) * 100 / 4096;
        return ph < 128 ? s : -s; }
    }
}
/* cycles of a wave from x0 to x1 (0 .. 1000), around y mid, amp 0 .. 50 of the height; edges drawn upright */
static inline void mfm_wave(MfmPen *p, int kind, int cycles, int x0, int x1, int mid, int amp, int pw, int col)
{
    const int per = kind == MFM_SINE ? 12 : kind == MFM_TRI ? 4 : 8, n = cycles * per;
    int k;
    if (n <= 0) return;
    for (k = 0; k <= n; k++) {
        const int ph = k % per * 256 / per, x = x0 + (x1 - x0) * k / n;
        int v = mfm_wave_at(kind, k == n ? 255 : ph, pw);
        if (k && (kind == MFM_SAW || kind == MFM_RSAW) && ph == 0) mfm_to(p, x, mid + mfm_wave_at(kind, 255, pw) * amp / 100, col, 1);   /* (the saw's drop) */
        if (kind == MFM_SQR || kind == MFM_PLS) {   /* (the edges: the level before, at the same x) */
            const int prev = mfm_wave_at(kind, (ph + 255) & 255, pw);
            if (k && prev != v) mfm_to(p, x, mid + prev * amp / 100, col, 1);
        }
        mfm_to(p, x, mid + v * amp / 100, col, 1);
    }
    mfm_lift(p);
}
/* bars, n of them across, each 0 .. 100 high, a name under each; a slot without a name stays empty (the knob under it is no level) */
static inline void mfm_bars(MfmPen *p, int n, const int *v, const char *const *name)
{
    const KDraw *g = p->g;
    const int th = g->text_h > 0 ? g->text_h : 8, base = p->y + p->h - th - 2, top = p->y + 2;
    int k;
    if (n < 1 || base - top < 8) return;
    g->line(g, p->x, base, p->x + p->w - 1, base, K_COL_FAINT);
    for (k = 0; k < n; k++) {
        const int cx = p->x + p->w * (2 * k + 1) / (2 * n), bw = p->w / (3 * n) < 6 ? 6 : p->w / (3 * n);
        const int vv = v[k] < 0 ? 0 : v[k] > 100 ? 100 : v[k], bh = (base - top) * vv / 100;
        if (name && !name[k]) continue;
        g->fill(g, cx - bw / 2, top, bw, base - top, K_COL_FAINT);
        if (bh > 0) g->fill(g, cx - bw / 2, base - bh, bw, bh, K_COL_ACCENT);
        if (name && name[k]) {
            const int tw = g->text_w(g, name[k]);
            g->text(g, cx - tw / 2, base + 2, name[k], K_COL_MID);
        }
    }
}
/* the frame's tables (K_SCR_SQUARE): the picture over the rows, each row its name (a label before its first knob: the host's pill)
 * and its four knobs, in edit[]'s order (the knob band takes them so); a grid of 5 columns, the picture 5 x 2 at the top */
#define MFM_KN(k, x, y) {K_W_KNOB, 0, (k), (x), (y), 1, 1, 0}
#define MFM_ROW(name, y, k) {K_W_LABEL, 0, -1, 0, (y), 1, 1, (name)}, MFM_KN((k), 1, (y)), MFM_KN((k) + 1, 2, (y)), \
                            MFM_KN((k) + 2, 3, (y)), MFM_KN((k) + 3, 4, (y))
#define MFM_PICW(id) {K_W_PICTURE, K_ST_FLAT, (id), 0, 0, 5, 2, 0}
/* other screens: a row of four knobs, no name (a grid of 4 columns, under a scope 4 x 2) */
#define MFM_SROW(y, k) MFM_KN((k), 0, (y)), MFM_KN((k) + 1, 1, (y)), MFM_KN((k) + 2, 2, (y)), MFM_KN((k) + 3, 3, (y))

/* (MuckeFM 0.8.10, KDraw version 4) what sounds now: a live value k of the newest voice (KPluginExt.live, 0 .. 1000), -1 none
 * sounding or an older host; the same of the trail's screen s (0 the oldest of mfm_ntrail) */
static inline int mfm_live(const KDraw *g, int k)
{
    return MFM_KD_HAS(g, steps) && g->version >= 4 && g->live && k >= 0 && k < g->nlive ? g->live[k] : -1;
}
static inline int mfm_ntrail(const KDraw *g) { return MFM_KD_HAS(g, steps) && g->version >= 4 && g->trail ? g->ntrail : 0; }
static inline int mfm_trail(const KDraw *g, int s, int k) { return g->trail[s * K_DRAW_LIVE + k]; }
/* a Q24 level (a contour's) as 0 .. 1000 */
static inline int16_t mfm_q24(int32_t x) { x = x < 0 ? 0 : x > (1 << 24) ? (1 << 24) : x; return (int16_t)((x >> 14) * 1000 >> 10); }
/* the low-pass's height at x (mfm_filter's curve) */
static inline int mfm_lp_y(int x, int cut, int res)
{
    const int fc = 60 + (cut > 100 ? 100 : cut) * 8, d = x - fc, ad = d < 0 ? -d : d;
    int y = 55 + (res > 0 && ad < 120 ? res * 4 / 10 * (14400 - ad * ad) / 14400 : 0);
    if (d > 0) y -= d * d / 400 + d / 6;
    return y;
}
/* over mfm_filter's low-pass: where the contour has it now (live value k: the contour 0 .. 1000 opens it by amt), a dashed upright
 * line and a dot at that cutoff on its curve; where it was the screens before, small dots (a trail). The curve itself stays as set,
 * uncovered. Nothing while none sounds */
static inline int mfm_lp_x(int c) { return 60 + (c < 0 ? 0 : c > 100 ? 100 : c) * 8; }
static inline void mfm_filter_live(MfmPen *p, int cut, int res, int amt, int k)
{
    const int n = mfm_ntrail(p->g), now = mfm_live(p->g, k);
    int s, y;
    for (s = 0; s < n; s++) {
        const int x = mfm_lp_x(cut + amt * mfm_trail(p->g, s, k) / 1000);
        mfm_dot(p, x, mfm_lp_y(x, cut + amt * mfm_trail(p->g, s, k) / 1000, res), K_COL_MID);
    }
    if (now < 0) return;
    {   const int c = cut + amt * now / 1000, x = mfm_lp_x(c), X = mfm_px(p, x), Y = mfm_py(p, mfm_lp_y(x, c, res));
        for (y = 0; y < 100; y += 10) p->g->line(p->g, X, mfm_py(p, y), X, mfm_py(p, y + 5), K_COL_MID);
        p->g->fill(p->g, X - 3, Y - 3, 7, 7, K_COL_BG);
        p->g->fill(p->g, X - 2, Y - 2, 5, 5, K_COL_TEXT); }
}
/* where on mfm_env's shape (atk dcy sus rel as it was drawn) a contour is: its stage (0 attack, 1 decay and sustain, 2 release) and
 * its level 0 .. 1000; x 0 .. 1000 */
static inline int mfm_env_x(int atk, int dcy, int sus, int rel, int stage, int lvl)
{
    const int A = 4 + atk, D = 4 + dcy, H = sus >= 0 ? 40 : 0, R = rel >= 0 ? 4 + rel : 0, T = A + D + H + R, S = sus > 0 ? sus * 10 : 0;
    int x;
    if (stage == 0) x = A * lvl / 1000;
    else if (stage == 1 && (lvl > S + 30 || !H)) x = A + D * (1000 - lvl) / (1000 - S > 0 ? 1000 - S : 1);
    else if (stage == 1) x = A + D + H / 2;
    else x = R ? A + D + H + R * (1000 - (S > 0 && lvl < S ? lvl * 1000 / S : lvl)) / 1000 : A + D * (1000 - lvl) / 1000;
    x = x < 0 ? 0 : x > T ? T : x;
    return x * 1000 / T;
}
/* on mfm_env's shape: a dot where the contour is now (live values: ks its stage, kl its level), its last screens as fainter dots */
static inline void mfm_env_live(MfmPen *p, int atk, int dcy, int sus, int rel, int ks, int kl)
{
    const int n = mfm_ntrail(p->g), st = mfm_live(p->g, ks), lv = mfm_live(p->g, kl);
    int s;
    for (s = 0; s < n; s++)
        mfm_dot(p, mfm_env_x(atk, dcy, sus, rel, mfm_trail(p->g, s, ks), mfm_trail(p->g, s, kl)), mfm_trail(p->g, s, kl) / 10, K_COL_MID);
    if (st < 0 || lv < 0) return;
    {   const int x = mfm_px(p, mfm_env_x(atk, dcy, sus, rel, st, lv)), y = mfm_py(p, lv / 10);
        p->g->fill(p->g, x - 2, y - 2, 5, 5, K_COL_TEXT); }
}
/* mfm_bars as they sound: each bar's setting dim, inside it as loud as it is now (live value k: the loudness 0 .. 1000), a mark at
 * the loudest of the last screens */
static inline void mfm_bars_live(MfmPen *p, int n, const int *v, const char *const *name, int k)
{
    const KDraw *g = p->g;
    const int th = g->text_h > 0 ? g->text_h : 8, base = p->y + p->h - th - 2, top = p->y + 2, now = mfm_live(g, k), nt = mfm_ntrail(g);
    int i, s, pk = now > 0 ? now : 0;
    if (now < 0 && !nt) { mfm_bars(p, n, v, name); return; }
    for (s = 0; s < nt; s++) if (mfm_trail(g, s, k) > pk) pk = mfm_trail(g, s, k);
    if (n < 1 || base - top < 8) return;
    g->line(g, p->x, base, p->x + p->w - 1, base, K_COL_FAINT);
    for (i = 0; i < n; i++) {
        const int cx = p->x + p->w * (2 * i + 1) / (2 * n), bw = p->w / (3 * n) < 6 ? 6 : p->w / (3 * n);
        const int vv = v[i] < 0 ? 0 : v[i] > 100 ? 100 : v[i], bh = (base - top) * vv / 100;
        const int nh = bh * (now > 0 ? now : 0) / 1000, ph = bh * pk / 1000;
        if (name && !name[i]) continue;
        g->fill(g, cx - bw / 2, top, bw, base - top, K_COL_FAINT);
        if (bh > 0) g->fill(g, cx - bw / 2, base - bh, bw, bh, K_COL_LINE);
        if (nh > 0) g->fill(g, cx - bw / 2 + 2, base - nh, bw - 4, nh, K_COL_ACCENT);
        if (ph > 0) g->fill(g, cx - bw / 2, base - ph, bw, 2, K_COL_TEXT);
        if (name && name[i]) { const int tw = g->text_w(g, name[i]); g->text(g, cx - tw / 2, base + 2, name[i], K_COL_MID); }
    }
}
/* KPluginExt.live's last two, for the ENV 1 page (a plugin whose ENV 1 page sets a contour of its own): [MFM_LIVE_LAW] 1 when that
 * contour runs by the host's laws (the page draws it ahead from the knobs), 0 when by the plugin's own (the page then draws only
 * what it did); [MFM_LIVE_ENV1] its level now, 0 .. 1000; [MFM_LIVE_DEST] what that contour sets (1 the level, 2 the filter).
 * Asked with no voice (0) for the law and the destination. Fills the rest from `given`
 * with 0; returns 8 (n < 8: given) */
#define MFM_LIVE_DEST 5
#define MFM_LIVE_LAW 6
#define MFM_LIVE_ENV1 7
static inline int mfm_live_env1(int16_t *o, int n, int given, int dest, int law, int level)
{
    int k;
    if (n < 8) return given;
    for (k = given; k < MFM_LIVE_DEST; k++) o[k] = 0;
    o[MFM_LIVE_DEST] = (int16_t)dest;
    o[MFM_LIVE_LAW] = (int16_t)law; o[MFM_LIVE_ENV1] = (int16_t)level;
    return 8;
}
/* the track's steps as small marks along the picture's foot, the one playing bright (nothing while it is stopped) */
static inline void mfm_steps(const MfmPen *p)
{
    const KDraw *g = p->g;
    int k, n;
    if (!MFM_KD_HAS(g, steps) || g->version < 4 || g->step < 0 || g->steps < 1) return;
    n = g->steps > 16 ? 16 : g->steps;
    for (k = 0; k < n; k++) {
        const int x0 = p->x + p->w * k / n, x1 = p->x + p->w * (k + 1) / n - 2;
        g->fill(g, x0, p->y + p->h - 2, x1 - x0 > 1 ? x1 - x0 : 1, k == g->step % n ? 3 : 1, k == g->step % n ? K_COL_TEXT : K_COL_FAINT);
    }
}
#endif
