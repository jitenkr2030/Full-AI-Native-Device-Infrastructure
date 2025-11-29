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

AutoAgent - Process Monitoring Module
Version: 1.0.0
*/

#include "processmonitor_module.h"
#include <sys/signal.h>
#include <dirent.h>

// Module state
static int processmonitor_initialized = 0;
static pthread_t monitoring_thread;
static pthread_mutex_t processmonitor_mutex = PTHREAD_MUTEX_INITIALIZER;
static int monitoring_active = 0;
static unsigned long long processes_scanned = 0;
static unsigned long long anomalies_detected = 0;

// Global process data caches
static DetailedProcessInfo* process_data = NULL;
static ProcessPolicyRule* policy_rules = NULL;
static ProcessAnomaly* anomaly_data = NULL;
static size_t process_data_count = 0;
static size_t policy_rules_count = 0;
static size_t anomaly_data_count = 0;

// Configuration
static MonitoringConfig monitoring_config = {
    .monitoring_enabled = 1,
    .monitoring_interval_seconds = 60,
    .alert_threshold_cpu = 90,
    .alert_threshold_memory = 90,
    .log_directory = "/var/log/autoagent/process"
};

// Module initialization
int processmonitor_init(void) {
    if (processmonitor_initialized) {
        printf("Process Monitor module already initialized\n");
        return 0;
    }

    printf("Process Monitor module: Initializing comprehensive process monitoring...\n");
    
    pthread_mutex_lock(&processmonitor_mutex);
    
    // Initialize data structures with dynamic allocation
    process_data = calloc(2048, sizeof(DetailedProcessInfo));
    policy_rules = calloc(64, sizeof(ProcessPolicyRule));
    anomaly_data = calloc(128, sizeof(ProcessAnomaly));
    
    if (!process_data || !policy_rules || !anomaly_data) {
        printf("Failed to allocate process monitor data structures\n");
        return -1;
    }
    
    process_data_count = 2048;
    policy_rules_count = 64;
    anomaly_data_count = 128;
    
    // Initialize default policy rules
    processmonitor_init_default_policies();
    
    printf("Process Monitor module: Initialized with %d policy rules\n", processmonitor_get_policy_count());
    
    // Start monitoring thread
    if (monitoring_config.monitoring_enabled) {
        if (pthread_create(&monitoring_thread, NULL, processmonitor_monitoring_thread, NULL) != 0) {
            printf("Process Monitor module: Failed to create monitoring thread\n");
            pthread_mutex_unlock(&processmonitor_mutex);
            return -1;
        }
        monitoring_active = 1;
        printf("Process Monitor module: Started background monitoring thread\n");
    }
    
    processmonitor_initialized = 1;
    pthread_mutex_unlock(&processmonitor_mutex);
    
    printf("Process Monitor module: Initialization completed successfully\n");
    return 0;
}

// Module cleanup
void processmonitor_cleanup(void) {
    if (!processmonitor_initialized) {
        return;
    }

    printf("Process Monitor module: Cleaning up...\n");
    
    pthread_mutex_lock(&processmonitor_mutex);
    
    // Stop monitoring thread
    if (monitoring_active) {
        monitoring_active = 0;
        pthread_join(monitoring_thread, NULL);
    }
    
    // Free dynamically allocated data structures
    if (process_data) {
        free(process_data);
        process_data = NULL;
    }
    if (policy_rules) {
        free(policy_rules);
        policy_rules = NULL;
    }
    if (anomaly_data) {
        free(anomaly_data);
        anomaly_data = NULL;
    }
    
    processmonitor_initialized = 0;
    pthread_mutex_unlock(&processmonitor_mutex);
    
    printf("Process Monitor module: Cleanup completed\n");
}

