/**
 * @file test_siem_integration.c
 * @brief SIEM Integration Module Test Suite
 * @version 1.0.0
 * @date 2025-11-29
 * @author MiniMax Agent
 * 
 * Comprehensive test suite for SIEM integration functionality.
 */

#include "siem_integration_module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>

// Test result tracking
typedef struct {
    int passed;
    int failed;
    int total;
} TestResults;

static TestResults g_test_results = {0, 0, 0};

// Test helper macros
#define TEST_ASSERT(condition, test_name) \
    do { \
        g_test_results.total++; \
        if (condition) { \
            g_test_results.passed++; \
            printf("  ✓ PASS: %s\n", test_name); \
        } else { \
            g_test_results.failed++; \
            printf("  ✗ FAIL: %s\n", test_name); \
        } \
    } while(0)

#define TEST_ASSERT_EQUAL(expected, actual, test_name) \
    TEST_ASSERT((expected) == (actual), test_name)

#define TEST_ASSERT_NOT_NULL(ptr, test_name) \
    TEST_ASSERT((ptr) != NULL, test_name)

#define TEST_ASSERT_NULL(ptr, test_name) \
    TEST_ASSERT((ptr) == NULL, test_name)

// Test functions
static void test_module_lifecycle(void);
static void test_configuration_management(void);
static void test_event_normalization(void);
static void test_event_processing(void);
static void test_connection_management(void);
static void test_statistics_monitoring(void);
static void test_platform_specific_functions(void);
static void test_utility_functions(void);
static void test_health_monitoring(void);
static void test_error_handling(void);

// Test helper functions
static void create_sample_event(NormalizedEvent* event);
static void create_sample_config(SIEMConfig* config, SIEMPlatformType platform);

int main(void) {
    printf("=== SIEM Integration Module Test Suite ===\n\n");
    
    // Initialize module for testing
    if (siem_integration_module_init() != 0) {
        printf("Failed to initialize SIEM integration module\n");
        return 1;
    }
    
    // Run all test suites
    test_module_lifecycle();
    test_configuration_management();
    test_event_normalization();
    test_event_processing();
    test_connection_management();
    test_statistics_monitoring();
    test_platform_specific_functions();
    test_utility_functions();
    test_health_monitoring();
    test_error_handling();
    
    // Print test summary
    printf("\n=== Test Summary ===\n");
    printf("Tests passed: %d\n", g_test_results.passed);
    printf("Tests failed: %d\n", g_test_results.failed);
    printf("Total tests: %d\n", g_test_results.total);
    
    // Cleanup
    siem_integration_module_cleanup();
    
    return (g_test_results.failed == 0) ? 0 : 1;
}

static void test_module_lifecycle(void) {
    printf("\n=== Testing Module Lifecycle ===\n");
    
    int result;
    
    // Test module initialization (already done in main, but test again)
    result = siem_integration_module_init();
    TEST_ASSERT(result == 0, "Module re-initialization should succeed");
    
    // Test getting module state
    SIEMModuleState state;
    result = siem_integration_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get module state");
    TEST_ASSERT(state == SIEM_MODULE_STATE_STOPPED, "Initial state should be STOPPED");
    
    // Test getting module version
    const char* version = siem_integration_module_get_version();
    TEST_ASSERT_NOT_NULL(version, "Get module version");
    TEST_ASSERT(strlen(version) > 0, "Version string should not be empty");
    printf("Module version: %s\n", version);
    
    // Test module start
    result = siem_integration_module_start();
    TEST_ASSERT(result == 0, "Module start");
    
    // Check state after start
    result = siem_integration_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get state after start");
    TEST_ASSERT(state == SIEM_MODULE_STATE_RUNNING, "State should be RUNNING after start");
    
    // Test module stop
    result = siem_integration_module_stop();
    TEST_ASSERT(result == 0, "Module stop");
    
    // Check state after stop
    result = siem_integration_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get state after stop");
    TEST_ASSERT(state == SIEM_MODULE_STATE_STOPPED, "State should be STOPPED after stop");
}

