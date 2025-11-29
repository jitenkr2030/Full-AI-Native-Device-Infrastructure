/**
 * AutoAgent - ExoStack Integration C Client Library
 * 
 * Provides communication bridge between AutoAgent (C) and ExoStack (Python).
 * Supports telemetry collection, command execution, and secure communication.
 * 
 * Author: MiniMax Agent
 * Date: 2025-11-29
 * Version: 1.0.0
 */

#ifndef EXOSTACK_CLIENT_H
#define EXOSTACK_CLIENT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <curl/curl.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>

// Configuration constants
#define EXOSTACK_API_VERSION "v1"
#define EXOSTACK_DEFAULT_TIMEOUT 30
#define EXOSTACK_MAX_RETRIES 3
#define EXOSTACK_BUFFER_SIZE 16384
#define EXOSTACK_TOKEN_SIZE 4096
#define EXOSTACK_JSON_BUFFER_SIZE 65536

// Status codes
typedef enum {
    EXOSTACK_SUCCESS = 0,
    EXOSTACK_ERROR_INVALID_PARAM = -1,
    EXOSTACK_ERROR_NETWORK = -2,
    EXOSTACK_ERROR_AUTH = -3,
    EXOSTACK_ERROR_TIMEOUT = -4,
    EXOSTACK_ERROR_JSON_PARSE = -5,
    EXOSTACK_ERROR_MALLOC = -6,
    EXOSTACK_ERROR_RESPONSE = -7,
    EXOSTACK_ERROR_UNKNOWN = -8
} exostack_status_t;

// Security event severity levels
typedef enum {
    SECURITY_LOW = 0,
    SECURITY_MEDIUM = 1,
    SECURITY_HIGH = 2,
    SECURITY_CRITICAL = 3
} security_severity_t;

// Command priority levels
typedef enum {
    COMMAND_PRIORITY_LOW = 0,
    COMMAND_PRIORITY_NORMAL = 1,
    COMMAND_PRIORITY_HIGH = 2,
    COMMAND_PRIORITY_CRITICAL = 3
} command_priority_t;

// Forward declarations
typedef struct exostack_client exostack_client_t;
typedef struct exostack_device_info exostack_device_info_t;
typedef struct exostack_system_metrics exostack_system_metrics_t;
typedef struct exostack_process_info exostack_process_info_t;
typedef struct exostack_security_event exostack_security_event_t;
typedef struct exostack_command exostack_command_t;
typedef struct exostack_response exostack_response_t;

// Data structures

/**
 * Device information structure
 */
struct exostack_device_info {
    char device_id[256];
    char hostname[256];
    char os_type[128];
    char os_version[128];
    char cpu_model[256];
    uint64_t memory_total;
    uint64_t disk_total;
    char agent_version[64];
    char security_level[64];
    char business_criticality[64];
};

/**
 * System metrics structure
 */
struct exostack_system_metrics {
    double cpu_usage_percent;
    double memory_usage_percent;
    double disk_usage_percent;
    uint64_t network_bytes_sent;
    uint64_t network_bytes_recv;
    double load_average_1min;
    double load_average_5min;
    double load_average_15min;
    uint32_t process_count;
    uint32_t thread_count;
    uint64_t uptime_seconds;
};

/**
 * Process information structure
 */
struct exostack_process_info {
    int32_t pid;
    char name[256];
    char command_line[2048];
    char user[128];
    double cpu_percent;
    double memory_percent;
    uint64_t memory_rss;
    uint64_t memory_vms;
    char status[64];
    char connections[1024]; // JSON array of connections
    uint32_t file_handles;
    char start_time[64];
    int32_t parent_pid;
    double risk_score;
};

/**
 * Security event structure
 */
struct exostack_security_event {
    char event_id[128];
    char event_type[128];
    security_severity_t severity;
    char description[1024];
    char source_ip[64];
    char target_process[256];
    char file_path[1024];
    char user[128];
    double risk_score;
    double false_positive_probability;
};

/**
 * Command structure
 */
struct exostack_command {
    char command_id[128];
    char command_type[128];
    char payload[8192];
    command_priority_t priority;
    bool requires_confirmation;
    uint32_t timeout_seconds;
};

/**
 * Response structure
 */
struct exostack_response {
    int status_code;
    char body[EXOSTACK_JSON_BUFFER_SIZE];
    size_t body_size;
    char error_message[1024];
};

// Core client functions

/**
 * Initialize ExoStack client
 * @param server_url Base URL of ExoStack server
 * @param timeout_seconds Request timeout
 * @param verify_ssl SSL verification flag
 * @return Client instance or NULL on error
 */
exostack_client_t* exostack_client_init(const char* server_url, 
                                      int timeout_seconds, 
                                      bool verify_ssl);

/**
 * Free ExoStack client resources
 * @param client Client instance
 * @return Status code
 */
exostack_status_t exostack_client_free(exostack_client_t* client);

/**
 * Register device with ExoStack
 * @param client Client instance
 * @param device_info Device information
 * @param token Output buffer for authentication token
 * @param token_size Size of token buffer
 * @return Status code
 */