// Initialize default policy rules
void processmonitor_init_default_policies(void) {
    // Policy 1: Monitor high CPU usage processes
    strcpy(policy_rules[0].policy_name, "High CPU Monitor");
    strcpy(policy_rules[0].process_pattern, ".*");
    policy_rules[0].action_type = 0; // Monitor
    policy_rules[0].severity_level = 1; // Warning
    policy_rules[0].enabled = 1;
    // strcpy(policy_rules[0].description, "Monitor processes with high CPU usage"); // Field doesn't exist
    
    // Policy 2: Auto-kill suspicious processes
    strcpy(policy_rules[1].policy_name, "Suspicious Process Killer");
    strcpy(policy_rules[1].process_pattern, "(cmd\\.exe|powershell|nc|netcat)");
    policy_rules[1].action_type = 1; // Kill
    policy_rules[1].severity_level = 2; // Critical
    policy_rules[1].enabled = 1;
    // strcpy(policy_rules[1].description, "Auto-kill suspicious command-line processes"); // Field doesn't exist
    
    // Policy 3: Quarantine processes from temp directories
    strcpy(policy_rules[2].policy_name, "Temp Directory Quarantine");
    strcpy(policy_rules[2].process_pattern, "/tmp/.*|/var/tmp/.*");
    policy_rules[2].action_type = 2; // Quarantine
    policy_rules[2].severity_level = 2; // Critical
    policy_rules[2].enabled = 1;
    // strcpy(policy_rules[2].description, "Quarantine processes running from temporary directories"); // Field doesn't exist
}

// Background monitoring thread
void *processmonitor_monitoring_thread(void *arg) {
    while (monitoring_active) {
        pthread_mutex_lock(&processmonitor_mutex);
        
        // Scan all running processes
        int process_count = processmonitor_scan_all_processes();
        
        // Analyze processes for anomalies
        processmonitor_analyze_process_behaviors();
        
        // Execute policy rules
        processmonitor_execute_all_policies();
        
        processes_scanned += process_count;
        pthread_mutex_unlock(&processmonitor_mutex);
        
        sleep(monitoring_config.monitoring_interval_seconds);
    }
    
    return NULL;
}

// Process scanning functions
int processmonitor_scan_all_processes(void) {
    FILE *proc_dir = opendir("/proc");
    if (!proc_dir) {
        return -1;
    }
    
    int process_count = 0;
    struct dirent *entry;
    
    while ((entry = readdir(proc_dir)) != NULL && process_count < 4096) {
        // Check if entry is a process directory (numeric PID)
        if (entry->d_name[0] >= '0' && entry->d_name[0] <= '9') {
            int pid = atoi(entry->d_name);
            if (pid > 0) {
                processmonitor_read_proc_stats(entry->d_name, &process_data[process_count]);
                process_count++;
            }
        }
    }
    
    closedir(proc_dir);
    return process_count;
}

int processmonitor_read_proc_stats(const char *pid, DetailedProcessInfo *process_info) {
    char stat_file[512];
    snprintf(stat_file, sizeof(stat_file), "/proc/%s/stat", pid);
    
    FILE *stat = fopen(stat_file, "r");
    if (!stat) {
        return -1;
    }
    
    char stat_line[2048];
    if (fgets(stat_line, sizeof(stat_line), stat)) {
        char comm[256];
        char state;
        int ppid;
        unsigned long utime, stime, vsize, rss;
        
        sscanf(stat_line, "%d (%255[^)]) %c %d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu %*d %*d %*d %*d %*d %*d %*u %*u %ld %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d",
               &process_info->pid, comm, &state, &ppid, &utime, &stime, &vsize, &rss);
        
        process_info->pid = atoi(pid);
        strncpy(process_info->name, comm, sizeof(process_info->name));
        process_info->status[0] = state;
        process_info->status[1] = '\0';
        process_info->parent_pid = ppid;
        process_info->cpu_time_seconds = (utime + stime) / sysconf(_SC_CLK_TCK);
        process_info->virtual_memory_bytes = vsize;
        process_info->working_set_bytes = rss * sysconf(_SC_PAGESIZE);
        process_info->start_time = time(NULL) - (process_info->cpu_time_seconds / sysconf(_SC_CLK_TCK));
        
        // Get additional information
        processmonitor_get_process_cmdline(process_info->pid, process_info->command_line, sizeof(process_info->command_line));
        processmonitor_check_process_suspicious(process_info);
        processmonitor_calculate_process_score(process_info);
    }
    
    fclose(stat);
    return 0;
}

