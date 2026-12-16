#define CLOVE_SUITE_NAME RngTest
#include "clove-unit.h"
#include "rng.h"

CLOVE_TEST(SameSeedGivesSameSequence) {
    rng_t first;
    rng_t second;
    rng_seed(&first, 1945);
    rng_seed(&second, 1945);

    for (int i = 0; i < 100; i++) {
        CLOVE_UINT_EQ(rng_next(&first), rng_next(&second));
    }
}

CLOVE_TEST(DifferentSeedsGiveDifferentSequences) {
    rng_t first;
    rng_t second;
    rng_seed(&first, 1);
    rng_seed(&second, 2);
    CLOVE_UINT_NE(rng_next(&first), rng_next(&second));
}

CLOVE_TEST(ZeroSeedStillProducesNumbers) {
    // xorshift con stato 0 restituirebbe sempre 0: rng_seed lo evita
    rng_t rng;
    rng_seed(&rng, 0);
    CLOVE_UINT_NE(0, rng_next(&rng));
}

CLOVE_TEST(IntStaysInInclusiveRange) {
    rng_t rng;
    rng_seed(&rng, 42);
    bool seen_min = false;
    bool seen_max = false;

    for (int i = 0; i < 1000; i++) {
        int value = rng_int(&rng, 1, 3);
        CLOVE_IS_TRUE(value >= 1 && value <= 3);
        if (value == 1) seen_min = true;
        if (value == 3) seen_max = true;
    }
    CLOVE_IS_TRUE(seen_min);
    CLOVE_IS_TRUE(seen_max);
}

CLOVE_TEST(FloatStaysInRange) {
    rng_t rng;
    rng_seed(&rng, 7);
    for (int i = 0; i < 1000; i++) {
        float value = rng_float(&rng, -2.0f, 5.0f);
        CLOVE_IS_TRUE(value >= -2.0f && value < 5.0f);
    }
}

CLOVE_TEST(ChanceExtremes) {
    rng_t rng;
    rng_seed(&rng, 99);
    for (int i = 0; i < 100; i++) {
        CLOVE_IS_FALSE(rng_chance(&rng, 0.0f));
        CLOVE_IS_TRUE(rng_chance(&rng, 1.0f));
    }
}
