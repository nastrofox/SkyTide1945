#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include "boss.h"
#include "entities.h"
#include "level.h"
#include "pool.h"
#include "rng.h"

typedef enum world_event {
    EVENT_PLAYER_SHOT     = 1 << 0,
    EVENT_ENEMY_HIT       = 1 << 1,
    EVENT_ENEMY_EXPLODED  = 1 << 2,
    EVENT_PLAYER_HIT      = 1 << 3,
    EVENT_PLAYER_EXPLODED = 1 << 4,
    EVENT_POWERUP_TAKEN   = 1 << 5,
    EVENT_EXTRA_LIFE      = 1 << 6,
    EVENT_BOSS_INCOMING   = 1 << 7,
    EVENT_BOSS_EXPLODED   = 1 << 8,
    EVENT_GAME_OVER       = 1 << 9
} world_event_t;

typedef struct world {
    rng_t        rng;
    player_t     player;
    boss_t       boss;
    level_t      level;

    pool_t       enemies;
    pool_t       player_bullets;
    pool_t       enemy_bullets;
    pool_t       explosions;
    pool_t       powerups;

    int          score;
    float        time;
    float        get_ready_timer;
    float        shake;
    unsigned int events;
    bool         game_over;
} world_t;

/// @brief Alloca i pool (una volta sola). false se manca memoria
bool         world_init(world_t* world, unsigned int seed);

/// @brief Nuova partita (riusa la memoria gia' allocata)
void         world_reset(world_t* world);

/// @brief Un passo di simulazione di `dt` secondi
void         world_update(world_t* world, const player_input_t* input, float dt);

/// @brief Libera tutta la memoria
void         world_destroy(world_t* world);

bool         world_has_event(const world_t* world, world_event_t event);

enemy_t*     world_spawn_enemy(world_t* world, enemy_type_t type, move_pattern_t pattern, Vector2 position, float direction);
bullet_t*    world_spawn_bullet(world_t* world, bullet_kind_t kind, Vector2 position, Vector2 velocity);
explosion_t* world_spawn_explosion(world_t* world, explosion_kind_t kind, Vector2 position, float scale, float delay);
powerup_t*   world_spawn_powerup(world_t* world, powerup_kind_t kind, Vector2 position);

Rectangle    bullet_hitbox(const bullet_t* bullet);
Rectangle    powerup_hitbox(const powerup_t* powerup);

#endif
