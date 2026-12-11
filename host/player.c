/* player.c - plays Hover Run on the laptop without a window: from a hand
 * script or with the autopilot, writing GIF replays and PNG screenshots.
 *
 *   player --script F [--gif out.gif] [--png-at T --out DIR] [--hash]
 *   player --autopilot --metres M            exit 0 = got there, 2 = crashed
 *   player --autopilot --clips 100,400,750 --gif out.gif   zone highlights
 *   add --png-end --out DIR for a screenshot of the last frame
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "draw.h"
#include "gif.h"
#include "png.h"
#include "render.h"
#include "script.h"

#define MAX_STEPS  4096
#define MAX_PNGS   16
#define MAX_CLIPS  8
#define CLIP_TICKS 180
#define FINALE     160
#define ROOM_LIGHT 3000
#define SWIPE_DIP  1200

typedef struct {
    uint32_t seed;
    const char *script, *gif, *out;
    int autopilot, metres, gif_step, hash, trace, png_end;
    int pngs[MAX_PNGS], n_pngs;
    int clips[MAX_CLIPS], n_clips;
} opts_t;

static uint16_t g_frame[SCREEN_W * SCREEN_H];
static game_t g_game;
static gif_t g_gif;
static int g_tick;

static void usage(void)
{
    fprintf(stderr, "usage: player [--seed N] (--script FILE | --autopilot [--metres M | "
                    "--clips M1,M2,..]) [--gif FILE] [--gif-step K] [--png-at T --out DIR] "
                    "[--png-end] [--hash] [--trace]\n");
}

static int parse_list(const char *s, int *out, int max)
{
    int n = 0;
    for (char *end; *s && n < max; s = *end ? end + 1 : end) {
        out[n++] = (int)strtol(s, &end, 10);
        if (end == s || (*end && *end != ','))
            return -1;
    }
    return n;
}

static int parse_args(int argc, char **argv, opts_t *o)
{
    *o = (opts_t){ .seed = 1, .gif_step = 3 };
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
        int takes = 1;
        if (!strcmp(a, "--autopilot"))      { o->autopilot = 1; takes = 0; }
        else if (!strcmp(a, "--hash"))      { o->hash = 1; takes = 0; }
        else if (!strcmp(a, "--trace"))     { o->trace = 1; takes = 0; }
        else if (!strcmp(a, "--png-end"))   { o->png_end = 1; takes = 0; }
        else if (!v)                        return -1;
        else if (!strcmp(a, "--seed"))      o->seed = (uint32_t)strtoul(v, NULL, 10);
        else if (!strcmp(a, "--script"))    o->script = v;
        else if (!strcmp(a, "--gif"))       o->gif = v;
        else if (!strcmp(a, "--out"))       o->out = v;
        else if (!strcmp(a, "--metres"))    o->metres = atoi(v);
        else if (!strcmp(a, "--gif-step"))  o->gif_step = atoi(v) > 0 ? atoi(v) : 1;
        else if (!strcmp(a, "--clips"))     { if ((o->n_clips = parse_list(v, o->clips, MAX_CLIPS)) < 0) return -1; }
        else if (!strcmp(a, "--png-at") && o->n_pngs < MAX_PNGS) o->pngs[o->n_pngs++] = atoi(v);
        else                                return -1;
        i += takes;
    }
    if (!o->script == !o->autopilot || ((o->n_pngs || o->png_end) && !o->out))
        return -1;
    return 0;
}

static void render_frame(void)
{
    for (int y = 0; y < SCREEN_H; y += 24)
        render_strip(&g_game, y, 24, g_frame + y * SCREEN_W);
}

/* One game tick, then any GIF frame or PNG that falls on it. */
static int step(const opts_t *o, const sense_t *s, int record)
{
    game_tick(&g_game, s, NULL, NULL);
    g_tick++;
    if (o->trace && g_tick % 60 == 0)
        printf("t=%d screen=%d metres=%d y=%d batteries=%d\n", g_tick, g_game.scr,
               run_metres(&g_game.run), FX_TO_PX(g_game.run.y), g_game.run.batteries);
    int want_png = 0;
    for (int i = 0; i < o->n_pngs; i++)
        want_png |= o->pngs[i] == g_tick;
    int want_gif = o->gif && record && g_tick % o->gif_step == 0;
    if (!want_png && !want_gif)
        return 0;
    render_frame();
    if (want_gif && gif_frame(&g_gif, g_frame, o->gif_step * 100 / 60) != 0)
        return -1;
    if (want_png) {
        char path[512];
        snprintf(path, sizeof path, "%s/frame_%06d.png", o->out, g_tick);
        if (png_write(path, g_frame, SCREEN_W, SCREEN_H) != 0)
            return -1;
        printf("wrote %s\n", path);
    }
    return 0;
}

