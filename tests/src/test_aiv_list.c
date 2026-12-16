#define CLOVE_SUITE_NAME AivListTest
#include "clove-unit.h"
#include "aiv_list.h"

static aiv_list_t list;
static int a = 1, b = 2, c = 3;

CLOVE_SUITE_SETUP() {
    aiv_list_init(&list);
}

CLOVE_SUITE_TEARDOWN() {
    aiv_list_destroy(&list);
}

CLOVE_TEST(InitCreatesEmptyList) {
    CLOVE_IS_TRUE(aiv_list_is_empty(&list));
    CLOVE_SIZET_EQ(0, aiv_list_count(&list));
    CLOVE_NULL(aiv_list_peek_front(&list));
    CLOVE_NULL(aiv_list_pop_front(&list));
}

CLOVE_TEST(AddAndPopWorkAsFifoQueue) {
    aiv_list_add(&list, &a);
    aiv_list_add(&list, &b);
    aiv_list_add(&list, &c);
    CLOVE_SIZET_EQ(3, aiv_list_count(&list));

    CLOVE_PTR_EQ(&a, aiv_list_pop_front(&list));
    CLOVE_PTR_EQ(&b, aiv_list_pop_front(&list));
    CLOVE_PTR_EQ(&c, aiv_list_pop_front(&list));
    CLOVE_IS_TRUE(aiv_list_is_empty(&list));
}

CLOVE_TEST(PushFrontInsertsAtHead) {
    aiv_list_add(&list, &b);
    aiv_list_push_front(&list, &a);

    CLOVE_PTR_EQ(&a, aiv_list_peek_front(&list));
    CLOVE_SIZET_EQ(2, aiv_list_count(&list));
}

CLOVE_TEST(PeekDoesNotRemove) {
    aiv_list_add(&list, &a);
    CLOVE_PTR_EQ(&a, aiv_list_peek_front(&list));
    CLOVE_SIZET_EQ(1, aiv_list_count(&list));
}

CLOVE_TEST(RemoveMiddleItemKeepsOrder) {
    aiv_list_add(&list, &a);
    aiv_list_add(&list, &b);
    aiv_list_add(&list, &c);

    CLOVE_IS_TRUE(aiv_list_remove(&list, &b));
    CLOVE_IS_FALSE(aiv_list_contains(&list, &b));
    CLOVE_PTR_EQ(&a, aiv_list_pop_front(&list));
    CLOVE_PTR_EQ(&c, aiv_list_pop_front(&list));
}

CLOVE_TEST(RemoveTailUpdatesTail) {
    aiv_list_add(&list, &a);
    aiv_list_add(&list, &b);
    CLOVE_IS_TRUE(aiv_list_remove(&list, &b));

    aiv_list_add(&list, &c);
    CLOVE_PTR_EQ(&a, aiv_list_pop_front(&list));
    CLOVE_PTR_EQ(&c, aiv_list_pop_front(&list));
    CLOVE_IS_TRUE(aiv_list_is_empty(&list));
}

CLOVE_TEST(RemoveMissingItemFails) {
    aiv_list_add(&list, &a);
    CLOVE_IS_FALSE(aiv_list_remove(&list, &b));
    CLOVE_SIZET_EQ(1, aiv_list_count(&list));
}

CLOVE_TEST(ContainsFindsItems) {
    aiv_list_add(&list, &a);
    aiv_list_add(&list, &c);
    CLOVE_IS_TRUE(aiv_list_contains(&list, &a));
    CLOVE_IS_TRUE(aiv_list_contains(&list, &c));
    CLOVE_IS_FALSE(aiv_list_contains(&list, &b));
}

CLOVE_TEST(DestroyEmptiesTheList) {
    aiv_list_add(&list, &a);
    aiv_list_add(&list, &b);
    aiv_list_destroy(&list);

    CLOVE_IS_TRUE(aiv_list_is_empty(&list));
    CLOVE_NULL(list.head);
    CLOVE_NULL(list.tail);
}
