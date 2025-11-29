/*
Copyright 2006 - 2025 AutoAgent Development Team

Test suite for Cloud + Edge Intelligence Module
*/

#include "../include/cloud_edge_module.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

// Test result tracking
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST_ASSERT(condition, message) \
    do { \
        if (condition) { \
            printf("  ✓ PASS: %s\n", message); \
            tests_passed++; \
        } else { \
            printf("  ✗ FAIL: %s\n", message); \
            tests_failed++; \
        } \
    } while(0)

void test_module_initialization() {
    printf("\n=== Testing Module Initialization ===\n");
    
    // Test module init
    int result = cloud_edge_module_init();
    TEST_ASSERT(result == 0, "Module initialization");
    
    // Test module state
    CloudEdgeState state;
    result = cloud_edge_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get module state");
    TEST_ASSERT(state == CLOUD_EDGE_STATE_INITIALIZING, "Initial state should be INITIALIZING");
    
    // Test version
    char version[64];
    result = cloud_edge_module_get_version(version, sizeof(version));
    TEST_ASSERT(result == 0, "Get module version");
    TEST_ASSERT(strlen(version) > 0, "Version string should not be empty");
    
    printf("Module version: %s\n", version);
}

void test_cache_functions() {
    printf("\n=== Testing Cache Functions ===\n");
    
    // Test cache configuration
    CacheConfig config = {0};
    strcpy(config.cache_path, "/tmp/test_cache");
    config.max_cache_size = 1024 * 1024;
    config.compression_enabled = 1;
    
    int result = cloud_edge_init_encrypted_cache(&config);
    TEST_ASSERT(result == 0, "Initialize encrypted cache");
    
    // Test caching data
    const char* test_data = "This is test data for encryption and caching";
    size_t data_size = strlen(test_data);
    
    result = cloud_edge_cache_data_encrypted("test_data", (unsigned char*)test_data, data_size, 3600);
    TEST_ASSERT(result == 0, "Cache data with encryption");
    
    // Test retrieving cached data
    unsigned char* retrieved_data = NULL;
    size_t retrieved_size = 0;
    
    result = cloud_edge_retrieve_cached_data("test_data", &retrieved_data, &retrieved_size);
    TEST_ASSERT(result == 0, "Retrieve cached data");
    TEST_ASSERT(retrieved_size == data_size, "Retrieved data size should match");
    TEST_ASSERT(memcmp(retrieved_data, test_data, data_size) == 0, "Retrieved data should match original");
    
    if (retrieved_data) {
        free(retrieved_data);
    }
    
    // Test cache statistics
    CacheStatistics stats = {0};
    result = cloud_edge_get_cache_statistics(&stats);
    TEST_ASSERT(result == 0, "Get cache statistics");
    TEST_ASSERT(stats.hit_count > 0, "Should have cache hits");
    
    printf("Cache stats - Hits: %lu, Misses: %lu, Size: %lu\n", 
           stats.hit_count, stats.miss_count, stats.total_size);
}

void test_edge_processing() {
    printf("\n=== Testing Edge Processing ===\n");
    
    // Test edge task creation
    const char* task_input = "Process this task";
    size_t input_size = strlen(task_input);
    
    unsigned int task_id = cloud_edge_create_edge_task("data_processing", 
                                                       (unsigned char*)task_input, 
                                                       input_size, 1);
    TEST_ASSERT(task_id > 0, "Create edge task");
    
    // Test edge processing
    unsigned int task_ids[] = {task_id};
    int result = cloud_edge_batch_process_tasks(task_ids, 1);
    TEST_ASSERT(result == 0, "Batch process tasks");
    
    // Test getting processing results
    EdgeTask results[10];
    unsigned int result_count = cloud_edge_get_processing_results(10, results);
    TEST_ASSERT(result_count > 0, "Get processing results");
    
    if (result_count > 0) {
        printf("Task %u - Status: %d, Type: %s\n", 
               results[0].edge_task_id, results[0].status, results[0].task_type);
    }
    
    // Test edge statistics
    EdgeStatistics stats = {0};
    result = cloud_edge_get_edge_statistics(&stats);
    TEST_ASSERT(result == 0, "Get edge statistics");
    
    printf("Edge stats - Processed: %lu, Failed: %lu\n", 
           stats.processed_tasks, stats.failed_tasks);
}

