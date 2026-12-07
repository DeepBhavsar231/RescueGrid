/* rng.h - small seeded pseudo-random generator (xorshift64*). Same seed => same sequence, on every machine. */
#ifndef RNG_H
#define RNG_H
typedef struct { unsigned long long s; } Rng;
void   rng_seed(Rng *r, unsigned long long seed);
unsigned long long rng_next(Rng *r);
double rng_double(Rng *r);              /* uniform in [0,1) */
int    rng_range(Rng *r, int lo, int hi); /* uniform integer in [lo,hi] inclusive */
#endif
