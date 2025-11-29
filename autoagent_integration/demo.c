/**
 * AutoAgent - ExoStack Integration Demo
 * 
 * Demonstrates how to use the ExoStack C client library to integrate
 * AutoAgent with the ExoStack platform for telemetry collection and command execution.
 * 
 * Author: MiniMax Agent
 * Date: 2025-11-29
 * Version: 1.0.0
 */

#include "exostack_client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/sysinfo.h>

// Demo configuration
#define DEMO_SERVER_URL "http://localhost:8000"
#define DEMO_AGENT_ID "demo-agent-001"
#define DEMO_DEVICE_ID "demo-device-001"
#define DEMO_HOSTNAME "demo-host"

// Function prototypes
static void get_system_info(exostack_system_metrics_t* metrics);
static void get_process_info(exostack_process_info_t* processes, int* process_count, int max_processes);
static void demo_telemetry_collection(exostack_client_t* client);
static void demo_command_execution(exostack_client_t* client);
static void demo_health_check(exostack_client_t* client);
static void demo_security_events(exostack_client_t* client);

/**
 * Get system information (mock implementation)
 * In a real implementation, this would gather actual system metrics
 */
static void get_system_info(exostack_system_metrics_t* metrics) {
    if (!metrics) return;

    // Mock system metrics - in real implementation, use system APIs
    metrics->cpu_usage_percent = 45.7;  // Mock CPU usage
    metrics->memory_usage_percent = 67.3;  // Mock memory usage
    metrics->disk_usage_percent = 34.2;  // Mock disk usage
    metrics->network_bytes_sent = 1024000;  // Mock network
    metrics->network_bytes_recv = 2048000;
    metrics->load_average_1min = 1.2;  // Mock load average
    metrics->load_average_5min = 1.1;
    metrics->load_average_15min = 0.9;
    metrics->process_count = 143;  // Mock process count
    metrics->thread_count = 892;  // Mock thread count
    metrics->uptime_seconds = 123456;  // Mock uptime
    
    exostack_log_info("Collected system metrics");
}

/**
 * Get process information (mock implementation)
 */
static void get_process_info(exostack_process_info_t* processes, int* process_count, int max_processes) {
    if (!processes || !process_count || max_processes <= 0) return;

    // Mock process information
    *process_count = 3;  // Mock number of processes
    
    if (*process_count > max_processes) {
        *process_count = max_processes;
    }

    // Process 1: Chrome browser
    processes[0].pid = 1234;
    strcpy(processes[0].name, "chrome");
    strcpy(processes[0].command_line, "/usr/bin/chrome --disable-web-security");
    strcpy(processes[0].user, "demo-user");
    processes[0].cpu_percent = 15.3;
    processes[0].memory_percent = 8.7;
    processes[0].memory_rss = 128000000;  // 128 MB
    processes[0].memory_vms = 256000000;  // 256 MB
    strcpy(processes[0].status, "running");
    strcpy(processes[0].start_time, "2025-11-29T10:30:00Z");
    processes[0].parent_pid = 1;
    processes[0].risk_score = 0.1;

    // Process 2: Database server
    processes[1].pid = 5678;
    strcpy(processes[1].name, "postgres");
    strcpy(processes[1].command_line, "/usr/bin/postgres -D /var/lib/postgresql/data");
    strcpy(processes[1].user, "postgres");
    processes[1].cpu_percent = 5.2;
    processes[1].memory_percent = 12.4;
    processes[1].memory_rss = 89000000;  // 89 MB
    processes[1].memory_vms = 124000000;  // 124 MB
    strcpy(processes[1].status, "running");
    strcpy(processes[1].start_time, "2025-11-29T08:15:00Z");
    processes[1].parent_pid = 1;
    processes[1].risk_score = 0.05;

    // Process 3: Web server
    processes[2].pid = 9012;
    strcpy(processes[2].name, "nginx");
    strcpy(processes[2].command_line, "/usr/sbin/nginx -g 'daemon off;'");
    strcpy(processes[2].user, "www-data");
    processes[2].cpu_percent = 2.1;
    processes[2].memory_percent = 4.8;
    processes[2].memory_rss = 34000000;  // 34 MB
    processes[2].memory_vms = 56000000;  // 56 MB
    strcpy(processes[2].status, "running");
    strcpy(processes[2].start_time, "2025-11-29T08:20:00Z");
    processes[2].parent_pid = 1;
    processes[2].risk_score = 0.03;

    exostack_log_info("Collected %d process information entries", *process_count);
}

