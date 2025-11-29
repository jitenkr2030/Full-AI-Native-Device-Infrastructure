/**
 * @file siem_integration_module.c
 * @brief SIEM Integration Module Implementation
 * @version 1.0.0
 * @date 2025-11-29
 * @author MiniMax Agent
 * 
 * This module provides integration capabilities with popular SIEM platforms.
 */

#include "siem_integration_module.h"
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
static SIEMModuleState g_module_state = SIEM_MODULE_STATE_STOPPED;
static SIEMModuleConfig g_module_config;
static SIEMStatistics g_statistics;
static SIEMConnection g_connections[MAX_SIEM_PLATFORMS];
static EventQueue g_event_queue;
static pthread_t g_event_processor_thread;
static pthread_t g_health_monitor_thread;
static pthread_mutex_t g_module_mutex = PTHREAD_MUTEX_INITIALIZER;
static bool g_initialized = false;

// Forward declarations
static void* event_processor_thread_function(void* arg);
static void* health_monitor_thread_function(void* arg);
static int normalize_event_internal(const char* raw_event, int raw_event_len, NormalizedEvent* normalized);
static int forward_event_to_platforms(const NormalizedEvent* event);
static void update_connection_stats(SIEMPlatformType platform, bool success);
static const char* get_last_error(void);
static void set_error_message(const char* message);

/**
 * Module Lifecycle Functions
 */
int siem_integration_module_init(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (g_initialized) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    // Initialize default configuration
    memset(&g_module_config, 0, sizeof(g_module_config));
    g_module_config.enable_splunk = true;
    g_module_config.enable_elastic = true;
    g_module_config.enable_qradar = true;
    g_module_config.max_events_per_second = MAX_EVENTS_PER_SECOND;
    g_module_config.event_queue_size = MAX_EVENT_QUEUE_SIZE;
    g_module_config.enable_health_monitoring = true;
    g_module_config.health_check_interval = 30;
    g_module_config.enable_auto_reconnect = true;
    g_module_config.reconnect_interval = 60;
    g_module_config.enable_event_batching = true;
    g_module_config.batch_size = 100;
    g_module_config.enable_compression = false;
    
    // Initialize event queue
    memset(&g_event_queue, 0, sizeof(g_event_queue));
    pthread_mutex_init(&g_event_queue.queue_mutex, NULL);
    pthread_cond_init(&g_event_queue.queue_not_empty, NULL);
    
    // Initialize connections
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        memset(&g_connections[i], 0, sizeof(SIEMConnection));
        pthread_mutex_init(&g_connections[i].connection_mutex, NULL);
        g_connections[i].config.platform = i + 1;  // 1-based index
    }
    
    // Initialize statistics
    memset(&g_statistics, 0, sizeof(g_statistics));
    g_statistics.module_start_time = time(NULL);
    
    // Initialize curl
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    g_initialized = true;
    g_module_state = SIEM_MODULE_STATE_STOPPED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [SIEMIntegration] SIEM Integration Module initialized successfully\n");
    return 0;
}

int siem_integration_module_start(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (!g_initialized) {
        pthread_mutex_unlock(&g_module_mutex);
        return -1;
    }
    
    if (g_module_state == SIEM_MODULE_STATE_RUNNING) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    g_module_state = SIEM_MODULE_STATE_INITIALIZING;
    
    // Start event processor thread
    if (pthread_create(&g_event_processor_thread, NULL, event_processor_thread_function, NULL) != 0) {
        g_module_state = SIEM_MODULE_STATE_STOPPED;
        pthread_mutex_unlock(&g_module_mutex);
        return -1;
    }
    
    // Start health monitor thread
    if (g_module_config.enable_health_monitoring) {
        if (pthread_create(&g_health_monitor_thread, NULL, health_monitor_thread_function, NULL) != 0) {
            pthread_cancel(g_event_processor_thread);
            g_module_state = SIEM_MODULE_STATE_STOPPED;
            pthread_mutex_unlock(&g_module_mutex);
            return -1;
        }
    }
    
    g_module_state = SIEM_MODULE_STATE_RUNNING;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [SIEMIntegration] SIEM Integration Module started successfully\n");
    return 0;
}

