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

#include "networkmonitor_module.h"
#include <sys/socket.h>
#include <netdb.h>

// Module state
static int networkmonitor_initialized = 0;
static pthread_t monitoring_thread;
static pthread_mutex_t networkmonitor_mutex = PTHREAD_MUTEX_INITIALIZER;
static int monitoring_active = 0;
static unsigned long long bytes_monitored = 0;
static unsigned long long queries_made = 0;

// Global network data caches
static NetworkInterfaceInfo interface_data[32];
static NetworkAppUsage app_usage_data[512];
static NetworkConnectionDetail connection_data[2048];
static DNSServerInfo dns_servers_data[8];
static DNSQueryRecord dns_query_history[1024];

// Configuration
static MonitoringConfig monitoring_config = {
    .monitoring_enabled = 1,
    .monitoring_interval_seconds = 60,
    .alert_threshold_network = 80,
    .log_directory = "/var/log/autoagent/network"
};

// Module initialization
int networkmonitor_init(void) {
    if (networkmonitor_initialized) {
        printf("Network Monitor module already initialized\n");
        return 0;
    }

    printf("Network Monitor module: Initializing comprehensive network monitoring...\n");
    
    pthread_mutex_lock(&networkmonitor_mutex);
    
    // Initialize data structures
    memset(interface_data, 0, sizeof(interface_data));
    memset(app_usage_data, 0, sizeof(app_usage_data));
    memset(connection_data, 0, sizeof(connection_data));
    memset(dns_servers_data, 0, sizeof(dns_servers_data));
    memset(dns_query_history, 0, sizeof(dns_query_history));
    
    // Detect network interfaces
    int interface_count = networkmonitor_detect_interfaces();
    printf("Network Monitor module: Detected %d network interface(s)\n", interface_count);
    
    // Get DNS servers
    int dns_count = networkmonitor_get_dns_servers_from_system();
    printf("Network Monitor module: Found %d DNS server(s)\n", dns_count);
    
    // Start monitoring thread
    if (monitoring_config.monitoring_enabled) {
        if (pthread_create(&monitoring_thread, NULL, networkmonitor_monitoring_thread, NULL) != 0) {
            printf("Network Monitor module: Failed to create monitoring thread\n");
            pthread_mutex_unlock(&networkmonitor_mutex);
            return -1;
        }
        monitoring_active = 1;
        printf("Network Monitor module: Started background monitoring thread\n");
    }
    
    networkmonitor_initialized = 1;
    pthread_mutex_unlock(&networkmonitor_mutex);
    
    printf("Network Monitor module: Initialization completed successfully\n");
    return 0;
}

// Module cleanup
void networkmonitor_cleanup(void) {
    if (!networkmonitor_initialized) {
        return;
    }

    printf("Network Monitor module: Cleaning up...\n");
    
    pthread_mutex_lock(&networkmonitor_mutex);
    
    // Stop monitoring thread
    if (monitoring_active) {
        monitoring_active = 0;
        pthread_join(monitoring_thread, NULL);
    }
    
    networkmonitor_initialized = 0;
    pthread_mutex_unlock(&networkmonitor_mutex);
    
    printf("Network Monitor module: Cleanup completed\n");
}

// Network interface detection
int networkmonitor_detect_interfaces(void) {
    FILE *interfaces = fopen("/proc/net/dev", "r");
    if (!interfaces) {
        printf("Network Monitor: Cannot open /proc/net/dev\n");
        return 0;
    }
    
    char line[1024];
    int interface_count = 0;
    
    // Skip first two header lines
    fgets(line, sizeof(line), interfaces);
    fgets(line, sizeof(line), interfaces);
    
    while (fgets(line, sizeof(line), interfaces) && interface_count < 32) {
        char interface_name[64];
        unsigned long long rx_bytes, rx_packets, rx_errs, rx_drop, tx_bytes, tx_packets, tx_errs, tx_drop;
        
        if (sscanf(line, "%s %llu %llu %llu %llu %llu %llu %llu %llu",
                   interface_name, &rx_bytes, &rx_packets, &rx_errs, &rx_drop, &tx_bytes, &tx_packets, &tx_errs, &tx_drop) == 9) {
            
            // Remove colon from interface name
            interface_name[strlen(interface_name) - 1] = '\0';
            
            // Skip loopback interface
            if (strcmp(interface_name, "lo") == 0) continue;
            
            interface_data[interface_count].interface_id = interface_count;
            strncpy(interface_data[interface_count].interface_name, interface_name, sizeof(interface_data[interface_count].interface_name));
            interface_data[interface_count].bytes_sent = tx_bytes;
            interface_data[interface_count].bytes_received = rx_bytes;
            interface_data[interface_count].packets_sent = tx_packets;
            interface_data[interface_count].packets_received = rx_packets;
            interface_data[interface_count].errors_sent = tx_errs;
            interface_data[interface_count].errors_received = rx_errs;
            interface_data[interface_count].dropped_sent = tx_drop;
            interface_data[interface_count].dropped_received = rx_drop;
            
            // Determine interface type
            if (strstr(interface_name, "wlan") || strstr(interface_name, "wlp") || strstr(interface_name, "wl")) {
                strcpy(interface_data[interface_count].interface_type, "wifi");
            } else {
                strcpy(interface_data[interface_count].interface_type, "ethernet");
            }
            
            // Get additional interface details
            networkmonitor_get_interface_details(interface_name, &interface_data[interface_count]);
            
            interface_count++;
        }
    }
    
    fclose(interfaces);
    return interface_count;
}