int processmonitor_get_process_cmdline(int pid, char *cmdline, size_t size) {
    char cmdline_file[512];
    snprintf(cmdline_file, sizeof(cmdline_file), "/proc/%d/cmdline", pid);
    
    FILE *cmdline_f = fopen(cmdline_file, "r");
    if (!cmdline_f) {
        return -1;
    }
    
    if (fgets(cmdline, size, cmdline_f)) {
        // Replace null bytes with spaces
        for (char *p = cmdline; *p; p++) {
            if (*p == '\0') {
                *p = ' ';
            }
        }
    } else {
        strcpy(cmdline, "");
    }
    
    fclose(cmdline_f);
    return 0;
}

int processmonitor_get_process_details(int pid, DetailedProcessInfo *process_info) {
    char pid_str[16];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);
    
    pthread_mutex_lock(&processmonitor_mutex);
    int result = processmonitor_read_proc_stats(pid_str, process_info);
    pthread_mutex_unlock(&processmonitor_mutex);
    
    return result;
}

// Suspicious activity detection
int processmonitor_check_process_suspicious(DetailedProcessInfo *process_info) {
    int suspicious_flags = 0;
    
    // Check for common suspicious patterns
    if (strstr(process_info->command_line, "wget ") || 
        strstr(process_info->command_line, "curl ") ||
        strstr(process_info->command_line, "nc ") ||
        strstr(process_info->command_line, "netcat ")) {
        suspicious_flags |= 0x0001; // Network download tool
    }
    
    if (strstr(process_info->command_line, "/tmp/") || 
        strstr(process_info->command_line, "/var/tmp/") ||
        strstr(process_info->command_line, "\\\\temp\\\\")) {
        suspicious_flags |= 0x0002; // Running from temp directory
    }
    
    if (strstr(process_info->command_line, "chmod +x ") ||
        strstr(process_info->command_line, "chmod 777 ")) {
        suspicious_flags |= 0x0004; // Privilege escalation
    }
    
    if (process_info->memory_usage_bytes > 1000000000) { // > 1GB
        suspicious_flags |= 0x0008; // High memory usage
    }
    
    if (process_info->cpu_usage_percent > 95.0) {
        suspicious_flags |= 0x0010; // High CPU usage
    }
    
    if (process_info->status[0] == 'Z') {
        suspicious_flags |= 0x0020; // Zombie process
    }
    
    // Check for processes running without parent
    if (process_info->parent_pid == 1 && process_info->pid != 1) {
        suspicious_flags |= 0x0040; // Orphaned process
    }
    
    // Check for processes with unusual names
    if (strstr(process_info->name, ".") == NULL && 
        strlen(process_info->name) > 0 &&
        strcmp(process_info->name, "autoagent") != 0) {
        // Process name without extension might be suspicious
    }
    
    process_info->suspicious_flags = suspicious_flags;
    
    // Calculate trust score based on suspicious flags
    double trust_score = 1.0;
    if (suspicious_flags & 0x0001) trust_score -= 0.3; // Network tools
    if (suspicious_flags & 0x0002) trust_score -= 0.3; // Temp directory
    if (suspicious_flags & 0x0004) trust_score -= 0.4; // Privilege escalation
    if (suspicious_flags & 0x0008) trust_score -= 0.2; // High memory
    if (suspicious_flags & 0x0010) trust_score -= 0.2; // High CPU
    if (suspicious_flags & 0x0020) trust_score -= 0.5; // Zombie
    if (suspicious_flags & 0x0040) trust_score -= 0.3; // Orphaned
    
    process_info->trust_score = trust_score;
    
    return suspicious_flags;
}

int processmonitor_calculate_process_score(DetailedProcessInfo *process_info) {
    double score = 0.0;
    
    // Base score from trust score
    score += process_info->trust_score * 50.0;
    
    // Add points for CPU usage
    if (process_info->cpu_usage_percent > 80.0) {
        score += 10.0;
    }
    
    // Add points for memory usage
    if (process_info->memory_usage_bytes > 500000000) { // > 500MB
        score += 10.0;
    }
    
    // Add points for suspicious flags
    int flag_count = 0;
    unsigned int flags = process_info->suspicious_flags;
    while (flags) {
        flag_count += flags & 1;
        flags >>= 1;
    }
    score += flag_count * 15.0;
    
    // Cap score at 100
    if (score > 100.0) {
        score = 100.0;
    }
    
    // process_info->risk_score = (int)score; // Field doesn't exist
    return 0;
}

