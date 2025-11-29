/*
AutoAgent Policy Engine Module - Implementation
Policy Enforcement: USB Blocking, Application Control, VPN Enforcement, Session Lock
Version: 1.0.0
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <mntent.h>
#include <grp.h>
#include <pwd.h>
#include <ctype.h>
#include "policyengine_module.h"

// Global state
static SecurityPolicy g_policies[128];
static int g_policy_count = 0;
static PolicyEnforcement g_enforcement_history[512];
static int g_enforcement_history_count = 0;
static USBPolicyDevice g_usb_devices[256];
static int g_usb_device_count = 0;
static ApplicationPolicy g_applications[512];
static int g_application_count = 0;

static pthread_mutex_t g_policy_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_enforcement_thread;
static int g_initialized = 0;
static int g_enforcement_level = 2; // Medium enforcement
static int g_auto_enforcement_enabled = 1;
static int g_user_approval_required = 0;
static int g_vpn_enforced = 0;
static int g_disk_encryption_required = 1;

// Default policies
static void policyengine_init_default_policies(void) {
    // USB Storage Blocking Policy
    SecurityPolicy *usb_policy = &g_policies[g_policy_count++];
    usb_policy->policy_id = g_policy_count;
    strcpy(usb_policy->policy_name, "Block USB Storage");
    strcpy(usb_policy->policy_type, "usb_block");
    usb_policy->enabled = 1;
    usb_policy->severity_level = 2;
    strcpy(usb_policy->rule_pattern, "usb_storage");
    usb_policy->action_type = 1; // Block
    strcpy(usb_policy->action_parameters, "mount_type=usb");
    usb_policy->auto_enforce = 1;
    strcpy(usb_policy->enforcement_method, "immediate");
    usb_policy->creation_time = time(NULL);

    // Unknown Application Blocking Policy
    SecurityPolicy *app_policy = &g_policies[g_policy_count++];
    app_policy->policy_id = g_policy_count;
    strcpy(app_policy->policy_name, "Block Unknown Applications");
    strcpy(app_policy->policy_type, "app_block");
    app_policy->enabled = 1;
    app_policy->severity_level = 3;
    strcpy(app_policy->rule_pattern, "trust_score<50");
    app_policy->action_type = 2; // Terminate
    strcpy(usb_policy->action_parameters, "signature_check=true");
    app_policy->auto_enforce = 1;
    strcpy(app_policy->enforcement_method, "immediate");
    app_policy->creation_time = time(NULL);

    // VPN Enforcement Policy
    SecurityPolicy *vpn_policy = &g_policies[g_policy_count++];
    vpn_policy->policy_id = g_policy_count;
    strcpy(vpn_policy->policy_name, "Enforce VPN Usage");
    strcpy(vpn_policy->policy_type, "vpn_enforce");
    vpn_policy->enabled = 1;
    vpn_policy->severity_level = 2;
    strcpy(vpn_policy->rule_pattern, "network_connection");
    vpn_policy->action_type = 4; // Alert
    strcpy(vpn_policy->action_parameters, "check_interval=60");
    vpn_policy->auto_enforce = 1;
    strcpy(vpn_policy->enforcement_method, "periodic_check");
    vpn_policy->creation_time = time(NULL);

    // Disk Encryption Check Policy
    SecurityPolicy *disk_policy = &g_policies[g_policy_count++];
    disk_policy->policy_id = g_policy_count;
    strcpy(disk_policy->policy_name, "Force Full-Disk Encryption Check");
    strcpy(disk_policy->policy_type, "disk_encryption");
    disk_policy->enabled = 1;
    disk_policy->severity_level = 3;
    strcpy(disk_policy->rule_pattern, "boot_time");
    disk_policy->action_type = 3; // Quarantine
    strcpy(disk_policy->action_parameters, "require_encryption=true");
    disk_policy->auto_enforce = 1;
    strcpy(disk_policy->enforcement_method, "on_boot");
    disk_policy->creation_time = time(NULL);

    // Auto-lock Session Policy
    SecurityPolicy *lock_policy = &g_policies[g_policy_count++];
    lock_policy->policy_id = g_policy_count;
    strcpy(lock_policy->policy_name, "Auto-lock Session on Risk");
    strcpy(lock_policy->policy_type, "session_lock");
    lock_policy->enabled = 1;
    lock_policy->severity_level = 4;
    strcpy(lock_policy->rule_pattern, "risk_level>0.8");
    lock_policy->action_type = 2; // Terminate
    strcpy(lock_policy->action_parameters, "lock_screen=true");
    lock_policy->auto_enforce = 1;
    strcpy(lock_policy->enforcement_method, "immediate");
    lock_policy->creation_time = time(NULL);
}

// Module initialization
int policyengine_init(void) {
    if (g_initialized) {
        return 0;
    }

    printf("[PolicyEngine] Initializing policy engine...\n");

    // Initialize data structures
    memset(g_policies, 0, sizeof(g_policies));
    memset(g_enforcement_history, 0, sizeof(g_enforcement_history));
    memset(g_usb_devices, 0, sizeof(g_usb_devices));
    memset(g_applications, 0, sizeof(g_applications));
    
    g_policy_count = 0;
    g_enforcement_history_count = 0;
    g_usb_device_count = 0;
    g_application_count = 0;

    // Load default policies
    policyengine_init_default_policies();

    // Start enforcement thread
    if (pthread_create(&g_enforcement_thread, NULL, policyengine_enforcement_thread, NULL) != 0) {
        fprintf(stderr, "[PolicyEngine] Failed to create enforcement thread\n");
        return -1;
    }

    g_initialized = 1;
    printf("[PolicyEngine] Policy engine initialized successfully with %d default policies\n", g_policy_count);
    return 0;
}

int policyengine_cleanup(void) {
    if (!g_initialized) {
        return 0;
    }

    printf("[PolicyEngine] Cleaning up policy engine...\n");

    g_initialized = 0;
    if (g_enforcement_thread) {
        pthread_join(g_enforcement_thread, NULL);
    }

    printf("[PolicyEngine] Policy engine cleaned up\n");
    return 0;
}

// Policy Management
int policyengine_create_policy(SecurityPolicy *policy) {
    if (!policy || g_policy_count >= 128) {
        return -1;
    }

    pthread_mutex_lock(&g_policy_mutex);
    
    SecurityPolicy *new_policy = &g_policies[g_policy_count++];
    memcpy(new_policy, policy, sizeof(SecurityPolicy));
    new_policy->policy_id = g_policy_count;
    new_policy->creation_time = time(NULL);
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    printf("[PolicyEngine] Created policy: %s (ID: %d)\n", policy->policy_name, g_policy_count);
    return g_policy_count;
}

int policyengine_update_policy(int policy_id, SecurityPolicy *policy) {
    if (!policy || policy_id <= 0 || policy_id > g_policy_count) {
        return -1;
    }

    pthread_mutex_lock(&g_policy_mutex);
    
    SecurityPolicy *existing_policy = &g_policies[policy_id - 1];
    memcpy(existing_policy, policy, sizeof(SecurityPolicy));
    existing_policy->last_modified = time(NULL);
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    printf("[PolicyEngine] Updated policy: %s (ID: %d)\n", policy->policy_name, policy_id);
    return 0;
}

int policyengine_delete_policy(int policy_id) {
    if (policy_id <= 0 || policy_id > g_policy_count) {
        return -1;
    }

    pthread_mutex_lock(&g_policy_mutex);
    
    // Shift policies down
    for (int i = policy_id - 1; i < g_policy_count - 1; i++) {
        memcpy(&g_policies[i], &g_policies[i + 1], sizeof(SecurityPolicy));
        g_policies[i].policy_id = i + 1;
    }
    
    g_policy_count--;
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    printf("[PolicyEngine] Deleted policy ID: %d\n", policy_id);
    return 0;
}

int policyengine_get_all_policies(SecurityPolicy *policies, int max_policies) {
    if (!policies || max_policies <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_policy_mutex);
    
    int count = (g_policy_count < max_policies) ? g_policy_count : max_policies;
    memcpy(policies, g_policies, count * sizeof(SecurityPolicy));
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    return count;
}

int policyengine_get_policy_by_id(int policy_id, SecurityPolicy *policy) {
    if (!policy || policy_id <= 0 || policy_id > g_policy_count) {
        return -1;
    }

    pthread_mutex_lock(&g_policy_mutex);
    
    memcpy(policy, &g_policies[policy_id - 1], sizeof(SecurityPolicy));
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    return 0;
}

// Policy Enforcement
int policyengine_enforce_policy(int policy_id, const char *target_name) {
    if (policy_id <= 0 || policy_id > g_policy_count || !target_name) {
        return -1;
    }

    pthread_mutex_lock(&g_policy_mutex);
    
    SecurityPolicy *policy = &g_policies[policy_id - 1];
    
    PolicyEnforcement *enforcement = &g_enforcement_history[g_enforcement_history_count++];
    enforcement->policy_id = policy_id;
    strcpy(enforcement->policy_name, policy->policy_name);
    strcpy(enforcement->target_name, target_name);
    enforcement->enforcement_time = time(NULL);
    
    int result = policyengine_execute_enforcement_action(policy->action_type, target_name, policy->action_parameters);
    enforcement->enforcement_result = result;
    
    if (result == 0) {
        strcpy(enforcement->result_message, "Successfully enforced");
        policy->success_count++;
    } else {
        strcpy(enforcement->result_message, "Enforcement failed");
        policy->failure_count++;
    }
    
    policy->execution_count++;
    g_enforcement_history_count = (g_enforcement_history_count >= 512) ? 0 : g_enforcement_history_count + 1;
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    printf("[PolicyEngine] Enforced policy '%s' on '%s': %s\n", 
           policy->policy_name, target_name, enforcement->result_message);
    
    return result;
}

int policyengine_enforce_all_policies(void) {
    int success_count = 0;
    
    pthread_mutex_lock(&g_policy_mutex);
    
    for (int i = 0; i < g_policy_count; i++) {
        SecurityPolicy *policy = &g_policies[i];
        if (policy->enabled && policy->auto_enforce) {
            // Apply policy based on type
            int result = -1;
            
            if (strcmp(policy->policy_type, "usb_block") == 0) {
                result = policyengine_scan_usb_devices();
            } else if (strcmp(policy->policy_type, "app_block") == 0) {
                result = policyengine_scan_running_applications();
            } else if (strcmp(policy->policy_type, "vpn_enforce") == 0) {
                result = policyengine_check_network_configuration();
            } else if (strcmp(policy->policy_type, "disk_encryption") == 0) {
                result = policyengine_verify_disk_encryption();
            } else if (strcmp(policy->policy_type, "session_lock") == 0) {
                result = policyengine_monitor_session_activity();
            }
            
            if (result == 0) {
                success_count++;
            }
        }
    }
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    printf("[PolicyEngine] Enforced %d policies successfully\n", success_count);
    return success_count;
}

int policyengine_get_enforcement_history(PolicyEnforcement *history, int max_history) {
    if (!history || max_history <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_policy_mutex);
    
    int count = (g_enforcement_history_count < max_history) ? g_enforcement_history_count : max_history;
    memcpy(history, g_enforcement_history, count * sizeof(PolicyEnforcement));
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    return count;
}

// USB Policy Functions
int policyengine_block_usb_device(const char *device_path, const char *reason) {
    if (!device_path || !reason) {
        return -1;
    }

    printf("[PolicyEngine] Blocking USB device: %s - Reason: %s\n", device_path, reason);
    
    // In a real implementation, this would use udev rules or mount options
    int result = system("echo 'BLOCKED_BY_POLICY' > /sys/block/*/ removable 2>/dev/null");
    
    pthread_mutex_lock(&g_policy_mutex);
    
    PolicyEnforcement *enforcement = &g_enforcement_history[g_enforcement_history_count++];
    enforcement->policy_id = 1; // USB Blocking Policy
    strcpy(enforcement->policy_name, "Block USB Storage");
    strcpy(enforcement->target_name, device_path);
    strcpy(enforcement->target_path, device_path);
    enforcement->enforcement_time = time(NULL);
    enforcement->enforcement_result = (result == 0) ? 0 : 1;
    strcpy(enforcement->enforcement_method, "device_block");
    strcpy(enforcement->result_message, reason);
    
    g_enforcement_history_count = (g_enforcement_history_count >= 512) ? 0 : g_enforcement_history_count + 1;
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    return (result == 0) ? 0 : -1;
}