int networkmonitor_get_dns_servers_from_system(void) {
    FILE *resolv = fopen("/etc/resolv.conf", "r");
    if (!resolv) {
        return 0;
    }
    
    char line[1024];
    int dns_count = 0;
    
    while (fgets(line, sizeof(line), resolv) && dns_count < 8) {
        if (strncmp(line, "nameserver", 10) == 0) {
            char *ip_start = line + 11; // Skip "nameserver "
            while (*ip_start == ' ') ip_start++; // Skip spaces
            
            // Remove trailing newline and whitespace
            char *ip_end = ip_start + strlen(ip_start) - 1;
            while (ip_end > ip_start && (*ip_end == '\n' || *ip_end == '\r' || *ip_end == ' ')) {
                *ip_end = '\0';
                ip_end--;
            }
            
            // dns_servers_data[dns_count].dns_server_id = dns_count; // Field doesn't exist
            strncpy(dns_servers_data[dns_count].dns_server, ip_start, sizeof(dns_servers_data[dns_count].dns_server));
            dns_servers_data[dns_count].is_primary = (dns_count == 0);
            dns_servers_data[dns_count].total_queries = 0;
            dns_servers_data[dns_count].successful_queries = 0;
            dns_count++;
        }
    }
    
    fclose(resolv);
    return dns_count;
}

// Background monitoring thread
void *networkmonitor_monitoring_thread(void *arg) {
    while (monitoring_active) {
        pthread_mutex_lock(&networkmonitor_mutex);
        
        // Update interface statistics
        for (int i = 0; i < 32; i++) {
            if (interface_data[i].interface_id >= 0) {
                networkmonitor_read_interface_stats(interface_data[i].interface_name,
                                                   &interface_data[i].bytes_received,
                                                   &interface_data[i].bytes_sent);
            }
        }
        
        // Update process network usage
        networkmonitor_get_process_network_usage();
        
        // Parse connection details
        networkmonitor_parse_netstat_output();
        
        bytes_monitored++;
        pthread_mutex_unlock(&networkmonitor_mutex);
        
        sleep(monitoring_config.monitoring_interval_seconds);
    }
    
    return NULL;
}

// Network data collection functions
int networkmonitor_read_interface_stats(const char *interface_name, unsigned long long *rx_bytes, unsigned long long *tx_bytes) {
    FILE *interfaces = fopen("/proc/net/dev", "r");
    if (!interfaces) {
        return -1;
    }
    
    char line[1024];
    
    // Skip header lines
    fgets(line, sizeof(line), interfaces);
    fgets(line, sizeof(line), interfaces);
    
    while (fgets(line, sizeof(line), interfaces)) {
        char current_interface[64];
        unsigned long long current_rx_bytes, current_tx_bytes;
        
        if (sscanf(line, "%s %llu", current_interface, &current_rx_bytes) >= 2) {
            current_interface[strlen(current_interface) - 1] = '\0'; // Remove colon
            
            if (strcmp(current_interface, interface_name) == 0) {
                sscanf(line, "%s %llu %*u %*u %*u %llu %*u %*u %*u %*u",
                       current_interface, &current_rx_bytes, &current_tx_bytes);
                *rx_bytes = current_rx_bytes;
                *tx_bytes = current_tx_bytes;
                fclose(interfaces);
                return 0;
            }
        }
    }
    
    fclose(interfaces);
    return -1;
}

