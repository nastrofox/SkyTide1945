#ifndef POOL_H
#define POOL_H

#include <stdbool.h>
#include <stddef.h>
#include "aiv_vector.h"

typedef struct pool {
    aiv_vector_t items;
    aiv_vector_t alive;
    aiv_vector_t free_slots;
} pool_t;

/// @brief Alloca `capacity` oggetti da `item_size` byte. false se manca memoria
bool   pool_init(pool_t* pool, size_t item_size, size_t capacity);

/// @brief Prende un oggetto libero (azzerato). NULL se il pool e' pieno
void*  pool_spawn(pool_t* pool);

/// @brief Restituisce lo slot `index` al pool
void   pool_despawn(pool_t* pool, size_t index);

/// @brief Oggetto nello slot `index` (vivo o no)
void*  pool_get(const pool_t* pool, size_t index);

bool   pool_is_alive(const pool_t* pool, size_t index);
size_t pool_capacity(const pool_t* pool);
size_t pool_alive_count(const pool_t* pool);

/// @brief Rimette liberi TUTTI gli slot (es. nuova partita)
void   pool_clear(pool_t* pool);

/// @brief Libera la memoria del pool
void   pool_destroy(pool_t* pool);

#endif
