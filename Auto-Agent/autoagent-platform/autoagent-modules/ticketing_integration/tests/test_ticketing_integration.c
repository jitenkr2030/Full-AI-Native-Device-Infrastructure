/**
 * @file test_ticketing_integration.c
 * @brief Ticketing Integration Module Test Suite
 * @version 1.0.0
 * @date 2025-11-29
 * @author MiniMax Agent
 * 
 * Comprehensive test suite for ticketing integration functionality.
 */

#include "ticketing_integration_module.h"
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
static void test_ticket_management(void);
static void test_sla_management(void);
static void test_workflow_automation(void);
static void test_queue_management(void);
static void test_connection_management(void);
static void test_statistics_monitoring(void);
static void test_platform_specific_functions(void);
static void test_utility_functions(void);
static void test_batch_operations(void);
static void test_notification_functions(void);
static void test_error_handling(void);

// Test helper functions
static void create_sample_ticket(Ticket* ticket);
static void create_sample_config(TicketingConfig* config, TicketingPlatformType platform);
static void create_sample_sla_config(SLAConfig* sla);

int main(void) {
    printf("=== Ticketing Integration Module Test Suite ===\n\n");
    
    // Initialize module for testing
    if (ticketing_integration_module_init() != 0) {
        printf("Failed to initialize ticketing integration module\n");
        return 1;
    }
    
    // Run all test suites
    test_module_lifecycle();
    test_configuration_management();
    test_ticket_management();
    test_sla_management();
    test_workflow_automation();
    test_queue_management();
    test_connection_management();
    test_statistics_monitoring();
    test_platform_specific_functions();
    test_utility_functions();
    test_batch_operations();
    test_notification_functions();
    test_error_handling();
    
    // Print test summary
    printf("\n=== Test Summary ===\n");
    printf("Tests passed: %d\n", g_test_results.passed);
    printf("Tests failed: %d\n", g_test_results.failed);
    printf("Total tests: %d\n", g_test_results.total);
    
    // Cleanup
    ticketing_integration_module_cleanup();
    
    return (g_test_results.failed == 0) ? 0 : 1;
}

static void test_module_lifecycle(void) {
    printf("\n=== Testing Module Lifecycle ===\n");
    
    int result;
    
    // Test module initialization (already done in main, but test again)
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module re-initialization should succeed");
    
    // Test getting module state
    TicketingModuleState state;
    result = ticketing_integration_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get module state");
    TEST_ASSERT(state == TICKETING_MODULE_STATE_STOPPED, "Initial state should be STOPPED");
    
    // Test getting module version
    const char* version = ticketing_integration_module_get_version();
    TEST_ASSERT_NOT_NULL(version, "Get module version");
    TEST_ASSERT(strlen(version) > 0, "Version string should not be empty");
    printf("Module version: %s\n", version);
    
    // Test module start
    result = ticketing_integration_module_start();
    TEST_ASSERT(result == 0, "Module start");
    
    // Check state after start
    result = ticketing_integration_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get state after start");
    TEST_ASSERT(state == TICKETING_MODULE_STATE_RUNNING, "State should be RUNNING after start");
    
    // Test module stop
    result = ticketing_integration_module_stop();
    TEST_ASSERT(result == 0, "Module stop");
    
    // Check state after stop
    result = ticketing_integration_module_get_state(&state);
    TEST_ASSERT(result == 0, "Get state after stop");
    TEST_ASSERT(state == TICKETING_MODULE_STATE_STOPPED, "State should be STOPPED after stop");
}