static void test_configuration_management(void) {
    printf("\n=== Testing Configuration Management ===\n");
    
    int result;
    
    // Initialize module
    result = siem_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for config tests");
    
    // Test getting default configuration
    SIEMModuleConfig config;
    result = siem_integration_module_get_config(&config);
    TEST_ASSERT(result == 0, "Get default module configuration");
    TEST_ASSERT(config.max_events_per_second > 0, "Max events per second should be positive");
    TEST_ASSERT(config.event_queue_size > 0, "Event queue size should be positive");
    
    // Test setting custom configuration
    SIEMModuleConfig custom_config;
    memset(&custom_config, 0, sizeof(custom_config));
    custom_config.enable_splunk = true;
    custom_config.enable_elastic = false;
    custom_config.enable_qradar = true;
    custom_config.max_events_per_second = 5000;
    custom_config.event_queue_size = 10000;
    
    result = siem_integration_module_set_config(&custom_config);
    TEST_ASSERT(result == 0, "Set custom module configuration");
    
    // Verify configuration was set
    SIEMModuleConfig retrieved_config;
    result = siem_integration_module_get_config(&retrieved_config);
    TEST_ASSERT(result == 0, "Retrieve updated configuration");
    TEST_ASSERT(retrieved_config.enable_splunk == true, "Splunk should be enabled");
    TEST_ASSERT(retrieved_config.enable_elastic == false, "Elastic should be disabled");
    TEST_ASSERT(retrieved_config.enable_qradar == true, "QRadar should be enabled");
    TEST_ASSERT(retrieved_config.max_events_per_second == 5000, "Custom max events per second");
}

static void test_event_normalization(void) {
    printf("\n=== Testing Event Normalization ===\n");
    
    int result;
    
    // Initialize module
    result = siem_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for normalization tests");
    
    // Test normalizing a raw event
    const char* raw_event = "{\"timestamp\": \"2025-11-29T14:56:22Z\", \"event_type\": \"authentication\", \"user\": \"testuser\", \"action\": \"login\", \"result\": \"success\"}";
    int raw_event_len = strlen(raw_event);
    
    NormalizedEvent normalized;
    result = siem_integration_normalize_event(raw_event, raw_event_len, &normalized);
    TEST_ASSERT(result == 0, "Normalize raw event");
    TEST_ASSERT(strlen(normalized.event_id) > 0, "Event ID should be generated");
    TEST_ASSERT(normalized.timestamp > 0, "Timestamp should be set");
    TEST_ASSERT(strlen(normalized.hostname) > 0, "Hostname should be set");
    TEST_ASSERT(strlen(normalized.message) > 0, "Message should be extracted");
    
    // Test with NULL parameters
    result = siem_integration_normalize_event(NULL, 0, &normalized);
    TEST_ASSERT(result != 0, "Normalize with NULL event should fail");
    
    result = siem_integration_normalize_event(raw_event, raw_event_len, NULL);
    TEST_ASSERT(result != 0, "Normalize with NULL result should fail");
}

static void test_event_processing(void) {
    printf("\n=== Testing Event Processing ===\n");
    
    int result;
    
    // Initialize module
    result = siem_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for processing tests");
    
    // Create a sample event
    NormalizedEvent event;
    create_sample_event(&event);
    
    // Test synchronous event processing
    result = siem_integration_process_event(&event);
    TEST_ASSERT(result == 0, "Process event synchronously");
    
    // Test asynchronous event processing
    result = siem_integration_process_event_async(&event);
    TEST_ASSERT(result == 0, "Process event asynchronously");
    
    // Test event queue management
    int queue_size = siem_integration_get_event_queue_size();
    TEST_ASSERT(queue_size >= 0, "Get event queue size");
    
    result = siem_integration_clear_event_queue();
    TEST_ASSERT(result == 0, "Clear event queue");
    
    int new_queue_size = siem_integration_get_event_queue_size();
    TEST_ASSERT(new_queue_size == 0, "Queue should be empty after clear");
}

