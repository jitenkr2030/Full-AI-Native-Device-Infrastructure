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

AutoAgent - Automation & Scripting Engine Module Implementation (Simplified)
Version: 1.0.0
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <dirent.h>
#include <ctype.h>
#include <signal.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>

#include "automation_module.h"

// Forward declarations
static void* automation_monitoring_thread(void* arg);
static int automation_process_scheduled_tasks(void);
static int automation_create_predefined_library(void);

// Global variables
static int g_initialized = 0;
static pthread_t g_monitoring_thread;
static pthread_mutex_t g_automation_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_execution_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_script_mutex = PTHREAD_MUTEX_INITIALIZER;

#define MAX_SCHEDULED_TASKS 1024
#define MAX_EVENT_TRIGGERS 512
#define MAX_SCRIPTS 2048
#define MAX_LIBRARY_SCRIPTS 512

static ScheduledTask g_scheduled_tasks[MAX_SCHEDULED_TASKS];
static int g_scheduled_task_count = 0;

static EventTrigger g_event_triggers[MAX_EVENT_TRIGGERS];
static int g_event_trigger_count = 0;

static ScriptDefinition g_scripts[MAX_SCRIPTS];
static int g_script_count = 0;

static ScriptLibraryEntry g_library_scripts[MAX_LIBRARY_SCRIPTS];
static int g_library_script_count = 0;

static AutomationConfig g_config;
static int g_monitoring_interval = 30; // seconds

// Module initialization
int automation_init(void) {
    if (g_initialized) {
        return 0;
    }
    
    pthread_mutex_lock(&g_automation_mutex);
    
    // Initialize configuration
    memset(&g_config, 0, sizeof(AutomationConfig));
    g_config.automation_enabled = 1;
    g_config.max_concurrent_tasks = 10;
    g_config.default_timeout_seconds = 300;
    g_config.default_memory_limit_mb = 256;
    g_config.default_cpu_limit_percent = 80;
    g_config.sandbox_enabled = 1;
    g_config.script_library_enabled = 1;
    g_config.auto_update_library = 1;
    g_config.enable_task_scheduler = 1;
    g_config.cron_service_enabled = 1;
    strcpy(g_config.sandbox_type, "firejail");
    strcpy(g_config.execution_log_directory, "/var/log/autoagent/automation");
    strcpy(g_config.time_zone, "UTC");
    
    // Create log directory
    mkdir(g_config.execution_log_directory, 0755);
    
    // Initialize library with predefined scripts
    automation_create_predefined_library();
    
    // Start monitoring thread
    pthread_create(&g_monitoring_thread, NULL, automation_monitoring_thread, NULL);
    
    g_initialized = 1;
    pthread_mutex_unlock(&g_automation_mutex);
    
    printf("Automation & Scripting Engine initialized successfully\n");
    return 0;
}

void automation_cleanup(void) {
    if (!g_initialized) {
        return;
    }
    
    pthread_mutex_lock(&g_automation_mutex);
    
    // Stop monitoring thread
    if (g_monitoring_thread) {
        pthread_cancel(g_monitoring_thread);
        pthread_join(g_monitoring_thread, NULL);
    }
    
    g_initialized = 0;
    pthread_mutex_unlock(&g_automation_mutex);
    
    printf("Automation & Scripting Engine cleaned up\n");
}

int automation_is_initialized(void) {
    return g_initialized;
}

// Monitoring thread
static void* automation_monitoring_thread(void* arg) {
    while (g_initialized) {
        // Process scheduled tasks
        automation_process_scheduled_tasks();
        
        // Sleep until next check
        sleep(g_monitoring_interval);
    }
    
    return NULL;
}

// Task Scheduler Functions
int automation_create_scheduled_task(ScheduledTask* task) {
    if (!g_initialized || !task) {
        return -1;
    }
    
    pthread_mutex_lock(&g_automation_mutex);
    
    if (g_scheduled_task_count >= MAX_SCHEDULED_TASKS) {
        pthread_mutex_unlock(&g_automation_mutex);
        return -1;
    }
    
    task->task_id = g_scheduled_task_count;
    task->enabled = 1;
    task->execution_count = 0;
    task->success_count = 0;
    task->failure_count = 0;
    
    memcpy(&g_scheduled_tasks[g_scheduled_task_count], task, sizeof(ScheduledTask));
    g_scheduled_task_count++;
    
    pthread_mutex_unlock(&g_automation_mutex);
    
    printf("Scheduled task created: %s\n", task->task_name);
    return task->task_id;
}