static void test_configuration_management(void) {
    printf("\n=== Testing Configuration Management ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for config tests");
    
    // Test getting default configuration
    TicketingModuleConfig config;
    result = ticketing_integration_module_get_config(&config);
    TEST_ASSERT(result == 0, "Get default module configuration");
    TEST_ASSERT(config.max_tickets_per_hour > 0, "Max tickets per hour should be positive");
    TEST_ASSERT(config.ticket_queue_size > 0, "Ticket queue size should be positive");
    
    // Test setting custom configuration
    TicketingModuleConfig custom_config;
    memset(&custom_config, 0, sizeof(custom_config));
    custom_config.enable_servicenow = true;
    custom_config.enable_jira = false;
    custom_config.enable_freshdesk = true;
    custom_config.max_tickets_per_hour = 500;
    custom_config.ticket_queue_size = 10000;
    custom_config.enable_sla_monitoring = true;
    custom_config.enable_workflow_automation = true;
    
    result = ticketing_integration_module_set_config(&custom_config);
    TEST_ASSERT(result == 0, "Set custom module configuration");
    
    // Verify configuration was set
    TicketingModuleConfig retrieved_config;
    result = ticketing_integration_module_get_config(&retrieved_config);
    TEST_ASSERT(result == 0, "Retrieve updated configuration");
    TEST_ASSERT(retrieved_config.enable_servicenow == true, "ServiceNow should be enabled");
    TEST_ASSERT(retrieved_config.enable_jira == false, "Jira should be disabled");
    TEST_ASSERT(retrieved_config.enable_freshdesk == true, "Freshdesk should be enabled");
    TEST_ASSERT(retrieved_config.max_tickets_per_hour == 500, "Custom max tickets per hour");
}

static void test_ticket_management(void) {
    printf("\n=== Testing Ticket Management ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for ticket tests");
    
    // Create a sample ticket
    Ticket ticket;
    create_sample_ticket(&ticket);
    
    // Test creating a ticket
    char ticket_id[128];
    result = ticketing_integration_create_ticket(&ticket, ticket_id);
    TEST_ASSERT(result == 0, "Create ticket");
    TEST_ASSERT(strlen(ticket_id) > 0, "Ticket ID should be generated");
    
    // Test getting a ticket
    Ticket retrieved_ticket;
    result = ticketing_integration_get_ticket(ticket_id, &retrieved_ticket);
    TEST_ASSERT(result == 0, "Get ticket");
    TEST_ASSERT(strlen(retrieved_ticket.ticket_id) > 0, "Retrieved ticket should have ID");
    
    // Test updating a ticket
    ticket.assigned_to = (char*)"test_assignee";
    result = ticketing_integration_update_ticket(ticket_id, &ticket);
    TEST_ASSERT(result == 0, "Update ticket");
    
    // Test assigning a ticket
    result = ticketing_integration_assign_ticket(ticket_id, "john_doe");
    TEST_ASSERT(result == 0, "Assign ticket");
    
    // Test adding a comment
    result = ticketing_integration_add_comment(ticket_id, "This is a test comment");
    TEST_ASSERT(result == 0, "Add comment to ticket");
    
    // Test closing a ticket
    result = ticketing_integration_close_ticket(ticket_id);
    TEST_ASSERT(result == 0, "Close ticket");
    
    // Test searching tickets
    Ticket search_results[10];
    int search_count = 0;
    result = ticketing_integration_search_tickets("test", search_results, &search_count, 10);
    TEST_ASSERT(result == 0, "Search tickets");
    TEST_ASSERT(search_count >= 0, "Search should return count");
}

static void test_sla_management(void) {
    printf("\n=== Testing SLA Management ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for SLA tests");
    
    // Create sample SLA configuration
    SLAConfig sla_config;
    create_sample_sla_config(&sla_config);
    
    // Test setting SLA configuration for ServiceNow
    result = ticketing_integration_set_sla_config(TICKETING_PLATFORM_SERVICENOW, &sla_config);
    TEST_ASSERT(result == 0, "Set SLA configuration");
    
    // Test getting SLA configuration
    SLAConfig retrieved_sla;
    result = ticketing_integration_get_sla_config(TICKETING_PLATFORM_SERVICENOW, &retrieved_sla);
    TEST_ASSERT(result == 0, "Get SLA configuration");
    TEST_ASSERT(retrieved_sla.critical_priority_hours > 0, "SLA hours should be set");
    
    // Test checking SLA status
    bool is_overdue = false;
    result = ticketing_integration_check_sla_status("TEST_TICKET_001", &is_overdue);
    TEST_ASSERT(result == 0, "Check SLA status");
    
    // Test getting SLA violations
    Ticket violations[10];
    int violation_count = 0;
    result = ticketing_integration_get_sla_violations(violations, &violation_count, 10);
    TEST_ASSERT(result == 0, "Get SLA violations");
    TEST_ASSERT(violation_count >= 0, "Violation count should be non-negative");
}

