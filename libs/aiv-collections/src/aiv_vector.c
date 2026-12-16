#include "aiv_vector.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Indirizzo del byte da cui parte l'elemento `index`.
// Con void* non si puo' fare aritmetica (il C non sa di quanto saltare),
// quindi lo trattiamo come puntatore a byte (uint8_t*) e saltiamo noi
// di index * item_size byte.
static uint8_t* item_address(const aiv_vector_t* vec, size_t index) {
    return (uint8_t*)vec->items + index * vec->item_size;
}

void aiv_vector_init(aiv_vector_t* vec, size_t item_size) {
    if (!vec) return;
    vec->items = NULL;
    vec->count = 0;
    vec->capacity = 0;
    vec->item_size = item_size;
}

bool aiv_vector_reserve(aiv_vector_t* vec, size_t capacity) {
    if (!vec || vec->item_size == 0) return false;
    if (capacity <= vec->capacity) return true;

    // NB: NON scriviamo direttamente vec->items = realloc(vec->items, ...)
    // perche' se realloc fallisce restituisce NULL e perderemmo il blocco
    // vecchio (memory leak). Prima controlliamo, poi assegnamo.
    void* new_items = realloc(vec->items, capacity * vec->item_size);
    if (!new_items) return false;

    vec->items = new_items;
    vec->capacity = capacity;
    return true;
}

bool aiv_vector_add(aiv_vector_t* vec, const void* item) {
    if (!vec || !item || vec->item_size == 0) return false;

    if (vec->count == vec->capacity) {
        size_t new_capacity = vec->capacity == 0 ? 8 : vec->capacity * 2;
        if (!aiv_vector_reserve(vec, new_capacity)) return false;
    }

    memcpy(item_address(vec, vec->count), item, vec->item_size);
    vec->count++;
    return true;
}

void* aiv_vector_at(const aiv_vector_t* vec, size_t index) {
    if (!vec || index >= vec->count) return NULL;
    return item_address(vec, index);
}

bool aiv_vector_set(aiv_vector_t* vec, size_t index, const void* item) {
    if (!vec || !item || index >= vec->count) return false;
    memcpy(item_address(vec, index), item, vec->item_size);
    return true;
}

bool aiv_vector_remove_at(aiv_vector_t* vec, size_t index) {
    if (!vec || index >= vec->count) return false;

    size_t items_after = vec->count - index - 1;
    if (items_after > 0) {
        // memmove (e non memcpy) perche' sorgente e destinazione si sovrappongono
        memmove(item_address(vec, index), item_address(vec, index + 1), items_after * vec->item_size);
    }
    vec->count--;
    return true;
}

bool aiv_vector_pop(aiv_vector_t* vec, void* out_item) {
    if (!vec || vec->count == 0) return false;
    vec->count--;
    if (out_item) memcpy(out_item, item_address(vec, vec->count), vec->item_size);
    return true;
}

size_t aiv_vector_count(const aiv_vector_t* vec) {
    return vec ? vec->count : 0;
}

bool aiv_vector_is_empty(const aiv_vector_t* vec) {
    return aiv_vector_count(vec) == 0;
}

void aiv_vector_clear(aiv_vector_t* vec) {
    if (vec) vec->count = 0;
}

static void swap_items(aiv_vector_t* vec, size_t i, size_t j, void* temp) {
    if (i == j) return;
    memcpy(temp, item_address(vec, i), vec->item_size);
    memcpy(item_address(vec, i), item_address(vec, j), vec->item_size);
    memcpy(item_address(vec, j), temp, vec->item_size);
}

void aiv_vector_sort_bubble(aiv_vector_t* vec, aiv_comparator_t comparator) {
    if (!vec || !comparator || vec->count < 2) return;

    void* temp = malloc(vec->item_size);
    if (!temp) return;

    bool swapped = true;
    for (size_t pass = 0; pass < vec->count - 1 && swapped; pass++) {
        swapped = false;
        for (size_t i = 0; i < vec->count - 1 - pass; i++) {
            if (comparator(item_address(vec, i), item_address(vec, i + 1)) > 0) {
                swap_items(vec, i, i + 1, temp);
                swapped = true;
            }
        }
    }
    free(temp);
}

// Partizione di Lomuto: usa l'ultimo elemento come pivot, mette a sinistra
// tutti gli elementi "minori" e restituisce la posizione finale del pivot.
static size_t quick_partition(aiv_vector_t* vec, aiv_comparator_t comparator, size_t low, size_t high, void* temp) {
    size_t store = low;
    for (size_t i = low; i < high; i++) {
        if (comparator(item_address(vec, i), item_address(vec, high)) < 0) {
            swap_items(vec, i, store, temp);
            store++;
        }
    }
    swap_items(vec, store, high, temp);
    return store;
}

static void quick_sort_recursive(aiv_vector_t* vec, aiv_comparator_t comparator, size_t low, size_t high, void* temp) {
    if (low >= high) return;
    size_t pivot = quick_partition(vec, comparator, low, high, temp);
    if (pivot > 0) quick_sort_recursive(vec, comparator, low, pivot - 1, temp);
    quick_sort_recursive(vec, comparator, pivot + 1, high, temp);
}

void aiv_vector_sort_quick(aiv_vector_t* vec, aiv_comparator_t comparator) {
    if (!vec || !comparator || vec->count < 2) return;

    void* temp = malloc(vec->item_size);
    if (!temp) return;
    quick_sort_recursive(vec, comparator, 0, vec->count - 1, temp);
    free(temp);
}

void aiv_vector_destroy(aiv_vector_t* vec) {
    if (!vec) return;
    free(vec->items);
    vec->items = NULL;
    vec->count = 0;
    vec->capacity = 0;
}
