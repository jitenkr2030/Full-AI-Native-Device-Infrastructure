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

#include "approval_module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>

// Global state variables
static int g_approval_initialized = 0;
static pthread_mutex_t g_approval_mutex = PTHREAD_MUTEX_INITIALIZER;
static CommandWorkflow g_workflows[32];  // Support up to 32 workflows
static int g_workflow_count = 0;
static int g_next_workflow_id = 1;
static CommandApproval g_approvals[128];  // Support up to 128 approval requests
static int g_approval_count = 0;
static int g_next_approval_id = 1;
static ApproverUser g_approver_users[64];  // Support up to 64 approver users
static int g_approver_count = 0;
static int g_next_user_id = 1;

// Statistics
static int g_total_requests = 0;
static int g_approved_count = 0;
static int g_rejected_count = 0;
static unsigned long long g_total_approval_time = 0;

// Callbacks
static ApprovalRequestCallback g_request_callback = NULL;
static ApprovalDecisionCallback g_decision_callback = NULL;

// Approval monitoring thread
static pthread_t g_approval_thread;
static int g_approval_thread_running = 0;

int approval_init(void) {
    if (g_approval_initialized) {
        printf("Command Approval module already initialized\n");
        return 0;
    }
    
    printf("Initializing Command Approval module (Phase 2)...\n");
    
    // Initialize workflows
    memset(g_workflows, 0, sizeof(g_workflows));
    for (int i = 0; i < 32; i++) {
        g_workflows[i].workflow_id = -1;  // Mark as unused
    }
    
    // Initialize approvals
    memset(g_approvals, 0, sizeof(g_approvals));
    for (int i = 0; i < 128; i++) {
        g_approvals[i].approval_id = -1;  // Mark as unused
    }
    
    // Initialize approver users
    memset(g_approver_users, 0, sizeof(g_approver_users));
    for (int i = 0; i < 64; i++) {
        strcpy(g_approver_users[i].user_id, "");
    }
    
    g_approval_initialized = 1;
    g_workflow_count = 0;
    g_approval_count = 0;
    g_approver_count = 0;
    g_total_requests = 0;
    g_approved_count = 0;
    g_rejected_count = 0;
    g_total_approval_time = 0;
    
    // Create default workflow for all commands
    approval_create_workflow("Default Security", ".*", 1);
    
    // Create default admin user
    approval_add_approver_user("admin", "Administrator", 5);
    
    printf("Command Approval module initialized successfully\n");
    printf("Command Approval module: Max workflows: 32\n");
    printf("Command Approval module: Max approval requests: 128\n");
    printf("Command Approval module: Max approver users: 64\n");
    
    return 0;
}

int approval_cleanup(void) {
    if (!g_approval_initialized) {
        return 0;
    }
    
    g_approval_initialized = 0;
    g_approval_thread_running = 0;
    pthread_mutex_destroy(&g_approval_mutex);
    
    printf("Command Approval module cleaned up\n");
    printf("Command Approval module: Total requests: %d\n", g_total_requests);
    printf("Command Approval module: Approved: %d, Rejected: %d\n", g_approved_count, g_rejected_count);
    
    return 0;
}

int approval_create_workflow(const char* name, const char* command_pattern, int required_approvers) {
    if (!g_approval_initialized || !name || !command_pattern) {
        return -1;
    }
    
    if (required_approvers <= 0 || required_approvers > 16) {
        required_approvers = 1;  // Default to 1 approver
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    // Find available workflow slot
    int workflow_index = -1;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == -1) {
            workflow_index = i;
            break;
        }
    }
    
    if (workflow_index == -1) {
        pthread_mutex_unlock(&g_approval_mutex);
        printf("Command Approval: No available workflow slots\n");
        return -1;
    }
    
    // Create new workflow
    CommandWorkflow* workflow = &g_workflows[workflow_index];
    workflow->workflow_id = g_next_workflow_id++;
    strncpy(workflow->workflow_name, name, sizeof(workflow->workflow_name) - 1);
    strncpy(workflow->command_pattern, command_pattern, sizeof(workflow->command_pattern) - 1);
    workflow->required_approvers = required_approvers;
    workflow->timeout_seconds = 3600;  // 1 hour default
    workflow->auto_approve_enabled = 0;
    workflow->escalation_enabled = 0;
    strcpy(workflow->escalation_target, "");
    strncpy(workflow->workflow_description, "Auto-generated workflow", sizeof(workflow->workflow_description) - 1);
    workflow->active = 1;
    workflow->created_time = time(NULL);
    
    // Add admin as default approver if available
    if (g_approver_count > 0) {
        strncpy(workflow->approver_list[0], g_approver_users[0].user_id, sizeof(workflow->approver_list[0]) - 1);
    }
    
    g_workflow_count++;
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Created workflow #%d: %s\n", workflow->workflow_id, name);
    printf("Command Approval: Pattern: %s, Required approvers: %d\n", command_pattern, required_approvers);
    
    return workflow->workflow_id;
}

