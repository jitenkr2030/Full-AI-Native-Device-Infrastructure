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

AutoAgent - Intelligent System Management Agent
Version: 1.0.0
Enterprise Features Module Header
*/

#if !defined(__EnterpriseModule__)
#define __EnterpriseModule__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <sys/types.h>
#include "../../src/autoagent_defines.h"

// Enterprise Module Global State
extern pthread_mutex_t enterprise_mutex;
extern int enterprise_initialized;
extern EnterpriseConfig* enterprise_config;

// Inventory Management API
int enterprise_init(void);
void enterprise_cleanup(void);
int enterprise_get_hardware_inventory(HardwareInventory** inventory, int* count);
int enterprise_add_hardware_inventory(HardwareInventory* hardware);
int enterprise_update_hardware_inventory(int hardware_id, HardwareInventory* hardware);
int enterprise_delete_hardware_inventory(int hardware_id);
int enterprise_get_software_inventory(SoftwareInventory** inventory, int* count);
int enterprise_add_software_inventory(SoftwareInventory* software);
int enterprise_update_software_inventory(int software_id, SoftwareInventory* software);
int enterprise_delete_software_inventory(int software_id);
int enterprise_install_software(char* package_path, char* install_params);
int enterprise_uninstall_software(char* software_name);
int enterprise_get_license_tracking(LicenseTracking** licenses, int* count);
int enterprise_add_license_tracking(LicenseTracking* license);
int enterprise_update_license_tracking(int license_id, LicenseTracking* license);
int enterprise_delete_license_tracking(int license_id);
int enterprise_get_subscription_tracking(SubscriptionTracking** subscriptions, int* count);
int enterprise_add_subscription_tracking(SubscriptionTracking* subscription);
int enterprise_update_subscription_tracking(int subscription_id, SubscriptionTracking* subscription);
int enterprise_delete_subscription_tracking(int subscription_id);
int enterprise_scan_device_hardware_ids(HardwareIdentifiers* device_ids);
int enterprise_get_hardware_identifiers(HardwareIdentifiers** devices, int* count);

// Compliance Management API
int enterprise_get_cis_benchmarks(CISBenchmark** benchmarks, int* count);
int enterprise_run_cis_benchmark_check(int benchmark_id, CISBenchmark* result);
int enterprise_get_os_updates(OSUpdateInfo** updates, int* count);
int enterprise_install_os_update(int update_id);
int enterprise_get_third_party_updates(ThirdPartySoftwareUpdate** updates, int* count);
int enterprise_install_third_party_update(int update_id);
int enterprise_create_compliance_policy(CompliancePolicy* policy);
int enterprise_update_compliance_policy(int policy_id, CompliancePolicy* policy);
int enterprise_delete_compliance_policy(int policy_id);
int enterprise_run_compliance_scan(int policy_id, ComplianceScanResult* result);
int enterprise_get_compliance_scan_results(ComplianceScanResult** results, int* count);
int enterprise_generate_compliance_report(int scan_id, char* report_path, char* format);

// Enterprise Deployment API
int enterprise_create_deployment_package(DeploymentPackage* package);
int enterprise_update_deployment_package(int package_id, DeploymentPackage* package);
int enterprise_delete_deployment_package(int package_id);
int enterprise_get_deployment_packages(DeploymentPackage** packages, int* count);
int enterprise_create_mass_deployment_job(MassDeploymentJob* job);
int enterprise_start_deployment_job(int job_id);
int enterprise_stop_deployment_job(int job_id);
int enterprise_get_deployment_job_status(int job_id, MassDeploymentJob* status);
int enterprise_get_deployment_job_results(int job_id, char* results_file);

// Auto-Update System API
int enterprise_get_auto_update_config(AutoUpdateSystem* config);
int enterprise_set_auto_update_config(AutoUpdateSystem* config);
int enterprise_check_for_updates_now(void);
int enterprise_download_updates(char* component_name);
int enterprise_install_updates(char* component_name, int require_approval);
int enterprise_rollback_update(char* component_name, char* version);
int enterprise_get_update_history(char* history_file);