int networkmonitor_get_process_network_usage(void) {
    // Use /proc/net/tcp and /proc/net/udp to get process information
    FILE *tcp_file = fopen("/proc/net/tcp", "r");
    FILE *udp_file = fopen("/proc/net/udp", "r");
    
    if (!tcp_file && !udp_file) {
        return -1;
    }
    
    char line[1024];
    int app_count = 0;
    
    // Process TCP connections
    if (tcp_file) {
        // Skip header
        fgets(line, sizeof(line), tcp_file);
        
        while (fgets(line, sizeof(line), tcp_file) && app_count < 512) {
            char local_addr[46], rem_addr[46];
            int local_port, rem_port, state;
            
            if (sscanf(line, "%*d: %32[0-9A-F]:%X %32[0-9A-F]:%X %X",
                       local_addr, &local_port, rem_addr, &rem_port, &state) >= 4) {
                
                // Convert hex addresses to IP
                unsigned int ip_addr;
                sscanf(local_addr, "%X", &ip_addr);
                struct in_addr addr = { .s_addr = htonl(ip_addr) };
                inet_ntop(AF_INET, &addr, local_addr, sizeof(local_addr));
                
                sscanf(rem_addr, "%X", &ip_addr);
                addr.s_addr = htonl(ip_addr);
                inet_ntop(AF_INET, &addr, rem_addr, sizeof(rem_addr));
                
                // This is a simplified approach - in practice, you'd need more complex
                // logic to map connections to processes
                app_usage_data[app_count].process_name[0] = '\0'; // Would be filled by process mapping
                app_usage_data[app_count].pid = -1; // Would be filled by process mapping
                strcpy(app_usage_data[app_count].protocol_type, "TCP");
                app_count++;
            }
        }
        fclose(tcp_file);
    }
    
    // Process UDP connections
    if (udp_file) {
        // Skip header
        fgets(line, sizeof(line), udp_file);
        
        while (fgets(line, sizeof(line), udp_file) && app_count < 512) {
            char local_addr[46], rem_addr[46];
            int local_port, rem_port;
            
            if (sscanf(line, "%*d: %32[0-9A-F]:%X %32[0-9A-F]:%X",
                       local_addr, &local_port, rem_addr, &rem_port) >= 2) {
                
                app_usage_data[app_count].process_name[0] = '\0';
                app_usage_data[app_count].pid = -1;
                strcpy(app_usage_data[app_count].protocol_type, "UDP");
                app_count++;
            }
        }
        fclose(udp_file);
    }
    
    return app_count;
}

int networkmonitor_parse_netstat_output(void) {
    FILE *netstat = popen("netstat -tuln 2>/dev/null", "r");
    if (!netstat) {
        return -1;
    }
    
    char line[1024];
    int connection_count = 0;
    
    // Skip header lines
    fgets(line, sizeof(line), netstat);
    fgets(line, sizeof(line), netstat);
    
    while (fgets(line, sizeof(line), netstat) && connection_count < 2048) {
        char protocol[16], local_addr[46], foreign_addr[46], state[32];
        int connection_state = 1; // Default to established
        
        if (sscanf(line, "%s %s %s %s", protocol, local_addr, foreign_addr, state) >= 3) {
            // connection_data[connection_count].protocol_id = connection_count; // Field doesn't exist
            strncpy(connection_data[connection_count].protocol, protocol, sizeof(connection_data[connection_count].protocol));
            strncpy(connection_data[connection_count].local_interface, local_addr, sizeof(connection_data[connection_count].local_interface));
            
            // Parse foreign address and port
            char *colon = strrchr(foreign_addr, ':');
            if (colon) {
                *colon = '\0';
                strncpy(connection_data[connection_count].remote_host, foreign_addr, sizeof(connection_data[connection_count].remote_host));
                connection_data[connection_count].remote_port = atoi(colon + 1);
            }
            
            // Parse state
            if (strcmp(state, "LISTEN") == 0) {
                connection_state = 4;
            } else if (strcmp(state, "ESTABLISHED") == 0) {
                connection_state = 1;
            }
            
            connection_data[connection_count].connection_state = connection_state;
            connection_count++;
        }
    }
    
    pclose(netstat);
    return connection_count;
}

