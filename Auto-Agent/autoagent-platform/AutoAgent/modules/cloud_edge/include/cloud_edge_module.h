/*
Copyright 2006 - 2025 AutoAgent Development Team

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

AutoAgent - Cloud + Edge Intelligence Module
Version: 1.0.0
*/

#if !defined(__CloudEdgeModule__)
#define __CloudEdgeModule__

#include "../../../src/autoagent_defines.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stddef.h>
#include <stdarg.h>

// Module Version
#define CLOUD_EDGE_MODULE_VERSION "1.0.0"
#define CLOUD_EDGE_MODULE_BUILD "2025.11.29"

// Constants
#define MAX_CACHE_ITEMS 10000
#define MAX_EDGE_TASKS 1000
#define MAX_SYNC_SESSIONS 5000
#define MAX_DELTA_UPDATES 100
#define ENCRYPTION_KEY_SIZE 32
#define IV_SIZE 16
#define MAX_PATH 512
#define BUFFER_SIZE 8192

// Module States
typedef enum {
    CLOUD_EDGE_STATE_STOPPED,
    CLOUD_EDGE_STATE_INITIALIZING,
    CLOUD_EDGE_STATE_RUNNING,
    CLOUD_EDGE_STATE_ERROR,
    CLOUD_EDGE_STATE_MAINTENANCE
} CloudEdgeState;

// Task Status
typedef enum {
    TASK_STATUS_PENDING,
    TASK_STATUS_PROCESSING,
    TASK_STATUS_COMPLETED,
    TASK_STATUS_FAILED,
    TASK_STATUS_CANCELLED
} TaskStatus;

// Sync Status
typedef enum {
    SYNC_STATUS_IDLE,
    SYNC_STATUS_QUEUED,
    SYNC_STATUS_IN_PROGRESS,
    SYNC_STATUS_COMPLETED,
    SYNC_STATUS_FAILED,
    SYNC_STATUS_CONFLICT
} SyncStatus;

// Update Status
typedef enum {
    UPDATE_STATUS_AVAILABLE,
    UPDATE_STATUS_DOWNLOADING,
    UPDATE_STATUS_DOWNLOADED,
    UPDATE_STATUS_VERIFYING,
    UPDATE_STATUS_APPLYING,
    UPDATE_STATUS_COMPLETED,
    UPDATE_STATUS_FAILED,
    UPDATE_STATUS_ROLLED_BACK
} UpdateStatus;

// Cache Management Functions
int cloud_edge_init_encrypted_cache(CacheConfig* config);
int cloud_edge_cache_data_encrypted(const char* data_type, const unsigned char* data, size_t data_size, unsigned int ttl_seconds);
int cloud_edge_retrieve_cached_data(const char* data_type, unsigned char** data, size_t* data_size);
int cloud_edge_invalidate_cache(const char* data_type);
int cloud_edge_cleanup_expired_cache(void);
int cloud_edge_get_cache_statistics(CacheStatistics* stats);
int cloud_edge_encrypt_data(const unsigned char* plaintext, size_t plaintext_len, unsigned char* ciphertext, unsigned char* iv);
int cloud_edge_decrypt_data(const unsigned char* ciphertext, size_t ciphertext_len, unsigned char* plaintext, unsigned char* iv);

// Edge Processing Functions
int cloud_edge_create_edge_task(const char* task_type, const unsigned char* input_data, size_t input_size, unsigned int priority);
int cloud_edge_process_edge_task(unsigned int task_id);
int cloud_edge_batch_process_tasks(unsigned int* task_ids, unsigned int task_count);
int cloud_edge_get_processing_results(unsigned int max_results, EdgeTask* results);
int cloud_edge_cancel_edge_task(unsigned int task_id);
int cloud_edge_get_edge_statistics(EdgeStatistics* stats);

