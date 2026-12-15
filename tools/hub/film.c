/* The hub's tour: Licht played natively through MuckeFM's instruments, the FM-1's screen drawn in step with the sound.
 *   film PLUGDIR SONG.krs OUTDIR [T0_MS] [LEN_MS]
 * OUTDIR/frames.rgb (240x240 RGB, 30 fps), OUTDIR/audio.wav (44.1 kHz stereo s16), OUTDIR/<page>.png: each page's frame
 * with the widest wave in the scope band. The page changes: the script below, as the web's guide shots press them. */
#include "draw.h"
#include "kreisel.h"
#include "kreisel_audio.h"
#include "kreisel_song.h"
#include "kreisel_plugin_load.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static KApp app;
static KAudio au;
static KCursorVisual cur;
static uint32_t now_ms;

static void act(KActionType t, int a, int b) { k_dispatch(&app, (KAction){t, a, b, now_ms}); }
static void press(int g) { act(K_ACT_PAGE_GROUP_DOWN, g, 0); act(K_ACT_PAGE_GROUP_UP, g, 0); }
static void home(void) { act(K_ACT_HOME_DOWN, 0, 0); act(K_ACT_HOME_UP, 0, 0); }

/* ---- PNG (stored deflate), as tools/acid/acid_shots.c ---- */
static uint32_t crc_tab[256];
static uint32_t crc_upd(uint32_t c, const uint8_t *p, size_t n) { while (n--) c = crc_tab[(c ^ *p++) & 255] ^ (c >> 8); return c; }
static void be32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void chunk(FILE *f, const char *t, const uint8_t *d, uint32_t n)
{
    uint8_t h[8], c4[4]; uint32_t c;
    be32(h, n); memcpy(h + 4, t, 4); fwrite(h, 1, 8, f); if (n) fwrite(d, 1, n, f);
    c = crc_upd(0xFFFFFFFFu, (const uint8_t *)t, 4); c = crc_upd(c, d, n) ^ 0xFFFFFFFFu; be32(c4, c); fwrite(c4, 1, 4, f);
}
static void write_png(const char *path, const uint8_t *rgb, int w, int h)
{
    const size_t rowb = 1 + (size_t)w * 3, raw = rowb * (size_t)h, nblk = (raw + 65534) / 65535, zn = 2 + raw + 5 * nblk + 4;
    size_t i, o = 0, left; uint8_t *img = malloc(raw), *z = malloc(zn), ihdr[13]; uint32_t a = 1, b = 0, c, n, k; FILE *f; int y;
    for (n = 0; n < 256; n++) { c = n; for (k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; crc_tab[n] = c; }
    for (y = 0; y < h; y++) { img[rowb * y] = 0; memcpy(img + rowb * y + 1, rgb + (size_t)y * w * 3, (size_t)w * 3); }
    for (i = 0; i < raw; i++) { a = (a + img[i]) % 65521u; b = (b + a) % 65521u; }
    z[o++] = 0x78; z[o++] = 0x01;
    for (i = 0, left = raw; left;) {
        const size_t m = left > 65535 ? 65535 : left;
        z[o++] = left == m; z[o++] = (uint8_t)m; z[o++] = (uint8_t)(m >> 8); z[o++] = (uint8_t)~m; z[o++] = (uint8_t)(~m >> 8);
        memcpy(z + o, img + i, m); o += m; i += m; left -= m;
    }
    be32(z + o, (b << 16) | a); o += 4;
    be32(ihdr, (uint32_t)w); be32(ihdr + 4, (uint32_t)h); ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = ihdr[11] = ihdr[12] = 0;
    if (!(f = fopen(path, "wb"))) { perror(path); exit(1); }
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); chunk(f, "IHDR", ihdr, 13); chunk(f, "IDAT", z, (uint32_t)o); chunk(f, "IEND", 0, 0);
    fclose(f); free(img); free(z);
}
static void wav(const char *path, const int16_t *s, size_t frames)
{
    FILE *f = fopen(path, "wb"); uint8_t h[44]; const uint32_t db = (uint32_t)(frames * 4);
    memcpy(h, "RIFF", 4); h[4] = (uint8_t)(db + 36); h[5] = (uint8_t)((db + 36) >> 8); h[6] = (uint8_t)((db + 36) >> 16); h[7] = (uint8_t)((db + 36) >> 24);
    memcpy(h + 8, "WAVEfmt ", 8); h[16] = 16; h[17] = h[18] = h[19] = 0; h[20] = 1; h[21] = 0; h[22] = 2; h[23] = 0;
    h[24] = 0x44; h[25] = 0xAC; h[26] = 0; h[27] = 0; h[28] = 0x10; h[29] = 0xB1; h[30] = 2; h[31] = 0; h[32] = 4; h[33] = 0; h[34] = 16; h[35] = 0;
    memcpy(h + 36, "data", 4); h[40] = (uint8_t)db; h[41] = (uint8_t)(db >> 8); h[42] = (uint8_t)(db >> 16); h[43] = (uint8_t)(db >> 24);
    fwrite(h, 1, 44, f); fwrite(s, 4, frames, f); fclose(f);
}

