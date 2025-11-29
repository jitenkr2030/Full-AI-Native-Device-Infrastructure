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

AutoAgent - Event Monitoring Module
Version: 1.0.0
*/

#include "eventmonitor_module.h"

// Module state
static int eventmonitor_initialized = 0;
static pthread_t monitoring_thread;
static pthread_mutex_t eventmonitor_mutex = PTHREAD_MUTEX_INITIALIZER;
static int monitoring_active = 0;
static unsigned long long events_captured = 0;
static unsigned long long events_filtered = 0;
static int inotify_fd = -1;

// Global event data caches
static USBDeviceEvent usb_events[512];
static RegistryChangeEvent registry_events[256];
static FileSystemEvent filesystem_events[1024];
static SystemErrorEvent system_error_events[256];
static NetworkChangeEvent network_change_events[128];
static PowerEvent power_events[64];

// File system monitoring
static struct {
    char path[1024];
    int watch_mask;
    int watch_fd;
    int active;
} filesystem_monitors[256];

// Configuration
static MonitoringConfig monitoring_config = {
    .monitoring_enabled = 1,
    .monitoring_interval_seconds = 30,
    .alert_threshold_cpu = 85,
    .alert_threshold_memory = 90,
    .alert_threshold_disk = 90,
    .alert_threshold_temperature = 75,
    .log_directory = "/var/log/autoagent/events"
};

// Module initialization
int eventmonitor_init(void) {
    if (eventmonitor_initialized) {
        printf("Event Monitor module already initialized\n");
        return 0;
    }

    printf("Event Monitor module: Initializing comprehensive event monitoring...\n");
    
    pthread_mutex_lock(&eventmonitor_mutex);
    
    // Initialize data structures
    memset(usb_events, 0, sizeof(usb_events));
    memset(registry_events, 0, sizeof(registry_events));
    memset(filesystem_events, 0, sizeof(filesystem_events));
    memset(system_error_events, 0, sizeof(system_error_events));
    memset(network_change_events, 0, sizeof(network_change_events));
    memset(power_events, 0, sizeof(power_events));
    memset(filesystem_monitors, 0, sizeof(filesystem_monitors));
    
    // Initialize inotify for file system monitoring
    inotify_fd = inotify_init();
    if (inotify_fd < 0) {
        printf("Event Monitor: Failed to initialize inotify\n");
    } else {
        printf("Event Monitor: Initialized inotify for file system monitoring\n");
    }
    
    // Scan initial USB devices
    int usb_count = eventmonitor_scan_usb_devices();
    printf("Event Monitor module: Detected %d USB device(s)\n", usb_count);
    
    // Start monitoring thread
    if (monitoring_config.monitoring_enabled) {
        if (pthread_create(&monitoring_thread, NULL, eventmonitor_monitoring_thread, NULL) != 0) {
            printf("Event Monitor module: Failed to create monitoring thread\n");
            pthread_mutex_unlock(&eventmonitor_mutex);
            return -1;
        }
        monitoring_active = 1;
        printf("Event Monitor module: Started background monitoring thread\n");
    }
    
    eventmonitor_initialized = 1;
    pthread_mutex_unlock(&eventmonitor_mutex);
    
    printf("Event Monitor module: Initialization completed successfully\n");
    return 0;
}

// Module cleanup
void eventmonitor_cleanup(void) {
    if (!eventmonitor_initialized) {
        return;
    }

    printf("Event Monitor module: Cleaning up...\n");
    
    pthread_mutex_lock(&eventmonitor_mutex);
    
    // Stop monitoring thread
    if (monitoring_active) {
        monitoring_active = 0;
        pthread_join(monitoring_thread, NULL);
    }
    
    // Clean up inotify
    if (inotify_fd >= 0) {
        close(inotify_fd);
    }
    
    // Remove file system monitors
    for (int i = 0; i < 256; i++) {
        if (filesystem_monitors[i].active && filesystem_monitors[i].watch_fd >= 0) {
            inotify_rm_watch(inotify_fd, filesystem_monitors[i].watch_fd);
        }
    }
    
    eventmonitor_initialized = 0;
    pthread_mutex_unlock(&eventmonitor_mutex);
    
    printf("Event Monitor module: Cleanup completed\n");
}

