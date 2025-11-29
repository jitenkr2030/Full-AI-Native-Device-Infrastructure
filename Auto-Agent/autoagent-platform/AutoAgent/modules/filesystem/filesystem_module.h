/*
AutoAgent Enhanced File Search Module Header
Phase 1: Core Remote Desktop Foundation - Enhanced File System Navigation
Version: 1.0.0
Copyright 2025 AutoAgent Development Team
*/

#ifndef __FileSystemModule__
#define __FileSystemModule__

#include "autoagent_defines.h"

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

// Module interface functions
extern int filesystem_init_module(void);
extern int filesystem_cleanup_module(void);

#endif // __FileSystemModule__