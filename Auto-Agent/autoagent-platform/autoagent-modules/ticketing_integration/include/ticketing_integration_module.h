/**
 * @file ticketing_integration_module.h
 * @brief Ticketing System Integration Module Header
 * @version 1.0.0
 * @date 2025-11-29
 * @author MiniMax Agent
 * 
 * This module provides integration capabilities with popular ticketing platforms:
 * - ServiceNow IT Service Management
 * - Jira Service Management
 * - Freshdesk Support Desk
 * 
 * Features:
 * - Ticket creation and management
 * - Priority-based routing
 * - Status synchronization
 * - Workflow automation
 * - SLA monitoring
 */

#ifndef TICKETING_INTEGRATION_MODULE_H
#define TICKETING_INTEGRATION_MODULE_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <pthread.h>

// Module version information
#define TICKETING_INTEGRATION_VERSION_MAJOR    1
#define TICKETING_INTEGRATION_VERSION_MINOR    0
#define TICKETING_INTEGRATION_VERSION_PATCH    0
#define TICKETING_INTEGRATION_VERSION_BUILD    "2025.11.29"

// Maximum limits
#define MAX_TICKETING_PLATFORMS                3
#define MAX_ACTIVE_TICKETS                     10000
#define MAX_TICKET_QUEUE_SIZE                  50000
#define MAX_TICKETING_CONNECTIONS              100
#define MAX_TICKET_FIELDS                      128
#define MAX_TICKET_ID_LEN                      128
#define MAX_TICKET_TITLE_LEN                   256
#define MAX_TICKET_DESCRIPTION_LEN             2048
#define MAX_USER_LEN                           128
#define MAX_PLATFORM_LEN                       64
#define MAX_STATUS_LEN                         64
#define MAX_PRIORITY_LEN                       32
#define MAX_CATEGORY_LEN                       64
#define MAX_TAGS_LEN                           256

// Ticketing Platform Types
typedef enum {
    TICKETING_PLATFORM_NONE = 0,
    TICKETING_PLATFORM_SERVICENOW,
    TICKETING_PLATFORM_JIRA,
    TICKETING_PLATFORM_FRESHDESK
} TicketingPlatformType;

// Ticket Priority Levels
typedef enum {
    TICKET_PRIORITY_LOW = 0,
    TICKET_PRIORITY_MEDIUM,
    TICKET_PRIORITY_HIGH,
    TICKET_PRIORITY_CRITICAL,
    TICKET_PRIORITY_URGENT
} TicketPriority;

// Ticket Status
typedef enum {
    TICKET_STATUS_NEW = 0,
    TICKET_STATUS_OPEN,
    TICKET_STATUS_IN_PROGRESS,
    TICKET_STATUS_ON_HOLD,
    TICKET_STATUS_PENDING,
    TICKET_STATUS_RESOLVED,
    TICKET_STATUS_CLOSED,
    TICKET_STATUS_CANCELLED
} TicketStatus;

// Connection States
typedef enum {
    TICKETING_STATE_DISCONNECTED = 0,
    TICKETING_STATE_CONNECTING,
    TICKETING_STATE_CONNECTED,
    TICKETING_STATE_AUTHENTICATING,
    TICKETING_STATE_AUTHENTICATED,
    TICKETING_STATE_ERROR,
    TICKETING_STATE_RECONNECTING
} TicketingConnectionState;

// Module States
typedef enum {
    TICKETING_MODULE_STATE_STOPPED = 0,
    TICKETING_MODULE_STATE_INITIALIZING,
    TICKETING_MODULE_STATE_RUNNING,
    TICKETING_MODULE_STATE_STOPPING
} TicketingModuleState;

// Workflow Status
typedef enum {
    WORKFLOW_STATUS_IDLE = 0,
    WORKFLOW_STATUS_RUNNING,
    WORKFLOW_STATUS_COMPLETED,
    WORKFLOW_STATUS_FAILED,
    WORKFLOW_STATUS_PAUSED
} WorkflowStatus;

// Ticket Structure
typedef struct {
    char ticket_id[MAX_TICKET_ID_LEN];
    char title[MAX_TICKET_TITLE_LEN];
    char description[MAX_TICKET_DESCRIPTION_LEN];
    char requester[MAX_USER_LEN];
    char assigned_to[MAX_USER_LEN];
    char platform[MAX_PLATFORM_LEN];
    TicketPriority priority;
    TicketStatus status;
    char category[MAX_CATEGORY_LEN];
    char tags[MAX_TAGS_LEN];
    time_t created_time;
    time_t updated_time;
    time_t due_time;
    int sla_hours;
    bool is_overdue;
    char custom_fields[MAX_TICKET_FIELDS][256];
    int custom_field_count;
    char workflow_id[128];
    char parent_ticket[MAX_TICKET_ID_LEN];
    int comments_count;
} Ticket;

