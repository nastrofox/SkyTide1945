#define CLOVE_SUITE_NAME LevelTest
#include "clove-unit.h"
#include "config.h"
#include "level.h"

static level_t level;
static rng_t rng;

CLOVE_SUITE_SETUP() {
    rng_seed(&rng, 1945);
    level_init(&level, &rng);
}

CLOVE_SUITE_TEARDOWN() {
    level_destroy(&level);
}

CLOVE_TEST(FirstCallPreparesAWave) {
    spawn_event_t event;
    CLOVE_IS_FALSE(level_pop_due_spawn(&level, &rng, &event));
    CLOVE_IS_FALSE(aiv_list_is_empty(&level.wave_queue));
    CLOVE_INT_EQ(1, level.waves_generated);
}

CLOVE_TEST(EnemiesSpawnInTimeOrder) {
    spawn_event_t event;
    float last_time = -1.0f;
    int spawned = 0;

    for (int frame = 0; frame < 60 * 20; frame++) {
        level_advance_waves(&level, 1.0f / 60.0f);
        while (level_pop_due_spawn(&level, &rng, &event)) {
            CLOVE_FLOAT_GTE(event.time, last_time);
            CLOVE_FLOAT_LTE(event.time, level.wave_clock);
            CLOVE_FLOAT_GTE(event.x, 0.0f);
            CLOVE_FLOAT_LTE(event.x, (float)PLAY_WIDTH);
            last_time = event.time;
            spawned++;
        }
    }
    CLOVE_INT_GT(spawned, 10);
    CLOVE_INT_GT(level.waves_generated, 3);
}

CLOVE_TEST(DisabledWavesSpawnNothing) {
    level.waves_enabled = false;
    level_advance_waves(&level, 10.0f);

    spawn_event_t event;
    CLOVE_IS_FALSE(level_pop_due_spawn(&level, &rng, &event));
    CLOVE_IS_TRUE(aiv_list_is_empty(&level.wave_queue));
}

CLOVE_TEST(BossIsDueAfterFirstTime) {
    CLOVE_IS_FALSE(level_boss_due(&level));
    level_advance_waves(&level, BOSS_FIRST_TIME);
    CLOVE_IS_TRUE(level_boss_due(&level));
}

CLOVE_TEST(NoNewWavesWhileBossIsDue) {
    level_advance_waves(&level, BOSS_FIRST_TIME);

    spawn_event_t event;
    level_pop_due_spawn(&level, &rng, &event);
    CLOVE_IS_TRUE(aiv_list_is_empty(&level.wave_queue));
}

CLOVE_TEST(DefeatedBossSchedulesTheNextOne) {
    level_advance_waves(&level, BOSS_FIRST_TIME);
    level_boss_defeated(&level);

    CLOVE_INT_EQ(1, level.bosses_defeated);
    CLOVE_IS_FALSE(level_boss_due(&level));
    level_advance_waves(&level, BOSS_INTERVAL);
    CLOVE_IS_TRUE(level_boss_due(&level));
}

CLOVE_TEST(DifficultyGrowsButHasALimit) {
    float start = level_speed_multiplier(&level);
    CLOVE_FLOAT_EQ(1.0f, start);

    level.waves_generated = 10;
    CLOVE_FLOAT_GT(level_speed_multiplier(&level), start);

    level.waves_generated = 1000;
    CLOVE_FLOAT_EQ_P(1.6f, level_speed_multiplier(&level), 3);
}

CLOVE_TEST(WaterScrollWrapsAround) {
    level_update_background(&level, &rng, 1.0f);
    CLOVE_FLOAT_EQ_P(28.0f, level.scroll_offset, 3);
}

CLOVE_TEST(IslandsComeBackFromTheTopAtRandomX) {
    level.islands[0].position.y = SCREEN_HEIGHT + 59.0f;
    level_update_background(&level, &rng, 0.1f);

    CLOVE_FLOAT_LT(level.islands[0].position.y, 0.0f);
    CLOVE_FLOAT_GTE(level.islands[0].position.x, 40.0f);
    CLOVE_FLOAT_LTE(level.islands[0].position.x, PLAY_WIDTH - 40.0f);
}

CLOVE_TEST(ResetEmptiesTheQueue) {
    spawn_event_t event;
    level_pop_due_spawn(&level, &rng, &event);
    CLOVE_IS_FALSE(aiv_list_is_empty(&level.wave_queue));

    level_reset(&level, &rng);
    CLOVE_IS_TRUE(aiv_list_is_empty(&level.wave_queue));
    CLOVE_FLOAT_EQ(0.0f, level.wave_clock);
    CLOVE_INT_EQ(0, level.waves_generated);
}
