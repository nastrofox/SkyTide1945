#include "aiv_list.h"

#include <stdlib.h>

void aiv_list_init(aiv_list_t* list) {
    if (!list) return;
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
}

static aiv_list_node_t* node_new(void* item) {
    aiv_list_node_t* node = malloc(sizeof(aiv_list_node_t));
    if (!node) return NULL;
    node->data = item;
    node->next = NULL;
    return node;
}

bool aiv_list_add(aiv_list_t* list, void* item) {
    if (!list) return false;
    aiv_list_node_t* node = node_new(item);
    if (!node) return false;

    if (aiv_list_is_empty(list)) {
        list->head = node;
        list->tail = node;
    } else {
        list->tail->next = node;
        list->tail = node;
    }
    list->count++;
    return true;
}

bool aiv_list_push_front(aiv_list_t* list, void* item) {
    if (!list) return false;
    aiv_list_node_t* node = node_new(item);
    if (!node) return false;

    node->next = list->head;
    list->head = node;
    if (!list->tail) list->tail = node;
    list->count++;
    return true;
}

void* aiv_list_pop_front(aiv_list_t* list) {
    if (!list || !list->head) return NULL;

    aiv_list_node_t* first = list->head;
    void* data = first->data;

    list->head = first->next;
    if (!list->head) list->tail = NULL;
    list->count--;

    free(first);
    return data;
}

void* aiv_list_peek_front(const aiv_list_t* list) {
    if (!list || !list->head) return NULL;
    return list->head->data;
}

bool aiv_list_remove(aiv_list_t* list, void* item) {
    if (!list) return false;

    aiv_list_node_t* previous = NULL;
    aiv_list_node_t* current = list->head;
    while (current) {
        if (current->data == item) {
            if (previous) previous->next = current->next;
            else          list->head = current->next;

            if (current == list->tail) list->tail = previous;

            free(current);
            list->count--;
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

bool aiv_list_contains(const aiv_list_t* list, const void* item) {
    if (!list) return false;
    for (aiv_list_node_t* node = list->head; node; node = node->next) {
        if (node->data == item) return true;
    }
    return false;
}

bool aiv_list_is_empty(const aiv_list_t* list) {
    return !list || list->head == NULL;
}

size_t aiv_list_count(const aiv_list_t* list) {
    return list ? list->count : 0;
}

void aiv_list_destroy(aiv_list_t* list) {
    if (!list) return;
    aiv_list_node_t* current = list->head;
    while (current) {
        aiv_list_node_t* next = current->next;   // va salvato PRIMA della free
        free(current);
        current = next;
    }
    aiv_list_init(list);
}
