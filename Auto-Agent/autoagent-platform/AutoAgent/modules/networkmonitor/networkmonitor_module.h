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

AutoAgent - Network Monitoring Module
Version: 1.0.0
*/

#if !defined(__NetworkMonitorModule__)
#define __NetworkMonitorModule__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <net/if.h>
#include <sys/socket.h>

#include "../../src/autoagent_defines.h"

// Module initialization function
int networkmonitor_init(void);

// Module cleanup function
void networkmonitor_cleanup(void);

// Network interface functions
int networkmonitor_get_all_interfaces(NetworkInterfaceInfo *interfaces, int max_interfaces);
int networkmonitor_get_interface_details(const char *interface_name, NetworkInterfaceInfo *interface_info);
int networkmonitor_get_app_usage(NetworkAppUsage *app_usage, int max_apps);
int networkmonitor_get_connection_details(NetworkConnectionDetail *connections, int max_connections);

// DNS monitoring functions
int networkmonitor_get_dns_servers(DNSServerInfo *dns_servers, int max_servers);
int networkmonitor_test_dns_resolution(const char *domain_name, DNSQueryRecord *query_record);
int networkmonitor_get_latency_stats(double *average_latency, double *min_latency, double *max_latency);

// Bandwidth monitoring functions
int networkmonitor_monitor_bandwidth(const char *interface_name, unsigned long long *bytes_sent, unsigned long long *bytes_received);

// Background monitoring
void *networkmonitor_monitoring_thread(void *arg);

// Utility functions
int networkmonitor_read_interface_stats(const char *interface_name, unsigned long long *rx_bytes, unsigned long long *tx_bytes);
int networkmonitor_get_process_network_usage(void);
int networkmonitor_parse_netstat_output(void);
int networkmonitor_test_connectivity(const char *host, int port, double *latency);
int networkmonitor_ping_host(const char *host, double *latency, double *packet_loss);
int networkmonitor_resolve_dns(const char *domain, char *ip_address, double *resolution_time);

// Status and statistics
int networkmonitor_get_status(void);
int networkmonitor_get_interface_count(void);
int networkmonitor_get_monitoring_active(void);
void networkmonitor_get_monitoring_statistics(unsigned long long *bytes_monitored, unsigned long long *queries_made);

#endif // __NetworkMonitorModule__