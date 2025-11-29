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

#if !defined(__ProcessMonitorModule__)
#define __ProcessMonitorModule__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "../../src/autoagent_defines.h"

// Module initialization function
int processmonitor_init(void);

// Module cleanup function
void processmonitor_cleanup(void);

// Process monitoring functions
int processmonitor_get_all_processes(DetailedProcessInfo *processes, int max_processes);
int processmonitor_get_process_details(int pid, DetailedProcessInfo *process_info);
int processmonitor_monitor_resources(int pid, double *cpu_usage, unsigned long long *memory_usage);
int processmonitor_get_anomalies(ProcessAnomaly *anomalies, int max_anomalies);
int processmonitor_kill_process(int pid, char *reason);

// Policy management functions
int processmonitor_get_policy_rules(ProcessPolicyRule *rules, int max_rules);
int processmonitor_add_policy_rule(ProcessPolicyRule *rule);
int processmonitor_execute_policy(const char *policy_name);
int processmonitor_remove_policy_rule(const char *policy_name);

// Background monitoring
void *processmonitor_monitoring_thread(void *arg);

// Utility functions
int processmonitor_read_proc_stats(const char *pid, DetailedProcessInfo *process_info);
int processmonitor_get_process_cmdline(int pid, char *cmdline, size_t size);
int processmonitor_check_process_suspicious(DetailedProcessInfo *process_info);
int processmonitor_analyze_process_behavior(DetailedProcessInfo *process_info);
int processmonitor_calculate_process_score(DetailedProcessInfo *process_info);
int processmonitor_check_digital_signature(const char *file_path, char *signature);
int processmonitor_match_policy_rule(DetailedProcessInfo *process_info, ProcessPolicyRule *rule);

// Status and statistics
int processmonitor_get_status(void);
int processmonitor_get_process_count(void);
int processmonitor_get_monitoring_active(void);
void processmonitor_get_monitoring_statistics(unsigned long long *processes_scanned, unsigned long long *anomalies_detected);

#endif // __ProcessMonitorModule__