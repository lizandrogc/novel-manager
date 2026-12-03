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

static void write_file(const char *content) {
    FILE *file = fopen(TEST_PATH, "w");
    check(file != NULL);

    int written = fputs(content, file);
    check(written >= 0);

    int closed = fclose(file);
    check(closed == 0);
}

static void check_invalid_load(const char *content) {
    CurrentReads current;
    CompletedReads completed;
    NextReads next;
    FavoritesReads favorites;

    current_reads_init(&current);
    completed_reads_init(&completed);
    next_reads_init(&next);
    favorites_reads_init(&favorites);

    write_file(content);

    bool loaded = storage_load(TEST_PATH,
        &current, &completed, &next, &favorites
    );
    check(loaded == false);

    current_reads_free(&current);
    completed_reads_free(&completed);
    next_reads_free(&next);
    favorites_reads_clear(&favorites);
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

    // Load empty library
    CurrentReads loaded_current;
    CompletedReads loaded_completed;
    NextReads loaded_next;
    FavoritesReads loaded_favorites;

    current_reads_init(&loaded_current);
    completed_reads_init(&loaded_completed);
    next_reads_init(&loaded_next);
    favorites_reads_init(&loaded_favorites);

    bool loaded = storage_load(TEST_PATH,
        &loaded_current, &loaded_completed, &loaded_next, &loaded_favorites
    );
    check(loaded);
    check(loaded_current.head == NULL);
    check(loaded_completed.head == NULL);
    check(loaded_next.head == NULL);
    check(loaded_favorites.length == 0);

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

    // Load full library
    loaded = storage_load(TEST_PATH,
        &loaded_current, &loaded_completed, &loaded_next, &loaded_favorites
    );
    check(loaded);

    // Current reads
    check(loaded_current.head != NULL);
    check(loaded_current.head->novel.id == 1);
    check(strcmp(loaded_current.head->novel.title, "A Will Eternal") == 0);
    check(strcmp(loaded_current.head->novel.author, "Er Gen") == 0);
    check(loaded_current.head->novel.total_chapters == 1319);
    check(loaded_current.head->novel.read_chapters == 300);
    check(loaded_current.head->novel.status == READING);
    check(loaded_current.head->next != NULL);
    check(loaded_current.head->next->novel.id == 2);
    check(loaded_current.head->next->novel.status == NOT_STARTED);
    check(loaded_current.tail == loaded_current.head->next);

    // Completed reads
    check(loaded_completed.head != NULL);
    check(loaded_completed.head->novel.id == 3);
    check(loaded_completed.head->novel.read_chapters == 2094);
    check(loaded_completed.head->novel.status == COMPLETED);

    // Next reads
    check(loaded_next.head != NULL);
    check(loaded_next.head->novel.id == 4);
    check(loaded_next.head->novel.read_chapters == 0);
    check(loaded_next.head->novel.status == NOT_STARTED);
    check(loaded_next.head->next != NULL);
    check(loaded_next.head->next->novel.id == 5);
    check(loaded_next.tail == loaded_next.head->next);

    // Favorites
    check(loaded_favorites.length == 2);
    check(loaded_favorites.ids[0] == 3);
    check(loaded_favorites.ids[1] == 1);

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

    // Free loaded collections
    current_reads_free(&loaded_current);
    completed_reads_free(&loaded_completed);
    next_reads_free(&loaded_next);
    favorites_reads_clear(&loaded_favorites);

    // Incomplete novel
    check_invalid_load(
        "[CURRENT_READS]\nid=1\ntitle=Incomplete\n"
    );

    // Missing fields
    check_invalid_load(
        "[CURRENT_READS]\nid=1\n---\n"
    );

    // Incomplete novel before section change
    check_invalid_load(
        "[CURRENT_READS]\nid=1\n[COMPLETED_READS]\n"
    );

    // Invalid status
    check_invalid_load(
        "[CURRENT_READS]\n"
        "id=1\ntitle=Novel\nauthor=Author\n"
        "total_chapters=10\nread_chapters=2\nstatus=INVALID\n---\n"
    );

    // Invalid favorite
    check_invalid_load(
        "[FAVORITES]\nnot_a_number\n"
    );

    // Remove test file
    int removed = remove(TEST_PATH);
    check(removed == 0);

    // Missing file
    CurrentReads missing_current;
    CompletedReads missing_completed;
    NextReads missing_next;
    FavoritesReads missing_favorites;

    current_reads_init(&missing_current);
    completed_reads_init(&missing_completed);
    next_reads_init(&missing_next);
    favorites_reads_init(&missing_favorites);

    loaded = storage_load(TEST_PATH,
        &missing_current, &missing_completed, &missing_next, &missing_favorites
    );
    check(loaded);
    check(missing_current.head == NULL);
    check(missing_completed.head == NULL);
    check(missing_next.head == NULL);
    check(missing_favorites.length == 0);

    printf("All storage tests passed!\n");

    return 0;
}