#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <stdbool.h>
#include <stddef.h>
#include "aiv_vector.h"

typedef struct highscore_table {
    aiv_vector_t scores;
    size_t       max_entries;
} highscore_table_t;

void   highscore_init(highscore_table_t* table, size_t max_entries);

/// @brief true se `score` entrerebbe in classifica
bool   highscore_qualifies(const highscore_table_t* table, int score);

/// @brief Inserisce il punteggio. Restituisce la posizione (0 = primo) oppure -1 se non entra
int    highscore_submit(highscore_table_t* table, int score);

size_t highscore_count(const highscore_table_t* table);
int    highscore_get(const highscore_table_t* table, size_t index);

bool   highscore_load(highscore_table_t* table, const char* path);
bool   highscore_save(const highscore_table_t* table, const char* path);

void   highscore_destroy(highscore_table_t* table);

#endif