// DNS and connectivity testing
int networkmonitor_test_connectivity(const char *host, int port, double *latency) {
    struct sockaddr_in server_addr;
    int sockfd;
    struct timeval start_time, end_time;
    
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        return -1;
    }
    
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
        close(sockfd);
        return -1;
    }
    
    gettimeofday(&start_time, NULL);
    
    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(sockfd);
        return -1;
    }
    
    gettimeofday(&end_time, NULL);
    
    double elapsed = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + 
                     (end_time.tv_usec - start_time.tv_usec) / 1000.0;
    *latency = elapsed;
    
    close(sockfd);
    return 0;
}

int networkmonitor_ping_host(const char *host, double *latency, double *packet_loss) {
    char ping_cmd[1024];
    snprintf(ping_cmd, sizeof(ping_cmd), "ping -c 4 -W 3 %s 2>/dev/null", host);
    
    FILE *ping = popen(ping_cmd, "r");
    if (!ping) {
        return -1;
    }
    
    char line[1024];
    double total_latency = 0.0;
    int packet_count = 0;
    int received_count = 0;
    
    while (fgets(line, sizeof(line), ping)) {
        if (strstr(line, "time=")) {
            char *time_start = strstr(line, "time=");
            if (time_start) {
                double ping_time = atof(time_start + 5);
                total_latency += ping_time;
                packet_count++;
                received_count++;
            }
        } else if (strstr(line, "packets transmitted")) {
            sscanf(line, "%d packets transmitted, %d received", &packet_count, &received_count);
        }
    }
    
    pclose(ping);
    
    if (packet_count > 0) {
        *latency = total_latency / received_count;
        *packet_loss = ((double)(packet_count - received_count) / packet_count) * 100.0;
        return 0;
    }
    
    return -1;
}

int networkmonitor_resolve_dns(const char *domain, char *ip_address, double *resolution_time) {
    struct timeval start_time, end_time;
    struct addrinfo hints, *result = NULL;
    int status;
    
    gettimeofday(&start_time, NULL);
    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    
    status = getaddrinfo(domain, NULL, &hints, &result);
    
    gettimeofday(&end_time, NULL);
    
    if (status == 0 && result) {
        void *addr;
        
        // Get the first result
        if (result->ai_family == AF_INET) {
            struct sockaddr_in *ipv4 = (struct sockaddr_in *)result->ai_addr;
            addr = &(ipv4->sin_addr);
        } else {
            struct sockaddr_in6 *ipv6 = (struct sockaddr_in6 *)result->ai_addr;
            addr = &(ipv6->sin6_addr);
        }
        
        inet_ntop(result->ai_family, addr, ip_address, 46);
        freeaddrinfo(result);
        
        *resolution_time = (end_time.tv_sec - start_time.tv_sec) * 1000.0 + 
                          (end_time.tv_usec - start_time.tv_usec) / 1000.0;
        
        return 0;
    }
    
    return -1;
}

