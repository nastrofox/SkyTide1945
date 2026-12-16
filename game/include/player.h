#ifndef PLAYER_H
#define PLAYER_H

#include "entities.h"

/// @brief Nuova partita: vite, energia e arma al valore iniziale
void      player_init(player_t* player);

/// @brief Movimento, animazione e macchina a stati (non crea proiettili: lo fa world.c)
void      player_update(player_t* player, const player_input_t* input, float dt);

/// @brief Applica danno. true se il giocatore e' appena esploso (energia finita)
bool      player_damage(player_t* player, int amount);

bool      player_can_shoot(const player_t* player);
bool      player_is_vulnerable(const player_t* player);
bool      player_is_visible(const player_t* player);

Rectangle player_hitbox(const player_t* player);
Vector2   player_start_position(void);

#endif