static void test_workflow_automation(void) {
    printf("\n=== Testing Workflow Automation ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for workflow tests");
    
    // Create sample workflow configuration
    WorkflowConfig workflow;
    memset(&workflow, 0, sizeof(workflow));
    snprintf(workflow.workflow_id, sizeof(workflow.workflow_id), "WF_TEST_001");
    snprintf(workflow.name, sizeof(workflow.name), "Test Workflow");
    snprintf(workflow.description, sizeof(workflow.description), "A test workflow for automation");
    workflow.platform = TICKETING_PLATFORM_SERVICENOW;
    workflow.status = WORKFLOW_STATUS_IDLE;
    workflow.total_steps = 5;
    workflow.steps_completed = 0;
    
    // Test creating workflow
    result = ticketing_integration_create_workflow(&workflow);
    TEST_ASSERT(result == 0, "Create workflow");
    
    // Test executing workflow
    result = ticketing_integration_execute_workflow(workflow.workflow_id);
    TEST_ASSERT(result == 0, "Execute workflow");
    
    // Test getting workflow status
    WorkflowStatus status;
    result = ticketing_integration_get_workflow_status(workflow.workflow_id, &status);
    TEST_ASSERT(result == 0, "Get workflow status");
    
    // Test pausing workflow
    result = ticketing_integration_pause_workflow(workflow.workflow_id);
    TEST_ASSERT(result == 0, "Pause workflow");
    
    // Test resuming workflow
    result = ticketing_integration_resume_workflow(workflow.workflow_id);
    TEST_ASSERT(result == 0, "Resume workflow");
    
    // Test cancelling workflow
    result = ticketing_integration_cancel_workflow(workflow.workflow_id);
    TEST_ASSERT(result == 0, "Cancel workflow");
}

static void test_queue_management(void) {
    printf("\n=== Testing Queue Management ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for queue tests");
    
    // Create sample tickets
    Ticket tickets[3];
    for (int i = 0; i < 3; i++) {
        create_sample_ticket(&tickets[i]);
        snprintf(tickets[i].title, sizeof(tickets[i].title), "Queue Test Ticket %d", i + 1);
    }
    
    // Test queueing tickets
    for (int i = 0; i < 3; i++) {
        result = ticketing_integration_queue_ticket(&tickets[i]);
        TEST_ASSERT(result == 0, "Queue ticket %d", i + 1);
    }
    
    // Test getting queue size
    int queue_size = ticketing_integration_get_queue_size();
    TEST_ASSERT(queue_size >= 0, "Get queue size");
    
    // Test processing queued tickets
    result = ticketing_integration_process_queued_tickets();
    TEST_ASSERT(result >= 0, "Process queued tickets");
    
    // Test clearing queue
    // First queue another ticket to have something to clear
    result = ticketing_integration_queue_ticket(&tickets[0]);
    TEST_ASSERT(result == 0, "Queue ticket for clear test");
    
    result = ticketing_integration_clear_queue();
    TEST_ASSERT(result == 0, "Clear queue");
    
    int new_queue_size = ticketing_integration_get_queue_size();
    TEST_ASSERT(new_queue_size == 0, "Queue should be empty after clear");
}

