#include <stdio.h>
#include <stdbool.h> 
#include <errno.h>
#include <string.h>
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

bool storage_load(const char *path,
    CurrentReads *current,
    CompletedReads *completed,
    NextReads *next,
    FavoritesReads *favorites
) {
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        if (errno == ENOENT) {
            return true;
        }

        return false;
    }

    char buffer[1000];
    char current_section[32] = "";
    Novel NovelTemp = {0};

    bool id_success = false;
    bool title_success = false;
    bool author_success = false;
    bool total_success = false;
    bool read_success = false;
    bool status_success = false;

    while (fgets(buffer, sizeof buffer, file) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';

        if ((strcmp(buffer, "[CURRENT_READS]") == 0) || 
            (strcmp(buffer, "[COMPLETED_READS]") == 0) ||
            (strcmp(buffer, "[NEXT_READS]") == 0) || 
            (strcmp(buffer, "[FAVORITES]") == 0)) 
        {
            if (id_success || title_success || author_success ||
                total_success || read_success || status_success)
            {
                fclose(file);
                return false;   
            }

            strcpy(current_section, buffer); 
            continue;     
        }

        if (strcmp(current_section, "[FAVORITES]") == 0) {
            i32 id;
            if (sscanf(buffer, "%d", &id) != 1) {
                fclose(file);
                return false;
            }

            if (!favorites_reads_insert(favorites, id))
            {
                fclose(file);
                return false;
            } 
        }
        
        if ((strcmp(current_section, "[CURRENT_READS]") == 0) || 
            (strcmp(current_section, "[COMPLETED_READS]") == 0) ||
            (strcmp(current_section, "[NEXT_READS]") == 0)) 
        {
            if (strncmp(buffer, "id=", 3) == 0) {
                    if (sscanf(buffer, "id=%d", &NovelTemp.id) != 1) {
                        fclose(file);
                        return false;
                    }
                    else id_success = true;
                }
            
            if (strncmp(buffer, "title=", 6) == 0) {
                    if (sscanf(buffer, "title=%99[^\n]", NovelTemp.title) != 1) {
                        fclose(file);
                        return false;
                    }
                    else title_success = true;
                }

            if (strncmp(buffer, "author=", 7) == 0) {
                if (sscanf(buffer, "author=%99[^\n]", NovelTemp.author) != 1) {
                    fclose(file);
                    return false;
                }
                else author_success = true;
            }

            if (strncmp(buffer, "total_chapters=", 15) == 0) {
                if (sscanf(buffer, "total_chapters=%d", &NovelTemp.total_chapters) != 1) {
                    fclose(file);
                    return false;
                }
                else total_success = true;
            }

            if (strncmp(buffer, "read_chapters=", 14) == 0) {
                if (sscanf(buffer, "read_chapters=%d", &NovelTemp.read_chapters) != 1) {
                    fclose(file);
                    return false;
                }
                else read_success = true;
            }

            if (strncmp(buffer, "status=", 7) == 0) {
                char status_text[13];
                if (sscanf(buffer, "status=%12[^\n]", status_text) != 1) {
                    fclose(file);
                    return false;
                }

                if (strcmp(status_text, "NOT_STARTED") == 0) {
                    NovelTemp.status = NOT_STARTED;
                    status_success = true;
                }
        
                else if (strcmp(status_text, "READING") == 0) {
                    NovelTemp.status = READING;
                    status_success = true;
                }

                else if (strcmp(status_text, "COMPLETED") == 0) {
                    NovelTemp.status = COMPLETED;
                    status_success = true;
                } 

                else {
                    fclose(file);
                    return false;
                }
            } 
            
            if (strcmp(buffer, "---") == 0) {
                if (id_success && title_success && author_success &&
                    total_success && read_success && status_success) 
                {   
                    if (strcmp(current_section, "[CURRENT_READS]") == 0) {
                        if (!current_reads_insert(current, 
                            NovelTemp.author, NovelTemp.title, 
                            NovelTemp.id, NovelTemp.total_chapters, 
                            NovelTemp.read_chapters))
                        {
                            fclose(file);
                            return false;
                        } 
                    }

                    else if (strcmp(current_section, "[COMPLETED_READS]") == 0) {
                        if (!completed_reads_insert(completed, 
                            NovelTemp.author, NovelTemp.title, 
                            NovelTemp.id, NovelTemp.total_chapters, 
                            NovelTemp.read_chapters))
                        {
                            fclose(file);
                            return false;
                        } 
                    }

                    else {
                        if (!next_reads_insert(next, 
                            NovelTemp.author, NovelTemp.title, 
                            NovelTemp.id, NovelTemp.total_chapters))
                        {
                            fclose(file);
                            return false;
                        } 
                    }
                } 

                else {
                    fclose(file);
                    return false;
                }
                
                    NovelTemp = (Novel){0};
                    id_success = false;
                    title_success = false;
                    author_success = false;
                    total_success = false;
                    read_success = false;
                    status_success = false;
                } 
            }
        }

    if (id_success || title_success || author_success ||
        total_success || read_success || status_success)
    {
        fclose(file);
        return false;   
    }
    
    if (ferror(file)) {
        fclose(file);
        return false;     
    } 

    if (fclose(file) != 0) return false;

    return true;
}