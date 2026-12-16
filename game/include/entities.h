#ifndef ENTITIES_H
#define ENTITIES_H

#include <stdbool.h>
#include "raylib.h"
#include "anim.h"

typedef enum player_state {
    PLAYER_ALIVE,
    PLAYER_EXPLODING,
    PLAYER_RESPAWNING,
    PLAYER_DEAD
} player_state_t;

typedef struct player_input {
    bool left, right, up, down, fire;
} player_input_t;

typedef struct player {
    Vector2        position;
    player_state_t state;
    float          state_timer;
    int            lives;
    int            energy;
    int            weapon_level;
    float          fire_cooldown;
    anim_t         anim;
} player_t;

typedef enum enemy_type {
    ENEMY_SCOUT,
    ENEMY_RAIDER,
    ENEMY_WEAVER,
    ENEMY_GUNNER,
    ENEMY_TYPE_COUNT
} enemy_type_t;

typedef enum move_pattern {
    MOVE_STRAIGHT,
    MOVE_DIAGONAL,
    MOVE_ZIGZAG,
    MOVE_HOVER
} move_pattern_t;

typedef struct enemy {
    enemy_type_t   type;
    move_pattern_t pattern;
    Vector2        position;
    float          origin_x;
    float          direction;
    float          speed;         // pixel al secondo
    float          life_time;
    float          hover_y;
    float          hover_left;    // secondi di sosta rimasti (MOVE_HOVER)
    int            hp;
    float          fire_timer;
    float          hit_flash;
    anim_t         anim;
} enemy_t;

typedef enum bullet_kind {
    BULLET_PLAYER,
    BULLET_ENEMY,
    BULLET_BOSS
} bullet_kind_t;

typedef struct bullet {
    bullet_kind_t kind;
    Vector2       position;
    Vector2       velocity;   // pixel al secondo
    int           damage;
} bullet_t;

typedef enum explosion_kind {
    EXPLOSION_SMALL,
    EXPLOSION_BIG
} explosion_kind_t;

typedef struct explosion {
    explosion_kind_t kind;
    Vector2          position;
    float            scale;
    float            delay;
    anim_t           anim;
} explosion_t;

typedef enum powerup_kind {
    POWERUP_WEAPON,
    POWERUP_ENERGY,
    POWERUP_LIFE,
    POWERUP_KIND_COUNT
} powerup_kind_t;

typedef struct powerup {
    powerup_kind_t kind;
    Vector2        position;
    float          life_time;
} powerup_t;

typedef enum boss_state {
    BOSS_INACTIVE,
    BOSS_ENTERING,
    BOSS_FIGHTING,
    BOSS_DYING
} boss_state_t;

typedef struct boss {
    boss_state_t state;
    Vector2      position;
    float        state_timer;
    float        phase;
    int          hp;
    int          max_hp;
    int          level;
    float        fire_timer;
    int          shots_fired;
    float        hit_flash;
} boss_t;

typedef struct island {
    int     kind;
    Vector2 position;
} island_t;

#endif
