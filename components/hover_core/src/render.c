/* render.c - the cave view (walls, crystals, bubbles, batteries, drone,
 * shield, explosion), the HUD, and the strip/frame entry points. */
#include "render.h"
#include "render_internal.h"
#include "sprites.h"
#include "tuning.h"

#define HASH_STRIP 8

static const sprite_t *const WALL[3] = { &SPR_WALL_CAVE, &SPR_WALL_MINE, &SPR_WALL_LAVA };
#define BG_CAVE  RGB(20, 24, 44)
#define BG_MINE  RGB(30, 22, 48)
#define BG_LAVA  RGB(52, 14, 14)
#define EDGE_MINE RGB(190, 120, 230)
static const uint16_t BG[3]   = { BG_CAVE, BG_MINE, BG_LAVA };
static const uint16_t EDGE[3] = { RGB(217, 160, 102), EDGE_MINE, RGB(255, 138, 30) };

static int scroll_px(const run_t *r) { return (int)(r->scroll / FX_ONE); }

static uint16_t wall_px(const sprite_t *t, int y, int wx, uint16_t bg)
{
    uint8_t idx = t->px[(y & 7) * 8 + (wx & 7)];
    return idx ? g_palette[idx] : bg;
}

/* One screen row of the play area: background, walls and wall edges. */
static void cave_row(strip_t *s, const run_t *r, int y)
{
    uint16_t *row = s->px + (y - s->y0) * SCREEN_W;
    int sx = scroll_px(r);
    for (int x = 0; x < SCREEN_W;) {
        int wx = sx + x, col = wx / COL_W;
        int end = (col + 1) * COL_W - sx;
        if (end > SCREEN_W)
            end = SCREEN_W;
        const column_t *k = cave_col(&r->cave, col);
        int zone = cave_zone(col);
        int wall = k && (y < k->ceil || y >= k->floor);
        int edge = k && (y == k->ceil - 1 || y == k->floor);
        for (; x < end; x++, wx++)
            row[x] = !wall ? BG[zone] : edge ? EDGE[zone] : wall_px(WALL[zone], y, wx, BG[zone]);
    }
}

static void draw_obstacle(strip_t *s, const obstacle_t *o, uint32_t tick, int sx)
{
    int x = o->col * COL_W - sx;
    if (x <= -COL_W || x >= SCREEN_W)
        return;
    if (o->kind == OB_BUBBLE) {
        draw_sprite(s, &SPR_BUBBLE, x, cave_bubble_y(o, tick), 0, 0);
    } else if (o->kind == OB_CRYSTAL_UP) {
        draw_sprite(s, &SPR_CRYSTAL_TIP, x, o->y0, 0, 0);
        for (int y = o->y0 + 8; y < o->y1; y += 8)
            draw_sprite(s, &SPR_CRYSTAL_BODY, x, y, 0, 0);
    } else {
        draw_sprite(s, &SPR_CRYSTAL_TIP, x, o->y1 - 8, 1, 0);
        for (int y = o->y1 - 16; y > o->y0 - 8; y -= 8)
            draw_sprite(s, &SPR_CRYSTAL_BODY, x, y, 0, 0);
    }
}

static void draw_items(strip_t *s, const run_t *r)
{
    int sx = scroll_px(r);
    for (int i = 0; i < CAVE_BATS; i++) {
        const battery_t *b = &r->cave.bats[i];
        if (!b->taken)
            draw_sprite(s, &SPR_BATTERY, b->col * COL_W - sx, b->y - SPR_BATTERY.h / 2, 0, 0);
    }
    for (int i = 0; i < CAVE_OBS; i++)
        if (r->cave.obs[i].alive)
            draw_obstacle(s, &r->cave.obs[i], r->tick, sx);
}

