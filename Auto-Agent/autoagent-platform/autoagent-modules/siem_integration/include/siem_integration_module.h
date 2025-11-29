/**
 * @file siem_integration_module.h
 * @brief SIEM Integration Module Header
 * @version 1.0.0
 * @date 2025-11-29
 * @author MiniMax Agent
 * 
 * This module provides integration capabilities with popular SIEM platforms:
 * - Splunk Enterprise Security
 * - Elastic Security (Elastic Stack)
 * - IBM QRadar
 * 
 * Features:
 * - Event normalization for SIEM ingestion
 * - Real-time event forwarding
 * - Health monitoring and alerting
 * - Configuration management
 */

#ifndef SIEM_INTEGRATION_MODULE_H
#define SIEM_INTEGRATION_MODULE_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <pthread.h>

// Module version information
#define SIEM_INTEGRATION_VERSION_MAJOR    1
#define SIEM_INTEGRATION_VERSION_MINOR    0
#define SIEM_INTEGRATION_VERSION_PATCH    0
#define SIEM_INTEGRATION_VERSION_BUILD    "2025.11.29"

// Maximum limits
#define MAX_SIEM_PLATFORMS                3
#define MAX_EVENTS_PER_SECOND             10000
#define MAX_EVENT_QUEUE_SIZE              50000
#define MAX_SIEM_CONNECTIONS              100
#define MAX_NORMALIZED_FIELDS             128
#define MAX_HOSTNAME_LEN                  256
#define MAX_USER_LEN                      128
#define MAX_ACTION_LEN                    64
#define MAX_SEVERITY_LEN                  32

// SIEM Platform Types
typedef enum {
    SIEM_PLATFORM_NONE = 0,
    SIEM_PLATFORM_SPLUNK,
    SIEM_PLATFORM_ELASTIC,
    SIEM_PLATFORM_QRADAR
} SIEMPlatformType;

// SIEM Connection States
typedef enum {
    SIEM_STATE_DISCONNECTED = 0,
    SIEM_STATE_CONNECTING,
    SIEM_STATE_CONNECTED,
    SIEM_STATE_AUTHENTICATING,
    SIEM_STATE_AUTHENTICATED,
    SIEM_STATE_ERROR,
    SIEM_STATE_RECONNECTING
} SIEMConnectionState;

// Event Severity Levels
typedef enum {
    SIEM_SEVERITY_UNKNOWN = 0,
    SIEM_SEVERITY_LOW,
    SIEM_SEVERITY_MEDIUM,
    SIEM_SEVERITY_HIGH,
    SIEM_SEVERITY_CRITICAL
} SIEMSeverityLevel;

// SIEM Module States
typedef enum {
    SIEM_MODULE_STATE_STOPPED = 0,
    SIEM_MODULE_STATE_INITIALIZING,
    SIEM_MODULE_STATE_RUNNING,
    SIEM_MODULE_STATE_STOPPING
} SIEMModuleState;

// Normalized Event Structure
typedef struct {
    char event_id[64];
    uint64_t timestamp;
    char hostname[MAX_HOSTNAME_LEN];
    char user[MAX_USER_LEN];
    char action[MAX_ACTION_LEN];
    char severity[MAX_SEVERITY_LEN];
    char source_ip[46];  // IPv6 compatible
    char dest_ip[46];
    uint16_t source_port;
    uint16_t dest_port;
    char protocol[8];
    char message[1024];
    char event_type[64];
    char category[64];
    char sub_category[64];
    int confidence_score;
    bool is_threat;
    char custom_fields[MAX_NORMALIZED_FIELDS][256];
    int custom_field_count;
} NormalizedEvent;

// SIEM Configuration Structure
typedef struct {
    char name[128];
    char host[MAX_HOSTNAME_LEN];
    uint16_t port;
    char username[128];
    char password[256];
    char api_key[256];
    bool use_ssl;
    bool verify_cert;
    char ca_cert_path[512];
    int connection_timeout;
    int read_timeout;
    int max_retries;
    int retry_delay;
    bool enabled;
    SIEMPlatformType platform;
    uint32_t max_events_per_second;
} SIEMConfig;

// SIEM Connection Structure
typedef struct {
    SIEMConfig config;
    SIEMConnectionState state;
    time_t last_heartbeat;
    time_t last_error_time;
    uint32_t events_sent;
    uint32_t events_failed;
    uint32_t events_successful;
    pthread_mutex_t connection_mutex;
    void* platform_specific_data;
} SIEMConnection;

