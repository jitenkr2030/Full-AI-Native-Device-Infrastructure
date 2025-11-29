/**
 * @file ticketing_integration_module.c
 * @brief Ticketing System Integration Module Implementation
 * @version 1.0.0
 * @date 2025-11-29
 * @author MiniMax Agent
 * 
 * This module provides integration capabilities with popular ticketing platforms.
 */

#include "ticketing_integration_module.h"
#include "../../src/autoagent_defines.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <curl/curl.h>
#include <jansson.h>

// Global module state
static TicketingModuleState g_module_state = TICKETING_MODULE_STATE_STOPPED;
static TicketingModuleConfig g_module_config;
static TicketStatistics g_statistics;
static TicketingConnection g_connections[MAX_TICKETING_PLATFORMS];
static TicketQueue g_ticket_queue;
static pthread_t g_ticket_processor_thread;
static pthread_t g_sla_monitor_thread;
static pthread_t g_workflow_processor_thread;
static pthread_t g_health_monitor_thread;
static pthread_mutex_t g_module_mutex = PTHREAD_MUTEX_INITIALIZER;
static bool g_initialized = false;

// Forward declarations
static void* ticket_processor_thread_function(void* arg);
static void* sla_monitor_thread_function(void* arg);
static void* workflow_processor_thread_function(void* arg);
static void* health_monitor_thread_function(void* arg);
static int create_ticket_internal(const Ticket* ticket, char* ticket_id);
static int update_ticket_internal(const char* ticket_id, const Ticket* ticket);
static void update_connection_stats(TicketingPlatformType platform, bool success);
static const char* get_last_error(void);
static void set_error_message(const char* message);
static int calculate_sla_hours(TicketPriority priority);
static bool is_ticket_overdue(const Ticket* ticket);

/**
 * Module Lifecycle Functions
 */
int ticketing_integration_module_init(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (g_initialized) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    // Initialize default configuration
    memset(&g_module_config, 0, sizeof(g_module_config));
    g_module_config.enable_servicenow = true;
    g_module_config.enable_jira = true;
    g_module_config.enable_freshdesk = true;
    g_module_config.max_tickets_per_hour = 1000;
    g_module_config.ticket_queue_size = MAX_TICKET_QUEUE_SIZE;
    g_module_config.enable_sla_monitoring = true;
    g_module_config.enable_workflow_automation = true;
    g_module_config.enable_auto_routing = true;
    g_module_config.enable_priority_escalation = true;
    g_module_config.health_check_interval = 30;
    g_module_config.enable_auto_reconnect = true;
    g_module_config.reconnect_interval = 60;
    g_module_config.enable_ticket_batching = true;
    g_module_config.batch_size = 50;
    g_module_config.enable_notification = true;
    g_module_config.notification_threshold = 100;
    
    // Initialize ticket queue
    memset(&g_ticket_queue, 0, sizeof(g_ticket_queue));
    pthread_mutex_init(&g_ticket_queue.queue_mutex, NULL);
    pthread_cond_init(&g_ticket_queue.queue_not_empty, NULL);
    
    // Initialize connections
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        memset(&g_connections[i], 0, sizeof(TicketingConnection));
        pthread_mutex_init(&g_connections[i].connection_mutex, NULL);
        g_connections[i].config.platform = i + 1;  // 1-based index
        
        // Initialize default SLA config
        g_connections[i].sla_config.critical_priority_hours = 4;
        g_connections[i].sla_config.high_priority_hours = 8;
        g_connections[i].sla_config.medium_priority_hours = 24;
        g_connections[i].sla_config.low_priority_hours = 72;
        g_connections[i].sla_config.enable_sla_monitoring = true;
        g_connections[i].sla_config.auto_escalation = true;
        g_connections[i].sla_config.escalation_threshold_hours = 2;
        g_connections[i].sla_config.enable_sla_notification = true;
    }
    
    // Initialize statistics
    memset(&g_statistics, 0, sizeof(g_statistics));
    g_statistics.module_start_time = time(NULL);
    
    // Initialize curl
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    g_initialized = true;
    g_module_state = TICKETING_MODULE_STATE_STOPPED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [TicketingIntegration] Ticketing Integration Module initialized successfully\n");
    return 0;
}

