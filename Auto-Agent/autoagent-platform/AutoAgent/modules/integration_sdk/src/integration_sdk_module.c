/*
Copyright 2006 - 2025 AutoAgent Development Team

AutoAgent - Integration SDK Module Implementation
Version: 1.0.0
*/

#include "../include/integration_sdk_module.h"
#include <sys/stat.h>
#include <errno.h>
#include <signal.h>

// Global Variables
static pthread_mutex_t g_plugins_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_events_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_config_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_stats_mutex = PTHREAD_MUTEX_INITIALIZER;

static IntegrationSDKState g_module_state = INTEGRATION_SDK_STATE_STOPPED;
static int g_initialized = 0;

// Plugin management
static PluginRegistration g_plugins[MAX_PLUGINS];
static unsigned int g_plugin_count = 0;
static void* g_plugin_handles[MAX_PLUGINS];

// Event system
static PluginEvent g_event_queue[MAX_PLUGIN_EVENTS];
static unsigned int g_event_queue_head = 0;
static unsigned int g_event_queue_tail = 0;
static unsigned int g_event_queue_size = 0;

static EventSubscription g_event_subscriptions[MAX_EVENT_SUBSCRIBERS];
static unsigned int g_subscription_count = 0;

// Statistics
static SDKStatistics g_sdk_stats = {0};
static unsigned long g_start_time = 0;

// Background threads
static pthread_t g_event_processor_thread;
static pthread_t g_plugin_monitor_thread;
static pthread_t g_auto_save_thread;
static int g_threads_running = 0;

// Configuration
static IntegrationSDKConfig g_sdk_config = {
    .max_plugins = MAX_PLUGINS,
    .max_events_per_second = 1000,
    .auto_load_enabled = 1,
    .event_logging_enabled = 1,
    .plugin_directory = "./plugins",
    .config_directory = "./plugin_configs"
};

// Forward declarations for thread functions
static void* integration_sdk_event_processor_thread(void* arg);
static void* integration_sdk_plugin_monitor_thread(void* arg);
static void* integration_sdk_auto_save_thread(void* arg);

// Utility Functions
static void integration_sdk_generate_event_id(char* event_id, size_t size) {
    unsigned char hash[16]; // Use simple hash instead of MD5
    time_t now = time(NULL);
    char timestamp[64];
    snprintf(timestamp, sizeof(timestamp), "%ld", now);
    
    // Simple hash function
    unsigned long hash_val = 0;
    for (size_t i = 0; i < strlen(timestamp); i++) {
        hash_val = hash_val * 31 + timestamp[i];
    }
    
    snprintf(event_id, size, "evt_%08lx_%ld", hash_val, now);
}

static int integration_sdk_validate_plugin_functions(void* handle) {
    // Check for required functions
    void* init = dlsym(handle, "plugin_init");
    void* start = dlsym(handle, "plugin_start");
    void* stop = dlsym(handle, "plugin_stop");
    void* cleanup = dlsym(handle, "plugin_cleanup");
    
    if (!init || !start || !stop || !cleanup) {
        return 0;
    }
    
    return 1;
}

static PluginRegistration* integration_sdk_find_plugin(const char* plugin_name) {
    for (unsigned int i = 0; i < g_plugin_count; i++) {
        if (strcmp(g_plugins[i].name, plugin_name) == 0) {
            return &g_plugins[i];
        }
    }
    return NULL;
}

static int integration_sdk_enqueue_event(const PluginEvent* event) {
    pthread_mutex_lock(&g_events_mutex);
    
    if (g_event_queue_size >= MAX_PLUGIN_EVENTS) {
        pthread_mutex_unlock(&g_events_mutex);
        return -1; // Queue full
    }
    
    g_event_queue[g_event_queue_tail] = *event;
    g_event_queue_tail = (g_event_queue_tail + 1) % MAX_PLUGIN_EVENTS;
    g_event_queue_size++;
    
    pthread_mutex_unlock(&g_events_mutex);
    return 0;
}

static int integration_sdk_dequeue_event(PluginEvent* event) {
    pthread_mutex_lock(&g_events_mutex);
    
    if (g_event_queue_size == 0) {
        pthread_mutex_unlock(&g_events_mutex);
        return -1; // Queue empty
    }
    
    *event = g_event_queue[g_event_queue_head];
    g_event_queue_head = (g_event_queue_head + 1) % MAX_PLUGIN_EVENTS;
    g_event_queue_size--;
    
    pthread_mutex_unlock(&g_events_mutex);
    return 0;
}

