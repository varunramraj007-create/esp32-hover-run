/* cave.c - endless cave generator built around a safe path.
 *
 * Each column: the path centre walks toward a random target (at most
 * PATH_STEP_MAX px per column), the walls sit gap/2 either side plus a
 * little roughness away from the path, and obstacles only ever fill the
 * space between a wall and path +- PASS_HALF. */
#include "cave.h"

#define WALL_MIN      6       /* thinnest wall, px */
#define ROUGH_MAX     3       /* walls step back from the path by up to this */
#define START_COLS    12      /* flat, straight entrance */
#define PLAY_BOTTOM   (PLAY_TOP + PLAY_H)
#define CRYSTAL_MIN   10      /* shortest crystal worth placing */

_Static_assert(GAP_MIN / 2 - PASS_HALF >= CRYSTAL_MIN && GAP_MIN / 2 - PASS_HALF >= OB_SIZE,
               "narrowest cave must still fit a crystal or bubble beside the path");

int cave_metres(int32_t col)
{
    return (int)((int64_t)col * COL_W / PX_PER_M);
}

int cave_zone(int32_t col)
{
    int m = cave_metres(col);
    return m >= ZONE_LAVA_M ? 2 : m >= ZONE_CRYSTAL_M ? 1 : 0;
}

static int ramp(int32_t col, int from, int to)
{
    int m = cave_metres(col);
    if (m >= RAMP_M)
        return to;
    if (m < 0)
        m = 0;
    return from + (to - from) * m / RAMP_M;
}

int cave_gap_at(int32_t col) { return ramp(col, GAP_START, GAP_MIN); }

int cave_bubble_y(const obstacle_t *o, uint32_t tick)
{
    uint32_t t = (tick + o->phase) % 120u;
    int tri = t < 60 ? (int)t : 120 - (int)t;
    return o->y0 + (o->y1 - o->y0) * tri / 60;
}

void cave_ob_span(const obstacle_t *o, uint32_t tick, int *top, int *bottom)
{
    if (o->kind == OB_BUBBLE) {
        *top = cave_bubble_y(o, tick);
        *bottom = *top + OB_SIZE;
    } else {
        *top = o->y0;
        *bottom = o->y1;
    }
}

void cave_init(cave_t *c, uint32_t seed)
{
    *c = (cave_t){ 0 };
    rng_seed(&c->rng, seed);
    c->path_target = PLAY_TOP + PLAY_H / 2;
    c->path_hold = START_COLS;
    c->next_ob_col = (int32_t)ZONE_CRYSTAL_M * PX_PER_M / COL_W;
    c->next_bat_col = START_COLS + rng_range(&c->rng, 8, 20);
    for (int i = 0; i < CAVE_BATS; i++)
        c->bats[i] = (battery_t){ -1, 0, 1 };
}

const column_t *cave_col(const cave_t *c, int32_t col)
{
    if (col < 0 || col >= c->next_col || col < c->next_col - CAVE_COLS)
        return 0;
    return &c->cols[col % CAVE_COLS];
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void path_limits(int gap, int *lo, int *hi)
{
    *lo = PLAY_TOP + WALL_MIN + ROUGH_MAX + gap / 2;
    *hi = PLAY_BOTTOM - WALL_MIN - ROUGH_MAX - gap / 2;
}

static column_t make_column(cave_t *c, int32_t col, int prev_path)
{
    int gap = cave_gap_at(col), lo, hi;
    path_limits(gap, &lo, &hi);
    if (c->path_hold-- <= 0) {
        c->path_target = (int16_t)rng_range(&c->rng, lo, hi);
        c->path_hold = (int16_t)rng_range(&c->rng, 8, 24);
    }
    int step = ramp(col, 2, PATH_STEP_MAX);
    int path = prev_path + clampi(c->path_target - prev_path, -step, step);
    path = clampi(path, lo, hi);
    column_t k;
    k.path = (int16_t)path;
    k.ceil = (int16_t)(path - gap / 2 - rng_range(&c->rng, 0, ROUGH_MAX));
    k.floor = (int16_t)(path + (gap - gap / 2) + rng_range(&c->rng, 0, ROUGH_MAX));
    return k;
}

static void add_crystal(cave_t *c, obstacle_t *o, const column_t *k)
{
    int below = k->floor - (k->path + PASS_HALF);
    int above = (k->path - PASS_HALF) - k->ceil;
    int up = rng_range(&c->rng, 0, 1);
    if (up ? below < CRYSTAL_MIN : above < CRYSTAL_MIN)
        up = !up;
    if (up) {
        o->kind = OB_CRYSTAL_UP;
        o->y0 = (int16_t)rng_range(&c->rng, k->path + PASS_HALF, k->floor - CRYSTAL_MIN);
        o->y1 = k->floor;
    } else {
        o->kind = OB_CRYSTAL_DOWN;
        o->y0 = k->ceil;
        o->y1 = (int16_t)rng_range(&c->rng, k->ceil + CRYSTAL_MIN, k->path - PASS_HALF);
    }
}

static void add_bubble(cave_t *c, obstacle_t *o, const column_t *k)
{
    o->kind = OB_BUBBLE;
    o->phase = (uint8_t)rng_range(&c->rng, 0, 119);
    if (rng_range(&c->rng, 0, 1)) {           /* under the path */
        o->y0 = (int16_t)(k->path + PASS_HALF);
        o->y1 = (int16_t)(k->floor - OB_SIZE);
    } else {                                  /* over the path */
        o->y0 = k->ceil;
        o->y1 = (int16_t)(k->path - PASS_HALF - OB_SIZE);
    }
}

static void place_items(cave_t *c, int32_t col, const column_t *k)
{
    int zone = cave_zone(col);
    if (zone >= 1 && col >= c->next_ob_col) {
        obstacle_t *o = &c->obs[c->ob_slot];
        c->ob_slot = (uint8_t)((c->ob_slot + 1) % CAVE_OBS);
        *o = (obstacle_t){ .col = col, .alive = 1 };
        if (zone == 2 && rng_range(&c->rng, 0, 1))
            add_bubble(c, o, k);
        else
            add_crystal(c, o, k);
        c->next_ob_col = col + rng_range(&c->rng, 6, 12);
    }
    if (col >= c->next_bat_col) {
        battery_t *b = &c->bats[c->bat_slot];
        c->bat_slot = (uint8_t)((c->bat_slot + 1) % CAVE_BATS);
        *b = (battery_t){ col, (int16_t)(k->path + rng_range(&c->rng, -10, 10)), 0 };
        c->next_bat_col = col + rng_range(&c->rng, 20, 40);
    }
}

void cave_fill(cave_t *c, int32_t upto_col)
{
    while (c->next_col <= upto_col) {
        int32_t col = c->next_col;
        int prev = col > 0 ? c->cols[(col - 1) % CAVE_COLS].path : PLAY_TOP + PLAY_H / 2;
        column_t k = make_column(c, col, prev);
        c->cols[col % CAVE_COLS] = k;
        c->next_col++;
        place_items(c, col, &k);
    }
}