int ticketing_integration_module_start(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (!g_initialized) {
        pthread_mutex_unlock(&g_module_mutex);
        return -1;
    }
    
    if (g_module_state == TICKETING_MODULE_STATE_RUNNING) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    g_module_state = TICKETING_MODULE_STATE_INITIALIZING;
    
    // Start ticket processor thread
    if (pthread_create(&g_ticket_processor_thread, NULL, ticket_processor_thread_function, NULL) != 0) {
        g_module_state = TICKETING_MODULE_STATE_STOPPED;
        pthread_mutex_unlock(&g_module_mutex);
        return -1;
    }
    
    // Start SLA monitor thread
    if (g_module_config.enable_sla_monitoring) {
        if (pthread_create(&g_sla_monitor_thread, NULL, sla_monitor_thread_function, NULL) != 0) {
            pthread_cancel(g_ticket_processor_thread);
            g_module_state = TICKETING_MODULE_STATE_STOPPED;
            pthread_mutex_unlock(&g_module_mutex);
            return -1;
        }
    }
    
    // Start workflow processor thread
    if (g_module_config.enable_workflow_automation) {
        if (pthread_create(&g_workflow_processor_thread, NULL, workflow_processor_thread_function, NULL) != 0) {
            pthread_cancel(g_ticket_processor_thread);
            if (g_module_config.enable_sla_monitoring) {
                pthread_cancel(g_sla_monitor_thread);
            }
            g_module_state = TICKETING_MODULE_STATE_STOPPED;
            pthread_mutex_unlock(&g_module_mutex);
            return -1;
        }
    }
    
    // Start health monitor thread
    if (g_module_config.health_check_interval > 0) {
        if (pthread_create(&g_health_monitor_thread, NULL, health_monitor_thread_function, NULL) != 0) {
            pthread_cancel(g_ticket_processor_thread);
            if (g_module_config.enable_sla_monitoring) {
                pthread_cancel(g_sla_monitor_thread);
            }
            if (g_module_config.enable_workflow_automation) {
                pthread_cancel(g_workflow_processor_thread);
            }
            g_module_state = TICKETING_MODULE_STATE_STOPPED;
            pthread_mutex_unlock(&g_module_mutex);
            return -1;
        }
    }
    
    g_module_state = TICKETING_MODULE_STATE_RUNNING;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [TicketingIntegration] Ticketing Integration Module started successfully\n");
    return 0;
}

int ticketing_integration_module_stop(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (g_module_state != TICKETING_MODULE_STATE_RUNNING) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    g_module_state = TICKETING_MODULE_STATE_STOPPING;
    
    // Cancel background threads
    pthread_cancel(g_ticket_processor_thread);
    if (g_module_config.enable_sla_monitoring) {
        pthread_cancel(g_sla_monitor_thread);
    }
    if (g_module_config.enable_workflow_automation) {
        pthread_cancel(g_workflow_processor_thread);
    }
    if (g_module_config.health_check_interval > 0) {
        pthread_cancel(g_health_monitor_thread);
    }
    
    // Disconnect all ticketing platforms
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.enabled) {
            ticketing_integration_disconnect_platform(g_connections[i].config.platform);
        }
    }
    
    // Wait for threads to finish
    pthread_join(g_ticket_processor_thread, NULL);
    if (g_module_config.enable_sla_monitoring) {
        pthread_join(g_sla_monitor_thread, NULL);
    }
    if (g_module_config.enable_workflow_automation) {
        pthread_join(g_workflow_processor_thread, NULL);
    }
    if (g_module_config.health_check_interval > 0) {
        pthread_join(g_health_monitor_thread, NULL);
    }
    
    g_module_state = TICKETING_MODULE_STATE_STOPPED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [TicketingIntegration] Ticketing Integration Module stopped\n");
    return 0;
}

int ticketing_integration_module_cleanup(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (!g_initialized) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    // Clean up connections
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        pthread_mutex_destroy(&g_connections[i].connection_mutex);
    }
    
    // Clean up queue
    pthread_mutex_destroy(&g_ticket_queue.queue_mutex);
    pthread_cond_destroy(&g_ticket_queue.queue_not_empty);
    
    // Clean up curl
    curl_global_cleanup();
    
    memset(&g_module_config, 0, sizeof(g_module_config));
    memset(&g_statistics, 0, sizeof(g_statistics));
    
    g_initialized = false;
    g_module_state = TICKETING_MODULE_STATE_STOPPED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [TicketingIntegration] Ticketing Integration Module cleanup completed\n");
    return 0;
}

int ticketing_integration_module_get_state(TicketingModuleState* state) {
    if (!state) return -1;
    pthread_mutex_lock(&g_module_mutex);
    *state = g_module_state;
    pthread_mutex_unlock(&g_module_mutex);
    return 0;
}

const char* ticketing_integration_module_get_version(void) {
    static char version[64];
    snprintf(version, sizeof(version), "%d.%d.%d Build %s",
             TICKETING_INTEGRATION_VERSION_MAJOR,
             TICKETING_INTEGRATION_VERSION_MINOR,
             TICKETING_INTEGRATION_VERSION_PATCH,
             TICKETING_INTEGRATION_VERSION_BUILD);
    return version;
}

/**
 * Configuration Management Functions
 */