int automation_execute_task(int task_id) {
    if (!g_initialized || task_id < 0 || task_id >= g_scheduled_task_count) {
        return -1;
    }
    
    ScheduledTask* task = &g_scheduled_tasks[task_id];
    
    printf("Executing task: %s\n", task->task_name);
    
    int result = -1;
    if (strlen(task->action_script) > 0) {
        result = system(task->action_script);
    }
    
    // Update task statistics
    task->execution_count++;
    task->last_execution = time(NULL);
    if (result == 0) {
        task->success_count++;
        strcpy(task->last_result, "Success");
    } else {
        task->failure_count++;
        strcpy(task->last_result, "Failed");
    }
    
    printf("Task execution completed: %s (exit: %d)\n", task->task_name, result);
    return result;
}

int automation_process_event(const char* event_type, const char* event_data, double event_value) {
    if (!g_initialized || !event_type) {
        return -1;
    }
    
    int triggered_count = 0;
    
    pthread_mutex_lock(&g_automation_mutex);
    
    for (int i = 0; i < g_event_trigger_count; i++) {
        if (!g_event_triggers[i].enabled) {
            continue;
        }
        
        // Check if event type matches
        if (strcmp(g_event_triggers[i].event_type, event_type) == 0) {
            g_event_triggers[i].trigger_count++;
            g_event_triggers[i].last_trigger_time = time(NULL);
            
            // Execute linked task if available
            if (g_event_triggers[i].linked_task_id >= 0) {
                automation_execute_task(g_event_triggers[i].linked_task_id);
                triggered_count++;
            }
            
            printf("Event trigger activated: %s (task: %d)\n", 
                   g_event_triggers[i].event_type, g_event_triggers[i].linked_task_id);
        }
    }
    
    pthread_mutex_unlock(&g_automation_mutex);
    return triggered_count;
}

// Script Engine Functions
int automation_create_script(ScriptDefinition* script) {
    if (!g_initialized || !script) {
        return -1;
    }
    
    pthread_mutex_lock(&g_script_mutex);
    
    if (g_script_count >= MAX_SCRIPTS) {
        pthread_mutex_unlock(&g_script_mutex);
        return -1;
    }
    
    script->script_id = g_script_count;
    script->enabled = 1;
    script->execution_count = 0;
    script->creation_time = time(NULL);
    script->last_modified = time(NULL);
    
    memcpy(&g_scripts[g_script_count], script, sizeof(ScriptDefinition));
    g_script_count++;
    
    pthread_mutex_unlock(&g_script_mutex);
    
    printf("Script created: %s\n", script->script_name);
    return script->script_id;
}

int automation_execute_script(int script_id, const char* parameters, char** output, int* exit_code) {
    if (!g_initialized || script_id < 0 || script_id >= g_script_count) {
        return -1;
    }
    
    ScriptDefinition* script = &g_scripts[script_id];
    
    if (!script->enabled) {
        return -1;
    }
    
    printf("Executing script: %s\n", script->script_name);
    
    // Create temporary script file
    char temp_file[1024];
    snprintf(temp_file, sizeof(temp_file), "/tmp/autoagent_script_%d.sh", script_id);
    
    FILE* temp_script = fopen(temp_file, "w");
    if (!temp_script) {
        return -1;
    }
    
    fprintf(temp_script, "%s\n", script->script_content);
    fclose(temp_script);
    
    chmod(temp_file, 0755);
    
    // Execute script
    FILE* pipe = popen(temp_file, "r");
    if (!pipe) {
        unlink(temp_file);
        return -1;
    }
    
    // Read output
    if (output) {
        *output = malloc(65536);
        if (*output) {
            fread(*output, 1, 65535, pipe);
            (*output)[65535] = '\0';
        }
    }
    
    int result = pclose(pipe);
    unlink(temp_file);
    
    // Update statistics
    script->execution_count++;
    script->last_executed = time(NULL);
    
    if (exit_code) {
        *exit_code = WEXITSTATUS(result);
    }
    
    printf("Script execution completed: %s (exit: %d)\n", script->script_name, WEXITSTATUS(result));
    return (result == 0) ? 0 : -1;
}

