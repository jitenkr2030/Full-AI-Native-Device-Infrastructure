/*
AutoAgent Security Monitor Module
Device Security: Malware, Ransomware, Unauthorized Access, Firewall Monitoring
Version: 1.0.0
*/

#ifndef __SecurityMonitorModule__
#define __SecurityMonitorModule__

#include "../../src/autoagent_defines.h"

// Module initialization and cleanup
int securitymonitor_init(void);
int securitymonitor_cleanup(void);

// Device Security Functions
int securitymonitor_detect_malware_behavior(MalwareDetection *detections, int max_detections);
int securitymonitor_analyze_ransomware_activity(RansomwareAnalysis *analysis, int max_analysis);
int securitymonitor_monitor_unauthorized_access(UnauthorizedAccessEvent *events, int max_events);
int securitymonitor_detect_firewall_changes(FirewallRuleChange *changes, int max_changes);

// Real-time protection
int securitymonitor_start_real_time_protection(void);
int securitymonitor_stop_real_time_protection(void);
int securitymonitor_get_protection_status(void);

// Threat management
int securitymonitor_quarantine_threat(const char *threat_id);
int securitymonitor_whitelist_process(const char *process_name);
int securitymonitor_get_threat_report(void);

// Configuration
int securitymonitor_set_scan_interval(int seconds);
int securitymonitor_set_behavioral_analysis_enabled(int enabled);
int securitymonitor_set_threat_response_level(int level);

// Background monitoring thread
void* securitymonitor_monitoring_thread(void* arg);

// Internal helper functions
int securitymonitor_scan_process_behavior(void);
int securitymonitor_analyze_file_encryption_patterns(void);
int securitymonitor_monitor_network_connections(void);
int securitymonitor_check_firewall_integrity(void);
int securitymonitor_perform_behavioral_analysis(void);
int securitymonitor_update_threat_signatures(void);

#endif // __SecurityMonitorModule__