int siem_integration_module_stop(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (g_module_state != SIEM_MODULE_STATE_RUNNING) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    g_module_state = SIEM_MODULE_STATE_STOPPING;
    
    // Cancel background threads
    pthread_cancel(g_event_processor_thread);
    if (g_module_config.enable_health_monitoring) {
        pthread_cancel(g_health_monitor_thread);
    }
    
    // Disconnect all SIEM platforms
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (g_connections[i].config.enabled) {
            siem_integration_disconnect_siem_platform(g_connections[i].config.platform);
        }
    }
    
    // Wait for threads to finish
    pthread_join(g_event_processor_thread, NULL);
    if (g_module_config.enable_health_monitoring) {
        pthread_join(g_health_monitor_thread, NULL);
    }
    
    g_module_state = SIEM_MODULE_STATE_STOPPED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [SIEMIntegration] SIEM Integration Module stopped\n");
    return 0;
}

int siem_integration_module_cleanup(void) {
    pthread_mutex_lock(&g_module_mutex);
    
    if (!g_initialized) {
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    }
    
    // Clean up connections
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        pthread_mutex_destroy(&g_connections[i].connection_mutex);
    }
    
    // Clean up queue
    pthread_mutex_destroy(&g_event_queue.queue_mutex);
    pthread_cond_destroy(&g_event_queue.queue_not_empty);
    
    // Clean up curl
    curl_global_cleanup();
    
    memset(&g_module_config, 0, sizeof(g_module_config));
    memset(&g_statistics, 0, sizeof(g_statistics));
    
    g_initialized = false;
    g_module_state = SIEM_MODULE_STATE_STOPPED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    printf("[INFO] [SIEMIntegration] SIEM Integration Module cleanup completed\n");
    return 0;
}

int siem_integration_module_get_state(SIEMModuleState* state) {
    if (!state) return -1;
    pthread_mutex_lock(&g_module_mutex);
    *state = g_module_state;
    pthread_mutex_unlock(&g_module_mutex);
    return 0;
}

const char* siem_integration_module_get_version(void) {
    static char version[64];
    snprintf(version, sizeof(version), "%d.%d.%d Build %s",
             SIEM_INTEGRATION_VERSION_MAJOR,
             SIEM_INTEGRATION_VERSION_MINOR,
             SIEM_INTEGRATION_VERSION_PATCH,
             SIEM_INTEGRATION_VERSION_BUILD);
    return version;
}

/**
 * Configuration Management Functions
 */
