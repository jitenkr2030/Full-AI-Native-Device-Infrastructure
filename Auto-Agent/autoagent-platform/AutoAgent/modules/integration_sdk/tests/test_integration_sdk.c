/*
Copyright 2006 - 2025 AutoAgent Development Team

Test suite for Integration SDK Module
*/

#include "../include/integration_sdk_module.h"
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

// Mock plugin functions for testing
void* mock_plugin_init(void) {
    return (void*)1; // Return non-NULL pointer
}

int mock_plugin_start(void* instance) {
    return 0; // Success
}

int mock_plugin_stop(void* instance) {
    return 0; // Success
}

void mock_plugin_cleanup(void* instance) {
    // Cleanup
}

int mock_plugin_handle_event(void* instance, EventType event_type, void* data) {
    return 0; // Success
}

const char* mock_plugin_get_name(void* instance) {
    return "MockPlugin";
}

const char* mock_plugin_get_version(void* instance) {
    return "1.0.0";
}

const char* mock_plugin_get_description(void* instance) {
    return "Mock plugin for testing";
}

void test_module_initialization() {
    printf("\n=== Testing Module Initialization ===\n");
    
    // Test module init
    int result = integration_sdk_module_init();
    TEST_ASSERT(result == 0, "Module initialization");
    
    // Test module state
    IntegrationSDKState state;
    result = integration_sdk_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get module state");
    TEST_ASSERT(state == INTEGRATION_SDK_STATE_RUNNING, "Initial state should be RUNNING");
    
    // Test version
    char version[128];
    result = integration_sdk_module_get_version(version, sizeof(version));
    TEST_ASSERT(result == 0, "Get module version");
    TEST_ASSERT(strlen(version) > 0, "Version string should not be empty");
    
    printf("Module version: %s\n", version);
}

void test_plugin_management() {
    printf("\n=== Testing Plugin Management ===\n");
    
    // Test get plugin count (should be 0 initially)
    int count = integration_sdk_get_plugin_count();
    TEST_ASSERT(count >= 0, "Get plugin count");
    
    // Test plugin discovery
    PluginRegistration plugins[MAX_PLUGINS];
    int plugin_count = MAX_PLUGINS;
    int result = integration_sdk_discover_plugins("/tmp", plugins, &plugin_count);
    TEST_ASSERT(result == 0, "Discover plugins in directory");
    
    // Test SDK statistics
    SDKStatistics stats;
    result = integration_sdk_get_sdk_statistics(&stats);
    TEST_ASSERT(result == 0, "Get SDK statistics");
    TEST_ASSERT(stats.active_plugins >= 0, "SDK statistics should be valid");
    
    // Test SDK config
    IntegrationSDKConfig config;
    result = integration_sdk_get_sdk_config(&config);
    TEST_ASSERT(result == 0, "Get SDK configuration");
    TEST_ASSERT(config.max_plugins > 0, "Max plugins should be positive");
}

void test_event_system() {
    printf("\n=== Testing Event System ===\n");
    
    // Test event ID generation
    char event_id[128];
    int result = integration_sdk_create_event_id(event_id, sizeof(event_id));
    TEST_ASSERT(result == 0, "Create event ID");
    TEST_ASSERT(strlen(event_id) > 0, "Event ID should not be empty");
    
    // Test event queue size
    int queue_size = integration_sdk_get_event_queue_size();
    TEST_ASSERT(queue_size >= 0, "Get event queue size");
    
    // Test publish event
    char test_data[] = "Test event data";
    result = integration_sdk_publish_event(EVENT_CUSTOM, "test_plugin", 
                                          test_data, strlen(test_data));
    TEST_ASSERT(result == 0, "Publish event");
    
    // Test event queue size after publishing
    int new_queue_size = integration_sdk_get_event_queue_size();
    TEST_ASSERT(new_queue_size >= queue_size, "Event queue should increase or stay same");
    
    // Test publish event async
    result = integration_sdk_publish_event_async(EVENT_CUSTOM, "test_plugin", 
                                                test_data, strlen(test_data));
    TEST_ASSERT(result == 0, "Publish event asynchronously");
}

void test_plugin_operations() {
    printf("\n=== Testing Plugin Operations ===\n");
    
    // Test enable/disable plugin (should handle gracefully)
    int result = integration_sdk_enable_plugin("nonexistent_plugin");
    TEST_ASSERT(result == -1, "Enable non-existent plugin should fail");
    
    result = integration_sdk_disable_plugin("nonexistent_plugin");
    TEST_ASSERT(result == -1, "Disable non-existent plugin should fail");
    
    // Test priority setting (should handle gracefully)
    result = integration_sdk_set_plugin_priority("nonexistent_plugin", PLUGIN_PRIORITY_HIGH);
    TEST_ASSERT(result == -1, "Set priority for non-existent plugin should fail");
    
    // Test plugin info (should handle gracefully)
    PluginRegistration info;
    result = integration_sdk_get_plugin_info("nonexistent_plugin", &info);
    TEST_ASSERT(result == -1, "Get info for non-existent plugin should fail");
}

void test_configuration_management() {
    printf("\n=== Testing Configuration Management ===\n");
    
    // Test plugin configuration
    PluginConfig config;
    char config_data[] = "test_config=value";
    int result = integration_sdk_save_plugin_config("test_plugin", config_data, strlen(config_data));
    TEST_ASSERT(result == 0, "Save plugin configuration");
    
    // Test load plugin configuration
    char loaded_config[256];
    size_t config_size = sizeof(loaded_config);
    result = integration_sdk_load_plugin_config("test_plugin", loaded_config, &config_size);
    TEST_ASSERT(result == 0, "Load plugin configuration");
    
    // Test get plugin configuration
    result = integration_sdk_get_plugin_config("test_plugin", &config);
    TEST_ASSERT(result == 0, "Get plugin configuration");
}

