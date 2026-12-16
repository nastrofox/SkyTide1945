#include "pool.h"

#include <stdlib.h>
#include <string.h>

bool pool_init(pool_t* pool, size_t item_size, size_t capacity) {
    aiv_vector_init(&pool->items, item_size);
    aiv_vector_init(&pool->alive, sizeof(bool));
    aiv_vector_init(&pool->free_slots, sizeof(size_t));

    if (item_size == 0 || capacity == 0) return false;

    // Riserviamo tutto subito: dopo questo punto i vector non faranno piu' realloc
    if (!aiv_vector_reserve(&pool->items, capacity) ||
        !aiv_vector_reserve(&pool->alive, capacity) ||
        !aiv_vector_reserve(&pool->free_slots, capacity)) {
        pool_destroy(pool);
        return false;
    }

    void* zero = calloc(1, item_size);
    if (!zero) {
        pool_destroy(pool);
        return false;
    }

    bool dead = false;
    for (size_t i = 0; i < capacity; i++) {
        aiv_vector_add(&pool->items, zero);
        aiv_vector_add(&pool->alive, &dead);
    }
    free(zero);

    pool_clear(pool);
    return true;
}

void pool_clear(pool_t* pool) {
    aiv_vector_clear(&pool->free_slots);

    // Mettiamo gli indici nello stack AL CONTRARIO (capacity-1 ... 0):
    // cosi' il primo pool_spawn() restituisce lo slot 0 (piu' facile da debuggare)
    size_t capacity = aiv_vector_count(&pool->items);
    bool dead = false;
    for (size_t i = capacity; i > 0; i--) {
        size_t index = i - 1;
        aiv_vector_set(&pool->alive, index, &dead);
        aiv_vector_add(&pool->free_slots, &index);
    }
}

void* pool_spawn(pool_t* pool) {
    size_t index;
    if (!aiv_vector_pop(&pool->free_slots, &index)) return NULL;

    bool alive = true;
    aiv_vector_set(&pool->alive, index, &alive);

    void* item = aiv_vector_at(&pool->items, index);
    memset(item, 0, pool->items.item_size);
    return item;
}

void pool_despawn(pool_t* pool, size_t index) {
    if (!pool_is_alive(pool, index)) return;

    bool dead = false;
    aiv_vector_set(&pool->alive, index, &dead);
    aiv_vector_add(&pool->free_slots, &index);
}

void* pool_get(const pool_t* pool, size_t index) {
    return aiv_vector_at(&pool->items, index);
}

bool pool_is_alive(const pool_t* pool, size_t index) {
    bool* alive = aiv_vector_at(&pool->alive, index);
    return alive != NULL && *alive;
}

size_t pool_capacity(const pool_t* pool) {
    return aiv_vector_count(&pool->items);
}

size_t pool_alive_count(const pool_t* pool) {
    return pool_capacity(pool) - aiv_vector_count(&pool->free_slots);
}

void pool_destroy(pool_t* pool) {
    aiv_vector_destroy(&pool->items);
    aiv_vector_destroy(&pool->alive);
    aiv_vector_destroy(&pool->free_slots);
}
