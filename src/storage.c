#include <stdio.h>
#include <stdbool.h> 
#include "storage.h"
#include "int_types.h"
#include "novel_types.h"


static bool storage_write_novel(
    FILE *file, const Novel *novel) {

    if (fprintf(file, "id=%d\n", novel->id) < 0) return false;
    if (fprintf(file, "title=%s\n", novel->title) < 0) return false;
    if (fprintf(file, "author=%s\n", novel->author) < 0) return false;
    if (fprintf(file, "total_chapters=%d\n", novel->total_chapters) < 0) return false;
    if (fprintf(file, "read_chapters=%d\n", novel->read_chapters) < 0) return false;
    
    const char *status_text;

    switch (novel->status) {
        case NOT_STARTED:
            status_text = "NOT_STARTED";
            break;
        
        case READING:
            status_text = "READING";
            break;

        case COMPLETED:
            status_text = "COMPLETED";
            break;

        default:
            return false;
    }

    if (fprintf(file, "status=%s\n", status_text) < 0) return false;

    if (fprintf(file, "---\n") < 0) return false;

    return true;
}

bool storage_save(const char *path,
    const CurrentReads *current,
    const CompletedReads *completed,
    const NextReads *next,
    const FavoritesReads *favorites) {

    FILE *file = fopen(path, "w");

    if (!file) return false;

    // CURRENT_READS
    if (fprintf(file, "[CURRENT_READS]\n") < 0) {
        fclose(file);
        return false;
    }

    const Node *current_reads = current->head;

    while (current_reads != NULL) {
        if (storage_write_novel(file, &current_reads->novel) == false) {
            fclose(file);
            return false;
        }

        current_reads = current_reads->next;
    }
    
    // COMPLETED_READS
    if (fprintf(file, "[COMPLETED_READS]\n") < 0) {
        fclose(file);
        return false;
    }

    const CompletedNode *completed_reads = completed->head;

    while (completed_reads != NULL) {
        if (storage_write_novel(file, &completed_reads->novel) == false) {
            fclose(file);
            return false;
        }

        completed_reads = completed_reads->next;
    }

    // NEXT_READS
    if (fprintf(file, "[NEXT_READS]\n") < 0) {
        fclose(file);
        return false;
    }

    const NextNode *next_reads = next->head;

    while (next_reads != NULL) {
        if (storage_write_novel(file, &next_reads->novel) == false) {
            fclose(file);
            return false;
        }

        next_reads = next_reads->next;
    }

    // FAVORITES
    if (fprintf(file, "[FAVORITES]\n") < 0) {
        fclose(file);
        return false;
    }

    for (size_t i = 0; i < favorites->length; i++) {
        if (fprintf(file, "%d\n", favorites->ids[i]) < 0) {
            fclose(file);
            return false;
        }
    }

    if (fclose(file) < 0) return false;
    
    return true;
}