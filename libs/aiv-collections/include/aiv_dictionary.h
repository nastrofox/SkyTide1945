#ifndef AIV_DICTIONARY_H
#define AIV_DICTIONARY_H

#include <stdbool.h>
#include <stddef.h>

typedef struct aiv_dictionary_node {
    void*  key;
    size_t key_size;
    void*  value;
    struct aiv_dictionary_node* next;
} aiv_dictionary_node_t;

typedef size_t (*aiv_hash_function_t)(const void* key, size_t key_size);

typedef struct aiv_dictionary {
    aiv_dictionary_node_t** hashmap;
    size_t hashmap_size;
    size_t count;
    aiv_hash_function_t hash_function;
} aiv_dictionary_t;

/// @brief Hash di Bernstein (djb33x), quello visto a lezione
size_t aiv_dictionary_djb33x_hash(const void* key, size_t key_size);

/// @brief Inizializza con 16 bucket e hash djb33x. false se manca memoria
bool   aiv_dictionary_init(aiv_dictionary_t* dict);

/// @brief Inizializza scegliendo numero di bucket e funzione di hash
bool   aiv_dictionary_init_custom(aiv_dictionary_t* dict, size_t hashmap_size, aiv_hash_function_t hash_function);

/// @brief Inserisce o aggiorna (se la chiave esiste gia'). false se manca memoria
bool   aiv_dictionary_put(aiv_dictionary_t* dict, const void* key, size_t key_size, void* value);

/// @brief Valore associato alla chiave, NULL se non presente
void*  aiv_dictionary_get(const aiv_dictionary_t* dict, const void* key, size_t key_size);

bool   aiv_dictionary_contains(const aiv_dictionary_t* dict, const void* key, size_t key_size);

/// @brief Rimuove la chiave. false se non presente
bool   aiv_dictionary_remove(aiv_dictionary_t* dict, const void* key, size_t key_size);

size_t aiv_dictionary_count(const aiv_dictionary_t* dict);

/// @brief Chiama `action` per ogni coppia (es. per liberare i valori)
void   aiv_dictionary_foreach(aiv_dictionary_t* dict,
                              void (*action)(const void* key, size_t key_size, void* value, void* user_data),
                              void* user_data);

/// @brief Libera nodi e chiavi (NON i valori) e lascia il dizionario vuoto
void   aiv_dictionary_destroy(aiv_dictionary_t* dict);

bool   aiv_dictionary_put_str(aiv_dictionary_t* dict, const char* key, void* value);
void*  aiv_dictionary_get_str(const aiv_dictionary_t* dict, const char* key);

#endif