static void test_connection_management(void) {
    printf("\n=== Testing Connection Management ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for connection tests");
    
    // Create sample configurations
    TicketingConfig servicenow_config, jira_config, freshdesk_config;
    create_sample_config(&servicenow_config, TICKETING_PLATFORM_SERVICENOW);
    create_sample_config(&jira_config, TICKETING_PLATFORM_JIRA);
    create_sample_config(&freshdesk_config, TICKETING_PLATFORM_FRESHDESK);
    
    // Test adding platforms
    result = ticketing_integration_add_platform(&servicenow_config);
    TEST_ASSERT(result == 0, "Add ServiceNow platform");
    
    result = ticketing_integration_add_platform(&jira_config);
    TEST_ASSERT(result == 0, "Add Jira platform");
    
    result = ticketing_integration_add_platform(&freshdesk_config);
    TEST_ASSERT(result == 0, "Add Freshdesk platform");
    
    // Test retrieving configurations
    TicketingConfig configs[3];
    int config_count = 0;
    result = ticketing_integration_get_platform_configs(configs, &config_count, 3);
    TEST_ASSERT(result == 0, "Get platform configurations");
    TEST_ASSERT(config_count >= 3, "Should have at least 3 configurations");
    
    // Test connection status
    TicketingConnectionState state;
    result = ticketing_integration_get_connection_status(TICKETING_PLATFORM_SERVICENOW, &state);
    TEST_ASSERT(result == 0, "Get ServiceNow connection status");
    
    // Test connecting to platforms
    result = ticketing_integration_connect_platform(TICKETING_PLATFORM_SERVICENOW);
    TEST_ASSERT(result == 0, "Connect to ServiceNow");
    
    result = ticketing_integration_connect_platform(TICKETING_PLATFORM_JIRA);
    TEST_ASSERT(result == 0, "Connect to Jira");
    
    result = ticketing_integration_connect_platform(TICKETING_PLATFORM_FRESHDESK);
    TEST_ASSERT(result == 0, "Connect to Freshdesk");
    
    // Verify connection status
    bool connected = false;
    result = ticketing_integration_test_connection(TICKETING_PLATFORM_SERVICENOW, &connected);
    TEST_ASSERT(result == 0, "Test ServiceNow connection");
    TEST_ASSERT(connected == true, "ServiceNow should be connected");
    
    // Test disconnecting
    result = ticketing_integration_disconnect_platform(TICKETING_PLATFORM_SERVICENOW);
    TEST_ASSERT(result == 0, "Disconnect from ServiceNow");
    
    result = ticketing_integration_test_connection(TICKETING_PLATFORM_SERVICENOW, &connected);
    TEST_ASSERT(result == 0, "Test ServiceNow connection after disconnect");
    TEST_ASSERT(connected == false, "ServiceNow should be disconnected");
    
    // Test removing platform
    result = ticketing_integration_remove_platform(TICKETING_PLATFORM_SERVICENOW);
    TEST_ASSERT(result == 0, "Remove ServiceNow platform");
    
    // Test connection to non-existent platform
    result = ticketing_integration_connect_platform(TICKETING_PLATFORM_NONE);
    TEST_ASSERT(result != 0, "Connect to non-existent platform should fail");
}

static void test_statistics_monitoring(void) {
    printf("\n=== Testing Statistics and Monitoring ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for statistics tests");
    
    // Get initial statistics
    TicketStatistics stats;
    result = ticketing_integration_get_statistics(&stats);
    TEST_ASSERT(result == 0, "Get initial statistics");
    TEST_ASSERT(stats.module_start_time > 0, "Start time should be set");
    
    // Process some tickets to generate statistics
    Ticket ticket;
    create_sample_ticket(&ticket);
    
    char ticket_id[128];
    for (int i = 0; i < 5; i++) {
        snprintf(ticket.title, sizeof(ticket.title), "Statistics Test Ticket %d", i + 1);
        ticketing_integration_create_ticket(&ticket, ticket_id);
    }
    
    // Get updated statistics
    TicketStatistics updated_stats;
    result = ticketing_integration_get_statistics(&updated_stats);
    TEST_ASSERT(result == 0, "Get updated statistics");
    TEST_ASSERT(updated_stats.tickets_received >= 5, "Should have received tickets");
    
    // Test statistics reset
    result = ticketing_integration_reset_statistics();
    TEST_ASSERT(result == 0, "Reset statistics");
    
    TicketStatistics reset_stats;
    result = ticketing_integration_get_statistics(&reset_stats);
    TEST_ASSERT(result == 0, "Get statistics after reset");
    TEST_ASSERT(reset_stats.tickets_received == 0, "Tickets received should be zero after reset");
    TEST_ASSERT(reset_stats.module_start_time > 0, "Start time should remain after reset");
    
    // Test setting log level
    result = ticketing_integration_set_log_level(2);
    TEST_ASSERT(result == 0, "Set log level");
}

