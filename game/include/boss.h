#ifndef BOSS_H
#define BOSS_H

#include "entities.h"

#define BOSS_DYING_TIME 2.2f

/// @brief Fa entrare il boss dall'alto. `level` 1, 2, 3... (piu' alto = piu' vita)
void      boss_start(boss_t* boss, int level);

/// @brief Movimento e timer (gli spari li crea world.c)
void      boss_update(boss_t* boss, float dt);

/// @brief Applica danno. true se il boss e' appena stato distrutto
bool      boss_damage(boss_t* boss, int amount);

bool      boss_is_active(const boss_t* boss);
bool      boss_is_vulnerable(const boss_t* boss);
bool      boss_is_enraged(const boss_t* boss);

Rectangle boss_hitbox(const boss_t* boss);

#endif
