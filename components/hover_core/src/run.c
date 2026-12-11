/* run.c - one flight: steering, scrolling, collisions, shield, score. */
#include "run.h"

#define PLAY_BOTTOM   (PLAY_TOP + PLAY_H)
#define PICKUP_SLACK  3          /* batteries are easier to grab than to hit */
#define BATTERY_W     8
#define BATTERY_H     10

void run_init(run_t *r, uint32_t seed)
{
    *r = (run_t){ 0 };
    cave_init(&r->cave, seed);
    cave_fill(&r->cave, SCREEN_PX / COL_W + 1);
    r->y = FX(PLAY_TOP + PLAY_H / 2 - DRONE_H / 2);
}

int run_metres(const run_t *r) { return (int)(r->scroll / FX_ONE / PX_PER_M); }

uint32_t run_score(const run_t *r)
{
    return (uint32_t)run_metres(r) + (uint32_t)BATTERY_POINTS * r->batteries;
}

fx_t run_speed(const run_t *r)
{
    int m = run_metres(r);
    if (m >= RAMP_M)
        return SPEED_MAX;
    return SPEED_START + (SPEED_MAX - SPEED_START) * m / RAMP_M;
}

int run_drone_col(const run_t *r)
{
    return (int)((r->scroll / FX_ONE + DRONE_X + DRONE_W / 2) / COL_W);
}

static fx_t clampfx(fx_t v, fx_t lo, fx_t hi) { return v < lo ? lo : v > hi ? hi : v; }

static void steer(run_t *r, fx_t target)
{
    target = clampfx(target, FX(PLAY_TOP), FX(PLAY_BOTTOM - DRONE_H));
    r->vy = clampfx((target - r->y) / STEER_DIV, -DRONE_VMAX, DRONE_VMAX);
    r->y = clampfx(r->y + r->vy, FX(PLAY_TOP), FX(PLAY_BOTTOM - DRONE_H));
}

void run_hover(run_t *r, fx_t target_y) { steer(r, target_y); }

static uint16_t shield_step(run_t *r, int pressed)
{
    uint16_t ev = 0;
    if (r->shield > 0) {
        if (--r->shield == 0)
            r->recharge = SHIELD_RECHARGE;
    } else if (r->recharge > 0) {
        if (--r->recharge == 0)
            ev |= EV_READY;
    }
    if (pressed && r->shield == 0 && r->recharge == 0) {
        r->shield = SHIELD_TICKS;
        ev |= EV_SHIELD;
    }
    return ev;
}

/* Columns the drone covers: [*c0, *c1]. */
static void drone_cols(const run_t *r, int32_t *c0, int32_t *c1)
{
    int32_t x = (int32_t)(r->scroll / FX_ONE) + DRONE_X;
    *c0 = x / COL_W;
    *c1 = (x + DRONE_W - 1) / COL_W;
}

static uint16_t hit_walls(run_t *r, int32_t c0, int32_t c1)
{
    int top = PLAY_TOP, bottom = PLAY_BOTTOM;
    for (int32_t c = c0; c <= c1; c++) {
        const column_t *k = cave_col(&r->cave, c);
        if (k->ceil > top) top = k->ceil;
        if (k->floor < bottom) bottom = k->floor;
    }
    int y = FX_TO_PX(r->y);
    if (y >= top && y + DRONE_H <= bottom)
        return 0;
    if (!r->shield)
        return EV_CRASH;
    r->y = clampfx(r->y, FX(top), FX(bottom - DRONE_H));   /* shield slides along */
    return 0;
}

static uint16_t hit_obstacles(run_t *r, int32_t c0, int32_t c1)
{
    uint16_t ev = 0;
    int y = FX_TO_PX(r->y);
    for (int i = 0; i < CAVE_OBS; i++) {
        obstacle_t *o = &r->cave.obs[i];
        if (!o->alive || o->col < c0 || o->col > c1)
            continue;
        int top, bottom;
        cave_ob_span(o, r->tick, &top, &bottom);
        if (y + DRONE_H <= top || y >= bottom)
            continue;
        if (!r->shield)
            return EV_CRASH;
        o->alive = 0;
        ev |= EV_SMASH;
    }
    return ev;
}

static uint16_t grab_batteries(run_t *r)
{
    int32_t x = (int32_t)(r->scroll / FX_ONE) + DRONE_X;
    int y = FX_TO_PX(r->y);
    uint16_t ev = 0;
    for (int i = 0; i < CAVE_BATS; i++) {
        battery_t *b = &r->cave.bats[i];
        if (b->taken)
            continue;
        int32_t bx = b->col * COL_W;
        int by = b->y - BATTERY_H / 2;
        if (bx + BATTERY_W + PICKUP_SLACK <= x || bx - PICKUP_SLACK >= x + DRONE_W ||
            by + BATTERY_H + PICKUP_SLACK <= y || by - PICKUP_SLACK >= y + DRONE_H)
            continue;
        b->taken = 1;
        r->batteries++;
        ev |= EV_BATTERY;
    }
    return ev;
}

uint16_t run_step(run_t *r, fx_t target_y, int shield_pressed)
{
    if (r->crashed)
        return 0;
    r->tick++;
    r->scroll += run_speed(r);
    cave_fill(&r->cave, (int32_t)(r->scroll / FX_ONE + SCREEN_PX) / COL_W + 1);
    steer(r, target_y);
    uint16_t ev = shield_step(r, shield_pressed);
    int32_t c0, c1;
    drone_cols(r, &c0, &c1);
    ev |= hit_walls(r, c0, c1);
    if (!(ev & EV_CRASH))
        ev |= hit_obstacles(r, c0, c1);
    if (ev & EV_CRASH) {
        r->crashed = 1;
        return ev;
    }
    return ev | grab_batteries(r);
}
