/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* What MuckeFM's demo sets share (tools/demo/*_demo.c): the app they are written into, the sounds and lines put in as a user would,
 * the WAV written to listen to. DRUM is the track whose lanes hits() writes. */
#ifndef DEMO_COMMON_H
#define DEMO_COMMON_H
#ifndef DRUM
#define DRUM 0
#endif
static KApp g;

static int param_index(int t, const char *label)
{
    const KEngine *e = k_engine_at(g.sound[t]);
    int k;
    for (k = 0; k < e->nparams; k++) if (!strcmp(e->edit[k].label, label)) return k;
    fprintf(stderr, "no parameter %s on track %d (%s)\n", label, t + 1, e->name);
    exit(1);
}
/* "LABEL=value ..." over the engine's defaults (an enum by its name too), as the presets are written */
static void sound(int t, const char *set)
{
    const KEngine *e = k_engine_at(g.sound[t]);
    const char *w = set;
    int k;
    for (k = 0; k < e->nparams; k++) g.params[t][K_PAGE_SOUND][4 + k] = e->edit[k].def;
    while (*w) {
        char lab[8], val[12];
        int a = 0, b = 0, n;
        while (*w == ' ') w++;
        if (!*w) break;
        while (*w && *w != '=' && a < 7) lab[a++] = *w++;
        lab[a] = 0;
        if (*w == '=') w++;
        while (*w && *w != ' ' && b < 11) val[b++] = *w++;
        val[b] = 0;
        k = param_index(t, lab);
        g.params[t][K_PAGE_SOUND][4 + k] = (KVal)atoi(val);
        if (e->edit[k].fmt == KF_ENUM && e->edit[k].names)
            for (n = 0; e->edit[k].names[n]; n++) if (!strcmp(e->edit[k].names[n], val)) g.params[t][K_PAGE_SOUND][4 + k] = (KVal)n;
    }
}
static void hits(int pat, int lane, const char *steps16)   /* 'x' a hit, 'X' a strong one, '.' none */
{
    int s;
    k_pattern_set(&g, DRUM, pat);   /* (the pattern in hand: its lanes are the ones written) */
    for (s = 0; s < 16; s++) {
        if (steps16[s] == '.') continue;
        k_lane_step_set(&g, DRUM, lane, s, 1);
        if (steps16[s] == 'X') k_lane_strength_set(&g, DRUM, pat, lane, s, 2);
        if (steps16[s] == 'o') k_lane_strength_set(&g, DRUM, pat, lane, s, 0);
    }
}
typedef struct { int note, acc, slide; } St;
static void line(int t, int pat, const St *st, int n, int len1)
{
    int s;
    for (s = 0; s < n; s++) {
        int len;
        if (st[s].note < 0) continue;
        len = st[s].slide ? 2 : len1;
        if (s + len > 16) len = 16 - s;
        k_roll_add(&g, t, pat, s, st[s].note, len, st[s].acc ? 127 : 96);
    }
}
/* a factory preset by its name, then a few values over it ("LABEL=value ...", as sound() takes them, without its reset) */
static void preset(int t, const char *name)
{
    const uint32_t uid = k_engine_uid(g.sound[t]);
    int n;
    for (n = 0; n < k_factory_count(uid); n++)
        if (!strcmp(k_factory_name(uid, n), name)) { k_factory_apply(&g, t, n); return; }
    fprintf(stderr, "no preset %s on track %d\n", name, t + 1);
    exit(1);
}
static void tweak(int t, const char *set)
{
    const KEngine *e = k_engine_at(g.sound[t]);
    const char *w = set;
    while (*w) {
        char lab[8], val[12];
        int a = 0, b = 0, k, n;
        while (*w == ' ') w++;
        if (!*w) break;
        while (*w && *w != '=' && a < 7) lab[a++] = *w++;
        lab[a] = 0;
        if (*w == '=') w++;
        while (*w && *w != ' ' && b < 11) val[b++] = *w++;
        val[b] = 0;
        k = param_index(t, lab);
        g.params[t][K_PAGE_SOUND][4 + k] = (KVal)atoi(val);
        if (e->edit[k].fmt == KF_ENUM && e->edit[k].names)
            for (n = 0; e->edit[k].names[n]; n++) if (!strcmp(e->edit[k].names[n], val)) g.params[t][K_PAGE_SOUND][4 + k] = (KVal)n;
    }
}
/* (a drum plugin) a lane's own values ("TONE=80 DCAY=40 ..."): the lanes start from the track's values */
static void lane(int t, int ln, const char *set)
{
    const KEngine *e = k_engine_at(g.sound[t]);
    const uint32_t uid = k_engine_uid(g.sound[t]);
    const char *w = set;
    int k, l;
    if (g.plug_lane_uid[t] != uid) {
        g.plug_lane_uid[t] = uid;
        for (l = 0; l < K_LANES; l++) for (k = 0; k < K_LANE_VALS && k < e->nparams; k++) g.plug_lane[t][l][k] = g.params[t][K_PAGE_SOUND][4 + k];
    }
    while (*w) {
        char lab[8], val[12];
        int a = 0, b = 0;
        while (*w == ' ') w++;
        if (!*w) break;
        while (*w && *w != '=' && a < 7) lab[a++] = *w++;
        lab[a] = 0;
        if (*w == '=') w++;
        while (*w && *w != ' ' && b < 11) val[b++] = *w++;
        val[b] = 0;
        k = param_index(t, lab);
        if (k >= K_LANE_VALS) { fprintf(stderr, "%s is not a lane value\n", lab); exit(1); }
        g.plug_lane[t][ln][k] = (KVal)atoi(val);
    }
}
static void wav(const char *path, const float *x, int frames)
{
    FILE *f = fopen(path, "wb");
    uint32_t v;
    uint16_t h;
    int i;
    if (!f) { perror(path); exit(1); }
#define U32(x) (v = (x), fwrite(&v, 4, 1, f))
#define U16(x) (h = (x), fwrite(&h, 2, 1, f))
    fwrite("RIFF", 1, 4, f); U32(36 + frames * 4); fwrite("WAVEfmt ", 1, 8, f); U32(16); U16(1); U16(2); U32(44100); U32(44100 * 4);
    U16(4); U16(16); fwrite("data", 1, 4, f); U32(frames * 4);
    for (i = 0; i < 2 * frames; i++) { long q = lrintf(x[i] * 32767.f); q = q > 32767 ? 32767 : q < -32768 ? -32768 : q; U16((uint16_t)(int16_t)q); }
    fclose(f);
}

#endif