/* the frame as RGB, and the scope band's spread (acid pixels: the sum over columns of their vertical extent) */
static uint8_t rgb[240 * 240 * 3];
static int grab(void)
{
    const GCanvas *cv = ui_draw_canvas(); int x, y, s = 0;
    for (y = 0; y < 240; y++) for (x = 0; x < 240; x++) {
        const uint32_t p = GPIX_RGB(cv->px[(y * cv->ph / 240) * cv->pw + x * cv->pw / 240]);
        uint8_t *o = rgb + (y * 240 + x) * 3; o[0] = (uint8_t)(p >> 16); o[1] = (uint8_t)(p >> 8); o[2] = (uint8_t)p;
    }
    for (x = 0; x < 240; x++) {
        int lo = -1, hi = -1;
        for (y = 40; y < 125; y++) { const uint8_t *o = rgb + (y * 240 + x) * 3; if (o[0] > 120 && o[1] > 180 && o[2] < 120) { if (lo < 0) lo = y; hi = y; } }
        if (lo >= 0) s += hi - lo;
    }
    return s;
}

/* the tour: at a time (ms from T0), a step; name: the still it keeps (the widest wave while it is up) */
typedef struct { int at; int what; const char *name; } Step;
enum { S_NONE, S_GLO_DOWN, S_GLO_UP, S_HOME, S_HOME3_DRUM, S_STIER, S_LFO, S_ENV, S_MOPS, S_NEBEL, S_FX_DOWN, S_FX_UP, S_STAGE_ON, S_STAGE_OFF_BUS, S_SENDS, S_END };
static const Step TOUR[] = {
    {0, S_NONE, "song"}, {5000, S_GLO_DOWN, "strip"}, {7500, S_GLO_UP, NULL}, {7700, S_HOME, "mixer"},
    {12500, S_HOME3_DRUM, "drum"}, {17500, S_STIER, "stier"}, {23500, S_LFO, "lfo"}, {27000, S_ENV, "env"},
    {30000, S_MOPS, "mops"}, {35500, S_NEBEL, "nebel"}, {40000, S_FX_DOWN, "livefx"}, {44500, S_FX_UP, NULL},
    {44700, S_STAGE_ON, "live"}, {51500, S_STAGE_OFF_BUS, "bus"}, {54500, S_SENDS, "sends"}, {60000, S_END, NULL},
};