// Predefined Library Scripts
static int automation_create_predefined_library(void) {
    // Clear Cache Script
    ScriptLibraryEntry* entry1 = &g_library_scripts[g_library_script_count++];
    strcpy(entry1->script_name, "Clear Cache");
    strcpy(entry1->category, "cleanup");
    strcpy(entry1->script_type, "builtin");
    strcpy(entry1->description, "Clears system cache files and temporary data");
    strcpy(entry1->usage_example, "clear_cache /tmp /var/cache");
    strcpy(entry1->compatible_os, "Linux");
    strcpy(entry1->tags, "cache,cleanup,system");
    entry1->required_privileges = 2; // admin
    entry1->safety_level = 1; // safe
    entry1->enabled = 1;
    entry1->creation_time = time(NULL);
    
    // Restart Service Script
    ScriptLibraryEntry* entry2 = &g_library_scripts[g_library_script_count++];
    strcpy(entry2->script_name, "Restart Service");
    strcpy(entry2->category, "services");
    strcpy(entry2->script_type, "builtin");
    strcpy(entry2->description, "Restarts a specified system service");
    strcpy(entry2->usage_example, "restart_service nginx");
    strcpy(entry2->compatible_os, "Linux");
    strcpy(entry2->tags, "service,restart,system");
    entry2->required_privileges = 2; // admin
    entry2->safety_level = 1; // safe
    entry2->enabled = 1;
    entry2->creation_time = time(NULL);
    
    // Kill Malicious Process Script
    ScriptLibraryEntry* entry3 = &g_library_scripts[g_library_script_count++];
    strcpy(entry3->script_name, "Kill Malicious Process");
    strcpy(entry3->category, "security");
    strcpy(entry3->script_type, "builtin");
    strcpy(entry3->description, "Terminates suspicious or malicious processes");
    strcpy(entry3->usage_example, "kill_process suspicious_process_name");
    strcpy(entry3->compatible_os, "Linux");
    strcpy(entry3->tags, "security,kill,process,malware");
    entry3->required_privileges = 3; // root
    entry3->safety_level = 3; // dangerous
    entry3->enabled = 1;
    entry3->creation_time = time(NULL);
    
    // Reset Network Script
    ScriptLibraryEntry* entry4 = &g_library_scripts[g_library_script_count++];
    strcpy(entry4->script_name, "Reset Network");
    strcpy(entry4->category, "network");
    strcpy(entry4->script_type, "builtin");
    strcpy(entry4->description, "Resets network interfaces and routing tables");
    strcpy(entry4->usage_example, "reset_network");
    strcpy(entry4->compatible_os, "Linux");
    strcpy(entry4->tags, "network,reset,connectivity");
    entry4->required_privileges = 2; // admin
    entry4->safety_level = 2; // moderate
    entry4->enabled = 1;
    entry4->creation_time = time(NULL);
    
    // Clean Disk Script
    ScriptLibraryEntry* entry5 = &g_library_scripts[g_library_script_count++];
    strcpy(entry5->script_name, "Clean Disk");
    strcpy(entry5->category, "disk");
    strcpy(entry5->script_type, "builtin");
    strcpy(entry5->description, "Cleans disk space by removing old files and logs");
    strcpy(entry5->usage_example, "clean_disk /var/log /tmp");
    strcpy(entry5->compatible_os, "Linux");
    strcpy(entry5->tags, "disk,cleanup,space");
    entry5->required_privileges = 2; // admin
    entry5->safety_level = 2; // moderate
    entry5->enabled = 1;
    entry5->creation_time = time(NULL);
    
    printf("Predefined script library created with %d entries\n", g_library_script_count);
    return 0;
}

// Helper Functions
static int automation_process_scheduled_tasks(void) {
    time_t current_time = time(NULL);
    int executed_count = 0;
    
    pthread_mutex_lock(&g_automation_mutex);
    
    for (int i = 0; i < g_scheduled_task_count; i++) {
        ScheduledTask* task = &g_scheduled_tasks[i];
        
        if (!task->enabled || task->next_execution == 0) {
            continue;
        }
        
        // Check if task should be executed
        if (current_time >= task->next_execution) {
            pthread_mutex_unlock(&g_automation_mutex);
            
            int result = automation_execute_task(i);
            
            pthread_mutex_lock(&g_automation_mutex);
            
            if (result == 0) {
                executed_count++;
                task->next_execution = current_time + g_monitoring_interval;
            }
        }
    }
    
    pthread_mutex_unlock(&g_automation_mutex);
    return executed_count;
}

// Predefined Script Implementations
int automation_clear_cache_script(const char* target_path) {
    if (!target_path) {
        return -1;
    }
    
    char command[1024];
    snprintf(command, sizeof(command), "find %s -name '*.cache' -delete 2>/dev/null; find %s -type d -empty -delete 2>/dev/null", target_path, target_path);
    
    int result = system(command);
    printf("Cache cleared in: %s (result: %d)\n", target_path, result);
    return (result == 0) ? 0 : -1;
}

int automation_restart_service_script(const char* service_name) {
    if (!service_name) {
        return -1;
    }
    
    char command[512];
    snprintf(command, sizeof(command), "systemctl restart %s 2>/dev/null", service_name);
    
    int result = system(command);
    printf("Service restarted: %s (result: %d)\n", service_name, result);
    return (result == 0) ? 0 : -1;
}

int automation_kill_malicious_process_script(const char* process_name) {
    if (!process_name) {
        return -1;
    }
    
    char command[512];
    snprintf(command, sizeof(command), "pkill -f %s 2>/dev/null", process_name);
    
    int result = system(command);
    printf("Process terminated: %s (result: %d)\n", process_name, result);
    return (result == 0) ? 0 : -1;
}