static int play_script(const opts_t *o)
{
    static step_t steps[MAX_STEPS];
    int n = script_load(o->script, steps, MAX_STEPS);
    if (n < 0) {
        fprintf(stderr, "player: %s: bad script (line %d)\n", o->script, script_error_line());
        return 1;
    }
    for (const step_t *st; (st = script_step_at(steps, n, g_tick)) != NULL;) {
        sense_t s = { st->mm, (uint8_t)(g_tick % 2 == 0),
                      (uint16_t)(st->flags & SC_SWIPE ? SWIPE_DIP : ROOM_LIGHT),
                      (uint8_t)!!(st->flags & SC_MOTION), (uint8_t)!!(st->flags & SC_BOOT) };
        if (step(o, &s, 1) != 0)
            return 1;
    }
    return 0;
}

/* Fly with the autopilot until `metres`; record frames only if asked. */
static int fly(const opts_t *o, autopilot_t *a, int metres, int ticks, int record)
{
    sense_t s;
    for (int t = 0; !g_game.run.crashed; t++) {
        if (metres ? run_metres(&g_game.run) >= metres : t >= ticks)
            return 0;
        autopilot_sense(a, &g_game.run, g_game.save.calib, &s);
        if (step(o, &s, record) != 0)
            return -1;
    }
    return 2;
}

static int finale(const opts_t *o)
{
    sense_t up = { 600, 1, ROOM_LIGHT, 0, 0 };     /* hand high: into the roof */
    for (int t = 0; g_game.scr == SCR_RUN && t < 600; t++)
        if (step(o, &up, 1) != 0)
            return 1;
    for (int t = 0; t < FINALE; t++)
        if (step(o, &up, 1) != 0)
            return 1;
    return 0;
}

static int play_autopilot(const opts_t *o)
{
    autopilot_t a;
    autopilot_init(&a, o->seed * 7919u);
    game_start_run(&g_game);
    if (!o->n_clips) {
        int r = fly(o, &a, o->metres ? o->metres : 300, 0, 1);
        if (r == 2)
            fprintf(stderr, "player: crashed at %d m\n", run_metres(&g_game.run));
        return r < 0 ? 1 : r;
    }
    for (int i = 0; i < o->n_clips; i++) {
        if (fly(o, &a, o->clips[i], 0, 0) != 0 || fly(o, &a, 0, CLIP_TICKS, 1) != 0) {
            fprintf(stderr, "player: crashed at %d m\n", run_metres(&g_game.run));
            return 2;
        }
    }
    return finale(o);
}

int main(int argc, char **argv)
{
    opts_t o;
    if (parse_args(argc, argv, &o) != 0) {
        usage();
        return 1;
    }
    save_t s;
    save_defaults(&s);
    game_init(&g_game, &s, o.seed);
    if (o.gif && gif_begin(&g_gif, o.gif, SCREEN_W, SCREEN_H) != 0) {
        fprintf(stderr, "player: cannot write %s\n", o.gif);
        return 1;
    }
    int rc = o.script ? play_script(&o) : play_autopilot(&o);
    if (o.gif && gif_end(&g_gif) != 0)
        rc = 1;
    if (o.png_end) {
        char path[512];
        render_frame();
        snprintf(path, sizeof path, "%s/end_%06d.png", o.out, g_tick);
        if (png_write(path, g_frame, SCREEN_W, SCREEN_H) != 0)
            rc = 1;
        else
            printf("wrote %s\n", path);
    }
    if (o.hash)
        printf("hash %08lx\n", (unsigned long)render_frame_hash(&g_game));
    return rc;
}