static void test_platform_specific_functions(void) {
    printf("\n=== Testing Platform-Specific Functions ===\n");
    
    int result;
    
    // Test ServiceNow functions
    TicketingConfig config;
    create_sample_config(&config, TICKETING_PLATFORM_SERVICENOW);
    
    void* servicenow_handle = NULL;
    result = servicenow_connect(&config, &servicenow_handle);
    TEST_ASSERT(result == 0, "ServiceNow connect");
    TEST_ASSERT_NOT_NULL(servicenow_handle, "ServiceNow handle should be created");
    
    Ticket ticket;
    create_sample_ticket(&ticket);
    
    char ticket_id[128];
    result = servicenow_create_ticket(servicenow_handle, &ticket, ticket_id);
    TEST_ASSERT(result == 0, "ServiceNow create ticket");
    
    result = servicenow_update_ticket(servicenow_handle, ticket_id, &ticket);
    TEST_ASSERT(result == 0, "ServiceNow update ticket");
    
    Ticket retrieved_ticket;
    result = servicenow_get_ticket(servicenow_handle, ticket_id, &retrieved_ticket);
    TEST_ASSERT(result == 0, "ServiceNow get ticket");
    
    result = servicenow_authenticate(servicenow_handle);
    TEST_ASSERT(result == 0, "ServiceNow authenticate");
    
    result = servicenow_disconnect(servicenow_handle);
    TEST_ASSERT(result == 0, "ServiceNow disconnect");
    
    // Test Jira functions
    create_sample_config(&config, TICKETING_PLATFORM_JIRA);
    
    void* jira_handle = NULL;
    result = jira_connect(&config, &jira_handle);
    TEST_ASSERT(result == 0, "Jira connect");
    TEST_ASSERT_NOT_NULL(jira_handle, "Jira handle should be created");
    
    result = jira_create_ticket(jira_handle, &ticket, ticket_id);
    TEST_ASSERT(result == 0, "Jira create ticket");
    
    result = jira_update_ticket(jira_handle, ticket_id, &ticket);
    TEST_ASSERT(result == 0, "Jira update ticket");
    
    result = jira_get_ticket(jira_handle, ticket_id, &retrieved_ticket);
    TEST_ASSERT(result == 0, "Jira get ticket");
    
    result = jira_authenticate(jira_handle);
    TEST_ASSERT(result == 0, "Jira authenticate");
    
    result = jira_disconnect(jira_handle);
    TEST_ASSERT(result == 0, "Jira disconnect");
    
    // Test Freshdesk functions
    create_sample_config(&config, TICKETING_PLATFORM_FRESHDESK);
    
    void* freshdesk_handle = NULL;
    result = freshdesk_connect(&config, &freshdesk_handle);
    TEST_ASSERT(result == 0, "Freshdesk connect");
    TEST_ASSERT_NOT_NULL(freshdesk_handle, "Freshdesk handle should be created");
    
    result = freshdesk_create_ticket(freshdesk_handle, &ticket, ticket_id);
    TEST_ASSERT(result == 0, "Freshdesk create ticket");
    
    result = freshdesk_update_ticket(freshdesk_handle, ticket_id, &ticket);
    TEST_ASSERT(result == 0, "Freshdesk update ticket");
    
    result = freshdesk_get_ticket(freshdesk_handle, ticket_id, &retrieved_ticket);
    TEST_ASSERT(result == 0, "Freshdesk get ticket");
    
    result = freshdesk_authenticate(freshdesk_handle);
    TEST_ASSERT(result == 0, "Freshdesk authenticate");
    
    result = freshdesk_disconnect(freshdesk_handle);
    TEST_ASSERT(result == 0, "Freshdesk disconnect");
}

