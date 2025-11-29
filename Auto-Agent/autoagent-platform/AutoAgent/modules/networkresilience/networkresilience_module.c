/*
AutoAgent Network Resilience Module
Phase 1: Core Remote Desktop Foundation - Auto-reconnect
Version: 1.0.0
Copyright 2025 AutoAgent Development Team
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <signal.h>
#include "autoagent_defines.h"

// Module state
static int g_network_initialized = 0;
static pthread_t g_monitoring_thread = 0;
static pthread_mutex_t g_network_mutex = PTHREAD_MUTEX_INITIALIZER;
static NetworkConnection g_current_connection = {0};
static NetworkConfig g_network_config = {0};
static int g_monitoring_enabled = 1;
static int g_auto_reconnect_enabled = 1;
static int g_connection_lost = 0;

// Network monitoring
static time_t g_last_heartbeat = 0;
static int g_reconnect_attempts = 0;
static double g_avg_latency_ms = 0.0;
static double g_current_bandwidth_kbps = 0.0;

// Function declarations
int networkresilience_init(void);
int networkresilience_cleanup(void);
int networkresilience_start_monitoring(void);
int networkresilience_stop_monitoring(void);
int networkresilience_connect_to_server(const char* host, int port);
int networkresilience_disconnect(void);
int networkresilience_test_connection(void);
int networkresilience_get_connection_status(void);
int networkresilience_set_reconnect_policy(int auto_reconnect);
int networkresilience_set_heartbeat_interval(int seconds);
int networkresilience_adapt_quality(double latency_ms, double bandwidth_kbps);

// Network helper functions
static int network_init_config(void);
static void* network_monitoring_thread(void* arg);
static int network_test_latency_ms(const char* host, int port);
static double network_measure_bandwidth(void);
static int network_should_reconnect(void);
static int network_attempt_reconnect(void);
static void network_update_quality_metrics(double latency, double bandwidth);

// Module initialization
int networkresilience_init(void) {
    if (g_network_initialized) {
        return 0;
    }

    printf("Initializing Network Resilience module...\n");

    // Initialize network configuration
    if (network_init_config() != 0) {
        printf("Failed to initialize network configuration\n");
        return -1;
    }

    // Initialize connection info
    memset(&g_current_connection, 0, sizeof(NetworkConnection));
    g_current_connection.max_reconnect_attempts = 3;
    g_current_connection.quality_score = 100;

    g_last_heartbeat = time(NULL);
    g_network_initialized = 1;

    printf("Network Resilience module initialized successfully\n");
    printf("  Heartbeat interval: %d seconds\n", g_network_config.heartbeat_interval);
    printf("  Auto-reconnect: %s\n", g_network_config.auto_reconnect ? "enabled" : "disabled");
    printf("  Quality threshold: %.1f\n", g_network_config.quality_threshold);
    
    return 0;
}

// Cleanup function
int networkresilience_cleanup(void) {
    if (!g_network_initialized) {
        return 0;
    }

    printf("Cleaning up Network Resilience module...\n");

    // Stop monitoring
    networkresilience_stop_monitoring();

    // Disconnect if connected
    networkresilience_disconnect();

    g_network_initialized = 0;
    printf("Network Resilience module cleaned up\n");
    
    return 0;
}

// Start network monitoring
int networkresilience_start_monitoring(void) {
    if (!g_network_initialized) {
        return -1;
    }

    if (g_monitoring_enabled) {
        return 0;  // Already enabled
    }

    printf("Starting network monitoring...\n");

    // Create monitoring thread
    if (pthread_create(&g_monitoring_thread, NULL, network_monitoring_thread, NULL) != 0) {
        printf("Failed to create network monitoring thread\n");
        return -1;
    }

    g_monitoring_enabled = 1;
    printf("Network monitoring started successfully\n");
    
    return 0;
}

// Stop network monitoring
int networkresilience_stop_monitoring(void) {
    if (!g_network_initialized || !g_monitoring_enabled) {
        return 0;
    }

    printf("Stopping network monitoring...\n");

    g_monitoring_enabled = 0;

    // Wait for thread to finish
    if (g_monitoring_thread != 0) {
        pthread_join(g_monitoring_thread, NULL);
        g_monitoring_thread = 0;
    }

    printf("Network monitoring stopped\n");
    return 0;
}

// Connect to server with resilience
int networkresilience_connect_to_server(const char* host, int port) {
    if (!g_network_initialized || !host || port <= 0) {
        return -1;
    }

    printf("Attempting to connect to %s:%d...\n", host, port);

    // Create socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("Failed to create socket\n");
        return -1;
    }

    // Set socket options for better resilience
    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // Set non-blocking mode
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

    // Resolve hostname
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    // Convert hostname to IP
    struct hostent* server = gethostbyname(host);
    if (server == NULL) {
        printf("Failed to resolve hostname: %s\n", host);
        close(sockfd);
        return -1;
    }

    memcpy(&server_addr.sin_addr.s_addr, server->h_addr, server->h_length);

    // Attempt connection
    int result = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    // Wait for connection to complete (with timeout)
    fd_set write_fds;
    struct timeval timeout;
    FD_ZERO(&write_fds);
    FD_SET(sockfd, &write_fds);
    timeout.tv_sec = 10;
    timeout.tv_usec = 0;

    int select_result = select(sockfd + 1, NULL, &write_fds, NULL, &timeout);
    
    if (select_result <= 0) {
        printf("Connection timeout or error\n");
        close(sockfd);
        return -1;
    }

    // Check if connection was successful
    int error = 0;
    socklen_t error_len = sizeof(error);
    getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &error, &error_len);
    
    if (error != 0) {
        printf("Connection failed: %s\n", strerror(error));
        close(sockfd);
        return -1;
    }

    // Set back to blocking mode
    fcntl(sockfd, F_SETFL, flags);

    // Update connection info
    pthread_mutex_lock(&g_network_mutex);
    strcpy(g_current_connection.remote_ip, inet_ntoa(server_addr.sin_addr));
    g_current_connection.remote_port = port;
    g_current_connection.local_port = ntohs(server_addr.sin_port);
    g_current_connection.connection_start = time(NULL);
    g_current_connection.last_heartbeat = time(NULL);
    g_connection_lost = 0;
    g_reconnect_attempts = 0;
    pthread_mutex_unlock(&g_network_mutex);

    printf("Connected successfully to %s:%d\n", host, port);
    return sockfd;
}

// Disconnect from server
int networkresilience_disconnect(void) {
    if (!g_network_initialized) {
        return 0;
    }

    pthread_mutex_lock(&g_network_mutex);
    memset(&g_current_connection, 0, sizeof(NetworkConnection));
    g_connection_lost = 1;
    pthread_mutex_unlock(&g_network_mutex);

    printf("Disconnected from server\n");
    return 0;
}

// Test connection with ping
int networkresilience_test_connection(void) {
    if (!g_network_initialized) {
        return -1;
    }

    pthread_mutex_lock(&g_network_mutex);
    if (g_current_connection.remote_ip[0] == '\0') {
        pthread_mutex_unlock(&g_network_mutex);
        return -1;
    }

    char ip[46];
    strcpy(ip, g_current_connection.remote_ip);
    int port = g_current_connection.remote_port;
    pthread_mutex_unlock(&g_network_mutex);

    double latency = network_test_latency_ms(ip, port);
    if (latency < 0) {
        printf("Connection test failed\n");
        return -1;
    }

    printf("Connection test successful: %.2fms latency\n", latency);
    return 0;
}

// Get connection status
int networkresilience_get_connection_status(void) {
    if (!g_network_initialized) {
        return -1;
    }

    pthread_mutex_lock(&g_network_mutex);
    
    int status = 0;  // 0 = disconnected, 1 = connected, 2 = poor quality
    
    if (g_current_connection.remote_ip[0] != '\0') {
        if (g_connection_lost) {
            status = 0;
        } else if (g_current_connection.quality_score < g_network_config.quality_threshold) {
            status = 2;
        } else {
            status = 1;
        }
    }
    
    pthread_mutex_unlock(&g_network_mutex);

    switch (status) {
        case 0:
            printf("Connection Status: DISCONNECTED\n");
            break;
        case 1:
            printf("Connection Status: CONNECTED (Quality: %d%%)\n", g_current_connection.quality_score);
            break;
        case 2:
            printf("Connection Status: POOR QUALITY (Quality: %d%%)\n", g_current_connection.quality_score);
            break;
    }

    return status;
}

// Set auto-reconnect policy
int networkresilience_set_reconnect_policy(int auto_reconnect) {
    if (!g_network_initialized) {
        return -1;
    }

    g_auto_reconnect_enabled = auto_reconnect;
    g_network_config.auto_reconnect = auto_reconnect;

    printf("Auto-reconnect set to: %s\n", auto_reconnect ? "enabled" : "disabled");
    return 0;
}

// Set heartbeat interval
int networkresilience_set_heartbeat_interval(int seconds) {
    if (!g_network_initialized || seconds < 1 || seconds > 3600) {
        return -1;
    }

    g_network_config.heartbeat_interval = seconds;
    printf("Heartbeat interval set to: %d seconds\n", seconds);
    return 0;
}

// Adapt quality based on network conditions
int networkresilience_adapt_quality(double latency_ms, double bandwidth_kbps) {
    if (!g_network_initialized) {
        return -1;
    }

    network_update_quality_metrics(latency_ms, bandwidth_kbps);
    
    // Calculate quality score (0-100)
    int quality_score = 100;
    
    // Penalty for high latency
    if (latency_ms > g_network_config.latency_warning_ms) {
        quality_score -= 30;
    } else if (latency_ms > g_network_config.latency_warning_ms / 2) {
        quality_score -= 15;
    }
    
    // Penalty for low bandwidth
    if (bandwidth_kbps < g_network_config.bandwidth_min_kbps) {
        quality_score -= 40;
    } else if (bandwidth_kbps < g_network_config.bandwidth_min_kbps * 2) {
        quality_score -= 20;
    }

    quality_score = quality_score < 0 ? 0 : quality_score > 100 ? 100 : quality_score;

    pthread_mutex_lock(&g_network_mutex);
    g_current_connection.quality_score = quality_score;
    g_current_connection.latency_ms = latency_ms;
    g_current_connection.bandwidth_kbps = bandwidth_kbps;
    
    if (quality_score < g_network_config.quality_threshold) {
        printf("Network quality degraded: %d%% (latency: %.2fms, bandwidth: %.2fKB/s)\n",
               quality_score, latency_ms, bandwidth_kbps);
    }
    pthread_mutex_unlock(&g_network_mutex);

    return quality_score;
}

// Initialize network configuration
static int network_init_config(void) {
    // Set default configuration
    memset(&g_network_config, 0, sizeof(NetworkConfig));
    
    g_network_config.heartbeat_interval = 30;
    g_network_config.reconnect_delay_ms = 2000;
    g_network_config.max_reconnect_attempts = 5;
    g_network_config.quality_threshold = 60.0;
    g_network_config.compression_enabled = 1;
    g_network_config.adaptive_bitrate = 1;
    g_network_config.buffer_size_kb = 1024;
    g_network_config.timeout_ms = 10000;
    g_network_config.auto_reconnect = 1;
    g_network_config.latency_warning_ms = 200.0;
    g_network_config.bandwidth_min_kbps = 512.0;

    return 0;
}

// Network monitoring thread
static void* network_monitoring_thread(void* arg) {
    printf("Network monitoring thread started\n");

    time_t last_heartbeat_check = time(NULL);

    while (g_monitoring_enabled) {
        time_t current_time = time(NULL);
        
        // Check heartbeat
        if (current_time - g_last_heartbeat > g_network_config.heartbeat_interval) {
            printf("Heartbeat check missed\n");
            
            // Test connection
            if (networkresilience_test_connection() != 0) {
                g_connection_lost = 1;
                printf("Connection lost detected\n");
                
                // Attempt auto-reconnect
                if (g_auto_reconnect_enabled) {
                    network_attempt_reconnect();
                }
            }
            
            g_last_heartbeat = current_time;
        }

        // Monitor quality metrics
        double latency = network_test_latency_ms(g_current_connection.remote_ip, 
                                               g_current_connection.remote_port);
        double bandwidth = network_measure_bandwidth();
        
        if (latency >= 0 && bandwidth >= 0) {
            networkresilience_adapt_quality(latency, bandwidth);
        }

        // Sleep for monitoring interval (5 seconds)
        sleep(5);
    }

    printf("Network monitoring thread stopped\n");
    return NULL;
}

// Test network latency
static int network_test_latency_ms(const char* host, int port) {
    if (!host || host[0] == '\0') {
        return -1;
    }

    struct timeval start, end;
    gettimeofday(&start, NULL);

    // Create test socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    struct hostent* server = gethostbyname(host);
    if (server == NULL) {
        close(sockfd);
        return -1;
    }

    memcpy(&server_addr.sin_addr.s_addr, server->h_addr, server->h_length);

    // Set non-blocking and connect
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
    
    connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    
    // Wait briefly for connection attempt
    fd_set write_fds;
    struct timeval timeout = {0, 100000};  // 100ms
    FD_ZERO(&write_fds);
    FD_SET(sockfd, &write_fds);

    int result = select(sockfd + 1, NULL, &write_fds, NULL, &timeout);
    close(sockfd);

    gettimeofday(&end, NULL);

    if (result > 0) {
        // Calculate latency in milliseconds
        long long elapsed_us = (end.tv_sec - start.tv_sec) * 1000000LL + (end.tv_usec - start.tv_usec);
        return (int)(elapsed_us / 1000);
    }

    return -1;  // Timeout or error
}

// Measure bandwidth (simplified)
static double network_measure_bandwidth(void) {
    // In a real implementation, this would measure actual bandwidth
    // For now, simulate bandwidth based on connection quality
    
    pthread_mutex_lock(&g_network_mutex);
    double bandwidth = g_current_connection.bandwidth_kbps;
    if (bandwidth <= 0) {
        bandwidth = 1024.0;  // Default 1MB/s
    }
    pthread_mutex_unlock(&g_network_mutex);

    return bandwidth;
}

// Check if reconnect should be attempted
static int network_should_reconnect(void) {
    if (!g_auto_reconnect_enabled || g_connection_lost == 0) {
        return 0;
    }

    if (g_reconnect_attempts >= g_network_config.max_reconnect_attempts) {
        return 0;
    }

    return 1;
}

// Attempt to reconnect
static int network_attempt_reconnect(void) {
    if (!network_should_reconnect()) {
        return -1;
    }

    g_reconnect_attempts++;
    
    printf("Attempting reconnection %d/%d...\n", 
           g_reconnect_attempts, g_network_config.max_reconnect_attempts);

    // Wait before reconnect attempt
    usleep(g_network_config.reconnect_delay_ms * 1000);

    if (g_current_connection.remote_ip[0] != '\0') {
        int sockfd = networkresilience_connect_to_server(
            g_current_connection.remote_ip, 
            g_current_connection.remote_port
        );
        
        if (sockfd >= 0) {
            g_connection_lost = 0;
            printf("Reconnection successful\n");
            close(sockfd);
            return 0;
        }
    }

    printf("Reconnection attempt %d failed\n", g_reconnect_attempts);
    return -1;
}

// Update quality metrics
static void network_update_quality_metrics(double latency, double bandwidth) {
    // Update rolling average latency
    g_avg_latency_ms = (g_avg_latency_ms * 0.9) + (latency * 0.1);
    g_current_bandwidth_kbps = bandwidth;
}

// External function declarations for module interface
extern int networkresilience_init_module(void) {
    return networkresilience_init();
}

extern int networkresilience_cleanup_module(void) {
    return networkresilience_cleanup();
}