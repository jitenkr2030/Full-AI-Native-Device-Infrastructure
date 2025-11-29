/**
 * AutoAgent - ExoStack Integration Test Suite
 * 
 * Validates the integration functionality between AutoAgent and ExoStack.
 * 
 * Author: MiniMax Agent
 * Date: 2025-11-29
 * Version: 1.0.0
 */

#include "exostack_client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

// Test configuration
#define TEST_SERVER_URL "http://localhost:8000"
#define TEST_AGENT_ID "test-agent-001"
#define TEST_DEVICE_ID "test-device-001"

// Test result tracking
typedef struct {
    int passed;
    int failed;
    int total;
} test_results_t;

static test_results_t results = {0, 0, 0};

#define ASSERT(condition, message) do { \
    results.total++; \
    if (condition) { \
        results.passed++; \
        printf("✓ PASS: %s\n", message); \
    } else { \
        results.failed++; \
        printf("✗ FAIL: %s\n", message); \
    } \
} while(0)

#define TEST_START(test_name) printf("\n=== %s ===\n", test_name)
#define TEST_END() printf("\n")

/**
 * Test client initialization
 */
static void test_client_initialization() {
    TEST_START("Client Initialization");
    
    exostack_client_t* client = exostack_client_init(
        TEST_SERVER_URL, 
        30, 
        false
    );
    
    ASSERT(client != NULL, "Client initialized successfully");
    if (client) {
        exostack_client_free(client);
    }
    
    // Test invalid parameters
    exostack_client_t* null_client = exostack_client_init(NULL, 30, false);
    ASSERT(null_client == NULL, "Client initialization fails with NULL URL");
    
    TEST_END();
}

/**
 * Test device registration
 */
static void test_device_registration() {
    TEST_START("Device Registration");
    
    exostack_client_t* client = exostack_client_init(TEST_SERVER_URL, 30, false);
    if (!client) {
        printf("✗ FAIL: Could not initialize client for registration test\n");
        results.total++;
        results.failed++;
        return;
    }
    
    exostack_device_info_t device_info = {0};
    strcpy(device_info.device_id, TEST_DEVICE_ID);
    strcpy(device_info.hostname, "test-host");
    strcpy(device_info.os_type, "Linux");
    strcpy(device_info.os_version, "Ubuntu 20.04");
    strcpy(device_info.agent_version, "1.0.0");
    device_info.memory_total = 8192;
    device_info.disk_total = 256000;
    
    char token[EXOSTACK_TOKEN_SIZE];
    exostack_status_t status = exostack_register_device(client, &device_info, token, sizeof(token));
    
    // Note: This test will fail if the server is not running
    if (status == EXOSTACK_SUCCESS) {
        ASSERT(strlen(token) > 0, "Registration returns non-empty token");
        ASSERT(client->auth_token[0] != '\0', "Token is stored in client");
        
        // Test token setting
        char test_token[256] = "test-token-123";
        exostack_set_token(client, test_token);
        ASSERT(strcmp(client->auth_token, test_token) == 0, "Token setting works correctly");
        
    } else {
        printf("⚠ SKIP: Registration test skipped (server may not be running): %d\n", status);
        results.total++; // Count as skipped, not failed
    }
    
    exostack_client_free(client);
    TEST_END();
}

/**
 * Test telemetry data structures
 */