static void test_utility_functions(void) {
    printf("\n=== Testing Utility Functions ===\n");
    
    // Test platform type conversions
    const char* servicenow_str = ticketing_platform_type_to_string(TICKETING_PLATFORM_SERVICENOW);
    TEST_ASSERT_NOT_NULL(servicenow_str, "Platform type to string");
    TEST_ASSERT(strcmp(servicenow_str, "ServiceNow") == 0, "ServiceNow string should match");
    
    const char* jira_str = ticketing_platform_type_to_string(TICKETING_PLATFORM_JIRA);
    TEST_ASSERT_NOT_NULL(jira_str, "Jira platform type to string");
    TEST_ASSERT(strcmp(jira_str, "Jira Service Management") == 0, "Jira string should match");
    
    const char* freshdesk_str = ticketing_platform_type_to_string(TICKETING_PLATFORM_FRESHDESK);
    TEST_ASSERT_NOT_NULL(freshdesk_str, "Freshdesk platform type to string");
    TEST_ASSERT(strcmp(freshdesk_str, "Freshdesk") == 0, "Freshdesk string should match");
    
    // Test string to platform type conversion
    TicketingPlatformType servicenow_type = ticketing_string_to_platform_type("servicenow");
    TEST_ASSERT(servicenow_type == TICKETING_PLATFORM_SERVICENOW, "String to ServiceNow type");
    
    TicketingPlatformType jira_type = ticketing_string_to_platform_type("jira");
    TEST_ASSERT(jira_type == TICKETING_PLATFORM_JIRA, "String to Jira type");
    
    TicketingPlatformType freshdesk_type = ticketing_string_to_platform_type("freshdesk");
    TEST_ASSERT(freshdesk_type == TICKETING_PLATFORM_FRESHDESK, "String to Freshdesk type");
    
    TicketingPlatformType none_type = ticketing_string_to_platform_type("unknown");
    TEST_ASSERT(none_type == TICKETING_PLATFORM_NONE, "Unknown string to NONE type");
    
    // Test connection state conversions
    const char* connected_str = ticketing_connection_state_to_string(TICKETING_STATE_CONNECTED);
    TEST_ASSERT_NOT_NULL(connected_str, "Connection state to string");
    TEST_ASSERT(strcmp(connected_str, "Connected") == 0, "Connected string should match");
    
    const char* error_str = ticketing_connection_state_to_string(TICKETING_STATE_ERROR);
    TEST_ASSERT_NOT_NULL(error_str, "Error state to string");
    TEST_ASSERT(strcmp(error_str, "Error") == 0, "Error string should match");
    
    // Test priority conversions
    const char* high_priority_str = ticket_priority_to_string(TICKET_PRIORITY_HIGH);
    TEST_ASSERT_NOT_NULL(high_priority_str, "Priority to string");
    TEST_ASSERT(strcmp(high_priority_str, "High") == 0, "High priority string should match");
    
    TicketPriority medium_priority = ticket_string_to_priority("medium");
    TEST_ASSERT(medium_priority == TICKET_PRIORITY_MEDIUM, "String to medium priority");
    
    // Test status conversions
    const char* open_status_str = ticket_status_to_string(TICKET_STATUS_OPEN);
    TEST_ASSERT_NOT_NULL(open_status_str, "Status to string");
    TEST_ASSERT(strcmp(open_status_str, "Open") == 0, "Open status string should match");
    
    TicketStatus new_status = ticket_string_to_status("new");
    TEST_ASSERT(new_status == TICKET_STATUS_NEW, "String to new status");
    
    // Test workflow status conversions
    const char* running_workflow_str = workflow_status_to_string(WORKFLOW_STATUS_RUNNING);
    TEST_ASSERT_NOT_NULL(running_workflow_str, "Workflow status to string");
    TEST_ASSERT(strcmp(running_workflow_str, "Running") == 0, "Running workflow string should match");
    
    // Test error message function
    const char* error_msg = ticketing_get_error_message(456);
    TEST_ASSERT_NOT_NULL(error_msg, "Error message function");
    TEST_ASSERT(strlen(error_msg) > 0, "Error message should not be empty");
}

