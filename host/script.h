/* script.h - hand scripts for the laptop player, one step per line:
 *
 *   <ticks> <hand> [flags]
 *
 *   60 200      hand 200 mm above the sonar for 60 ticks (60 ticks = 1 second)
 *   30 -        no hand for 30 ticks
 *   8 200 S     a swipe over the light sensor during these ticks
 *   1 - B       BOOT pressed; M = the motion sensor sees someone
 *   # ...       comment (also allowed after a step)
 */
#ifndef SCRIPT_H
#define SCRIPT_H

#include <stdint.h>

enum { SC_SWIPE = 1, SC_MOTION = 2, SC_BOOT = 4 };

typedef struct {
    uint16_t ticks;
    int16_t mm;          /* -1 = no hand */
    uint8_t flags;
} step_t;

int script_parse(const char *text, step_t *out, int max);   /* count, or -1 */
int script_load(const char *path, step_t *out, int max);     /* count, or -1 */
int script_error_line(void);                                 /* after a -1 */
int script_total_ticks(const step_t *steps, int n);
const step_t *script_step_at(const step_t *steps, int n, int tick);  /* NULL past the end */

#endif /* SCRIPT_H */