// Public API functions
int networkmonitor_get_all_interfaces(NetworkInterfaceInfo *interfaces, int max_interfaces) {
    pthread_mutex_lock(&networkmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 32 && count < max_interfaces; i++) {
        if (interface_data[i].interface_id >= 0) {
            memcpy(&interfaces[count], &interface_data[i], sizeof(NetworkInterfaceInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&networkmonitor_mutex);
    return count;
}

int networkmonitor_get_interface_details(const char *interface_name, NetworkInterfaceInfo *interface_info) {
    char ip_cmd[512];
    snprintf(ip_cmd, sizeof(ip_cmd), "ip addr show %s 2>/dev/null", interface_name);
    
    FILE *ip_output = popen(ip_cmd, "r");
    if (!ip_output) {
        return -1;
    }
    
    char line[1024];
    
    while (fgets(line, sizeof(line), ip_output)) {
        if (strstr(line, "inet ")) {
            char ip_addr[46], netmask[46];
            sscanf(line + 8, "%s", ip_addr); // Skip "    inet "
            
            // Get netmask
            if (fgets(line, sizeof(line), ip_output) && strstr(line, "netmask")) {
                sscanf(line + 12, "%s", netmask); // Skip "        netmask "
            }
            
            strncpy(interface_info->ip_address, ip_addr, sizeof(interface_info->ip_address));
            strncpy(interface_info->subnet_mask, netmask, sizeof(interface_info->subnet_mask));
        }
    }
    
    pclose(ip_output);
    return 0;
}

int networkmonitor_get_app_usage(NetworkAppUsage *app_usage, int max_apps) {
    pthread_mutex_lock(&networkmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 512 && count < max_apps; i++) {
        if (app_usage_data[i].process_name[0] != '\0') {
            memcpy(&app_usage[count], &app_usage_data[i], sizeof(NetworkAppUsage));
            count++;
        }
    }
    
    pthread_mutex_unlock(&networkmonitor_mutex);
    return count;
}

int networkmonitor_get_connection_details(NetworkConnectionDetail *connections, int max_connections) {
    pthread_mutex_lock(&networkmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 2048 && count < max_connections; i++) {
        if (connection_data[i].process_name[0] != '\0') {
            memcpy(&connections[count], &connection_data[i], sizeof(NetworkConnectionDetail));
            count++;
        }
    }
    
    pthread_mutex_unlock(&networkmonitor_mutex);
    return count;
}

int networkmonitor_get_dns_servers(DNSServerInfo *dns_servers, int max_servers) {
    pthread_mutex_lock(&networkmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 8 && count < max_servers; i++) {
        if (dns_servers_data[i].dns_server[0] != '\0') {
            memcpy(&dns_servers[count], &dns_servers_data[i], sizeof(DNSServerInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&networkmonitor_mutex);
    return count;
}

int networkmonitor_test_dns_resolution(const char *domain_name, DNSQueryRecord *query_record) {
    char ip_address[46];
    double resolution_time;
    
    int result = networkmonitor_resolve_dns(domain_name, ip_address, &resolution_time);
    
    if (result == 0) {
        strncpy(query_record->domain_name, domain_name, sizeof(query_record->domain_name));
        strncpy(query_record->resolved_ip, ip_address, sizeof(query_record->resolved_ip));
        query_record->resolution_time_ms = resolution_time;
        query_record->resolution_success = 1;
        query_record->resolution_time = time(NULL);
        
        // Update DNS server statistics
        queries_made++;
    } else {
        query_record->resolution_success = 0;
    }
    
    return result;
}

int networkmonitor_get_latency_stats(double *average_latency, double *min_latency, double *max_latency) {
    // Test latency to common hosts
    const char *test_hosts[] = {
        "8.8.8.8",      // Google DNS
        "1.1.1.1",      // Cloudflare DNS
        "208.67.222.222", // OpenDNS
        NULL
    };
    
    double total_latency = 0.0;
    double min_lat = 999999.0;
    double max_lat = 0.0;
    int test_count = 0;
    
    for (int i = 0; test_hosts[i] != NULL; i++) {
        double latency, packet_loss;
        if (networkmonitor_ping_host(test_hosts[i], &latency, &packet_loss) == 0) {
            total_latency += latency;
            if (latency < min_lat) min_lat = latency;
            if (latency > max_lat) max_lat = latency;
            test_count++;
        }
    }
    
    if (test_count > 0) {
        *average_latency = total_latency / test_count;
        *min_latency = min_lat;
        *max_latency = max_lat;
        return 0;
    }
    
    return -1;
}

int networkmonitor_monitor_bandwidth(const char *interface_name, unsigned long long *bytes_sent, unsigned long long *bytes_received) {
    for (int i = 0; i < 32; i++) {
        if (interface_data[i].interface_id >= 0 && 
            strcmp(interface_data[i].interface_name, interface_name) == 0) {
            *bytes_sent = interface_data[i].bytes_sent;
            *bytes_received = interface_data[i].bytes_received;
            return 0;
        }
    }
    
    return -1;
}

// Status functions
int networkmonitor_get_status(void) {
    return networkmonitor_initialized ? 1 : 0;
}

int networkmonitor_get_interface_count(void) {
    pthread_mutex_lock(&networkmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 32; i++) {
        if (interface_data[i].interface_id >= 0) {
            count++;
        }
    }
    
    pthread_mutex_unlock(&networkmonitor_mutex);
    return count;
}

int networkmonitor_get_monitoring_active(void) {
    return monitoring_active;
}

void networkmonitor_get_monitoring_statistics(unsigned long long *bytes_mon, unsigned long long *queries) {
    pthread_mutex_lock(&networkmonitor_mutex);
    *bytes_mon = bytes_monitored;
    *queries = queries_made;
    pthread_mutex_unlock(&networkmonitor_mutex);
}