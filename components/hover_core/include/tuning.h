/* tuning.h - every gameplay number in one place (values from docs/plan.md). */
#ifndef TUNING_H
#define TUNING_H

#include "fx.h"

#define TICK_HZ            60
#define SCREEN_PX          240
#define PLAY_TOP           16           /* HUD above this */
#define PLAY_H             224

/* Cave */
#define COL_W              8            /* px per cave column */
#define CAVE_COLS          64           /* ring size (> 240 / 8 + margin) */
#define SPEED_START        24           /* fx/tick = 90 px/s */
#define SPEED_MAX          48           /* fx/tick = 180 px/s */
#define RAMP_M             1000         /* metres to reach max speed / min gap */
#define GAP_START          150
#define GAP_MIN            90
#define PATH_STEP_MAX      5            /* safe path centre change per column, px */
#define PASS_HALF          28           /* obstacles never inside path +- this */
#define ZONE_CRYSTAL_M     300
#define ZONE_LAVA_M        700
#define PX_PER_M           16

/* Drone */
#define DRONE_X            48
#define DRONE_W            16
#define DRONE_H            10
#define DRONE_VMAX         64           /* fx/tick = 4 px/tick */
#define STEER_DIV          4            /* vy = (target - y) / 4, capped */
#define SHIELD_TICKS       90
#define SHIELD_RECHARGE    360
#define BATTERY_POINTS     25

/* Hand (sonar) */
#define HAND_MIN_MM        20
#define HAND_MAX_MM        600
#define HAND_LOST_TICKS    90
#define CAL_NEAR_MM        50
#define CAL_FAR_MM         350
#define CAL_MIN_SPAN       100

/* Screens */
#define TITLE_HOLD         60
#define DWELL_TICKS        72
#define RESULTS_MIN        120
#define RESULTS_TIMEOUT    600
#define DEMO_IDLE          5400
#define COUNTDOWN_TICKS    180
#define HAND_BACK_TICKS    10
#define BOOT_TICKS         90           /* boot screen, 1.5 s */
#define AWAY_TICKS         15           /* menus: hand gone this long = it left */
#define HAND_GONE_QUIT     1800         /* 30 s of "Show your hand" ends the run */
#define CAL_HOLD_TICKS     90           /* calibrate: hold still 1.5 s */
#define CAL_STEADY_MM      10
#define CRASH_SHOW_TICKS   40           /* explosion before the results panel */

/* Swipe (LDR) */
#define SWIPE_ARM_PCT      90
#define SWIPE_DROP_PCT     70
#define SWIPE_RECOVER_PCT  85
#define SWIPE_FAST         12
#define SWIPE_RECOVER_MAX  45
#define SWIPE_COOLDOWN     20
#define SWIPE_MIN_BASE     200

/* Fairness: following the path at top speed needs at most
 * PATH_STEP_MAX px per COL_W px of scroll; keep that under 60% of the cap. */
_Static_assert(PATH_STEP_MAX * SPEED_MAX * 10 <= COL_W * DRONE_VMAX * 6,
               "safe path too steep for the drone at top speed");
_Static_assert(GAP_MIN > 2 * PASS_HALF, "gap must hold the safe passage");

#endif /* TUNING_H */
