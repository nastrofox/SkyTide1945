#include "highscore.h"

#include <stdio.h>

void highscore_init(highscore_table_t* table, size_t max_entries) {
    aiv_vector_init(&table->scores, sizeof(int));
    table->max_entries = max_entries;
}

// Ordine DECRESCENTE: restituisce < 0 se a deve stare prima di b (cioe' se a e' piu' grande)
static int compare_scores_desc(const void* a, const void* b) {
    int score_a = *(const int*)a;
    int score_b = *(const int*)b;
    if (score_a > score_b) return -1;
    if (score_a < score_b) return 1;
    return 0;
}

bool highscore_qualifies(const highscore_table_t* table, int score) {
    if (score <= 0 || table->max_entries == 0) return false;
    if (highscore_count(table) < table->max_entries) return true;
    return score > highscore_get(table, highscore_count(table) - 1);
}

int highscore_submit(highscore_table_t* table, int score) {
    if (!highscore_qualifies(table, score)) return -1;
    if (!aiv_vector_add(&table->scores, &score)) return -1;

    aiv_vector_sort_quick(&table->scores, compare_scores_desc);

    while (highscore_count(table) > table->max_entries) {
        aiv_vector_pop(&table->scores, NULL);
    }

    for (size_t i = 0; i < highscore_count(table); i++) {
        if (highscore_get(table, i) == score) return (int)i;
    }
    return -1;
}

size_t highscore_count(const highscore_table_t* table) {
    return aiv_vector_count(&table->scores);
}

int highscore_get(const highscore_table_t* table, size_t index) {
    int* score = aiv_vector_at(&table->scores, index);
    return score ? *score : 0;
}

bool highscore_load(highscore_table_t* table, const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) return false;

    int score;
    while (fscanf(file, "%d", &score) == 1) {
        highscore_submit(table, score);
    }
    fclose(file);
    return true;
}

bool highscore_save(const highscore_table_t* table, const char* path) {
    FILE* file = fopen(path, "w");
    if (!file) return false;

    for (size_t i = 0; i < highscore_count(table); i++) {
        fprintf(file, "%d\n", highscore_get(table, i));
    }
    return fclose(file) == 0;
}

void highscore_destroy(highscore_table_t* table) {
    aiv_vector_destroy(&table->scores);
}