static void test_connection_management(void) {
    printf("\n=== Testing Connection Management ===\n");
    
    int result;
    
    // Initialize module
    result = siem_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for connection tests");
    
    // Create sample configurations
    SIEMConfig splunk_config, elastic_config, qradar_config;
    create_sample_config(&splunk_config, SIEM_PLATFORM_SPLUNK);
    create_sample_config(&elastic_config, SIEM_PLATFORM_ELASTIC);
    create_sample_config(&qradar_config, SIEM_PLATFORM_QRADAR);
    
    // Test adding SIEM platforms
    result = siem_integration_add_siem_platform(&splunk_config);
    TEST_ASSERT(result == 0, "Add Splunk platform");
    
    result = siem_integration_add_siem_platform(&elastic_config);
    TEST_ASSERT(result == 0, "Add Elastic platform");
    
    result = siem_integration_add_siem_platform(&qradar_config);
    TEST_ASSERT(result == 0, "Add QRadar platform");
    
    // Test retrieving configurations
    SIEMConfig configs[3];
    int config_count = 0;
    result = siem_integration_get_siem_configs(configs, &config_count, 3);
    TEST_ASSERT(result == 0, "Get SIEM configurations");
    TEST_ASSERT(config_count >= 3, "Should have at least 3 configurations");
    
    // Test connection status
    SIEMConnectionState state;
    result = siem_integration_get_connection_status(SIEM_PLATFORM_SPLUNK, &state);
    TEST_ASSERT(result == 0, "Get Splunk connection status");
    
    // Test connecting to platforms
    result = siem_integration_connect_siem_platform(SIEM_PLATFORM_SPLUNK);
    TEST_ASSERT(result == 0, "Connect to Splunk");
    
    result = siem_integration_connect_siem_platform(SIEM_PLATFORM_ELASTIC);
    TEST_ASSERT(result == 0, "Connect to Elastic");
    
    result = siem_integration_connect_siem_platform(SIEM_PLATFORM_QRADAR);
    TEST_ASSERT(result == 0, "Connect to QRadar");
    
    // Verify connection status
    bool connected = false;
    result = siem_integration_test_connection(SIEM_PLATFORM_SPLUNK, &connected);
    TEST_ASSERT(result == 0, "Test Splunk connection");
    TEST_ASSERT(connected == true, "Splunk should be connected");
    
    // Test disconnecting
    result = siem_integration_disconnect_siem_platform(SIEM_PLATFORM_SPLUNK);
    TEST_ASSERT(result == 0, "Disconnect from Splunk");
    
    result = siem_integration_test_connection(SIEM_PLATFORM_SPLUNK, &connected);
    TEST_ASSERT(result == 0, "Test Splunk connection after disconnect");
    TEST_ASSERT(connected == false, "Splunk should be disconnected");
    
    // Test removing platform
    result = siem_integration_remove_siem_platform(SIEM_PLATFORM_SPLUNK);
    TEST_ASSERT(result == 0, "Remove Splunk platform");
    
    // Test connection to non-existent platform
    result = siem_integration_connect_siem_platform(SIEM_PLATFORM_NONE);
    TEST_ASSERT(result != 0, "Connect to non-existent platform should fail");
}

