/*
AutoAgent Policy Engine Module
Policy Enforcement: USB Blocking, Application Control, VPN Enforcement, Session Lock
Version: 1.0.0
*/

#ifndef __PolicyEngineModule__
#define __PolicyEngineModule__

#include "../../src/autoagent_defines.h"

// Module initialization and cleanup
int policyengine_init(void);
int policyengine_cleanup(void);

// Policy Management
int policyengine_create_policy(SecurityPolicy *policy);
int policyengine_update_policy(int policy_id, SecurityPolicy *policy);
int policyengine_delete_policy(int policy_id);
int policyengine_get_all_policies(SecurityPolicy *policies, int max_policies);
int policyengine_get_policy_by_id(int policy_id, SecurityPolicy *policy);

// Policy Enforcement
int policyengine_enforce_policy(int policy_id, const char *target_name);
int policyengine_enforce_all_policies(void);
int policyengine_get_enforcement_history(PolicyEnforcement *history, int max_history);
int policyengine_block_usb_device(const char *device_path, const char *reason);
int policyengine_block_application(const char *app_path, const char *reason);
int policyengine_enforce_vpn_usage(void);
int policyengine_check_disk_encryption(void);
int policyengine_lock_user_session(int lock_reason);

// USB Policy Management
int policyengine_register_usb_device(USBPolicyDevice *device);
int policyengine_approve_usb_device(const char *serial_number);
int policyengine_block_usb_device_type(const char *device_type);

// Application Policy Management
int policyengine_register_application(ApplicationPolicy *app);
int policyengine_verify_application_signature(const char *app_path);
int policyengine_calculate_trust_score(const char *app_path);

// Enforcement Thread
void* policyengine_enforcement_thread(void* arg);

// Internal helper functions
int policyengine_scan_usb_devices(void);
int policyengine_scan_running_applications(void);
int policyengine_check_network_configuration(void);
int policyengine_verify_disk_encryption(void);
int policyengine_monitor_session_activity(void);
int policyengine_execute_enforcement_action(int action_type, const char *target, const char *parameters);

// Configuration
int policyengine_set_enforcement_level(int level);
int policyengine_set_auto_enforcement_enabled(int enabled);
int policyengine_set_user_approval_required(int required);

#endif // __PolicyEngineModule__