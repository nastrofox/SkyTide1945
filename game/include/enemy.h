#ifndef ENEMY_H
#define ENEMY_H

#include "entities.h"

typedef struct enemy_info {
    int   hp;
    float speed;           // pixel al secondo
    int   score;
    float fire_interval;
} enemy_info_t;

const enemy_info_t* enemy_info(enemy_type_t type);

/// @brief Prepara un nemico appena preso dal pool
void      enemy_init(enemy_t* enemy, enemy_type_t type, move_pattern_t pattern,
                     Vector2 position, float direction, float speed_multiplier);

/// @brief Movimento secondo il pattern + animazione + timer
void      enemy_update(enemy_t* enemy, float dt);

/// @brief true se e' uscito dall'area di gioco (va rimesso nel pool)
bool      enemy_is_offscreen(const enemy_t* enemy);

/// @brief true se e' abbastanza dentro lo schermo da poter sparare
bool      enemy_can_fire(const enemy_t* enemy);

/// @brief Di quanti gradi ruotare lo sprite (che punta in basso) per seguire la direzione di volo
float     enemy_heading(const enemy_t* enemy);

Rectangle enemy_hitbox(const enemy_t* enemy);

#endif
