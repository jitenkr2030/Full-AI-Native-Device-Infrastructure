/*
AutoAgent Enhanced File Search Module
Phase 1: Core Remote Desktop Foundation - Enhanced File System Navigation
Version: 1.0.0
Copyright 2025 AutoAgent Development Team
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <fnmatch.h>
#include <regex.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "autoagent_defines.h"

// Module state
static int g_filesearch_initialized = 0;
static pthread_t g_search_thread = 0;
static pthread_mutex_t g_search_mutex = PTHREAD_MUTEX_INITIALIZER;
static AIFileSearch g_ai_search_context = {0};
static int g_search_in_progress = 0;
static int g_max_search_results = 1000;
static char g_last_search_query[512] = {0};

// Search statistics
static int g_total_searches = 0;
static double g_avg_search_time_ms = 0.0;
static time_t g_last_search_time = 0;

// Function declarations
int filesystem_init(void);
int filesystem_cleanup(void);
int filesystem_start_search(const char* query, FileSearchResult* results, int max_results);
int filesystem_search_by_regex(const char* pattern, FileSearchResult* results, int max_results);
int filesystem_search_by_date(time_t start_date, time_t end_date, FileSearchResult* results, int max_results);
int filesystem_search_by_size(size_t min_size, size_t max_size, FileSearchResult* results, int max_results);
int filesystem_search_by_content(const char* content, FileSearchResult* results, int max_results);
int filesystem_cancel_search(void);
int filesystem_get_search_progress(void);
int filesystem_get_search_statistics(void);
int filesystem_navigate_directory(const char* path, FileSearchResult* results, int max_results);

// AI-powered search
static int ai_enhance_search_query(const char* natural_query, char* enhanced_query, size_t size);
static void ai_update_search_context(const char* query);
static int ai_suggest_filters(const char* query, int* filters, int max_filters);

// Search helper functions
static int search_files_recursive(const char* path, const char* pattern, 
                                 FileSearchResult* results, int max_results, int* count);
static int filter_file_by_criteria(const char* file_path, struct stat* st, 
                                  const char* pattern, size_t min_size, size_t max_size,
                                  time_t start_date, time_t end_date, const char* content);
static int compare_file_content(const char* file_path, const char* search_content);
static void update_search_stats(double elapsed_ms);

// Module initialization
int filesystem_init(void) {
    if (g_filesearch_initialized) {
        return 0;
    }

    printf("Initializing Enhanced File Search module...\n");

    // Initialize AI search context
    memset(&g_ai_search_context, 0, sizeof(AIFileSearch));
    g_ai_search_context.confidence_score = 0.7;  // Default confidence
    g_ai_search_context.learned_pattern = time(NULL);

    g_filesearch_initialized = 1;

    printf("Enhanced File Search module initialized successfully\n");
    printf("  Max search results: %d\n", g_max_search_results);
    printf("  AI search enabled: %s\n", 
           g_ai_search_context.confidence_score > 0.5 ? "yes" : "no");
    
    return 0;
}

// Cleanup function
int filesystem_cleanup(void) {
    if (!g_filesearch_initialized) {
        return 0;
    }

    printf("Cleaning up Enhanced File Search module...\n");

    // Cancel any ongoing search
    filesystem_cancel_search();

    g_filesearch_initialized = 0;
    printf("Enhanced File Search module cleaned up\n");
    
    return 0;
}

// Start enhanced file search
int filesystem_start_search(const char* query, FileSearchResult* results, int max_results) {
    if (!g_filesearch_initialized || !query || !results || max_results <= 0) {
        return -1;
    }

    // Cancel previous search if running
    if (g_search_in_progress) {
        filesystem_cancel_search();
    }

    printf("Starting enhanced file search: '%s'\n", query);

    // Enhance query with AI if confidence is high
    char enhanced_query[512] = {0};
    if (ai_enhance_search_query(query, enhanced_query, sizeof(enhanced_query)) == 0) {
        if (strlen(enhanced_query) > 0) {
            printf("Enhanced search query: '%s' (confidence: %.2f)\n", 
                   enhanced_query, g_ai_search_context.confidence_score);
        }
    }

    // Update search context
    ai_update_search_context(query);

    // Start search
    struct timeval start_time, end_time;
    gettimeofday(&start_time, NULL);

    g_search_in_progress = 1;
    int result_count = 0;

    // Perform search starting from current directory
    if (search_files_recursive(".", enhanced_query, results, max_results, &result_count) == 0) {
        // Search completed successfully
        printf("Search completed: %d results found\n", result_count);
    } else {
        printf("Search failed or was canceled\n");
        result_count = 0;
    }

    gettimeofday(&end_time, NULL);
    
    // Calculate elapsed time
    double elapsed_ms = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + 
                       (end_time.tv_usec - start_time.tv_usec) / 1000.0;
    
    // Update statistics
    update_search_stats(elapsed_ms);

    g_search_in_progress = 0;
    g_last_search_time = time(NULL);

    return result_count;
}

// Search by regex pattern
int filesystem_search_by_regex(const char* pattern, FileSearchResult* results, int max_results) {
    if (!g_filesearch_initialized || !pattern || !results || max_results <= 0) {
        return -1;
    }

    printf("Starting regex search: '%s'\n", pattern);

    regex_t regex;
    if (regcomp(&regex, pattern, REG_EXTENDED | REG_NOSUB) != 0) {
        printf("Failed to compile regex pattern: %s\n", pattern);
        return -1;
    }

    struct timeval start_time, end_time;
    gettimeofday(&start_time, NULL);

    g_search_in_progress = 1;
    int result_count = 0;

    // Search files matching regex
    if (search_files_recursive(".", pattern, results, max_results, &result_count) == 0) {
        printf("Regex search completed: %d results found\n", result_count);
    } else {
        result_count = 0;
    }

    gettimeofday(&end_time, NULL);
    regfree(&regex);

    double elapsed_ms = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + 
                       (end_time.tv_usec - start_time.tv_usec) / 1000.0;
    update_search_stats(elapsed_ms);

    g_search_in_progress = 0;
    g_last_search_time = time(NULL);

    return result_count;
}

// Search by date range
int filesystem_search_by_date(time_t start_date, time_t end_date, FileSearchResult* results, int max_results) {
    if (!g_filesearch_initialized || !results || max_results <= 0 || start_date > end_date) {
        return -1;
    }

    printf("Starting date range search: %ld to %ld\n", start_date, end_date);

    struct timeval start_time, end_time;
    gettimeofday(&start_time, NULL);

    g_search_in_progress = 1;
    int result_count = 0;

    // Search files by date range
    if (search_files_recursive(".", NULL, results, max_results, &result_count) == 0) {
        // Filter results by date in post-processing
        int filtered_count = 0;
        for (int i = 0; i < result_count && filtered_count < max_results; i++) {
            if (results[i].modified_time >= start_date && results[i].modified_time <= end_date) {
                results[filtered_count++] = results[i];
            }
        }
        result_count = filtered_count;
        printf("Date range search completed: %d results found\n", result_count);
    } else {
        result_count = 0;
    }

    gettimeofday(&end_time, NULL);
    double elapsed_ms = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + 
                       (end_time.tv_usec - start_time.tv_usec) / 1000.0;
    update_search_stats(elapsed_ms);

    g_search_in_progress = 0;
    g_last_search_time = time(NULL);

    return result_count;
}

// Search by file size
int filesystem_search_by_size(size_t min_size, size_t max_size, FileSearchResult* results, int max_results) {
    if (!g_filesearch_initialized || !results || max_results <= 0 || min_size > max_size) {
        return -1;
    }

    printf("Starting size range search: %zu to %zu bytes\n", min_size, max_size);

    struct timeval start_time, end_time;
    gettimeofday(&start_time, NULL);

    g_search_in_progress = 1;
    int result_count = 0;

    // Search files by size range
    if (search_files_recursive(".", NULL, results, max_results, &result_count) == 0) {
        // Filter results by size in post-processing
        int filtered_count = 0;
        for (int i = 0; i < result_count && filtered_count < max_results; i++) {
            if (results[i].file_size >= min_size && results[i].file_size <= max_size) {
                results[filtered_count++] = results[i];
            }
        }
        result_count = filtered_count;
        printf("Size range search completed: %d results found\n", result_count);
    } else {
        result_count = 0;
    }

    gettimeofday(&end_time, NULL);
    double elapsed_ms = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + 
                       (end_time.tv_usec - start_time.tv_usec) / 1000.0;
    update_search_stats(elapsed_ms);

    g_search_in_progress = 0;
    g_last_search_time = time(NULL);

    return result_count;
}

// Search by file content
int filesystem_search_by_content(const char* content, FileSearchResult* results, int max_results) {
    if (!g_filesearch_initialized || !content || !results || max_results <= 0) {
        return -1;
    }

    printf("Starting content search: '%s'\n", content);

    struct timeval start_time, end_time;
    gettimeofday(&start_time, NULL);

    g_search_in_progress = 1;
    int result_count = 0;

    // Search files by content
    if (search_files_recursive(".", NULL, results, max_results, &result_count) == 0) {
        // Filter results by content in post-processing
        int filtered_count = 0;
        for (int i = 0; i < result_count && filtered_count < max_results; i++) {
            if (compare_file_content(results[i].file_path, content) == 0) {
                results[filtered_count++] = results[i];
            }
        }
        result_count = filtered_count;
        printf("Content search completed: %d results found\n", result_count);
    } else {
        result_count = 0;
    }

    gettimeofday(&end_time, NULL);
    double elapsed_ms = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + 
                       (end_time.tv_usec - start_time.tv_usec) / 1000.0;
    update_search_stats(elapsed_ms);

    g_search_in_progress = 0;
    g_last_search_time = time(NULL);

    return result_count;
}

// Cancel ongoing search
int filesystem_cancel_search(void) {
    if (!g_filesearch_initialized || !g_search_in_progress) {
        return 0;
    }

    printf("Canceling ongoing search...\n");
    g_search_in_progress = 0;
    
    // In a real implementation, we would interrupt the search thread
    // For now, just set the flag to stop
    
    return 0;
}

// Get search progress (0-100%)
int filesystem_get_search_progress(void) {
    if (!g_filesearch_initialized) {
        return -1;
    }

    // In a real implementation, this would return actual progress
    // For now, return simulated progress based on search status
    return g_search_in_progress ? 50 : 0;
}

// Get search statistics
int filesystem_get_search_statistics(void) {
    if (!g_filesearch_initialized) {
        return -1;
    }

    printf("File Search Statistics:\n");
    printf("  Total searches: %d\n", g_total_searches);
    printf("  Average search time: %.2f ms\n", g_avg_search_time_ms);
    printf("  Last search time: %ld\n", g_last_search_time);
    printf("  Search in progress: %s\n", g_search_in_progress ? "yes" : "no");
    printf("  AI confidence: %.2f\n", g_ai_search_context.confidence_score);

    return 0;
}

// Navigate directory and list contents
int filesystem_navigate_directory(const char* path, FileSearchResult* results, int max_results) {
    if (!g_filesearch_initialized || !path || !results || max_results <= 0) {
        return -1;
    }

    printf("Navigating directory: %s\n", path);

    DIR* dir = opendir(path);
    if (!dir) {
        printf("Failed to open directory: %s\n", path);
        return -1;
    }

    int result_count = 0;
    struct dirent* entry;
    struct stat st;

    while ((entry = readdir(dir)) != NULL && result_count < max_results) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char full_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);

        if (stat(full_path, &st) == 0) {
            FileSearchResult* result = &results[result_count];
            
            strcpy(result->file_path, full_path);
            strcpy(result->file_name, entry->d_name);
            result->file_size = st.st_size;
            result->modified_time = st.st_mtime;
            result->accessed_time = st.st_atime;
            result->is_directory = S_ISDIR(st.st_mode);
            
            if (result->is_directory) {
                strcpy(result->file_type, "directory");
            } else {
                // Determine file type from extension
                const char* ext = strrchr(entry->d_name, '.');
                if (ext) {
                    strcpy(result->file_type, ext + 1);
                } else {
                    strcpy(result->file_type, "file");
                }
            }
            
            result->match_score = 100;  // Direct navigation gets full score
            result_count++;
        }
    }

    closedir(dir);
    printf("Directory navigation completed: %d items found\n", result_count);

    return result_count;
}

// Recursive file search implementation
static int search_files_recursive(const char* path, const char* pattern, 
                                 FileSearchResult* results, int max_results, int* count) {
    if (*count >= max_results || !g_search_in_progress) {
        return 0;
    }

    DIR* dir = opendir(path);
    if (!dir) {
        return 0;  // Continue searching other directories
    }

    struct dirent* entry;
    struct stat st;

    while ((entry = readdir(dir)) != NULL && *count < max_results && g_search_in_progress) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char full_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);

        if (stat(full_path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                // Recursively search subdirectories
                search_files_recursive(full_path, pattern, results, max_results, count);
            } else if (S_ISREG(st.st_mode)) {
                // Check if file matches criteria
                if (filter_file_by_criteria(full_path, &st, pattern, 0, 0, 0, 0, NULL) == 0) {
                    FileSearchResult* result = &results[(*count)++];
                    
                    strcpy(result->file_path, full_path);
                    strcpy(result->file_name, entry->d_name);
                    result->file_size = st.st_size;
                    result->modified_time = st.st_mtime;
                    result->accessed_time = st.st_atime;
                    result->is_directory = 0;
                    
                    // Determine file type
                    const char* ext = strrchr(entry->d_name, '.');
                    if (ext) {
                        strcpy(result->file_type, ext + 1);
                    } else {
                        strcpy(result->file_type, "file");
                    }
                    
                    // Calculate match score based on pattern matching
                    result->match_score = 100;
                    if (pattern) {
                        if (fnmatch(pattern, entry->d_name, 0) == 0) {
                            result->match_score = 100;
                        } else if (strstr(entry->d_name, pattern)) {
                            result->match_score = 80;
                        }
                    }
                }
            }
        }
    }

    closedir(dir);
    return 0;
}

// Filter file by various criteria
static int filter_file_by_criteria(const char* file_path, struct stat* st, 
                                  const char* pattern, size_t min_size, size_t max_size,
                                  time_t start_date, time_t end_date, const char* content) {
    // Check pattern matching
    if (pattern) {
        const char* file_name = strrchr(file_path, '/');
        if (file_name) file_name++;
        else file_name = file_path;

        if (fnmatch(pattern, file_name, 0) != 0 && !strstr(file_name, pattern)) {
            return -1;  // Doesn't match pattern
        }
    }

    // Check size criteria
    if (min_size > 0 && st->st_size < min_size) return -1;
    if (max_size > 0 && st->st_size > max_size) return -1;

    // Check date criteria
    if (start_date > 0 && st->st_mtime < start_date) return -1;
    if (end_date > 0 && st->st_mtime > end_date) return -1;

    // Check content criteria
    if (content && strlen(content) > 0) {
        if (compare_file_content(file_path, content) != 0) {
            return -1;  // Content doesn't match
        }
    }

    return 0;  // File passes all filters
}

// Compare file content with search text
static int compare_file_content(const char* file_path, const char* search_content) {
    FILE* file = fopen(file_path, "r");
    if (!file) {
        return -1;
    }

    char buffer[4096];
    int found = 0;

    while (fgets(buffer, sizeof(buffer), file)) {
        if (strstr(buffer, search_content)) {
            found = 1;
            break;
        }
    }

    fclose(file);
    return found ? 0 : -1;
}

// AI enhance search query
static int ai_enhance_search_query(const char* natural_query, char* enhanced_query, size_t size) {
    if (!natural_query || !enhanced_query || size == 0) {
        return -1;
    }

    // Simple AI enhancement based on common patterns
    strncpy(enhanced_query, natural_query, size - 1);
    enhanced_query[size - 1] = '\0';

    // Enhance common terms
    if (strstr(natural_query, "config")) {
        strncat(enhanced_query, " *.conf *.cfg *.ini *.config", size - strlen(enhanced_query) - 1);
    } else if (strstr(natural_query, "log")) {
        strncat(enhanced_query, " *.log *.txt *.out", size - strlen(enhanced_query) - 1);
    } else if (strstr(natural_query, "document")) {
        strncat(enhanced_query, " *.doc *.docx *.pdf *.txt", size - strlen(enhanced_query) - 1);
    }

    return 0;
}

// AI update search context
static void ai_update_search_context(const char* query) {
    if (!query || strlen(query) == 0) {
        return;
    }

    // Update AI search context based on query patterns
    strncpy(g_ai_search_context.natural_query, query, sizeof(g_ai_search_context.natural_query) - 1);
    
    // Simple confidence adjustment based on query length and complexity
    int query_len = strlen(query);
    if (query_len > 20) {
        g_ai_search_context.confidence_score = 0.8;
    } else if (query_len > 10) {
        g_ai_search_context.confidence_score = 0.7;
    } else {
        g_ai_search_context.confidence_score = 0.5;
    }

    // Update learning timestamp
    g_ai_search_context.learned_pattern = time(NULL);
}

// Update search statistics
static void update_search_stats(double elapsed_ms) {
    g_total_searches++;
    
    // Calculate rolling average
    g_avg_search_time_ms = (g_avg_search_time_ms * 0.9) + (elapsed_ms * 0.1);
    
    printf("Search completed in %.2f ms\n", elapsed_ms);
}

// External function declarations for module interface
extern int filesystem_init_module(void) {
    return filesystem_init();
}

extern int filesystem_cleanup_module(void) {
    return filesystem_cleanup();
}