static void test_statistics_monitoring(void) {
    printf("\n=== Testing Statistics and Monitoring ===\n");
    
    int result;
    
    // Initialize module
    result = siem_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for statistics tests");
    
    // Get initial statistics
    SIEMStatistics stats;
    result = siem_integration_get_statistics(&stats);
    TEST_ASSERT(result == 0, "Get initial statistics");
    TEST_ASSERT(stats.module_start_time > 0, "Start time should be set");
    
    // Process some events to generate statistics
    NormalizedEvent event;
    create_sample_event(&event);
    
    for (int i = 0; i < 10; i++) {
        siem_integration_process_event(&event);
    }
    
    // Get updated statistics
    SIEMStatistics updated_stats;
    result = siem_integration_get_statistics(&updated_stats);
    TEST_ASSERT(result == 0, "Get updated statistics");
    TEST_ASSERT(updated_stats.events_received >= 10, "Should have received events");
    
    // Test statistics reset
    result = siem_integration_reset_statistics();
    TEST_ASSERT(result == 0, "Reset statistics");
    
    SIEMStatistics reset_stats;
    result = siem_integration_get_statistics(&reset_stats);
    TEST_ASSERT(result == 0, "Get statistics after reset");
    TEST_ASSERT(reset_stats.events_received == 0, "Events received should be zero after reset");
    TEST_ASSERT(reset_stats.module_start_time > 0, "Start time should remain after reset");
    
    // Test setting log level
    result = siem_integration_set_log_level(2);
    TEST_ASSERT(result == 0, "Set log level");
}

static void test_platform_specific_functions(void) {
    printf("\n=== Testing Platform-Specific Functions ===\n");
    
    int result;
    
    // Test Splunk functions
    SIEMConfig config;
    create_sample_config(&config, SIEM_PLATFORM_SPLUNK);
    
    void* splunk_handle = NULL;
    result = splunk_connect(&config, &splunk_handle);
    TEST_ASSERT(result == 0, "Splunk connect");
    TEST_ASSERT_NOT_NULL(splunk_handle, "Splunk handle should be created");
    
    NormalizedEvent event;
    create_sample_event(&event);
    
    result = splunk_send_event(splunk_handle, &event);
    TEST_ASSERT(result == 0, "Splunk send event");
    
    result = splunk_authenticate(splunk_handle);
    TEST_ASSERT(result == 0, "Splunk authenticate");
    
    result = splunk_disconnect(splunk_handle);
    TEST_ASSERT(result == 0, "Splunk disconnect");
    
    // Test Elastic functions
    create_sample_config(&config, SIEM_PLATFORM_ELASTIC);
    
    void* elastic_handle = NULL;
    result = elastic_connect(&config, &elastic_handle);
    TEST_ASSERT(result == 0, "Elastic connect");
    TEST_ASSERT_NOT_NULL(elastic_handle, "Elastic handle should be created");
    
    result = elastic_send_event(elastic_handle, &event);
    TEST_ASSERT(result == 0, "Elastic send event");
    
    result = elastic_authenticate(elastic_handle);
    TEST_ASSERT(result == 0, "Elastic authenticate");
    
    result = elastic_disconnect(elastic_handle);
    TEST_ASSERT(result == 0, "Elastic disconnect");
    
    // Test QRadar functions
    create_sample_config(&config, SIEM_PLATFORM_QRADAR);
    
    void* qradar_handle = NULL;
    result = qradar_connect(&config, &qradar_handle);
    TEST_ASSERT(result == 0, "QRadar connect");
    TEST_ASSERT_NOT_NULL(qradar_handle, "QRadar handle should be created");
    
    result = qradar_send_event(qradar_handle, &event);
    TEST_ASSERT(result == 0, "QRadar send event");
    
    result = qradar_authenticate(qradar_handle);
    TEST_ASSERT(result == 0, "QRadar authenticate");
    
    result = qradar_disconnect(qradar_handle);
    TEST_ASSERT(result == 0, "QRadar disconnect");
}

