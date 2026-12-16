#define CLOVE_SUITE_NAME PoolTest
#include "clove-unit.h"
#include "pool.h"

typedef struct thing {
    int   value;
    float speed;
} thing_t;

static pool_t pool;

CLOVE_SUITE_SETUP() {
    pool_init(&pool, sizeof(thing_t), 4);
}

CLOVE_SUITE_TEARDOWN() {
    pool_destroy(&pool);
}

CLOVE_TEST(InitReservesCapacityWithNothingAlive) {
    CLOVE_SIZET_EQ(4, pool_capacity(&pool));
    CLOVE_SIZET_EQ(0, pool_alive_count(&pool));
    for (size_t i = 0; i < 4; i++) {
        CLOVE_IS_FALSE(pool_is_alive(&pool, i));
    }
}

CLOVE_TEST(InitWithZeroCapacityFails) {
    pool_t empty;
    CLOVE_IS_FALSE(pool_init(&empty, sizeof(thing_t), 0));
    pool_destroy(&empty);
}

CLOVE_TEST(FirstSpawnUsesSlotZero) {
    thing_t* thing = pool_spawn(&pool);
    CLOVE_PTR_EQ(pool_get(&pool, 0), thing);
    CLOVE_IS_TRUE(pool_is_alive(&pool, 0));
    CLOVE_SIZET_EQ(1, pool_alive_count(&pool));
}

CLOVE_TEST(SpawnWhenFullReturnsNull) {
    for (int i = 0; i < 4; i++) {
        CLOVE_NOT_NULL(pool_spawn(&pool));
    }
    CLOVE_NULL(pool_spawn(&pool));
    CLOVE_SIZET_EQ(4, pool_alive_count(&pool));
}

CLOVE_TEST(DespawnedSlotIsReused) {
    for (int i = 0; i < 4; i++) {
        pool_spawn(&pool);
    }
    pool_despawn(&pool, 2);
    CLOVE_IS_FALSE(pool_is_alive(&pool, 2));

    thing_t* reused = pool_spawn(&pool);
    CLOVE_PTR_EQ(pool_get(&pool, 2), reused);
}

CLOVE_TEST(SpawnedItemIsZeroed) {
    thing_t* thing = pool_spawn(&pool);
    thing->value = 99;
    thing->speed = 3.5f;
    pool_despawn(&pool, 0);

    thing_t* again = pool_spawn(&pool);
    CLOVE_INT_EQ(0, again->value);
    CLOVE_FLOAT_EQ(0.0f, again->speed);
}

CLOVE_TEST(DoubleDespawnIsIgnored) {
    pool_spawn(&pool);
    pool_spawn(&pool);
    pool_despawn(&pool, 0);
    pool_despawn(&pool, 0);

    CLOVE_SIZET_EQ(1, pool_alive_count(&pool));
    CLOVE_NOT_NULL(pool_spawn(&pool));
    CLOVE_NOT_NULL(pool_spawn(&pool));
    CLOVE_NOT_NULL(pool_spawn(&pool));
    CLOVE_NULL(pool_spawn(&pool));
}

CLOVE_TEST(ClearKillsEverything) {
    pool_spawn(&pool);
    pool_spawn(&pool);
    pool_clear(&pool);

    CLOVE_SIZET_EQ(0, pool_alive_count(&pool));
    CLOVE_PTR_EQ(pool_get(&pool, 0), pool_spawn(&pool));
}

CLOVE_TEST(OutOfRangeIndexIsSafe) {
    CLOVE_IS_FALSE(pool_is_alive(&pool, 100));
    CLOVE_NULL(pool_get(&pool, 100));
    pool_despawn(&pool, 100);
    CLOVE_SIZET_EQ(0, pool_alive_count(&pool));
}
