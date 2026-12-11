/* rng.c - xorshift32 (Marsaglia). */
#include "rng.h"

#define RNG_ZERO_SEED 0x9E3779B9u   /* xorshift must never hold 0 */

void rng_seed(rng_t *r, uint32_t seed)
{
    r->s = seed ? seed : RNG_ZERO_SEED;
}

uint32_t rng_next(rng_t *r)
{
    uint32_t x = r->s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    r->s = x;
    return x;
}

int rng_range(rng_t *r, int lo, int hi)
{
    uint32_t span = (uint32_t)(hi - lo) + 1u;
    return lo + (int)(rng_next(r) % span);
}
