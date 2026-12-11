/* save.h - scores and settings, stored on the board (NVS) between power-offs.
 *
 * Byte layout (little-endian), SAVE_BYTES long:
 *   "HRSV" | version u16 | best u32 | top[5] u32 | sound_on u8 | hum_on u8 |
 *   brightness u8 | calib near i16 | calib far i16 | CRC32 of everything before
 * Anything that doesn't check out (blank flash, other version, bad CRC)
 * decodes to the defaults; a bad calibration alone falls back to the default
 * calibration and keeps the rest. */
#ifndef SAVE_H
#define SAVE_H

#include <stddef.h>
#include <stdint.h>
#include "hand.h"

#define SAVE_TOP      5
#define SAVE_VERSION  1
#define SAVE_BYTES    (4 + 2 + 4 + 4 * SAVE_TOP + 3 + 4 + 4)
#define SAVE_BRIGHT_MAX 4

typedef struct {
    uint32_t best;
    uint32_t top[SAVE_TOP];   /* highest first, 0 = empty */
    uint8_t sound_on;
    uint8_t hum_on;
    uint8_t brightness;       /* 0-4 */
    calib_t calib;
} save_t;

void save_defaults(save_t *s);
void save_encode(const save_t *s, uint8_t out[SAVE_BYTES]);
int save_decode(const uint8_t *buf, size_t len, save_t *out);   /* 1 = ok */
int save_record(save_t *s, uint32_t score);    /* rank 0-4 in the top five, or -1 */
uint32_t save_crc32(const uint8_t *data, size_t len);

#endif /* SAVE_H */