// Module Lifecycle Functions
int integration_sdk_module_init(void) {
    INTEGRATION_SDK_LOG_INFO("Initializing Integration SDK Module v%s", INTEGRATION_SDK_VERSION);
    
    g_module_state = INTEGRATION_SDK_STATE_INITIALIZING;
    g_start_time = time(NULL);
    
    // Initialize data structures
    memset(g_plugins, 0, sizeof(g_plugins));
    memset(g_plugin_handles, 0, sizeof(g_plugin_handles));
    memset(g_event_queue, 0, sizeof(g_event_queue));
    memset(g_event_subscriptions, 0, sizeof(g_event_subscriptions));
    
    g_plugin_count = 0;
    g_event_queue_head = 0;
    g_event_queue_tail = 0;
    g_event_queue_size = 0;
    g_subscription_count = 0;
    
    // Initialize directories
    mkdir(g_sdk_config.plugin_directory, 0755);
    mkdir(g_sdk_config.config_directory, 0755);
    
    g_initialized = 1;
    g_module_state = INTEGRATION_SDK_STATE_RUNNING;
    
    INTEGRATION_SDK_LOG_INFO("Integration SDK Module initialized successfully");
    return 0;
}

int integration_sdk_module_start(void) {
    INTEGRATION_SDK_LOG_INFO("Starting Integration SDK Module");
    
    if (!g_initialized) {
        return -1;
    }
    
    g_threads_running = 1;
    
    // Start background threads
    pthread_create(&g_event_processor_thread, NULL, integration_sdk_event_processor_thread, NULL);
    pthread_create(&g_plugin_monitor_thread, NULL, integration_sdk_plugin_monitor_thread, NULL);
    pthread_create(&g_auto_save_thread, NULL, integration_sdk_auto_save_thread, NULL);
    
    // Auto-load plugins if enabled
    if (g_sdk_config.auto_load_enabled) {
        integration_sdk_auto_load_plugins();
    }
    
    g_module_state = INTEGRATION_SDK_STATE_RUNNING;
    
    INTEGRATION_SDK_LOG_INFO("Integration SDK Module started successfully");
    return 0;
}

int integration_sdk_module_stop(void) {
    INTEGRATION_SDK_LOG_INFO("Stopping Integration SDK Module");
    
    g_module_state = INTEGRATION_SDK_STATE_STOPPING;
    g_threads_running = 0;
    
    // Stop all plugins
    for (unsigned int i = 0; i < g_plugin_count; i++) {
        if (g_plugins[i].state == PLUGIN_STATE_RUNNING) {
            integration_sdk_stop_plugin(g_plugins[i].name);
        }
    }
    
    // Wait for threads to finish
    pthread_join(g_event_processor_thread, NULL);
    pthread_join(g_plugin_monitor_thread, NULL);
    pthread_join(g_auto_save_thread, NULL);
    
    g_module_state = INTEGRATION_SDK_STATE_STOPPED;
    
    INTEGRATION_SDK_LOG_INFO("Integration SDK Module stopped");
    return 0;
}

int integration_sdk_module_cleanup(void) {
    INTEGRATION_SDK_LOG_INFO("Cleaning up Integration SDK Module");
    
    // Unload all plugins
    for (unsigned int i = 0; i < g_plugin_count; i++) {
        integration_sdk_unload_plugin(g_plugins[i].name);
    }
    
    // Cleanup mutexes
    pthread_mutex_destroy(&g_plugins_mutex);
    pthread_mutex_destroy(&g_events_mutex);
    pthread_mutex_destroy(&g_config_mutex);
    pthread_mutex_destroy(&g_stats_mutex);
    
    g_initialized = 0;
    g_module_state = INTEGRATION_SDK_STATE_STOPPED;
    
    INTEGRATION_SDK_LOG_INFO("Integration SDK Module cleanup completed");
    return 0;
}

int integration_sdk_module_get_state(IntegrationSDKState* state) {
    if (!state) return -1;
    *state = g_module_state;
    return 0;
}

int integration_sdk_module_get_version(char* version, size_t version_size) {
    if (!version || version_size == 0) return -1;
    snprintf(version, version_size, "%s Build %s", INTEGRATION_SDK_VERSION, INTEGRATION_SDK_BUILD);
    return 0;
}

