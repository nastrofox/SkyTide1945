#include "enemy.h"

#include <math.h>
#include "collision.h"
#include "config.h"

#define ENEMY_HITBOX_SIZE   24.0f
#define ZIGZAG_AMPLITUDE    70.0f   // pixel a destra/sinistra
#define ZIGZAG_FREQUENCY     2.4f   // radianti al secondo
#define HOVER_TIME           3.5f   // secondi di sosta

static const enemy_info_t ENEMY_INFO[ENEMY_TYPE_COUNT] = {
    [ENEMY_SCOUT]  = { .hp = 1, .speed = 150.0f, .score = 100, .fire_interval = 0.0f },
    [ENEMY_RAIDER] = { .hp = 1, .speed = 125.0f, .score = 150, .fire_interval = 2.0f },
    [ENEMY_WEAVER] = { .hp = 2, .speed = 105.0f, .score = 200, .fire_interval = 2.6f },
    [ENEMY_GUNNER] = { .hp = 5, .speed =  95.0f, .score = 400, .fire_interval = 1.1f },
};

const enemy_info_t* enemy_info(enemy_type_t type) {
    if ((int)type < 0 || type >= ENEMY_TYPE_COUNT) type = ENEMY_SCOUT;
    return &ENEMY_INFO[type];
}

void enemy_init(enemy_t* enemy, enemy_type_t type, move_pattern_t pattern,
                Vector2 position, float direction, float speed_multiplier) {
    const enemy_info_t* info = enemy_info(type);

    enemy->type = type;
    enemy->pattern = pattern;
    enemy->position = position;
    enemy->origin_x = position.x;
    enemy->direction = direction < 0.0f ? -1.0f : 1.0f;
    enemy->speed = info->speed * speed_multiplier;
    enemy->life_time = 0.0f;
    enemy->hover_y = 80.0f + (float)((int)fabsf(position.x) % 60);
    enemy->hover_left = HOVER_TIME;
    enemy->hp = info->hp;
    enemy->fire_timer = info->fire_interval * 0.6f;
    enemy->hit_flash = 0.0f;
    anim_init(&enemy->anim, 3, 15.0f, true);
}

void enemy_update(enemy_t* enemy, float dt) {
    enemy->life_time += dt;
    if (enemy->hit_flash > 0.0f) enemy->hit_flash -= dt;
    if (enemy->fire_timer > 0.0f) enemy->fire_timer -= dt;
    anim_update(&enemy->anim, dt);

    switch (enemy->pattern) {
    case MOVE_STRAIGHT:
        enemy->position.y += enemy->speed * dt;
        break;

    case MOVE_DIAGONAL:
        enemy->position.x += enemy->direction * enemy->speed * 0.65f * dt;
        enemy->position.y += enemy->speed * 0.8f * dt;
        break;

    case MOVE_ZIGZAG:
        enemy->position.y += enemy->speed * dt;
        enemy->position.x = enemy->origin_x + sinf(enemy->life_time * ZIGZAG_FREQUENCY) * ZIGZAG_AMPLITUDE;
        break;

    case MOVE_HOVER:
        if (enemy->position.y < enemy->hover_y && enemy->hover_left > 0.0f) {
            enemy->position.y += enemy->speed * dt;
        } else if (enemy->hover_left > 0.0f) {
            enemy->hover_left -= dt;
            enemy->position.x = enemy->origin_x + sinf(enemy->life_time * 1.5f) * 12.0f;
        } else {
            enemy->position.y += enemy->speed * 1.4f * dt;
        }
        break;
    }
}

bool enemy_is_offscreen(const enemy_t* enemy) {
    const float margin = 40.0f;
    return enemy->position.y > PLAY_HEIGHT + margin ||
           enemy->position.x < -margin ||
           enemy->position.x > PLAY_WIDTH + margin;
}

bool enemy_can_fire(const enemy_t* enemy) {
    return enemy->position.y > 10.0f && enemy->position.y < PLAY_HEIGHT * 0.7f;
}

Rectangle enemy_hitbox(const enemy_t* enemy) {
    return rect_centered(enemy->position, ENEMY_HITBOX_SIZE, ENEMY_HITBOX_SIZE);
}

float enemy_heading(const enemy_t* enemy) {
    // Direzione di volo (dx, dy) = derivata della posizione nel tempo
    float dx;
    float dy;
    switch (enemy->pattern) {
    case MOVE_DIAGONAL:
        dx = enemy->direction * 0.65f;
        dy = 0.8f;
        break;
    case MOVE_ZIGZAG:
        dx = cosf(enemy->life_time * ZIGZAG_FREQUENCY) * ZIGZAG_AMPLITUDE * ZIGZAG_FREQUENCY;
        dy = enemy->speed;
        break;
    default:
        return 0.0f;
    }
    return atan2f(-dx, dy) * (180.0f / PI);
}