static void test_batch_operations(void) {
    printf("\n=== Testing Batch Operations ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for batch tests");
    
    // Create sample tickets
    Ticket tickets[3];
    for (int i = 0; i < 3; i++) {
        create_sample_ticket(&tickets[i]);
        snprintf(tickets[i].title, sizeof(tickets[i].title), "Batch Test Ticket %d", i + 1);
    }
    
    // Test batch create tickets
    char ticket_ids[3][128];
    result = ticketing_integration_batch_create_tickets(tickets, 3, &ticket_ids[0][0]);
    TEST_ASSERT(result >= 0, "Batch create tickets");
    
    // Test batch update tickets
    for (int i = 0; i < 3; i++) {
        snprintf(tickets[i].assigned_to, sizeof(tickets[i].assigned_to), "batch_assignee_%d", i + 1);
    }
    result = ticketing_integration_batch_update_tickets(tickets, 3);
    TEST_ASSERT(result >= 0, "Batch update tickets");
    
    // Test batch close tickets
    result = ticketing_integration_batch_close_tickets(&ticket_ids[0][0], 3);
    TEST_ASSERT(result >= 0, "Batch close tickets");
}

static void test_notification_functions(void) {
    printf("\n=== Testing Notification Functions ===\n");
    
    int result;
    
    // Initialize module
    result = ticketing_integration_module_init();
    TEST_ASSERT(result == 0, "Module initialization for notification tests");
    
    // Test sending notification
    result = ticketing_integration_send_notification("TEST_TICKET_001", "Test notification message", 1);
    TEST_ASSERT(result == 0, "Send notification");
    
    // Test setting notification rules
    result = ticketing_integration_set_notification_rules("priority:high -> email:admin@company.com");
    TEST_ASSERT(result == 0, "Set notification rules");
    
    // Test getting notification history
    char history[512];
    result = ticketing_integration_get_notification_history("TEST_TICKET_001", history, sizeof(history));
    TEST_ASSERT(result == 0, "Get notification history");
    TEST_ASSERT(strlen(history) > 0, "Notification history should not be empty");
}

static void test_error_handling(void) {
    printf("\n=== Testing Error Handling ===\n");
    
    int result;
    
    // Test with uninitialized module
    ticketing_integration_module_cleanup();  // Clean up first
    result = ticketing_integration_module_get_state(NULL);
    TEST_ASSERT(result != 0, "Get state with NULL pointer should fail");
    
    // Reinitialize for other tests
    ticketing_integration_module_init();
    
    // Test with NULL ticket
    char ticket_id[128];
    result = ticketing_integration_create_ticket(NULL, ticket_id);
    TEST_ASSERT(result != 0, "Create NULL ticket should fail");
    
    // Test with NULL ticket ID buffer
    Ticket ticket;
    create_sample_ticket(&ticket);
    result = ticketing_integration_create_ticket(&ticket, NULL);
    TEST_ASSERT(result != 0, "Create ticket with NULL ID buffer should fail");
    
    // Test connection with NULL config
    result = ticketing_integration_connect_platform(TICKETING_PLATFORM_SERVICENOW);
    TEST_ASSERT(result != 0, "Connect with unconfigured platform should fail");
    
    // Test platform operations with NULL handles
    result = servicenow_send_notification(NULL, "test", 1);
    TEST_ASSERT(result != 0, "ServiceNow send notification with NULL handle should fail");
    
    result = servicenow_disconnect(NULL);
    TEST_ASSERT(result == 0, "ServiceNow disconnect with NULL handle should succeed");
}

/**
 * Test Helper Functions
 */
