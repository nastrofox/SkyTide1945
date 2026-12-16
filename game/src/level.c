#include "level.h"

#include <stdlib.h>

#define ISLAND_KINDS      3
#define ISLAND_MARGIN    60.0f
#define SPAWN_MARGIN_X   60.0f

static void place_island(island_t* island, rng_t* rng, float y) {
    island->kind = rng_int(rng, 0, ISLAND_KINDS - 1);
    island->position.x = rng_float(rng, 40.0f, PLAY_WIDTH - 40.0f);
    island->position.y = y;
}

void level_update_background(level_t* level, rng_t* rng, float dt) {
    level->scroll_offset += SCROLL_SPEED * dt;
    while (level->scroll_offset >= WATER_TILE_SIZE) level->scroll_offset -= WATER_TILE_SIZE;

    for (int i = 0; i < MAX_ISLANDS; i++) {
        island_t* island = &level->islands[i];
        island->position.y += SCROLL_SPEED * dt;
        // SCREEN_HEIGHT (e non PLAY_HEIGHT): nel menu lo sfondo occupa tutta la finestra
        if (island->position.y > SCREEN_HEIGHT + ISLAND_MARGIN) {
            place_island(island, rng, -ISLAND_MARGIN - rng_float(rng, 0.0f, 80.0f));
        }
    }
}

static void schedule(level_t* level, float time, enemy_type_t type, move_pattern_t pattern, float x, float direction) {
    spawn_event_t* event = malloc(sizeof(spawn_event_t));
    if (!event) return;

    event->time = time;
    event->type = type;
    event->pattern = pattern;
    event->x = x;
    event->direction = direction;

    if (!aiv_list_add(&level->wave_queue, event)) {
        free(event);   // la lista non l'ha preso: lo liberiamo noi
        return;
    }
    if (time > level->last_scheduled_time) level->last_scheduled_time = time;
}

static void clear_queue(level_t* level) {
    spawn_event_t* event;
    while ((event = aiv_list_pop_front(&level->wave_queue)) != NULL) {
        free(event);
    }
}

typedef enum formation {
    FORMATION_COLUMN,
    FORMATION_V,
    FORMATION_DIAGONAL,
    FORMATION_ZIGZAG,
    FORMATION_GUNNERS,
    FORMATION_COUNT
} formation_t;

static int unlocked_formations(const level_t* level) {
    int waves = level->waves_generated;
    if (waves < 2) return 2;
    if (waves < 4) return 3;
    if (waves < 6) return 4;
    return FORMATION_COUNT;
}

static void generate_wave(level_t* level, rng_t* rng) {
    float gap = 2.6f - (float)level->waves_generated * 0.06f;
    if (gap < 0.8f) gap = 0.8f;
    if (level->waves_generated == 0) gap = 0.5f;

    float start = level->last_scheduled_time > level->wave_clock ? level->last_scheduled_time : level->wave_clock;
    start += gap;

    formation_t formation = (formation_t)rng_int(rng, 0, unlocked_formations(level) - 1);
    float center_x = rng_float(rng, SPAWN_MARGIN_X + 140.0f, PLAY_WIDTH - SPAWN_MARGIN_X - 140.0f);

    switch (formation) {
    case FORMATION_COLUMN: {
        float x = rng_float(rng, SPAWN_MARGIN_X, PLAY_WIDTH - SPAWN_MARGIN_X);
        for (int i = 0; i < 5; i++) {
            schedule(level, start + i * 0.35f, ENEMY_SCOUT, MOVE_STRAIGHT, x, 1.0f);
        }
        break;
    }

    case FORMATION_V:
        schedule(level, start, ENEMY_SCOUT, MOVE_STRAIGHT, center_x, 1.0f);
        for (int k = 1; k <= 2; k++) {
            schedule(level, start + k * 0.25f, ENEMY_SCOUT, MOVE_STRAIGHT, center_x - k * 70.0f, 1.0f);
            schedule(level, start + k * 0.25f, ENEMY_SCOUT, MOVE_STRAIGHT, center_x + k * 70.0f, 1.0f);
        }
        break;

    case FORMATION_DIAGONAL: {
        float direction = rng_chance(rng, 0.5f) ? 1.0f : -1.0f;
        float x = direction > 0.0f ? SPAWN_MARGIN_X : PLAY_WIDTH - SPAWN_MARGIN_X;
        for (int i = 0; i < 6; i++) {
            schedule(level, start + i * 0.4f, ENEMY_RAIDER, MOVE_DIAGONAL, x, direction);
        }
        break;
    }

    case FORMATION_ZIGZAG:
        for (int i = 0; i < 4; i++) {
            schedule(level, start + i * 0.7f, ENEMY_WEAVER, MOVE_ZIGZAG, center_x, 1.0f);
        }
        break;

    case FORMATION_GUNNERS:
        schedule(level, start, ENEMY_GUNNER, MOVE_HOVER, PLAY_WIDTH * 0.25f, 1.0f);
        schedule(level, start, ENEMY_GUNNER, MOVE_HOVER, PLAY_WIDTH * 0.75f, 1.0f);
        schedule(level, start + 1.5f, ENEMY_RAIDER, MOVE_STRAIGHT, PLAY_WIDTH * 0.5f, 1.0f);
        schedule(level, start + 2.0f, ENEMY_RAIDER, MOVE_STRAIGHT, PLAY_WIDTH * 0.5f, 1.0f);
        break;

    case FORMATION_COUNT:
        break;
    }
    level->waves_generated++;
}

void level_init(level_t* level, rng_t* rng) {
    aiv_list_init(&level->wave_queue);
    level_reset(level, rng);
}

void level_reset(level_t* level, rng_t* rng) {
    clear_queue(level);

    level->scroll_offset = 0.0f;
    float spacing = (SCREEN_HEIGHT + 2.0f * ISLAND_MARGIN) / MAX_ISLANDS;
    for (int i = 0; i < MAX_ISLANDS; i++) {
        place_island(&level->islands[i], rng, -ISLAND_MARGIN + spacing * (float)i);
    }

    level->wave_clock = 0.0f;
    level->last_scheduled_time = 0.0f;
    level->waves_generated = 0;
    level->next_boss_time = BOSS_FIRST_TIME;
    level->bosses_defeated = 0;
    level->waves_enabled = true;
}

void level_destroy(level_t* level) {
    clear_queue(level);
    aiv_list_destroy(&level->wave_queue);
}

void level_advance_waves(level_t* level, float dt) {
    level->wave_clock += dt;
}

bool level_pop_due_spawn(level_t* level, rng_t* rng, spawn_event_t* out) {
    if (level->waves_enabled && !level_boss_due(level) && aiv_list_is_empty(&level->wave_queue)) {
        generate_wave(level, rng);
    }

    spawn_event_t* next = aiv_list_peek_front(&level->wave_queue);
    if (!next || next->time > level->wave_clock) return false;

    *out = *next;
    aiv_list_pop_front(&level->wave_queue);
    free(next);
    return true;
}

bool level_boss_due(const level_t* level) {
    return level->wave_clock >= level->next_boss_time;
}

void level_boss_defeated(level_t* level) {
    level->bosses_defeated++;
    level->next_boss_time = level->wave_clock + BOSS_INTERVAL;
}

float level_speed_multiplier(const level_t* level) {
    float bonus = (float)level->waves_generated * 0.015f + (float)level->bosses_defeated * 0.1f;
    if (bonus > 0.6f) bonus = 0.6f;
    return 1.0f + bonus;
}