int main(int argc, char **argv)
{
    static const char *SO[] = {"plaits.so", "taurus.so", "mops.so", "nebel.so", "dfam.so"};
    const char *dir = argv[1], *krs = argv[2], *out = argv[3];
    const int t0 = argc > 4 ? atoi(argv[4]) : 0, len = argc > 5 ? atoi(argv[5]) : 60000;
    char path[512]; size_t i; int k, step = 0, best = -1, fidx = 0;
    const KProfile *p = k_profile_find("fm1");
    static uint8_t sbuf[8192]; size_t sn; FILE *sf, *fr;
    int16_t *pcm; size_t pcm_n = 0; static float blk[2 * 1470];
    static uint8_t keep[240 * 240 * 3];
    for (i = 0; i < sizeof SO / sizeof *SO; i++) {
        snprintf(path, sizeof path, "%s/%s", dir, SO[i]);
        if (k_plugin_load_file(path) < 0) { fprintf(stderr, "%s refused\n", path); return 1; }
    }
    if (!p || !ui_draw_init(p, 0)) { fprintf(stderr, "no fm1 profile\n"); return 1; }
    if (!(sf = fopen(krs, "rb"))) { perror(krs); return 1; }
    sn = fread(sbuf, 1, sizeof sbuf, sf); fclose(sf);
    k_init(&app);
    if (k_song_load(&app, sbuf, sn) != K_SONG_OK) { fprintf(stderr, "song refused\n"); return 1; }
    k_set_shown(&app, p->shown); k_set_layout(&app, k_profile_layout(p));
    app.set_v[K_SET_HELP] = 1;   /* (no tips: the screens clear) */
    k_open_page(&app, K_PAGE_SONG);
    { int e, bars = 0; for (e = 0; e < k_chain_len(&app); e++) { printf("entry %2d scene %2d bars %2d starts bar %3d = %5.1f s\n", e, app.chain[e].scene, app.chain[e].bars, bars, bars * 4 * 60.0 / 124.0); bars += app.chain[e].bars; } }
    k_audio_init(&au, 44100); k_audio_sync(&au, &app);
    act(K_ACT_PLAY, 0, 0);
    snprintf(path, sizeof path, "%s/frames.rgb", out);
    if (!(fr = fopen(path, "wb"))) { perror(path); return 1; }
    pcm = malloc(sizeof(int16_t) * 2 * 1470 * (size_t)(len / 33 + 2));
    for (k = 0; now_ms < (uint32_t)(t0 + len); k++) {   /* a frame: 1/30 s of sound, then the screen */
        KNoteEv ne; int sc;
        now_ms = (uint32_t)(k * 1000 / 30);
        if (now_ms >= (uint32_t)t0) {   /* the tour */
            const int rel = (int)now_ms - t0;
            while (TOUR[step].what != S_END && rel >= TOUR[step].at) {
                if (best >= 0 && TOUR[step > 0 ? step - 1 : 0].name) {}
                switch (TOUR[step].what) {
                case S_GLO_DOWN: act(K_ACT_PAGE_GROUP_DOWN, K_GROUP_GLO, 0); break;
                case S_GLO_UP: act(K_ACT_PAGE_GROUP_UP, K_GROUP_GLO, 0); break;
                case S_HOME: home(); break;
                case S_HOME3_DRUM: home(); home(); press(K_GROUP_PATTERN); break;
                case S_STIER: act(K_ACT_TRACK_DELTA, 1, 0); press(K_GROUP_SOUND); break;
                case S_LFO: press(K_GROUP_LFO); break;
                case S_ENV: press(K_GROUP_ENV); break;
                case S_MOPS: press(K_GROUP_SOUND); act(K_ACT_TRACK_DELTA, 1, 0); break;
                case S_NEBEL: act(K_ACT_TRACK_DELTA, 1, 0); break;
                case S_FX_DOWN: act(K_ACT_TRACK_DELTA, -3, 0); act(K_ACT_PAGE_GROUP_DOWN, K_GROUP_FX, 0); act(K_ACT_KEY, 8, 1 | 100 << 8); break;
                case S_FX_UP: act(K_ACT_KEY, 8, 0); act(K_ACT_PAGE_GROUP_UP, K_GROUP_FX, 0); break;
                case S_STAGE_ON: k_stage(&app, 1); break;
                case S_STAGE_OFF_BUS: k_stage(&app, 0); press(K_GROUP_GLO); press(K_GROUP_GLO); break;
                case S_SENDS: act(K_ACT_SELECT_DELTA, 1, 0); break;
                default: break;
                }
                step++; best = -1;
            }
        }
        k_tick(&app, now_ms);
        k_audio_sync(&au, &app);
        while (k_take_note(&app, &ne)) k_audio_note(&au, ne.track, ne.note, ne.vel, ne.vel > 0);
        k_audio_render(&au, blk, 735); k_audio_render(&au, blk + 2 * 735, 735);
        { const int ph = au.current_step; k_audio_song_follow(&au, &app); k_audio_take_peaks(&au, &app, now_ms, 1);
          if (app.playing && ph >= 0) { app.step = ph; app.beat = (ph / 4) & 3; } }
        ui_draw(&app, &cur, now_ms);
        if (now_ms < (uint32_t)t0) continue;
        sc = grab();
        fwrite(rgb, 1, sizeof rgb, fr); fidx++;
        for (i = 0; i < 2 * 1470; i++) { float v = blk[i] * 32767.f; pcm[pcm_n++] = (int16_t)(v > 32767.f ? 32767 : v < -32768.f ? -32768 : v); }
        {   /* the still of the step now showing: 1.2 s after it came up (past the page's tip... the widest wave) */
            const int cur_step = step - 1, rel = (int)now_ms - t0;
            if (cur_step >= 0 && TOUR[cur_step].name && rel - TOUR[cur_step].at > 900 && sc >= best) {
                best = sc; memcpy(keep, rgb, sizeof keep);
                snprintf(path, sizeof path, "%s/%s.png", out, TOUR[cur_step].name); write_png(path, keep, 240, 240);
            }
        }
    }
    fclose(fr);
    snprintf(path, sizeof path, "%s/audio.wav", out); wav(path, pcm, pcm_n / 2);
    printf("%d frames, %.1f s\n", fidx, fidx / 30.0);
    return 0;
}