exostack_status_t exostack_register_device(exostack_client_t* client,
                                          exostack_device_info_t* device_info,
                                          char* token, 
                                          size_t token_size);

/**
 * Set authentication token
 * @param client Client instance
 * @param token Authentication token
 * @return Status code
 */
exostack_status_t exostack_set_token(exostack_client_t* client, const char* token);

// Telemetry functions

/**
 * Send system telemetry data
 * @param client Client instance
 * @param agent_id Agent identifier
 * @param timestamp Unix timestamp
 * @param metrics System metrics
 * @param processes Array of process information
 * @param process_count Number of processes
 * @return Status code
 */
exostack_status_t exostack_send_system_telemetry(exostack_client_t* client,
                                                 const char* agent_id,
                                                 int64_t timestamp,
                                                 exostack_system_metrics_t* metrics,
                                                 exostack_process_info_t* processes,
                                                 int process_count);

/**
 * Send security events
 * @param client Client instance
 * @param agent_id Agent identifier
 * @param timestamp Unix timestamp
 * @param events Array of security events
 * @param event_count Number of events
 * @return Status code
 */
exostack_status_t exostack_send_security_events(exostack_client_t* client,
                                                const char* agent_id,
                                                int64_t timestamp,
                                                exostack_security_event_t* events,
                                                int event_count);

// Command execution functions

/**
 * Get pending commands for agent
 * @param client Client instance
 * @param agent_id Agent identifier
 * @param commands Output array for commands
 * @param max_commands Maximum number of commands to retrieve
 * @param actual_count Output for actual number of commands retrieved
 * @return Status code
 */
exostack_status_t exostack_get_commands(exostack_client_t* client,
                                       const char* agent_id,
                                       exostack_command_t* commands,
                                       int max_commands,
                                       int* actual_count);

/**
 * Acknowledge command execution
 * @param client Client instance
 * @param command_id Command identifier
 * @param status Execution status (success/failed)
 * @param result Result message
 * @param error Error message (if any)
 * @param timestamp Unix timestamp
 * @return Status code
 */
exostack_status_t exostack_acknowledge_command(exostack_client_t* client,
                                              const char* command_id,
                                              const char* status,
                                              const char* result,
                                              const char* error,
                                              int64_t timestamp);

/**
 * Create and send command to agent (admin function)
 * @param client Client instance
 * @param target_agent_id Target agent identifier
 * @param command_type Command type
 * @param payload Command payload
 * @param priority Command priority
 * @param timeout_seconds Command timeout
 * @param requires_confirmation Confirmation required flag
 * @param command_id Output for created command ID
 * @param command_id_size Size of command ID buffer
 * @return Status code
 */
exostack_status_t exostack_create_command(exostack_client_t* client,
                                         const char* target_agent_id,
                                         const char* command_type,
                                         const char* payload,
                                         command_priority_t priority,
                                         uint32_t timeout_seconds,
                                         bool requires_confirmation,
                                         char* command_id,
                                         size_t command_id_size);

// Health and monitoring functions

/**
 * Perform health check
 * @param client Client instance
 * @param response Output response structure
 * @return Status code
 */
exostack_status_t exostack_health_check(exostack_client_t* client,
                                       exostack_response_t* response);

/**
 * Get agent statistics
 * @param client Client instance
 * @param agent_id Agent identifier
 * @param response Output response structure
 * @return Status code
 */
exostack_status_t exostack_get_agent_stats(exostack_client_t* client,
                                          const char* agent_id,
                                          exostack_response_t* response);

// Utility functions

/**
 * Get current Unix timestamp
 * @return Unix timestamp
 */
int64_t exostack_get_timestamp();

/**
 * Parse timestamp from string
 * @param timestamp_str Timestamp string
 * @return Unix timestamp or -1 on error
 */
int64_t exostack_parse_timestamp(const char* timestamp_str);

/**
 * Convert security event to JSON string
 * @param events Array of security events
 * @param event_count Number of events
 * @param json_output Output buffer for JSON
 * @param buffer_size Size of output buffer
 * @return Status code
 */
exostack_status_t exostack_events_to_json(exostack_security_event_t* events,
                                         int event_count,
                                         char* json_output,
                                         size_t buffer_size);

/**
 * Parse command response JSON
 * @param json_input JSON input string
 * @param commands Output array for commands
 * @param max_commands Maximum number of commands
 * @param actual_count Output for actual number of commands parsed
 * @return Status code
 */
exostack_status_t exostack_parse_commands_json(const char* json_input,
                                               exostack_command_t* commands,
                                               int max_commands,
                                               int* actual_count);

/**
 * Log error message
 * @param format Printf-style format string
 * @param ... Additional arguments
 */
void exostack_log_error(const char* format, ...);

/**
 * Log info message
 * @param format Printf-style format string
 * @param ... Additional arguments
 */
void exostack_log_info(const char* format, ...);

// Helper macros
#define EXOSTACK_SAFE_FREE(ptr) do { if (ptr) { free(ptr); ptr = NULL; } } while(0)
#define EXOSTACK_STRING_COPY(dest, src, size) strncpy(dest, src, size - 1); dest[size - 1] = '\0'

#endif // EXOSTACK_CLIENT_H
