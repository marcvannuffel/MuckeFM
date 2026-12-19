/* The guide's screens the web app cannot show, because it always has our five instruments built in: the boot's ADD THE INSTRUMENTS
 * (none of ours here), UPDATE THE INSTRUMENTS (one missing) and SEL with none ("No instruments"). Drawn natively through the FM-1's
 * profile at the web shots' scale (2: 480 x 480), written as raw RGB for tools/guide/boot.py to turn into PNGs.
 *   boot PLUGDIR OUTDIR        (tools/guide-shots.sh runs it in muckefm/dev, after the web shots) */
#include "draw.h"
#include "kreisel.h"
#include "kreisel_plugin_load.h"
#include <stdio.h>
#include <string.h>

static KApp app;
static KCursorVisual cur;

static int dump(const char *dir, const char *name)
{
    const GCanvas *cv = ui_draw_canvas(); char path[512]; FILE *f; int i;
    snprintf(path, sizeof path, "%s/%s.rgb", dir, name);
    if (!(f = fopen(path, "wb"))) { perror(path); return 1; }
    fprintf(f, "%d %d\n", cv->pw, cv->ph);
    for (i = 0; i < cv->pw * cv->ph; i++) {
        const uint32_t p = GPIX_RGB(cv->px[i]); const unsigned char o[3] = {(unsigned char)(p >> 16), (unsigned char)(p >> 8), (unsigned char)p};
        fwrite(o, 1, 3, f);
    }
    fclose(f); printf("%s %dx%d\n", name, cv->pw, cv->ph);
    return 0;
}

static void fresh(void)
{
    const KProfile *p = k_profile_find("fm1");
    k_init(&app); k_set_shown(&app, p->shown); k_set_layout(&app, k_profile_layout(p));
}

int main(int argc, char **argv)
{
    static const char *SO[] = {"plaits.so", "taurus.so", "mops.so", "nebel.so"};   /* (four of five: Mutter missing -> UPDATE) */
    const KProfile *p = k_profile_find("fm1"); char path[512]; size_t i; int bad = 0;
    if (argc < 3) return 2;
    if (!p || !ui_draw_init(p, K_THEME_DARK)) { fprintf(stderr, "no fm1 profile\n"); return 1; }
    ui_draw_set_scale(2);
    /* none of ours: the boot's ADD screen, then SEL */
    fresh(); k_qr_boot(&app); ui_draw(&app, &cur, 1000); bad |= dump(argv[2], "boot-add");
    fresh(); k_dispatch(&app, (KAction){K_ACT_PAGE_GROUP_DOWN, K_GROUP_SOUND, 0, 2000}); k_dispatch(&app, (KAction){K_ACT_PAGE_GROUP_UP, K_GROUP_SOUND, 0, 2010});
    k_tick(&app, 6000); ui_draw(&app, &cur, 6000); bad |= dump(argv[2], "no-instruments");
    /* four of five: UPDATE */
    for (i = 0; i < sizeof SO / sizeof *SO; i++) {
        snprintf(path, sizeof path, "%s/%s", argv[1], SO[i]);
        if (k_plugin_load_file(path) < 0) { fprintf(stderr, "%s refused\n", path); return 1; }
    }
    fresh(); k_qr_boot(&app); ui_draw(&app, &cur, 1000); bad |= dump(argv[2], "boot-update");
    return bad;
}