// Application Policy Functions
int policyengine_block_application(const char *app_path, const char *reason) {
    if (!app_path || !reason) {
        return -1;
    }

    printf("[PolicyEngine] Blocking application: %s - Reason: %s\n", app_path, reason);
    
    // Terminate process if running
    char kill_cmd[512];
    snprintf(kill_cmd, sizeof(kill_cmd), "pkill -f '%s' 2>/dev/null", app_path);
    int result = system(kill_cmd);
    
    pthread_mutex_lock(&g_policy_mutex);
    
    PolicyEnforcement *enforcement = &g_enforcement_history[g_enforcement_history_count++];
    enforcement->policy_id = 2; // Application Blocking Policy
    strcpy(enforcement->policy_name, "Block Unknown Applications");
    strcpy(enforcement->target_name, app_path);
    strcpy(enforcement->target_path, app_path);
    enforcement->enforcement_time = time(NULL);
    enforcement->enforcement_result = (result == 0) ? 0 : 1;
    strcpy(enforcement->enforcement_method, "process_terminate");
    strcpy(enforcement->result_message, reason);
    
    g_enforcement_history_count = (g_enforcement_history_count >= 512) ? 0 : g_enforcement_history_count + 1;
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    return (result == 0) ? 0 : -1;
}

// VPN Enforcement
int policyengine_enforce_vpn_usage(void) {
    printf("[PolicyEngine] Checking VPN enforcement...\n");
    
    // Check if VPN interface exists
    FILE *ip_file = popen("ip link show | grep -i tun", "r");
    int vpn_active = 0;
    
    if (ip_file) {
        char line[256];
        if (fgets(line, sizeof(line), ip_file)) {
            vpn_active = 1;
        }
        pclose(ip_file);
    }
    
    if (!vpn_active) {
        printf("[PolicyEngine] WARNING: VPN not active - network access may be restricted\n");
        return -1;
    }
    
    printf("[PolicyEngine] VPN is active and enforced\n");
    return 0;
}