// Plugin Management Functions
int integration_sdk_load_plugin(const char* plugin_path, PluginLoadResult* result) {
    if (!plugin_path || !result) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    
    if (g_plugin_count >= (unsigned int)g_sdk_config.max_plugins) {
        pthread_mutex_unlock(&g_plugins_mutex);
        snprintf(result->error_message, sizeof(result->error_message), 
                "Maximum plugin limit reached (%d)", g_sdk_config.max_plugins);
        result->success = 0;
        return -1;
    }
    
    // Load shared library
    void* handle = dlopen(plugin_path, RTLD_NOW | RTLD_GLOBAL);
    if (!handle) {
        pthread_mutex_unlock(&g_plugins_mutex);
        snprintf(result->error_message, sizeof(result->error_message), 
                "Failed to load library: %s", dlerror());
        result->success = 0;
        return -1;
    }
    
    // Validate required functions
    if (!integration_sdk_validate_plugin_functions(handle)) {
        dlclose(handle);
        pthread_mutex_unlock(&g_plugins_mutex);
        snprintf(result->error_message, sizeof(result->error_message), 
                "Plugin missing required functions");
        result->success = 0;
        return -1;
    }
    
    // Get function pointers
    PluginInitFunc init_func = (PluginInitFunc)dlsym(handle, "plugin_init");
    PluginStartFunc start_func = (PluginStartFunc)dlsym(handle, "plugin_start");
    PluginStopFunc stop_func = (PluginStopFunc)dlsym(handle, "plugin_stop");
    PluginCleanupFunc cleanup_func = (PluginCleanupFunc)dlsym(handle, "plugin_cleanup");
    PluginHandleEventFunc handle_event_func = (PluginHandleEventFunc)dlsym(handle, "plugin_handle_event");
    PluginGetNameFunc get_name_func = (PluginGetNameFunc)dlsym(handle, "plugin_get_name");
    PluginGetVersionFunc get_version_func = (PluginGetVersionFunc)dlsym(handle, "plugin_get_version");
    PluginGetDescriptionFunc get_description_func = (PluginGetDescriptionFunc)dlsym(handle, "plugin_get_description");
    
    // Initialize plugin
    void* plugin_instance = init_func();
    if (!plugin_instance) {
        dlclose(handle);
        pthread_mutex_unlock(&g_plugins_mutex);
        snprintf(result->error_message, sizeof(result->error_message), 
                "Plugin initialization failed");
        result->success = 0;
        return -1;
    }
    
    // Get plugin info
    PluginRegistration* plugin = &g_plugins[g_plugin_count];
    memset(plugin, 0, sizeof(PluginRegistration));
    
    strncpy(plugin->path, plugin_path, sizeof(plugin->path) - 1);
    plugin->load_time = time(NULL);
    plugin->last_active = plugin->load_time;
    plugin->state = PLUGIN_STATE_LOADED;
    plugin->auto_start = 1;
    plugin->enabled = 1;
    plugin->priority = PLUGIN_PRIORITY_NORMAL;
    
    // Get plugin metadata
    if (get_name_func) {
        strncpy(plugin->name, get_name_func(plugin_instance), sizeof(plugin->name) - 1);
    }
    if (get_version_func) {
        strncpy(plugin->version, get_version_func(plugin_instance), sizeof(plugin->version) - 1);
    }
    if (get_description_func) {
        strncpy(plugin->description, get_description_func(plugin_instance), sizeof(plugin->description) - 1);
    }
    
    g_plugin_handles[g_plugin_count] = handle;
    g_plugin_count++;
    
    // Auto-start if enabled
    if (plugin->auto_start && plugin->enabled) {
        integration_sdk_start_plugin(plugin->name);
    }
    
    // Publish plugin loaded event
    PluginEvent event;
    event.type = EVENT_PLUGIN_LOADED;
    strncpy(event.source_plugin, "integration_sdk", sizeof(event.source_plugin) - 1);
    event.data = plugin;
    event.data_size = sizeof(PluginRegistration);
    event.timestamp = time(NULL);
    integration_sdk_generate_event_id(event.event_id, sizeof(event.event_id));
    
    integration_sdk_enqueue_event(&event);
    
    result->success = 1;
    result->plugin = plugin;
    result->library_handle = handle;
    snprintf(result->error_message, sizeof(result->error_message), "Plugin loaded successfully");
    
    pthread_mutex_unlock(&g_plugins_mutex);
    
    INTEGRATION_SDK_LOG_INFO("Plugin loaded: %s v%s", plugin->name, plugin->version);
    return 0;
}