static void create_sample_ticket(Ticket* ticket) {
    if (!ticket) return;
    
    memset(ticket, 0, sizeof(Ticket));
    
    // Generate ticket ID
    snprintf(ticket->ticket_id, sizeof(ticket->ticket_id), "TEST_TICKET_%llu", (unsigned long long)time(NULL));
    
    // Set basic fields
    snprintf(ticket->title, sizeof(ticket->title), "Sample Test Ticket");
    snprintf(ticket->description, sizeof(ticket->description), "This is a sample ticket for testing purposes");
    snprintf(ticket->requester, sizeof(ticket->requester), "testuser");
    snprintf(ticket->assigned_to, sizeof(ticket->assigned_to), "support_agent");
    snprintf(ticket->platform, sizeof(ticket->platform), "test_platform");
    ticket->priority = TICKET_PRIORITY_MEDIUM;
    ticket->status = TICKET_STATUS_NEW;
    snprintf(ticket->category, sizeof(ticket->category), "test_category");
    snprintf(ticket->tags, sizeof(ticket->tags), "test,automation");
    ticket->created_time = time(NULL);
    ticket->updated_time = time(NULL);
    ticket->due_time = time(NULL) + (24 * 3600);  // 24 hours from now
    ticket->sla_hours = 24;
    ticket->is_overdue = false;
    ticket->custom_field_count = 0;
    snprintf(ticket->workflow_id, sizeof(ticket->workflow_id), "WF_TEST");
    snprintf(ticket->parent_ticket, sizeof(ticket->parent_ticket), "");
    ticket->comments_count = 0;
}

static void create_sample_config(TicketingConfig* config, TicketingPlatformType platform) {
    if (!config) return;
    
    memset(config, 0, sizeof(TicketingConfig));
    
    config->platform = platform;
    config->enabled = true;
    config->port = 443;
    config->use_ssl = true;
    config->verify_cert = true;
    config->connection_timeout = 30;
    config->read_timeout = 60;
    config->max_retries = 3;
    config->retry_delay = 5;
    config->max_tickets_per_hour = 1000;
    
    switch (platform) {
        case TICKETING_PLATFORM_SERVICENOW:
            snprintf(config->name, sizeof(config->name), "Test ServiceNow");
            snprintf(config->api_url, sizeof(config->api_url), "https://servicenow.example.com/api/now");
            snprintf(config->username, sizeof(config->username), "admin");
            snprintf(config->password, sizeof(config->password), "changeme");
            snprintf(config->api_key, sizeof(config->api_key), "servicenow-api-key");
            snprintf(config->default_category, sizeof(config->default_category), "incident");
            snprintf(config->default_group, sizeof(config->default_group), "IT Support");
            break;
            
        case TICKETING_PLATFORM_JIRA:
            snprintf(config->name, sizeof(config->name), "Test Jira");
            snprintf(config->api_url, sizeof(config->api_url), "https://jira.example.com/rest/api/3");
            snprintf(config->username, sizeof(config->username), "admin");
            snprintf(config->password, sizeof(config->password), "changeme");
            snprintf(config->api_key, sizeof(config->api_key), "jira-api-key");
            snprintf(config->default_category, sizeof(config->default_category), "Bug");
            snprintf(config->default_group, sizeof(config->default_group), "Development");
            break;
            
        case TICKETING_PLATFORM_FRESHDESK:
            snprintf(config->name, sizeof(config->name), "Test Freshdesk");
            snprintf(config->api_url, sizeof(config->api_url), "https://freshdesk.example.com/api/v2");
            snprintf(config->username, sizeof(config->username), "admin@company.com");
            snprintf(config->password, sizeof(config->password), "changeme");
            snprintf(config->api_key, sizeof(config->api_key), "freshdesk-api-key");
            snprintf(config->default_category, sizeof(config->default_category), "General");
            snprintf(config->default_group, sizeof(config->default_group), "Support");
            break;
            
        default:
            break;
    }
}

static void create_sample_sla_config(SLAConfig* sla) {
    if (!sla) return;
    
    memset(sla, 0, sizeof(SLAConfig));
    
    sla->critical_priority_hours = 1;
    sla->high_priority_hours = 4;
    sla->medium_priority_hours = 8;
    sla->low_priority_hours = 24;
    sla->enable_sla_monitoring = true;
    sla->auto_escalation = true;
    sla->escalation_threshold_hours = 2;
    sla->enable_sla_notification = true;
}