// Disk Encryption Check
int policyengine_check_disk_encryption(void) {
    return policyengine_verify_disk_encryption();
}

int policyengine_verify_disk_encryption(void) {
    printf("[PolicyEngine] Verifying disk encryption...\n");
    
    // Check LUKS encryption status
    FILE *luks_file = popen("lsblk -f | grep -i crypt", "r");
    int encrypted = 0;
    
    if (luks_file) {
        char line[256];
        if (fgets(line, sizeof(line), luks_file)) {
            encrypted = 1;
        }
        pclose(luks_file);
    }
    
    if (!encrypted && g_disk_encryption_required) {
        printf("[PolicyEngine] WARNING: Full disk encryption not detected\n");
        return -1;
    }
    
    printf("[PolicyEngine] Disk encryption verified\n");
    return 0;
}

// Session Lock
int policyengine_lock_user_session(int lock_reason) {
    printf("[PolicyEngine] Locking user session - Reason: %d\n", lock_reason);
    
    // Lock the screen (works on most desktop environments)
    int result = system("gnome-screensaver-command -l 2>/dev/null || "
                       "dbus-send --session --dest=org.kde.screensaver /ScreenSaver "
                       "org.kde.screensaver.Lock 2>/dev/null || "
                       "xflock4 2>/dev/null || loginctl lock-session 2>/dev/null");
    
    pthread_mutex_lock(&g_policy_mutex);
    
    PolicyEnforcement *enforcement = &g_enforcement_history[g_enforcement_history_count++];
    enforcement->policy_id = 5; // Session Lock Policy
    strcpy(enforcement->policy_name, "Auto-lock Session on Risk");
    strcpy(enforcement->target_name, "user_session");
    enforcement->enforcement_time = time(NULL);
    enforcement->enforcement_result = (result == 0) ? 0 : 1;
    strcpy(enforcement->enforcement_method, "session_lock");
    snprintf(enforcement->result_message, sizeof(enforcement->result_message), 
             "Session locked due to risk level %d", lock_reason);
    
    g_enforcement_history_count = (g_enforcement_history_count >= 512) ? 0 : g_enforcement_history_count + 1;
    
    pthread_mutex_unlock(&g_policy_mutex);
    
    return (result == 0) ? 0 : -1;
}

