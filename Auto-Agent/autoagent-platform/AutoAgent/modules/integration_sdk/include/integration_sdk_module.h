/*
Copyright 2006 - 2025 AutoAgent Development Team

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

AutoAgent - Integration SDK Module
Version: 1.0.0
Build: 2025.11.29
*/

#if !defined(__IntegrationSDKModule__)
#define __IntegrationSDKModule__

#include "../../../src/autoagent_defines.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stddef.h>
#include <stdarg.h>
#include <dlfcn.h>
#include <dirent.h>

// Module Version
#define INTEGRATION_SDK_VERSION "1.0.0"
#define INTEGRATION_SDK_BUILD "2025.11.29"

// Module States
typedef enum {
    INTEGRATION_SDK_STATE_STOPPED,
    INTEGRATION_SDK_STATE_INITIALIZING,
    INTEGRATION_SDK_STATE_RUNNING,
    INTEGRATION_SDK_STATE_STOPPING,
    INTEGRATION_SDK_STATE_ERROR
} IntegrationSDKState;

// Constants
#define MAX_PLUGINS 100
#define MAX_PLUGIN_NAME 128
#define MAX_PLUGIN_VERSION 64
#define MAX_PLUGIN_DESCRIPTION 256
#define MAX_PLUGIN_PATH 512
#define MAX_PLUGIN_EVENTS 1000
#define MAX_EVENT_SUBSCRIBERS 50
#define MAX_PLUGIN_API_FUNCTIONS 20
#define MAX_PLUGIN_DATA_SIZE 10240
#define BUFFER_SIZE 8192

// Plugin API Function Types
typedef void* (*PluginInitFunc)(void);
typedef int (*PluginStartFunc)(void*);
typedef int (*PluginStopFunc)(void*);
typedef void (*PluginCleanupFunc)(void*);
typedef int (*PluginHandleEventFunc)(void*, EventType, void*);
typedef const char* (*PluginGetNameFunc)(void*);
typedef const char* (*PluginGetVersionFunc)(void*);
typedef const char* (*PluginGetDescriptionFunc)(void*);

// Enhanced Plugin Registration Structure (extends the one in autoagent_defines.h)
typedef struct {
    PluginRegistration base; // Base plugin info from autoagent_defines.h
    PluginInitFunc init_func;
    PluginStartFunc start_func;
    PluginStopFunc stop_func;
    PluginCleanupFunc cleanup_func;
    PluginHandleEventFunc handle_event_func;
    PluginGetNameFunc get_name_func;
    PluginGetVersionFunc get_version_func;
    PluginGetDescriptionFunc get_description_func;
    void* library_handle; // For dynamic library management
} PluginRegistrationExtended;

// Plugin Statistics Structure
typedef struct {
    unsigned long events_processed;
    unsigned long events_failed;
    unsigned long memory_usage;
    unsigned long runtime_ms;
    int error_count;
    time_t last_error_time;
} PluginStatistics;

// Plugin Configuration Structure
typedef struct {
    char plugin_name[MAX_PLUGIN_NAME];
    int auto_start;
    int enabled;
    int priority;
    char config_data[MAX_PLUGIN_DATA_SIZE];
    size_t config_size;
} PluginConfig;