// Policy execution
int processmonitor_execute_all_policies(void) {
    for (int i = 0; i < 128; i++) {
        if (policy_rules[i].enabled && policy_rules[i].policy_name[0] != '\0') {
            for (int j = 0; j < 4096; j++) {
                if (process_data[j].pid > 0) {
                    processmonitor_execute_policy_on_process(&process_data[j], &policy_rules[i]);
                }
            }
        }
    }
    return 0;
}

int processmonitor_execute_policy_on_process(DetailedProcessInfo *process_info, ProcessPolicyRule *rule) {
    // Simple pattern matching (in practice, you'd want regex)
    if (strstr(process_info->command_line, rule->process_pattern) ||
        strstr(process_info->name, rule->process_pattern) ||
        strstr(process_info->executable_path, rule->process_pattern)) {
        
        switch (rule->action_type) {
            case 0: // Monitor
                // Just log the matching process
                printf("Process Monitor: Policy '%s' matched process %s (PID: %d)\n", 
                       rule->policy_name, process_info->name, process_info->pid);
                break;
                
            case 1: // Kill
                if (rule->auto_execute) {
                    printf("Process Monitor: Auto-killing process %s (PID: %d) by policy '%s'\n",
                           process_info->name, process_info->pid, rule->policy_name);
                    processmonitor_kill_process(process_info->pid, "Auto-kill by policy");
                }
                break;
                
            case 2: // Quarantine
                printf("Process Monitor: Quarantining process %s (PID: %d) by policy '%s'\n",
                       process_info->name, process_info->pid, rule->policy_name);
                // Quarantine implementation would go here
                break;
                
            case 3: // Notify
                printf("Process Monitor: Notification for process %s (PID: %d) by policy '%s'\n",
                       process_info->name, process_info->pid, rule->policy_name);
                break;
        }
        
        rule->execution_count++;
        rule->last_execution = time(NULL);
        return 0;
    }
    
    return -1;
}

// Anomaly detection
int processmonitor_analyze_process_behaviors(void) {
    int anomaly_count = 0;
    
    for (int i = 0; i < 4096 && anomaly_count < 256; i++) {
        if (process_data[i].pid > 0) {
            ProcessAnomaly anomaly;
            
            // Check for various anomaly types
            if (processmonitor_detect_process_anomaly(&process_data[i], &anomaly)) {
                memcpy(&anomaly_data[anomaly_count], &anomaly, sizeof(ProcessAnomaly));
                anomaly_count++;
                anomalies_detected++;
            }
        }
    }
    
    return anomaly_count;
}