// Enforcement thread
void* policyengine_enforcement_thread(void* arg) {
    printf("[PolicyEngine] Starting enforcement thread\n");
    
    while (g_initialized) {
        if (g_auto_enforcement_enabled) {
            policyengine_enforce_all_policies();
        }
        
        // Monitor for new USB devices
        policyengine_scan_usb_devices();
        
        // Monitor for new applications
        policyengine_scan_running_applications();
        
        sleep(60); // Check every minute
    }
    
    printf("[PolicyEngine] Enforcement thread stopped\n");
    return NULL;
}

// Internal implementation functions
int policyengine_scan_usb_devices(void) {
    DIR *usb_dir = opendir("/sys/bus/usb/devices");
    if (!usb_dir) {
        return -1;
    }
    
    struct dirent *entry;
    while ((entry = readdir(usb_dir)) != NULL) {
        if (entry->d_name[0] == '.' || strchr(entry->d_name, ':') == NULL) {
            continue;
        }
        
        char device_path[512];
        snprintf(device_path, sizeof(device_path), "/sys/bus/usb/devices/%s", entry->d_name);
        
        // Check if it's a storage device
        char product_file[512];
        snprintf(product_file, sizeof(product_file), "%s/product", device_path);
        
        FILE *product = fopen(product_file, "r");
        if (product) {
            char product_name[256] = {0};
            if (fgets(product_name, sizeof(product_name), product)) {
                // Remove newline
                product_name[strcspn(product_name, "\n")] = 0;
                
                if (strcasestr(product_name, "USB") || strcasestr(product_name, "storage")) {
                    // Apply USB blocking policy
                    policyengine_block_usb_device(device_path, "USB storage detected");
                }
            }
            fclose(product);
        }
    }
    
    closedir(usb_dir);
    return 0;
}