void test_resource_management() {
    printf("\n=== Testing Resource Management ===\n");
    
    // Test plugin memory usage (should handle gracefully)
    int memory_usage = integration_sdk_get_plugin_memory_usage("nonexistent_plugin");
    TEST_ASSERT(memory_usage >= 0, "Get plugin memory usage");
    
    // Test plugin health check
    int health = integration_sdk_check_plugin_health("nonexistent_plugin");
    TEST_ASSERT(health >= 0, "Check plugin health");
    
    // Test plugin reload
    int result = integration_sdk_reload_plugin("nonexistent_plugin");
    TEST_ASSERT(result == -1, "Reload non-existent plugin should fail");
}

void test_event_management() {
    printf("\n=== Testing Event Management ===\n");
    
    // Test wait for event with timeout
    PluginEvent event;
    int result = integration_sdk_wait_for_event(EVENT_CUSTOM, 1000, &event);
    TEST_ASSERT(result == 0, "Wait for event with timeout");
    
    // Test clear event queue
    result = integration_sdk_clear_event_queue();
    TEST_ASSERT(result == 0, "Clear event queue");
    
    // Test set max events per second
    result = integration_sdk_set_max_events_per_second(500);
    TEST_ASSERT(result == 0, "Set max events per second");
}

void test_logging_and_debugging() {
    printf("\n=== Testing Logging and Debugging ===\n");
    
    // Test enable/disable plugin logging
    int result = integration_sdk_enable_plugin_logging("test_plugin");
    TEST_ASSERT(result == 0, "Enable plugin logging");
    
    result = integration_sdk_disable_plugin_logging("test_plugin");
    TEST_ASSERT(result == 0, "Disable plugin logging");
    
    // Test get plugin logs (should handle gracefully)
    char logs[1024];
    size_t log_size = sizeof(logs);
    result = integration_sdk_get_plugin_logs("nonexistent_plugin", logs, &log_size);
    TEST_ASSERT(result == 0, "Get plugin logs (should handle gracefully)");
}

void test_plugin_registration() {
    printf("\n=== Testing Plugin Registration ===\n");
    
    // Test plugin registration API
    PluginRegistration registration;
    memset(&registration, 0, sizeof(registration));
    int result;
    
    strncpy(registration.name, "TestPlugin", sizeof(registration.name) - 1);
    strncpy(registration.version, "1.0.0", sizeof(registration.version) - 1);
    strncpy(registration.description, "Test plugin for registration", sizeof(registration.description) - 1);
    registration.priority = PLUGIN_PRIORITY_NORMAL;
    registration.init_func = mock_plugin_init;
    registration.start_func = mock_plugin_start;
    registration.stop_func = mock_plugin_stop;
    registration.cleanup_func = mock_plugin_cleanup;
    registration.handle_event_func = mock_plugin_handle_event;
    registration.get_name_func = mock_plugin_get_name;
    registration.get_version_func = mock_plugin_get_version;
    registration.get_description_func = mock_plugin_get_description;
    
    result = integration_sdk_register_plugin(&registration);
    TEST_ASSERT(result == 0, "Register plugin");
    
    // Test unregister plugin
    result = integration_sdk_unregister_plugin("TestPlugin");
    TEST_ASSERT(result == 0, "Unregister plugin");
}

void test_utility_functions() {
    printf("\n=== Testing Utility Functions ===\n");
    
    // Test plugin validation
    int result = integration_sdk_validate_plugin("/nonexistent/plugin.so");
    TEST_ASSERT(result == 0, "Validate non-existent plugin (should handle gracefully)");
    
    // Test get error message
    char* error_msg = integration_sdk_get_error_message();
    TEST_ASSERT(error_msg != NULL, "Get error message");
    
    // Test set log level
    result = integration_sdk_set_log_level(2);
    TEST_ASSERT(result == 0, "Set log level");
}

void test_module_lifecycle() {
    printf("\n=== Testing Module Lifecycle ===\n");
    
    // Test module start
    int result = integration_sdk_module_start();
    TEST_ASSERT(result == 0, "Module start");
    
    // Test module stop
    result = integration_sdk_module_stop();
    TEST_ASSERT(result == 0, "Module stop");
    
    // Test module cleanup
    result = integration_sdk_module_cleanup();
    TEST_ASSERT(result == 0, "Module cleanup");
}

void run_all_tests() {
    printf("=== Integration SDK Module Test Suite ===\n");
    
    test_module_initialization();
    test_plugin_management();
    test_event_system();
    test_plugin_operations();
    test_configuration_management();
    test_resource_management();
    test_event_management();
    test_logging_and_debugging();
    test_plugin_registration();
    test_utility_functions();
    test_module_lifecycle();
    
    printf("\n=== Test Summary ===\n");
    printf("Tests passed: %d\n", tests_passed);
    printf("Tests failed: %d\n", tests_failed);
    printf("Total tests: %d\n", tests_passed + tests_failed);
    
    if (tests_failed == 0) {
        printf("\n✓ All tests passed! Integration SDK Module is working correctly.\n");
    } else {
        printf("\n✗ Some tests failed. Please check the implementation.\n");
    }
}

int main() {
    run_all_tests();
    return tests_failed;
}