#ifndef RNG_H
#define RNG_H

#include <stdbool.h>

/*
 * Generatore di numeri casuali (xorshift32).
 * Perche' non GetRandomValue() di raylib? Perche' cosi':
 *  - la logica di gioco non dipende da raylib (e i test non aprono finestre)
 *  - con lo stesso seme otteniamo SEMPRE la stessa sequenza: i test sono ripetibili
 */
typedef struct rng {
    unsigned int state;
} rng_t;

void         rng_seed(rng_t* rng, unsigned int seed);
unsigned int rng_next(rng_t* rng);
int          rng_int(rng_t* rng, int min, int max);
float        rng_float(rng_t* rng, float min, float max);
bool         rng_chance(rng_t* rng, float probability);

#endif
