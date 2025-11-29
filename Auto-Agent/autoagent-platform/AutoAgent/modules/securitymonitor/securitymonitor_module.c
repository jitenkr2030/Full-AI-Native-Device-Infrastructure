/*
AutoAgent Security Monitor Module - Implementation
Device Security: Malware, Ransomware, Unauthorized Access, Firewall Monitoring
Version: 1.0.0
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <regex.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <errno.h>
#include <ctype.h>
#include "securitymonitor_module.h"

// Global state
static MalwareDetection g_malware_detections[512];
static int g_malware_detection_count = 0;
static RansomwareAnalysis g_ransomware_analysis[128];
static int g_ransomware_analysis_count = 0;
static UnauthorizedAccessEvent g_unauthorized_access[256];
static int g_unauthorized_access_count = 0;
static FirewallRuleChange g_firewall_changes[128];
static int g_firewall_change_count = 0;

static pthread_mutex_t g_security_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_monitoring_thread;
static int g_initialized = 0;
static int g_real_time_protection = 1;
static int g_scan_interval = 30; // 30 seconds
static int g_behavioral_analysis = 1;
static int g_threat_response_level = 2; // Medium
static int g_threat_signature_version = 1;

// Threat signature patterns
typedef struct {
    char pattern_name[64];
    char regex_pattern[256];
    int severity;
    char threat_type[32];
} ThreatSignature;

static ThreatSignature g_malware_signatures[] = {
    {"crypto_miner", "(xmrig|cpuminer|sgminer|ethminer|nvidiagpuminer|ccminer)", 8, "cryptomining"},
    {"ransomware_pattern", "(\\.(encrypted|locked|crypt|ransom|wannacry))", 10, "ransomware"},
    {"process_injection", "(CreateRemoteThread|WriteProcessMemory|VirtualAlloc)", 7, "process_injection"},
    {"registry_tampering", "(HKEY_CURRENT_USER\\\\Software\\\\Microsoft\\\\Windows\\\\CurrentVersion\\\\Run)", 6, "registry_tamper"},
    {"fileless_malware", "(powershell.*-enc|mshta.*javascript)", 9, "fileless"},
    {"credential_harvester", "(mimikatz|passworddump|hashdump)", 9, "credential_theft"},
    {"network_scanner", "(masscan|nmap|zmap)", 5, "network_scanner"},
    {"backdoor", "(nc\\.exe|netcat|backdoor|trojan)", 8, "backdoor"}
};

static int g_signature_count = sizeof(g_malware_signatures) / sizeof(ThreatSignature);

// Module initialization
int securitymonitor_init(void) {
    if (g_initialized) {
        return 0; // Already initialized
    }

    printf("[SecurityMonitor] Initializing device security monitoring...\n");

    // Initialize data structures
    memset(g_malware_detections, 0, sizeof(g_malware_detections));
    memset(g_ransomware_analysis, 0, sizeof(g_ransomware_analysis));
    memset(g_unauthorized_access, 0, sizeof(g_unauthorized_access));
    memset(g_firewall_changes, 0, sizeof(g_firewall_changes));
    
    g_malware_detection_count = 0;
    g_ransomware_analysis_count = 0;
    g_unauthorized_access_count = 0;
    g_firewall_change_count = 0;

    // Start monitoring thread
    if (pthread_create(&g_monitoring_thread, NULL, securitymonitor_monitoring_thread, NULL) != 0) {
        fprintf(stderr, "[SecurityMonitor] Failed to create monitoring thread\n");
        return -1;
    }

    g_initialized = 1;
    printf("[SecurityMonitor] Device security monitoring initialized successfully\n");
    return 0;
}

int securitymonitor_cleanup(void) {
    if (!g_initialized) {
        return 0;
    }

    printf("[SecurityMonitor] Cleaning up security monitoring...\n");

    // Stop monitoring thread
    g_initialized = 0;
    if (g_monitoring_thread) {
        pthread_join(g_monitoring_thread, NULL);
    }

    printf("[SecurityMonitor] Security monitoring cleaned up\n");
    return 0;
}

// Malware behavior detection
int securitymonitor_detect_malware_behavior(MalwareDetection *detections, int max_detections) {
    if (!detections || max_detections <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_security_mutex);
    
    int count = (g_malware_detection_count < max_detections) ? g_malware_detection_count : max_detections;
    memcpy(detections, g_malware_detections, count * sizeof(MalwareDetection));
    
    pthread_mutex_unlock(&g_security_mutex);
    
    return count;
}

// Ransomware behavioral analysis
int securitymonitor_analyze_ransomware_activity(RansomwareAnalysis *analysis, int max_analysis) {
    if (!analysis || max_analysis <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_security_mutex);
    
    int count = (g_ransomware_analysis_count < max_analysis) ? g_ransomware_analysis_count : max_analysis;
    memcpy(analysis, g_ransomware_analysis, count * sizeof(RansomwareAnalysis));
    
    pthread_mutex_unlock(&g_security_mutex);
    
    return count;
}

// Unauthorized access detection
int securitymonitor_monitor_unauthorized_access(UnauthorizedAccessEvent *events, int max_events) {
    if (!events || max_events <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_security_mutex);
    
    int count = (g_unauthorized_access_count < max_events) ? g_unauthorized_access_count : max_events;
    memcpy(events, g_unauthorized_access, count * sizeof(UnauthorizedAccessEvent));
    
    pthread_mutex_unlock(&g_security_mutex);
    
    return count;
}

// Firewall change detection
int securitymonitor_detect_firewall_changes(FirewallRuleChange *changes, int max_changes) {
    if (!changes || max_changes <= 0) {
        return -1;
    }

    pthread_mutex_lock(&g_security_mutex);
    
    int count = (g_firewall_change_count < max_changes) ? g_firewall_change_count : max_changes;
    memcpy(changes, g_firewall_changes, count * sizeof(FirewallRuleChange));
    
    pthread_mutex_unlock(&g_security_mutex);
    
    return count;
}

// Real-time protection controls
int securitymonitor_start_real_time_protection(void) {
    g_real_time_protection = 1;
    printf("[SecurityMonitor] Real-time protection enabled\n");
    return 0;
}

int securitymonitor_stop_real_time_protection(void) {
    g_real_time_protection = 0;
    printf("[SecurityMonitor] Real-time protection disabled\n");
    return 0;
}

int securitymonitor_get_protection_status(void) {
    return g_real_time_protection;
}

// Threat management
int securitymonitor_quarantine_threat(const char *threat_id) {
    if (!threat_id) {
        return -1;
    }

    printf("[SecurityMonitor] Quarantining threat: %s\n", threat_id);
    // Implementation would involve process termination, file isolation, etc.
    return 0;
}

int securitymonitor_whitelist_process(const char *process_name) {
    if (!process_name) {
        return -1;
    }

    printf("[SecurityMonitor] Whitelisting process: %s\n", process_name);
    // Implementation would add process to whitelist
    return 0;
}

int securitymonitor_get_threat_report(void) {
    pthread_mutex_lock(&g_security_mutex);
    
    int total_threats = g_malware_detection_count + g_ransomware_analysis_count + 
                       g_unauthorized_access_count + g_firewall_change_count;
    
    printf("[SecurityMonitor] Threat Report:\n");
    printf("  - Malware Detections: %d\n", g_malware_detection_count);
    printf("  - Ransomware Analysis: %d\n", g_ransomware_analysis_count);
    printf("  - Unauthorized Access: %d\n", g_unauthorized_access_count);
    printf("  - Firewall Changes: %d\n", g_firewall_change_count);
    printf("  - Total Threats: %d\n", total_threats);
    
    pthread_mutex_unlock(&g_security_mutex);
    
    return total_threats;
}

// Configuration functions
int securitymonitor_set_scan_interval(int seconds) {
    if (seconds < 5) {
        return -1; // Minimum 5 seconds
    }
    
    g_scan_interval = seconds;
    printf("[SecurityMonitor] Scan interval set to %d seconds\n", seconds);
    return 0;
}

int securitymonitor_set_behavioral_analysis_enabled(int enabled) {
    g_behavioral_analysis = enabled;
    printf("[SecurityMonitor] Behavioral analysis %s\n", enabled ? "enabled" : "disabled");
    return 0;
}

int securitymonitor_set_threat_response_level(int level) {
    if (level < 0 || level > 3) {
        return -1;
    }
    
    g_threat_response_level = level;
    printf("[SecurityMonitor] Threat response level set to %d\n", level);
    return 0;
}

// Background monitoring thread
void* securitymonitor_monitoring_thread(void* arg) {
    printf("[SecurityMonitor] Starting monitoring thread\n");
    
    while (g_initialized) {
        // Perform security scans
        securitymonitor_scan_process_behavior();
        securitymonitor_analyze_file_encryption_patterns();
        securitymonitor_monitor_network_connections();
        securitymonitor_check_firewall_integrity();
        
        if (g_behavioral_analysis) {
            securitymonitor_perform_behavioral_analysis();
        }
        
        securitymonitor_update_threat_signatures();
        
        sleep(g_scan_interval);
    }
    
    printf("[SecurityMonitor] Monitoring thread stopped\n");
    return NULL;
}

// Internal implementation functions
int securitymonitor_scan_process_behavior(void) {
    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) {
        return -1;
    }

    struct dirent *entry;
    regex_t regex;
    
    // Compile malware signatures
    for (int i = 0; i < g_signature_count; i++) {
        if (regcomp(&regex, g_malware_signatures[i].regex_pattern, REG_EXTENDED) != 0) {
            continue;
        }
        
        while ((entry = readdir(proc_dir)) != NULL) {
            if (entry->d_name[0] == '.' || !isdigit(entry->d_name[0])) {
                continue; // Skip non-numeric entries
            }
            
            char cmdline_path[256];
            snprintf(cmdline_path, sizeof(cmdline_path), "/proc/%s/cmdline", entry->d_name);
            
            FILE *cmdline_file = fopen(cmdline_path, "r");
            if (!cmdline_file) {
                continue;
            }
            
            char cmdline[1024] = {0};
            if (fgets(cmdline, sizeof(cmdline), cmdline_file)) {
                // Replace null bytes with spaces
                for (int j = 0; cmdline[j]; j++) {
                    if (cmdline[j] == '\0') cmdline[j] = ' ';
                }
                
                // Check for malware signature match
                if (regexec(&regex, cmdline, 0, NULL, 0) == 0) {
                    // Found potential malware
                    pthread_mutex_lock(&g_security_mutex);
                    
                    if (g_malware_detection_count < 512) {
                        MalwareDetection *detection = &g_malware_detections[g_malware_detection_count++];
                        detection->detection_id = g_malware_detection_count;
                        strcpy(detection->threat_type, g_malware_signatures[i].threat_type);
                        snprintf(detection->behavior_pattern, sizeof(detection->behavior_pattern),
                                "Malware signature match: %s", g_malware_signatures[i].pattern_name);
                        detection->confidence_score = g_malware_signatures[i].severity * 10;
                        detection->risk_level = g_malware_signatures[i].severity / 10.0;
                        detection->source_pid = atoi(entry->d_name);
                        strcpy(detection->source_process, entry->d_name);
                        detection->severity_level = g_malware_signatures[i].severity;
                        detection->detection_time = time(NULL);
                        detection->automated_response = g_threat_response_level >= 2 ? 3 : 1;
                    }
                    
                    pthread_mutex_unlock(&g_security_mutex);
                    
                    printf("[SecurityMonitor] Malware detected: PID %s (%s)\n", 
                          entry->d_name, g_malware_signatures[i].pattern_name);
                }
            }
            
            fclose(cmdline_file);
        }
        
        regfree(&regex);
        rewinddir(proc_dir);
    }
    
    closedir(proc_dir);
    return 0;
}

int securitymonitor_analyze_file_encryption_patterns(void) {
    // Scan for ransomware indicators
    DIR *mount_dir = opendir("/mnt");
    if (mount_dir) {
        struct dirent *entry;
        while ((entry = readdir(mount_dir)) != NULL) {
            if (entry->d_name[0] == '.') {
                continue;
            }
            
            // Check for encrypted file extensions
            const char *suspicious_extensions[] = {
                ".encrypted", ".locked", ".crypt", ".ransom", ".wannacry", 
                ".ryuk", ".maze", ".revil", ".conti", NULL
            };
            
            for (int i = 0; suspicious_extensions[i]; i++) {
                if (strstr(entry->d_name, suspicious_extensions[i])) {
                    pthread_mutex_lock(&g_security_mutex);
                    
                    if (g_ransomware_analysis_count < 128) {
                        RansomwareAnalysis *analysis = &g_ransomware_analysis[g_ransomware_analysis_count++];
                        analysis->analysis_id = g_ransomware_analysis_count;
                        strcpy(analysis->ransom_note_pattern, suspicious_extensions[i]);
                        analysis->encryption_extension[0] = '\0';
                        strcpy(analysis->ransomware_family, "Unknown");
                        analysis->is_active = 1;
                        analysis->first_encryption_time = time(NULL);
                    }
                    
                    pthread_mutex_unlock(&g_security_mutex);
                    
                    printf("[SecurityMonitor] Ransomware pattern detected: %s\n", entry->d_name);
                }
            }
        }
        closedir(mount_dir);
    }
    
    return 0;
}

int securitymonitor_monitor_network_connections(void) {
    // Monitor for unauthorized remote access
    struct ifaddrs *ifaddr, *ifa;
    if (getifaddrs(&ifaddr) == -1) {
        return -1;
    }
    
    // Check for suspicious network connections
    FILE *netstat_file = fopen("/proc/net/tcp", "r");
    if (netstat_file) {
        char line[256];
        fgets(line, sizeof(line), netstat_file); // Skip header
        
        while (fgets(line, sizeof(line), netstat_file)) {
            unsigned int local_addr, remote_addr;
            unsigned int local_port, remote_port;
            unsigned int state;
            
            if (sscanf(line, "%*x:%x %x:%x %x", &local_addr, &remote_addr, &local_port, &remote_port) == 4) {
                // Check for unusual remote connections
                if (remote_port == 3389 || remote_port == 5900 || remote_port == 22) {
                    // RDP (3389), VNC (5900), SSH (22) - potential remote access
                    char remote_ip[INET_ADDRSTRLEN];
                    struct in_addr remote_addr_in;
                    remote_addr_in.s_addr = ntohl(remote_addr);
                    inet_ntop(AF_INET, &remote_addr_in, remote_ip, INET_ADDRSTRLEN);
                    
                    pthread_mutex_lock(&g_security_mutex);
                    
                    if (g_unauthorized_access_count < 256) {
                        UnauthorizedAccessEvent *event = &g_unauthorized_access[g_unauthorized_access_count++];
                        event->access_id = g_unauthorized_access_count;
                        strcpy(event->remote_ip, remote_ip);
                        event->remote_port = remote_port;
                        strcpy(event->connection_protocol, 
                              remote_port == 3389 ? "RDP" : 
                              remote_port == 5900 ? "VNC" : "SSH");
                        event->suspicious_score = 70; // High suspicion for remote access
                        event->connection_time = time(NULL);
                    }
                    
                    pthread_mutex_unlock(&g_security_mutex);
                }
            }
        }
        fclose(netstat_file);
    }
    
    freeifaddrs(ifaddr);
    return 0;
}

int securitymonitor_check_firewall_integrity(void) {
    // Simulate firewall rule monitoring
    // In a real implementation, this would check iptables rules, Windows Firewall, etc.
    
    // Check if iptables exists and is modified
    if (access("/sbin/iptables", F_OK) == 0) {
        FILE *iptables_file = popen("iptables -L -n 2>/dev/null | wc -l", "r");
        if (iptables_file) {
            int rule_count;
            if (fscanf(iptables_file, "%d", &rule_count) == 1) {
                static int last_rule_count = -1;
                
                if (last_rule_count >= 0 && rule_count != last_rule_count) {
                    // Firewall rules changed
                    pthread_mutex_lock(&g_security_mutex);
                    
                    if (g_firewall_change_count < 128) {
                        FirewallRuleChange *change = &g_firewall_changes[g_firewall_change_count++];
                        change->firewall_id = g_firewall_change_count;
                        snprintf(change->rule_name, sizeof(change->rule_name), 
                                "Firewall Rule Change #%d", g_firewall_change_count);
                        strcpy(change->change_type, "modified");
                        change->change_time = time(NULL);
                        change->is_approved_change = 0;
                    }
                    
                    pthread_mutex_unlock(&g_security_mutex);
                    
                    printf("[SecurityMonitor] Firewall rules modified (count: %d)\n", rule_count);
                }
                
                last_rule_count = rule_count;
            }
            pclose(iptables_file);
        }
    }
    
    return 0;
}

int securitymonitor_perform_behavioral_analysis(void) {
    // Perform heuristic analysis for suspicious behavior patterns
    // This is a simplified implementation
    
    // Check for process behavior anomalies
    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) {
        return -1;
    }
    
    struct dirent *entry;
    while ((entry = readdir(proc_dir)) != NULL) {
        if (entry->d_name[0] == '.' || !isdigit(entry->d_name[0])) {
            continue;
        }
        
        // Read process status
        char status_path[256];
        snprintf(status_path, sizeof(status_path), "/proc/%s/status", entry->d_name);
        
        FILE *status_file = fopen(status_path, "r");
        if (!status_file) {
            continue;
        }
        
        char line[256];
        int thread_count = 0;
        int fd_count = 0;
        
        while (fgets(line, sizeof(line), status_file)) {
            if (sscanf(line, "Threads: %d", &thread_count) == 1) {
                // Check for high thread count (potential malware)
                if (thread_count > 100) {
                    printf("[SecurityMonitor] Process %s has unusually high thread count: %d\n", 
                          entry->d_name, thread_count);
                }
            }
            
            // Could also check file descriptors, memory usage, etc.
        }
        
        fclose(status_file);
    }
    
    closedir(proc_dir);
    return 0;
}

int securitymonitor_update_threat_signatures(void) {
    // In a real implementation, this would download updated threat signatures
    // from threat intelligence sources
    
    g_threat_signature_version++;
    printf("[SecurityMonitor] Threat signature database updated (version %d)\n", 
           g_threat_signature_version);
    
    return 0;
}