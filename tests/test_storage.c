
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage.h"

#define TEST_PATH "tests/storage_test_output.txt"

static void check(bool condition) {
    assert(condition);

    if (!condition) {
        fprintf(stderr, "Test failed!\n");
        exit(EXIT_FAILURE);
    }
}

static void check_file(const char *expected) {
    FILE *file = fopen(TEST_PATH, "r");
    check(file != NULL);

    char actual[2048];
    size_t count = fread(actual, 1, sizeof actual - 1, file);

    check(ferror(file) == 0);
    check(feof(file) != 0);
    actual[count] = '\0';

    int closed = fclose(file);
    check(closed == 0);
    check(strcmp(actual, expected) == 0);
}

int main(void) {
    CurrentReads current;
    CompletedReads completed;
    NextReads next;
    FavoritesReads favorites;

    current_reads_init(&current);
    completed_reads_init(&completed);
    next_reads_init(&next);
    favorites_reads_init(&favorites);

    // Empty library
    bool saved = storage_save(TEST_PATH,
        &current, &completed, &next, &favorites
    );

    check(saved);

    check_file(
        "[CURRENT_READS]\n"
        "[COMPLETED_READS]\n"
        "[NEXT_READS]\n"
        "[FAVORITES]\n"
    );

    // Insert novels into all collections
    bool inserted = current_reads_insert(
        &current, "Er Gen", "A Will Eternal", 1, 1319, 300
    );
    check(inserted);

    inserted = current_reads_insert(
        &current, "Author Two", "Starting Novel", 2, 400, 0
    );
    check(inserted);

    inserted = completed_reads_insert(
        &completed, "Er Gen", "Renegade Immortal", 3, 2094, 2094
    );
    check(inserted);

    inserted = next_reads_insert(
        &next, "Author Four", "Next One", 4, 100
    );
    check(inserted);

    inserted = next_reads_insert(
        &next, "Author Five", "Next Two", 5, 250
    );
    check(inserted);

    inserted = favorites_reads_insert(&favorites, 3);
    check(inserted);

    inserted = favorites_reads_insert(&favorites, 1);
    check(inserted);

    // Save full library
    saved = storage_save(TEST_PATH,
        &current, &completed, &next, &favorites
    );

    check(saved);

    // Check saved data and order
    check_file(
        "[CURRENT_READS]\n"
        "id=1\ntitle=A Will Eternal\nauthor=Er Gen\n"
        "total_chapters=1319\nread_chapters=300\nstatus=READING\n---\n"
        "id=2\ntitle=Starting Novel\nauthor=Author Two\n"
        "total_chapters=400\nread_chapters=0\nstatus=NOT_STARTED\n---\n"
        "[COMPLETED_READS]\n"
        "id=3\ntitle=Renegade Immortal\nauthor=Er Gen\n"
        "total_chapters=2094\nread_chapters=2094\nstatus=COMPLETED\n---\n"
        "[NEXT_READS]\n"
        "id=4\ntitle=Next One\nauthor=Author Four\n"
        "total_chapters=100\nread_chapters=0\nstatus=NOT_STARTED\n---\n"
        "id=5\ntitle=Next Two\nauthor=Author Five\n"
        "total_chapters=250\nread_chapters=0\nstatus=NOT_STARTED\n---\n"
        "[FAVORITES]\n3\n1\n"
    );

    // Save does not change the collections
    check(current.head->novel.read_chapters == 300);
    check(current.head->next->novel.id == 2);
    check(completed.head->novel.id == 3);
    check(next.head->novel.id == 4);
    check(next.tail->novel.id == 5);
    check(favorites.length == 2);

    // Invalid file path
    saved = storage_save("",
        &current, &completed, &next, &favorites
    );

    check(saved == false);

    // Invalid novel status
    current.head->novel.status = (ReadingStatus)99;

    saved = storage_save(TEST_PATH,
        &current, &completed, &next, &favorites
    );

    check(saved == false);

    // Free all collections
    current_reads_free(&current);
    completed_reads_free(&completed);
    next_reads_free(&next);
    favorites_reads_clear(&favorites);

    // Remove test file
    int removed = remove(TEST_PATH);
    check(removed == 0);

    printf("All storage_save tests passed!\n");

    return 0;
}