// Offline Mode and Sync Functions
int cloud_edge_enable_offline_mode(int enable);
int cloud_edge_queue_data_for_sync(const char* data_type, const unsigned char* data, size_t data_size);
int cloud_edge_sync_when_online(void);
int cloud_edge_get_sync_status(SyncStatistics* stats);
int cloud_edge_handle_connection_recovery(void);
int cloud_edge_resolve_sync_conflicts(unsigned int session_id, int resolution_strategy);
int cloud_edge_set_sync_config(const SyncConfig* config);
int cloud_edge_get_sync_config(SyncConfig* config);

// Delta Update Functions
int cloud_edge_check_for_updates(void);
int cloud_edge_download_delta_update(unsigned int update_id);
int cloud_edge_apply_delta_update(unsigned int update_id, int verify_signature);
int cloud_edge_verify_update_integrity(unsigned int update_id);
int cloud_edge_rollback_update(unsigned int update_id);
int cloud_edge_get_update_statistics(UpdateStatistics* stats);
int cloud_edge_get_available_updates(unsigned int max_updates, DeltaUpdate* updates);
int cloud_edge_set_update_config(const UpdateConfig* config);
int cloud_edge_get_update_config(UpdateConfig* config);

// Configuration Management
int cloud_edge_set_cache_config(const CacheConfig* config);
int cloud_edge_get_cache_config(CacheConfig* config);
int cloud_edge_set_edge_config(const EdgeConfig* config);
int cloud_edge_get_edge_config(EdgeConfig* config);
int cloud_edge_save_configuration(void);
int cloud_edge_load_configuration(void);

// Module Lifecycle Functions
int cloud_edge_module_init(void);
int cloud_edge_module_start(void);
int cloud_edge_module_stop(void);
int cloud_edge_module_cleanup(void);
int cloud_edge_module_get_state(CloudEdgeState* state);
int cloud_edge_module_health_check(void);
int cloud_edge_module_get_version(char* version, size_t version_size);

// Statistics and Monitoring
int cloud_edge_get_module_statistics(unsigned long* total_cache_hits, 
                                     unsigned long* total_cache_misses,
                                     unsigned long* total_edge_tasks,
                                     unsigned long* total_syncs,
                                     unsigned long* total_updates);
int cloud_edge_export_diagnostic_data(char* buffer, size_t buffer_size);
int cloud_edge_performance_tune(const char* parameter, unsigned long value);
int cloud_edge_enable_maintenance_mode(int enable);

// Backup and Recovery
int cloud_edge_backup_configuration(const char* backup_path);
int cloud_edge_restore_configuration(const char* backup_path);
int cloud_edge_export_cache_data(const char* export_path);
int cloud_edge_import_cache_data(const char* import_path);

// Utility Functions
int cloud_edge_generate_checksum(const unsigned char* data, size_t data_size, unsigned char* checksum);
int cloud_edge_compress_data(const unsigned char* input, size_t input_size, unsigned char* output, size_t* output_size);
int cloud_edge_decompress_data(const unsigned char* input, size_t input_size, unsigned char* output, size_t* output_size);
int cloud_edge_base64_encode(const unsigned char* input, size_t input_size, char* output);
int cloud_edge_base64_decode(const char* input, unsigned char* output, size_t* output_size);

// Internal Helper Functions (for module use only)
void* cloud_edge_cache_thread(void* arg);
void* cloud_edge_edge_processing_thread(void* arg);
void* cloud_edge_sync_thread(void* arg);
void* cloud_edge_update_check_thread(void* arg);
int cloud_edge_validate_configuration(void);
void cloud_edge_log_message(int level, const char* format, ...);

// Module Macros
#define CLOUD_EDGE_LOG_ERROR(format, ...) cloud_edge_log_message(1, "[ERROR] " format, ##__VA_ARGS__)
#define CLOUD_EDGE_LOG_WARN(format, ...) cloud_edge_log_message(2, "[WARN] " format, ##__VA_ARGS__)
#define CLOUD_EDGE_LOG_INFO(format, ...) cloud_edge_log_message(3, "[INFO] " format, ##__VA_ARGS__)
#define CLOUD_EDGE_LOG_DEBUG(format, ...) cloud_edge_log_message(4, "[DEBUG] " format, ##__VA_ARGS__)

#endif // __CloudEdgeModule__