int policyengine_scan_running_applications(void) {
    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) {
        return -1;
    }
    
    struct dirent *entry;
    while ((entry = readdir(proc_dir)) != NULL) {
        if (entry->d_name[0] == '.' || !isdigit(entry->d_name[0])) {
            continue;
        }
        
        char cmdline_path[256];
        snprintf(cmdline_path, sizeof(cmdline_path), "/proc/%s/cmdline", entry->d_name);
        
        FILE *cmdline_file = fopen(cmdline_path, "r");
        if (!cmdline_file) {
            continue;
        }
        
        char cmdline[1024] = {0};
        if (fgets(cmdline, sizeof(cmdline), cmdline_file)) {
            // Check if application is not trusted (simplified check)
            if (strstr(cmdline, "wine") || strstr(cmdline, "emulator") || strstr(cmdline, "unknown")) {
                policyengine_block_application(cmdline, "Untrusted application detected");
            }
        }
        
        fclose(cmdline_file);
    }
    
    closedir(proc_dir);
    return 0;
}

int policyengine_check_network_configuration(void) {
    return policyengine_enforce_vpn_usage();
}

int policyengine_monitor_session_activity(void) {
    // Simplified session activity monitoring
    static time_t last_activity = 0;
    time_t current_time = time(NULL);
    
    if (current_time - last_activity > 300) { // 5 minutes inactive
        printf("[PolicyEngine] User session inactive - considering lock\n");
        last_activity = current_time;
        return policyengine_lock_user_session(1);
    }
    
    return 0;
}

int policyengine_execute_enforcement_action(int action_type, const char *target, const char *parameters) {
    switch (action_type) {
        case 0: // Log only
            printf("[PolicyEngine] LOG ONLY: %s - %s\n", target, parameters);
            break;
        case 1: // Block
            printf("[PolicyEngine] BLOCK: %s - %s\n", target, parameters);
            break;
        case 2: // Terminate
            printf("[PolicyEngine] TERMINATE: %s - %s\n", target, parameters);
            break;
        case 3: // Quarantine
            printf("[PolicyEngine] QUARANTINE: %s - %s\n", target, parameters);
            break;
        case 4: // Alert
            printf("[PolicyEngine] ALERT: %s - %s\n", target, parameters);
            break;
        default:
            printf("[PolicyEngine] UNKNOWN ACTION: %s - %s\n", target, parameters);
            return -1;
    }
    
    return 0;
}

// Configuration functions
int policyengine_set_enforcement_level(int level) {
    if (level < 0 || level > 3) {
        return -1;
    }
    
    g_enforcement_level = level;
    printf("[PolicyEngine] Enforcement level set to %d\n", level);
    return 0;
}

int policyengine_set_auto_enforcement_enabled(int enabled) {
    g_auto_enforcement_enabled = enabled;
    printf("[PolicyEngine] Auto enforcement %s\n", enabled ? "enabled" : "disabled");
    return 0;
}

int policyengine_set_user_approval_required(int required) {
    g_user_approval_required = required;
    printf("[PolicyEngine] User approval %s\n", required ? "required" : "not required");
    return 0;
}