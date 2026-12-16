/* A piece of a song for the hub's film (film.sh): the song played natively through MuckeFM's instruments, the FM-1's screen drawn in step.
 *   film PLUGDIR SONG.krs OUTDIR SCENE WARM_BARS BARS "BAR:cmd cmd, BAR:cmd ..."
 * The scene loops (SCENE from 1) for WARM_BARS unseen, then BARS are kept: OUTDIR/frames.rgb (240x240 RGB, 30 fps), OUTDIR/audio.wav (44.1 kHz
 * stereo s16), cut on the bar. The steps, at a bar of the kept part (0.. , 1.5 too): T1..T4 the track, S SOUND, D the drum page, M the
 * mixer, G SONG, L1 L0 live mode on and off, F1 F0 a Live FX held and let go. Prints the bar's length and the four instruments. */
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

static void wav(const char *path, const int16_t *s, size_t frames)
{
    FILE *f = fopen(path, "wb"); uint8_t h[44]; const uint32_t db = (uint32_t)(frames * 4);
    memcpy(h, "RIFF", 4); h[4] = (uint8_t)(db + 36); h[5] = (uint8_t)((db + 36) >> 8); h[6] = (uint8_t)((db + 36) >> 16); h[7] = (uint8_t)((db + 36) >> 24);
    memcpy(h + 8, "WAVEfmt ", 8); h[16] = 16; h[17] = h[18] = h[19] = 0; h[20] = 1; h[21] = 0; h[22] = 2; h[23] = 0;
    h[24] = 0x44; h[25] = 0xAC; h[26] = 0; h[27] = 0; h[28] = 0x10; h[29] = 0xB1; h[30] = 2; h[31] = 0; h[32] = 4; h[33] = 0; h[34] = 16; h[35] = 0;
    memcpy(h + 36, "data", 4); h[40] = (uint8_t)db; h[41] = (uint8_t)(db >> 8); h[42] = (uint8_t)(db >> 16); h[43] = (uint8_t)(db >> 24);
    fwrite(h, 1, 44, f); fwrite(s, 4, frames, f); fclose(f);
}

/* the frame as RGB */
static uint8_t rgb[240 * 240 * 3];
static void grab(void)
{
    const GCanvas *cv = ui_draw_canvas(); int x, y;
    for (y = 0; y < 240; y++) for (x = 0; x < 240; x++) {
        const uint32_t p = GPIX_RGB(cv->px[(y * cv->ph / 240) * cv->pw + x * cv->pw / 240]);
        uint8_t *o = rgb + (y * 240 + x) * 3; o[0] = (uint8_t)(p >> 16); o[1] = (uint8_t)(p >> 8); o[2] = (uint8_t)p;
    }
}

static void step(char c, int v)
{
    switch (c) {
    case 'T': act(K_ACT_TRACK_DELTA, v - 1 - app.track, 0); break;
    case 'S': press(K_GROUP_SOUND); break;
    case 'D': press(K_GROUP_PATTERN); break;
    case 'M': home(); break;
    case 'G': press(K_GROUP_GLO); break;
    case 'L': k_stage(&app, v); break;
    case 'F': if (v) { act(K_ACT_PAGE_GROUP_DOWN, K_GROUP_FX, 0); act(K_ACT_KEY, 8, 1 | 100 << 8); }
              else { act(K_ACT_KEY, 8, 0); act(K_ACT_PAGE_GROUP_UP, K_GROUP_FX, 0); } break;
    default: fprintf(stderr, "step %c?\n", c); exit(1);
    }
}

int main(int argc, char **argv)
{
    static const char *SO[] = {"plaits.so", "taurus.so", "mops.so", "nebel.so", "dfam.so"};
    char path[512]; size_t i, sn, from, to, at = 0, want; int k, scene, warm, bars; double bar;
    const KProfile *p = k_profile_find("fm1");
    static uint8_t sbuf[8192]; FILE *sf, *fr; int16_t *pcm; static float blk[2 * 1470]; const char *steps;
    if (argc < 8) return 2;
    scene = atoi(argv[4]) - 1; warm = atoi(argv[5]); bars = atoi(argv[6]); steps = argv[7];
    for (i = 0; i < sizeof SO / sizeof *SO; i++) {
        snprintf(path, sizeof path, "%s/%s", argv[1], SO[i]);
        if (k_plugin_load_file(path) < 0) { fprintf(stderr, "%s refused\n", path); return 1; }
    }
    if (!p || !ui_draw_init(p, 0)) { fprintf(stderr, "no fm1 profile\n"); return 1; }
    if (!(sf = fopen(argv[2], "rb"))) { perror(argv[2]); return 1; }
    sn = fread(sbuf, 1, sizeof sbuf, sf); fclose(sf);
    k_init(&app);
    if (k_song_load(&app, sbuf, sn) != K_SONG_OK) { fprintf(stderr, "song refused\n"); return 1; }
    k_set_shown(&app, p->shown); k_set_layout(&app, k_profile_layout(p));
    app.set_v[K_SET_HELP] = 1;   /* (no tips: the screens clear) */
    home();
    k_audio_init(&au, 44100); k_audio_sync(&au, &app);
    k_scene_launch(&app, scene, 0);
    act(K_ACT_PLAY, 0, 0);
    bar = 44100.0 * 240.0 / app.bpm; from = (size_t)(bar * warm + .5); to = (size_t)(bar * (warm + bars) + .5);
    printf("%.4f", bar / 44100.0); for (k = 0; k < 4; k++) printf(" %s", k_engine_at(app.sound[k])->name); printf("\n");
    snprintf(path, sizeof path, "%s/frames.rgb", argv[3]);
    if (!(fr = fopen(path, "wb"))) { perror(path); return 1; }
    want = to + 1470; pcm = calloc(want + 1470, 4);
    for (k = 0; at < to; k++) {   /* a frame: 1/30 s of sound, then the screen */
        KNoteEv ne;
        now_ms = (uint32_t)((uint64_t)k * 1000 / 30);
        while (*steps) {   /* the next group of steps, when its bar has come */
            char *e; const double b = strtod(steps, &e);
            if (*e != ':') { fprintf(stderr, "steps: %s\n", steps); return 1; }
            if ((double)at + 735 < from + b * bar) break;
            for (e++; *e && *e != ','; e++) if (*e != ' ') { const char c = *e; int v = 0; if (e[1] >= '0' && e[1] <= '9') v = *++e - '0'; step(c, v); }
            steps = *e ? e + 1 : e; while (*steps == ' ') steps++;
        }
        k_tick(&app, now_ms);
        k_audio_sync(&au, &app);
        while (k_take_note(&app, &ne)) k_audio_note(&au, ne.track, ne.note, ne.vel, ne.vel > 0);
        k_audio_render(&au, blk, 735); k_audio_render(&au, blk + 2 * 735, 735);
        for (i = 0; i < 2 * 1470; i++) { const float v = blk[i] * 32767.f; pcm[2 * at + i] = (int16_t)(v > 32767.f ? 32767 : v < -32768.f ? -32768 : v); }
        { const int ph = au.current_step; k_audio_song_follow(&au, &app); k_audio_take_peaks(&au, &app, now_ms, 1);
          if (app.playing && ph >= 0) { app.step = ph; app.beat = (ph / 4) & 3; } }
        ui_draw(&app, &cur, now_ms);
        if (at + 735 >= from) { grab(); fwrite(rgb, 1, sizeof rgb, fr); }
        at += 1470;
    }
    fclose(fr);
    snprintf(path, sizeof path, "%s/audio.wav", argv[3]); wav(path, pcm + 2 * from, to - from);
    return 0;
}
