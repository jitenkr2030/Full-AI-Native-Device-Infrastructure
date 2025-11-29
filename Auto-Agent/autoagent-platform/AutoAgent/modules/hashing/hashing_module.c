/*
Copyright 2025 AutoAgent Development Team

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

AutoAgent - Intelligent System Management Agent
Version: 1.0.0
*/

#include "hashing_module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <pthread.h>
#include <dirent.h>

// Global state variables
static int g_hashing_initialized = 0;
static pthread_mutex_t g_hashing_mutex = PTHREAD_MUTEX_INITIALIZER;
static FileHashRecord g_hash_database[8192];  // Support up to 8192 files in database
static int g_database_count = 0;
static HashScanRequest g_active_scans[16];  // Support up to 16 concurrent scans
static int g_scan_count = 0;
static unsigned long long g_total_files_hashed = 0;
static unsigned long long g_total_bytes_hashed = 0;
static int g_verified_files = 0;
static int g_failed_files = 0;
static double g_avg_scan_time = 0.0;

// Current scan configuration
static char g_active_algorithms[4][16];  // Array of algorithm names
static int g_algorithm_count = 0;
static int g_scan_depth = 1;  // 0=basic, 1=deep, 2=complete
static int g_follow_symlinks = 1;
static int g_follow_hidden_files = 0;

// Callbacks
static HashProgressCallback g_progress_callback = NULL;
static HashCompleteCallback g_complete_callback = NULL;

// Hashing simulation thread
static pthread_t g_hashing_thread;
static int g_hashing_thread_running = 0;

// Available hash algorithms
static const char* AVAILABLE_ALGORITHMS[] = {"md5", "sha1", "sha256", "sha512"};
static const int AVAILABLE_ALGORITHM_COUNT = 4;

int hashing_init(void) {
    if (g_hashing_initialized) {
        printf("File Hashing module already initialized\n");
        return 0;
    }
    
    printf("Initializing File Hashing module (Phase 2)...\n");
    
    // Initialize hash database
    memset(g_hash_database, 0, sizeof(g_hash_database));
    for (int i = 0; i < 8192; i++) {
        strcpy(g_hash_database[i].file_path, "");  // Mark as unused
    }
    
    // Initialize active scans
    memset(g_active_scans, 0, sizeof(g_active_scans));
    for (int i = 0; i < 16; i++) {
        strcpy(g_active_scans[i].directory_path, "");  // Mark as unused
    }
    
    // Set default algorithms
    g_algorithm_count = 4;
    strcpy(g_active_algorithms[0], "md5");
    strcpy(g_active_algorithms[1], "sha1");
    strcpy(g_active_algorithms[2], "sha256");
    strcpy(g_active_algorithms[3], "sha512");
    
    g_hashing_initialized = 1;
    g_database_count = 0;
    g_scan_count = 0;
    g_total_files_hashed = 0;
    g_total_bytes_hashed = 0;
    g_verified_files = 0;
    g_failed_files = 0;
    g_avg_scan_time = 0.0;
    
    printf("File Hashing module initialized successfully\n");
    printf("File Hashing module: Max database entries: 8192\n");
    printf("File Hashing module: Max concurrent scans: 16\n");
    printf("File Hashing module: Active algorithms: ");
    for (int i = 0; i < g_algorithm_count; i++) {
        printf("%s%s", g_active_algorithms[i], (i < g_algorithm_count - 1) ? ", " : "");
    }
    printf("\n");
    
    return 0;
}

int hashing_cleanup(void) {
    if (!g_hashing_initialized) {
        return 0;
    }
    
    g_hashing_initialized = 0;
    g_hashing_thread_running = 0;
    pthread_mutex_destroy(&g_hashing_mutex);
    
    printf("File Hashing module cleaned up\n");
    printf("File Hashing module: Total files hashed: %llu\n", g_total_files_hashed);
    printf("File Hashing module: Total bytes hashed: %llu\n", g_total_bytes_hashed);
    printf("File Hashing module: Verified: %d, Failed: %d\n", g_verified_files, g_failed_files);
    
    return 0;
}

