/* render.h - draws any screen of the game, one horizontal strip at a time.
 *
 * Both the ESP32 (strips sent over SPI with DMA) and the laptop (strips
 * written into a window, PNG or GIF frame) call render_strip; the output
 * is identical whatever the strip height, which the tests check. */
#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>
#include "game.h"

/* Writes 240*h RGB565 pixels (native byte order) for screen rows y0..y0+h-1. */
void render_strip(const game_t *g, int y0, int h, uint16_t *out);

/* FNV-1a over a full-frame render, for golden tests and determinism. */
uint32_t render_frame_hash(const game_t *g);

/* Every colour render_strip can produce (the sprite palette first), for the
 * laptop GIF writer. Returns the count, at most max. */
int render_palette(uint16_t *out, int max);

#endif /* RENDER_H */
