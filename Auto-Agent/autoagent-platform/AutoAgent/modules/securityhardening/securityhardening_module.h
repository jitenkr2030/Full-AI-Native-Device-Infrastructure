/*
AutoAgent Security Hardening Module
Security Hardening: TPM Integration, Tamper Protection, MITM Detection, Rootkit Detection
Version: 1.0.0
*/

#ifndef __SecurityHardeningModule__
#define __SecurityHardeningModule__

#include "../../src/autoagent_defines.h"

// Module initialization and cleanup
int securityhardening_init(void);
int securityhardening_cleanup(void);

// Key Management
int securityhardening_rotate_keys(void);
int securityhardening_get_key_status(SecurityKey *keys, int max_keys);
int securityhardening_create_key(const char *key_name, const char *key_type);
int securityhardening_destroy_key(const char *key_name);

// TPM Integration
int securityhardening_check_tpm_status(void);
int securityhardening_get_tpm_events(TPMEvent *events, int max_events);
int securityhardening_verify_system_integrity(void);
int securityhardening_perform_attestation(void);

// Tamper Protection
int securityhardening_protect_agent(void);
int securityhardening_get_tamper_events(TamperProtectionEvent *events, int max_events);
int securityhardening_verify_agent_integrity(void);
int securityhardening_detect_api_hooking(void);

// MITM Detection
int securityhardening_detect_mitm(void);
int securityhardening_get_mitm_detections(MITMDetection *detections, int max_detections);
int securityhardening_monitor_ssl_certificates(void);
int securityhardening_check_dns_configuration(void);

// Rootkit Detection
int securityhardening_scan_rootkits(void);
int securityhardening_get_rootkit_detections(RootkitDetection *detections, int max_detections);
int securityhardening_check_hidden_processes(void);
int securityhardening_verify_system_calls(void);
int securityhardening_scan_memory_for_rootkits(void);

// System Protection
int securityhardening_enable_system_protection(void);
int securityhardening_protect_critical_files(void);
int securityhardening_monitor_boot_process(void);
int securityhardening_check_digital_signatures(void);

// Background monitoring
void* securityhardening_monitoring_thread(void* arg);

// Internal helper functions
int securityhardening_check_system_files(void);
int securityhardening_verify_digital_signatures(void);
int securityhardening_monitor_network_tampering(void);
int securityhardening_scan_for_hidden_modules(void);
int securityhardening_check_process_integrity(void);

// Configuration
int securityhardening_set_protection_level(int level);
int securityhardening_set_key_rotation_interval(int days);
int securityhardening_set_tamper_detection_enabled(int enabled);

#endif // __SecurityHardeningModule__