int processmonitor_detect_process_anomaly(DetailedProcessInfo *process_info, ProcessAnomaly *anomaly) {
    time_t current_time = time(NULL);
    
    // Anomaly 1: Process with extremely high CPU usage
    if (process_info->cpu_usage_percent > 98.0) {
        strcpy(anomaly->category, "performance");
        strcpy(anomaly->description, "Process with extremely high CPU usage");
        sprintf(anomaly->evidence, "CPU usage: %.2f%%", process_info->cpu_usage_percent);
        anomaly->severity_score = 0.8;
        anomaly->requires_action = 1;
        anomaly->process_pid = process_info->pid;
        strcpy(anomaly->process_name, process_info->name);
        strcpy(anomaly->source_module, "Process Monitor");
        anomaly->detection_time = current_time;
        return 1;
    }
    
    // Anomaly 2: Zombie process
    if (process_info->status[0] == 'Z') {
        strcpy(anomaly->category, "system");
        strcpy(anomaly->description, "Zombie process detected");
        sprintf(anomaly->evidence, "Process status: Z, Parent PID: %d", process_info->parent_pid);
        anomaly->severity_score = 0.6;
        anomaly->requires_action = 1;
        anomaly->process_pid = process_info->pid;
        strcpy(anomaly->process_name, process_info->name);
        strcpy(anomaly->source_module, "Process Monitor");
        anomaly->detection_time = current_time;
        return 1;
    }
    
    // Anomaly 3: Orphaned process
    if (process_info->parent_pid == 1 && process_info->pid != 1) {
        strcpy(anomaly->category, "system");
        strcpy(anomaly->description, "Orphaned process detected");
        sprintf(anomaly->evidence, "Parent PID: %d (init), Process running independently", process_info->parent_pid);
        anomaly->severity_score = 0.7;
        anomaly->requires_action = 1;
        anomaly->process_pid = process_info->pid;
        strcpy(anomaly->process_name, process_info->name);
        strcpy(anomaly->source_module, "Process Monitor");
        anomaly->detection_time = current_time;
        return 1;
    }
    
    // Anomaly 4: High memory usage process
    if (process_info->memory_usage_bytes > 2000000000) { // > 2GB
        strcpy(anomaly->category, "performance");
        strcpy(anomaly->description, "Process with excessive memory usage");
        sprintf(anomaly->evidence, "Memory usage: %lu bytes (%.2f GB)", 
                process_info->memory_usage_bytes, process_info->memory_usage_bytes / 1024.0 / 1024.0 / 1024.0);
        anomaly->severity_score = 0.6;
        anomaly->requires_action = 1;
        anomaly->process_pid = process_info->pid;
        strcpy(anomaly->process_name, process_info->name);
        strcpy(anomaly->source_module, "Process Monitor");
        anomaly->detection_time = current_time;
        return 1;
    }
    
    // Anomaly 5: Suspicious process behavior
    if (process_info->suspicious_flags & 0x0007) { // Network tools, temp directory, privilege escalation
        strcpy(anomaly->category, "security");
        strcpy(anomaly->description, "Process exhibiting suspicious behavior");
        sprintf(anomaly->evidence, "Suspicious flags: 0x%X, Trust score: %.2f", 
                process_info->suspicious_flags, process_info->trust_score);
        anomaly->severity_score = 0.9;
        anomaly->requires_action = 1;
        anomaly->process_pid = process_info->pid;
        strcpy(anomaly->process_name, process_info->name);
        strcpy(anomaly->source_module, "Process Monitor");
        anomaly->detection_time = current_time;
        return 1;
    }
    
    return 0;
}