// Agent Propagation API
int enterprise_create_propagation_job(AgentPropagationJob* job);
int enterprise_discover_network_devices(int job_id, char* network_range);
int enterprise_start_device_discovery(int job_id);
int enterprise_start_agent_installation(int job_id);
int enterprise_get_discovered_devices(int job_id, DiscoveredDevice** devices, int* count);
int enterprise_get_installation_status(int job_id, char* status_file);
int enterprise_cancel_propagation_job(int job_id);
int enterprise_get_propagation_results(int job_id, char* results_file);

// Enterprise Configuration API
int enterprise_get_enterprise_config(EnterpriseConfig* config);
int enterprise_set_enterprise_config(EnterpriseConfig* config);
int enterprise_get_enterprise_status(char* status_file);
int enterprise_start_enterprise_services(void);
int enterprise_stop_enterprise_services(void);
int enterprise_export_enterprise_data(char* export_path, char* format);
int enterprise_import_enterprise_data(char* import_path, char* format);
int enterprise_backup_enterprise_data(char* backup_path);
int enterprise_restore_enterprise_data(char* backup_path);

// Internal Helper Functions
int enterprise_validate_hardware_inventory(HardwareInventory* hardware);
int enterprise_validate_software_inventory(SoftwareInventory* software);
int enterprise_validate_license_tracking(LicenseTracking* license);
int enterprise_validate_subscription_tracking(SubscriptionTracking* subscription);
int enterprise_validate_compliance_policy(CompliancePolicy* policy);
int enterprise_validate_deployment_package(DeploymentPackage* package);
int enterprise_validate_propagation_job(AgentPropagationJob* job);
int enterprise_generate_hardware_fingerprint(HardwareIdentifiers* device);
int enterprise_scan_hardware_components(HardwareIdentifiers* device);
int enterprise_detect_installed_software(SoftwareInventory** software, int* count);
int enterprise_check_license_compliance(int license_id, char* status);
int enterprise_verify_digital_signature(char* file_path);
int enterprise_calculate_compliance_score(CISBenchmark* benchmarks, int count);
int enterprise_parse_cis_benchmark_output(char* output, CISBenchmark* result);
int enterprise_execute_system_command(char* command, char* output, int max_size);
int enterprise_create_installation_script(DeploymentPackage* package, char* script_path);
int enterprise_deploy_package_to_target(char* package_path, char* target_ip, char* credentials);
int enterprise_discover_devices_in_subnet(char* subnet, DiscoveredDevice** devices, int* count);
int enterprise_install_agent_remotely(char* target_ip, char* credentials, char* package_path);
int enterprise_verify_agent_installation(char* target_ip, char* agent_version);
int enterprise_perform_compliance_scan(int policy_id, ComplianceScanResult* result);
int enterprise_generate_compliance_scan_report(ComplianceScanResult* result, char* report_path, char* format);

// Background Processing Threads
void* enterprise_monitoring_thread(void* arg);
void* enterprise_inventory_scan_thread(void* arg);
void* enterprise_compliance_check_thread(void* arg);
void* enterprise_update_check_thread(void* arg);
void* enterprise_deployment_monitor_thread(void* arg);

// Constants
#define ENTERPRISE_MAX_HARDWARE_INVENTORY 10000
#define ENTERPRISE_MAX_SOFTWARE_INVENTORY 50000
#define ENTERPRISE_MAX_LICENSE_TRACKING 5000
#define ENTERPRISE_MAX_SUBSCRIPTION_TRACKING 1000
#define ENTERPRISE_MAX_DEPLOYMENT_PACKAGES 1000
#define ENTERPRISE_MAX_DEPLOYMENT_JOBS 100
#define ENTERPRISE_MAX_COMPLIANCE_POLICIES 500
#define ENTERPRISE_MAX_COMPLIANCE_SCANS 1000
#define ENTERPRISE_MAX_PROPAGATION_JOBS 50
#define ENTERPRISE_MAX_DISCOVERED_DEVICES 5000
#define ENTERPRISE_INVENTORY_SCAN_INTERVAL 3600  // 1 hour
#define ENTERPRISE_COMPLIANCE_CHECK_INTERVAL 86400  // 24 hours
#define ENTERPRISE_UPDATE_CHECK_INTERVAL 21600  // 6 hours
#define ENTERPRISE_MAX_CONCURRENT_DEPLOYMENTS 50
#define ENTERPRISE_DEPLOYMENT_TIMEOUT 3600  // 1 hour
#define ENTERPRISE_PROPAGATION_TIMEOUT 7200  // 2 hours

#endif // __EnterpriseModule__