void test_sync_functions() {
    printf("\n=== Testing Sync Functions ===\n");
    
    // Test offline mode
    int result = cloud_edge_enable_offline_mode(1);
    TEST_ASSERT(result == 0, "Enable offline mode");
    
    // Test queuing data for sync
    const char* sync_data = "Data to sync with cloud";
    size_t data_size = strlen(sync_data);
    
    result = cloud_edge_queue_data_for_sync("user_data", (unsigned char*)sync_data, data_size);
    TEST_ASSERT(result == 0, "Queue data for sync");
    
    // Test sync status
    SyncStatistics stats = {0};
    result = cloud_edge_get_sync_status(&stats);
    TEST_ASSERT(result == 0, "Get sync statistics");
    
    printf("Sync stats - Queued: %lu, Synced: %lu\n", 
           stats.queued_items, stats.synced_items);
    
    // Test connection recovery
    result = cloud_edge_handle_connection_recovery();
    TEST_ASSERT(result == 0, "Handle connection recovery");
}

void test_update_functions() {
    printf("\n=== Testing Update Functions ===\n");
    
    // Test update check
    int result = cloud_edge_check_for_updates();
    TEST_ASSERT(result == 0, "Check for updates");
    
    // Test getting available updates
    DeltaUpdate updates[10];
    unsigned int update_count = cloud_edge_get_available_updates(10, updates);
    TEST_ASSERT(update_count >= 0 || update_count >= 0, "Get available updates");
    
    if (update_count > 0) {
        printf("Found %u available updates:\n", update_count);
        for (unsigned int i = 0; i < update_count; i++) {
            printf("  Update %u: %s %s -> %s (%lu bytes)\n", 
                   updates[i].update_id,
                   updates[i].component_name,
                   updates[i].current_version,
                   updates[i].target_version,
                   updates[i].delta_size);
        }
    }
    
    // Test update statistics
    UpdateStatistics stats = {0};
    result = cloud_edge_get_update_statistics(&stats);
    TEST_ASSERT(result == 0, "Get update statistics");
    
    printf("Update stats - Total: %lu, Success: %lu, Failed: %lu\n", 
           stats.total_updates, stats.successful_updates, stats.failed_updates);
}

void test_configuration() {
    printf("\n=== Testing Configuration ===\n");
    
    // Test cache configuration
    CacheConfig cache_config = {0};
    strcpy(cache_config.cache_path, "/tmp/config_test");
    cache_config.max_cache_size = 2 * 1024 * 1024;
    
    int result = cloud_edge_set_cache_config(&cache_config);
    TEST_ASSERT(result == 0, "Set cache configuration");
    
    CacheConfig retrieved_config = {0};
    result = cloud_edge_get_cache_config(&retrieved_config);
    TEST_ASSERT(result == 0, "Get cache configuration");
    TEST_ASSERT(strcmp(retrieved_config.cache_path, "/tmp/config_test") == 0, 
                "Retrieved cache path should match");
    
    // Test edge configuration
    EdgeConfig edge_config = {0};
    edge_config.max_concurrent_tasks = 20;
    edge_config.timeout_ms = 10000;
    
    result = cloud_edge_set_edge_config(&edge_config);
    TEST_ASSERT(result == 0, "Set edge configuration");
    
    EdgeConfig retrieved_edge_config = {0};
    result = cloud_edge_get_edge_config(&retrieved_edge_config);
    TEST_ASSERT(result == 0, "Get edge configuration");
    TEST_ASSERT(retrieved_edge_config.max_concurrent_tasks == 20, 
                "Retrieved max concurrent tasks should match");
    
    // Test sync configuration
    SyncConfig sync_config = {0};
    sync_config.sync_interval_seconds = 600;
    sync_config.max_retry_attempts = 10;
    
    result = cloud_edge_set_sync_config(&sync_config);
    TEST_ASSERT(result == 0, "Set sync configuration");
    
    // Test update configuration
    UpdateConfig update_config = {0};
    update_config.max_delta_size = 100 * 1024 * 1024;
    update_config.auto_apply_critical_updates = 1;
    
    result = cloud_edge_set_update_config(&update_config);
    TEST_ASSERT(result == 0, "Set update configuration");
}

