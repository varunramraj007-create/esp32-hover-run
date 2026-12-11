/* render_internal.h - colours and helpers shared by render.c and render_menus.c. */
#ifndef RENDER_INTERNAL_H
#define RENDER_INTERNAL_H

#include "draw.h"
#include "game.h"

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define C_BLACK  RGB(0, 0, 0)
#define C_WHITE  RGB(244, 244, 244)
#define C_GREY   RGB(154, 163, 181)
#define C_DIM    RGB(74, 82, 104)
#define C_PANEL  RGB(16, 20, 36)
#define C_EDGE   RGB(58, 209, 230)
#define C_CYAN   RGB(58, 209, 230)
#define C_YELLOW RGB(255, 204, 51)
#define C_RED    RGB(232, 54, 79)
#define C_LIME   RGB(126, 224, 90)

void render_play(strip_t *s, const game_t *g, int hud);   /* cave, items, drone */
void render_screen(strip_t *s, const game_t *g);          /* menus, panels, prompts */

/* Small helpers (render_menus.c). */
char *render_utoa(uint32_t v, char *buf);                 /* returns buf */
void render_text_centre(strip_t *s, int y, const char *t, uint16_t c, int scale);
void render_text_shadow(strip_t *s, int x, int y, const char *t, uint16_t c, int scale);
void render_panel(strip_t *s, int x, int y, int w, int h);
void render_bar(strip_t *s, int x, int y, int w, int h, int part, int whole, uint16_t c);

#endif /* RENDER_INTERNAL_H */