int integration_sdk_unload_plugin(const char* plugin_name) {
    if (!plugin_name) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (!plugin) {
        pthread_mutex_unlock(&g_plugins_mutex);
        return -1;
    }
    
    // Stop plugin if running
    if (plugin->state == PLUGIN_STATE_RUNNING) {
        integration_sdk_stop_plugin(plugin_name);
    }
    
    // Cleanup plugin
    PluginCleanupFunc cleanup_func = (PluginCleanupFunc)dlsym(g_plugin_handles[0], "plugin_cleanup");
    if (cleanup_func && plugin->plugin_instance) {
        cleanup_func(plugin->plugin_instance);
    }
    
    // Close library handle
    for (unsigned int i = 0; i < g_plugin_count; i++) {
        if (g_plugin_handles[i]) {
            dlclose(g_plugin_handles[i]);
            g_plugin_handles[i] = NULL;
            break;
        }
    }
    
    // Publish plugin unloaded event
    PluginEvent event;
    event.type = EVENT_PLUGIN_UNLOADED;
    strncpy(event.source_plugin, "integration_sdk", sizeof(event.source_plugin) - 1);
    event.data = plugin;
    event.data_size = sizeof(PluginRegistration);
    event.timestamp = time(NULL);
    integration_sdk_generate_event_id(event.event_id, sizeof(event.event_id));
    
    integration_sdk_enqueue_event(&event);
    
    // Remove from plugin list (simple approach - just clear the entry)
    memset(plugin, 0, sizeof(PluginRegistration));
    plugin->state = PLUGIN_STATE_UNLOADED;
    
    pthread_mutex_unlock(&g_plugins_mutex);
    
    INTEGRATION_SDK_LOG_INFO("Plugin unloaded: %s", plugin_name);
    return 0;
}

int integration_sdk_start_plugin(const char* plugin_name) {
    if (!plugin_name) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (!plugin) {
        pthread_mutex_unlock(&g_plugins_mutex);
        return -1;
    }
    
    if (plugin->state == PLUGIN_STATE_RUNNING) {
        pthread_mutex_unlock(&g_plugins_mutex);
        return 0; // Already running
    }
    
    plugin->state = PLUGIN_STATE_INITIALIZING;
    
    // Get start function from plugin
    PluginStartFunc start_func = (PluginStartFunc)dlsym(g_plugin_handles[0], "plugin_start");
    if (!start_func) {
        pthread_mutex_unlock(&g_plugins_mutex);
        return -1;
    }
    
    int result = start_func(plugin->plugin_instance);
    if (result == 0) {
        plugin->state = PLUGIN_STATE_RUNNING;
        plugin->last_active = time(NULL);
        INTEGRATION_SDK_LOG_INFO("Plugin started: %s", plugin_name);
    } else {
        plugin->state = PLUGIN_STATE_ERROR;
        INTEGRATION_SDK_LOG_ERROR("Failed to start plugin: %s", plugin_name);
    }
    
    pthread_mutex_unlock(&g_plugins_mutex);
    return result;
}

int integration_sdk_stop_plugin(const char* plugin_name) {
    if (!plugin_name) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (!plugin) {
        pthread_mutex_unlock(&g_plugins_mutex);
        return -1;
    }
    
    if (plugin->state != PLUGIN_STATE_RUNNING) {
        pthread_mutex_unlock(&g_plugins_mutex);
        return 0; // Not running
    }
    
    plugin->state = PLUGIN_STATE_STOPPING;
    
    // Get stop function from plugin
    PluginStopFunc stop_func = (PluginStopFunc)dlsym(g_plugin_handles[0], "plugin_stop");
    if (!stop_func) {
        pthread_mutex_unlock(&g_plugins_mutex);
        return -1;
    }
    
    int result = stop_func(plugin->plugin_instance);
    if (result == 0) {
        plugin->state = PLUGIN_STATE_STOPPED;
        INTEGRATION_SDK_LOG_INFO("Plugin stopped: %s", plugin_name);
    } else {
        plugin->state = PLUGIN_STATE_ERROR;
        INTEGRATION_SDK_LOG_ERROR("Failed to stop plugin: %s", plugin_name);
    }
    
    pthread_mutex_unlock(&g_plugins_mutex);
    return result;
}

