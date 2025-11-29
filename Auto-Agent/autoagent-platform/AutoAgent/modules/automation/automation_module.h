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

AutoAgent - Automation & Scripting Engine Module
Version: 1.0.0
*/

#if !defined(__AutomationModule__)
#define __AutomationModule__

#include "../../src/autoagent_defines.h"

// Module initialization and cleanup
int automation_init(void);
void automation_cleanup(void);
int automation_is_initialized(void);

// Task Scheduler Functions
int automation_create_scheduled_task(ScheduledTask* task);
int automation_update_scheduled_task(int task_id, ScheduledTask* task);
int automation_delete_scheduled_task(int task_id);
int automation_enable_task(int task_id);
int automation_disable_task(int task_id);
int automation_execute_task(int task_id);
int automation_get_all_tasks(ScheduledTask** tasks, int* count);
int automation_get_task_status(int task_id, TaskExecution* execution);
int automation_get_task_logs(int task_id, char** logs, int* log_count);

// Event Trigger Functions
int automation_create_event_trigger(EventTrigger* trigger);
int automation_update_event_trigger(int trigger_id, EventTrigger* trigger);
int automation_delete_event_trigger(int trigger_id);
int automation_get_all_triggers(EventTrigger** triggers, int* count);
int automation_test_trigger(int trigger_id);
int automation_process_event(const char* event_type, const char* event_data, double event_value);

// Script Engine Functions
int automation_create_script(ScriptDefinition* script);
int automation_update_script(int script_id, ScriptDefinition* script);
int automation_delete_script(int script_id);
int automation_execute_script(int script_id, const char* parameters, char** output, int* exit_code);
int automation_terminate_script_execution(int execution_id);
int automation_get_script_status(int script_id, ScriptExecutionLog* execution);
int automation_get_script_logs(int script_id, char** logs, int* log_count);
int automation_get_script_output(int script_id, char** output);
int automation_validate_script(int script_id, char** validation_result);

// Script Library Functions
int automation_get_script_library(ScriptLibraryEntry** entries, int* count);
int automation_download_script_from_library(int library_id, const char* destination_path);
int automation_upload_script_to_library(ScriptLibraryEntry* entry, const char* script_content);
int automation_update_library_script(int library_id, const char* script_content);
int automation_delete_library_script(int library_id);
int automation_get_script_categories(char*** categories, int* category_count);
int automation_search_library(const char* search_term, ScriptLibraryEntry** results, int* result_count);

// Predefined Script Library Entries
int automation_clear_cache_script(const char* target_path);
int automation_restart_service_script(const char* service_name);
int automation_kill_malicious_process_script(const char* process_name);
int automation_reset_network_script(void);
int automation_clean_disk_script(const char* target_directory);

// Script Interpreter Management
int automation_register_interpreter(ScriptInterpreter* interpreter);
int automation_check_interpreter_availability(const char* interpreter_name);
int automation_get_all_interpreters(ScriptInterpreter** interpreters, int* count);
int automation_validate_interpreter(int interpreter_id);

// Automation Workflow Functions
int automation_create_workflow(AutomationWorkflow* workflow);
int automation_update_workflow(int workflow_id, AutomationWorkflow* workflow);
int automation_delete_workflow(int workflow_id);
int automation_execute_workflow(int workflow_id);
int automation_rollback_workflow(int workflow_id);
int automation_get_workflow_status(int workflow_id, AutomationWorkflow* workflow);
int automation_get_workflow_history(int workflow_id, TaskExecution** executions, int* execution_count);

// Event Processing and Triggering
int automation_process_cpu_threshold(double cpu_usage);
int automation_process_usb_event(const char* device_info);
int automation_process_network_event(const char* network_status);
int automation_process_disk_event(const char* disk_status);
int automation_process_security_event(const char* security_event);

// Configuration Management
int automation_get_configuration(AutomationConfig* config);
int automation_set_configuration(AutomationConfig* config);
int automation_get_status(AutomationConfig* status);
int automation_start_services(void);
int automation_stop_services(void);
int automation_reset_configuration(void);
int automation_clear_execution_logs(void);

// Monitoring and Statistics
int automation_get_execution_statistics(int* total_executions, int* success_count, int* failure_count);
int automation_get_performance_metrics(double* avg_execution_time, double* peak_memory_usage, int* active_processes);
int automation_get_resource_usage(unsigned long long* cpu_time, unsigned long long* memory_usage, int* io_operations);

// Built-in Predefined Scripts
char* automation_get_clear_cache_script(void);
char* automation_get_restart_service_script(void);
char* automation_get_kill_process_script(void);
char* automation_get_network_reset_script(void);
char* automation_get_disk_cleanup_script(void);

// Script Execution Helpers
int automation_execute_bash_script(const char* script_content, const char* parameters, char** output, int* exit_code);
int automation_execute_python_script(const char* script_content, const char* parameters, char** output, int* exit_code);
int automation_execute_nodejs_script(const char* script_content, const char* parameters, char** output, int* exit_code);
int automation_execute_powershell_script(const char* script_content, const char* parameters, char** output, int* exit_code);

// Sandboxing and Security
int automation_setup_sandbox_environment(int script_id);
int automation_validate_script_security(int script_id, char** security_report);
int automation_quarantine_script(int script_id, const char* reason);
int automation_restore_script_from_quarantine(int script_id);

// Cron-style Scheduling
int automation_parse_cron_expression(const char* cron_expr, struct tm* next_execution);
int automation_schedule_cron_task(const char* cron_expr, int script_id, const char* parameters);
int automation_list_cron_tasks(char** task_list, int* task_count);

#endif // __AutomationModule__