int siem_integration_set_config(const SIEMModuleConfig* config) {
    if (!config || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memcpy(&g_module_config, config, sizeof(SIEMModuleConfig));
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int siem_integration_get_config(SIEMModuleConfig* config) {
    if (!config || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memcpy(config, &g_module_config, sizeof(SIEMModuleConfig));
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int siem_integration_add_siem_platform(const SIEMConfig* config) {
    if (!config || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    // Find available slot
    int slot = -1;
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (!g_connections[i].config.enabled) {
            slot = i;
            break;
        }
    }
    
    if (slot == -1) {
        pthread_mutex_unlock(&g_module_mutex);
        return -1;  // No available slots
    }
    
    memcpy(&g_connections[slot].config, config, sizeof(SIEMConfig));
    g_connections[slot].state = SIEM_STATE_DISCONNECTED;
    
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int siem_integration_remove_siem_platform(SIEMPlatformType platform) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            // Disconnect if connected
            siem_integration_disconnect_siem_platform(platform);
            
            // Clear configuration
            memset(&g_connections[i].config, 0, sizeof(SIEMConfig));
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;  // Platform not found
}

int siem_integration_get_siem_configs(SIEMConfig* configs, int* count, int max_count) {
    if (!configs || !count || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    int found = 0;
    for (int i = 0; i < MAX_SIEM_PLATFORMS && found < max_count; i++) {
        if (g_connections[i].config.enabled) {
            memcpy(&configs[found], &g_connections[i].config, sizeof(SIEMConfig));
            found++;
        }
    }
    
    *count = found;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

/**
 * Event Processing Functions
 */
int siem_integration_normalize_event(const char* raw_event, int raw_event_len, NormalizedEvent* normalized) {
    if (!raw_event || !normalized || !g_initialized) return -1;
    
    return normalize_event_internal(raw_event, raw_event_len, normalized);
}

int siem_integration_process_event(const NormalizedEvent* event) {
    if (!event || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    g_statistics.events_received++;
    pthread_mutex_unlock(&g_module_mutex);
    
    // Normalize and forward
    return forward_event_to_platforms(event);
}

int siem_integration_process_event_async(const NormalizedEvent* event) {
    if (!event || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_event_queue.queue_mutex);
    
    if (g_event_queue.count >= MAX_EVENT_QUEUE_SIZE) {
        pthread_mutex_unlock(&g_event_queue.queue_mutex);
        return -1;  // Queue full
    }
    
    memcpy(&g_event_queue.events[g_event_queue.tail], event, sizeof(NormalizedEvent));
    g_event_queue.tail = (g_event_queue.tail + 1) % MAX_EVENT_QUEUE_SIZE;
    g_event_queue.count++;
    
    pthread_cond_signal(&g_event_queue.queue_not_empty);
    pthread_mutex_unlock(&g_event_queue.queue_mutex);
    
    return 0;
}

int siem_integration_get_event_queue_size(void) {
    int size = 0;
    pthread_mutex_lock(&g_event_queue.queue_mutex);
    size = g_event_queue.count;
    pthread_mutex_unlock(&g_event_queue.queue_mutex);
    return size;
}

int siem_integration_clear_event_queue(void) {
    pthread_mutex_lock(&g_event_queue.queue_mutex);
    g_event_queue.head = 0;
    g_event_queue.tail = 0;
    g_event_queue.count = 0;
    pthread_mutex_unlock(&g_event_queue.queue_mutex);
    return 0;
}

/**
 * Connection Management Functions
 */
int siem_integration_connect_siem_platform(SIEMPlatformType platform) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            g_connections[i].state = SIEM_STATE_CONNECTING;
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            
            // Simulate connection (would implement actual connection logic)
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            g_connections[i].state = SIEM_STATE_CONNECTED;
            g_connections[i].last_heartbeat = time(NULL);
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;
}

int siem_integration_disconnect_siem_platform(SIEMPlatformType platform) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            g_connections[i].state = SIEM_STATE_DISCONNECTED;
            pthread_mutex_unlock(&g_connections[i].connection_mutex);
            
            pthread_mutex_unlock(&g_module_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    return -1;
}

int siem_integration_get_connection_status(SIEMPlatformType platform, SIEMConnectionState* state) {
    if (!state || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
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

int siem_integration_test_connection(SIEMPlatformType platform, bool* connected) {
    if (!connected || !g_initialized) return -1;
    
    SIEMConnectionState state;
    if (siem_integration_get_connection_status(platform, &state) != 0) {
        return -1;
    }
    
    *connected = (state == SIEM_STATE_CONNECTED);
    return 0;
}

/**
 * Statistics and Monitoring Functions
 */
int siem_integration_get_statistics(SIEMStatistics* stats) {
    if (!stats || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memcpy(stats, &g_statistics, sizeof(SIEMStatistics));
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int siem_integration_get_health_status(SIEMHealthStatus* health) {
    if (!health || !g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    
    memset(health, 0, sizeof(SIEMHealthStatus));
    health->last_health_check = time(NULL);
    
    int active_count = 0;
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (g_connections[i].config.enabled) {
            if (g_connections[i].state == SIEM_STATE_CONNECTED) {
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

int siem_integration_reset_statistics(void) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    memset(&g_statistics, 0, sizeof(SIEMStatistics));
    g_statistics.module_start_time = time(NULL);
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int siem_integration_set_log_level(int level) {
    // Implementation would set logging level
    return 0;
}

/**
 * Platform-Specific Functions - Splunk
 */
int splunk_connect(const SIEMConfig* config, void** connection_handle) {
    if (!config || !connection_handle) return -1;
    
    // Simulate Splunk connection
    *connection_handle = malloc(sizeof(void*));
    if (*connection_handle) {
        return 0;
    }
    return -1;
}

int splunk_disconnect(void* connection_handle) {
    if (connection_handle) {
        free(connection_handle);
    }
    return 0;
}

int splunk_send_event(void* connection_handle, const NormalizedEvent* event) {
    if (!connection_handle || !event) return -1;
    
    // Simulate event sending to Splunk
    printf("[DEBUG] [SIEMIntegration] Sending event to Splunk: %s\n", event->event_id);
    return 0;
}

int splunk_authenticate(void* connection_handle) {
    if (!connection_handle) return -1;
    
    // Simulate Splunk authentication
    return 0;
}

/**
 * Platform-Specific Functions - Elastic
 */
int elastic_connect(const SIEMConfig* config, void** connection_handle) {
    if (!config || !connection_handle) return -1;
    
    // Simulate Elastic connection
    *connection_handle = malloc(sizeof(void*));
    if (*connection_handle) {
        return 0;
    }
    return -1;
}

int elastic_disconnect(void* connection_handle) {
    if (connection_handle) {
        free(connection_handle);
    }
    return 0;
}

int elastic_send_event(void* connection_handle, const NormalizedEvent* event) {
    if (!connection_handle || !event) return -1;
    
    // Simulate event sending to Elastic
    printf("[DEBUG] [SIEMIntegration] Sending event to Elastic: %s\n", event->event_id);
    return 0;
}

int elastic_authenticate(void* connection_handle) {
    if (!connection_handle) return -1;
    
    // Simulate Elastic authentication
    return 0;
}

/**
 * Platform-Specific Functions - QRadar
 */
int qradar_connect(const SIEMConfig* config, void** connection_handle) {
    if (!config || !connection_handle) return -1;
    
    // Simulate QRadar connection
    *connection_handle = malloc(sizeof(void*));
    if (*connection_handle) {
        return 0;
    }
    return -1;
}

int qradar_disconnect(void* connection_handle) {
    if (connection_handle) {
        free(connection_handle);
    }
    return 0;
}

int qradar_send_event(void* connection_handle, const NormalizedEvent* event) {
    if (!connection_handle || !event) return -1;
    
    // Simulate event sending to QRadar
    printf("[DEBUG] [SIEMIntegration] Sending event to QRadar: %s\n", event->event_id);
    return 0;
}

int qradar_authenticate(void* connection_handle) {
    if (!connection_handle) return -1;
    
    // Simulate QRadar authentication
    return 0;
}

/**
 * Utility Functions
 */
const char* siem_platform_type_to_string(SIEMPlatformType platform) {
    switch (platform) {
        case SIEM_PLATFORM_SPLUNK: return "Splunk";
        case SIEM_PLATFORM_ELASTIC: return "Elastic Security";
        case SIEM_PLATFORM_QRADAR: return "IBM QRadar";
        default: return "Unknown";
    }
}

SIEMPlatformType siem_string_to_platform_type(const char* platform_str) {
    if (!platform_str) return SIEM_PLATFORM_NONE;
    
    if (strcasecmp(platform_str, "splunk") == 0) return SIEM_PLATFORM_SPLUNK;
    if (strcasecmp(platform_str, "elastic") == 0) return SIEM_PLATFORM_ELASTIC;
    if (strcasecmp(platform_str, "qradar") == 0) return SIEM_PLATFORM_QRADAR;
    
    return SIEM_PLATFORM_NONE;
}

const char* siem_connection_state_to_string(SIEMConnectionState state) {
    switch (state) {
        case SIEM_STATE_DISCONNECTED: return "Disconnected";
        case SIEM_STATE_CONNECTING: return "Connecting";
        case SIEM_STATE_CONNECTED: return "Connected";
        case SIEM_STATE_AUTHENTICATING: return "Authenticating";
        case SIEM_STATE_AUTHENTICATED: return "Authenticated";
        case SIEM_STATE_ERROR: return "Error";
        case SIEM_STATE_RECONNECTING: return "Reconnecting";
        default: return "Unknown";
    }
}

const char* siem_severity_to_string(SIEMSeverityLevel severity) {
    switch (severity) {
        case SIEM_SEVERITY_UNKNOWN: return "Unknown";
        case SIEM_SEVERITY_LOW: return "Low";
        case SIEM_SEVERITY_MEDIUM: return "Medium";
        case SIEM_SEVERITY_HIGH: return "High";
        case SIEM_SEVERITY_CRITICAL: return "Critical";
        default: return "Unknown";
    }
}

SIEMSeverityLevel siem_string_to_severity(const char* severity_str) {
    if (!severity_str) return SIEM_SEVERITY_UNKNOWN;
    
    if (strcasecmp(severity_str, "low") == 0) return SIEM_SEVERITY_LOW;
    if (strcasecmp(severity_str, "medium") == 0) return SIEM_SEVERITY_MEDIUM;
    if (strcasecmp(severity_str, "high") == 0) return SIEM_SEVERITY_HIGH;
    if (strcasecmp(severity_str, "critical") == 0) return SIEM_SEVERITY_CRITICAL;
    
    return SIEM_SEVERITY_UNKNOWN;
}

const char* siem_get_error_message(int error_code) {
    static char error_msg[512];
    snprintf(error_msg, sizeof(error_msg), "Error code: %d", error_code);
    return error_msg;
}

/**
 * Health Monitoring Functions
 */
int siem_integration_check_health(void) {
    if (!g_initialized) return -1;
    
    SIEMHealthStatus health;
    return siem_integration_get_health_status(&health);
}

int siem_integration_enable_health_monitoring(bool enable) {
    if (!g_initialized) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    g_module_config.enable_health_monitoring = enable;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

int siem_integration_set_health_check_interval(int interval_seconds) {
    if (!g_initialized || interval_seconds <= 0) return -1;
    
    pthread_mutex_lock(&g_module_mutex);
    g_module_config.health_check_interval = interval_seconds;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

/**
 * Internal Functions
 */
static void* event_processor_thread_function(void* arg) {
    while (g_module_state == SIEM_MODULE_STATE_RUNNING) {
        pthread_mutex_lock(&g_event_queue.queue_mutex);
        
        while (g_event_queue.count == 0 && g_module_state == SIEM_MODULE_STATE_RUNNING) {
            pthread_cond_wait(&g_event_queue.queue_not_empty, &g_event_queue.queue_mutex);
        }
        
        if (g_event_queue.count > 0) {
            NormalizedEvent event;
            memcpy(&event, &g_event_queue.events[g_event_queue.head], sizeof(NormalizedEvent));
            g_event_queue.head = (g_event_queue.head + 1) % MAX_EVENT_QUEUE_SIZE;
            g_event_queue.count--;
            
            pthread_mutex_unlock(&g_event_queue.queue_mutex);
            
            // Process the event
            forward_event_to_platforms(&event);
        } else {
            pthread_mutex_unlock(&g_event_queue.queue_mutex);
        }
    }
    
    return NULL;
}

static void* health_monitor_thread_function(void* arg) {
    while (g_module_state == SIEM_MODULE_STATE_RUNNING) {
        siem_integration_check_health();
        sleep(g_module_config.health_check_interval);
    }
    
    return NULL;
}

static int normalize_event_internal(const char* raw_event, int raw_event_len, NormalizedEvent* normalized) {
    if (!raw_event || !normalized) return -1;
    
    memset(normalized, 0, sizeof(NormalizedEvent));
    
    // Generate event ID
    snprintf(normalized->event_id, sizeof(normalized->event_id), "EVT_%llu", (unsigned long long)time(NULL));
    
    // Set timestamp
    normalized->timestamp = time(NULL) * 1000;  // milliseconds
    
    // Parse basic fields from raw event (simplified parsing)
    // In a real implementation, this would parse JSON, XML, or other formats
    snprintf(normalized->hostname, sizeof(normalized->hostname), "localhost");
    snprintf(normalized->action, sizeof(normalized->action), "unknown");
    snprintf(normalized->severity, sizeof(normalized->severity), "medium");
    snprintf(normalized->message, sizeof(normalized->message), "%.*s", raw_event_len, raw_event);
    
    pthread_mutex_lock(&g_module_mutex);
    g_statistics.events_normalized++;
    pthread_mutex_unlock(&g_module_mutex);
    
    return 0;
}

static int forward_event_to_platforms(const NormalizedEvent* event) {
    if (!event) return -1;
    
    int success_count = 0;
    
    pthread_mutex_lock(&g_module_mutex);
    
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (g_connections[i].config.enabled && 
            g_connections[i].state == SIEM_STATE_CONNECTED) {
            
            pthread_mutex_unlock(&g_module_mutex);
            
            int result = -1;
            void* handle = NULL;
            
            switch (g_connections[i].config.platform) {
                case SIEM_PLATFORM_SPLUNK:
                    result = splunk_connect(&g_connections[i].config, &handle);
                    if (result == 0) {
                        result = splunk_send_event(handle, event);
                        splunk_disconnect(handle);
                    }
                    break;
                    
                case SIEM_PLATFORM_ELASTIC:
                    result = elastic_connect(&g_connections[i].config, &handle);
                    if (result == 0) {
                        result = elastic_send_event(handle, event);
                        elastic_disconnect(handle);
                    }
                    break;
                    
                case SIEM_PLATFORM_QRADAR:
                    result = qradar_connect(&g_connections[i].config, &handle);
                    if (result == 0) {
                        result = qradar_send_event(handle, event);
                        qradar_disconnect(handle);
                    }
                    break;
                    
                default:
                    continue;
            }
            
            pthread_mutex_lock(&g_module_mutex);
            update_connection_stats(g_connections[i].config.platform, (result == 0));
            
            if (result == 0) {
                success_count++;
            }
        }
    }
    
    pthread_mutex_unlock(&g_module_mutex);
    
    if (success_count > 0) {
        pthread_mutex_lock(&g_module_mutex);
        g_statistics.events_forwarded++;
        pthread_mutex_unlock(&g_module_mutex);
        return 0;
    } else {
        pthread_mutex_lock(&g_module_mutex);
        g_statistics.events_failed++;
        pthread_mutex_unlock(&g_module_mutex);
        return -1;
    }
}

static void update_connection_stats(SIEMPlatformType platform, bool success) {
    for (int i = 0; i < MAX_SIEM_PLATFORMS; i++) {
        if (g_connections[i].config.platform == platform) {
            pthread_mutex_lock(&g_connections[i].connection_mutex);
            
            if (success) {
                g_connections[i].events_successful++;
            } else {
                g_connections[i].events_failed++;
            }
            
            g_connections[i].events_sent++;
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