// Platform Configuration Structure
typedef struct {
    char name[128];
    char api_url[512];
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
    TicketingPlatformType platform;
    int max_tickets_per_hour;
    char default_category[64];
    char default_group[128];
} TicketingConfig;

// Ticket Queue Structure
typedef struct {
    Ticket tickets[MAX_TICKET_QUEUE_SIZE];
    int head;
    int tail;
    int count;
    pthread_mutex_t queue_mutex;
    pthread_cond_t queue_not_empty;
} TicketQueue;

// SLA Configuration
typedef struct {
    int critical_priority_hours;    // Hours for critical priority
    int high_priority_hours;        // Hours for high priority
    int medium_priority_hours;      // Hours for medium priority
    int low_priority_hours;         // Hours for low priority
    bool enable_sla_monitoring;
    bool auto_escalation;
    int escalation_threshold_hours;
    bool enable_sla_notification;
} SLAConfig;

// Workflow Configuration
typedef struct {
    char workflow_id[128];
    char name[128];
    char description[256];
    TicketingPlatformType platform;
    WorkflowStatus status;
    time_t start_time;
    time_t end_time;
    int steps_completed;
    int total_steps;
    char current_step[128];
    char step_data[1024];
} WorkflowConfig;

// Platform Connection Structure
typedef struct {
    TicketingConfig config;
    TicketingConnectionState state;
    time_t last_heartbeat;
    time_t last_error_time;
    uint32_t tickets_created;
    uint32_t tickets_updated;
    uint32_t tickets_closed;
    uint32_t operations_failed;
    pthread_mutex_t connection_mutex;
    void* platform_specific_data;
    SLAConfig sla_config;
} TicketingConnection;

// Ticket Statistics Structure
typedef struct {
    uint64_t tickets_received;
    uint64_t tickets_created;
    uint64_t tickets_updated;
    uint64_t tickets_closed;
    uint64_t tickets_overdue;
    uint32_t active_connections;
    uint32_t failed_connections;
    double average_response_time_hours;
    double average_resolution_time_hours;
    time_t module_start_time;
} TicketStatistics;

// Health Status Structure
typedef struct {
    bool healthy;
    int active_platforms;
    int total_platforms;
    char last_error[512];
    time_t last_health_check;
    int overdue_tickets_count;
    int sla_violations_count;
} TicketingHealthStatus;

// Module Configuration Structure
typedef struct {
    bool enable_servicenow;
    bool enable_jira;
    bool enable_freshdesk;
    int max_tickets_per_hour;
    int ticket_queue_size;
    bool enable_sla_monitoring;
    bool enable_workflow_automation;
    bool enable_auto_routing;
    bool enable_priority_escalation;
    int health_check_interval;
    bool enable_auto_reconnect;
    int reconnect_interval;
    bool enable_ticket_batching;
    int batch_size;
    bool enable_notification;
    int notification_threshold;
} TicketingModuleConfig;

// Function Prototypes

// Module Lifecycle Functions
int ticketing_integration_module_init(void);
int ticketing_integration_module_start(void);
int ticketing_integration_module_stop(void);
int ticketing_integration_module_cleanup(void);
int ticketing_integration_module_get_state(TicketingModuleState* state);
const char* ticketing_integration_module_get_version(void);

// Configuration Management Functions
int ticketing_integration_set_config(const TicketingModuleConfig* config);
int ticketing_integration_get_config(TicketingModuleConfig* config);
int ticketing_integration_add_platform(const TicketingConfig* config);
int ticketing_integration_remove_platform(TicketingPlatformType platform);
int ticketing_integration_get_platform_configs(TicketingConfig* configs, int* count, int max_count);

// Ticket Management Functions
int ticketing_integration_create_ticket(const Ticket* ticket, char* ticket_id);
int ticketing_integration_update_ticket(const char* ticket_id, const Ticket* ticket);
int ticketing_integration_get_ticket(const char* ticket_id, Ticket* ticket);
int ticketing_integration_close_ticket(const char* ticket_id);
int ticketing_integration_assign_ticket(const char* ticket_id, const char* assignee);
int ticketing_integration_add_comment(const char* ticket_id, const char* comment);
int ticketing_integration_search_tickets(const char* query, Ticket* results, int* count, int max_count);