static void draw_drone(strip_t *s, const run_t *r, uint32_t since_crash)
{
    int y = FX_TO_PX(r->y);
    if (r->crashed) {
        const sprite_t *boom = since_crash < 8 ? &SPR_BOOM0 : since_crash < 20 ? &SPR_BOOM1
                             : since_crash < CRASH_SHOW_TICKS ? &SPR_BOOM2 : 0;
        if (boom)
            draw_sprite(s, boom, DRONE_X, y + DRONE_H / 2 - boom->h / 2, 0, 0);
        return;
    }
    draw_sprite(s, (r->tick / 3) & 1 ? &SPR_DRONE1 : &SPR_DRONE0, DRONE_X, y, 0, 0);
    int blink = r->shield < 30 && (r->tick & 4);
    if (r->shield && !blink)
        draw_sprite(s, &SPR_SHIELD, DRONE_X - 3, y - 3, 0, 0);
}

static void draw_hud(strip_t *s, const run_t *r)
{
    char buf[16];
    draw_fill(s, 0, 0, SCREEN_W, PLAY_TOP, C_BLACK);
    render_utoa((uint32_t)run_metres(r), buf);
    int w = draw_text_width(buf, 2);
    draw_text(s, 4, 1, buf, C_WHITE, 2);
    draw_text(s, 6 + w, 8, "m", C_GREY, 1);
    draw_sprite(s, &SPR_BATTERY, 104, 3, 0, 0);
    draw_text(s, 116, 1, render_utoa(r->batteries, buf), C_LIME, 2);
    int part = r->shield ? r->shield * 2 : r->recharge ? SHIELD_RECHARGE - r->recharge : 1;
    int whole = r->shield ? SHIELD_TICKS * 2 : r->recharge ? SHIELD_RECHARGE : 1;
    uint16_t c = r->shield ? C_WHITE : r->recharge ? C_DIM : C_CYAN;
    render_bar(s, 176, 4, 60, 8, part, whole, c);
}

void render_play(strip_t *s, const game_t *g, int hud)
{
    const run_t *r = &g->run;
    int top = s->y0 < PLAY_TOP ? PLAY_TOP : s->y0;
    for (int y = top; y < s->y0 + s->h && y < SCREEN_H; y++)
        cave_row(s, r, y);
    draw_items(s, r);
    uint32_t since = g->scr == SCR_DEMO ? g->timer : g->scr_ticks;
    draw_drone(s, r, since);
    if (hud)
        draw_hud(s, r);
    else
        draw_fill(s, 0, 0, SCREEN_W, PLAY_TOP, C_BLACK);
}

void render_strip(const game_t *g, int y0, int h, uint16_t *out)
{
    strip_t s = { out, y0, h };
    render_screen(&s, g);
}

uint32_t render_frame_hash(const game_t *g)
{
    uint16_t buf[SCREEN_W * HASH_STRIP];
    uint32_t hash = 2166136261u;
    for (int y = 0; y < SCREEN_H; y += HASH_STRIP) {
        render_strip(g, y, HASH_STRIP, buf);
        for (int i = 0; i < SCREEN_W * HASH_STRIP; i++) {
            hash = (hash ^ (buf[i] & 0xFF)) * 16777619u;
            hash = (hash ^ (buf[i] >> 8)) * 16777619u;
        }
    }
    return hash;
}

int render_palette(uint16_t *out, int max)
{
    static const uint16_t EXTRA[] = {
        BG_CAVE, BG_MINE, BG_LAVA,
        RGB(217, 160, 102), EDGE_MINE, RGB(255, 138, 30),
        C_BLACK, C_WHITE, C_GREY, C_DIM, C_PANEL, C_EDGE, C_CYAN, C_YELLOW, C_RED, C_LIME,
    };
    int n = 0;
    for (int i = 0; i < 16 && n < max; i++)
        out[n++] = g_palette[i];
    for (unsigned i = 0; i < sizeof EXTRA / sizeof EXTRA[0] && n < max; i++) {
        int seen = 0;
        for (int k = 0; k < n; k++)
            seen |= out[k] == EXTRA[i];
        if (!seen)
            out[n++] = EXTRA[i];
    }
    return n;
}