// Event Queue Structure
typedef struct {
    NormalizedEvent events[MAX_EVENT_QUEUE_SIZE];
    int head;
    int tail;
    int count;
    pthread_mutex_t queue_mutex;
    pthread_cond_t queue_not_empty;
} EventQueue;

// SIEM Statistics Structure
typedef struct {
    uint64_t events_received;
    uint64_t events_normalized;
    uint64_t events_forwarded;
    uint64_t events_failed;
    uint32_t active_connections;
    uint32_t failed_connections;
    double average_processing_time_ms;
    time_t module_start_time;
} SIEMStatistics;

// Health Status Structure
typedef struct {
    bool healthy;
    int active_platforms;
    int total_platforms;
    char last_error[512];
    time_t last_health_check;
} SIEMHealthStatus;

// Module Configuration Structure
typedef struct {
    bool enable_splunk;
    bool enable_elastic;
    bool enable_qradar;
    uint32_t max_events_per_second;
    int event_queue_size;
    bool enable_health_monitoring;
    int health_check_interval;
    bool enable_auto_reconnect;
    int reconnect_interval;
    bool enable_event_batching;
    int batch_size;
    bool enable_compression;
} SIEMModuleConfig;

// Function Prototypes

// Module Lifecycle Functions
int siem_integration_module_init(void);
int siem_integration_module_start(void);
int siem_integration_module_stop(void);
int siem_integration_module_cleanup(void);
int siem_integration_module_get_state(SIEMModuleState* state);
const char* siem_integration_module_get_version(void);

// Configuration Management Functions
int siem_integration_set_config(const SIEMModuleConfig* config);
int siem_integration_get_config(SIEMModuleConfig* config);
int siem_integration_add_siem_platform(const SIEMConfig* config);
int siem_integration_remove_siem_platform(SIEMPlatformType platform);
int siem_integration_get_siem_configs(SIEMConfig* configs, int* count, int max_count);

// Event Processing Functions
int siem_integration_normalize_event(const char* raw_event, int raw_event_len, NormalizedEvent* normalized);
int siem_integration_process_event(const NormalizedEvent* event);
int siem_integration_process_event_async(const NormalizedEvent* event);
int siem_integration_get_event_queue_size(void);
int siem_integration_clear_event_queue(void);

// Connection Management Functions
int siem_integration_connect_siem_platform(SIEMPlatformType platform);
int siem_integration_disconnect_siem_platform(SIEMPlatformType platform);
int siem_integration_get_connection_status(SIEMPlatformType platform, SIEMConnectionState* state);
int siem_integration_test_connection(SIEMPlatformType platform, bool* connected);

// Statistics and Monitoring Functions
int siem_integration_get_statistics(SIEMStatistics* stats);
int siem_integration_get_health_status(SIEMHealthStatus* health);
int siem_integration_reset_statistics(void);
int siem_integration_set_log_level(int level);

// Platform-Specific Functions
// Splunk
int splunk_connect(const SIEMConfig* config, void** connection_handle);
int splunk_disconnect(void* connection_handle);
int splunk_send_event(void* connection_handle, const NormalizedEvent* event);
int splunk_authenticate(void* connection_handle);

// Elastic Security
int elastic_connect(const SIEMConfig* config, void** connection_handle);
int elastic_disconnect(void* connection_handle);
int elastic_send_event(void* connection_handle, const NormalizedEvent* event);
int elastic_authenticate(void* connection_handle);

// QRadar
int qradar_connect(const SIEMConfig* config, void** connection_handle);
int qradar_disconnect(void* connection_handle);
int qradar_send_event(void* connection_handle, const NormalizedEvent* event);
int qradar_authenticate(void* connection_handle);

// Utility Functions
const char* siem_platform_type_to_string(SIEMPlatformType platform);
SIEMPlatformType siem_string_to_platform_type(const char* platform_str);
const char* siem_connection_state_to_string(SIEMConnectionState state);
const char* siem_severity_to_string(SIEMSeverityLevel severity);
SIEMSeverityLevel siem_string_to_severity(const char* severity_str);
const char* siem_get_error_message(int error_code);

// Health Monitoring
int siem_integration_check_health(void);
int siem_integration_enable_health_monitoring(bool enable);
int siem_integration_set_health_check_interval(int interval_seconds);

#endif // SIEM_INTEGRATION_MODULE_H