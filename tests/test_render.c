/* test_render.c - strip equivalence, golden hashes, determinism.
 *
 *   bin/test_render                  check against golden.txt
 *   bin/test_render --update-golden  rewrite golden.txt (after checking PNGs)
 */
#include <stdio.h>
#include <string.h>
#include "test_util.h"
#include "draw.h"
#include "render.h"

#define GOLDEN_PATH "golden.txt"
#define NO_HAND     -1
#define ROOM        3000

enum {
    SC_BOOT, SC_TITLE, SC_MENU, SC_SCORES, SC_SETTINGS, SC_CALIBRATE, SC_CAVE,
    SC_MINE, SC_LAVA, SC_HAND_LOST, SC_COUNTDOWN, SC_PAUSE, SC_RESULTS, SC_DEMO,
    N_SCENES
};

static const char *const SCENE_NAMES[N_SCENES] = {
    "boot", "title", "menu", "scores", "settings", "calibrate", "run_cave",
    "run_mine", "run_lava", "hand_lost", "countdown", "pause", "results", "demo",
};

static uint16_t g_frame_a[SCREEN_W * SCREEN_H];
static uint16_t g_frame_b[SCREEN_W * SCREEN_H];

static void tick(game_t *g, int mm, uint16_t light, int boot)
{
    sense_t s = { (int16_t)mm, (uint8_t)(mm >= 0), light, 0, (uint8_t)boot };
    game_tick(g, &s, NULL, NULL);
}

static void hold(game_t *g, int mm, int n)
{
    for (int i = 0; i < n; i++)
        tick(g, mm, ROOM, 0);
}

static void swipe(game_t *g, int mm)
{
    for (int i = 0; i < 8; i++)
        tick(g, mm, 1200, 0);
    tick(g, mm, ROOM, 0);
}

/* Fly the current run with the autopilot to a distance, as a careful player. */
static void fly(game_t *g, int metres)
{
    autopilot_t a;
    hand_t h;
    sense_t s;
    autopilot_init(&a, 3);
    hand_init(&h);
    while (run_metres(&g->run) < metres && !g->run.crashed) {
        autopilot_sense(&a, &g->run, g->save.calib, &s);
        hand_update(&h, &s);
        run_step(&g->run, hand_target_y(&h, g->save.calib), 0);
    }
    for (int i = 0; i < 3; i++)
        hand_update(&g->hand, &s);     /* the real hand is up where the drone is */
}

static void scene(game_t *g, int which)
{
    save_t s;
    save_defaults(&s);
    s.best = 1234;
    s.top[0] = 1234;
    s.top[1] = 777;
    game_init(g, &s, 11);
    if (which == SC_BOOT) {
        hold(g, NO_HAND, 45);
        return;
    }
    hold(g, NO_HAND, BOOT_TICKS + 1);
    if (which == SC_TITLE) {
        hold(g, 200, 30);                  /* half-way through the hold to play */
        return;
    }
    if (which == SC_DEMO) {
        hold(g, NO_HAND, DEMO_IDLE + 400);
        return;
    }
    if (which <= SC_CALIBRATE) {
        static const int pick_mm[] = { [SC_SCORES] = 200, [SC_SETTINGS] = 140,
                                       [SC_CALIBRATE] = 260 };
        swipe(g, NO_HAND);
        hold(g, which == SC_MENU ? 320 : pick_mm[which], 40);   /* dwell part-way */
        if (which == SC_MENU)
            return;
        swipe(g, pick_mm[which]);
        hold(g, which == SC_CALIBRATE ? 80 : pick_mm[which], 30);
        return;
    }
    hold(g, 200, TITLE_HOLD + COUNTDOWN_TICKS);   /* 3-2-1, then the run starts */
    hold(g, 200, 30);
    if (which == SC_PAUSE) {
        tick(g, 200, ROOM, 1);
        hold(g, 200, 5);
        return;
    }
    fly(g, which == SC_LAVA ? 760 : which == SC_MINE ? 340 : 60);
    if (which == SC_HAND_LOST) {
        hold(g, NO_HAND, HAND_LOST_TICKS + 5);
    } else if (which == SC_COUNTDOWN) {
        hold(g, NO_HAND, HAND_LOST_TICKS + 5);
        hold(g, 200, HAND_BACK_TICKS + 70);
    } else if (which == SC_RESULTS) {
        int t = 0;
        while (g->scr == SCR_RUN && t++ < 400)
            tick(g, 600, ROOM, 0);
        hold(g, 600, CRASH_SHOW_TICKS + 30);
    } else if (which == SC_MINE || which == SC_LAVA) {
        g->run.shield = SHIELD_TICKS / 2;  /* show the shield ring */
    }
}

static void render_with(const game_t *g, int strip_h, uint16_t *frame)
{
    for (int y = 0; y < SCREEN_H; y += strip_h) {
        int h = SCREEN_H - y < strip_h ? SCREEN_H - y : strip_h;
        render_strip(g, y, h, frame + y * SCREEN_W);
    }
}

