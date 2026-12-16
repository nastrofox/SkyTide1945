#define CLOVE_SUITE_NAME AivDictionaryTest
#include <stdio.h>
#include <string.h>
#include "clove-unit.h"
#include "aiv_dictionary.h"

static aiv_dictionary_t dict;
static int one = 1, two = 2, three = 3;

CLOVE_SUITE_SETUP() {
    aiv_dictionary_init(&dict);
}

CLOVE_SUITE_TEARDOWN() {
    aiv_dictionary_destroy(&dict);
}

CLOVE_TEST(PutAndGetString) {
    CLOVE_IS_TRUE(aiv_dictionary_put_str(&dict, "player", &one));
    CLOVE_PTR_EQ(&one, aiv_dictionary_get_str(&dict, "player"));
    CLOVE_SIZET_EQ(1, aiv_dictionary_count(&dict));
}

CLOVE_TEST(GetMissingKeyReturnsNull) {
    aiv_dictionary_put_str(&dict, "player", &one);
    CLOVE_NULL(aiv_dictionary_get_str(&dict, "enemy"));
    CLOVE_IS_FALSE(aiv_dictionary_contains(&dict, "enemy", 5));
}

CLOVE_TEST(PutSameKeyReplacesValue) {
    aiv_dictionary_put_str(&dict, "boss", &one);
    aiv_dictionary_put_str(&dict, "boss", &two);

    CLOVE_PTR_EQ(&two, aiv_dictionary_get_str(&dict, "boss"));
    CLOVE_SIZET_EQ(1, aiv_dictionary_count(&dict));
}

CLOVE_TEST(KeyIsCopied) {
    char key[16];
    strcpy(key, "water");
    aiv_dictionary_put_str(&dict, key, &one);

    strcpy(key, "XXXXX");
    CLOVE_PTR_EQ(&one, aiv_dictionary_get_str(&dict, "water"));
    CLOVE_NULL(aiv_dictionary_get_str(&dict, "XXXXX"));
}

CLOVE_TEST(BinaryKeysWork) {
    int key_a = 10;
    int key_b = 20;
    aiv_dictionary_put(&dict, &key_a, sizeof(int), &one);
    aiv_dictionary_put(&dict, &key_b, sizeof(int), &two);

    int lookup = 20;
    CLOVE_PTR_EQ(&two, aiv_dictionary_get(&dict, &lookup, sizeof(int)));
}

CLOVE_TEST(RemoveDeletesOnlyThatKey) {
    aiv_dictionary_put_str(&dict, "a", &one);
    aiv_dictionary_put_str(&dict, "b", &two);

    CLOVE_IS_TRUE(aiv_dictionary_remove(&dict, "a", 1));
    CLOVE_IS_FALSE(aiv_dictionary_remove(&dict, "a", 1));
    CLOVE_NULL(aiv_dictionary_get_str(&dict, "a"));
    CLOVE_PTR_EQ(&two, aiv_dictionary_get_str(&dict, "b"));
    CLOVE_SIZET_EQ(1, aiv_dictionary_count(&dict));
}

CLOVE_TEST(GrowsAndKeepsAllKeys) {
    static int values[200];
    char key[32];
    for (int i = 0; i < 200; i++) {
        values[i] = i;
        snprintf(key, sizeof(key), "sprite_%d", i);
        CLOVE_IS_TRUE(aiv_dictionary_put_str(&dict, key, &values[i]));
    }

    CLOVE_SIZET_EQ(200, aiv_dictionary_count(&dict));
    CLOVE_SIZET_GT(dict.hashmap_size, 16);
    for (int i = 0; i < 200; i++) {
        snprintf(key, sizeof(key), "sprite_%d", i);
        int* value = aiv_dictionary_get_str(&dict, key);
        CLOVE_NOT_NULL(value);
        CLOVE_INT_EQ(i, *value);
    }
}

static void sum_values(const void* key, size_t key_size, void* value, void* user_data) {
    (void)key;
    (void)key_size;
    *(int*)user_data += *(int*)value;
}

CLOVE_TEST(ForeachVisitsEveryPair) {
    aiv_dictionary_put_str(&dict, "one", &one);
    aiv_dictionary_put_str(&dict, "two", &two);
    aiv_dictionary_put_str(&dict, "three", &three);

    int sum = 0;
    aiv_dictionary_foreach(&dict, sum_values, &sum);
    CLOVE_INT_EQ(6, sum);
}

CLOVE_TEST(HashIsDeterministic) {
    size_t first = aiv_dictionary_djb33x_hash("explosion", 9);
    size_t second = aiv_dictionary_djb33x_hash("explosion", 9);
    CLOVE_SIZET_EQ(first, second);
}