/**
 * Demo telemetry collection functionality
 */
static void demo_telemetry_collection(exostack_client_t* client) {
    exostack_log_info("Starting telemetry collection demo...");

    // Prepare telemetry data
    exostack_system_metrics_t system_metrics;
    exostack_process_info_t processes[10];
    int process_count = 0;

    // Collect system information
    get_system_info(&system_metrics);

    // Collect process information
    get_process_info(processes, &process_count, 10);

    // Get current timestamp
    int64_t timestamp = exostack_get_timestamp();

    // Send telemetry data
    exostack_status_t status = exostack_send_system_telemetry(
        client,
        DEMO_AGENT_ID,
        timestamp,
        &system_metrics,
        processes,
        process_count
    );

    if (status == EXOSTACK_SUCCESS) {
        exostack_log_info("Telemetry sent successfully!");
    } else {
        exostack_log_error("Failed to send telemetry: status %d", status);
    }
}

/**
 * Demo command execution functionality
 */
static void demo_command_execution(exostack_client_t* client) {
    exostack_log_info("Starting command execution demo...");

    // Get pending commands
    exostack_command_t commands[5];
    int actual_count = 0;

    exostack_status_t status = exostack_get_commands(
        client,
        DEMO_AGENT_ID,
        commands,
        5,
        &actual_count
    );

    if (status == EXOSTACK_SUCCESS) {
        exostack_log_info("Retrieved %d pending commands", actual_count);
        
        for (int i = 0; i < actual_count; i++) {
            exostack_log_info("Command %d: %s (%s)", 
                             i + 1, 
                             commands[i].command_id, 
                             commands[i].command_type);
            
            // Simulate command execution
            // In real implementation, execute the command here
            char result[1024];
            snprintf(result, sizeof(result), 
                    "Command %s executed successfully by AutoAgent demo",
                    commands[i].command_type);

            // Acknowledge command completion
            int64_t ack_timestamp = exostack_get_timestamp();
            exostack_status_t ack_status = exostack_acknowledge_command(
                client,
                commands[i].command_id,
                "success",
                result,
                NULL,  // No error
                ack_timestamp
            );

            if (ack_status == EXOSTACK_SUCCESS) {
                exostack_log_info("Command %s acknowledged successfully", commands[i].command_id);
            } else {
                exostack_log_error("Failed to acknowledge command %s", commands[i].command_id);
            }
        }
    } else {
        exostack_log_error("Failed to get commands: status %d", status);
    }
}

/**
 * Demo health check functionality
 */
static void demo_health_check(exostack_client_t* client) {
    exostack_log_info("Performing health check...");

    exostack_response_t response;
    memset(&response, 0, sizeof(response));

    exostack_status_t status = exostack_health_check(client, &response);
    
    if (status == EXOSTACK_SUCCESS) {
        exostack_log_info("Health check successful!");
        exostack_log_info("Response: %s", response.body);
    } else {
        exostack_log_error("Health check failed: status %d, error: %s", 
                          status, response.error_message);
    }
}

/**
 * Demo security events functionality
 */
