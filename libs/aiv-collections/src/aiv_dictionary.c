#include "aiv_dictionary.h"

#include <stdlib.h>
#include <string.h>

#define AIV_DICTIONARY_DEFAULT_SIZE 16

// Quando count supera il 75% dei bucket ingrandiamo la tabella (load factor),
// cosi' le liste restano corte e put/get restano O(1) in media.
#define AIV_DICTIONARY_MAX_LOAD_NUM 3
#define AIV_DICTIONARY_MAX_LOAD_DEN 4

// Bernstein classic hash (djb33x). Usiamo size_t (senza segno):
// l'overflow dei tipi unsigned e' ben definito in C, quello degli int no.
size_t aiv_dictionary_djb33x_hash(const void* key, size_t key_size) {
    const unsigned char* bytes = (const unsigned char*)key;
    size_t hash = 5381;
    for (size_t i = 0; i < key_size; i++) {
        hash = ((hash << 5) + hash) ^ bytes[i];
    }
    return hash;
}

bool aiv_dictionary_init_custom(aiv_dictionary_t* dict, size_t hashmap_size, aiv_hash_function_t hash_function) {
    if (!dict || hashmap_size == 0 || !hash_function) return false;

    dict->hashmap = calloc(hashmap_size, sizeof(aiv_dictionary_node_t*));
    if (!dict->hashmap) return false;

    dict->hashmap_size = hashmap_size;
    dict->count = 0;
    dict->hash_function = hash_function;
    return true;
}

bool aiv_dictionary_init(aiv_dictionary_t* dict) {
    return aiv_dictionary_init_custom(dict, AIV_DICTIONARY_DEFAULT_SIZE, aiv_dictionary_djb33x_hash);
}

static size_t bucket_index(const aiv_dictionary_t* dict, const void* key, size_t key_size) {
    return dict->hash_function(key, key_size) % dict->hashmap_size;
}

static bool same_key(const aiv_dictionary_node_t* node, const void* key, size_t key_size) {
    return node->key_size == key_size && memcmp(node->key, key, key_size) == 0;
}

static aiv_dictionary_node_t* find_node(const aiv_dictionary_t* dict, const void* key, size_t key_size) {
    if (!dict || !dict->hashmap || !key) return NULL;
    aiv_dictionary_node_t* node = dict->hashmap[bucket_index(dict, key, key_size)];
    while (node) {
        if (same_key(node, key, key_size)) return node;
        node = node->next;
    }
    return NULL;
}

static void grow(aiv_dictionary_t* dict) {
    size_t new_size = dict->hashmap_size * 2;
    aiv_dictionary_node_t** new_map = calloc(new_size, sizeof(aiv_dictionary_node_t*));
    if (!new_map) return;

    for (size_t i = 0; i < dict->hashmap_size; i++) {
        aiv_dictionary_node_t* node = dict->hashmap[i];
        while (node) {
            aiv_dictionary_node_t* next = node->next;
            size_t index = dict->hash_function(node->key, node->key_size) % new_size;
            node->next = new_map[index];
            new_map[index] = node;
            node = next;
        }
    }
    free(dict->hashmap);
    dict->hashmap = new_map;
    dict->hashmap_size = new_size;
}

bool aiv_dictionary_put(aiv_dictionary_t* dict, const void* key, size_t key_size, void* value) {
    if (!dict || !dict->hashmap || !key || key_size == 0) return false;

    aiv_dictionary_node_t* existing = find_node(dict, key, key_size);
    if (existing) {
        existing->value = value;
        return true;
    }

    aiv_dictionary_node_t* node = malloc(sizeof(aiv_dictionary_node_t));
    if (!node) return false;

    node->key = malloc(key_size);
    if (!node->key) {
        free(node);
        return false;
    }
    memcpy(node->key, key, key_size);
    node->key_size = key_size;
    node->value = value;

    size_t index = bucket_index(dict, key, key_size);
    node->next = dict->hashmap[index];
    dict->hashmap[index] = node;
    dict->count++;

    if (dict->count * AIV_DICTIONARY_MAX_LOAD_DEN > dict->hashmap_size * AIV_DICTIONARY_MAX_LOAD_NUM) {
        grow(dict);
    }
    return true;
}

void* aiv_dictionary_get(const aiv_dictionary_t* dict, const void* key, size_t key_size) {
    aiv_dictionary_node_t* node = find_node(dict, key, key_size);
    return node ? node->value : NULL;
}

bool aiv_dictionary_contains(const aiv_dictionary_t* dict, const void* key, size_t key_size) {
    return find_node(dict, key, key_size) != NULL;
}

bool aiv_dictionary_remove(aiv_dictionary_t* dict, const void* key, size_t key_size) {
    if (!dict || !dict->hashmap || !key) return false;

    size_t index = bucket_index(dict, key, key_size);
    aiv_dictionary_node_t* previous = NULL;
    aiv_dictionary_node_t* node = dict->hashmap[index];
    while (node) {
        if (same_key(node, key, key_size)) {
            if (previous) previous->next = node->next;
            else          dict->hashmap[index] = node->next;
            free(node->key);
            free(node);
            dict->count--;
            return true;
        }
        previous = node;
        node = node->next;
    }
    return false;
}

size_t aiv_dictionary_count(const aiv_dictionary_t* dict) {
    return dict ? dict->count : 0;
}

void aiv_dictionary_foreach(aiv_dictionary_t* dict,
                            void (*action)(const void* key, size_t key_size, void* value, void* user_data),
                            void* user_data) {
    if (!dict || !dict->hashmap || !action) return;
    for (size_t i = 0; i < dict->hashmap_size; i++) {
        for (aiv_dictionary_node_t* node = dict->hashmap[i]; node; node = node->next) {
            action(node->key, node->key_size, node->value, user_data);
        }
    }
}

void aiv_dictionary_destroy(aiv_dictionary_t* dict) {
    if (!dict) return;
    if (dict->hashmap) {
        for (size_t i = 0; i < dict->hashmap_size; i++) {
            aiv_dictionary_node_t* node = dict->hashmap[i];
            while (node) {
                aiv_dictionary_node_t* next = node->next;
                free(node->key);
                free(node);
                node = next;
            }
        }
        free(dict->hashmap);
    }
    dict->hashmap = NULL;
    dict->hashmap_size = 0;
    dict->count = 0;
}

bool aiv_dictionary_put_str(aiv_dictionary_t* dict, const char* key, void* value) {
    if (!key) return false;
    return aiv_dictionary_put(dict, key, strlen(key), value);
}

void* aiv_dictionary_get_str(const aiv_dictionary_t* dict, const char* key) {
    if (!key) return NULL;
    return aiv_dictionary_get(dict, key, strlen(key));
}
