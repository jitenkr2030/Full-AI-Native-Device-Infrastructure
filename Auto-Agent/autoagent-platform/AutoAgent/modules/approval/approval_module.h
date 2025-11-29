/*
Copyright 2025 AutoAgent Development Team

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

	http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

AutoAgent - Intelligent System Management Agent
Version: 1.0.0
*/

#if !defined(__ApprovalModule__)
#define __ApprovalModule__

#include <pthread.h>
#include <time.h>
#include "../../src/autoagent_defines.h"

#ifdef __cplusplus
extern "C" {
#endif

// Command approval workflow module initialization and control
int approval_init(void);
int approval_cleanup(void);

// Workflow management
int approval_create_workflow(const char* name, const char* command_pattern, int required_approvers);
int approval_delete_workflow(int workflow_id);
int approval_get_workflow(int workflow_id, CommandWorkflow* workflow);
int approval_get_all_workflows(CommandWorkflow* workflows, int max_workflows);
int approval_activate_workflow(int workflow_id, int active);
int approval_update_workflow(int workflow_id, CommandWorkflow* workflow);

// Command approval requests
int approval_request_approval(const char* requesting_user, const char* command, const char* parameters);
int approval_get_approval_status(int approval_id, CommandApproval* status);
int approval_get_user_approvals(const char* user_id, CommandApproval* approvals, int max_approvals);
int approval_get_pending_approvals(CommandApproval* approvals, int max_approvals);
int approval_cancel_request(int approval_id);

// Approval decision making
int approval_approve_command(int approval_id, const char* approver_id, const char* notes);
int approval_reject_command(int approval_id, const char* approver_id, const char* reason);
int approval_escalate_request(int approval_id, const char* target_user);

// Approver user management
int approval_add_approver_user(const char* user_id, const char* user_name, int permission_level);
int approval_remove_approver_user(const char* user_id);
int approval_get_approver_user(const char* user_id, ApproverUser* user);
int approval_get_all_approvers(ApproverUser* users, int max_users);
int approval_update_user_permissions(const char* user_id, int permission_level);

// Workflow configuration and automation
int approval_set_workflow_timeout(int workflow_id, int timeout_seconds);
int approval_enable_auto_approve(int workflow_id, int auto_approve_enabled);
int approval_set_escalation(int workflow_id, int escalation_enabled, const char* escalation_target);
int approval_add_approver_to_workflow(int workflow_id, const char* user_id);

// Notification and callbacks
typedef void (*ApprovalRequestCallback)(int approval_id, const char* user_id, const char* command);
typedef void (*ApprovalDecisionCallback)(int approval_id, const char* decision, const char* approver_id);
int approval_register_request_callback(ApprovalRequestCallback callback);
int approval_register_decision_callback(ApprovalDecisionCallback callback);

// Audit and logging
void approval_get_audit_log(time_t start_time, time_t end_time);
int approval_export_audit_log(const char* filename, time_t start_time, time_t end_time);
void approval_get_statistics(int* total_requests, int* approved_count, int* rejected_count, double* avg_approval_time);

// Utility functions
void approval_log_workflow_info(CommandWorkflow* workflow);
void approval_log_approval_info(CommandApproval* approval);
const char* approval_status_to_string(int status);
const char* approval_priority_to_string(int priority);
int approval_has_permission(const char* user_id, int workflow_id, int action);

#ifdef __cplusplus
}
#endif

#endif // __ApprovalModule__