// SLA Management Functions
int ticketing_integration_set_sla_config(TicketingPlatformType platform, const SLAConfig* sla);
int ticketing_integration_get_sla_config(TicketingPlatformType platform, SLAConfig* sla);
int ticketing_integration_check_sla_status(const char* ticket_id, bool* is_overdue);
int ticketing_integration_get_sla_violations(Ticket* violations, int* count, int max_count);

// Workflow Automation Functions
int ticketing_integration_create_workflow(const WorkflowConfig* workflow);
int ticketing_integration_execute_workflow(const char* workflow_id);
int ticketing_integration_get_workflow_status(const char* workflow_id, WorkflowStatus* status);
int ticketing_integration_pause_workflow(const char* workflow_id);
int ticketing_integration_resume_workflow(const char* workflow_id);
int ticketing_integration_cancel_workflow(const char* workflow_id);

// Queue Management Functions
int ticketing_integration_queue_ticket(const Ticket* ticket);
int ticketing_integration_process_queued_tickets(void);
int ticketing_integration_get_queue_size(void);
int ticketing_integration_clear_queue(void);

// Connection Management Functions
int ticketing_integration_connect_platform(TicketingPlatformType platform);
int ticketing_integration_disconnect_platform(TicketingPlatformType platform);
int ticketing_integration_get_connection_status(TicketingPlatformType platform, TicketingConnectionState* state);
int ticketing_integration_test_connection(TicketingPlatformType platform, bool* connected);

// Statistics and Monitoring Functions
int ticketing_integration_get_statistics(TicketStatistics* stats);
int ticketing_integration_get_health_status(TicketingHealthStatus* health);
int ticketing_integration_reset_statistics(void);
int ticketing_integration_set_log_level(int level);

// Platform-Specific Functions
// ServiceNow
int servicenow_connect(const TicketingConfig* config, void** connection_handle);
int servicenow_disconnect(void* connection_handle);
int servicenow_create_ticket(void* connection_handle, const Ticket* ticket, char* ticket_id);
int servicenow_update_ticket(void* connection_handle, const char* ticket_id, const Ticket* ticket);
int servicenow_get_ticket(void* connection_handle, const char* ticket_id, Ticket* ticket);
int servicenow_authenticate(void* connection_handle);

// Jira
int jira_connect(const TicketingConfig* config, void** connection_handle);
int jira_disconnect(void* connection_handle);
int jira_create_ticket(void* connection_handle, const Ticket* ticket, char* ticket_id);
int jira_update_ticket(void* connection_handle, const char* ticket_id, const Ticket* ticket);
int jira_get_ticket(void* connection_handle, const char* ticket_id, Ticket* ticket);
int jira_authenticate(void* connection_handle);

// Freshdesk
int freshdesk_connect(const TicketingConfig* config, void** connection_handle);
int freshdesk_disconnect(void* connection_handle);
int freshdesk_create_ticket(void* connection_handle, const Ticket* ticket, char* ticket_id);
int freshdesk_update_ticket(void* connection_handle, const char* ticket_id, const Ticket* ticket);
int freshdesk_get_ticket(void* connection_handle, const char* ticket_id, Ticket* ticket);
int freshdesk_authenticate(void* connection_handle);

// Utility Functions
const char* ticketing_platform_type_to_string(TicketingPlatformType platform);
TicketingPlatformType ticketing_string_to_platform_type(const char* platform_str);
const char* ticketing_connection_state_to_string(TicketingConnectionState state);
const char* ticket_priority_to_string(TicketPriority priority);
TicketPriority ticket_string_to_priority(const char* priority_str);
const char* ticket_status_to_string(TicketStatus status);
TicketStatus ticket_string_to_status(const char* status_str);
const char* workflow_status_to_string(WorkflowStatus status);
const char* ticketing_get_error_message(int error_code);

// Health Monitoring
int ticketing_integration_check_health(void);
int ticketing_integration_enable_health_monitoring(bool enable);
int ticketing_integration_set_health_check_interval(int interval_seconds);

// Batch Operations
int ticketing_integration_batch_create_tickets(const Ticket* tickets, int count, char* ticket_ids);
int ticketing_integration_batch_update_tickets(const Ticket* tickets, int count);
int ticketing_integration_batch_close_tickets(const char* ticket_ids, int count);

// Notification Functions
int ticketing_integration_send_notification(const char* ticket_id, const char* message, int notification_type);
int ticketing_integration_set_notification_rules(const char* rules);
int ticketing_integration_get_notification_history(const char* ticket_id, char* history, int max_len);

#endif // TICKETING_INTEGRATION_MODULE_H