static void test_utility_functions(void) {
    printf("\n=== Testing Utility Functions ===\n");
    
    // Test platform type conversions
    const char* splunk_str = siem_platform_type_to_string(SIEM_PLATFORM_SPLUNK);
    TEST_ASSERT_NOT_NULL(splunk_str, "Platform type to string");
    TEST_ASSERT(strcmp(splunk_str, "Splunk") == 0, "Splunk string should match");
    
    const char* elastic_str = siem_platform_type_to_string(SIEM_PLATFORM_ELASTIC);
    TEST_ASSERT_NOT_NULL(elastic_str, "Elastic platform type to string");
    TEST_ASSERT(strcmp(elastic_str, "Elastic Security") == 0, "Elastic string should match");
    
    const char* qradar_str = siem_platform_type_to_string(SIEM_PLATFORM_QRADAR);
    TEST_ASSERT_NOT_NULL(qradar_str, "QRadar platform type to string");
    TEST_ASSERT(strcmp(qradar_str, "IBM QRadar") == 0, "QRadar string should match");
    
    // Test string to platform type conversion
    SIEMPlatformType splunk_type = siem_string_to_platform_type("splunk");
    TEST_ASSERT(splunk_type == SIEM_PLATFORM_SPLUNK, "String to Splunk type");
    
    SIEMPlatformType elastic_type = siem_string_to_platform_type("elastic");
    TEST_ASSERT(elastic_type == SIEM_PLATFORM_ELASTIC, "String to Elastic type");
    
    SIEMPlatformType qradar_type = siem_string_to_platform_type("qradar");
    TEST_ASSERT(qradar_type == SIEM_PLATFORM_QRADAR, "String to QRadar type");
    
    SIEMPlatformType none_type = siem_string_to_platform_type("unknown");
    TEST_ASSERT(none_type == SIEM_PLATFORM_NONE, "Unknown string to NONE type");
    
    // Test connection state conversions
    const char* connected_str = siem_connection_state_to_string(SIEM_STATE_CONNECTED);
    TEST_ASSERT_NOT_NULL(connected_str, "Connection state to string");
    TEST_ASSERT(strcmp(connected_str, "Connected") == 0, "Connected string should match");
    
    const char* error_str = siem_connection_state_to_string(SIEM_STATE_ERROR);
    TEST_ASSERT_NOT_NULL(error_str, "Error state to string");
    TEST_ASSERT(strcmp(error_str, "Error") == 0, "Error string should match");
    
    // Test severity conversions
    const char* high_severity_str = siem_severity_to_string(SIEM_SEVERITY_HIGH);
    TEST_ASSERT_NOT_NULL(high_severity_str, "Severity to string");
    TEST_ASSERT(strcmp(high_severity_str, "High") == 0, "High severity string should match");
    
    SIEMSeverityLevel medium_severity = siem_string_to_severity("medium");
    TEST_ASSERT(medium_severity == SIEM_SEVERITY_MEDIUM, "String to medium severity");
    
    // Test error message function
    const char* error_msg = siem_get_error_message(123);
    TEST_ASSERT_NOT_NULL(error_msg, "Error message function");
    TEST_ASSERT(strlen(error_msg) > 0, "Error message should not be empty");
}

static void test_health_monitoring(void) {
    printf("\n=== Testing Health Monitoring ===\n");
    
    int result;
    
    // Initialize module
    result = siem_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for health tests");
    
    // Test health status
    SIEMHealthStatus health;
    result = siem_integration_get_health_status(&health);
    TEST_ASSERT(result == 0, "Get health status");
    TEST_ASSERT(health.last_health_check > 0, "Health check timestamp should be set");
    
    // Test enabling health monitoring
    result = siem_integration_enable_health_monitoring(true);
    TEST_ASSERT(result == 0, "Enable health monitoring");
    
    // Test setting health check interval
    result = siem_integration_set_health_check_interval(60);
    TEST_ASSERT(result == 0, "Set health check interval");
    TEST_ASSERT(siem_integration_set_health_check_interval(0) != 0, "Invalid interval should fail");
    
    // Test health check
    result = siem_integration_check_health();
    TEST_ASSERT(result == 0, "Perform health check");
}