// Public API functions
int processmonitor_get_all_processes(DetailedProcessInfo *processes, int max_processes) {
    pthread_mutex_lock(&processmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 4096 && count < max_processes; i++) {
        if (process_data[i].pid > 0) {
            memcpy(&processes[count], &process_data[i], sizeof(DetailedProcessInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&processmonitor_mutex);
    return count;
}

int processmonitor_monitor_resources(int pid, double *cpu_usage, unsigned long long *memory_usage) {
    char pid_str[16];
    snprintf(pid_str, sizeof(pid_str), "%d", pid);
    
    // Simple resource monitoring using /proc/<pid>/stat
    char stat_file[512];
    snprintf(stat_file, sizeof(stat_file), "/proc/%s/stat", pid_str);
    
    FILE *stat = fopen(stat_file, "r");
    if (!stat) {
        return -1;
    }
    
    char stat_line[2048];
    if (fgets(stat_line, sizeof(stat_line), stat)) {
        char comm[256];
        char state;
        unsigned long utime, stime, vsize, rss;
        
        sscanf(stat_line, "%d (%255[^)]) %c %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu %*d %*d %*d %*d %*d %*d %*u %*u %ld %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d",
               &pid, comm, &state, &utime, &stime, &vsize, &rss);
        
        *cpu_usage = (utime + stime) / sysconf(_SC_CLK_TCK);
        *memory_usage = vsize;
    }
    
    fclose(stat);
    return 0;
}

int processmonitor_get_anomalies(ProcessAnomaly *anomalies, int max_anomalies) {
    pthread_mutex_lock(&processmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 256 && count < max_anomalies; i++) {
        if (anomaly_data[i].category[0] != '\0') {
            memcpy(&anomalies[count], &anomaly_data[i], sizeof(ProcessAnomaly));
            count++;
        }
    }
    
    pthread_mutex_unlock(&processmonitor_mutex);
    return count;
}

int processmonitor_kill_process(int pid, char *reason) {
    if (pid <= 1 || pid == getpid()) {
        return -1; // Don't kill critical processes
    }
    
    // First try SIGTERM for graceful shutdown
    if (kill(pid, SIGTERM) == 0) {
        printf("Process Monitor: Sent SIGTERM to process %d (%s)\n", pid, reason);
        sleep(2);
        
        // Check if process is still running
        if (kill(pid, 0) == 0) {
            // Process still running, send SIGKILL
            if (kill(pid, SIGKILL) == 0) {
                printf("Process Monitor: Sent SIGKILL to process %d (%s)\n", pid, reason);
                return 0;
            }
        } else {
            printf("Process Monitor: Process %d terminated gracefully\n", pid);
            return 0;
        }
    }
    
    return -1;
}

int processmonitor_get_policy_rules(ProcessPolicyRule *rules, int max_rules) {
    pthread_mutex_lock(&processmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 128 && count < max_rules; i++) {
        if (policy_rules[i].policy_name[0] != '\0') {
            memcpy(&rules[count], &policy_rules[i], sizeof(ProcessPolicyRule));
            count++;
        }
    }
    
    pthread_mutex_unlock(&processmonitor_mutex);
    return count;
}

int processmonitor_add_policy_rule(ProcessPolicyRule *rule) {
    pthread_mutex_lock(&processmonitor_mutex);
    
    // Find empty slot
    for (int i = 0; i < 128; i++) {
        if (policy_rules[i].policy_name[0] == '\0') {
            memcpy(&policy_rules[i], rule, sizeof(ProcessPolicyRule));
            policy_rules[i].creation_time = time(NULL);
            pthread_mutex_unlock(&processmonitor_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&processmonitor_mutex);
    return -1; // No space available
}

int processmonitor_execute_policy(const char *policy_name) {
    pthread_mutex_lock(&processmonitor_mutex);
    
    for (int i = 0; i < 128; i++) {
        if (strcmp(policy_rules[i].policy_name, policy_name) == 0) {
            for (int j = 0; j < 4096; j++) {
                if (process_data[j].pid > 0) {
                    processmonitor_execute_policy_on_process(&process_data[j], &policy_rules[i]);
                }
            }
            pthread_mutex_unlock(&processmonitor_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&processmonitor_mutex);
    return -1; // Policy not found
}

int processmonitor_remove_policy_rule(const char *policy_name) {
    pthread_mutex_lock(&processmonitor_mutex);
    
    for (int i = 0; i < 128; i++) {
        if (strcmp(policy_rules[i].policy_name, policy_name) == 0) {
            memset(&policy_rules[i], 0, sizeof(ProcessPolicyRule));
            pthread_mutex_unlock(&processmonitor_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&processmonitor_mutex);
    return -1; // Policy not found
}

// Helper functions
int processmonitor_get_policy_count(void) {
    int count = 0;
    for (int i = 0; i < 128; i++) {
        if (policy_rules[i].policy_name[0] != '\0') {
            count++;
        }
    }
    return count;
}

// Status functions
int processmonitor_get_status(void) {
    return processmonitor_initialized ? 1 : 0;
}

int processmonitor_get_process_count(void) {
    pthread_mutex_lock(&processmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 4096; i++) {
        if (process_data[i].pid > 0) {
            count++;
        }
    }
    
    pthread_mutex_unlock(&processmonitor_mutex);
    return count;
}

int processmonitor_get_monitoring_active(void) {
    return monitoring_active;
}

void processmonitor_get_monitoring_statistics(unsigned long long *processes_scan, unsigned long long *anomalies_det) {
    pthread_mutex_lock(&processmonitor_mutex);
    *processes_scan = processes_scanned;
    *anomalies_det = anomalies_detected;
    pthread_mutex_unlock(&processmonitor_mutex);
}