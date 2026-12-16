#define CLOVE_SUITE_NAME PlayerTest
#include <math.h>
#include "clove-unit.h"
#include "config.h"
#include "player.h"

static player_t player;
static const player_input_t NO_INPUT = { 0 };

CLOVE_SUITE_SETUP() {
    player_init(&player);
}

static void simulate(const player_input_t* input, float seconds) {
    int frames = (int)(seconds * 60.0f + 0.5f);
    for (int i = 0; i < frames; i++) {
        player_update(&player, input, 1.0f / 60.0f);
    }
}

CLOVE_TEST(StartsAliveWithFullEnergy) {
    CLOVE_INT_EQ(PLAYER_ALIVE, player.state);
    CLOVE_INT_EQ(PLAYER_START_LIVES, player.lives);
    CLOVE_INT_EQ(PLAYER_MAX_ENERGY, player.energy);
    CLOVE_INT_EQ(1, player.weapon_level);
    CLOVE_IS_TRUE(player_is_vulnerable(&player));
}

CLOVE_TEST(MovesWithInput) {
    player_input_t right = { .right = true };
    float start_x = player.position.x;

    simulate(&right, 0.5f);
    CLOVE_FLOAT_EQ_P(start_x + 130.0f, player.position.x, 1);
}

CLOVE_TEST(DiagonalIsNotFaster) {
    player_input_t diagonal = { .left = true, .up = true };
    Vector2 start = player.position;

    simulate(&diagonal, 0.1f);
    float dx = player.position.x - start.x;
    float dy = player.position.y - start.y;
    float distance = sqrtf(dx * dx + dy * dy);
    CLOVE_FLOAT_EQ_P(PLAYER_SPEED * 0.1f, distance, 1);
}

CLOVE_TEST(StaysInsideTheScreen) {
    player_input_t up_left = { .left = true, .up = true };
    simulate(&up_left, 10.0f);
    CLOVE_FLOAT_GTE(player.position.x, 0.0f);
    CLOVE_FLOAT_GTE(player.position.y, 0.0f);

    player_input_t down_right = { .right = true, .down = true };
    simulate(&down_right, 10.0f);
    CLOVE_FLOAT_LTE(player.position.x, (float)PLAY_WIDTH);
    CLOVE_FLOAT_LTE(player.position.y, (float)PLAY_HEIGHT);
}

CLOVE_TEST(DamageReducesEnergy) {
    CLOVE_IS_FALSE(player_damage(&player, 30));
    CLOVE_INT_EQ(70, player.energy);
    CLOVE_INT_EQ(PLAYER_ALIVE, player.state);
}

CLOVE_TEST(NoEnergyCostsALife) {
    CLOVE_IS_TRUE(player_damage(&player, PLAYER_MAX_ENERGY));
    CLOVE_INT_EQ(PLAYER_START_LIVES - 1, player.lives);
    CLOVE_INT_EQ(PLAYER_EXPLODING, player.state);
    CLOVE_IS_FALSE(player_is_visible(&player));
}

CLOVE_TEST(LosingALifeLowersTheWeapon) {
    player.weapon_level = 3;
    player_damage(&player, PLAYER_MAX_ENERGY);
    CLOVE_INT_EQ(2, player.weapon_level);
}

CLOVE_TEST(NoDamageWhileExploding) {
    player_damage(&player, PLAYER_MAX_ENERGY);
    CLOVE_IS_FALSE(player_damage(&player, PLAYER_MAX_ENERGY));
    CLOVE_INT_EQ(PLAYER_START_LIVES - 1, player.lives);
}

// Consegna: "When a life is lost, player control is disabled for 3 seconds"
CLOVE_TEST(ControlsAreDisabledForThreeSecondsAfterLosingALife) {
    player_damage(&player, PLAYER_MAX_ENERGY);
    simulate(&NO_INPUT, PLAYER_EXPLODE_TIME + 0.1f);
    CLOVE_INT_EQ(PLAYER_RESPAWNING, player.state);
    CLOVE_INT_EQ(PLAYER_MAX_ENERGY, player.energy);

    player_input_t left = { .left = true, .fire = true };
    simulate(&left, 2.5f);
    CLOVE_INT_EQ(PLAYER_RESPAWNING, player.state);
    CLOVE_FLOAT_EQ_P(PLAY_WIDTH * 0.5f, player.position.x, 3);
    CLOVE_IS_FALSE(player_can_shoot(&player));
    CLOVE_IS_FALSE(player_is_vulnerable(&player));

    simulate(&NO_INPUT, 0.5f);
    CLOVE_INT_EQ(PLAYER_ALIVE, player.state);
    CLOVE_IS_TRUE(player_is_vulnerable(&player));
    CLOVE_FLOAT_EQ_P(player_start_position().y, player.position.y, 1);
}

CLOVE_TEST(SpriteBlinksWhileRespawning) {
    player_damage(&player, PLAYER_MAX_ENERGY);
    simulate(&NO_INPUT, PLAYER_EXPLODE_TIME + 0.1f);

    bool seen_visible = false;
    bool seen_hidden = false;
    for (int i = 0; i < 60; i++) {
        player_update(&player, &NO_INPUT, 1.0f / 60.0f);
        if (player_is_visible(&player)) seen_visible = true;
        else seen_hidden = true;
    }
    CLOVE_IS_TRUE(seen_visible);
    CLOVE_IS_TRUE(seen_hidden);
}

CLOVE_TEST(LastLifeMeansGameOver) {
    player.lives = 1;
    player_damage(&player, PLAYER_MAX_ENERGY);
    simulate(&NO_INPUT, PLAYER_EXPLODE_TIME + 0.1f);

    CLOVE_INT_EQ(0, player.lives);
    CLOVE_INT_EQ(PLAYER_DEAD, player.state);
    CLOVE_IS_FALSE(player_is_visible(&player));
}

CLOVE_TEST(FireCooldown) {
    CLOVE_IS_TRUE(player_can_shoot(&player));
    player.fire_cooldown = PLAYER_FIRE_COOLDOWN;
    CLOVE_IS_FALSE(player_can_shoot(&player));

    simulate(&NO_INPUT, PLAYER_FIRE_COOLDOWN + 0.05f);
    CLOVE_IS_TRUE(player_can_shoot(&player));
}