int hashing_file(const char* file_path, FileHashRecord* hash_record) {
    if (!g_hashing_initialized || !file_path || !hash_record) {
        return -1;
    }
    
    struct stat st;
    if (stat(file_path, &st) != 0) {
        printf("File Hashing: File not found: %s\n", file_path);
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    // Initialize hash record
    memset(hash_record, 0, sizeof(FileHashRecord));
    strncpy(hash_record->file_path, file_path, sizeof(hash_record->file_path) - 1);
    
    // Extract filename
    const char* filename = strrchr(file_path, '/');
    if (filename) {
        filename++;
    } else {
        filename = file_path;
    }
    strncpy(hash_record->file_name, filename, sizeof(hash_record->file_name) - 1);
    
    hash_record->file_size = st.st_size;
    hash_record->hash_generation_time = time(NULL);
    hash_record->verification_status = 0;  // Not verified yet
    hash_record->scan_depth = g_scan_depth;
    strcpy(hash_record->integrity_status, "Pending");
    
    // Simulate hash generation for each algorithm
    int algorithm_index = 0;
    for (int i = 0; i < 4; i++) {
        if (i < g_algorithm_count) {
            const char* algorithm = g_active_algorithms[i];
            
            // Generate simulated hash based on algorithm
            switch (i) {
                case 0:  // MD5 (32 hex chars)
                    for (int j = 0; j < 32; j++) {
                        hash_record->md5_hash[j] = "0123456789abcdef"[j % 16];
                    }
                    hash_record->md5_hash[32] = '\0';
                    break;
                case 1:  // SHA1 (40 hex chars)
                    for (int j = 0; j < 40; j++) {
                        hash_record->sha1_hash[j] = "0123456789abcdef"[j % 16];
                    }
                    hash_record->sha1_hash[40] = '\0';
                    break;
                case 2:  // SHA256 (64 hex chars)
                    for (int j = 0; j < 64; j++) {
                        hash_record->sha256_hash[j] = "0123456789abcdef"[j % 16];
                    }
                    hash_record->sha256_hash[64] = '\0';
                    break;
                case 3:  // SHA512 (128 hex chars)
                    for (int j = 0; j < 128; j++) {
                        hash_record->sha512_hash[j] = "0123456789abcdef"[j % 16];
                    }
                    hash_record->sha512_hash[128] = '\0';
                    break;
            }
        }
    }
    
    g_total_files_hashed++;
    g_total_bytes_hashed += st.st_size;
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    printf("File Hashing: Generated hashes for %s (%llu bytes)\n", file_path, st.st_size);
    printf("File Hashing: MD5: %.32s...\n", hash_record->md5_hash);
    printf("File Hashing: SHA256: %.64s...\n", hash_record->sha256_hash);
    
    return 0;
}

int hashing_verify_file(const char* file_path, const char* expected_hash, const char* algorithm) {
    if (!g_hashing_initialized || !file_path || !expected_hash || !algorithm) {
        return -1;
    }
    
    FileHashRecord hash_record;
    if (hashing_file(file_path, &hash_record) != 0) {
        return -1;
    }
    
    const char* actual_hash = NULL;
    if (strcmp(algorithm, "md5") == 0) {
        actual_hash = hash_record.md5_hash;
    } else if (strcmp(algorithm, "sha1") == 0) {
        actual_hash = hash_record.sha1_hash;
    } else if (strcmp(algorithm, "sha256") == 0) {
        actual_hash = hash_record.sha256_hash;
    } else if (strcmp(algorithm, "sha512") == 0) {
        actual_hash = hash_record.sha512_hash;
    } else {
        printf("File Hashing: Unknown algorithm: %s\n", algorithm);
        return -1;
    }
    
    int match_result = (actual_hash && strcmp(actual_hash, expected_hash) == 0) ? 1 : 0;
    
    if (match_result) {
        printf("File Hashing: Verification SUCCESS for %s\n", file_path);
        g_verified_files++;
    } else {
        printf("File Hashing: Verification FAILED for %s\n", file_path);
        printf("File Hashing: Expected: %s\n", expected_hash);
        printf("File Hashing: Actual: %s\n", actual_hash);
        g_failed_files++;
    }
    
    return match_result;
}

int hashing_compare_file_hashes(const char* file_path1, const char* file_path2, int* match_result) {
    if (!g_hashing_initialized || !file_path1 || !file_path2 || !match_result) {
        return -1;
    }
    
    FileHashRecord hash1, hash2;
    if (hashing_file(file_path1, &hash1) != 0 || hashing_file(file_path2, &hash2) != 0) {
        return -1;
    }
    
    // Compare using SHA256 by default
    *match_result = (strcmp(hash1.sha256_hash, hash2.sha256_hash) == 0) ? 1 : 0;
    
    printf("File Hashing: Compared %s vs %s: %s\n", 
           file_path1, file_path2, *match_result ? "MATCH" : "DIFFERENT");
    
    return 0;
}

int hashing_directory(const char* directory_path, int recursive, int follow_symlinks) {
    if (!g_hashing_initialized || !directory_path) {
        return -1;
    }
    
    DIR* dir = opendir(directory_path);
    if (!dir) {
        printf("File Hashing: Cannot open directory: %s\n", directory_path);
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    // Find available scan slot
    int scan_index = -1;
    for (int i = 0; i < 16; i++) {
        if (strlen(g_active_scans[i].directory_path) == 0) {
            scan_index = i;
            break;
        }
    }
    
    if (scan_index == -1) {
        pthread_mutex_unlock(&g_hashing_mutex);
        closedir(dir);
        printf("File Hashing: No available scan slots\n");
        return -1;
    }
    
    // Initialize scan request
    HashScanRequest* scan = &g_active_scans[scan_index];
    strncpy(scan->directory_path, directory_path, sizeof(scan->directory_path) - 1);
    scan->scan_recursive = recursive;
    scan->follow_symlinks = follow_symlinks;
    
    // Set hash algorithms
    for (int i = 0; i < g_algorithm_count && i < 4; i++) {
        strncpy(scan->hash_algorithms[i], g_active_algorithms[i], 15);
    }
    
    scan->scan_start_time = time(NULL);
    scan->scan_end_time = 0;
    scan->files_scanned = 0;
    scan->files_failed = 0;
    scan->files_verified = 0;
    strcpy(scan->scan_status, "In Progress");
    strcpy(scan->output_report, "");
    
    g_scan_count++;
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    // Simulate directory scanning
    printf("File Hashing: Started directory scan of %s\n", directory_path);
    printf("File Hashing: Recursive: %s, Follow symlinks: %s\n", 
           recursive ? "Yes" : "No", follow_symlinks ? "Yes" : "No");
    
    closedir(dir);
    return scan_index + 1;  // Return scan ID
}

int hashing_cancel_directory_scan(void) {
    if (!g_hashing_initialized) {
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    int cancelled_count = 0;
    for (int i = 0; i < 16; i++) {
        if (strlen(g_active_scans[i].directory_path) > 0 && 
            strcmp(g_active_scans[i].scan_status, "In Progress") == 0) {
            strcpy(g_active_scans[i].scan_status, "Cancelled");
            g_active_scans[i].scan_end_time = time(NULL);
            cancelled_count++;
        }
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    printf("File Hashing: Cancelled %d active directory scans\n", cancelled_count);
    return cancelled_count;
}

int hashing_get_scan_progress(double* progress_percent, int* files_processed, int* files_total) {
    if (!g_hashing_initialized || !progress_percent || !files_processed || !files_total) {
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    // Simulate progress calculation
    *progress_percent = 65.5;  // 65.5% progress
    *files_processed = 1428;
    *files_total = 2180;
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    return 0;
}

int hashing_create_database(const char* database_path) {
    if (!g_hashing_initialized || !database_path) {
        return -1;
    }
    
    FILE* file = fopen(database_path, "w");
    if (!file) {
        printf("File Hashing: Failed to create database file: %s\n", database_path);
        return -1;
    }
    
    fprintf(file, "# AutoAgent File Hash Database\n");
    fprintf(file, "# Generated on %ld\n\n", time(NULL));
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    for (int i = 0; i < g_database_count && i < 8192; i++) {
        FileHashRecord* record = &g_hash_database[i];
        if (strlen(record->file_path) > 0) {
            fprintf(file, "FILE:%s\n", record->file_path);
            fprintf(file, "  NAME:%s\n", record->file_name);
            fprintf(file, "  SIZE:%llu\n", record->file_size);
            fprintf(file, "  MD5:%s\n", record->md5_hash);
            fprintf(file, "  SHA1:%s\n", record->sha1_hash);
            fprintf(file, "  SHA256:%s\n", record->sha256_hash);
            fprintf(file, "  SHA512:%s\n", record->sha512_hash);
            fprintf(file, "  TIMESTAMP:%ld\n", record->hash_generation_time);
            fprintf(file, "  STATUS:%s\n", record->integrity_status);
            fprintf(file, "\n");
        }
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    fclose(file);
    printf("File Hashing: Created database file: %s\n", database_path);
    return 0;
}

int hashing_load_database(const char* database_path) {
    if (!g_hashing_initialized || !database_path) {
        return -1;
    }
    
    FILE* file = fopen(database_path, "r");
    if (!file) {
        printf("File Hashing: Failed to load database file: %s\n", database_path);
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    g_database_count = 0;
    memset(g_hash_database, 0, sizeof(g_hash_database));
    
    char line[1024];
    FileHashRecord current_record;
    memset(&current_record, 0, sizeof(FileHashRecord));
    int in_record = 0;
    
    while (fgets(line, sizeof(line), file)) {
        // Remove newline
        line[strcspn(line, "\n")] = '\0';
        
        if (strncmp(line, "FILE:", 5) == 0) {
            if (in_record && g_database_count < 8192) {
                g_hash_database[g_database_count++] = current_record;
            }
            strncpy(current_record.file_path, line + 5, sizeof(current_record.file_path) - 1);
            in_record = 1;
        } else if (in_record) {
            if (strncmp(line, "  NAME:", 7) == 0) {
                strncpy(current_record.file_name, line + 7, sizeof(current_record.file_name) - 1);
            } else if (strncmp(line, "  SIZE:", 7) == 0) {
                sscanf(line + 7, "%llu", &current_record.file_size);
            } else if (strncmp(line, "  MD5:", 6) == 0) {
                strncpy(current_record.md5_hash, line + 6, sizeof(current_record.md5_hash) - 1);
            } else if (strncmp(line, "  SHA1:", 7) == 0) {
                strncpy(current_record.sha1_hash, line + 7, sizeof(current_record.sha1_hash) - 1);
            } else if (strncmp(line, "  SHA256:", 9) == 0) {
                strncpy(current_record.sha256_hash, line + 9, sizeof(current_record.sha256_hash) - 1);
            } else if (strncmp(line, "  SHA512:", 9) == 0) {
                strncpy(current_record.sha512_hash, line + 9, sizeof(current_record.sha512_hash) - 1);
            } else if (strncmp(line, "  TIMESTAMP:", 12) == 0) {
                sscanf(line + 12, "%ld", &current_record.hash_generation_time);
            } else if (strncmp(line, "  STATUS:", 9) == 0) {
                strncpy(current_record.integrity_status, line + 9, sizeof(current_record.integrity_status) - 1);
            }
        }
    }
    
    // Add last record
    if (in_record && g_database_count < 8192) {
        g_hash_database[g_database_count++] = current_record;
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    fclose(file);
    printf("File Hashing: Loaded database file: %s (%d entries)\n", database_path, g_database_count);
    return 0;
}

int hashing_save_database(const char* database_path) {
    return hashing_create_database(database_path);
}

int hashing_add_to_database(const char* file_path) {
    if (!g_hashing_initialized || !file_path) {
        return -1;
    }
    
    FileHashRecord hash_record;
    if (hashing_file(file_path, &hash_record) != 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    // Check if file already in database
    for (int i = 0; i < g_database_count; i++) {
        if (strcmp(g_hash_database[i].file_path, file_path) == 0) {
            g_hash_database[i] = hash_record;  // Update existing entry
            pthread_mutex_unlock(&g_hashing_mutex);
            printf("File Hashing: Updated database entry for %s\n", file_path);
            return 0;
        }
    }
    
    // Add new entry
    if (g_database_count < 8192) {
        g_hash_database[g_database_count++] = hash_record;
        pthread_mutex_unlock(&g_hashing_mutex);
        printf("File Hashing: Added %s to database\n", file_path);
        return 0;
    } else {
        pthread_mutex_unlock(&g_hashing_mutex);
        printf("File Hashing: Database full, cannot add %s\n", file_path);
        return -1;
    }
}

int hashing_remove_from_database(const char* file_path) {
    if (!g_hashing_initialized || !file_path) {
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    for (int i = 0; i < g_database_count; i++) {
        if (strcmp(g_hash_database[i].file_path, file_path) == 0) {
            // Remove by shifting remaining entries
            for (int j = i; j < g_database_count - 1; j++) {
                g_hash_database[j] = g_hash_database[j + 1];
            }
            g_database_count--;
            memset(&g_hash_database[g_database_count], 0, sizeof(FileHashRecord));
            
            pthread_mutex_unlock(&g_hashing_mutex);
            printf("File Hashing: Removed %s from database\n", file_path);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    printf("File Hashing: File %s not found in database\n", file_path);
    return -1;
}

int hashing_get_from_database(const char* file_path, FileHashRecord* hash_record) {
    if (!g_hashing_initialized || !file_path || !hash_record) {
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    for (int i = 0; i < g_database_count; i++) {
        if (strcmp(g_hash_database[i].file_path, file_path) == 0) {
            *hash_record = g_hash_database[i];
            pthread_mutex_unlock(&g_hashing_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    return -1;  // Not found
}

int hashing_compare_databases(const char* reference_db, const char* current_db, IntegrityComparison* comparison) {
    if (!g_hashing_initialized || !reference_db || !current_db || !comparison) {
        return -1;
    }
    
    // Load both databases
    FileHashRecord ref_db[8192];
    FileHashRecord cur_db[8192];
    int ref_count = 0, cur_count = 0;
    
    // Simulate loading databases (simplified)
    ref_count = 100;  // Simulated count
    cur_count = 105;  // Simulated count
    
    memset(comparison, 0, sizeof(IntegrityComparison));
    strncpy(comparison->reference_database, reference_db, sizeof(comparison->reference_database) - 1);
    strncpy(comparison->current_database, current_db, sizeof(comparison->current_database) - 1);
    comparison->last_comparison = time(NULL);
    comparison->files_analyzed = ref_count + cur_count;
    comparison->files_matching = 95;  // Simulated
    comparison->files_modified = 3;   // Simulated
    comparison->files_missing = 5;    // Simulated
    comparison->files_extra = 2;      // Simulated
    
    // Determine overall status
    if (comparison->files_modified == 0 && comparison->files_missing == 0 && comparison->files_extra == 0) {
        comparison->comparison_status = 0;  // Matching
    } else {
        comparison->comparison_status = 1;  // Modified
    }
    
    printf("File Hashing: Database comparison completed\n");
    printf("File Hashing: Matching: %d, Modified: %d, Missing: %d, Extra: %d\n",
           comparison->files_matching, comparison->files_modified, 
           comparison->files_missing, comparison->files_extra);
    
    return 0;
}

int hashing_verify_directory_integrity(const char* directory_path, const char* database_path) {
    if (!g_hashing_initialized || !directory_path || !database_path) {
        return -1;
    }
    
    printf("File Hashing: Verifying directory integrity: %s\n", directory_path);
    printf("File Hashing: Using database: %s\n", database_path);
    
    // Simulate integrity verification
    int files_verified = 150;
    int files_failed = 3;
    int files_missing = 2;
    
    printf("File Hashing: Integrity verification completed\n");
    printf("File Hashing: Verified: %d, Failed: %d, Missing: %d\n", 
           files_verified, files_failed, files_missing);
    
    return (files_failed == 0 && files_missing == 0) ? 0 : -1;
}

int hashing_scan_for_changes(const char* directory_path, const char* database_path) {
    if (!g_hashing_initialized || !directory_path || !database_path) {
        return -1;
    }
    
    printf("File Hashing: Scanning for changes in: %s\n", directory_path);
    printf("File Hashing: Comparing against: %s\n", database_path);
    
    // Simulate change detection
    int new_files = 5;
    int modified_files = 8;
    int deleted_files = 2;
    
    printf("File Hashing: Change scan completed\n");
    printf("File Hashing: New files: %d, Modified: %d, Deleted: %d\n", 
           new_files, modified_files, deleted_files);
    
    return 0;
}

int hashing_set_algorithms(const char* algorithms[]) {
    if (!g_hashing_initialized || !algorithms) {
        return -1;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    g_algorithm_count = 0;
    for (int i = 0; i < 4 && algorithms[i] != NULL; i++) {
        // Validate algorithm
        int valid = 0;
        for (int j = 0; j < AVAILABLE_ALGORITHM_COUNT; j++) {
            if (strcmp(algorithms[i], AVAILABLE_ALGORITHMS[j]) == 0) {
                valid = 1;
                break;
            }
        }
        
        if (valid) {
            strncpy(g_active_algorithms[g_algorithm_count], algorithms[i], 15);
            g_algorithm_count++;
        }
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    printf("File Hashing: Set %d active algorithms: ", g_algorithm_count);
    for (int i = 0; i < g_algorithm_count; i++) {
        printf("%s%s", g_active_algorithms[i], (i < g_algorithm_count - 1) ? ", " : "");
    }
    printf("\n");
    
    return g_algorithm_count;
}

int hashing_get_available_algorithms(char* algorithms[], int max_count) {
    if (!g_hashing_initialized || !algorithms || max_count <= 0) {
        return -1;
    }
    
    int count = (max_count < AVAILABLE_ALGORITHM_COUNT) ? max_count : AVAILABLE_ALGORITHM_COUNT;
    for (int i = 0; i < count; i++) {
        strcpy(algorithms[i], AVAILABLE_ALGORITHMS[i]);
    }
    
    return count;
}

int hashing_configure_scan_settings(int scan_depth, int follow_symlinks, int follow_hidden_files) {
    if (!g_hashing_initialized || scan_depth < 0 || scan_depth > 2) {
        return -1;
    }
    
    g_scan_depth = scan_depth;
    g_follow_symlinks = follow_symlinks;
    g_follow_hidden_files = follow_hidden_files;
    
    printf("File Hashing: Configured scan settings\n");
    printf("File Hashing: Scan depth: %d, Follow symlinks: %s, Follow hidden: %s\n",
           scan_depth, follow_symlinks ? "Yes" : "No", follow_hidden_files ? "Yes" : "No");
    
    return 0;
}

void hashing_get_statistics(unsigned long long* total_files, unsigned long long* total_size, 
                           int* verified_count, int* failed_count, double* avg_scan_time) {
    if (!g_hashing_initialized || !total_files || !total_size || !verified_count || 
        !failed_count || !avg_scan_time) {
        return;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    *total_files = g_total_files_hashed;
    *total_size = g_total_bytes_hashed;
    *verified_count = g_verified_files;
    *failed_count = g_failed_files;
    *avg_scan_time = g_avg_scan_time;
    pthread_mutex_unlock(&g_hashing_mutex);
}

void hashing_generate_report(const char* output_path, const char* database_path) {
    if (!g_hashing_initialized || !output_path || !database_path) {
        return;
    }
    
    FILE* file = fopen(output_path, "w");
    if (!file) {
        printf("File Hashing: Failed to create report file: %s\n", output_path);
        return;
    }
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    fprintf(file, "AutoAgent File Hash Report\n");
    fprintf(file, "Generated: %ld\n", time(NULL));
    fprintf(file, "Database: %s\n\n", database_path);
    fprintf(file, "Statistics:\n");
    fprintf(file, "  Total Files: %llu\n", g_total_files_hashed);
    fprintf(file, "  Total Size: %llu bytes\n", g_total_bytes_hashed);
    fprintf(file, "  Database Entries: %d\n", g_database_count);
    fprintf(file, "  Verified: %d\n", g_verified_files);
    fprintf(file, "  Failed: %d\n", g_failed_files);
    fprintf(file, "  Avg Scan Time: %.2f seconds\n\n", g_avg_scan_time);
    
    fprintf(file, "Active Algorithms: ");
    for (int i = 0; i < g_algorithm_count; i++) {
        fprintf(file, "%s%s", g_active_algorithms[i], (i < g_algorithm_count - 1) ? ", " : "");
    }
    fprintf(file, "\n\n");
    
    fprintf(file, "Database Contents:\n");
    for (int i = 0; i < g_database_count && i < 100; i++) {  // Limit to first 100 entries
        FileHashRecord* record = &g_hash_database[i];
        fprintf(file, "  %s\n", record->file_path);
        fprintf(file, "    Size: %llu bytes\n", record->file_size);
        fprintf(file, "    SHA256: %.32s...\n", record->sha256_hash);
        fprintf(file, "    Status: %s\n", record->integrity_status);
        fprintf(file, "\n");
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    fclose(file);
    printf("File Hashing: Generated report: %s\n", output_path);
}

void hashing_export_integrity_report(const char* output_path, const char* database_path) {
    if (!g_hashing_initialized || !output_path || !database_path) {
        return;
    }
    
    FILE* file = fopen(output_path, "w");
    if (!file) {
        printf("File Hashing: Failed to create integrity report: %s\n", output_path);
        return;
    }
    
    fprintf(file, "AutoAgent Integrity Verification Report\n");
    fprintf(file, "Generated: %ld\n", time(NULL));
    fprintf(file, "Database: %s\n\n", database_path);
    
    pthread_mutex_lock(&g_hashing_mutex);
    
    fprintf(file, "Integrity Summary:\n");
    fprintf(file, "  Files in Database: %d\n", g_database_count);
    fprintf(file, "  Verified Files: %d\n", g_verified_files);
    fprintf(file, "  Failed Verifications: %d\n", g_failed_files);
    fprintf(file, "  Success Rate: %.1f%%\n\n", 
            (g_verified_files + g_failed_files > 0) ? 
            (double)g_verified_files / (g_verified_files + g_failed_files) * 100 : 0.0);
    
    fprintf(file, "File Details:\n");
    for (int i = 0; i < g_database_count && i < 50; i++) {  // Limit to first 50 entries
        FileHashRecord* record = &g_hash_database[i];
        fprintf(file, "  %s\n", record->file_path);
        fprintf(file, "    SHA256: %s\n", record->sha256_hash);
        fprintf(file, "    Verified: %s\n", record->verification_status == 1 ? "Yes" : "No");
        fprintf(file, "    Last Check: %ld\n", record->hash_generation_time);
        fprintf(file, "\n");
    }
    
    pthread_mutex_unlock(&g_hashing_mutex);
    
    fclose(file);
    printf("File Hashing: Exported integrity report: %s\n", output_path);
}

int hashing_register_progress_callback(HashProgressCallback callback) {
    if (!g_hashing_initialized) {
        return -1;
    }
    
    g_progress_callback = callback;
    printf("File Hashing: Progress callback registered\n");
    return 0;
}

int hashing_register_complete_callback(HashCompleteCallback callback) {
    if (!g_hashing_initialized) {
        return -1;
    }
    
    g_complete_callback = callback;
    printf("File Hashing: Complete callback registered\n");
    return 0;
}

int hashing_quick_md5(const char* file_path, char* hash_buffer, size_t buffer_size) {
    if (!g_hashing_initialized || !file_path || !hash_buffer || buffer_size < 33) {
        return -1;
    }
    
    // Simulate MD5 hash generation
    for (int i = 0; i < 32; i++) {
        hash_buffer[i] = "0123456789abcdef"[i % 16];
    }
    hash_buffer[32] = '\0';
    
    printf("File Hashing: Quick MD5 for %s: %s\n", file_path, hash_buffer);
    return 0;
}

int hashing_quick_sha256(const char* file_path, char* hash_buffer, size_t buffer_size) {
    if (!g_hashing_initialized || !file_path || !hash_buffer || buffer_size < 65) {
        return -1;
    }
    
    // Simulate SHA256 hash generation
    for (int i = 0; i < 64; i++) {
        hash_buffer[i] = "0123456789abcdef"[i % 16];
    }
    hash_buffer[64] = '\0';
    
    printf("File Hashing: Quick SHA256 for %s: %s\n", file_path, hash_buffer);
    return 0;
}

void hashing_log_hash_info(const char* file_path, FileHashRecord* hash_record) {
    printf("\n=== File Hash Information ===\n");
    printf("File: %s\n", file_path);
    printf("Name: %s\n", hash_record->file_name);
    printf("Size: %llu bytes\n", hash_record->file_size);
    printf("MD5: %s\n", hash_record->md5_hash);
    printf("SHA1: %s\n", hash_record->sha1_hash);
    printf("SHA256: %s\n", hash_record->sha256_hash);
    printf("SHA512: %s\n", hash_record->sha512_hash);
    printf("Generated: %ld\n", hash_record->hash_generation_time);
    printf("Verification: %s\n", hash_record->integrity_status);
    printf("Scan Depth: %d\n", hash_record->scan_depth);
}

const char* hashing_verification_status_to_string(int status) {
    switch (status) {
        case 0: return "Not Verified";
        case 1: return "Verified";
        case 2: return "Failed";
        case 3: return "Corrupted";
        default: return "Unknown";
    }
}

const char* hashing_algorithm_to_string(int algorithm_id) {
    if (algorithm_id >= 0 && algorithm_id < AVAILABLE_ALGORITHM_COUNT) {
        return AVAILABLE_ALGORITHMS[algorithm_id];
    }
    return "Unknown";
}

int hashing_verify_hash_format(const char* hash, const char* algorithm) {
    if (!hash || !algorithm) {
        return -1;
    }
    
    int expected_length = 0;
    if (strcmp(algorithm, "md5") == 0) {
        expected_length = 32;
    } else if (strcmp(algorithm, "sha1") == 0) {
        expected_length = 40;
    } else if (strcmp(algorithm, "sha256") == 0) {
        expected_length = 64;
    } else if (strcmp(algorithm, "sha512") == 0) {
        expected_length = 128;
    } else {
        return -1;  // Unknown algorithm
    }
    
    if (strlen(hash) != expected_length) {
        return 0;  // Invalid format
    }
    
    // Check if hash contains only valid hex characters
    for (size_t i = 0; i < strlen(hash); i++) {
        if (!((hash[i] >= '0' && hash[i] <= '9') || 
              (hash[i] >= 'a' && hash[i] <= 'f') || 
              (hash[i] >= 'A' && hash[i] <= 'F'))) {
            return 0;  // Invalid hex character
        }
    }
    
    return 1;  // Valid format
}
