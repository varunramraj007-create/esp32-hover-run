/* rng.h - xorshift32: small, fast, identical on every platform. */
#ifndef RNG_H
#define RNG_H

#include <stdint.h>

typedef struct { uint32_t s; } rng_t;

void rng_seed(rng_t *r, uint32_t seed);        /* seed 0 is replaced */
uint32_t rng_next(rng_t *r);
int rng_range(rng_t *r, int lo, int hi);       /* inclusive */

#endif /* RNG_H */
