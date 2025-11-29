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

#if !defined(__HashingModule__)
#define __HashingModule__

#include <pthread.h>
#include <time.h>
#include "../../src/autoagent_defines.h"

#ifdef __cplusplus
extern "C" {
#endif

// File hashing module initialization and control
int hashing_init(void);
int hashing_cleanup(void);

// Individual file hashing operations
int hashing_file(const char* file_path, FileHashRecord* hash_record);
int hashing_verify_file(const char* file_path, const char* expected_hash, const char* algorithm);
int hashing_compare_file_hashes(const char* file_path1, const char* file_path2, int* match_result);

// Directory and batch hashing operations
int hashing_directory(const char* directory_path, int recursive, int follow_symlinks);
int hashing_cancel_directory_scan(void);
int hashing_get_scan_progress(double* progress_percent, int* files_processed, int* files_total);

// Hash database management
int hashing_create_database(const char* database_path);
int hashing_load_database(const char* database_path);
int hashing_save_database(const char* database_path);
int hashing_add_to_database(const char* file_path);
int hashing_remove_from_database(const char* file_path);
int hashing_get_from_database(const char* file_path, FileHashRecord* hash_record);

// Integrity comparison and verification
int hashing_compare_databases(const char* reference_db, const char* current_db, IntegrityComparison* comparison);
int hashing_verify_directory_integrity(const char* directory_path, const char* database_path);
int hashing_scan_for_changes(const char* directory_path, const char* database_path);

// Hash algorithm selection and configuration
int hashing_set_algorithms(const char* algorithms[]);  // Array of algorithm names
int hashing_get_available_algorithms(char* algorithms[], int max_count);
int hashing_configure_scan_settings(int scan_depth, int follow_symlinks, int follow_hidden_files);

// Hash statistics and reporting
void hashing_get_statistics(unsigned long long* total_files, unsigned long long* total_size, 
                           int* verified_count, int* failed_count, double* avg_scan_time);
void hashing_generate_report(const char* output_path, const char* database_path);
void hashing_export_integrity_report(const char* output_path, const char* database_path);

// Background hashing operations
typedef void (*HashProgressCallback)(const char* file_path, int progress);
typedef void (*HashCompleteCallback)(const char* file_path, int status);
int hashing_register_progress_callback(HashProgressCallback callback);
int hashing_register_complete_callback(HashCompleteCallback callback);

// Quick hash operations
int hashing_quick_md5(const char* file_path, char* hash_buffer, size_t buffer_size);
int hashing_quick_sha256(const char* file_path, char* hash_buffer, size_t buffer_size);

// Utility functions
void hashing_log_hash_info(const char* file_path, FileHashRecord* hash_record);
const char* hashing_verification_status_to_string(int status);
const char* hashing_algorithm_to_string(int algorithm_id);
int hashing_verify_hash_format(const char* hash, const char* algorithm);

#ifdef __cplusplus
}
#endif

#endif // __HashingModule__