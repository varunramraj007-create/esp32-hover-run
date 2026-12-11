/* save.c - encode/decode save data with an explicit byte layout and CRC32. */
#include <string.h>
#include "save.h"
#include "tuning.h"

static const uint8_t MAGIC[4] = { 'H', 'R', 'S', 'V' };

uint32_t save_crc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int32_t)(crc & 1));
    }
    return ~crc;
}

static void put_u16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint16_t get_u16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static void put_u32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++)
        p[i] = (uint8_t)(v >> (8 * i));
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

void save_defaults(save_t *s)
{
    memset(s, 0, sizeof *s);
    s->sound_on = 1;
    s->hum_on = 0;
    s->brightness = 3;
    s->calib = (calib_t){ CAL_NEAR_MM, CAL_FAR_MM };
}

void save_encode(const save_t *s, uint8_t out[SAVE_BYTES])
{
    uint8_t *p = out;
    memcpy(p, MAGIC, 4);                p += 4;
    put_u16(p, SAVE_VERSION);           p += 2;
    put_u32(p, s->best);                p += 4;
    for (int i = 0; i < SAVE_TOP; i++, p += 4)
        put_u32(p, s->top[i]);
    *p++ = s->sound_on;
    *p++ = s->hum_on;
    *p++ = s->brightness;
    put_u16(p, (uint16_t)s->calib.near_mm);  p += 2;
    put_u16(p, (uint16_t)s->calib.far_mm);   p += 2;
    put_u32(p, save_crc32(out, (size_t)(p - out)));
}

static void sort_top(save_t *s)
{
    for (int i = 1; i < SAVE_TOP; i++)
        for (int j = i; j > 0 && s->top[j] > s->top[j - 1]; j--) {
            uint32_t t = s->top[j];
            s->top[j] = s->top[j - 1];
            s->top[j - 1] = t;
        }
    if (s->top[0] > s->best)
        s->best = s->top[0];
}

int save_decode(const uint8_t *buf, size_t len, save_t *out)
{
    save_defaults(out);
    if (buf == NULL || len < SAVE_BYTES || memcmp(buf, MAGIC, 4) != 0 ||
        get_u16(buf + 4) != SAVE_VERSION ||
        get_u32(buf + SAVE_BYTES - 4) != save_crc32(buf, SAVE_BYTES - 4))
        return 0;
    const uint8_t *p = buf + 6;
    save_t s;
    s.best = get_u32(p);                p += 4;
    for (int i = 0; i < SAVE_TOP; i++, p += 4)
        s.top[i] = get_u32(p);
    s.sound_on = p[0] ? 1 : 0;
    s.hum_on = p[1] ? 1 : 0;
    s.brightness = p[2] > SAVE_BRIGHT_MAX ? SAVE_BRIGHT_MAX : p[2];
    p += 3;
    s.calib = calib_or_default((calib_t){ (int16_t)get_u16(p), (int16_t)get_u16(p + 2) });
    sort_top(&s);
    *out = s;
    return 1;
}

int save_record(save_t *s, uint32_t score)
{
    if (score > s->best)
        s->best = score;
    int rank = 0;
    while (rank < SAVE_TOP && s->top[rank] >= score)
        rank++;
    if (score == 0 || rank == SAVE_TOP)
        return -1;
    for (int i = SAVE_TOP - 1; i > rank; i--)
        s->top[i] = s->top[i - 1];
    s->top[rank] = score;
    return rank;
}