int automation_reset_network_script(void) {
    char command[] = "ip link set down eth0 2>/dev/null; ip link set up eth0 2>/dev/null; ip route flush cache 2>/dev/null";
    
    int result = system(command);
    printf("Network reset completed (result: %d)\n", result);
    return (result == 0) ? 0 : -1;
}

int automation_clean_disk_script(const char* target_directory) {
    if (!target_directory) {
        return -1;
    }
    
    char command[1024];
    snprintf(command, sizeof(command), "find %s -name '*.log' -mtime +30 -delete 2>/dev/null; find %s -name '*.tmp' -delete 2>/dev/null", 
             target_directory, target_directory);
    
    int result = system(command);
    printf("Disk cleaned in: %s (result: %d)\n", target_directory, result);
    return (result == 0) ? 0 : -1;
}

// Simple stub implementations for essential functions
int automation_get_all_tasks(ScheduledTask** tasks, int* count) {
    if (!g_initialized || !tasks || !count) {
        return -1;
    }
    
    pthread_mutex_lock(&g_automation_mutex);
    
    *tasks = malloc(sizeof(ScheduledTask) * g_scheduled_task_count);
    if (*tasks) {
        memcpy(*tasks, g_scheduled_tasks, sizeof(ScheduledTask) * g_scheduled_task_count);
        *count = g_scheduled_task_count;
    } else {
        *count = 0;
    }
    
    pthread_mutex_unlock(&g_automation_mutex);
    return 0;
}

int automation_create_event_trigger(EventTrigger* trigger) {
    if (!g_initialized || !trigger) {
        return -1;
    }
    
    pthread_mutex_lock(&g_automation_mutex);
    
    if (g_event_trigger_count >= MAX_EVENT_TRIGGERS) {
        pthread_mutex_unlock(&g_automation_mutex);
        return -1;
    }
    
    trigger->event_trigger_id = g_event_trigger_count;
    trigger->enabled = 1;
    trigger->trigger_count = 0;
    trigger->last_trigger_time = 0;
    
    memcpy(&g_event_triggers[g_event_trigger_count], trigger, sizeof(EventTrigger));
    g_event_trigger_count++;
    
    pthread_mutex_unlock(&g_automation_mutex);
    
    printf("Event trigger created: %s\n", trigger->event_type);
    return trigger->event_trigger_id;
}

int automation_get_all_triggers(EventTrigger** triggers, int* count) {
    if (!g_initialized || !triggers || !count) {
        return -1;
    }
    
    pthread_mutex_lock(&g_automation_mutex);
    
    *triggers = malloc(sizeof(EventTrigger) * g_event_trigger_count);
    if (*triggers) {
        memcpy(*triggers, g_event_triggers, sizeof(EventTrigger) * g_event_trigger_count);
        *count = g_event_trigger_count;
    } else {
        *count = 0;
    }
    
    pthread_mutex_unlock(&g_automation_mutex);
    return 0;
}

int automation_get_script_library(ScriptLibraryEntry** entries, int* count) {
    if (!g_initialized || !entries || !count) {
        return -1;
    }
    
    pthread_mutex_lock(&g_script_mutex);
    
    *entries = malloc(sizeof(ScriptLibraryEntry) * g_library_script_count);
    if (*entries) {
        memcpy(*entries, g_library_scripts, sizeof(ScriptLibraryEntry) * g_library_script_count);
        *count = g_library_script_count;
    } else {
        *count = 0;
    }
    
    pthread_mutex_unlock(&g_script_mutex);
    return 0;
}

int automation_get_configuration(AutomationConfig* config) {
    if (!g_initialized || !config) {
        return -1;
    }
    
    pthread_mutex_lock(&g_automation_mutex);
    memcpy(config, &g_config, sizeof(AutomationConfig));
    pthread_mutex_unlock(&g_automation_mutex);
    
    return 0;
}

int automation_get_status(AutomationConfig* status) {
    return automation_get_configuration(status);
}

int automation_start_services(void) {
    if (!g_initialized) {
        return automation_init();
    }
    
    printf("Automation services started\n");
    return 0;
}

int automation_stop_services(void) {
    printf("Automation services stopped\n");
    return 0;
}

// Event processing
int automation_process_cpu_threshold(double cpu_usage) {
    char event_data[512];
    snprintf(event_data, sizeof(event_data), "{\"cpu_usage\": %.2f}", cpu_usage);
    
    return automation_process_event("CPU_THRESHOLD", event_data, cpu_usage);
}

int automation_process_usb_event(const char* device_info) {
    return automation_process_event("USB_CONNECT", device_info, 0.0);
}

int automation_process_network_event(const char* network_status) {
    return automation_process_event("NETWORK_STATUS", network_status, 0.0);
}

int automation_process_security_event(const char* security_event) {
    return automation_process_event("SECURITY_EVENT", security_event, 0.0);
}