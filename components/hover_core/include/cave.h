/* cave.h - endless cave generator. Every column keeps a safe path open:
 * walls stay at least GAP_MIN apart, the path centre moves at most
 * PATH_STEP_MAX px per column, and no obstacle comes within PASS_HALF
 * of the path centre. Coordinates are screen pixels. */
#ifndef CAVE_H
#define CAVE_H

#include <stdint.h>
#include "rng.h"
#include "tuning.h"

#define CAVE_OBS   16
#define CAVE_BATS  8
#define OB_SIZE    8        /* obstacles are one column wide; bubbles 8x8 */

typedef struct { int16_t ceil, floor, path; } column_t;   /* ceil = bottom edge of
                                                              the ceiling, floor = top edge */
enum { OB_CRYSTAL_UP, OB_CRYSTAL_DOWN, OB_BUBBLE };

typedef struct {
    int32_t col;
    int16_t y0, y1;         /* crystal: covers y0..y1-1; bubble: top moves y0..y1 */
    uint8_t kind, alive, phase;
} obstacle_t;

typedef struct { int32_t col; int16_t y; uint8_t taken; } battery_t;  /* y = centre */

typedef struct {
    column_t cols[CAVE_COLS];
    obstacle_t obs[CAVE_OBS];
    battery_t bats[CAVE_BATS];
    int32_t next_col;
    int32_t next_ob_col, next_bat_col;
    int16_t path_target, path_hold;
    uint8_t ob_slot, bat_slot;
    rng_t rng;
} cave_t;

void cave_init(cave_t *c, uint32_t seed);
void cave_fill(cave_t *c, int32_t upto_col);          /* generate up to and including */
const column_t *cave_col(const cave_t *c, int32_t col); /* NULL outside the ring */
int cave_zone(int32_t col);                           /* 0 cave, 1 crystal mine, 2 lava */
int cave_metres(int32_t col);
int cave_gap_at(int32_t col);
int cave_bubble_y(const obstacle_t *o, uint32_t tick);
/* Vertical extent [*top, *bottom) of an obstacle at a given tick. */
void cave_ob_span(const obstacle_t *o, uint32_t tick, int *top, int *bottom);

#endif /* CAVE_H */