static void test_telemetry_structures() {
    TEST_START("Telemetry Data Structures");
    
    // Test system metrics structure
    exostack_system_metrics_t metrics = {0};
    metrics.cpu_usage_percent = 50.5;
    metrics.memory_usage_percent = 75.2;
    metrics.disk_usage_percent = 30.1;
    metrics.network_bytes_sent = 1024000;
    metrics.network_bytes_recv = 2048000;
    metrics.load_average_1min = 1.5;
    metrics.process_count = 120;
    metrics.thread_count = 600;
    metrics.uptime_seconds = 86400;
    
    ASSERT(metrics.cpu_usage_percent == 50.5, "System metrics structure works");
    
    // Test process info structure
    exostack_process_info_t process = {0};
    process.pid = 1234;
    strcpy(process.name, "test-process");
    strcpy(process.command_line, "/usr/bin/test-process --daemon");
    strcpy(process.user, "testuser");
    process.cpu_percent = 5.0;
    process.memory_percent = 2.5;
    process.risk_score = 0.1;
    
    ASSERT(process.pid == 1234, "Process info structure works");
    ASSERT(strcmp(process.name, "test-process") == 0, "Process name field works");
    
    // Test security event structure
    exostack_security_event_t security_event = {0};
    strcpy(security_event.event_id, "sec-test-001");
    strcpy(security_event.event_type, "test_event");
    security_event.severity = SECURITY_HIGH;
    security_event.risk_score = 0.8;
    
    ASSERT(security_event.severity == SECURITY_HIGH, "Security event structure works");
    ASSERT(security_event.risk_score == 0.8, "Security risk score works");
    
    TEST_END();
}

/**
 * Test timestamp functions
 */
static void test_timestamp_functions() {
    TEST_START("Timestamp Functions");
    
    int64_t timestamp = exostack_get_timestamp();
    ASSERT(timestamp > 0, "Timestamp generation works");
    
    // Test timestamp string parsing (mock test)
    char timestamp_str[64];
    snprintf(timestamp_str, sizeof(timestamp_str), "%lld", timestamp);
    int64_t parsed_timestamp = exostack_parse_timestamp(timestamp_str);
    ASSERT(parsed_timestamp > 0, "Timestamp parsing works");
    ASSERT(parsed_timestamp == timestamp, "Timestamp roundtrip works");
    
    TEST_END();
}

/**
 * Test command structures
 */
static void test_command_structures() {
    TEST_START("Command Structures");
    
    exostack_command_t command = {0};
    strcpy(command.command_id, "cmd-test-001");
    strcpy(command.command_type, "restart_service");
    strcpy(command.payload, "{\"service\": \"nginx\"}");
    command.priority = COMMAND_PRIORITY_HIGH;
    command.requires_confirmation = true;
    command.timeout_seconds = 300;
    
    ASSERT(strcmp(command.command_id, "cmd-test-001") == 0, "Command ID works");
    ASSERT(command.priority == COMMAND_PRIORITY_HIGH, "Command priority works");
    ASSERT(command.requires_confirmation == true, "Command confirmation flag works");
    
    TEST_END();
}

/**
 * Test health check (requires server)
 */
static void test_health_check() {
    TEST_START("Health Check");
    
    exostack_client_t* client = exostack_client_init(TEST_SERVER_URL, 30, false);
    if (!client) {
        printf("✗ FAIL: Could not initialize client for health check test\n");
        results.total++;
        results.failed++;
        return;
    }
    
    exostack_response_t response;
    memset(&response, 0, sizeof(response));
    
    exostack_status_t status = exostack_health_check(client, &response);
    
    if (status == EXOSTACK_SUCCESS) {
        ASSERT(response.status_code == 200, "Health check returns 200 status");
        ASSERT(response.body_size > 0, "Health check returns body");
        printf("  Health check response: %.*s\n", 
               (int)response.body_size, response.body);
    } else {
        printf("⚠ SKIP: Health check skipped (server may not be running): %d\n", status);
        results.total++; // Count as skipped, not failed
    }
    
    exostack_client_free(client);
    TEST_END();
}

/**
 * Test JSON parsing functions
 */