// Logging macros
#define INTEGRATION_SDK_LOG_INFO(format, ...) \
    printf("[INFO] [IntegrationSDK] " format "\n", ##__VA_ARGS__)
#define INTEGRATION_SDK_LOG_ERROR(format, ...) \
    printf("[ERROR] [IntegrationSDK] " format "\n", ##__VA_ARGS__)
#define INTEGRATION_SDK_LOG_DEBUG(format, ...) \
    printf("[DEBUG] [IntegrationSDK] " format "\n", ##__VA_ARGS__)

// Function Prototypes

// Module Lifecycle
int integration_sdk_module_init(void);
int integration_sdk_module_start(void);
int integration_sdk_module_stop(void);
int integration_sdk_module_cleanup(void);
int integration_sdk_module_get_state(IntegrationSDKState* state);
int integration_sdk_module_get_version(char* version, size_t version_size);

// Plugin Management
int integration_sdk_load_plugin(const char* plugin_path, PluginLoadResult* result);
int integration_sdk_unload_plugin(const char* plugin_name);
int integration_sdk_start_plugin(const char* plugin_name);
int integration_sdk_stop_plugin(const char* plugin_name);
int integration_sdk_restart_plugin(const char* plugin_name);
int integration_sdk_get_plugin_info(const char* plugin_name, PluginRegistration* info);
int integration_sdk_list_plugins(PluginRegistration* plugins, int* count);
int integration_sdk_enable_plugin(const char* plugin_name);
int integration_sdk_disable_plugin(const char* plugin_name);
int integration_sdk_set_plugin_priority(const char* plugin_name, PluginPriority priority);

// Plugin Registration API (for plugins to use)
int integration_sdk_register_plugin(PluginRegistration* registration);
int integration_sdk_unregister_plugin(const char* plugin_name);
int integration_sdk_get_plugin_handle(const char* plugin_name, void** handle);

// Event System
int integration_sdk_subscribe_event(const char* plugin_name, EventType event_type, 
                                   PluginHandleEventFunc callback, void* user_data);
int integration_sdk_unsubscribe_event(const char* plugin_name, EventType event_type);
int integration_sdk_publish_event(EventType event_type, const char* source_plugin, 
                                 void* data, size_t data_size);
int integration_sdk_publish_event_async(EventType event_type, const char* source_plugin, 
                                       void* data, size_t data_size);
int integration_sdk_get_event_history(PluginEvent* events, int* count);

// Plugin Configuration
int integration_sdk_save_plugin_config(const char* plugin_name, const char* config_data, size_t config_size);
int integration_sdk_load_plugin_config(const char* plugin_name, char* config_data, size_t* config_size);
int integration_sdk_get_plugin_config(const char* plugin_name, PluginConfig* config);

// Plugin Statistics
int integration_sdk_get_plugin_statistics(const char* plugin_name, PluginStatistics* stats);
int integration_sdk_get_sdk_statistics(SDKStatistics* stats);
int integration_sdk_reset_plugin_statistics(const char* plugin_name);

// Utilities
int integration_sdk_is_plugin_loaded(const char* plugin_name);
int integration_sdk_get_plugin_count(void);
int integration_sdk_validate_plugin(const char* plugin_path);
char* integration_sdk_get_error_message(void);
int integration_sdk_set_log_level(int level);

// Discovery and Auto-loading
int integration_sdk_discover_plugins(const char* directory, PluginRegistration* plugins, int* count);
int integration_sdk_auto_load_plugins(void);
int integration_sdk_auto_load_from_directory(const char* directory);

// Event Management
int integration_sdk_create_event_id(char* event_id, size_t event_id_size);
int integration_sdk_wait_for_event(EventType event_type, int timeout_ms, PluginEvent* event);

// Resource Management
int integration_sdk_get_plugin_memory_usage(const char* plugin_name);
int integration_sdk_check_plugin_health(const char* plugin_name);
int integration_sdk_reload_plugin(const char* plugin_name);

// Configuration Management
int integration_sdk_set_sdk_config(const IntegrationSDKConfig* config);
int integration_sdk_get_sdk_config(IntegrationSDKConfig* config);

// Event Queue Management
int integration_sdk_get_event_queue_size(void);
int integration_sdk_clear_event_queue(void);
int integration_sdk_set_max_events_per_second(int max_events);

// Logging and Debugging
int integration_sdk_enable_plugin_logging(const char* plugin_name);
int integration_sdk_disable_plugin_logging(const char* plugin_name);
int integration_sdk_get_plugin_logs(const char* plugin_name, char* logs, size_t* log_size);

#endif /* __IntegrationSDKModule__ */