// Background monitoring thread
void *eventmonitor_monitoring_thread(void *arg) {
    while (monitoring_active) {
        pthread_mutex_lock(&eventmonitor_mutex);
        
        // Scan for new events
        eventmonitor_scan_usb_devices();
        eventmonitor_check_system_errors();
        eventmonitor_monitor_power_events();
        eventmonitor_detect_network_changes();
        
        // Process inotify events
        if (inotify_fd >= 0) {
            eventmonitor_process_inotify_events();
        }
        
        events_captured++;
        pthread_mutex_unlock(&eventmonitor_mutex);
        
        sleep(monitoring_config.monitoring_interval_seconds);
    }
    
    return NULL;
}

// USB device monitoring
int eventmonitor_scan_usb_devices(void) {
    FILE *lsusb = popen("lsusb 2>/dev/null", "r");
    if (!lsusb) {
        return 0;
    }
    
    char line[1024];
    int usb_count = 0;
    time_t current_time = time(NULL);
    
    while (fgets(line, sizeof(line), lsusb) && usb_count < 512) {
        char bus[16], device[16], vendor_id[16], product_id[16], device_name[512];
        
        if (sscanf(line, "Bus %s Device %s: ID %4[^:]:%4[^ ] %[^\n]", 
                   bus, device, vendor_id, product_id, device_name) >= 5) {
            
            usb_events[usb_count].event_id = usb_count;
            strcpy(usb_events[usb_count].device_type, "usb_device");
            strncpy(usb_events[usb_count].vendor_id, vendor_id, sizeof(usb_events[usb_count].vendor_id));
            strncpy(usb_events[usb_count].product_id, product_id, sizeof(usb_events[usb_count].product_id));
            strncpy(usb_events[usb_count].device_name, device_name, sizeof(usb_events[usb_count].device_name));
            
            // Determine device type based on name
            if (strstr(device_name, "keyboard") || strstr(device_name, "Keyboard")) {
                strcpy(usb_events[usb_count].device_type, "keyboard");
            } else if (strstr(device_name, "mouse") || strstr(device_name, "Mouse")) {
                strcpy(usb_events[usb_count].device_type, "mouse");
            } else if (strstr(device_name, "storage") || strstr(device_name, "disk") || strstr(device_name, "Flash")) {
                strcpy(usb_events[usb_count].device_type, "storage");
            } else if (strstr(device_name, "network") || strstr(device_name, "ethernet")) {
                strcpy(usb_events[usb_count].device_type, "network");
            }
            
            usb_events[usb_count].device_class = 0; // Default class
            usb_events[usb_count].bus_type = 1; // USB
            usb_events[usb_count].is_authorized = 1;
            usb_events[usb_count].is_enabled = 1;
            usb_events[usb_count].event_time = current_time;
            
            usb_count++;
        }
    }
    
    pclose(lsusb);
    return usb_count;
}

// System error monitoring
int eventmonitor_check_system_errors(void) {
    FILE *dmesg = popen("dmesg | tail -50", "r");
    if (!dmesg) {
        return -1;
    }
    
    char line[1024];
    int error_count = 0;
    time_t current_time = time(NULL);
    
    while (fgets(line, sizeof(line), dmesg) && error_count < 256) {
        // Look for error patterns in kernel messages
        if (strstr(line, "error") || strstr(line, "Error") || strstr(line, "ERROR") ||
            strstr(line, "failed") || strstr(line, "Failed") || strstr(line, "FAILED")) {
            
            system_error_events[error_count].error_id = error_count;
            strcpy(system_error_events[error_count].error_type, "SYSTEM_ERROR");
            strcpy(system_error_events[error_count].source_module, "kernel");
            system_error_events[error_count].severity = 2; // Medium
            system_error_events[error_count].is_resolved = 0;
            
            // Extract error message (remove timestamp)
            char *msg_start = strchr(line, ']');
            if (msg_start) {
                msg_start += 2; // Skip "] "
                strncpy(system_error_events[error_count].error_message, msg_start, 
                       sizeof(system_error_events[error_count].error_message) - 1);
            }
            
            system_error_events[error_count].error_time = current_time;
            error_count++;
        }
    }
    
    pclose(dmesg);
    return error_count;
}