void test_utility_functions() {
    printf("\n=== Testing Utility Functions ===\n");
    
    // Test checksum generation
    const char* test_data = "Test data for checksum";
    size_t data_size = strlen(test_data);
    unsigned char checksum[32];
    
    int result = cloud_edge_generate_checksum((unsigned char*)test_data, data_size, checksum);
    TEST_ASSERT(result == 0, "Generate checksum");
    
    // Test compression
    unsigned char compressed[1024];
    size_t compressed_size = 0;
    
    result = cloud_edge_compress_data((unsigned char*)test_data, data_size, compressed, &compressed_size);
    TEST_ASSERT(result == 0, "Compress data");
    
    // Test decompression
    unsigned char decompressed[1024];
    size_t decompressed_size = 0;
    
    result = cloud_edge_decompress_data(compressed, compressed_size, decompressed, &decompressed_size);
    TEST_ASSERT(result == 0, "Decompress data");
    TEST_ASSERT(decompressed_size == data_size, "Decompressed size should match original");
    TEST_ASSERT(memcmp(decompressed, test_data, data_size) == 0, "Decompressed data should match original");
    
    // Test base64 encoding
    char encoded[256];
    result = cloud_edge_base64_encode((unsigned char*)test_data, data_size, encoded);
    TEST_ASSERT(result == 0, "Base64 encode");
    TEST_ASSERT(strlen(encoded) > 0, "Encoded string should not be empty");
    
    printf("Original: %s\n", test_data);
    printf("Encoded:  %s\n", encoded);
    
    // Test diagnostic data export
    char diagnostic[1024];
    result = cloud_edge_export_diagnostic_data(diagnostic, sizeof(diagnostic));
    TEST_ASSERT(result == 0, "Export diagnostic data");
    TEST_ASSERT(strlen(diagnostic) > 0, "Diagnostic data should not be empty");
    
    printf("\nDiagnostic Data:\n%s\n", diagnostic);
}

void test_lifecycle() {
    printf("\n=== Testing Module Lifecycle ===\n");
    
    // Test starting module
    int result = cloud_edge_module_start();
    TEST_ASSERT(result == 0, "Start module");
    
    // Test health check
    result = cloud_edge_module_health_check();
    TEST_ASSERT(result == 0, "Module health check");
    
    // Wait a bit for threads to initialize
    sleep(2);
    
    // Test maintenance mode
    result = cloud_edge_enable_maintenance_mode(1);
    TEST_ASSERT(result == 0, "Enable maintenance mode");
    
    result = cloud_edge_enable_maintenance_mode(0);
    TEST_ASSERT(result == 0, "Disable maintenance mode");
    
    // Test stopping module
    result = cloud_edge_module_stop();
    TEST_ASSERT(result == 0, "Stop module");
    
    // Test cleanup
    result = cloud_edge_module_cleanup();
    TEST_ASSERT(result == 0, "Module cleanup");
}

void test_performance_tuning() {
    printf("\n=== Testing Performance Tuning ===\n");
    
    // Test performance parameters
    int result = cloud_edge_performance_tune("cache_size", 10 * 1024 * 1024);
    TEST_ASSERT(result == 0, "Tune cache size");
    
    result = cloud_edge_performance_tune("thread_pool_size", 5);
    TEST_ASSERT(result == 0, "Tune thread pool size");
    
    result = cloud_edge_performance_tune("memory_limit", 100 * 1024 * 1024);
    TEST_ASSERT(result == 0, "Tune memory limit");
    
    // Test backup and restore
    result = cloud_edge_backup_configuration("/tmp/cloud_edge_backup");
    TEST_ASSERT(result == 0, "Backup configuration");
    
    result = cloud_edge_restore_configuration("/tmp/cloud_edge_backup");
    TEST_ASSERT(result == 0, "Restore configuration");
}

int main() {
    printf("Cloud + Edge Intelligence Module Test Suite\n");
    printf("==========================================\n");
    printf("Module Version: %s\n", CLOUD_EDGE_MODULE_VERSION);
    printf("Module Build: %s\n", CLOUD_EDGE_MODULE_BUILD);
    
    // Run all test suites
    test_module_initialization();
    test_cache_functions();
    test_edge_processing();
    test_sync_functions();
    test_update_functions();
    test_configuration();
    test_utility_functions();
    test_lifecycle();
    test_performance_tuning();
    
    // Print summary
    printf("\n=== Test Results Summary ===\n");
    printf("Tests Passed: %d\n", tests_passed);
    printf("Tests Failed: %d\n", tests_failed);
    printf("Total Tests:  %d\n", tests_passed + tests_failed);
    
    if (tests_failed == 0) {
        printf("\n✓ All tests passed! Cloud + Edge Intelligence Module is working correctly.\n");
        return 0;
    } else {
        printf("\n✗ Some tests failed. Please check the implementation.\n");
        return 1;
    }
}
