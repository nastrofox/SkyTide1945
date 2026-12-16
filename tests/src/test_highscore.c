#define CLOVE_SUITE_NAME HighscoreTest
#include <stdio.h>
#include "clove-unit.h"
#include "highscore.h"

#define TEST_FILE "test_highscores.txt"

static highscore_table_t table;

CLOVE_SUITE_SETUP() {
    highscore_init(&table, 3);
}

CLOVE_SUITE_TEARDOWN() {
    highscore_destroy(&table);
    remove(TEST_FILE);
}

CLOVE_TEST(EmptyTable) {
    CLOVE_SIZET_EQ(0, highscore_count(&table));
    CLOVE_INT_EQ(0, highscore_get(&table, 0));
    CLOVE_IS_TRUE(highscore_qualifies(&table, 100));
    CLOVE_IS_FALSE(highscore_qualifies(&table, 0));
}

CLOVE_TEST(ScoresAreSortedFromBest) {
    highscore_submit(&table, 100);
    highscore_submit(&table, 300);
    highscore_submit(&table, 200);

    CLOVE_INT_EQ(300, highscore_get(&table, 0));
    CLOVE_INT_EQ(200, highscore_get(&table, 1));
    CLOVE_INT_EQ(100, highscore_get(&table, 2));
}

CLOVE_TEST(SubmitReturnsRank) {
    CLOVE_INT_EQ(0, highscore_submit(&table, 100));
    CLOVE_INT_EQ(0, highscore_submit(&table, 300));
    CLOVE_INT_EQ(1, highscore_submit(&table, 200));
}

CLOVE_TEST(OnlyTheBestEntriesAreKept) {
    highscore_submit(&table, 100);
    highscore_submit(&table, 200);
    highscore_submit(&table, 300);
    highscore_submit(&table, 400);

    CLOVE_SIZET_EQ(3, highscore_count(&table));
    CLOVE_INT_EQ(400, highscore_get(&table, 0));
    CLOVE_INT_EQ(200, highscore_get(&table, 2));
    CLOVE_INT_EQ(-1, highscore_submit(&table, 50));
}

CLOVE_TEST(QualifiesOnlyIfBetterThanLast) {
    highscore_submit(&table, 100);
    highscore_submit(&table, 200);
    highscore_submit(&table, 300);

    CLOVE_IS_FALSE(highscore_qualifies(&table, 100));
    CLOVE_IS_TRUE(highscore_qualifies(&table, 101));
}

CLOVE_TEST(SaveAndLoadRoundTrip) {
    highscore_submit(&table, 1500);
    highscore_submit(&table, 500);
    CLOVE_IS_TRUE(highscore_save(&table, TEST_FILE));

    highscore_table_t loaded;
    highscore_init(&loaded, 3);
    CLOVE_IS_TRUE(highscore_load(&loaded, TEST_FILE));
    CLOVE_SIZET_EQ(2, highscore_count(&loaded));
    CLOVE_INT_EQ(1500, highscore_get(&loaded, 0));
    CLOVE_INT_EQ(500, highscore_get(&loaded, 1));
    highscore_destroy(&loaded);
}

CLOVE_TEST(LoadMissingFileFails) {
    CLOVE_IS_FALSE(highscore_load(&table, "file_che_non_esiste.txt"));
    CLOVE_SIZET_EQ(0, highscore_count(&table));
}
