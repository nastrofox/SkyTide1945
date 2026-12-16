#ifndef AIV_LIST_H
#define AIV_LIST_H

#include <stdbool.h>
#include <stddef.h>

typedef struct aiv_list_node {
    void* data;
    struct aiv_list_node* next;
} aiv_list_node_t;

typedef struct aiv_list {
    aiv_list_node_t* head;
    aiv_list_node_t* tail;
    size_t count;
} aiv_list_t;

/// @brief Inizializza una lista vuota
void   aiv_list_init(aiv_list_t* list);

/// @brief Aggiunge in coda (tail). false se manca memoria
bool   aiv_list_add(aiv_list_t* list, void* item);

/// @brief Aggiunge in testa (head). false se manca memoria
bool   aiv_list_push_front(aiv_list_t* list, void* item);

/// @brief Toglie il primo nodo e restituisce il suo dato (NULL se vuota)
void*  aiv_list_pop_front(aiv_list_t* list);

/// @brief Restituisce il primo dato senza toglierlo (NULL se vuota)
void*  aiv_list_peek_front(const aiv_list_t* list);

/// @brief Rimuove il primo nodo che contiene `item`. false se non trovato
bool   aiv_list_remove(aiv_list_t* list, void* item);

bool   aiv_list_contains(const aiv_list_t* list, const void* item);
bool   aiv_list_is_empty(const aiv_list_t* list);
size_t aiv_list_count(const aiv_list_t* list);

/// @brief Libera tutti i nodi (non i dati!) e lascia la lista vuota
void   aiv_list_destroy(aiv_list_t* list);

#endif
