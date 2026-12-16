#include "rng.h"

void rng_seed(rng_t* rng, unsigned int seed) {
    // xorshift non funziona con stato 0 (resterebbe 0 per sempre)
    rng->state = seed != 0 ? seed : 0x1945BEEFu;
}

unsigned int rng_next(rng_t* rng) {
    // xorshift32 (George Marsaglia): tre shift e tre xor, velocissimo
    unsigned int x = rng->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng->state = x;
    return x;
}

int rng_int(rng_t* rng, int min, int max) {
    if (max <= min) return min;
    unsigned int range = (unsigned int)(max - min) + 1u;
    return min + (int)(rng_next(rng) % range);
}

float rng_float(rng_t* rng, float min, float max) {
    // 24 bit casuali -> numero in [0, 1)
    float unit = (float)(rng_next(rng) >> 8) / 16777216.0f;
    return min + unit * (max - min);
}

bool rng_chance(rng_t* rng, float probability) {
    return rng_float(rng, 0.0f, 1.0f) < probability;
}