static void test_error_handling(void) {
    printf("\n=== Testing Error Handling ===\n");
    
    int result;
    
    // Test with uninitialized module
    siem_integration_module_cleanup();  // Clean up first
    result = siem_integration_module_get_state(NULL);
    TEST_ASSERT(result != 0, "Get state with NULL pointer should fail");
    
    // Reinitialize for other tests
    siem_integration_module_init();
    
    // Test with NULL event
    NormalizedEvent event;
    create_sample_event(&event);
    result = siem_integration_process_event(NULL);
    TEST_ASSERT(result != 0, "Process NULL event should fail");
    
    // Test with NULL normalized event
    result = siem_integration_normalize_event("test", 4, NULL);
    TEST_ASSERT(result != 0, "Normalize to NULL should fail");
    
    // Test connection with NULL config
    result = siem_integration_connect_siem_platform(SIEM_PLATFORM_SPLUNK);
    TEST_ASSERT(result != 0, "Connect with unconfigured platform should fail");
    
    // Test platform operations with NULL handles
    SIEMConfig config;
    create_sample_config(&config, SIEM_PLATFORM_SPLUNK);
    
    result = splunk_send_event(NULL, &event);
    TEST_ASSERT(result != 0, "Splunk send with NULL handle should fail");
    
    result = splunk_disconnect(NULL);
    TEST_ASSERT(result == 0, "Splunk disconnect with NULL handle should succeed");
}

/**
 * Test Helper Functions
 */
static void create_sample_event(NormalizedEvent* event) {
    if (!event) return;
    
    memset(event, 0, sizeof(NormalizedEvent));
    
    // Generate event ID
    snprintf(event->event_id, sizeof(event->event_id), "TEST_EVT_%llu", (unsigned long long)time(NULL));
    
    // Set timestamp
    event->timestamp = time(NULL) * 1000;
    
    // Set basic fields
    snprintf(event->hostname, sizeof(event->hostname), "test-host");
    snprintf(event->user, sizeof(event->user), "testuser");
    snprintf(event->action, sizeof(event->action), "login");
    snprintf(event->severity, sizeof(event->severity), "medium");
    snprintf(event->source_ip, sizeof(event->source_ip), "192.168.1.100");
    snprintf(event->dest_ip, sizeof(event->dest_ip), "192.168.1.1");
    event->source_port = 12345;
    event->dest_port = 80;
    snprintf(event->protocol, sizeof(event->protocol), "TCP");
    snprintf(event->message, sizeof(event->message), "Test event for SIEM integration");
    snprintf(event->event_type, sizeof(event->event_type), "authentication");
    snprintf(event->category, sizeof(event->category), "security");
    event->confidence_score = 75;
    event->is_threat = false;
    event->custom_field_count = 0;
}

static void create_sample_config(SIEMConfig* config, SIEMPlatformType platform) {
    if (!config) return;
    
    memset(config, 0, sizeof(SIEMConfig));
    
    config->platform = platform;
    config->enabled = true;
    config->port = 8080;
    config->use_ssl = false;
    config->verify_cert = true;
    config->connection_timeout = 30;
    config->read_timeout = 60;
    config->max_retries = 3;
    config->retry_delay = 5;
    config->max_events_per_second = 1000;
    
    switch (platform) {
        case SIEM_PLATFORM_SPLUNK:
            snprintf(config->name, sizeof(config->name), "Test Splunk");
            snprintf(config->host, sizeof(config->host), "splunk.example.com");
            snprintf(config->username, sizeof(config->username), "admin");
            snprintf(config->password, sizeof(config->password), "changeme");
            snprintf(config->api_key, sizeof(config->api_key), "splunk-api-key");
            break;
            
        case SIEM_PLATFORM_ELASTIC:
            snprintf(config->name, sizeof(config->name), "Test Elastic");
            snprintf(config->host, sizeof(config->host), "elastic.example.com");
            snprintf(config->username, sizeof(config->username), "elastic");
            snprintf(config->password, sizeof(config->password), "changeme");
            snprintf(config->api_key, sizeof(config->api_key), "elastic-api-key");
            break;
            
        case SIEM_PLATFORM_QRADAR:
            snprintf(config->name, sizeof(config->name), "Test QRadar");
            snprintf(config->host, sizeof(config->host), "qradar.example.com");
            snprintf(config->username, sizeof(config->username), "admin");
            snprintf(config->password, sizeof(config->password), "changeme");
            snprintf(config->api_key, sizeof(config->api_key), "qradar-api-key");
            break;
            
        default:
            break;
    }
}