// Power event monitoring
int eventmonitor_monitor_power_events(void) {
    FILE *acpi = popen("acpi -a 2>/dev/null", "r");
    if (!acpi) {
        return 0;
    }
    
    char line[1024];
    time_t current_time = time(NULL);
    
    if (fgets(line, sizeof(line), acpi)) {
        power_events[0].power_event_id = 0;
        
        if (strstr(line, "on-line") || strstr(line, "AC")) {
            strcpy(power_events[0].event_type, "AC_CONNECTED");
            strcpy(power_events[0].current_state, "AC_POWER");
            power_events[0].ac_connected = 1;
        } else if (strstr(line, "off-line") || strstr(line, "Battery")) {
            strcpy(power_events[0].event_type, "AC_DISCONNECTED");
            strcpy(power_events[0].current_state, "BATTERY_POWER");
            power_events[0].ac_connected = 0;
            
            // Try to get battery level
            FILE *battery = popen("acpi -b 2>/dev/null", "r");
            if (battery) {
                if (fgets(line, sizeof(line), battery)) {
                    int battery_level;
                    if (sscanf(line, "Battery %*d: %d%%", &battery_level)) {
                        power_events[0].battery_level_percent = battery_level;
                    }
                }
                pclose(battery);
            }
        }
        
        power_events[0].event_time = current_time;
    }
    
    pclose(acpi);
    return 1;
}

// Network change detection
int eventmonitor_detect_network_changes(void) {
    // Monitor network interface changes
    static char last_interfaces[4096] = "";
    char current_interfaces[4096] = "";
    
    FILE *ip_link = popen("ip link show 2>/dev/null", "r");
    if (!ip_link) {
        return -1;
    }
    
    char line[1024];
    while (fgets(line, sizeof(line), ip_link)) {
        if (strstr(line, "<UP") || strstr(line, "<DOWN")) {
            strcat(current_interfaces, line);
        }
    }
    pclose(ip_link);
    
    // Check for changes
    if (strcmp(last_interfaces, current_interfaces) != 0) {
        network_change_events[0].network_change_id = 0;
        strcpy(network_change_events[0].change_type, "INTERFACE_CHANGE");
        strcpy(network_change_events[0].change_reason, "Network interface status change detected");
        network_change_events[0].is_planned = 0;
        network_change_events[0].change_time = time(NULL);
        
        strcpy(last_interfaces, current_interfaces);
        return 1;
    }
    
    return 0;
}

// Inotify event processing
int eventmonitor_process_inotify_events(void) {
    if (inotify_fd < 0) {
        return -1;
    }
    
    char buffer[4096];
    struct inotify_event *event;
    int length = read(inotify_fd, buffer, sizeof(buffer));
    
    if (length < 0) {
        return -1;
    }
    
    int i = 0;
    while (i < length) {
        event = (struct inotify_event *)&buffer[i];
        
        // Find the monitor for this watch descriptor
        for (int j = 0; j < 256; j++) {
            if (filesystem_monitors[j].active && filesystem_monitors[j].watch_fd == event->wd) {
                int event_type = 0;
                if (event->mask & IN_CREATE) event_type = 1; // Created
                if (event->mask & IN_MODIFY) event_type = 2; // Modified
                if (event->mask & IN_DELETE) event_type = 3; // Deleted
                
                if (event_type > 0) {
                    filesystem_events[0].file_id = 0; // Use first available slot
                    strcpy(filesystem_events[0].file_path, filesystem_monitors[j].path);
                    strcpy(filesystem_events[0].file_name, event->name);
                    filesystem_events[0].change_type = event_type;
                    filesystem_events[0].change_time = time(NULL);
                    
                    // Determine file extension
                    char *dot = strrchr(event->name, '.');
                    if (dot) {
                        strncpy(filesystem_events[0].file_extension, dot + 1, sizeof(filesystem_events[0].file_extension));
                    }
                }
                break;
            }
        }
        
        i += sizeof(struct inotify_event) + event->len;
    }
    
    return 0;
}

