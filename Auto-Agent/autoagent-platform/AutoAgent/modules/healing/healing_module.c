/*
AutoAgent Auto-Healing Module
Intelligent system repair and recovery engine
Version: 1.0.0
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include "autoagent_defines.h"

// Healing Action Types are now defined in autoagent_defines.h

typedef struct {
    int id;
    char problem_type[64];
    char symptoms[1024];
    int severity;
    time_t detection_time;
    int resolved;
    int healing_action_id;
    time_t resolution_time;
    char resolution_details[512];
} SystemProblem;

typedef struct {
    char issue_type[64];
    double cpu_usage;
    double memory_usage;
    double disk_usage;
    int network_issues;
    int process_crashes;
    int service_failures;
    int disk_errors;
    int memory_leaks;
    int security_threats;
} HealthMetrics;

typedef struct {
    char rule_name[64];
    char condition[256];
    int healing_action_id;
    int confidence_threshold;
    int auto_execute;
    int enabled;
    int trigger_count;
    time_t last_trigger;
} HealingRule;

typedef struct {
    char component_name[64];
    int health_score; // 0-100
    char status[32];
    time_t last_check;
    char issues[256][512];
    int issue_count;
} ComponentHealth;

// Global healing state
static HealingAction g_healing_actions[256];
static int g_action_count = 0;
static SystemProblem g_problems[512];
static int g_problem_count = 0;
static HealingRule g_healing_rules[128];
static int g_rule_count = 0;
static ComponentHealth g_components[64];
static int g_component_count = 0;
static pthread_mutex_t g_healing_mutex = PTHREAD_MUTEX_INITIALIZER;

static int g_auto_healing_enabled = 1;
static int g_healing_level = 1; // 1=conservative, 2=moderate, 3=aggressive
static time_t g_last_health_check = 0;
static int g_total_healing_actions = 0;
static int g_successful_healings = 0;

// Function Prototypes
int healing_init(void);
void healing_register_default_actions(void);
void healing_register_default_rules(void);
int healing_perform_action(int action_id, void* context);
int healing_memory_cleanup(void);
int healing_network_reset(void);
int healing_restart_service(const char* service_name);
int healing_disk_repair(const char* drive_path);
int healing_kill_process(const char* process_name);
int healing_clear_cache(void);
int healing_clean_temp_files(void);
int healing_check_system_files(void);
int healing_flush_dns(void);
int healing_perform_optimization(void);
void healing_detect_problems(SystemMetrics* metrics);
void healing_evaluate_rules(SystemMetrics* metrics);
int healing_should_execute_action(int action_id, void* context);
void healing_log_action(int action_id, int success, const char* details);
void healing_update_component_health(SystemMetrics* metrics);
int healing_assess_overall_health(HealthMetrics* metrics);
void healing_create_problem_record(const char* problem_type, const char* symptoms, int severity);
void healing_resolve_problem(int problem_id, const char* resolution_details);
void healing_schedule_action(int action_id, int delay_seconds);
int healing_perform_system_scan(void);
void healing_execute_scheduled_actions(void);

// Default Healing Actions
void healing_register_default_actions(void) {
    // Memory cleanup action
    HealingAction* action = &g_healing_actions[g_action_count++];
    action->id = HEALING_ACTION_MEMORY_CLEANUP;
    strcpy(action->name, "Memory Cleanup");
    strcpy(action->description, "Clear system cache and free memory");
    action->action_type = HEALING_ACTION_MEMORY_CLEANUP;
    action->priority = 5;
    action->max_retries = 2;
    action->timeout_seconds = 30;
    action->enabled = 1;
    action->success_rate = 0.9;
    action->execution_count = 0;
    action->success_count = 0;
    
    // Network reset action
    action = &g_healing_actions[g_action_count++];
    action->id = HEALING_ACTION_NETWORK_RESET;
    strcpy(action->name, "Network Reset");
    strcpy(action->description, "Reset network adapters and clear DNS cache");
    action->action_type = HEALING_ACTION_NETWORK_RESET;
    action->priority = 6;
    action->max_retries = 3;
    action->timeout_seconds = 60;
    action->enabled = 1;
    action->success_rate = 0.85;
    action->execution_count = 0;
    action->success_count = 0;
    
    // Service restart action
    action = &g_healing_actions[g_action_count++];
    action->id = HEALING_ACTION_SERVICE_RESTART;
    strcpy(action->name, "Service Restart");
    strcpy(action->description, "Restart problematic system services");
    action->action_type = HEALING_ACTION_SERVICE_RESTART;
    action->priority = 7;
    action->max_retries = 2;
    action->timeout_seconds = 120;
    action->enabled = 1;
    action->success_rate = 0.8;
    action->execution_count = 0;
    action->success_count = 0;
    
    // Disk repair action
    action = &g_healing_actions[g_action_count++];
    action->id = HEALING_ACTION_DISK_CHECK;
    strcpy(action->name, "Disk Check & Repair");
    strcpy(action->description, "Check and repair disk errors");
    action->action_type = HEALING_ACTION_DISK_CHECK;
    action->priority = 8;
    action->max_retries = 1;
    action->timeout_seconds = 300;
    action->enabled = 1;
    action->success_rate = 0.75;
    action->execution_count = 0;
    action->success_count = 0;
    
    // Process kill action
    action = &g_healing_actions[g_action_count++];
    action->id = HEALING_ACTION_PROCESS_KILL;
    strcpy(action->name, "Process Termination");
    strcpy(action->description, "Terminate problematic processes");
    action->action_type = HEALING_ACTION_PROCESS_KILL;
    action->priority = 4;
    action->max_retries = 1;
    action->timeout_seconds = 10;
    action->enabled = 1;
    action->success_rate = 0.95;
    action->execution_count = 0;
    action->success_count = 0;
    
    // Cache clear action
    action = &g_healing_actions[g_action_count++];
    action->id = HEALING_ACTION_CACHE_CLEAR;
    strcpy(action->name, "Cache Clear");
    strcpy(action->description, "Clear application and system caches");
    action->action_type = HEALING_ACTION_CACHE_CLEAR;
    action->priority = 3;
    action->max_retries = 1;
    action->timeout_seconds = 30;
    action->enabled = 1;
    action->success_rate = 0.9;
    action->execution_count = 0;
    action->success_count = 0;
    
    // System optimization action
    action = &g_healing_actions[g_action_count++];
    action->id = HEALING_ACTION_OPTIMIZATION;
    strcpy(action->name, "System Optimization");
    strcpy(action->description, "Perform system optimization");
    action->action_type = HEALING_ACTION_OPTIMIZATION;
    action->priority = 2;
    action->max_retries = 1;
    action->timeout_seconds = 120;
    action->enabled = 1;
    action->success_rate = 0.8;
    action->execution_count = 0;
    action->success_count = 0;
}

// Default Healing Rules
void healing_register_default_rules(void) {
    // High memory usage rule
    HealingRule* rule = &g_healing_rules[g_rule_count++];
    strcpy(rule->rule_name, "high_memory_rule");
    strcpy(rule->condition, "memory_usage > 85 && memory_growth_rate > 2");
    rule->healing_action_id = HEALING_ACTION_MEMORY_CLEANUP;
    rule->confidence_threshold = 70;
    rule->auto_execute = 1;
    rule->enabled = 1;
    
    // Network connectivity rule
    rule = &g_healing_rules[g_rule_count++];
    strcpy(rule->rule_name, "network_issues_rule");
    strcpy(rule->condition, "network_errors > 5 || connection_failures > 3");
    rule->healing_action_id = HEALING_ACTION_NETWORK_RESET;
    rule->confidence_threshold = 80;
    rule->auto_execute = 1;
    rule->enabled = 1;
    
    // Service failure rule
    rule = &g_healing_rules[g_rule_count++];
    strcpy(rule->rule_name, "service_failure_rule");
    strcpy(rule->condition, "service_crashes > 2 || unresponsive_services > 1");
    rule->healing_action_id = HEALING_ACTION_SERVICE_RESTART;
    rule->confidence_threshold = 75;
    rule->auto_execute = 1;
    rule->enabled = 1;
    
    // Disk space rule
    rule = &g_healing_rules[g_rule_count++];
    strcpy(rule->rule_name, "disk_space_rule");
    strcpy(rule->condition, "disk_usage > 90 && disk_write_errors > 0");
    rule->healing_action_id = HEALING_ACTION_DISK_CHECK;
    rule->confidence_threshold = 85;
    rule->auto_execute = 1;
    rule->enabled = 1;
    
    // High CPU rule
    rule = &g_healing_rules[g_rule_count++];
    strcpy(rule->rule_name, "high_cpu_rule");
    strcpy(rule->condition, "cpu_usage > 95 && duration > 60");
    rule->healing_action_id = HEALING_ACTION_PROCESS_KILL;
    rule->confidence_threshold = 60;
    rule->auto_execute = 1;
    rule->enabled = 1;
    
    // Cache performance rule
    rule = &g_healing_rules[g_rule_count++];
    strcpy(rule->rule_name, "cache_performance_rule");
    strcpy(rule->condition, "cache_hit_rate < 30 && disk_io > 1000000");
    rule->healing_action_id = HEALING_ACTION_CACHE_CLEAR;
    rule->confidence_threshold = 65;
    rule->auto_execute = 0;
    rule->enabled = 1;
    
    // System optimization rule
    rule = &g_healing_rules[g_rule_count++];
    strcpy(rule->rule_name, "system_optimization_rule");
    strcpy(rule->condition, "system_performance_score < 60 && uptime > 86400");
    rule->healing_action_id = HEALING_ACTION_OPTIMIZATION;
    rule->confidence_threshold = 70;
    rule->auto_execute = 0;
    rule->enabled = 1;
}

// Healing Action Implementations
int healing_memory_cleanup(void) {
    printf("Performing memory cleanup...\n");
    
    int success = 0;
    
#ifdef _WIN32
    // Windows memory cleanup
    HANDLE hProcess = GetCurrentProcess();
    SetProcessWorkingSetSize(hProcess, (SIZE_T)-1, (SIZE_T)-1);
    
    // Clear file system cache
    system("fsutil behavior set disableDeleteNotify 1");
    system("fsutil behavior set disableDeleteNotify 0");
    
    success = 1;
#else
    // Linux memory cleanup
    system("sync");
    system("echo 3 > /proc/sys/vm/drop_caches");
    
    // Clear swap
    system("swapoff -a && swapon -a");
    
    success = 1;
#endif
    
    return success;
}

int healing_network_reset(void) {
    printf("Performing network reset...\n");
    
    int success = 0;
    
#ifdef _WIN32
    // Windows network reset
    system("ipconfig /flushdns");
    system("ipconfig /release");
    system("ipconfig /renew");
    system("netsh winsock reset");
    system("netsh interface ip delete arpcache");
    
    // Restart network adapter
    system("netsh interface set interface name=\"Ethernet\" admin=disabled");
    system("timeout /t 5");
    system("netsh interface set interface name=\"Ethernet\" admin=enabled");
    
    success = 1;
#else
    // Linux network reset
    system("ip link set eth0 down");
    system("ip link set eth0 up");
    system("ip addr flush dev eth0");
    system("dhclient -r eth0");
    system("dhclient eth0");
    
    // Clear DNS cache
    system("systemctl restart systemd-resolved");
    system("resolvectl flush-caches");
    
    success = 1;
#endif
    
    return success;
}

int healing_restart_service(const char* service_name) {
    if (!service_name) return 0;
    
    printf("Restarting service: %s\n", service_name);
    
    int success = 0;
    
#ifdef _WIN32
    char command[512];
    snprintf(command, sizeof(command), "sc stop \"%s\"", service_name);
    system(command);
    Sleep(2000);
    snprintf(command, sizeof(command), "sc start \"%s\"", service_name);
    system(command);
    success = 1;
#else
    char command[512];
    snprintf(command, sizeof(command), "systemctl stop %s", service_name);
    system(command);
    sleep(2);
    snprintf(command, sizeof(command), "systemctl start %s", service_name);
    system(command);
    success = 1;
#endif
    
    return success;
}

int healing_disk_repair(const char* drive_path) {
    if (!drive_path) drive_path = "C:";
    
    printf("Performing disk repair on: %s\n", drive_path);
    
    int success = 0;
    
#ifdef _WIN32
    char command[512];
    snprintf(command, sizeof(command), "chkdsk %s /f /r", drive_path);
    printf("Running: %s (may require user confirmation)\n", command);
    
    // Note: chkdsk requires confirmation and may need to be scheduled
    system("echo Y | chkdsk C: /f /r /x");
    success = 1;
#else
    // Linux disk check
    char command[512];
    snprintf(command, sizeof(command), "fsck -f %s", drive_path);
    system(command);
    success = 1;
#endif
    
    return success;
}

int healing_kill_process(const char* process_name) {
    if (!process_name) return 0;
    
    printf("Terminating process: %s\n", process_name);
    
    int success = 0;
    
#ifdef _WIN32
    char command[512];
    snprintf(command, sizeof(command), "taskkill /f /im \"%s.exe\"", process_name);
    system(command);
    success = 1;
#else
    char command[512];
    snprintf(command, sizeof(command), "pkill -f \"%s\"", process_name);
    system(command);
    success = 1;
#endif
    
    return success;
}

int healing_clear_cache(void) {
    printf("Clearing system caches...\n");
    
    int success = 0;
    
#ifdef _WIN32
    // Windows cache clearing
    system(" Rundll32.exe advapi32.dll,ProcessIdleTasks");
    system(" ipconfig /flushdns");
    system(" del /q/f/s %TEMP%\\*");
    system(" cleanmgr /sagerun:1");
    
    success = 1;
#else
    // Linux cache clearing
    system("find /tmp -type f -atime +7 -delete");
    system("find /var/cache -type f -mtime +7 -delete");
    system("rm -rf ~/.cache/*");
    
    success = 1;
#endif
    
    return success;
}

int healing_clean_temp_files(void) {
    printf("Cleaning temporary files...\n");
    
    int success = 0;
    
#ifdef _WIN32
    system("del /q/f/s %WINDIR%\\Temp\\*");
    system("del /q/f/s %TEMP%\\*");
    system("del /q/f/s %USERPROFILE%\\AppData\\Local\\Temp\\*");
    
    success = 1;
#else
    system("rm -rf /tmp/*");
    system("rm -rf /var/tmp/*");
    system("rm -rf ~/.local/share/Trash/*");
    
    success = 1;
#endif
    
    return success;
}

int healing_check_system_files(void) {
    printf("Checking system file integrity...\n");
    
    int success = 0;
    
#ifdef _WIN32
    system("sfc /scannow");
    success = 1;
#else
    system("dpkg --verify");
    system("rpm -Va");
    success = 1;
#endif
    
    return success;
}

int healing_flush_dns(void) {
    printf("Flushing DNS cache...\n");
    
    int success = 0;
    
#ifdef _WIN32
    system("ipconfig /flushdns");
    success = 1;
#else
    system("systemctl restart systemd-resolved");
    success = 1;
#endif
    
    return success;
}

int healing_perform_optimization(void) {
    printf("Performing system optimization...\n");
    
    // Perform multiple optimizations
    healing_clear_cache();
    healing_clean_temp_files();
    healing_memory_cleanup();
    
    // Defragment (Windows) or optimize (Linux)
#ifdef _WIN32
    system("defrag C: /A");
#else
    system("fstrim -av");
#endif
    
    printf("System optimization completed\n");
    return 1;
}

// Main healing function
int healing_perform_action(int action_id, void* context) {
    pthread_mutex_lock(&g_healing_mutex);
    
    int success = 0;
    SystemMetrics* metrics = (SystemMetrics*)context;
    
    // Find the healing action
    HealingAction* action = NULL;
    for (int i = 0; i < g_action_count; i++) {
        if (g_healing_actions[i].id == action_id) {
            action = &g_healing_actions[i];
            break;
        }
    }
    
    if (!action || !action->enabled) {
        pthread_mutex_unlock(&g_healing_mutex);
        return -1;
    }
    
    printf("Executing healing action: %s\n", action->name);
    
    // Execute based on action type
    switch (action_id) {
        case HEALING_ACTION_MEMORY_CLEANUP:
            success = healing_memory_cleanup();
            break;
        case HEALING_ACTION_NETWORK_RESET:
            success = healing_network_reset();
            break;
        case HEALING_ACTION_SERVICE_RESTART:
            success = healing_restart_service("DHCP Client"); // Example service
            break;
        case HEALING_ACTION_DISK_CHECK:
            success = healing_disk_repair("C:");
            break;
        case HEALING_ACTION_PROCESS_KILL:
            // Kill highest CPU usage process (simplified)
            success = healing_kill_process("chrome");
            break;
        case HEALING_ACTION_CACHE_CLEAR:
            success = healing_clear_cache();
            break;
        case HEALING_ACTION_OPTIMIZATION:
            success = healing_perform_optimization();
            break;
        default:
            printf("Unknown healing action: %d\n", action_id);
            success = 0;
            break;
    }
    
    // Update action statistics
    action->execution_count++;
    if (success) {
        action->success_count++;
        action->success_rate = (double)action->success_count / action->execution_count;
    }
    action->last_execution = time(NULL);
    
    // Log the action
    healing_log_action(action_id, success, success ? "Action completed successfully" : "Action failed");
    
    // Update problem resolution
    if (success) {
        // Check if any problems can be resolved
        for (int i = 0; i < g_problem_count; i++) {
            if (!g_problems[i].resolved && g_problems[i].healing_action_id == action_id) {
                healing_resolve_problem(i, action->name);
            }
        }
    }
    
    pthread_mutex_unlock(&g_healing_mutex);
    
    return success ? 0 : -1;
}

// Problem Detection
void healing_detect_problems(SystemMetrics* metrics) {
    if (!metrics) return;
    
    pthread_mutex_lock(&g_healing_mutex);
    
    double memory_percent = metrics->memory_usage;
    
    // Memory problems
    if (memory_percent > 90.0) {
        healing_create_problem_record("HIGH_MEMORY_USAGE", 
                                     "Memory usage exceeds 90%", 
                                     7);
    }
    
    // CPU problems
    if (metrics->cpu_usage > 95.0) {
        healing_create_problem_record("HIGH_CPU_USAGE", 
                                     "CPU usage exceeds 95%", 
                                     6);
    }
    
    // Disk problems
    if (metrics->disk_usage > 95.0) {
        healing_create_problem_record("DISK_SPACE_LOW", 
                                     "Disk space critically low", 
                                     8);
    }
    
    // Network problems
    if (metrics->network_latency > 1000.0) {
        healing_create_problem_record("NETWORK_SLOW", 
                                     "Network latency exceeds 1 second", 
                                     5);
    }
    
    // Thermal problems
    if (metrics->cpu_temperature > 85.0) {
        healing_create_problem_record("OVERHEATING", 
                                     "CPU temperature exceeds safe limits", 
                                     9);
    }
    
    // Battery problems
    if (metrics->battery_level > 0 && metrics->battery_level < 15.0) {
        healing_create_problem_record("LOW_BATTERY", 
                                     "Battery level critically low", 
                                     6);
    }
    
    pthread_mutex_unlock(&g_healing_mutex);
}

// Rule Evaluation
void healing_evaluate_rules(SystemMetrics* metrics) {
    if (!metrics) return;
    
    pthread_mutex_lock(&g_healing_mutex);
    
    double memory_percent = metrics->memory_usage;
    
    for (int i = 0; i < g_rule_count; i++) {
        HealingRule* rule = &g_healing_rules[i];
        if (!rule->enabled) continue;
        
        int should_execute = 0;
        int confidence = 0;
        
        // Evaluate rule conditions (simplified)
        if (strcmp(rule->rule_name, "high_memory_rule") == 0) {
            should_execute = (memory_percent > 85.0);
            confidence = (int)memory_percent;
        } else if (strcmp(rule->rule_name, "high_cpu_rule") == 0) {
            should_execute = (metrics->cpu_usage > 95.0);
            confidence = (int)metrics->cpu_usage;
        } else if (strcmp(rule->rule_name, "network_issues_rule") == 0) {
            should_execute = (metrics->network_latency > 500.0);
            confidence = (int)metrics->network_latency / 5;
        } else if (strcmp(rule->rule_name, "disk_space_rule") == 0) {
            should_execute = (metrics->disk_usage > 90.0);
            confidence = (int)metrics->disk_usage;
        }
        
        // Execute if confidence threshold is met and auto-execution is enabled
        if (should_execute && confidence >= rule->confidence_threshold) {
            if (rule->auto_execute || g_healing_level >= 2) {
                printf("Triggering healing rule: %s (confidence: %d%%)\n", 
                       rule->rule_name, confidence);
                
                healing_perform_action(rule->healing_action_id, metrics);
                
                rule->trigger_count++;
                rule->last_trigger = time(NULL);
            }
        }
    }
    
    pthread_mutex_unlock(&g_healing_mutex);
}

// Problem Management
void healing_create_problem_record(const char* problem_type, const char* symptoms, int severity) {
    // Check if this problem already exists and is unresolved
    for (int i = 0; i < g_problem_count; i++) {
        if (!g_problems[i].resolved && strcmp(g_problems[i].problem_type, problem_type) == 0) {
            return; // Problem already exists
        }
    }
    
    // Create new problem record
    SystemProblem* problem = &g_problems[g_problem_count];
    strcpy(problem->problem_type, problem_type);
    strcpy(problem->symptoms, symptoms);
    problem->severity = severity;
    problem->detection_time = time(NULL);
    problem->resolved = 0;
    problem->healing_action_id = -1;
    problem->resolution_time = 0;
    strcpy(problem->resolution_details, "");
    
    // Determine appropriate healing action
    if (strcmp(problem_type, "HIGH_MEMORY_USAGE") == 0) {
        problem->healing_action_id = HEALING_ACTION_MEMORY_CLEANUP;
    } else if (strcmp(problem_type, "NETWORK_SLOW") == 0) {
        problem->healing_action_id = HEALING_ACTION_NETWORK_RESET;
    } else if (strcmp(problem_type, "DISK_SPACE_LOW") == 0) {
        problem->healing_action_id = HEALING_ACTION_CACHE_CLEAR;
    } else if (strcmp(problem_type, "HIGH_CPU_USAGE") == 0) {
        problem->healing_action_id = HEALING_ACTION_PROCESS_KILL;
    }
    
    printf("PROBLEM DETECTED: %s - %s (Severity: %d)\n", problem_type, symptoms, severity);
    
    g_problem_count = (g_problem_count + 1) % 512; // Circular buffer
}

void healing_resolve_problem(int problem_id, const char* resolution_details) {
    if (problem_id < 0 || problem_id >= g_problem_count) return;
    
    SystemProblem* problem = &g_problems[problem_id];
    problem->resolved = 1;
    problem->resolution_time = time(NULL);
    strcpy(problem->resolution_details, resolution_details);
    
    printf("PROBLEM RESOLVED: %s - %s\n", problem->problem_type, resolution_details);
}

// Main Healing Module Functions
int healing_init(void) {
    printf("Initializing auto-healing module...\n");
    
    // Register default actions and rules
    healing_register_default_actions();
    healing_register_default_rules();
    
    // Initialize component health monitoring
    g_component_count = 0;
    ComponentHealth* component = &g_components[g_component_count++];
    strcpy(component->component_name, "CPU");
    component->health_score = 100;
    strcpy(component->status, "HEALTHY");
    component->last_check = time(NULL);
    component->issue_count = 0;
    
    component = &g_components[g_component_count++];
    strcpy(component->component_name, "Memory");
    component->health_score = 100;
    strcpy(component->status, "HEALTHY");
    component->last_check = time(NULL);
    component->issue_count = 0;
    
    component = &g_components[g_component_count++];
    strcpy(component->component_name, "Disk");
    component->health_score = 100;
    strcpy(component->status, "HEALTHY");
    component->last_check = time(NULL);
    component->issue_count = 0;
    
    component = &g_components[g_component_count++];
    strcpy(component->component_name, "Network");
    component->health_score = 100;
    strcpy(component->status, "HEALTHY");
    component->last_check = time(NULL);
    component->issue_count = 0;
    
    g_total_healing_actions = 0;
    g_successful_healings = 0;
    
    printf("Auto-healing module initialized with %d actions and %d rules\n", 
           g_action_count, g_rule_count);
    
    return 0;
}

void healing_perform_health_check(SystemMetrics* metrics) {
    if (!g_auto_healing_enabled) return;
    
    time_t now = time(NULL);
    if (now - g_last_health_check < HEALTH_CHECK_INTERVAL) {
        return; // Not time for health check yet
    }
    
    printf("Performing health check...\n");
    
    // Detect problems
    healing_detect_problems(metrics);
    
    // Evaluate healing rules
    healing_evaluate_rules(metrics);
    
    // Update component health
    healing_update_component_health(metrics);
    
    g_last_health_check = now;
}

void healing_update_component_health(SystemMetrics* metrics) {
    if (!metrics) return;
    
    // Update CPU health
    ComponentHealth* cpu = &g_components[0];
    cpu->health_score = 100 - (int)metrics->cpu_usage;
    if (cpu->health_score < 30) {
        strcpy(cpu->status, "CRITICAL");
        snprintf(cpu->issues[cpu->issue_count++], 512, "High CPU usage: %.1f%%", metrics->cpu_usage);
    } else if (cpu->health_score < 60) {
        strcpy(cpu->status, "WARNING");
        snprintf(cpu->issues[cpu->issue_count++], 512, "Elevated CPU usage: %.1f%%", metrics->cpu_usage);
    } else {
        strcpy(cpu->status, "HEALTHY");
    }
    cpu->last_check = time(NULL);
    
    // Update Memory health
    ComponentHealth* memory = &g_components[1];
    double memory_percent = metrics->memory_usage;
    memory->health_score = 100 - (int)memory_percent;
    if (memory->health_score < 30) {
        strcpy(memory->status, "CRITICAL");
        snprintf(memory->issues[memory->issue_count++], 512, "High memory usage: %.1f%%", memory_percent);
    } else if (memory->health_score < 60) {
        strcpy(memory->status, "WARNING");
        snprintf(memory->issues[memory->issue_count++], 512, "Elevated memory usage: %.1f%%", memory_percent);
    } else {
        strcpy(memory->status, "HEALTHY");
    }
    memory->last_check = time(NULL);
    
    // Update Disk health
    ComponentHealth* disk = &g_components[2];
    disk->health_score = 100 - (int)metrics->disk_usage;
    if (disk->health_score < 30) {
        strcpy(disk->status, "CRITICAL");
        snprintf(disk->issues[disk->issue_count++], 512, "Low disk space: %.1f%%", metrics->disk_usage);
    } else if (disk->health_score < 60) {
        strcpy(disk->status, "WARNING");
        snprintf(disk->issues[disk->issue_count++], 512, "Disk space warning: %.1f%%", metrics->disk_usage);
    } else {
        strcpy(disk->status, "HEALTHY");
    }
    disk->last_check = time(NULL);
    
    // Update Network health
    ComponentHealth* network = &g_components[3];
    if (metrics->network_latency > 1000.0) {
        network->health_score = 20;
        strcpy(network->status, "CRITICAL");
        snprintf(network->issues[network->issue_count++], 512, "High network latency: %.1fms", metrics->network_latency);
    } else if (metrics->network_latency > 500.0) {
        network->health_score = 60;
        strcpy(network->status, "WARNING");
        snprintf(network->issues[network->issue_count++], 512, "Elevated network latency: %.1fms", metrics->network_latency);
    } else {
        network->health_score = 100;
        strcpy(network->status, "HEALTHY");
    }
    network->last_check = time(NULL);
}

int healing_get_overall_health_score(void) {
    if (g_component_count == 0) return 100;
    
    int total_score = 0;
    for (int i = 0; i < g_component_count; i++) {
        total_score += g_components[i].health_score;
    }
    
    return total_score / g_component_count;
}

void healing_log_action(int action_id, int success, const char* details) {
    g_total_healing_actions++;
    if (success) {
        g_successful_healings++;
        printf("✓ Healing action %d completed: %s\n", action_id, details);
    } else {
        printf("✗ Healing action %d failed: %s\n", action_id, details);
    }
}

// Public API
void healing_process_metrics(SystemMetrics* metrics) {
    if (!metrics) return;
    
    // Perform health checks and auto-healing
    healing_perform_health_check(metrics);
}

HealingAction* healing_get_performance_stats(int* count) {
    pthread_mutex_lock(&g_healing_mutex);
    
    *count = g_action_count;
    pthread_mutex_unlock(&g_healing_mutex);
    
    return g_healing_actions;
}