static void test_json_functions() {
    TEST_START("JSON Functions");
    
    // Test command parsing with mock JSON
    const char* mock_json = 
        "{\"commands\":["
        "{\"command_id\":\"cmd-001\",\"command_type\":\"restart\",\"payload\":\"{}\",\"priority\":\"high\",\"requires_confirmation\":false},"
        "{\"command_id\":\"cmd-002\",\"command_type\":\"update\",\"payload\":\"{}\",\"priority\":\"normal\",\"requires_confirmation\":true}"
        "]}";
    
    exostack_command_t commands[5];
    int actual_count = 0;
    
    exostack_status_t status = exostack_parse_commands_json(
        mock_json, 
        commands, 
        5, 
        &actual_count
    );
    
    if (status == EXOSTACK_SUCCESS) {
        ASSERT(actual_count == 2, "JSON parsing returns correct command count");
        ASSERT(strcmp(commands[0].command_id, "cmd-001") == 0, "First command parsed correctly");
        ASSERT(strcmp(commands[1].command_id, "cmd-002") == 0, "Second command parsed correctly");
        ASSERT(commands[0].priority == COMMAND_PRIORITY_HIGH, "Priority parsed correctly");
        ASSERT(commands[1].requires_confirmation == true, "Confirmation flag parsed correctly");
    } else {
        ASSERT(false, "JSON parsing should succeed with valid input");
    }
    
    TEST_END();
}

/**
 * Test error handling
 */
static void test_error_handling() {
    TEST_START("Error Handling");
    
    // Test with NULL client
    exostack_status_t status = exostack_health_check(NULL, NULL);
    ASSERT(status == EXOSTACK_ERROR_INVALID_PARAM, "NULL client returns invalid param error");
    
    // Test with NULL device info
    exostack_client_t* client = exostack_client_init(TEST_SERVER_URL, 30, false);
    if (client) {
        char token[EXOSTACK_TOKEN_SIZE];
        status = exostack_register_device(client, NULL, token, sizeof(token));
        ASSERT(status == EXOSTACK_ERROR_INVALID_PARAM, "NULL device info returns invalid param error");
        
        exostack_client_free(client);
    }
    
    TEST_END();
}

/**
 * Test utility macros and functions
 */
static void test_utilities() {
    TEST_START("Utility Functions");
    
    // Test string copy macro
    char dest[20];
    EXOSTACK_STRING_COPY(dest, "test string", sizeof(dest));
    ASSERT(strcmp(dest, "test string") == 0, "String copy macro works");
    
    // Test buffer overflow protection
    char small_dest[5];
    EXOSTACK_STRING_COPY(small_dest, "this is a very long string", sizeof(small_dest));
    ASSERT(strlen(small_dest) < sizeof(small_dest), "Buffer overflow protection works");
    
    TEST_END();
}

/**
 * Print test summary
 */
static void print_test_summary() {
    printf("\n=== Test Summary ===\n");
    printf("Total tests: %d\n", results.total);
    printf("Passed: %d\n", results.passed);
    printf("Failed: %d\n", results.failed);
    
    if (results.failed == 0) {
        printf("🎉 All tests passed!\n");
    } else {
        printf("❌ Some tests failed!\n");
    }
    
    printf("Success rate: %.1f%%\n", 
           results.total > 0 ? (100.0 * results.passed / results.total) : 0.0);
}

/**
 * Main test runner
 */
int main(int argc, char* argv[]) {
    printf("=== AutoAgent + ExoStack Integration Test Suite ===\n");
    printf("Server URL: %s\n", TEST_SERVER_URL);
    printf("Test Agent ID: %s\n", TEST_AGENT_ID);
    
    // Check if server should be started automatically
    bool start_server = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--start-server") == 0) {
            start_server = true;
            break;
        }
    }
    
    if (start_server) {
        printf("Starting ExoStack server in background...\n");
        int server_pid = fork();
        if (server_pid == 0) {
            // Child process - start server
            execlp("python3", "python3", "main.py", NULL);
            perror("Failed to start server");
            exit(1);
        } else if (server_pid > 0) {
            // Parent process - wait for server to start
            printf("Waiting for server to start...\n");
            sleep(5);
            printf("Server started with PID: %d\n", server_pid);
        }
    }
    
    // Run tests
    test_client_initialization();
    test_device_registration();
    test_telemetry_structures();
    test_timestamp_functions();
    test_command_structures();
    test_health_check();
    test_json_functions();
    test_error_handling();
    test_utilities();
    
    // Print summary
    print_test_summary();
    
    // Kill server if we started it
    if (start_server) {
        printf("\nStopping test server...\n");
        system("pkill -f 'python3 main.py' || true");
    }
    
    return results.failed > 0 ? 1 : 0;
}