static void test_scene_screens(void)
{
    static const screen_t WANT[N_SCENES] = {
        SCR_BOOT, SCR_TITLE, SCR_MENU, SCR_SCORES, SCR_SETTINGS, SCR_CALIBRATE, SCR_RUN,
        SCR_RUN, SCR_RUN, SCR_HAND_LOST, SCR_COUNTDOWN, SCR_PAUSE, SCR_RESULTS, SCR_DEMO,
    };
    for (int sc = 0; sc < N_SCENES; sc++) {
        static game_t g;
        scene(&g, sc);
        if (g.scr != WANT[sc])
            printf("  scene %s is on screen %d\n", SCENE_NAMES[sc], g.scr);
        CHECK_INT(g.scr, WANT[sc]);
    }
}

static void test_strip_equivalence(void)
{
    static const int HEIGHTS[] = { 1, 7, 24 };
    for (int sc = 0; sc < N_SCENES; sc++) {
        static game_t g;
        scene(&g, sc);
        render_with(&g, SCREEN_H, g_frame_a);
        for (unsigned i = 0; i < sizeof HEIGHTS / sizeof HEIGHTS[0]; i++) {
            memset(g_frame_b, 0x5A, sizeof g_frame_b);
            render_with(&g, HEIGHTS[i], g_frame_b);
            if (memcmp(g_frame_a, g_frame_b, sizeof g_frame_a) != 0) {
                printf("  strip %d differs in scene %s\n", HEIGHTS[i], SCENE_NAMES[sc]);
                CHECK(0);
            }
        }
    }
    CHECK(1);
}

static void scene_hashes(uint32_t out[N_SCENES])
{
    for (int sc = 0; sc < N_SCENES; sc++) {
        static game_t g;
        scene(&g, sc);
        out[sc] = render_frame_hash(&g);
    }
}

static void test_palette_covers_every_pixel(void)
{
    uint16_t pal[64];
    int n = render_palette(pal, 64);
    CHECK(n > 16 && n <= 32);
    int missing = 0;
    for (int sc = 0; sc < N_SCENES; sc++) {
        static game_t g;
        scene(&g, sc);
        render_with(&g, 24, g_frame_a);
        for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
            int found = 0;
            for (int k = 0; k < n && !found; k++)
                found = pal[k] == g_frame_a[i];
            if (!found && missing++ < 3)
                printf("  colour %04x in scene %s is not in the palette\n", g_frame_a[i], SCENE_NAMES[sc]);
        }
    }
    CHECK_INT(missing, 0);
}

static void test_scenes_differ(void)
{
    uint32_t h[N_SCENES];
    scene_hashes(h);
    for (int a = 0; a < N_SCENES; a++)
        for (int b = a + 1; b < N_SCENES; b++)
            if (h[a] == h[b]) {
                printf("  scenes %s and %s look the same\n", SCENE_NAMES[a], SCENE_NAMES[b]);
                CHECK(0);
            }
}

static int load_golden(uint32_t out[N_SCENES])
{
    FILE *f = fopen(GOLDEN_PATH, "r");
    if (!f)
        return 0;
    char name[64];
    unsigned long hash;
    int found = 0;
    while (fscanf(f, "%63s %lx", name, &hash) == 2)
        for (int i = 0; i < N_SCENES; i++)
            if (strcmp(name, SCENE_NAMES[i]) == 0) {
                out[i] = (uint32_t)hash;
                found++;
            }
    fclose(f);
    return found == N_SCENES;
}

static void golden(int update)
{
    uint32_t now[N_SCENES], want[N_SCENES];
    scene_hashes(now);
    if (update) {
        FILE *f = fopen(GOLDEN_PATH, "w");
        CHECK(f != NULL);
        if (!f)
            return;
        for (int sc = 0; sc < N_SCENES; sc++)
            fprintf(f, "%s %08lx\n", SCENE_NAMES[sc], (unsigned long)now[sc]);
        fclose(f);
        printf("  wrote %s\n", GOLDEN_PATH);
        return;
    }
    CHECK(load_golden(want));
    for (int sc = 0; sc < N_SCENES; sc++)
        if (now[sc] != want[sc]) {
            printf("  golden mismatch: %s now %08lx\n", SCENE_NAMES[sc], (unsigned long)now[sc]);
            CHECK(0);
        }
}

static void test_determinism(void)
{
    static uint32_t first[300];
    static game_t g;
    int same = 1;
    for (int pass = 0; pass < 2; pass++) {
        save_t s;
        save_defaults(&s);
        game_init(&g, &s, 5);
        for (int t = 0; t < 300; t++) {
            int mm = t < 100 ? NO_HAND : 150 + (t * 7) % 120;
            tick(&g, mm, t % 50 < 8 ? 1200 : ROOM, 0);
            uint32_t h = render_frame_hash(&g);
            if (pass == 0)
                first[t] = h;
            else
                same &= first[t] == h;
        }
    }
    CHECK(same);
}

int main(int argc, char **argv)
{
    int update = argc > 1 && strcmp(argv[1], "--update-golden") == 0;
    test_scene_screens();
    test_strip_equivalence();
    test_scenes_differ();
    test_palette_covers_every_pixel();
    test_determinism();
    golden(update);
    return TEST_REPORT("test_render");
}