// Public API functions
int eventmonitor_get_usb_events(USBDeviceEvent *events, int max_events) {
    pthread_mutex_lock(&eventmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 512 && count < max_events; i++) {
        if (usb_events[i].event_id >= 0) {
            memcpy(&events[count], &usb_events[i], sizeof(USBDeviceEvent));
            count++;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return count;
}

int eventmonitor_get_registry_changes(RegistryChangeEvent *events, int max_events) {
    pthread_mutex_lock(&eventmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 256 && count < max_events; i++) {
        if (registry_events[i].registry_id >= 0) {
            memcpy(&events[count], &registry_events[i], sizeof(RegistryChangeEvent));
            count++;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return count;
}

int eventmonitor_get_filesystem_events(FileSystemEvent *events, int max_events) {
    pthread_mutex_lock(&eventmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 1024 && count < max_events; i++) {
        if (filesystem_events[i].file_id >= 0) {
            memcpy(&events[count], &filesystem_events[i], sizeof(FileSystemEvent));
            count++;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return count;
}

int eventmonitor_get_system_errors(SystemErrorEvent *events, int max_events) {
    pthread_mutex_lock(&eventmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 256 && count < max_events; i++) {
        if (system_error_events[i].error_id >= 0) {
            memcpy(&events[count], &system_error_events[i], sizeof(SystemErrorEvent));
            count++;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return count;
}

int eventmonitor_get_network_changes(NetworkChangeEvent *events, int max_events) {
    pthread_mutex_lock(&eventmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 128 && count < max_events; i++) {
        if (network_change_events[i].network_change_id >= 0) {
            memcpy(&events[count], &network_change_events[i], sizeof(NetworkChangeEvent));
            count++;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return count;
}

int eventmonitor_get_power_events(PowerEvent *events, int max_events) {
    pthread_mutex_lock(&eventmonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 64 && count < max_events; i++) {
        if (power_events[i].power_event_id >= 0) {
            memcpy(&events[count], &power_events[i], sizeof(PowerEvent));
            count++;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return count;
}

// Event filtering and configuration
int eventmonitor_set_monitoring_filter(const char *event_type, int enabled) {
    // This would implement filtering logic for different event types
    printf("Event Monitor: Setting filter for %s: %s\n", 
           event_type, enabled ? "enabled" : "disabled");
    return 0;
}

int eventmonitor_add_filesystem_monitor(const char *path, int watch_mask) {
    if (inotify_fd < 0) {
        return -1;
    }
    
    pthread_mutex_lock(&eventmonitor_mutex);
    
    // Find empty slot
    for (int i = 0; i < 256; i++) {
        if (!filesystem_monitors[i].active) {
            strncpy(filesystem_monitors[i].path, path, sizeof(filesystem_monitors[i].path));
            filesystem_monitors[i].watch_mask = watch_mask;
            
            filesystem_monitors[i].watch_fd = inotify_add_watch(inotify_fd, path, watch_mask);
            if (filesystem_monitors[i].watch_fd >= 0) {
                filesystem_monitors[i].active = 1;
                pthread_mutex_unlock(&eventmonitor_mutex);
                printf("Event Monitor: Added file system monitor for %s\n", path);
                return i;
            }
            break;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return -1;
}

int eventmonitor_remove_filesystem_monitor(const char *path) {
    pthread_mutex_lock(&eventmonitor_mutex);
    
    for (int i = 0; i < 256; i++) {
        if (filesystem_monitors[i].active && 
            strcmp(filesystem_monitors[i].path, path) == 0) {
            
            if (filesystem_monitors[i].watch_fd >= 0) {
                inotify_rm_watch(inotify_fd, filesystem_monitors[i].watch_fd);
            }
            
            memset(&filesystem_monitors[i], 0, sizeof(filesystem_monitors[i]));
            pthread_mutex_unlock(&eventmonitor_mutex);
            printf("Event Monitor: Removed file system monitor for %s\n", path);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return -1;
}

// Status functions
int eventmonitor_get_status(void) {
    return eventmonitor_initialized ? 1 : 0;
}

int eventmonitor_get_event_count(void) {
    pthread_mutex_lock(&eventmonitor_mutex);
    int count = 0;
    
    // Count all active events
    for (int i = 0; i < 512; i++) {
        if (usb_events[i].event_id >= 0) count++;
    }
    for (int i = 0; i < 256; i++) {
        if (registry_events[i].registry_id >= 0) count++;
    }
    for (int i = 0; i < 1024; i++) {
        if (filesystem_events[i].file_id >= 0) count++;
    }
    for (int i = 0; i < 256; i++) {
        if (system_error_events[i].error_id >= 0) count++;
    }
    for (int i = 0; i < 128; i++) {
        if (network_change_events[i].network_change_id >= 0) count++;
    }
    for (int i = 0; i < 64; i++) {
        if (power_events[i].power_event_id >= 0) count++;
    }
    
    pthread_mutex_unlock(&eventmonitor_mutex);
    return count;
}

int eventmonitor_get_monitoring_active(void) {
    return monitoring_active;
}

void eventmonitor_get_monitoring_statistics(unsigned long long *events_cap, unsigned long long *events_filt) {
    pthread_mutex_lock(&eventmonitor_mutex);
    *events_cap = events_captured;
    *events_filt = events_filtered;
    pthread_mutex_unlock(&eventmonitor_mutex);
}