// Event System Functions
int integration_sdk_subscribe_event(const char* plugin_name, EventType event_type,
                                   PluginHandleEventFunc callback, void* user_data) {
    if (!plugin_name || !callback) return -1;
    
    pthread_mutex_lock(&g_events_mutex);
    
    if (g_subscription_count >= MAX_EVENT_SUBSCRIBERS) {
        pthread_mutex_unlock(&g_events_mutex);
        return -1;
    }
    
    EventSubscription* subscription = &g_event_subscriptions[g_subscription_count];
    strncpy(subscription->plugin_name, plugin_name, sizeof(subscription->plugin_name) - 1);
    subscription->event_type = event_type;
    subscription->callback_func = callback;
    subscription->user_data = user_data;
    subscription->subscription_time = time(NULL);
    subscription->active = 1;
    
    g_subscription_count++;
    
    pthread_mutex_unlock(&g_events_mutex);
    
    INTEGRATION_SDK_LOG_INFO("Plugin %s subscribed to event type %d", plugin_name, event_type);
    return 0;
}

int integration_sdk_publish_event(EventType event_type, const char* source_plugin,
                                 void* data, size_t data_size) {
    PluginEvent event;
    event.type = event_type;
    if (source_plugin) {
        strncpy(event.source_plugin, source_plugin, sizeof(event.source_plugin) - 1);
    } else {
        strncpy(event.source_plugin, "unknown", sizeof(event.source_plugin) - 1);
    }
    
    // Copy data if provided
    if (data && data_size > 0) {
        event.data = malloc(data_size);
        if (event.data) {
            memcpy(event.data, data, data_size);
            event.data_size = data_size;
        } else {
            event.data = NULL;
            event.data_size = 0;
        }
    } else {
        event.data = NULL;
        event.data_size = 0;
    }
    
    event.timestamp = time(NULL);
    integration_sdk_generate_event_id(event.event_id, sizeof(event.event_id));
    
    int result = integration_sdk_enqueue_event(&event);
    
    // Free allocated data if queue is full
    if (result != 0 && event.data) {
        free(event.data);
    }
    
    return result;
}

// Background Thread Functions
static void* integration_sdk_event_processor_thread(void* arg) {
    (void)arg; // Suppress unused parameter warning
    
    while (g_threads_running) {
        PluginEvent event;
        if (integration_sdk_dequeue_event(&event) == 0) {
            // Process event for all subscribed plugins
            pthread_mutex_lock(&g_events_mutex);
            
            for (unsigned int i = 0; i < g_subscription_count; i++) {
                EventSubscription* subscription = &g_event_subscriptions[i];
                if (subscription->active && subscription->event_type == event.type) {
                    if (subscription->callback_func) {
                        // Find plugin instance
                        PluginRegistration* plugin = integration_sdk_find_plugin(subscription->plugin_name);
                        if (plugin && plugin->plugin_instance) {
                            ((PluginHandleEventFunc)subscription->callback_func)(plugin->plugin_instance, event.type, event.data);
                        }
                    }
                }
            }
            
            pthread_mutex_unlock(&g_events_mutex);
            
            // Free event data
            if (event.data) {
                free(event.data);
            }
        }
        
        usleep(1000); // 1ms sleep
    }
    
    return NULL;
}

static void* integration_sdk_plugin_monitor_thread(void* arg) {
    (void)arg; // Suppress unused parameter warning
    
    while (g_threads_running) {
        pthread_mutex_lock(&g_plugins_mutex);
        
        // Check plugin health
        for (unsigned int i = 0; i < g_plugin_count; i++) {
            PluginRegistration* plugin = &g_plugins[i];
            if (plugin->state == PLUGIN_STATE_ERROR) {
                // Try to restart plugin
                INTEGRATION_SDK_LOG_INFO("Attempting to restart failed plugin: %s", plugin->name);
                integration_sdk_restart_plugin(plugin->name);
            }
        }
        
        pthread_mutex_unlock(&g_plugins_mutex);
        
        sleep(30); // Check every 30 seconds
    }
    
    return NULL;
}

