#include "rng.h"
void rng_seed(Rng *r, unsigned long long seed) {
    /* splitmix64 step so that seeds 0,1,2,... give very different starting states */
    unsigned long long z = seed + 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    r->s = z ^ (z >> 31);
    if (r->s == 0) r->s = 0x2545F4914F6CDD1Dull;
}
unsigned long long rng_next(Rng *r) {
    unsigned long long x = r->s;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    r->s = x;
    return x * 0x2545F4914F6CDD1Dull;
}
double rng_double(Rng *r) { return (double)(rng_next(r) >> 11) / 9007199254740992.0; }
int rng_range(Rng *r, int lo, int hi) { return lo + (int)(rng_next(r) % (unsigned long long)(hi - lo + 1)); }