int approval_delete_workflow(int workflow_id) {
    if (!g_approval_initialized || workflow_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == workflow_id) {
            workflow = &g_workflows[i];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    workflow->workflow_id = -1;  // Mark as deleted
    g_workflow_count--;
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Deleted workflow #%d\n", workflow_id);
    return 0;
}

int approval_get_workflow(int workflow_id, CommandWorkflow* workflow) {
    if (!g_approval_initialized || !workflow || workflow_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandWorkflow* target = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == workflow_id) {
            target = &g_workflows[i];
            break;
        }
    }
    
    if (!target) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    *workflow = *target;
    
    pthread_mutex_unlock(&g_approval_mutex);
    return 0;
}

int approval_get_all_workflows(CommandWorkflow* workflows, int max_workflows) {
    if (!g_approval_initialized || !workflows || max_workflows <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    int count = 0;
    for (int i = 0; i < 32 && count < max_workflows; i++) {
        if (g_workflows[i].workflow_id > 0) {
            workflows[count] = g_workflows[i];
            count++;
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    return count;
}

int approval_activate_workflow(int workflow_id, int active) {
    if (!g_approval_initialized || workflow_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == workflow_id) {
            workflow = &g_workflows[i];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    workflow->active = active;
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: %s workflow #%d\n", active ? "Activated" : "Deactivated", workflow_id);
    return 0;
}

int approval_request_approval(const char* requesting_user, const char* command, const char* parameters) {
    if (!g_approval_initialized || !requesting_user || !command) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    // Find matching workflow
    CommandWorkflow* matching_workflow = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id > 0 && g_workflows[i].active) {
            // Simple pattern matching (in real implementation, would use regex)
            if (strstr(command, g_workflows[i].command_pattern) != NULL) {
                matching_workflow = &g_workflows[i];
                break;
            }
        }
    }
    
    if (!matching_workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        printf("Command Approval: No matching workflow for command: %s\n", command);
        return 0;  // No workflow needed
    }
    
    // Check for auto-approve
    if (matching_workflow->auto_approve_enabled && matching_workflow->required_approvers == 0) {
        pthread_mutex_unlock(&g_approval_mutex);
        printf("Command Approval: Auto-approved command: %s\n", command);
        g_approved_count++;
        g_total_requests++;
        return 0;
    }
    
    // Find available approval slot
    int approval_index = -1;
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id == -1) {
            approval_index = i;
            break;
        }
    }
    
    if (approval_index == -1) {
        pthread_mutex_unlock(&g_approval_mutex);
        printf("Command Approval: No available approval slots\n");
        return -1;
    }
    
    // Create new approval request
    CommandApproval* approval = &g_approvals[approval_index];
    approval->approval_id = g_next_approval_id++;
    approval->workflow_id = matching_workflow->workflow_id;
    strncpy(approval->requesting_user, requesting_user, sizeof(approval->requesting_user) - 1);
    strncpy(approval->command, command, sizeof(approval->command) - 1);
    if (parameters) {
        strncpy(approval->parameters, parameters, sizeof(approval->parameters) - 1);
    } else {
        strcpy(approval->parameters, "");
    }
    approval->request_time = time(NULL);
    approval->expiry_time = approval->request_time + matching_workflow->timeout_seconds;
    approval->status = 0;  // Pending
    strcpy(approval->approval_notes, "");
    approval->approver_count = 0;
    approval->current_approvals = 0;
    approval->required_approvals = matching_workflow->required_approvers;
    approval->priority_level = 1;  // Medium priority
    
    g_approval_count++;
    g_total_requests++;
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Created approval request #%d for workflow #%d\n", 
           approval->approval_id, matching_workflow->workflow_id);
    printf("Command Approval: Command: %s\n", command);
    printf("Command Approval: Requesting user: %s\n", requesting_user);
    printf("Command Approval: Required approvals: %d\n", approval->required_approvals);
    
    if (g_request_callback) {
        g_request_callback(approval->approval_id, requesting_user, command);
    }
    
    return approval->approval_id;
}