static void* integration_sdk_auto_save_thread(void* arg) {
    (void)arg; // Suppress unused parameter warning
    
    while (g_threads_running) {
        // Auto-save plugin configurations
        pthread_mutex_lock(&g_plugins_mutex);
        
        for (unsigned int i = 0; i < g_plugin_count; i++) {
            PluginRegistration* plugin = &g_plugins[i];
            if (plugin->load_time > 0) {
                // Save configuration periodically
                char config_path[MAX_PLUGIN_PATH];
                snprintf(config_path, sizeof(config_path), "%s/%s.conf", 
                        g_sdk_config.config_directory, plugin->name);
                
                FILE* f = fopen(config_path, "w");
                if (f) {
                    fprintf(f, "name=%s\n", plugin->name);
                    fprintf(f, "version=%s\n", plugin->version);
                    fprintf(f, "enabled=%d\n", plugin->enabled);
                    fprintf(f, "auto_start=%d\n", plugin->auto_start);
                    fprintf(f, "priority=%d\n", plugin->priority);
                    fprintf(f, "last_active=%ld\n", plugin->last_active);
                    fclose(f);
                }
            }
        }
        
        pthread_mutex_unlock(&g_plugins_mutex);
        
        sleep(300); // Save every 5 minutes
    }
    
    return NULL;
}

// Additional stub implementations for the rest of the API
int integration_sdk_restart_plugin(const char* plugin_name) {
    if (!plugin_name) return -1;
    
    integration_sdk_stop_plugin(plugin_name);
    sleep(1); // Brief pause
    return integration_sdk_start_plugin(plugin_name);
}

int integration_sdk_get_plugin_info(const char* plugin_name, PluginRegistration* info) {
    if (!plugin_name || !info) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (plugin) {
        memcpy(info, plugin, sizeof(PluginRegistration));
        pthread_mutex_unlock(&g_plugins_mutex);
        return 0;
    }
    
    pthread_mutex_unlock(&g_plugins_mutex);
    return -1;
}

int integration_sdk_list_plugins(PluginRegistration* plugins, int* count) {
    if (!plugins || !count) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    
    int copy_count = (g_plugin_count < (unsigned int)*count) ? g_plugin_count : *count;
    memcpy(plugins, g_plugins, copy_count * sizeof(PluginRegistration));
    *count = g_plugin_count;
    
    pthread_mutex_unlock(&g_plugins_mutex);
    return 0;
}

int integration_sdk_is_plugin_loaded(const char* plugin_name) {
    if (!plugin_name) return 0;
    
    pthread_mutex_lock(&g_plugins_mutex);
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    int result = (plugin != NULL) ? 1 : 0;
    pthread_mutex_unlock(&g_plugins_mutex);
    
    return result;
}

int integration_sdk_get_plugin_count(void) {
    pthread_mutex_lock(&g_plugins_mutex);
    int count = g_plugin_count;
    pthread_mutex_unlock(&g_plugins_mutex);
    return count;
}

int integration_sdk_auto_load_plugins(void) {
    return integration_sdk_auto_load_from_directory(g_sdk_config.plugin_directory);
}

int integration_sdk_auto_load_from_directory(const char* directory) {
    if (!directory) return -1;
    
    DIR* dir = opendir(directory);
    if (!dir) return -1;
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".so") || strstr(entry->d_name, ".dll")) {
            char plugin_path[MAX_PLUGIN_PATH];
            snprintf(plugin_path, sizeof(plugin_path), "%s/%s", directory, entry->d_name);
            
            PluginLoadResult result;
            integration_sdk_load_plugin(plugin_path, &result);
        }
    }
    
    closedir(dir);
    return 0;
}

// Additional stub functions for complete API
int integration_sdk_enable_plugin(const char* plugin_name) {
    if (!plugin_name) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (plugin) {
        plugin->enabled = 1;
        pthread_mutex_unlock(&g_plugins_mutex);
        return 0;
    }
    pthread_mutex_unlock(&g_plugins_mutex);
    return -1;
}

int integration_sdk_disable_plugin(const char* plugin_name) {
    if (!plugin_name) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (plugin) {
        plugin->enabled = 0;
        integration_sdk_stop_plugin(plugin_name);
        pthread_mutex_unlock(&g_plugins_mutex);
        return 0;
    }
    pthread_mutex_unlock(&g_plugins_mutex);
    return -1;
}