static void demo_security_events(exostack_client_t* client) {
    exostack_log_info("Sending security events demo...");

    exostack_security_event_t events[2];
    
    // Security event 1: Suspicious login attempt
    strcpy(events[0].event_id, "sec-001");
    strcpy(events[0].event_type, "suspicious_login");
    events[0].severity = SECURITY_HIGH;
    strcpy(events[0].description, "Multiple failed login attempts detected from IP 192.168.1.100");
    strcpy(events[0].source_ip, "192.168.1.100");
    strcpy(events[0].target_process, "sshd");
    strcpy(events[0].user, "root");
    events[0].risk_score = 0.85;
    events[0].false_positive_probability = 0.05;

    // Security event 2: File modification
    strcpy(events[1].event_id, "sec-002");
    strcpy(events[1].event_type, "file_modified");
    events[1].severity = SECURITY_MEDIUM;
    strcpy(events[1].description, "Critical system file /etc/passwd was modified");
    strcpy(events[1].target_process, "vim");
    strcpy(events[1].file_path, "/etc/passwd");
    strcpy(events[1].user, "admin");
    events[1].risk_score = 0.65;
    events[1].false_positive_probability = 0.15;

    int64_t timestamp = exostack_get_timestamp();

    exostack_status_t status = exostack_send_security_events(
        client,
        DEMO_AGENT_ID,
        timestamp,
        events,
        2
    );

    if (status == EXOSTACK_SUCCESS) {
        exostack_log_info("Security events sent successfully!");
    } else {
        exostack_log_error("Failed to send security events: status %d", status);
    }
}

/**
 * Register device with ExoStack
 */
static exostack_device_info_t create_device_info() {
    exostack_device_info_t device_info;
    
    strcpy(device_info.device_id, DEMO_DEVICE_ID);
    strcpy(device_info.hostname, DEMO_HOSTNAME);
    strcpy(device_info.os_type, "Linux");
    strcpy(device_info.os_version, "Ubuntu 20.04.3 LTS");
    strcpy(device_info.cpu_model, "Intel Core i7-9700K CPU @ 3.60GHz");
    device_info.memory_total = 16384;  // 16 GB
    device_info.disk_total = 512000;  // 512 GB
    strcpy(device_info.agent_version, "1.0.0");
    strcpy(device_info.security_level, "standard");
    strcpy(device_info.business_criticality, "medium");
    
    return device_info;
}

/**
 * Main demo program
 */
int main(int argc, char* argv[]) {
    exostack_log_info("=== AutoAgent + ExoStack Integration Demo ===");

    // Initialize client
    exostack_client_t* client = exostack_client_init(
        DEMO_SERVER_URL,
        EXOSTACK_DEFAULT_TIMEOUT,
        false  // Don't verify SSL for demo
    );

    if (!client) {
        exostack_log_error("Failed to initialize ExoStack client");
        return 1;
    }

    // Register device
    exostack_device_info_t device_info = create_device_info();
    char token[EXOSTACK_TOKEN_SIZE];
    
    exostack_log_info("Registering device with ExoStack...");
    exostack_status_t status = exostack_register_device(client, &device_info, token, sizeof(token));
    
    if (status != EXOSTACK_SUCCESS) {
        exostack_log_error("Failed to register device: status %d", status);
        exostack_client_free(client);
        return 1;
    }
    
    exostack_log_info("Device registered successfully. Token received.");
    exostack_log_info("Token: %.50s...", token);

    // Demo 1: Health check
    demo_health_check(client);

    // Demo 2: Telemetry collection
    demo_telemetry_collection(client);

    // Demo 3: Security events
    demo_security_events(client);

    // Demo 4: Command execution
    demo_command_execution(client);

    // Cleanup
    exostack_client_free(client);
    
    exostack_log_info("=== Demo completed successfully ===");
    
    return 0;
}

/**
 * Demo admin functions (for creating commands)
 * These functions would typically be called from the ExoStack hub,
 * but included here for demonstration purposes.
 */

// Note: The exostack_create_command function is available in the client library
// for creating commands from the hub to agents, but it's not demonstrated here
// as it requires admin privileges in the real implementation.