int approval_get_approval_status(int approval_id, CommandApproval* status) {
    if (!g_approval_initialized || !status || approval_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandApproval* approval = NULL;
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id == approval_id) {
            approval = &g_approvals[i];
            break;
        }
    }
    
    if (!approval) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    *status = *approval;
    
    pthread_mutex_unlock(&g_approval_mutex);
    return 0;
}

int approval_get_user_approvals(const char* user_id, CommandApproval* approvals, int max_approvals) {
    if (!g_approval_initialized || !user_id || !approvals || max_approvals <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    int count = 0;
    for (int i = 0; i < 128 && count < max_approvals; i++) {
        if (g_approvals[i].approval_id > 0 && 
            strcmp(g_approvals[i].requesting_user, user_id) == 0) {
            approvals[count] = g_approvals[i];
            count++;
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    return count;
}

int approval_get_pending_approvals(CommandApproval* approvals, int max_approvals) {
    if (!g_approval_initialized || !approvals || max_approvals <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    int count = 0;
    for (int i = 0; i < 128 && count < max_approvals; i++) {
        if (g_approvals[i].approval_id > 0 && g_approvals[i].status == 0) {  // Pending
            approvals[count] = g_approvals[i];
            count++;
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    return count;
}

int approval_cancel_request(int approval_id) {
    if (!g_approval_initialized || approval_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandApproval* approval = NULL;
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id == approval_id) {
            approval = &g_approvals[i];
            break;
        }
    }
    
    if (!approval) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    if (approval->status == 0) {  // Only cancel pending requests
        approval->status = 4;  // Expired
        printf("Command Approval: Cancelled approval request #%d\n", approval_id);
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    return 0;
}

int approval_approve_command(int approval_id, const char* approver_id, const char* notes) {
    if (!g_approval_initialized || !approver_id || approval_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandApproval* approval = NULL;
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id == approval_id) {
            approval = &g_approvals[i];
            break;
        }
    }
    
    if (!approval) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    // Find matching workflow
    for (int j = 0; j < 32; j++) {
        if (g_workflows[j].workflow_id == approval->workflow_id) {
            workflow = &g_workflows[j];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    // Check user permission
    if (!approval_has_permission(approver_id, workflow->workflow_id, 1)) {  // 1 = approve
        pthread_mutex_unlock(&g_approval_mutex);
        printf("Command Approval: User %s does not have permission to approve\n", approver_id);
        return -1;
    }
    
    // Record approval decision
    if (approval->approver_count < 16) {
        snprintf(approval->approver_decisions[approval->approver_count], 
                 sizeof(approval->approver_decisions[approval->approver_count]), 
                 "%s:APPROVED:%s", approver_id, notes ? notes : "");
        approval->approver_count++;
    }
    
    approval->current_approvals++;
    
    // Check if enough approvals received
    if (approval->current_approvals >= approval->required_approvals) {
        approval->status = 1;  // Approved
        g_approved_count++;
        
        // Calculate approval time
        time_t approval_time = time(NULL);
        g_total_approval_time += (approval_time - approval->request_time);
        
        printf("Command Approval: Approved request #%d by %s\n", approval_id, approver_id);
        printf("Command Approval: Final approval count: %d/%d\n", 
               approval->current_approvals, approval->required_approvals);
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    if (g_decision_callback) {
        g_decision_callback(approval_id, "APPROVED", approver_id);
    }
    
    return 0;
}

int approval_reject_command(int approval_id, const char* approver_id, const char* reason) {
    if (!g_approval_initialized || !approver_id || approval_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandApproval* approval = NULL;
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id == approval_id) {
            approval = &g_approvals[i];
            break;
        }
    }
    
    if (!approval) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    // Find matching workflow
    for (int j = 0; j < 32; j++) {
        if (g_workflows[j].workflow_id == approval->workflow_id) {
            workflow = &g_workflows[j];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    // Check user permission
    if (!approval_has_permission(approver_id, workflow->workflow_id, 2)) {  // 2 = reject
        pthread_mutex_unlock(&g_approval_mutex);
        printf("Command Approval: User %s does not have permission to reject\n", approver_id);
        return -1;
    }
    
    // Record rejection decision
    if (approval->approver_count < 16) {
        snprintf(approval->approver_decisions[approval->approver_count], 
                 sizeof(approval->approver_decisions[approval->approver_count]), 
                 "%s:REJECTED:%s", approver_id, reason ? reason : "");
        approval->approver_count++;
    }
    
    approval->status = 2;  // Rejected
    approval->approval_notes[0] = '\0';
    if (reason) {
        strncpy(approval->approval_notes, reason, sizeof(approval->approval_notes) - 1);
    }
    g_rejected_count++;
    
    // Calculate rejection time
    time_t rejection_time = time(NULL);
    g_total_approval_time += (rejection_time - approval->request_time);
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Rejected request #%d by %s: %s\n", 
           approval_id, approver_id, reason ? reason : "No reason provided");
    
    if (g_decision_callback) {
        g_decision_callback(approval_id, "REJECTED", approver_id);
    }
    
    return 0;
}

int approval_escalate_request(int approval_id, const char* target_user) {
    if (!g_approval_initialized || !target_user || approval_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandApproval* approval = NULL;
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id == approval_id) {
            approval = &g_approvals[i];
            break;
        }
    }
    
    if (!approval) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    // Find matching workflow
    for (int j = 0; j < 32; j++) {
        if (g_workflows[j].workflow_id == approval->workflow_id) {
            workflow = &g_workflows[j];
            break;
        }
    }
    
    if (!workflow || !workflow->escalation_enabled) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    // Add escalation to approval notes
    char escalation_note[256];
    snprintf(escalation_note, sizeof(escalation_note), 
             "ESCALATED to %s at %ld", target_user, time(NULL));
    
    if (strlen(approval->approval_notes) + strlen(escalation_note) < sizeof(approval->approval_notes)) {
        if (strlen(approval->approval_notes) > 0) {
            strcat(approval->approval_notes, "; ");
        }
        strcat(approval->approval_notes, escalation_note);
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Escalated request #%d to %s\n", approval_id, target_user);
    return 0;
}

int approval_add_approver_user(const char* user_id, const char* user_name, int permission_level) {
    if (!g_approval_initialized || !user_id || !user_name || permission_level < 0 || permission_level > 5) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    // Check if user already exists
    for (int i = 0; i < 64; i++) {
        if (strlen(g_approver_users[i].user_id) > 0 && 
            strcmp(g_approver_users[i].user_id, user_id) == 0) {
            pthread_mutex_unlock(&g_approval_mutex);
            printf("Command Approval: User %s already exists\n", user_id);
            return -1;
        }
    }
    
    // Find available user slot
    int user_index = -1;
    for (int i = 0; i < 64; i++) {
        if (strlen(g_approver_users[i].user_id) == 0) {
            user_index = i;
            break;
        }
    }
    
    if (user_index == -1) {
        pthread_mutex_unlock(&g_approval_mutex);
        printf("Command Approval: No available user slots\n");
        return -1;
    }
    
    // Add new user
    ApproverUser* user = &g_approver_users[user_index];
    strncpy(user->user_id, user_id, sizeof(user->user_id) - 1);
    strncpy(user->user_name, user_name, sizeof(user->user_name) - 1);
    user->permission_level = permission_level;
    user->active = 1;
    user->last_active = time(NULL);
    
    g_approver_count++;
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Added approver user: %s (%s) - Permission level %d\n", 
           user_id, user_name, permission_level);
    
    return 0;
}

int approval_remove_approver_user(const char* user_id) {
    if (!g_approval_initialized || !user_id) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    for (int i = 0; i < 64; i++) {
        if (strlen(g_approver_users[i].user_id) > 0 && 
            strcmp(g_approver_users[i].user_id, user_id) == 0) {
            strcpy(g_approver_users[i].user_id, "");  // Mark as removed
            g_approver_count--;
            
            pthread_mutex_unlock(&g_approval_mutex);
            
            printf("Command Approval: Removed approver user: %s\n", user_id);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    printf("Command Approval: User %s not found\n", user_id);
    return -1;
}

int approval_get_approver_user(const char* user_id, ApproverUser* user) {
    if (!g_approval_initialized || !user_id || !user) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    for (int i = 0; i < 64; i++) {
        if (strlen(g_approver_users[i].user_id) > 0 && 
            strcmp(g_approver_users[i].user_id, user_id) == 0) {
            *user = g_approver_users[i];
            pthread_mutex_unlock(&g_approval_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    return -1;
}

int approval_get_all_approvers(ApproverUser* users, int max_users) {
    if (!g_approval_initialized || !users || max_users <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    int count = 0;
    for (int i = 0; i < 64 && count < max_users; i++) {
        if (strlen(g_approver_users[i].user_id) > 0) {
            users[count] = g_approver_users[i];
            count++;
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    return count;
}

int approval_update_user_permissions(const char* user_id, int permission_level) {
    if (!g_approval_initialized || !user_id || permission_level < 0 || permission_level > 5) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    for (int i = 0; i < 64; i++) {
        if (strlen(g_approver_users[i].user_id) > 0 && 
            strcmp(g_approver_users[i].user_id, user_id) == 0) {
            int old_level = g_approver_users[i].permission_level;
            g_approver_users[i].permission_level = permission_level;
            
            pthread_mutex_unlock(&g_approval_mutex);
            
            printf("Command Approval: Updated permissions for %s: %d -> %d\n", 
                   user_id, old_level, permission_level);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    printf("Command Approval: User %s not found\n", user_id);
    return -1;
}

int approval_set_workflow_timeout(int workflow_id, int timeout_seconds) {
    if (!g_approval_initialized || workflow_id <= 0 || timeout_seconds <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == workflow_id) {
            workflow = &g_workflows[i];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    workflow->timeout_seconds = timeout_seconds;
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Set timeout %d seconds for workflow #%d\n", timeout_seconds, workflow_id);
    return 0;
}

int approval_enable_auto_approve(int workflow_id, int auto_approve_enabled) {
    if (!g_approval_initialized || workflow_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == workflow_id) {
            workflow = &g_workflows[i];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    workflow->auto_approve_enabled = auto_approve_enabled;
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: %s auto-approve for workflow #%d\n", 
           auto_approve_enabled ? "Enabled" : "Disabled", workflow_id);
    return 0;
}

int approval_set_escalation(int workflow_id, int escalation_enabled, const char* escalation_target) {
    if (!g_approval_initialized || workflow_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == workflow_id) {
            workflow = &g_workflows[i];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    workflow->escalation_enabled = escalation_enabled;
    if (escalation_target) {
        strncpy(workflow->escalation_target, escalation_target, sizeof(workflow->escalation_target) - 1);
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: %s escalation for workflow #%d\n", 
           escalation_enabled ? "Enabled" : "Disabled", workflow_id);
    return 0;
}

int approval_add_approver_to_workflow(int workflow_id, const char* user_id) {
    if (!g_approval_initialized || workflow_id <= 0 || !user_id) {
        return -1;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    
    CommandWorkflow* workflow = NULL;
    for (int i = 0; i < 32; i++) {
        if (g_workflows[i].workflow_id == workflow_id) {
            workflow = &g_workflows[i];
            break;
        }
    }
    
    if (!workflow) {
        pthread_mutex_unlock(&g_approval_mutex);
        return -1;
    }
    
    // Check if user already in approver list
    for (int i = 0; i < workflow->required_approvers; i++) {
        if (strcmp(workflow->approver_list[i], user_id) == 0) {
            pthread_mutex_unlock(&g_approval_mutex);
            printf("Command Approval: User %s already in workflow #%d\n", user_id, workflow_id);
            return -1;
        }
    }
    
    // Add user to approver list
    if (workflow->required_approvers < 16) {
        strncpy(workflow->approver_list[workflow->required_approvers], 
                user_id, sizeof(workflow->approver_list[workflow->required_approvers]) - 1);
        workflow->required_approvers++;
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    printf("Command Approval: Added %s to workflow #%d\n", user_id, workflow_id);
    return 0;
}

int approval_register_request_callback(ApprovalRequestCallback callback) {
    if (!g_approval_initialized) {
        return -1;
    }
    
    g_request_callback = callback;
    printf("Command Approval: Request callback registered\n");
    return 0;
}

int approval_register_decision_callback(ApprovalDecisionCallback callback) {
    if (!g_approval_initialized) {
        return -1;
    }
    
    g_decision_callback = callback;
    printf("Command Approval: Decision callback registered\n");
    return 0;
}

void approval_get_audit_log(time_t start_time, time_t end_time) {
    if (!g_approval_initialized) {
        return;
    }
    
    printf("\n=== Approval Audit Log ===\n");
    printf("Time range: %ld to %ld\n", start_time, end_time);
    
    pthread_mutex_lock(&g_approval_mutex);
    
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id > 0 &&
            g_approvals[i].request_time >= start_time && 
            g_approvals[i].request_time <= end_time) {
            
            printf("\nApproval #%d:\n", g_approvals[i].approval_id);
            printf("  Requesting User: %s\n", g_approvals[i].requesting_user);
            printf("  Command: %s\n", g_approvals[i].command);
            printf("  Status: %s\n", approval_status_to_string(g_approvals[i].status));
            printf("  Request Time: %ld\n", g_approvals[i].request_time);
            printf("  Required Approvals: %d\n", g_approvals[i].required_approvals);
            printf("  Current Approvals: %d\n", g_approvals[i].current_approvals);
            
            if (strlen(g_approvals[i].approval_notes) > 0) {
                printf("  Notes: %s\n", g_approvals[i].approval_notes);
            }
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
}

int approval_export_audit_log(const char* filename, time_t start_time, time_t end_time) {
    if (!g_approval_initialized || !filename) {
        return -1;
    }
    
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Command Approval: Failed to create audit log file: %s\n", filename);
        return -1;
    }
    
    fprintf(file, "AutoAgent Command Approval Audit Log\n");
    fprintf(file, "Time range: %ld to %ld\n\n", start_time, end_time);
    
    pthread_mutex_lock(&g_approval_mutex);
    
    for (int i = 0; i < 128; i++) {
        if (g_approvals[i].approval_id > 0 &&
            g_approvals[i].request_time >= start_time && 
            g_approvals[i].request_time <= end_time) {
            
            fprintf(file, "Approval #%d:\n", g_approvals[i].approval_id);
            fprintf(file, "  Requesting User: %s\n", g_approvals[i].requesting_user);
            fprintf(file, "  Command: %s\n", g_approvals[i].command);
            fprintf(file, "  Parameters: %s\n", g_approvals[i].parameters);
            fprintf(file, "  Status: %s\n", approval_status_to_string(g_approvals[i].status));
            fprintf(file, "  Request Time: %ld\n", g_approvals[i].request_time);
            fprintf(file, "  Required Approvals: %d\n", g_approvals[i].required_approvals);
            fprintf(file, "  Current Approvals: %d\n", g_approvals[i].current_approvals);
            
            if (strlen(g_approvals[i].approval_notes) > 0) {
                fprintf(file, "  Notes: %s\n", g_approvals[i].approval_notes);
            }
            fprintf(file, "\n");
        }
    }
    
    pthread_mutex_unlock(&g_approval_mutex);
    
    fclose(file);
    printf("Command Approval: Exported audit log to %s\n", filename);
    return 0;
}

void approval_get_statistics(int* total_requests, int* approved_count, int* rejected_count, double* avg_approval_time) {
    if (!g_approval_initialized || !total_requests || !approved_count || !rejected_count || !avg_approval_time) {
        return;
    }
    
    pthread_mutex_lock(&g_approval_mutex);
    *total_requests = g_total_requests;
    *approved_count = g_approved_count;
    *rejected_count = g_rejected_count;
    *avg_approval_time = (g_approved_count + g_rejected_count > 0) ? 
                         (double)g_total_approval_time / (g_approved_count + g_rejected_count) : 0.0;
    pthread_mutex_unlock(&g_approval_mutex);
}

void approval_log_workflow_info(CommandWorkflow* workflow) {
    printf("\n=== Command Workflow Information ===\n");
    printf("Workflow ID: %d\n", workflow->workflow_id);
    printf("Name: %s\n", workflow->workflow_name);
    printf("Command Pattern: %s\n", workflow->command_pattern);
    printf("Required Approvers: %d\n", workflow->required_approvers);
    printf("Timeout: %d seconds\n", workflow->timeout_seconds);
    printf("Auto-approve: %s\n", workflow->auto_approve_enabled ? "Yes" : "No");
    printf("Escalation: %s\n", workflow->escalation_enabled ? "Yes" : "No");
    if (strlen(workflow->escalation_target) > 0) {
        printf("Escalation Target: %s\n", workflow->escalation_target);
    }
    printf("Active: %s\n", workflow->active ? "Yes" : "No");
    printf("Created: %ld\n", workflow->created_time);
    printf("Description: %s\n", workflow->workflow_description);
    
    printf("Approver List:\n");
    for (int i = 0; i < workflow->required_approvers; i++) {
        if (strlen(workflow->approver_list[i]) > 0) {
            printf("  - %s\n", workflow->approver_list[i]);
        }
    }
}

void approval_log_approval_info(CommandApproval* approval) {
    printf("\n=== Command Approval Information ===\n");
    printf("Approval ID: %d\n", approval->approval_id);
    printf("Workflow ID: %d\n", approval->workflow_id);
    printf("Requesting User: %s\n", approval->requesting_user);
    printf("Command: %s\n", approval->command);
    printf("Parameters: %s\n", approval->parameters);
    printf("Status: %s\n", approval_status_to_string(approval->status));
    printf("Priority: %s\n", approval_priority_to_string(approval->priority_level));
    printf("Request Time: %ld\n", approval->request_time);
    printf("Expiry Time: %ld\n", approval->expiry_time);
    printf("Required Approvals: %d\n", approval->required_approvals);
    printf("Current Approvals: %d\n", approval->current_approvals);
    printf("Notes: %s\n", approval->approval_notes);
    
    printf("Decisions:\n");
    for (int i = 0; i < approval->approver_count; i++) {
        printf("  - %s\n", approval->approver_decisions[i]);
    }
}

const char* approval_status_to_string(int status) {
    switch (status) {
        case 0: return "Pending";
        case 1: return "Approved";
        case 2: return "Rejected";
        case 3: return "Expired";
        case 4: return "Cancelled";
        default: return "Unknown";
    }
}

const char* approval_priority_to_string(int priority) {
    switch (priority) {
        case 0: return "Low";
        case 1: return "Medium";
        case 2: return "High";
        case 3: return "Critical";
        default: return "Unknown";
    }
}

int approval_has_permission(const char* user_id, int workflow_id, int action) {
    if (!g_approval_initialized || !user_id) {
        return 0;
    }
    
    // Check if user exists and is active
    for (int i = 0; i < 64; i++) {
        if (strlen(g_approver_users[i].user_id) > 0 && 
            strcmp(g_approver_users[i].user_id, user_id) == 0) {
            
            if (!g_approver_users[i].active) {
                return 0;
            }
            
            // Check permission level for action
            int required_level = 1;  // Default to view level
            switch (action) {
                case 0: required_level = 1; break;  // View
                case 1: required_level = 3; break;  // Approve
                case 2: required_level = 3; break;  // Reject
                case 3: required_level = 4; break;  // Escalate
                case 4: required_level = 5; break;  // Admin
                default: required_level = 1; break;
            }
            
            return (g_approver_users[i].permission_level >= required_level);
        }
    }
    
    return 0;  // User not found
}