int ticketing_integration_set_config(const TicketingModuleConfig* config) {
    if (!config || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memcpy(&g_module_config, config, sizeof(TicketingModuleConfig));
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int ticketing_integration_get_config(TicketingModuleConfig* config) {
    if (!config || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memcpy(config, &g_module_config, sizeof(TicketingModuleConfig));
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int ticketing_integration_add_platform(const TicketingConfig* config) {
    if (!config || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    // Find available slot
    int slot = -1;
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (!g_connections[i].config.enabled) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        pthread_mutex_unlock(&g_module_mutex);
        return -1;  // No available slots
    }
    
    memcpy(&g_connections[slot].config, config, sizeof(TicketingConfig));
    g_connections[slot].state = TICKETING_STATE_DISCONNECTED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int ticketing_integration_remove_platform(TicketingPlatformType platform) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            // Disconnect if connected
            ticketing_integration_disconnect_platform(platform);
            
            // Clear configuration
            memset(&g_connections[i].config, 0, sizeof(TicketingConfig));
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;  // Platform not found
}

int ticketing_integration_get_platform_configs(TicketingConfig* configs, int* count, int max_count) {
    if (!configs || !count || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    int found = 0;
    for (int i = 0; i < MAX_TICKETING_PLATFORMS && found < max_count; i++) {
        if (g_connections[i].config.enabled) {
            memcpy(&configs[found], &g_connections[i].config, sizeof(TicketingConfig));
            found++;
        }
    }
    
    *count = found;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

/**
 * Ticket Management Functions
 */
int ticketing_integration_create_ticket(const Ticket* ticket, char* ticket_id) {
    if (!ticket || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    g_statistics.tickets_received++;
    pthread_mutex_unlock(&g_module_mutex);
    
    return create_ticket_internal(ticket, ticket_id);
}

int ticketing_integration_update_ticket(const char* ticket_id, const Ticket* ticket) {
    if (!ticket_id || !ticket || !g_initialized) return -1;
    
    return update_ticket_internal(ticket_id, ticket);
}

int ticketing_integration_get_ticket(const char* ticket_id, Ticket* ticket) {
    if (!ticket_id || !ticket || !g_initialized) return -1;
    
    // Simulate getting ticket from platform
    memset(ticket, 0, sizeof(Ticket));
    snprintf(ticket->ticket_id, sizeof(ticket->ticket_id), "%s", ticket_id);
    snprintf(ticket->title, sizeof(ticket->title), "Retrieved ticket: %s", ticket_id);
    snprintf(ticket->description, sizeof(ticket->description), "Ticket content retrieved from platform");
    snprintf(ticket->requester, sizeof(ticket->requester), "system");
    ticket->priority = TICKET_PRIORITY_MEDIUM;
    ticket->status = TICKET_STATUS_OPEN;
    ticket->created_time = time(NULL);
    ticket->updated_time = time(NULL);
    
    return 0;
}

int ticketing_integration_close_ticket(const char* ticket_id) {
    if (!ticket_id || !g_initialized) return -1;
    
    Ticket ticket;
    memset(&ticket, 0, sizeof(Ticket));
    snprintf(ticket.ticket_id, sizeof(ticket.ticket_id), "%s", ticket_id);
    ticket.status = TICKET_STATUS_CLOSED;
    
    return update_ticket_internal(ticket_id, &ticket);
}

int ticketing_integration_assign_ticket(const char* ticket_id, const char* assignee) {
    if (!ticket_id || !assignee || !g_initialized) return -1;
    
    Ticket ticket;
    memset(&ticket, 0, sizeof(Ticket));
    snprintf(ticket.ticket_id, sizeof(ticket.ticket_id), "%s", ticket_id);
    snprintf(ticket.assigned_to, sizeof(ticket.assigned_to), "%s", assignee);
    
    return update_ticket_internal(ticket_id, &ticket);
}

int ticketing_integration_add_comment(const char* ticket_id, const char* comment) {
    if (!ticket_id || !comment || !g_initialized) return -1;
    
    // Simulate adding comment
    printf("[DEBUG] [TicketingIntegration] Adding comment to ticket %s: %s\n", ticket_id, comment);
    return 0;
}

int ticketing_integration_search_tickets(const char* query, Ticket* results, int* count, int max_count) {
    if (!query || !results || !count || !g_initialized) return -1;
    
    // Simulate ticket search
    *count = 0;
    if (max_count > 0) {
        memset(&results[0], 0, sizeof(Ticket));
        snprintf(results[0].ticket_id, sizeof(results[0].ticket_id), "SEARCH_RESULT_001");
        snprintf(results[0].title, sizeof(results[0].title), "Search result for: %s", query);
        results[0].priority = TICKET_PRIORITY_MEDIUM;
        results[0].status = TICKET_STATUS_OPEN;
        results[0].created_time = time(NULL);
        *count = 1;
    }
    
    return 0;
}

/**
 * SLA Management Functions
 */
int ticketing_integration_set_sla_config(TicketingPlatformType platform, const SLAConfig* sla) {
    if (!sla || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            memcpy(&g_connections[i].sla_config, sla, sizeof(SLAConfig));
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;
}

int ticketing_integration_get_sla_config(TicketingPlatformType platform, SLAConfig* sla) {
    if (!sla || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            memcpy(sla, &g_connections[i].sla_config, sizeof(SLAConfig));
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;
}

int ticketing_integration_check_sla_status(const char* ticket_id, bool* is_overdue) {
    if (!ticket_id || !is_overdue || !g_initialized) return -1;
    
    // Simulate SLA check
    Ticket ticket;
    if (ticketing_integration_get_ticket(ticket_id, &ticket) != 0) {
        return -1;
    }
    
    *is_overdue = is_ticket_overdue(&ticket);
    return 0;
}

int ticketing_integration_get_sla_violations(Ticket* violations, int* count, int max_count) {
    if (!violations || !count || !g_initialized) return -1;
    
    // Simulate SLA violations
    *count = 0;
    
    return 0;
}

/**
 * Workflow Automation Functions
 */
int ticketing_integration_create_workflow(const WorkflowConfig* workflow) {
    if (!workflow || !g_initialized) return -1;
    
    // Simulate workflow creation
    printf("[DEBUG] [TicketingIntegration] Creating workflow: %s\n", workflow->name);
    return 0;
}

int ticketing_integration_execute_workflow(const char* workflow_id) {
    if (!workflow_id || !g_initialized) return -1;
    
    // Simulate workflow execution
    printf("[DEBUG] [TicketingIntegration] Executing workflow: %s\n", workflow_id);
    return 0;
}

int ticketing_integration_get_workflow_status(const char* workflow_id, WorkflowStatus* status) {
    if (!workflow_id || !status || !g_initialized) return -1;
    
    // Simulate workflow status check
    *status = WORKFLOW_STATUS_RUNNING;
    return 0;
}

int ticketing_integration_pause_workflow(const char* workflow_id) {
    if (!workflow_id || !g_initialized) return -1;
    
    // Simulate workflow pause
    printf("[DEBUG] [TicketingIntegration] Pausing workflow: %s\n", workflow_id);
    return 0;
}

int ticketing_integration_resume_workflow(const char* workflow_id) {
    if (!workflow_id || !g_initialized) return -1;
    
    // Simulate workflow resume
    printf("[DEBUG] [TicketingIntegration] Resuming workflow: %s\n", workflow_id);
    return 0;
}

int ticketing_integration_cancel_workflow(const char* workflow_id) {
    if (!workflow_id || !g_initialized) return -1;
    
    // Simulate workflow cancellation
    printf("[DEBUG] [TicketingIntegration] Cancelling workflow: %s\n", workflow_id);
    return 0;
}

/**
 * Queue Management Functions
 */
int ticketing_integration_queue_ticket(const Ticket* ticket) {
    if (!ticket || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_ticket_queue.queue_mutex);
    
    if (g_ticket_queue.count >= MAX_TICKET_QUEUE_SIZE) {
        pthread_mutex_unlock(&g_ticket_queue.queue_mutex);
        return -1;  // Queue full
    }
    
    memcpy(&g_ticket_queue.tickets[g_ticket_queue.tail], ticket, sizeof(Ticket));
    g_ticket_queue.tail = (g_ticket_queue.tail + 1) % MAX_TICKET_QUEUE_SIZE;
    g_ticket_queue.count++;
    
    pthread_cond_signal(&g_ticket_queue.queue_not_empty);
    pthread_mutex_unlock(&g_ticket_queue.queue_mutex);
    
    return 0;
}

int ticketing_integration_process_queued_tickets(void) {
    if (!g_initialized) return -1;
    
    int processed = 0;
    
    pthread_mutex_lock(&g_ticket_queue.queue_mutex);
    
    while (g_ticket_queue.count > 0) {
        Ticket ticket;
        memcpy(&ticket, &g_ticket_queue.tickets[g_ticket_queue.head], sizeof(Ticket));
        g_ticket_queue.head = (g_ticket_queue.head + 1) % MAX_TICKET_QUEUE_SIZE;
        g_ticket_queue.count--;
        
        pthread_mutex_unlock(&g_ticket_queue.queue_mutex);
        
        // Process the ticket
        char ticket_id[128];
        if (create_ticket_internal(&ticket, ticket_id) == 0) {
            processed++;
        }
        
        pthread_mutex_lock(&g_ticket_queue.queue_mutex);
    }
    
    pthread_mutex_unlock(&g_ticket_queue.queue_mutex);
    
    return processed;
}

int ticketing_integration_get_queue_size(void) {
    int size = 0;
    pthread_mutex_lock(&g_ticket_queue.queue_mutex);
    size = g_ticket_queue.count;
    pthread_mutex_unlock(&g_ticket_queue.queue_mutex);
    return size;
}

int ticketing_integration_clear_queue(void) {
    pthread_mutex_lock(&g_ticket_queue.queue_mutex);
    g_ticket_queue.head = 0;
    g_ticket_queue.tail = 0;
    g_ticket_queue.count = 0;
    pthread_mutex_unlock(&g_ticket_queue.queue_mutex);
    return 0;
}

/**
 * Connection Management Functions
 */
int ticketing_integration_connect_platform(TicketingPlatformType platform) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            g_connections[i].state = TICKETING_STATE_CONNECTING;
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            
            // Simulate connection
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            g_connections[i].state = TICKETING_STATE_CONNECTED;
            g_connections[i].last_heartbeat = time(NULL);
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;
}

int ticketing_integration_disconnect_platform(TicketingPlatformType platform) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            g_connections[i].state = TICKETING_STATE_DISCONNECTED;
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;
}

int ticketing_integration_get_connection_status(TicketingPlatformType platform, TicketingConnectionState* state) {
    if (!state || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            *state = g_connections[i].state;
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;
}

int ticketing_integration_test_connection(TicketingPlatformType platform, bool* connected) {
    if (!connected || !g_initialized) return -1;
    
    TicketingConnectionState state;
    if (ticketing_integration_get_connection_status(platform, &state) != 0) {
        return -1;
    }
    
    *connected = (state == TICKETING_STATE_CONNECTED);
    return 0;
}

/**
 * Statistics and Monitoring Functions
 */
int ticketing_integration_get_statistics(TicketStatistics* stats) {
    if (!stats || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memcpy(stats, &g_statistics, sizeof(TicketStatistics));
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int ticketing_integration_get_health_status(TicketingHealthStatus* health) {
    if (!health || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    memset(health, 0, sizeof(TicketingHealthStatus));
    health->last_health_check = time(NULL);
    
    int active_count = 0;
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.enabled) {
            if (g_connections[i].state == TICKETING_STATE_CONNECTED) {
                active_count++;
            }
        }
    }
    
    health->active_platforms = active_count;
    health->total_platforms = active_count;  // Simplified for demo
    health->healthy = (active_count > 0);
    
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int ticketing_integration_reset_statistics(void) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memset(&g_statistics, 0, sizeof(g_statistics));
    g_statistics.module_start_time = time(NULL);
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int ticketing_integration_set_log_level(int level) {
    // Implementation would set logging level
    return 0;
}

/**
 * Platform-Specific Functions - ServiceNow
 */
int servicenow_connect(const TicketingConfig* config, void** connection_handle) {
    if (!config || !connection_handle) return -1;
    
    // Simulate ServiceNow connection
    *connection_handle = malloc(sizeof(void*));
    if (*connection_handle) {
        return 0;
    }
    return -1;
}

int servicenow_disconnect(void* connection_handle) {
    if (connection_handle) {
        free(connection_handle);
    }
    return 0;
}

int servicenow_create_ticket(void* connection_handle, const Ticket* ticket, char* ticket_id) {
    if (!connection_handle || !ticket || !ticket_id) return -1;
    
    // Simulate ServiceNow ticket creation
    snprintf(ticket_id, 128, "SN_%s", ticket->ticket_id);
    printf("[DEBUG] [TicketingIntegration] Creating ServiceNow ticket: %s\n", ticket->title);
    return 0;
}

int servicenow_update_ticket(void* connection_handle, const char* ticket_id, const Ticket* ticket) {
    if (!connection_handle || !ticket_id || !ticket) return -1;
    
    // Simulate ServiceNow ticket update
    printf("[DEBUG] [TicketingIntegration] Updating ServiceNow ticket: %s\n", ticket_id);
    return 0;
}

int servicenow_get_ticket(void* connection_handle, const char* ticket_id, Ticket* ticket) {
    if (!connection_handle || !ticket_id || !ticket) return -1;
    
    // Simulate ServiceNow ticket retrieval
    memset(ticket, 0, sizeof(Ticket));
    snprintf(ticket->ticket_id, sizeof(ticket->ticket_id), "%s", ticket_id);
    snprintf(ticket->title, sizeof(ticket->title), "ServiceNow ticket: %s", ticket_id);
    return 0;
}

int servicenow_authenticate(void* connection_handle) {
    if (!connection_handle) return -1;
    
    // Simulate ServiceNow authentication
    return 0;
}

/**
 * Platform-Specific Functions - Jira
 */
int jira_connect(const TicketingConfig* config, void** connection_handle) {
    if (!config || !connection_handle) return -1;
    
    // Simulate Jira connection
    *connection_handle = malloc(sizeof(void*));
    if (*connection_handle) {
        return 0;
    }
    return -1;
}

int jira_disconnect(void* connection_handle) {
    if (connection_handle) {
        free(connection_handle);
    }
    return 0;
}

int jira_create_ticket(void* connection_handle, const Ticket* ticket, char* ticket_id) {
    if (!connection_handle || !ticket || !ticket_id) return -1;
    
    // Simulate Jira ticket creation
    snprintf(ticket_id, 128, "JIRA_%s", ticket->ticket_id);
    printf("[DEBUG] [TicketingIntegration] Creating Jira ticket: %s\n", ticket->title);
    return 0;
}

int jira_update_ticket(void* connection_handle, const char* ticket_id, const Ticket* ticket) {
    if (!connection_handle || !ticket_id || !ticket) return -1;
    
    // Simulate Jira ticket update
    printf("[DEBUG] [TicketingIntegration] Updating Jira ticket: %s\n", ticket_id);
    return 0;
}

int jira_get_ticket(void* connection_handle, const char* ticket_id, Ticket* ticket) {
    if (!connection_handle || !ticket_id || !ticket) return -1;
    
    // Simulate Jira ticket retrieval
    memset(ticket, 0, sizeof(Ticket));
    snprintf(ticket->ticket_id, sizeof(ticket->ticket_id), "%s", ticket_id);
    snprintf(ticket->title, sizeof(ticket->title), "Jira ticket: %s", ticket_id);
    return 0;
}

int jira_authenticate(void* connection_handle) {
    if (!connection_handle) return -1;
    
    // Simulate Jira authentication
    return 0;
}

/**
 * Platform-Specific Functions - Freshdesk
 */
int freshdesk_connect(const TicketingConfig* config, void** connection_handle) {
    if (!config || !connection_handle) return -1;
    
    // Simulate Freshdesk connection
    *connection_handle = malloc(sizeof(void*));
    if (*connection_handle) {
        return 0;
    }
    return -1;
}

int freshdesk_disconnect(void* connection_handle) {
    if (connection_handle) {
        free(connection_handle);
    }
    return 0;
}

int freshdesk_create_ticket(void* connection_handle, const Ticket* ticket, char* ticket_id) {
    if (!connection_handle || !ticket || !ticket_id) return -1;
    
    // Simulate Freshdesk ticket creation
    snprintf(ticket_id, 128, "FD_%s", ticket->ticket_id);
    printf("[DEBUG] [TicketingIntegration] Creating Freshdesk ticket: %s\n", ticket->title);
    return 0;
}

int freshdesk_update_ticket(void* connection_handle, const char* ticket_id, const Ticket* ticket) {
    if (!connection_handle || !ticket_id || !ticket) return -1;
    
    // Simulate Freshdesk ticket update
    printf("[DEBUG] [TicketingIntegration] Updating Freshdesk ticket: %s\n", ticket_id);
    return 0;
}

int freshdesk_get_ticket(void* connection_handle, const char* ticket_id, Ticket* ticket) {
    if (!connection_handle || !ticket_id || !ticket) return -1;
    
    // Simulate Freshdesk ticket retrieval
    memset(ticket, 0, sizeof(Ticket));
    snprintf(ticket->ticket_id, sizeof(ticket->ticket_id), "%s", ticket_id);
    snprintf(ticket->title, sizeof(ticket->title), "Freshdesk ticket: %s", ticket_id);
    return 0;
}

int freshdesk_authenticate(void* connection_handle) {
    if (!connection_handle) return -1;
    
    // Simulate Freshdesk authentication
    return 0;
}

/**
 * Utility Functions
 */
const char* ticketing_platform_type_to_string(TicketingPlatformType platform) {
    switch (platform) {
        case TICKETING_PLATFORM_SERVICENOW: return "ServiceNow";
        case TICKETING_PLATFORM_JIRA: return "Jira Service Management";
        case TICKETING_PLATFORM_FRESHDESK: return "Freshdesk";
        default: return "Unknown";
    }
}

TicketingPlatformType ticketing_string_to_platform_type(const char* platform_str) {
    if (!platform_str) return TICKETING_PLATFORM_NONE;
    
    if (strcasecmp(platform_str, "servicenow") == 0) return TICKETING_PLATFORM_SERVICENOW;
    if (strcasecmp(platform_str, "jira") == 0) return TICKETING_PLATFORM_JIRA;
    if (strcasecmp(platform_str, "freshdesk") == 0) return TICKETING_PLATFORM_FRESHDESK;
    
    return TICKETING_PLATFORM_NONE;
}

const char* ticketing_connection_state_to_string(TicketingConnectionState state) {
    switch (state) {
        case TICKETING_STATE_DISCONNECTED: return "Disconnected";
        case TICKETING_STATE_CONNECTING: return "Connecting";
        case TICKETING_STATE_CONNECTED: return "Connected";
        case TICKETING_STATE_AUTHENTICATING: return "Authenticating";
        case TICKETING_STATE_AUTHENTICATED: return "Authenticated";
        case TICKETING_STATE_ERROR: return "Error";
        case TICKETING_STATE_RECONNECTING: return "Reconnecting";
        default: return "Unknown";
    }
}

const char* ticket_priority_to_string(TicketPriority priority) {
    switch (priority) {
        case TICKET_PRIORITY_LOW: return "Low";
        case TICKET_PRIORITY_MEDIUM: return "Medium";
        case TICKET_PRIORITY_HIGH: return "High";
        case TICKET_PRIORITY_CRITICAL: return "Critical";
        case TICKET_PRIORITY_URGENT: return "Urgent";
        default: return "Unknown";
    }
}

TicketPriority ticket_string_to_priority(const char* priority_str) {
    if (!priority_str) return TICKET_PRIORITY_MEDIUM;
    
    if (strcasecmp(priority_str, "low") == 0) return TICKET_PRIORITY_LOW;
    if (strcasecmp(priority_str, "medium") == 0) return TICKET_PRIORITY_MEDIUM;
    if (strcasecmp(priority_str, "high") == 0) return TICKET_PRIORITY_HIGH;
    if (strcasecmp(priority_str, "critical") == 0) return TICKET_PRIORITY_CRITICAL;
    if (strcasecmp(priority_str, "urgent") == 0) return TICKET_PRIORITY_URGENT;
    
    return TICKET_PRIORITY_MEDIUM;
}

const char* ticket_status_to_string(TicketStatus status) {
    switch (status) {
        case TICKET_STATUS_NEW: return "New";
        case TICKET_STATUS_OPEN: return "Open";
        case TICKET_STATUS_IN_PROGRESS: return "In Progress";
        case TICKET_STATUS_ON_HOLD: return "On Hold";
        case TICKET_STATUS_PENDING: return "Pending";
        case TICKET_STATUS_RESOLVED: return "Resolved";
        case TICKET_STATUS_CLOSED: return "Closed";
        case TICKET_STATUS_CANCELLED: return "Cancelled";
        default: return "Unknown";
    }
}

TicketStatus ticket_string_to_status(const char* status_str) {
    if (!status_str) return TICKET_STATUS_NEW;
    
    if (strcasecmp(status_str, "new") == 0) return TICKET_STATUS_NEW;
    if (strcasecmp(status_str, "open") == 0) return TICKET_STATUS_OPEN;
    if (strcasecmp(status_str, "in progress") == 0) return TICKET_STATUS_IN_PROGRESS;
    if (strcasecmp(status_str, "on hold") == 0) return TICKET_STATUS_ON_HOLD;
    if (strcasecmp(status_str, "pending") == 0) return TICKET_STATUS_PENDING;
    if (strcasecmp(status_str, "resolved") == 0) return TICKET_STATUS_RESOLVED;
    if (strcasecmp(status_str, "closed") == 0) return TICKET_STATUS_CLOSED;
    if (strcasecmp(status_str, "cancelled") == 0) return TICKET_STATUS_CANCELLED;
    
    return TICKET_STATUS_NEW;
}

const char* workflow_status_to_string(WorkflowStatus status) {
    switch (status) {
        case WORKFLOW_STATUS_IDLE: return "Idle";
        case WORKFLOW_STATUS_RUNNING: return "Running";
        case WORKFLOW_STATUS_COMPLETED: return "Completed";
        case WORKFLOW_STATUS_FAILED: return "Failed";
        case WORKFLOW_STATUS_PAUSED: return "Paused";
        default: return "Unknown";
    }
}

const char* ticketing_get_error_message(int error_code) {
    static char error_msg[512];
    snprintf(error_msg, sizeof(error_msg), "Error code: %d", error_code);
    return error_msg;
}

/**
 * Health Monitoring Functions
 */
int ticketing_integration_check_health(void) {
    if (!g_initialized) return -1;
    
    TicketingHealthStatus health;
    return ticketing_integration_get_health_status(&health);
}

int ticketing_integration_enable_health_monitoring(bool enable) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    g_module_config.health_check_interval = enable ? 30 : 0;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int ticketing_integration_set_health_check_interval(int interval_seconds) {
    if (!g_initialized || interval_seconds <= 0) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    g_module_config.health_check_interval = interval_seconds;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

/**
 * Batch Operations Functions
 */
int ticketing_integration_batch_create_tickets(const Ticket* tickets, int count, char* ticket_ids) {
    if (!tickets || count <= 0 || !ticket_ids) return -1;
    
    int successful = 0;
    for (int i = 0; i < count; i++) {
        char ticket_id[128];
        if (create_ticket_internal(&tickets[i], ticket_id) == 0) {
            if (i < count) {
                snprintf(&ticket_ids[i * 128], 128, "%s", ticket_id);
            }
            successful++;
        }
    }
    
    return successful;
}

int ticketing_integration_batch_update_tickets(const Ticket* tickets, int count) {
    if (!tickets || count <= 0) return -1;
    
    int successful = 0;
    for (int i = 0; i < count; i++) {
        if (update_ticket_internal(tickets[i].ticket_id, &tickets[i]) == 0) {
            successful++;
        }
    }
    
    return successful;
}

int ticketing_integration_batch_close_tickets(const char* ticket_ids, int count) {
    if (!ticket_ids || count <= 0) return -1;
    
    int successful = 0;
    for (int i = 0; i < count; i++) {
        const char* ticket_id = &ticket_ids[i * 128];
        if (ticketing_integration_close_ticket(ticket_id) == 0) {
            successful++;
        }
    }
    
    return successful;
}

/**
 * Notification Functions
 */
int ticketing_integration_send_notification(const char* ticket_id, const char* message, int notification_type) {
    if (!ticket_id || !message) return -1;
    
    // Simulate notification sending
    printf("[DEBUG] [TicketingIntegration] Sending notification for ticket %s: %s\n", ticket_id, message);
    return 0;
}

int ticketing_integration_set_notification_rules(const char* rules) {
    if (!rules) return -1;
    
    // Simulate setting notification rules
    printf("[DEBUG] [TicketingIntegration] Setting notification rules: %s\n", rules);
    return 0;
}

int ticketing_integration_get_notification_history(const char* ticket_id, char* history, int max_len) {
    if (!ticket_id || !history || max_len <= 0) return -1;
    
    // Simulate notification history retrieval
    snprintf(history, max_len, "Notification history for ticket %s", ticket_id);
    return 0;
}

/**
 * Internal Functions
 */
static void* ticket_processor_thread_function(void* arg) {
    while (g_module_state == TICKETING_MODULE_STATE_RUNNING) {
        ticketing_integration_process_queued_tickets();
        sleep(1);  // Process every second
    }
    
    return NULL;
}

static void* sla_monitor_thread_function(void* arg) {
    while (g_module_state == TICKETING_MODULE_STATE_RUNNING) {
        // Simulate SLA monitoring
        sleep(300);  // Check every 5 minutes
    }
    
    return NULL;
}

static void* workflow_processor_thread_function(void* arg) {
    while (g_module_state == TICKETING_MODULE_STATE_RUNNING) {
        // Simulate workflow processing
        sleep(60);  // Process every minute
    }
    
    return NULL;
}

static void* health_monitor_thread_function(void* arg) {
    while (g_module_state == TICKETING_MODULE_STATE_RUNNING) {
        ticketing_integration_check_health();
        sleep(g_module_config.health_check_interval);
    }
    
    return NULL;
}

static int create_ticket_internal(const Ticket* ticket, char* ticket_id) {
    if (!ticket || !ticket_id) return -1;
    
    int success_count = 0;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.enabled && 
            g_connections[i].state == TICKETING_STATE_CONNECTED) {
            
            pthread_mutex_unlock(&g_module_mutex);
            
            int result = -1;
            void* handle = NULL;
            
            switch (g_connections[i].config.platform) {
                case TICKETING_PLATFORM_SERVICENOW:
                    result = servicenow_connect(&g_connections[i].config, &handle);
                    if (result == 0) {
                        result = servicenow_create_ticket(handle, ticket, ticket_id);
                        servicenow_disconnect(handle);
                    }
                    break;
                    
                case TICKETING_PLATFORM_JIRA:
                    result = jira_connect(&g_connections[i].config, &handle);
                    if (result == 0) {
                        result = jira_create_ticket(handle, ticket, ticket_id);
                        jira_disconnect(handle);
                    }
                    break;
                    
                case TICKETING_PLATFORM_FRESHDESK:
                    result = freshdesk_connect(&g_connections[i].config, &handle);
                    if (result == 0) {
                        result = freshdesk_create_ticket(handle, ticket, ticket_id);
                        freshdesk_disconnect(handle);
                    }
                    break;
                    
                default:
                    continue;
            }
            
            pthread_mutex_lock(&g_module_mutex);
            update_connection_stats(g_connections[i].config.platform, (result == 0));
            
            if (result == 0) {
                success_count++;
                pthread_mutex_lock(&g_module_mutex);
                g_statistics.tickets_created++;
                pthread_mutex_unlock(&g_module_mutex);
                break;  // Success with first platform, stop trying others
            }
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    
    return (success_count > 0) ? 0 : -1;
}

static int update_ticket_internal(const char* ticket_id, const Ticket* ticket) {
    if (!ticket_id || !ticket) return -1;
    
    // For updates, we would need to route to the specific platform
    // based on ticket ID or original creation platform
    // For this demo, we'll simulate a successful update
    
    pthread_mutex_lock(&g_module_mutex);
    g_statistics.tickets_updated++;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

static void update_connection_stats(TicketingPlatformType platform, bool success) {
    for (int i = 0; i < MAX_TICKETING_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            
            if (success) {
                g_connections[i].tickets_created++;
            } else {
                g_connections[i].operations_failed++;
            }
            
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            break;
        }
    }
}

static const char* get_last_error(void) {
    static char last_error[512] = "No error";
    return last_error;
}

static void set_error_message(const char* message) {
    if (message) {
        strncpy(get_last_error(), message, sizeof(get_last_error()) - 1);
    }
}

static int calculate_sla_hours(TicketPriority priority) {
    switch (priority) {
        case TICKET_PRIORITY_URGENT: return 1;
        case TICKET_PRIORITY_CRITICAL: return 4;
        case TICKET_PRIORITY_HIGH: return 8;
        case TICKET_PRIORITY_MEDIUM: return 24;
        case TICKET_PRIORITY_LOW: return 72;
        default: return 24;
    }
}

static bool is_ticket_overdue(const Ticket* ticket) {
    if (!ticket || ticket->due_time == 0) return false;
    
    time_t now = time(NULL);
    return (now > ticket->due_time);
}
