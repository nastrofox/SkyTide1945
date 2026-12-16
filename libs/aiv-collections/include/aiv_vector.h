#ifndef AIV_VECTOR_H
#define AIV_VECTOR_H

#include <stdbool.h>
#include <stddef.h>

typedef struct aiv_vector {
    void*  items;
    size_t count;
    size_t capacity;
    size_t item_size;
} aiv_vector_t;

/// @brief Inizializza un vector vuoto (non alloca ancora memoria)
void   aiv_vector_init(aiv_vector_t* vec, size_t item_size);

/// @brief Garantisce spazio per almeno `capacity` elementi. false se manca memoria
bool   aiv_vector_reserve(aiv_vector_t* vec, size_t capacity);

/// @brief Copia `item` (item_size byte) in coda. false se manca memoria
bool   aiv_vector_add(aiv_vector_t* vec, const void* item);

/// @brief Indirizzo dell'elemento `index`, NULL se fuori dai limiti
void*  aiv_vector_at(const aiv_vector_t* vec, size_t index);

/// @brief Sovrascrive l'elemento `index` con `item`. false se fuori dai limiti
bool   aiv_vector_set(aiv_vector_t* vec, size_t index, const void* item);

/// @brief Rimuove l'elemento `index` spostando indietro i successivi (O(N))
bool   aiv_vector_remove_at(aiv_vector_t* vec, size_t index);

/// @brief Rimuove l'ultimo elemento copiandolo in `out_item` (se non NULL)
bool   aiv_vector_pop(aiv_vector_t* vec, void* out_item);

size_t aiv_vector_count(const aiv_vector_t* vec);
bool   aiv_vector_is_empty(const aiv_vector_t* vec);

/// @brief Svuota il vector (count = 0) ma tiene la memoria per riusarla
void   aiv_vector_clear(aiv_vector_t* vec);

/// @brief comparator(a, b): < 0 se a va prima di b, 0 se uguali, > 0 se a va dopo b
typedef int (*aiv_comparator_t)(const void* a, const void* b);

/// @brief Bubble sort: semplice, O(N^2)
void   aiv_vector_sort_bubble(aiv_vector_t* vec, aiv_comparator_t comparator);

/// @brief Quick sort (divide et impera): O(N log N) in media
void   aiv_vector_sort_quick(aiv_vector_t* vec, aiv_comparator_t comparator);

/// @brief Libera la memoria. Il vector torna vuoto (e riutilizzabile con init)
void   aiv_vector_destroy(aiv_vector_t* vec);

#endif
