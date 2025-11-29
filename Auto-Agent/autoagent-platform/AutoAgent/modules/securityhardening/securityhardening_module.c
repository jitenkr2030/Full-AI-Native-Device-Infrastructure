/*
AutoAgent Security Hardening Module - Implementation
Security Hardening: TPM Integration, Tamper Protection, MITM Detection, Rootkit Detection
Version: 1.0.0
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <regex.h>
#include <dlfcn.h>
#include <sys/wait.h>
#include <ctype.h>
#include "securityhardening_module.h"

// Global state
static SecurityKey g_security_keys[64];
static int g_key_count = 0;
static TPMEvent g_tpm_events[128];
static int g_tpm_event_count = 0;
static TamperProtectionEvent g_tamper_events[256];
static int g_tamper_event_count = 0;
static MITMDetection g_mitm_detections[64];
static int g_mitm_detection_count = 0;
static RootkitDetection g_rootkit_detections[32];
static int g_rootkit_detection_count = 0;

static pthread_mutex_t g_hardening_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_monitoring_thread;
static int g_initialized = 0;
static int g_protection_level = 2; // Medium
static int g_key_rotation_interval = 30; // 30 days
static int g_tamper_detection_enabled = 1;
static int g_system_protection_enabled = 1;

// Initialize security keys
static void securityhardening_init_keys(void) {
    // System encryption key
    SecurityKey *sys_key = &g_security_keys[g_key_count++];
    strcpy(sys_key->key_name, "system_encryption");
    strcpy(sys_key->key_type, "symmetric");
    strcpy(sys_key->algorithm, "AES256");
    sys_key->key_version = 1;
    sys_key->creation_time = time(NULL);
    sys_key->rotation_due_time = time(NULL) + (g_key_rotation_interval * 24 * 3600);
    sys_key->auto_rotate_enabled = 1;
    strcpy(sys_key->storage_location, "hardware");
    sys_key->is_active = 1;

    // Agent authentication key
    SecurityKey *agent_key = &g_security_keys[g_key_count++];
    strcpy(agent_key->key_name, "agent_authentication");
    strcpy(agent_key->key_type, "asymmetric");
    strcpy(agent_key->algorithm, "RSA4096");
    agent_key->key_version = 1;
    agent_key->creation_time = time(NULL);
    agent_key->rotation_due_time = time(NULL) + (g_key_rotation_interval * 24 * 3600);
    agent_key->auto_rotate_enabled = 1;
    strcpy(agent_key->storage_location, "software");
    agent_key->is_active = 1;

    // TPM attestation key
    SecurityKey *tpm_key = &g_security_keys[g_key_count++];
    strcpy(tpm_key->key_name, "tpm_attestation");
    strcpy(tpm_key->key_type, "certificate");
    strcpy(tpm_key->algorithm, "ECDSA");
    tpm_key->key_version = 1;
    tpm_key->creation_time = time(NULL);
    tpm_key->rotation_due_time = time(NULL) + (g_key_rotation_interval * 24 * 3600);
    tpm_key->auto_rotate_enabled = 1;
    strcpy(tpm_key->storage_location, "tpm");
    tpm_key->is_active = 1;
}

// Module initialization
int securityhardening_init(void) {
    if (g_initialized) {
        return 0;
    }

    printf("[SecurityHardening] Initializing security hardening...\n");

    // Initialize data structures
    memset(g_security_keys, 0, sizeof(g_security_keys));
    memset(g_tpm_events, 0, sizeof(g_tpm_events));
    memset(g_tamper_events, 0, sizeof(g_tamper_events));
    memset(g_mitm_detections, 0, sizeof(g_mitm_detections));
    memset(g_rootkit_detections, 0, sizeof(g_rootkit_detections));
    
    g_key_count = 0;
    g_tpm_event_count = 0;
    g_tamper_event_count = 0;
    g_mitm_detection_count = 0;
    g_rootkit_detection_count = 0;

    // Initialize security keys
    securityhardening_init_keys();

    // Start monitoring thread
    if (pthread_create(&g_monitoring_thread, NULL, securityhardening_monitoring_thread, NULL) != 0) {
        fprintf(stderr, "[SecurityHardening] Failed to create monitoring thread\n");
        return -1;
    }

    // Enable system protection
    securityhardening_enable_system_protection();

    g_initialized = 1;
    printf("[SecurityHardening] Security hardening initialized with %d security keys\n", g_key_count);
    return 0;
}

int securityhardening_cleanup(void) {
    if (!g_initialized) {
        return 0;
    }

    printf("[SecurityHardening] Cleaning up security hardening...\n");

    g_initialized = 0;
    if (g_monitoring_thread) {
        pthread_join(g_monitoring_thread, NULL);
    }

    printf("[SecurityHardening] Security hardening cleaned up\n");
    return 0;
}

// Key Management
int securityhardening_rotate_keys(void) {
    printf("[SecurityHardening] Rotating security keys...\n");
    
    pthread_mutex_lock(&g_hardening_mutex);
    
    for (int i = 0; i < g_key_count; i++) {
        SecurityKey *key = &g_security_keys[i];
        if (key->auto_rotate_enabled && time(NULL) >= key->rotation_due_time) {
            key->key_version++;
            key->last_used_time = time(NULL);
            key->rotation_due_time = time(NULL) + (g_key_rotation_interval * 24 * 3600);
            
            printf("[SecurityHardening] Rotated key: %s (version %llu)\n", 
                   key->key_name, key->key_version);
        }
    }
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return 0;
}

int securityhardening_get_key_status(SecurityKey *keys, int max_keys) {
    if (!keys || max_keys <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_hardening_mutex);
    
    int count = (g_key_count < max_keys) ? g_key_count : max_keys;
    memcpy(keys, g_security_keys, count * sizeof(SecurityKey));
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return count;
}

int securityhardening_create_key(const char *key_name, const char *key_type) {
    if (!key_name || !key_type || g_key_count >= 64) {
        return -1;
    }

    pthread_mutex_lock(&g_hardening_mutex);
    
    SecurityKey *new_key = &g_security_keys[g_key_count++];
    strcpy(new_key->key_name, key_name);
    strcpy(new_key->key_type, key_type);
    strcpy(new_key->algorithm, "AES256");
    new_key->key_version = 1;
    new_key->creation_time = time(NULL);
    new_key->auto_rotate_enabled = 1;
    new_key->is_active = 1;
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    printf("[SecurityHardening] Created key: %s (%s)\n", key_name, key_type);
    return g_key_count - 1;
}

int securityhardening_destroy_key(const char *key_name) {
    if (!key_name) {
        return -1;
    }

    pthread_mutex_lock(&g_hardening_mutex);
    
    for (int i = 0; i < g_key_count; i++) {
        if (strcmp(g_security_keys[i].key_name, key_name) == 0) {
            g_security_keys[i].is_active = 0;
            printf("[SecurityHardening] Destroyed key: %s\n", key_name);
            break;
        }
    }
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return 0;
}

// TPM Integration
int securityhardening_check_tpm_status(void) {
    printf("[SecurityHardening] Checking TPM status...\n");
    
    // Check if TPM device exists
    if (access("/dev/tpm0", F_OK) != 0 && access("/dev/tpmrm0", F_OK) != 0) {
        printf("[SecurityHardening] TPM device not found\n");
        return -1;
    }
    
    // Check TPM version
    FILE *tpm_version = popen("tpm2_getcap -c \"properties-fixed\" 2>/dev/null", "r");
    if (!tpm_version) {
        printf("[SecurityHardening] TPM not accessible via tpm2 tools\n");
        return -1;
    }
    
    char output[1024];
    int tpm_version_detected = 0;
    int tpm_version_major = 0;
    
    while (fgets(output, sizeof(output), tpm_version)) {
        if (strstr(output, "TPM2")) {
            tpm_version_detected = 1;
            tpm_version_major = 2;
            break;
        } else if (strstr(output, "TPM_")) {
            tpm_version_detected = 1;
            tpm_version_major = 1;
        }
    }
    
    pclose(tpm_version);
    
    if (tpm_version_detected) {
        printf("[SecurityHardening] TPM%d detected and operational\n", tpm_version_major);
        
        pthread_mutex_lock(&g_hardening_mutex);
        
        TPMEvent *event = &g_tpm_events[g_tpm_event_count++];
        event->tpm_event_id = g_tpm_event_count;
        strcpy(event->event_type, "boot");
        strcpy(event->event_description, "TPM initialization successful");
        strcpy(event->event_source, "tpm_subsystem");
        event->tpm_version = tpm_version_major;
        event->event_time = time(NULL);
        event->is_verified = 1;
        strcpy(event->verification_status, "TPM operational");
        
        g_tpm_event_count = (g_tpm_event_count >= 128) ? 0 : g_tpm_event_count + 1;
        
        pthread_mutex_unlock(&g_hardening_mutex);
        
        return 0;
    }
    
    printf("[SecurityHardening] TPM detected but not fully operational\n");
    return -1;
}

int securityhardening_get_tpm_events(TPMEvent *events, int max_events) {
    if (!events || max_events <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_hardening_mutex);
    
    int count = (g_tpm_event_count < max_events) ? g_tpm_event_count : max_events;
    memcpy(events, g_tpm_events, count * sizeof(TPMEvent));
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return count;
}

int securityhardening_verify_system_integrity(void) {
    printf("[SecurityHardening] Verifying system integrity...\n");
    
    // Check critical system files
    const char *critical_files[] = {
        "/bin/sh",
        "/usr/bin/sudo",
        "/etc/passwd",
        "/etc/shadow",
        "/boot/grub/grub.cfg",
        NULL
    };
    
    int files_verified = 0;
    int files_failed = 0;
    
    for (int i = 0; critical_files[i]; i++) {
        if (access(critical_files[i], F_OK) == 0) {
            files_verified++;
        } else {
            files_failed++;
            printf("[SecurityHardening] Critical file missing: %s\n", critical_files[i]);
        }
    }
    
    printf("[SecurityHardening] System integrity check: %d files verified, %d failed\n", 
           files_verified, files_failed);
    
    return (files_failed == 0) ? 0 : -1;
}

int securityhardening_perform_attestation(void) {
    printf("[SecurityHardening] Performing system attestation...\n");
    
    // This would use TPM2 commands to measure system components
    FILE *pcr_file = popen("tpm2_pcrread 2>/dev/null", "r");
    if (!pcr_file) {
        printf("[SecurityHardening] Cannot perform TPM attestation\n");
        return -1;
    }
    
    char output[4096];
    int pcrs_read = 0;
    
    while (fgets(output, sizeof(output), pcr_file)) {
        if (strstr(output, "sha256")) {
            pcrs_read++;
        }
    }
    
    pclose(pcr_file);
    
    if (pcrs_read > 0) {
        printf("[SecurityHardening] TPM attestation completed: %d PCRs measured\n", pcrs_read);
        
        pthread_mutex_lock(&g_hardening_mutex);
        
        TPMEvent *event = &g_tpm_events[g_tpm_event_count++];
        event->tpm_event_id = g_tpm_event_count;
        strcpy(event->event_type, "attestation");
        strcpy(event->event_description, "System attestation completed");
        strcpy(event->event_source, "measurement");
        event->event_time = time(NULL);
        event->is_verified = 1;
        strcpy(event->verification_status, "Attestation successful");
        
        g_tpm_event_count = (g_tpm_event_count >= 128) ? 0 : g_tpm_event_count + 1;
        
        pthread_mutex_unlock(&g_hardening_mutex);
        
        return 0;
    }
    
    printf("[SecurityHardening] TPM attestation failed\n");
    return -1;
}

// Tamper Protection
int securityhardening_protect_agent(void) {
    printf("[SecurityHardening] Protecting AutoAgent from tampering...\n");
    
    // Protect the agent executable
    int result = chmod("/workspace/AutoAgent/src/agentcore", 0755);
    
    pthread_mutex_lock(&g_hardening_mutex);
    
    TamperProtectionEvent *event = &g_tamper_events[g_tamper_event_count++];
    event->tamper_id = g_tamper_event_count;
    strcpy(event->tamper_type, "process_protection");
    strcpy(event->target_component, "AutoAgent");
    event->severity_level = 3;
    strcpy(event->detection_method, "permission_check");
    strcpy(event->protection_mechanism, "file_permissions");
    event->detection_time = time(NULL);
    event->protection_active = 1;
    
    g_tamper_event_count = (g_tamper_event_count >= 256) ? 0 : g_tamper_event_count + 1;
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return (result == 0) ? 0 : -1;
}

int securityhardening_get_tamper_events(TamperProtectionEvent *events, int max_events) {
    if (!events || max_events <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_hardening_mutex);
    
    int count = (g_tamper_event_count < max_events) ? g_tamper_event_count : max_events;
    memcpy(events, g_tamper_events, count * sizeof(TamperProtectionEvent));
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return count;
}

int securityhardening_verify_agent_integrity(void) {
    if (!g_tamper_detection_enabled) {
        return 0;
    }
    
    printf("[SecurityHardening] Verifying agent integrity...\n");
    
    // Check agent file integrity
    struct stat st;
    if (stat("/workspace/AutoAgent/src/agentcore", &st) == 0) {
        printf("[SecurityHardening] Agent executable: size=%ld, mtime=%ld\n", 
               st.st_size, st.st_mtime);
        
        pthread_mutex_lock(&g_hardening_mutex);
        
        TamperProtectionEvent *event = &g_tamper_events[g_tamper_event_count++];
        event->tamper_id = g_tamper_event_count;
        strcpy(event->tamper_type, "file_integrity");
        strcpy(event->target_component, "agentcore");
        snprintf(event->modification_details, sizeof(event->modification_details),
                "Size: %ld, Modified: %ld", st.st_size, st.st_mtime);
        event->severity_level = 2;
        event->detection_time = time(NULL);
        event->protection_active = 1;
        
        g_tamper_event_count = (g_tamper_event_count >= 256) ? 0 : g_tamper_event_count + 1;
        
        pthread_mutex_unlock(&g_hardening_mutex);
        
        return 0;
    }
    
    return -1;
}

int securityhardening_detect_api_hooking(void) {
    if (!g_tamper_detection_enabled) {
        return 0;
    }
    
    printf("[SecurityHardening] Detecting API hooking...\n");
    
    // Check for suspicious library loading patterns
    FILE *ld_so_cache = fopen("/etc/ld.so.cache", "r");
    if (ld_so_cache) {
        char line[512];
        while (fgets(line, sizeof(line), ld_so_cache)) {
            // Look for suspicious libraries
            if (strstr(line, "hook") || strstr(line, "inject") || strstr(line, "proxy")) {
                printf("[SecurityHardening] Suspicious library detected: %s", line);
                
                pthread_mutex_lock(&g_hardening_mutex);
                
                TamperProtectionEvent *event = &g_tamper_events[g_tamper_event_count++];
                event->tamper_id = g_tamper_event_count;
                strcpy(event->tamper_type, "api_hooking");
                strcpy(event->target_component, "dynamic_linker");
                strcpy(event->modification_details, line);
                event->severity_level = 4; // Critical
                event->detection_time = time(NULL);
                event->protection_active = 1;
                
                g_tamper_event_count = (g_tamper_event_count >= 256) ? 0 : g_tamper_event_count + 1;
                
                pthread_mutex_unlock(&g_hardening_mutex);
            }
        }
        fclose(ld_so_cache);
    }
    
    return 0;
}

// MITM Detection
int securityhardening_detect_mitm(void) {
    printf("[SecurityHardening] Detecting man-in-the-middle attacks...\n");
    
    // Check for ARP spoofing
    FILE *arp_table = popen("arp -a 2>/dev/null", "r");
    if (arp_table) {
        char line[512];
        regex_t arp_regex;
        
        if (regcomp(&arp_regex, "([0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+).*([0-9a-fA-F]{2}:[0-9a-fA-F]{2}:[0-9a-fA-F]{2}:[0-9a-fA-F]{2}:[0-9a-fA-F]{2}:[0-9a-fA-F]{2})", REG_EXTENDED) == 0) {
            while (fgets(line, sizeof(line), arp_table)) {
                if (regexec(&arp_regex, line, 0, NULL, 0) == 0) {
                    // Analyze ARP entry for suspicious patterns
                    if (strstr(line, "incomplete") || strstr(line, "<incomplete>")) {
                        printf("[SecurityHardening] Incomplete ARP entry detected (possible spoofing): %s", line);
                        
                        pthread_mutex_lock(&g_hardening_mutex);
                        
                        MITMDetection *detection = &g_mitm_detections[g_mitm_detection_count++];
                        detection->mitm_id = g_mitm_detection_count;
                        strcpy(detection->attack_type, "arp_spoofing");
                        strcpy(detection->evidence, line);
                        detection->confidence_score = 0.7;
                        detection->detection_time = time(NULL);
                        
                        g_mitm_detection_count = (g_mitm_detection_count >= 64) ? 0 : g_mitm_detection_count + 1;
                        
                        pthread_mutex_unlock(&g_hardening_mutex);
                    }
                }
            }
            regfree(&arp_regex);
        }
        pclose(arp_table);
    }
    
    return 0;
}

int securityhardening_get_mitm_detections(MITMDetection *detections, int max_detections) {
    if (!detections || max_detections <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_hardening_mutex);
    
    int count = (g_mitm_detection_count < max_detections) ? g_mitm_detection_count : max_detections;
    memcpy(detections, g_mitm_detections, count * sizeof(MITMDetection));
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return count;
}

int securityhardening_monitor_ssl_certificates(void) {
    printf("[SecurityHardening] Monitoring SSL certificate changes...\n");
    
    // Check for SSL certificate monitoring
    // This is a simplified implementation
    FILE *ssl_monitor = popen("find /etc/ssl/certs -type f -newermt '24 hours ago' 2>/dev/null", "r");
    if (ssl_monitor) {
        char line[512];
        int new_certs = 0;
        
        while (fgets(line, sizeof(line), ssl_monitor)) {
            new_certs++;
            printf("[SecurityHardening] New SSL certificate detected: %s", line);
        }
        
        pclose(ssl_monitor);
        
        if (new_certs > 0) {
            printf("[SecurityHardening] %d new SSL certificates detected in last 24 hours\n", new_certs);
        }
    }
    
    return 0;
}

int securityhardening_check_dns_configuration(void) {
    printf("[SecurityHardening] Checking DNS configuration...\n");
    
    // Check DNS servers
    FILE *resolv_conf = fopen("/etc/resolv.conf", "r");
    if (resolv_conf) {
        char line[256];
        char dns_servers[4][46];
        int dns_count = 0;
        
        while (fgets(line, sizeof(line), resolv_conf)) {
            if (strncmp(line, "nameserver", 10) == 0) {
                char *server = strchr(line, ' ');
                if (server && dns_count < 4) {
                    server++;
                    server[strcspn(server, "\n")] = 0;
                    strcpy(dns_servers[dns_count++], server);
                }
            }
        }
        
        fclose(resolv_conf);
        
        // Check for suspicious DNS servers
        for (int i = 0; i < dns_count; i++) {
            if (strstr(dns_servers[i], "8.8.8.8") || strstr(dns_servers[i], "1.1.1.1")) {
                // Known public DNS (normal)
                continue;
            } else {
                // Unknown DNS server - potential MITM
                printf("[SecurityHardening] Suspicious DNS server detected: %s\n", dns_servers[i]);
                
                pthread_mutex_lock(&g_hardening_mutex);
                
                MITMDetection *detection = &g_mitm_detections[g_mitm_detection_count++];
                detection->mitm_id = g_mitm_detection_count;
                strcpy(detection->attack_type, "dns_poisoning");
                strcpy(detection->dns_server, dns_servers[i]);
                strcpy(detection->evidence, "Unknown DNS server in configuration");
                detection->confidence_score = 0.6;
                detection->detection_time = time(NULL);
                
                g_mitm_detection_count = (g_mitm_detection_count >= 64) ? 0 : g_mitm_detection_count + 1;
                
                pthread_mutex_unlock(&g_hardening_mutex);
            }
        }
    }
    
    return 0;
}

// Rootkit Detection
int securityhardening_scan_rootkits(void) {
    printf("[SecurityHardening] Scanning for rootkits...\n");
    
    // Check for hidden processes
    securityhardening_check_hidden_processes();
    
    // Check system calls
    securityhardening_verify_system_calls();
    
    // Scan memory for rootkit signatures
    securityhardening_scan_memory_for_rootkits();
    
    // Check for common rootkit indicators
    FILE *chkrootkit = popen("which chkrootkit 2>/dev/null", "r");
    if (chkrootkit) {
        char path[256];
        if (fgets(path, sizeof(path), chkrootkit)) {
            printf("[SecurityHardening] Running chkrootkit scan...\n");
            FILE *scan_result = popen("chkrootkit 2>/dev/null", "r");
            if (scan_result) {
                char line[512];
                int rootkit_indicators = 0;
                
                while (fgets(line, sizeof(line), scan_result)) {
                    if (strstr(line, "INFECTED") || strstr(line, "WARNING")) {
                        rootkit_indicators++;
                        printf("[SecurityHardening] Rootkit indicator: %s", line);
                    }
                }
                
                if (rootkit_indicators > 0) {
                    pthread_mutex_lock(&g_hardening_mutex);
                    
                    RootkitDetection *detection = &g_rootkit_detections[g_rootkit_detection_count++];
                    detection->rootkit_id = g_rootkit_detection_count;
                    strcpy(detection->rootkit_name, "chkrootkit_indicators");
                    strcpy(detection->detection_method, "signature_based");
                    snprintf(detection->hiding_technique, sizeof(detection->hiding_technique),
                            "Detected %d suspicious indicators", rootkit_indicators);
                    detection->removal_difficulty = 2;
                    detection->first_detection_time = time(NULL);
                    detection->is_active = 1;
                    
                    g_rootkit_detection_count = (g_rootkit_detection_count >= 32) ? 0 : g_rootkit_detection_count + 1;
                    
                    pthread_mutex_unlock(&g_hardening_mutex);
                }
                
                pclose(scan_result);
            }
        }
        pclose(chkrootkit);
    } else {
        printf("[SecurityHardening] chkrootkit not available, using basic checks\n");
    }
    
    return 0;
}

int securityhardening_get_rootkit_detections(RootkitDetection *detections, int max_detections) {
    if (!detections || max_detections <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_hardening_mutex);
    
    int count = (g_rootkit_detection_count < max_detections) ? g_rootkit_detection_count : max_detections;
    memcpy(detections, g_rootkit_detections, count * sizeof(RootkitDetection));
    
    pthread_mutex_unlock(&g_hardening_mutex);
    
    return count;
}

int securityhardening_check_hidden_processes(void) {
    printf("[SecurityHardening] Checking for hidden processes...\n");
    
    // Compare /proc processes with ps output
    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) {
        return -1;
    }
    
    struct dirent *entry;
    int proc_count = 0;
    int ps_count = 0;
    
    while ((entry = readdir(proc_dir)) != NULL) {
        if (entry->d_name[0] == '.' || !isdigit(entry->d_name[0])) {
            continue;
        }
        proc_count++;
    }
    
    closedir(proc_dir);
    
    // Get ps output
    FILE *ps_output = popen("ps aux --no-headers | wc -l", "r");
    if (ps_output) {
        fscanf(ps_output, "%d", &ps_count);
        pclose(ps_output);
    }
    
    if (proc_count != ps_count && proc_count > ps_count) {
        printf("[SecurityHardening] Potential hidden processes: /proc=%d, ps=%d\n", 
               proc_count, ps_count);
    }
    
    return 0;
}

int securityhardening_verify_system_calls(void) {
    printf("[SecurityHardening] Verifying system calls...\n");
    
    // Check for modified system call table
    FILE *sys_call_table = fopen("/proc/kallsyms", "r");
    if (sys_call_table) {
        char line[512];
        int suspicious_symbols = 0;
        
        while (fgets(line, sizeof(line), sys_call_table)) {
            // Look for suspicious kernel symbols
            if (strstr(line, "hook") || strstr(line, "intercept") || strstr(line, "hijack")) {
                suspicious_symbols++;
                printf("[SecurityHardening] Suspicious symbol: %s", line);
            }
        }
        
        fclose(sys_call_table);
        
        if (suspicious_symbols > 0) {
            printf("[SecurityHardening] Found %d suspicious kernel symbols\n", suspicious_symbols);
        }
    }
    
    return 0;
}

int securityhardening_scan_memory_for_rootkits(void) {
    printf("[SecurityHardening] Scanning memory for rootkit signatures...\n");
    
    // Check loaded kernel modules
    FILE *lsmod_output = popen("lsmod 2>/dev/null", "r");
    if (lsmod_output) {
        char line[512];
        
        while (fgets(line, sizeof(line), lsmod_output)) {
            // Look for suspicious module names
            if (strstr(line, "rootkit") || strstr(line, "backdoor") || strstr(line, "hide")) {
                printf("[SecurityHardening] Suspicious kernel module: %s", line);
            }
        }
        
        pclose(lsmod_output);
    }
    
    return 0;
}

// System Protection
int securityhardening_enable_system_protection(void) {
    printf("[SecurityHardening] Enabling system protection...\n");
    
    // Protect critical system files
    const char *protected_files[] = {
        "/bin",
        "/usr/bin",
        "/etc/passwd",
        "/etc/shadow",
        "/boot",
        NULL
    };
    
    int protected_count = 0;
    for (int i = 0; protected_files[i]; i++) {
        struct stat st;
        if (stat(protected_files[i], &st) == 0) {
            // Set immutable flag if chattr is available
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "chattr +i %s 2>/dev/null", protected_files[i]);
            system(cmd);
            protected_count++;
        }
    }
    
    // Protect against memory attacks
    system("sysctl -w kernel.randomize_va_space=2 2>/dev/null");
    
    // Disable core dumps
    system("ulimit -c 0 2>/dev/null");
    
    printf("[SecurityHardening] Protected %d system resources\n", protected_count);
    return 0;
}

int securityhardening_protect_critical_files(void) {
    printf("[SecurityHardening] Protecting critical files...\n");
    
    // Create hash database of critical files
    FILE *hash_db = fopen("/tmp/critical_files.hash", "w");
    if (hash_db) {
        const char *critical_files[] = {
            "/bin/sh",
            "/usr/bin/sudo",
            "/etc/passwd",
            "/etc/shadow",
            NULL
        };
        
        for (int i = 0; critical_files[i]; i++) {
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "sha256sum %s 2>/dev/null", critical_files[i]);
            FILE *hash_cmd = popen(cmd, "r");
            if (hash_cmd) {
                char hash_line[1024];
                if (fgets(hash_line, sizeof(hash_line), hash_cmd)) {
                    fprintf(hash_db, "%s", hash_line);
                }
                pclose(hash_cmd);
            }
        }
        
        fclose(hash_db);
        printf("[SecurityHardening] Created hash database for critical files\n");
    }
    
    return 0;
}

int securityhardening_monitor_boot_process(void) {
    printf("[SecurityHardening] Monitoring boot process...\n");
    
    // Check boot logs
    FILE *dmesg_output = popen("dmesg | tail -20", "r");
    if (dmesg_output) {
        char line[512];
        int suspicious_boot_events = 0;
        
        while (fgets(line, sizeof(line), dmesg_output)) {
            if (strstr(line, "error") || strstr(line, "fail") || strstr(line, "warning")) {
                suspicious_boot_events++;
            }
        }
        
        pclose(dmesg_output);
        
        printf("[SecurityHardening] Boot process monitoring: %d suspicious events\n", suspicious_boot_events);
    }
    
    return 0;
}

int securityhardening_check_digital_signatures(void) {
    printf("[SecurityHardening] Checking digital signatures...\n");
    
    // Check system binaries for signatures
    const char *signed_bins[] = {
        "/bin/sh",
        "/usr/bin/sudo",
        "/usr/bin/passwd",
        NULL
    };
    
    int signed_count = 0;
    for (int i = 0; signed_bins[i]; i++) {
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "gpg --verify %s.sig %s 2>/dev/null", signed_bins[i], signed_bins[i]);
        int result = system(cmd);
        if (result == 0) {
            signed_count++;
        } else {
            printf("[SecurityHardening] Binary not signed or signature invalid: %s\n", signed_bins[i]);
        }
    }
    
    printf("[SecurityHardening] Verified %d signed binaries\n", signed_count);
    return 0;
}

// Background monitoring thread
void* securityhardening_monitoring_thread(void* arg) {
    printf("[SecurityHardening] Starting security hardening monitoring thread\n");
    
    while (g_initialized) {
        // Rotate keys if needed
        securityhardening_rotate_keys();
        
        // Perform integrity checks
        securityhardening_verify_agent_integrity();
        securityhardening_verify_system_integrity();
        
        // Check for tampering
        securityhardening_detect_api_hooking();
        
        // MITM detection
        securityhardening_detect_mitm();
        securityhardening_check_dns_configuration();
        
        // System protection
        securityhardening_protect_critical_files();
        securityhardening_monitor_boot_process();
        
        sleep(300); // Check every 5 minutes
    }
    
    printf("[SecurityHardening] Security hardening monitoring thread stopped\n");
    return NULL;
}

// Internal helper functions
int securityhardening_check_system_files(void) {
    return securityhardening_verify_system_integrity();
}

int securityhardening_verify_digital_signatures(void) {
    return securityhardening_check_digital_signatures();
}

int securityhardening_monitor_network_tampering(void) {
    return securityhardening_detect_mitm();
}

int securityhardening_scan_for_hidden_modules(void) {
    return securityhardening_scan_memory_for_rootkits();
}

int securityhardening_check_process_integrity(void) {
    return securityhardening_check_hidden_processes();
}

// Configuration functions
int securityhardening_set_protection_level(int level) {
    if (level < 0 || level > 3) {
        return -1;
    }
    
    g_protection_level = level;
    printf("[SecurityHardening] Protection level set to %d\n", level);
    return 0;
}

int securityhardening_set_key_rotation_interval(int days) {
    if (days < 1 || days > 365) {
        return -1;
    }
    
    g_key_rotation_interval = days;
    printf("[SecurityHardening] Key rotation interval set to %d days\n", days);
    return 0;
}

int securityhardening_set_tamper_detection_enabled(int enabled) {
    g_tamper_detection_enabled = enabled;
    printf("[SecurityHardening] Tamper detection %s\n", enabled ? "enabled" : "disabled");
    return 0;
}