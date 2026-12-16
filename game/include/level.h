#ifndef LEVEL_H
#define LEVEL_H

#include <stdbool.h>
#include "aiv_list.h"
#include "config.h"
#include "entities.h"
#include "rng.h"

typedef struct spawn_event {
    float          time;
    enemy_type_t   type;
    move_pattern_t pattern;
    float          x;
    float          direction;
} spawn_event_t;

typedef struct level {
    float      scroll_offset;
    island_t   islands[MAX_ISLANDS];

    aiv_list_t wave_queue;
    float      wave_clock;
    float      last_scheduled_time;
    int        waves_generated;
    float      next_boss_time;
    int        bosses_defeated;
    bool       waves_enabled;
} level_t;

void  level_init(level_t* level, rng_t* rng);
void  level_reset(level_t* level, rng_t* rng);
void  level_destroy(level_t* level);

/// @brief Scorrimento dell'acqua e delle isole (anche nel menu)
void  level_update_background(level_t* level, rng_t* rng, float dt);

/// @brief Fa avanzare l'orologio delle ondate
void  level_advance_waves(level_t* level, float dt);

/// @brief Se c'e' un nemico da far nascere ADESSO lo copia in `out` e restituisce true.
/// Chiamala in un while: possono nascere piu' nemici nello stesso frame.
bool  level_pop_due_spawn(level_t* level, rng_t* rng, spawn_event_t* out);

/// @brief true quando e' ora del boss (le ondate si fermano)
bool  level_boss_due(const level_t* level);

/// @brief Da chiamare quando il boss e' stato sconfitto: ripartono le ondate
void  level_boss_defeated(level_t* level);

/// @brief Moltiplicatore di velocita' dei nemici (cresce con le ondate)
float level_speed_multiplier(const level_t* level);

#endif