int integration_sdk_set_plugin_priority(const char* plugin_name, PluginPriority priority) {
    if (!plugin_name) return -1;
    
    pthread_mutex_lock(&g_plugins_mutex);
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (plugin) {
        plugin->priority = priority;
        pthread_mutex_unlock(&g_plugins_mutex);
        return 0;
    }
    pthread_mutex_unlock(&g_plugins_mutex);
    return -1;
}

int integration_sdk_get_sdk_statistics(SDKStatistics* stats) {
    if (!stats) return -1;
    
    pthread_mutex_lock(&g_stats_mutex);
    *stats = g_sdk_stats;
    stats->total_execution_time = (time(NULL) - g_start_time) * 1000;
    pthread_mutex_unlock(&g_stats_mutex);
    
    return 0;
}

int integration_sdk_get_plugin_statistics(const char* plugin_name, PluginStatistics* stats) {
    if (!plugin_name || !stats) return -1;
    
    memset(stats, 0, sizeof(PluginStatistics));
    
    pthread_mutex_lock(&g_plugins_mutex);
    PluginRegistration* plugin = integration_sdk_find_plugin(plugin_name);
    if (plugin) {
        stats->events_processed = 0; // Would track actual events
        stats->memory_usage = 1024; // Estimate
        stats->runtime_ms = (time(NULL) - plugin->load_time) * 1000;
        stats->error_count = (plugin->state == PLUGIN_STATE_ERROR) ? 1 : 0;
    }
    pthread_mutex_unlock(&g_plugins_mutex);
    
    return 0;
}

// Stub implementations for remaining API functions (for compatibility)
int integration_sdk_register_plugin(PluginRegistration* registration) { return 0; }
int integration_sdk_unregister_plugin(const char* plugin_name) { return 0; }
int integration_sdk_get_plugin_handle(const char* plugin_name, void** handle) { return -1; }
int integration_sdk_unsubscribe_event(const char* plugin_name, EventType event_type) { return 0; }
int integration_sdk_publish_event_async(EventType event_type, const char* source_plugin, void* data, size_t data_size) { return integration_sdk_publish_event(event_type, source_plugin, data, data_size); }
int integration_sdk_get_event_history(PluginEvent* events, int* count) { *count = 0; return 0; }
int integration_sdk_save_plugin_config(const char* plugin_name, const char* config_data, size_t config_size) { return 0; }
int integration_sdk_load_plugin_config(const char* plugin_name, char* config_data, size_t* config_size) { *config_size = 0; return 0; }
int integration_sdk_get_plugin_config(const char* plugin_name, PluginConfig* config) { return 0; }
int integration_sdk_reset_plugin_statistics(const char* plugin_name) { return 0; }
int integration_sdk_validate_plugin(const char* plugin_path) { return 0; }
char* integration_sdk_get_error_message(void) { return (char*)"No error"; }
int integration_sdk_set_log_level(int level) { return 0; }
int integration_sdk_discover_plugins(const char* directory, PluginRegistration* plugins, int* count) { *count = 0; return 0; }
int integration_sdk_create_event_id(char* event_id, size_t event_id_size) { integration_sdk_generate_event_id(event_id, event_id_size); return 0; }
int integration_sdk_wait_for_event(EventType event_type, int timeout_ms, PluginEvent* event) { return -1; }
int integration_sdk_get_plugin_memory_usage(const char* plugin_name) { return 1024; }
int integration_sdk_check_plugin_health(const char* plugin_name) { return 1; }
int integration_sdk_reload_plugin(const char* plugin_name) { return -1; }
int integration_sdk_set_sdk_config(const IntegrationSDKConfig* config) { return 0; }
int integration_sdk_get_sdk_config(IntegrationSDKConfig* config) { *config = g_sdk_config; return 0; }
int integration_sdk_get_event_queue_size(void) { return g_event_queue_size; }
int integration_sdk_clear_event_queue(void) { g_event_queue_size = 0; return 0; }
int integration_sdk_set_max_events_per_second(int max_events) { return 0; }
int integration_sdk_enable_plugin_logging(const char* plugin_name) { return 0; }
int integration_sdk_disable_plugin_logging(const char* plugin_name) { return 0; }
int integration_sdk_get_plugin_logs(const char* plugin_name, char* logs, size_t* log_size) { *log_size = 0; return 0; }