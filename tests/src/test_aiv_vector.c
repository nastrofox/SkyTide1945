#define CLOVE_SUITE_NAME AivVectorTest
#include "clove-unit.h"
#include "aiv_vector.h"

static aiv_vector_t vec;

CLOVE_SUITE_SETUP() {
    aiv_vector_init(&vec, sizeof(int));
}

CLOVE_SUITE_TEARDOWN() {
    aiv_vector_destroy(&vec);
}

static void add_ints(const int* values, size_t count) {
    for (size_t i = 0; i < count; i++) {
        aiv_vector_add(&vec, &values[i]);
    }
}

static int compare_int_asc(const void* a, const void* b) {
    return *(const int*)a - *(const int*)b;
}

CLOVE_TEST(InitCreatesEmptyVector) {
    CLOVE_SIZET_EQ(0, aiv_vector_count(&vec));
    CLOVE_IS_TRUE(aiv_vector_is_empty(&vec));
    CLOVE_NULL(vec.items);
}

CLOVE_TEST(AddStoresACopyOfTheValue) {
    int value = 42;
    CLOVE_IS_TRUE(aiv_vector_add(&vec, &value));
    value = 7;

    CLOVE_SIZET_EQ(1, aiv_vector_count(&vec));
    CLOVE_INT_EQ(42, *(int*)aiv_vector_at(&vec, 0));
}

CLOVE_TEST(AddGrowsCapacityAutomatically) {
    for (int i = 0; i < 100; i++) {
        aiv_vector_add(&vec, &i);
    }
    CLOVE_SIZET_EQ(100, aiv_vector_count(&vec));
    CLOVE_SIZET_GTE(vec.capacity, 100);   // in clove-unit GTE(a, b) significa a >= b
    CLOVE_INT_EQ(0, *(int*)aiv_vector_at(&vec, 0));
    CLOVE_INT_EQ(99, *(int*)aiv_vector_at(&vec, 99));
}

CLOVE_TEST(AtOutOfBoundsReturnsNull) {
    int value = 1;
    aiv_vector_add(&vec, &value);
    CLOVE_NULL(aiv_vector_at(&vec, 1));
    CLOVE_NULL(aiv_vector_at(&vec, 1000));
}

CLOVE_TEST(ReserveDoesNotChangeCount) {
    CLOVE_IS_TRUE(aiv_vector_reserve(&vec, 50));
    CLOVE_SIZET_EQ(50, vec.capacity);
    CLOVE_SIZET_EQ(0, aiv_vector_count(&vec));
}

CLOVE_TEST(SetReplacesValue) {
    int values[] = { 1, 2, 3 };
    add_ints(values, 3);
    int replacement = 20;

    CLOVE_IS_TRUE(aiv_vector_set(&vec, 1, &replacement));
    CLOVE_INT_EQ(20, *(int*)aiv_vector_at(&vec, 1));
    CLOVE_IS_FALSE(aiv_vector_set(&vec, 3, &replacement));
}

CLOVE_TEST(RemoveAtShiftsFollowingItems) {
    int values[] = { 10, 20, 30, 40 };
    add_ints(values, 4);

    CLOVE_IS_TRUE(aiv_vector_remove_at(&vec, 1));
    CLOVE_SIZET_EQ(3, aiv_vector_count(&vec));
    CLOVE_INT_EQ(10, *(int*)aiv_vector_at(&vec, 0));
    CLOVE_INT_EQ(30, *(int*)aiv_vector_at(&vec, 1));
    CLOVE_INT_EQ(40, *(int*)aiv_vector_at(&vec, 2));
    CLOVE_IS_FALSE(aiv_vector_remove_at(&vec, 3));
}

CLOVE_TEST(PopReturnsLastItem) {
    int values[] = { 5, 6, 7 };
    add_ints(values, 3);
    int out = 0;

    CLOVE_IS_TRUE(aiv_vector_pop(&vec, &out));
    CLOVE_INT_EQ(7, out);
    CLOVE_SIZET_EQ(2, aiv_vector_count(&vec));
}

CLOVE_TEST(PopOnEmptyVectorFails) {
    int out = 123;
    CLOVE_IS_FALSE(aiv_vector_pop(&vec, &out));
    CLOVE_INT_EQ(123, out);
}

CLOVE_TEST(ClearKeepsMemoryButEmpties) {
    int values[] = { 1, 2, 3 };
    add_ints(values, 3);
    size_t capacity = vec.capacity;

    aiv_vector_clear(&vec);
    CLOVE_SIZET_EQ(0, aiv_vector_count(&vec));
    CLOVE_SIZET_EQ(capacity, vec.capacity);
}

CLOVE_TEST(BubbleSortOrdersItems) {
    int values[] = { 5, 1, 4, 2, 3 };
    add_ints(values, 5);

    aiv_vector_sort_bubble(&vec, compare_int_asc);
    for (int i = 0; i < 5; i++) {
        CLOVE_INT_EQ(i + 1, *(int*)aiv_vector_at(&vec, (size_t)i));
    }
}

CLOVE_TEST(QuickSortOrdersItemsWithDuplicates) {
    int values[] = { 9, 3, 7, 3, -2, 8, 0, 9, 1, 5, 3, 100, -50 };
    const size_t count = sizeof(values) / sizeof(values[0]);
    add_ints(values, count);

    aiv_vector_sort_quick(&vec, compare_int_asc);
    CLOVE_SIZET_EQ(count, aiv_vector_count(&vec));
    CLOVE_INT_EQ(-50, *(int*)aiv_vector_at(&vec, 0));
    CLOVE_INT_EQ(100, *(int*)aiv_vector_at(&vec, count - 1));
    for (size_t i = 1; i < count; i++) {
        CLOVE_INT_LTE(*(int*)aiv_vector_at(&vec, i - 1), *(int*)aiv_vector_at(&vec, i));
    }
}

CLOVE_TEST(QuickSortOnEmptyVectorDoesNothing) {
    aiv_vector_sort_quick(&vec, compare_int_asc);
    CLOVE_SIZET_EQ(0, aiv_vector_count(&vec));
}

CLOVE_TEST(DestroyReleasesEverything) {
    int value = 1;
    aiv_vector_add(&vec, &value);
    aiv_vector_destroy(&vec);

    CLOVE_NULL(vec.items);
    CLOVE_SIZET_EQ(0, vec.count);
    CLOVE_SIZET_EQ(0, vec.capacity);
}
