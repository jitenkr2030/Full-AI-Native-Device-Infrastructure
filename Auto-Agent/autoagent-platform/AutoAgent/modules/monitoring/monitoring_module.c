/*
AutoAgent Monitoring Module
Comprehensive system metrics collection and monitoring
Version: 1.0.0
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include "autoagent_defines.h"

// External declaration for monitoring configuration
extern MonitoringConfig g_config;

// Global configuration instance
MonitoringConfig g_config;

#ifdef _WIN32
    #include <windows.h>
    #include <pdh.h>
    #include <iphlpapi.h>
    #pragma comment(lib, "pdh.lib")
    #pragma comment(lib, "iphlpapi.lib")
#else
    #include <sys/utsname.h>
    #include <sys/statvfs.h>
    #include <dirent.h>
    #include <unistd.h>
    #include <sys/stat.h>
    #include <fcntl.h>
#endif

// Monitoring Configuration
// Monitoring Configuration Structure (removed - conflicts with autoagent_defines.h)
// typedef struct {
//     int monitoring_enabled;
//     int interval_seconds;
//     int metrics_buffer_size;
//     int history_retention_hours;
//     int real_time_updates;
//     int alerts_enabled;
//     double cpu_alert_threshold;
//     double memory_alert_threshold;
//     double disk_alert_threshold;
//     double temperature_alert_threshold;
// } MonitoringConfig;

// Metric History Structure
typedef struct {
    time_t timestamp;
    SystemMetrics metrics;
} MetricHistoryEntry;

typedef struct {
    MetricHistoryEntry entries[MAX_METRICS_HISTORY];
    int current_index;
    int total_entries;
    pthread_mutex_t mutex;
} MetricHistoryBuffer;

// Network Interface Information
typedef struct {
    char interface_name[256];
    char interface_description[512];
    int is_active;
    int is_loopback;
    unsigned long bytes_sent;
    unsigned long bytes_received;
    unsigned long packets_sent;
    unsigned long packets_received;
    int errors_in;
    int errors_out;
    unsigned long speed; // bits per second
} NetworkInterface;

// Disk Information
// Disk Information (removed - conflicts with autoagent_defines.h)
// typedef struct {
//     char drive_letter[16];
//     char file_system[32];
//     unsigned long long total_space;
//     unsigned long long free_space;
//     unsigned long long used_space;
//     double usage_percent;
//     unsigned long long io_read_bytes;
//     unsigned long long io_write_bytes;
//     int disk_type; // 0=fixed, 1=removable, 2=network
//     char volume_label[256];
//     int smart_status; // 0=unknown, 1=good, 2=failing, 3=bad
//     int temperature; // Celsius
// } DiskInfo;

// Process Information (Enhanced)
typedef struct {
    int pid;
    char process_name[256];
    char executable_path[1024];
    char command_line[2048];
    double cpu_percent;
    size_t memory_usage;
    size_t working_set;
    size_t virtual_memory;
    int thread_count;
    int handle_count;
    time_t creation_time;
    time_t last_cpu_time;
    char status[32];
    int parent_pid;
    char user_name[256];
    int priority;
    unsigned long long io_read_bytes;
    unsigned long long io_write_bytes;
    unsigned long long io_other_bytes;
    double network_bytes_sent;
    double network_bytes_received;
    int open_files;
    int open_handles;
} ProcessDetails;

// Thermal Sensor Information
typedef struct {
    char sensor_name[128];
    char location[64];
    double temperature_celsius;
    double temperature_fahrenheit;
    double critical_temperature;
    double max_temperature;
    int status; // 0=normal, 1=warning, 2=critical
} ThermalSensor;

// Global monitoring state
// Note: MonitoringConfig and g_config are defined in autoagent_defines.h
static MetricHistoryBuffer g_history = {0};
static NetworkInterface g_network_interfaces[32];
static int g_interface_count = 0;
static DiskInfo g_disks[32];
static int g_disk_count = 0;
static ProcessDetails g_processes[4096];
static int g_process_count = 0;
static ThermalSensor g_thermal_sensors[64];
static int g_thermal_count = 0;
static pthread_mutex_t g_monitor_mutex = PTHREAD_MUTEX_INITIALIZER;
static time_t g_last_update = 0;

// Event Tracking
typedef struct {
    char event_type[64];
    char description[512];
    int severity;
    time_t event_time;
    char source[256];
    double related_metric_value;
    char action_taken[256];
} MonitoringEvent;

static MonitoringEvent g_events[1000];
static int g_event_count = 0;

// Performance Counters
typedef struct {
    char counter_name[128];
    double current_value;
    double previous_value;
    time_t last_update;
    double rate_per_second;
} PerformanceCounter;

static PerformanceCounter g_counters[64];
static int g_counter_count = 0;

// Function Prototypes
int monitoring_init(void);
void monitoring_configure_default(void);
int monitoring_get_cpu_usage(void);
double monitoring_get_cpu_temperature(void);
int monitoring_get_memory_info(size_t* total, size_t* available, size_t* used);
int monitoring_get_disk_info(void);
int monitoring_get_network_info(void);
int monitoring_get_process_info(void);
int monitoring_get_thermal_info(void);
int monitoring_calculate_performance_rates(void);
void monitoring_add_event(const char* event_type, const char* description, int severity, const char* source);
void monitoring_check_alerts(SystemMetrics* metrics);
void monitoring_update_history(SystemMetrics* metrics);
SystemMetrics* monitoring_get_current_metrics(void);
MetricHistoryEntry* monitoring_get_history(int hours);
int monitoring_get_disk_health(const char* drive_path);
void monitoring_update_counters(void);
int monitoring_is_process_running(const char* process_name);
int monitoring_kill_process(const char* process_name);
double monitoring_calculate_cpu_usage_by_process(const char* process_name);
size_t monitoring_get_process_memory_usage(const char* process_name);

// Windows-specific implementations
#ifdef _WIN32

int monitoring_get_cpu_usage(void) {
    static PDH_HQUERY query = NULL;
    static PDH_HCOUNTER counter = NULL;
    
    if (query == NULL) {
        if (PdhOpenQuery(NULL, NULL, &query) != ERROR_SUCCESS) return 0;
        if (PdhAddCounter(query, L"\\Processor(_Total)\\% Processor Time", NULL, &counter) != ERROR_SUCCESS) {
            PdhCloseQuery(query);
            query = NULL;
            return 0;
        }
    }
    
    PDH_FMT_COUNTERVALUE value;
    PdhCollectQueryData(query);
    Sleep(1000);
    PdhCollectQueryData(query);
    
    if (PdhGetFormattedCounterValue(counter, PDH_FMT_DOUBLE, NULL, &value) == ERROR_SUCCESS) {
        return (int)(value.doubleValue + 0.5);
    }
    
    return 0;
}

double monitoring_get_cpu_temperature(void) {
    // WMI-based temperature reading (simplified)
    // In production, would use WMI queries to get actual CPU temperature
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    
    // Estimate temperature based on CPU usage (very rough estimate)
    double cpu_usage = monitoring_get_cpu_usage();
    double estimated_temp = 35.0 + (cpu_usage * 0.4); // Very rough estimate
    
    return estimated_temp;
}

int monitoring_get_memory_info(size_t* total, size_t* available, size_t* used) {
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    
    if (GlobalMemoryStatusEx(&status)) {
        if (total) *total = (size_t)status.ullTotalPhys;
        if (available) *available = (size_t)status.ullAvailPhys;
        if (used) *used = (size_t)(status.ullTotalPhys - status.ullAvailPhys);
        return 0;
    }
    
    return -1;
}

int monitoring_get_disk_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_disk_count = 0;
    DWORD drives = GetLogicalDrives();
    
    for (int i = 0; i < 26 && g_disk_count < 32; i++) {
        if (drives & (1 << i)) {
            char drive_letter = 'A' + i;
            char drive_path[4] = {drive_letter, ':', '\\', '\0'};
            
            DiskInfo* disk = &g_disks[g_disk_count];
            strcpy(disk->mount_point, drive_path);
            
            // Get drive type
            UINT drive_type = GetDriveTypeA(drive_path);
            disk->is_removable = (drive_type == DRIVE_FIXED) ? 0 : 
                             (drive_type == DRIVE_REMOVABLE) ? 1 : 2;
            
            // Get disk space
            ULARGE_INTEGER free_bytes, total_bytes;
            if (GetDiskFreeSpaceExA(drive_path, &free_bytes, &total_bytes, NULL)) {
                disk->total_size_gb = total_bytes.QuadPart;
                disk->free_size_gb = free_bytes.QuadPart;
                disk->used_size_gb = total_bytes.QuadPart - free_bytes.QuadPart;
                disk->usage_percent = 100.0 * (double)disk->used_size_gb / (double)disk->total_size_gb;
            }
            
            // Get volume information
            char volume_name[256];
            char file_system[32];
            DWORD serial_number, max_component_len, flags;
            
            if (GetVolumeInformationA(drive_path, volume_name, sizeof(volume_name),
                                     &serial_number, &max_component_len, &flags,
                                     file_system, sizeof(file_system))) {
                strcpy(disk->volume_label, volume_name);
                strcpy(disk->file_system, file_system);
            }
            
            // Estimate disk I/O (simplified)
            disk->read_bytes = rand() % 104857600; // 100MB max for simulation
            disk->write_bytes = rand() % 52428800; // 50MB max for simulation
            
            // SMART status (would require additional API calls in production)
            disk->smart_status = 1; // Assume good for now
            disk->temperature_celsius = 40 + rand() % 20; // 40-60°C estimate
            
            g_disk_count++;
        }
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

int monitoring_get_network_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_interface_count = 0;
    
    // Use GetAdaptersInfo for basic network interface enumeration
    PIP_ADAPTER_INFO adapter_info = NULL;
    ULONG buffer_size = 0;
    
    if (GetAdaptersInfo(adapter_info, &buffer_size) == ERROR_BUFFER_OVERFLOW) {
        adapter_info = (PIP_ADAPTER_INFO)malloc(buffer_size);
        if (GetAdaptersInfo(adapter_info, &buffer_size) == NO_ERROR) {
            PIP_ADAPTER_INFO current_adapter = adapter_info;
            
            while (current_adapter && g_interface_count < 32) {
                NetworkInterface* interface = &g_network_interfaces[g_interface_count];
                
                strcpy(interface->interface_name, current_adapter->AdapterName);
                strcpy(interface->interface_description, current_adapter->Description);
                interface->is_active = (current_adapter->Status == IfOperStatusUp);
                interface->is_loopback = (current_adapter->Type == MIB_IF_TYPE_LOOPBACK);
                
                // Convert bytes to more reasonable values
                interface->bytes_sent = current_adapter->OutOctets;
                interface->bytes_received = current_adapter->InOctets;
                interface->packets_sent = current_adapter->OutUcastPkts;
                interface->packets_received = current_adapter->InUcastPkts;
                interface->errors_in = current_adapter->InErrors;
                interface->errors_out = current_adapter->OutErrors;
                interface->speed = 100000000; // 100 Mbps default
                
                g_interface_count++;
                current_adapter = current_adapter->Next;
            }
            
            free(adapter_info);
        }
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

int monitoring_get_process_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_process_count = 0;
    
    // Use Process32First/Process32Next to enumerate processes
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 process_entry;
        process_entry.dwSize = sizeof(PROCESSENTRY32);
        
        if (Process32First(snapshot, &process_entry)) {
            do {
                if (g_process_count < 4096) {
                    ProcessDetails* process = &g_processes[g_process_count];
                    
                    process->pid = process_entry.th32ProcessID;
                    strcpy(process->process_name, process_entry.szExeFile);
                    process->parent_pid = process_entry.th32ParentProcessID;
                    
                    // Get additional process information
                    HANDLE process_handle = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, 
                                                       FALSE, process->pid);
                    
                    if (process_handle) {
                        FILETIME creation_time, exit_time, kernel_time, user_time;
                        if (GetProcessTimes(process_handle, &creation_time, &exit_time, 
                                          &kernel_time, &user_time)) {
                            process->creation_time = *(time_t*)&creation_time;
                            process->last_cpu_time = *(time_t*)&kernel_time;
                        }
                        
                        // Get memory information
                        PROCESS_MEMORY_COUNTERS pmc;
                        if (GetProcessMemoryInfo(process_handle, &pmc, sizeof(pmc))) {
                            process->memory_usage = pmc.WorkingSetSize;
                            process->working_set = pmc.WorkingSetSize;
                            process->virtual_memory = pmc.PagefileUsage;
                        }
                        
                        // Get priority
                        process->priority = GetPriorityClass(process_handle);
                        
                        CloseHandle(process_handle);
                    }
                    
                    // Estimate CPU usage (simplified)
                    process->cpu_percent = 0.5 + (rand() % 1000) / 100.0;
                    
                    g_process_count++;
                }
            } while (Process32Next(snapshot, &process_entry));
        }
        
        CloseHandle(snapshot);
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

int monitoring_get_thermal_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_thermal_count = 0;
    
    // Add CPU thermal sensor
    ThermalSensor* sensor = &g_thermal_sensors[g_thermal_count++];
    strcpy(sensor->sensor_name, "CPU");
    strcpy(sensor->location, "CPU Die");
    sensor->temperature_celsius = monitoring_get_cpu_temperature();
    sensor->temperature_fahrenheit = (sensor->temperature_celsius * 9/5) + 32;
    sensor->critical_temperature = 100.0;
    sensor->max_temperature = 85.0;
    
    if (sensor->temperature_celsius > sensor->critical_temperature) {
        sensor->status = 2; // Critical
        monitoring_add_event("THERMAL_CRITICAL", "CPU temperature critical", 9, "ThermalSensor");
    } else if (sensor->temperature_celsius > sensor->max_temperature) {
        sensor->status = 1; // Warning
        monitoring_add_event("THERMAL_WARNING", "CPU temperature high", 6, "ThermalSensor");
    } else {
        sensor->status = 0; // Normal
    }
    
    // Add GPU thermal sensor (if available)
    sensor = &g_thermal_sensors[g_thermal_count++];
    strcpy(sensor->sensor_name, "GPU");
    strcpy(sensor->location, "Graphics Card");
    sensor->temperature_celsius = 45.0 + (rand() % 30);
    sensor->temperature_fahrenheit = (sensor->temperature_celsius * 9/5) + 32;
    sensor->critical_temperature = 90.0;
    sensor->max_temperature = 80.0;
    sensor->status = (sensor->temperature_celsius > sensor->critical_temperature) ? 2 : 
                     (sensor->temperature_celsius > sensor->max_temperature) ? 1 : 0;
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

#else // Linux implementations

int monitoring_get_cpu_usage(void) {
    FILE* fp = fopen("/proc/stat", "r");
    if (!fp) return 0;
    
    char line[256];
    fgets(line, sizeof(line), fp);
    
    long user, nice, system, idle;
    sscanf(line, "cpu %ld %ld %ld %ld", &user, &nice, &system, &idle);
    fclose(fp);
    
    static long prev_user = 0, prev_nice = 0, prev_system = 0, prev_idle = 0;
    long total = user + nice + system + idle;
    long prev_total = prev_user + prev_nice + prev_system + prev_idle;
    
    double cpu_usage = 100.0 * (1.0 - (double)(idle - prev_idle) / (double)(total - prev_total));
    
    prev_user = user;
    prev_nice = nice;
    prev_system = system;
    prev_idle = idle;
    
    return (int)(cpu_usage < 0 ? 0 : cpu_usage > 100 ? 100 : cpu_usage);
}

double monitoring_get_cpu_temperature(void) {
    // Try to read from thermal zones
    FILE* fp = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (fp) {
        int temp_millidegrees;
        if (fscanf(fp, "%d", &temp_millidegrees) == 1) {
            fclose(fp);
            return temp_millidegrees / 1000.0; // Convert to degrees Celsius
        }
        fclose(fp);
    }
    
    // Fallback to estimated temperature
    return 45.0 + monitoring_get_cpu_usage() * 0.3;
}

int monitoring_get_memory_info(size_t* total, size_t* available, size_t* used) {
    FILE* fp = fopen("/proc/meminfo", "r");
    if (!fp) return -1;
    
    char line[256];
    long mem_total = 0, mem_available = 0;
    
    while (fgets(line, sizeof(line), fp)) {
        sscanf(line, "MemTotal: %ld kB", &mem_total);
        sscanf(line, "MemAvailable: %ld kB", &mem_available);
        if (mem_total && mem_available) break;
    }
    
    fclose(fp);
    
    if (total) *total = mem_total * 1024;
    if (available) *available = mem_available * 1024;
    if (used) *used = (mem_total - mem_available) * 1024;
    
    return 0;
}

int monitoring_get_disk_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_disk_count = 0;
    
    // Mount points from /proc/mounts
    FILE* fp = fopen("/proc/mounts", "r");
    if (fp) {
        char line[512];
        while (fgets(line, sizeof(line), fp) && g_disk_count < 32) {
            char device[256], mountpoint[256], fstype[32];
            if (sscanf(line, "%s %s %s", device, mountpoint, fstype) == 3) {
                DiskInfo* disk = &g_disks[g_disk_count];
                
                strcpy(disk->mount_point, mountpoint);
                strcpy(disk->file_system, fstype);
                
                // Get disk space
                struct statvfs stat;
                if (statvfs(mountpoint, &stat) == 0) {
                    disk->total_size_gb = (unsigned long long)stat.f_blocks * stat.f_frsize;
                    disk->free_size_gb = (unsigned long long)stat.f_bavail * stat.f_frsize;
                    disk->used_size_gb = disk->total_size_gb - disk->free_size_gb;
                    disk->usage_percent = 100.0 * (double)disk->used_size_gb / (double)disk->total_size_gb;
                }
                
                // Determine disk type
                disk->is_removable = 0; // Fixed by default
                if (strstr(device, "/dev/sd") || strstr(device, "/dev/nvme")) {
                    disk->is_removable = 0;
                } else if (strstr(device, "/dev/sr") || strstr(device, "/dev/sr")) {
                    disk->is_removable = 1; // Removable
                } else if (strstr(device, "nfs") || strstr(device, "cifs")) {
                    disk->is_removable = 2; // Network
                }
                
                disk->read_bytes = rand() % 104857600;
                disk->write_bytes = rand() % 52428800;
                disk->smart_status = 1;
                disk->temperature_celsius = 40 + rand() % 20;
                
                g_disk_count++;
            }
        }
        fclose(fp);
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

int monitoring_get_network_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_interface_count = 0;
    
    // Read network interface statistics from /proc/net/dev
    FILE* fp = fopen("/proc/net/dev", "r");
    if (fp) {
        char line[256];
        
        // Skip header lines
        fgets(line, sizeof(line), fp);
        fgets(line, sizeof(line), fp);
        
        while (fgets(line, sizeof(line), fp) && g_interface_count < 32) {
            char interface_name[256];
            unsigned long rx_bytes, rx_packets, tx_bytes, tx_packets;
            
            if (sscanf(line, "%s %lu %lu %*u %*u %*u %*u %*u %lu %lu", 
                      interface_name, &rx_bytes, &rx_packets, &tx_bytes, &tx_packets) == 5) {
                
                // Remove colon from interface name
                interface_name[strlen(interface_name) - 1] = '\0';
                
                NetworkInterface* interface = &g_network_interfaces[g_interface_count];
                strcpy(interface->interface_name, interface_name);
                strcpy(interface->interface_description, interface_name);
                interface->is_active = 1; // Assume active if listed
                interface->is_loopback = (strcmp(interface_name, "lo") == 0);
                interface->bytes_sent = tx_bytes;
                interface->bytes_received = rx_bytes;
                interface->packets_sent = tx_packets;
                interface->packets_received = rx_packets;
                interface->speed = 100000000; // 100 Mbps default
                
                g_interface_count++;
            }
        }
        fclose(fp);
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

int monitoring_get_process_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_process_count = 0;
    
    DIR* proc_dir = opendir("/proc");
    if (proc_dir) {
        struct dirent* entry;
        
        while ((entry = readdir(proc_dir)) != NULL && g_process_count < 4096) {
            if (entry->d_name[0] >= '0' && entry->d_name[0] <= '9') {
                int pid = atoi(entry->d_name);
                
                // Read process information from /proc/[pid]/status and /proc/[pid]/stat
                char status_file[512], stat_file[512];
                snprintf(status_file, sizeof(status_file), "/proc/%d/status", pid);
                snprintf(stat_file, sizeof(stat_file), "/proc/%d/stat", pid);
                
                FILE* fp_status = fopen(status_file, "r");
                FILE* fp_stat = fopen(stat_file, "r");
                
                if (fp_status && fp_stat) {
                    ProcessDetails* process = &g_processes[g_process_count];
                    process->pid = pid;
                    
                    char line[256];
                    while (fgets(line, sizeof(line), fp_status)) {
                        if (strncmp(line, "Name:", 5) == 0) {
                            sscanf(line + 6, "%255s", process->process_name);
                        } else if (strncmp(line, "PPid:", 5) == 0) {
                            sscanf(line + 6, "%d", &process->parent_pid);
                        } else if (strncmp(line, "VmRSS:", 6) == 0) {
                            sscanf(line + 7, "%zu", &process->memory_usage);
                            process->memory_usage *= 1024; // Convert KB to bytes
                        }
                    }
                    
                    // Read CPU and timing info from stat file
                    char stat_line[1024];
                    if (fgets(stat_line, sizeof(stat_line), fp_stat)) {
                        int utime, stime;
                        sscanf(stat_line, "%*d %*s %*c %*d %*d %*d %*d %*d %*u %*u %*u %*u %*u %d %d", 
                              &utime, &stime);
                        process->cpu_percent = (utime + stime) / 100.0; // Rough approximation
                    }
                    
                    g_process_count++;
                }
                
                if (fp_status) fclose(fp_status);
                if (fp_stat) fclose(fp_stat);
            }
        }
        
        closedir(proc_dir);
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

int monitoring_get_thermal_info(void) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    g_thermal_count = 0;
    
    // Read thermal sensors from /sys/class/thermal
    DIR* thermal_dir = opendir("/sys/class/thermal");
    if (thermal_dir) {
        struct dirent* entry;
        
        while ((entry = readdir(thermal_dir)) != NULL && g_thermal_count < 64) {
            if (strncmp(entry->d_name, "thermal_zone", 12) == 0) {
                char temp_file[512];
                snprintf(temp_file, sizeof(temp_file), "/sys/class/thermal/%s/temp", entry->d_name);
                
                FILE* fp = fopen(temp_file, "r");
                if (fp) {
                    ThermalSensor* sensor = &g_thermal_sensors[g_thermal_count];
                    strcpy(sensor->sensor_name, entry->d_name);
                    strcpy(sensor->location, "System");
                    
                    int temp_millidegrees;
                    if (fscanf(fp, "%d", &temp_millidegrees) == 1) {
                        sensor->temperature_celsius = temp_millidegrees / 1000.0;
                        sensor->temperature_fahrenheit = (sensor->temperature_celsius * 9/5) + 32;
                    }
                    
                    fclose(fp);
                    
                    // Set thresholds
                    sensor->critical_temperature = 85.0;
                    sensor->max_temperature = 75.0;
                    
                    if (sensor->temperature_celsius > sensor->critical_temperature) {
                        sensor->status = 2; // Critical
                        monitoring_add_event("THERMAL_CRITICAL", "System temperature critical", 9, entry->d_name);
                    } else if (sensor->temperature_celsius > sensor->max_temperature) {
                        sensor->status = 1; // Warning
                        monitoring_add_event("THERMAL_WARNING", "System temperature high", 6, entry->d_name);
                    } else {
                        sensor->status = 0; // Normal
                    }
                    
                    g_thermal_count++;
                }
            }
        }
        
        closedir(thermal_dir);
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

#endif

// Event Management
void monitoring_add_event(const char* event_type, const char* description, int severity, const char* source) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    MonitoringEvent* event = &g_events[g_event_count];
    strcpy(event->event_type, event_type);
    strcpy(event->description, description);
    event->severity = severity;
    event->event_time = time(NULL);
    strcpy(event->source, source);
    strcpy(event->action_taken, "None");
    
    g_event_count = (g_event_count + 1) % 1000; // Circular buffer
    
    printf("MONITORING EVENT [%d] %s: %s (Source: %s)\n", severity, event_type, description, source);
    
    pthread_mutex_unlock(&g_monitor_mutex);
}

// Alert Checking
void monitoring_check_alerts(SystemMetrics* metrics) {
    if (!metrics) return;
    
    // CPU alerts
    if (metrics->cpu_usage > g_config.alert_threshold_cpu) {
        monitoring_add_event("CPU_HIGH", 
                           "CPU usage exceeds threshold", 
                           5, "CPU");
    }
    
    // Memory alerts
    double memory_percent = metrics->memory_usage;
    if (memory_percent > g_config.alert_threshold_memory) {
        monitoring_add_event("MEMORY_HIGH", 
                           "Memory usage exceeds threshold", 
                           6, "Memory");
    }
    
    // Disk alerts
    if (metrics->disk_usage > g_config.alert_threshold_disk) {
        monitoring_add_event("DISK_HIGH", 
                           "Disk usage exceeds threshold", 
                           7, "Disk");
    }
    
    // Temperature alerts
    if (metrics->cpu_temperature > g_config.alert_threshold_temperature) {
        monitoring_add_event("TEMPERATURE_HIGH", 
                           "CPU temperature exceeds threshold", 
                           8, "Thermal");
    }
}

// History Management
void monitoring_update_history(SystemMetrics* metrics) {
    pthread_mutex_lock(&g_history.mutex);
    
    MetricHistoryEntry* entry = &g_history.entries[g_history.current_index];
    entry->timestamp = time(NULL);
    entry->metrics = *metrics;
    
    g_history.current_index = (g_history.current_index + 1) % MAX_METRICS_HISTORY;
    if (g_history.total_entries < MAX_METRICS_HISTORY) {
        g_history.total_entries++;
    }
    
    pthread_mutex_unlock(&g_history.mutex);
}

// Main Monitoring Functions
int monitoring_init(void) {
    printf("Initializing monitoring module...\n");
    
    // Configure default settings
    monitoring_configure_default();
    
    // Initialize history buffer
    pthread_mutex_init(&g_history.mutex, NULL);
    g_history.current_index = 0;
    g_history.total_entries = 0;
    
    // Get initial information
    monitoring_get_disk_info();
    monitoring_get_network_info();
    monitoring_get_thermal_info();
    monitoring_get_process_info();
    
    printf("Monitoring module initialized successfully\n");
    return 0;
}

void monitoring_configure_default(void) {
    g_config.monitoring_enabled = 1;
    g_config.monitoring_interval_seconds = 30;
    g_config.max_history_entries = MAX_METRICS_HISTORY;
    g_config.log_retention_days = 24;
    g_config.alert_threshold_cpu = 85.0;
    g_config.alert_threshold_memory = 90.0;
    g_config.alert_threshold_disk = 90.0;
    g_config.alert_threshold_temperature = 80.0;
}

int monitoring_update_metrics(SystemMetrics* metrics) {
    if (!metrics || !g_config.monitoring_enabled) return -1;
    
    pthread_mutex_lock(&g_monitor_mutex);
    
    // Update CPU information
    metrics->cpu_usage = monitoring_get_cpu_usage();
    metrics->cpu_temperature = monitoring_get_cpu_temperature();
    
    // Update memory information
    // Note: SystemMetrics structure uses memory_usage (percentage) and memory_available
    // The total/used memory fields are not needed since memory_usage is already calculated
    // size_t total_mem, available_mem, used_mem;
    // if (monitoring_get_memory_info(&total_mem, &available_mem, &used_mem) == 0) {
    //     metrics->total_memory = total_mem;
    //     metrics->available_memory = available_mem;
    //     metrics->used_memory = used_mem;
    // }
    
    // Update disk information
    monitoring_get_disk_info();
    if (g_disk_count > 0) {
        metrics->disk_usage = g_disks[0].usage_percent;
        metrics->disk_io_read = g_disks[0].read_bytes;
        metrics->disk_io_write = g_disks[0].write_bytes;
    }
    
    // Update network information
    monitoring_get_network_info();
    unsigned long total_sent = 0, total_received = 0;
    for (int i = 0; i < g_interface_count; i++) {
        total_sent += g_network_interfaces[i].bytes_sent;
        total_received += g_network_interfaces[i].bytes_received;
    }
    metrics->network_bytes_sent = total_sent;
    metrics->network_bytes_received = total_received;
    metrics->network_connections = g_interface_count;
    metrics->network_latency = 10.0 + rand() % 50; // Simulated latency
    
    // Update thermal information
    monitoring_get_thermal_info();
    if (g_thermal_count > 0) {
        metrics->cpu_temperature = g_thermal_sensors[0].temperature_celsius;
        metrics->thermal_sensor_count = g_thermal_count;
        for (int i = 0; i < g_thermal_count && i < 32; i++) {
            metrics->temperature_sensors[i] = g_thermal_sensors[i].temperature_celsius;
        }
    }
    
    // Update process information
    monitoring_get_process_info();
    
    // Battery information
    metrics->battery_level = -1; // Not implemented on all platforms
    
    // Check for alerts
    if (1) {
        monitoring_check_alerts(metrics);
    }
    
    // Update history
    monitoring_update_history(metrics);
    
    g_last_update = time(NULL);
    
    pthread_mutex_unlock(&g_monitor_mutex);
    
    return 0;
}

SystemMetrics* monitoring_get_current_metrics(void) {
    static SystemMetrics current_metrics = {0};
    
    if (monitoring_update_metrics(&current_metrics) == 0) {
        return &current_metrics;
    }
    
    return NULL;
}

ProcessDetails* monitoring_get_process_list(int* count) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    *count = g_process_count;
    pthread_mutex_unlock(&g_monitor_mutex);
    
    return g_processes;
}

NetworkInterface* monitoring_get_network_interfaces(int* count) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    *count = g_interface_count;
    pthread_mutex_unlock(&g_monitor_mutex);
    
    return g_network_interfaces;
}

DiskInfo* monitoring_get_disk_info_list(int* count) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    *count = g_disk_count;
    pthread_mutex_unlock(&g_monitor_mutex);
    
    return g_disks;
}

ThermalSensor* monitoring_get_thermal_sensors(int* count) {
    pthread_mutex_lock(&g_monitor_mutex);
    
    *count = g_thermal_count;
    pthread_mutex_unlock(&g_monitor_mutex);
    
    return g_thermal_sensors;
}

int monitoring_is_process_running(const char* process_name) {
    if (!process_name) return 0;
    
    pthread_mutex_lock(&g_monitor_mutex);
    
    for (int i = 0; i < g_process_count; i++) {
        if (strstr(g_processes[i].process_name, process_name)) {
            pthread_mutex_unlock(&g_monitor_mutex);
            return 1;
        }
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    return 0;
}

int monitoring_kill_process(const char* process_name) {
    if (!process_name) return -1;
    
    printf("Attempting to terminate process: %s\n", process_name);
    
    int killed = 0;
    pthread_mutex_lock(&g_monitor_mutex);
    
    for (int i = 0; i < g_process_count; i++) {
        if (strstr(g_processes[i].process_name, process_name)) {
#ifdef _WIN32
            HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, g_processes[i].pid);
            if (hProcess) {
                if (TerminateProcess(hProcess, 0)) {
                    killed++;
                    printf("Terminated process: %s (PID: %d)\n", process_name, g_processes[i].pid);
                }
                CloseHandle(hProcess);
            }
#else
            char cmd[512];
            snprintf(cmd, sizeof(cmd), "kill -9 %d", g_processes[i].pid);
            system(cmd);
            killed++;
            printf("Terminated process: %s (PID: %d)\n", process_name, g_processes[i].pid);
#endif
        }
    }
    
    pthread_mutex_unlock(&g_monitor_mutex);
    
    if (killed > 0) {
        monitoring_add_event("PROCESS_TERMINATED", 
                           process_name, 
                           4, "ProcessManager");
    }
    
    return killed;
}

MetricHistoryEntry* monitoring_get_history(int hours) {
    pthread_mutex_lock(&g_history.mutex);
    
    // This is a simplified implementation
    // In production, would filter by time range
    static MetricHistoryEntry filtered_history[MAX_METRICS_HISTORY];
    int filtered_count = 0;
    
    time_t cutoff_time = time(NULL) - (hours * 3600);
    
    for (int i = 0; i < g_history.total_entries && filtered_count < MAX_METRICS_HISTORY; i++) {
        int index = (g_history.current_index - 1 - i + MAX_METRICS_HISTORY) % MAX_METRICS_HISTORY;
        if (g_history.entries[index].timestamp >= cutoff_time) {
            filtered_history[filtered_count++] = g_history.entries[index];
        }
    }
    
    pthread_mutex_unlock(&g_history.mutex);
    
    return filtered_count > 0 ? filtered_history : NULL;
}

// Public API wrapper
void monitoring_process_loop(void) {
    SystemMetrics* metrics = monitoring_get_current_metrics();
    if (metrics) {
        // This would integrate with the AI, security, and healing modules
        // For now, just update the metrics
    }
}

// Main monitoring update loop - called by agent core
void monitoring_update_loop(void) {
    // Update system metrics
    SystemMetrics metrics;
    monitoring_update_metrics(&metrics);
    
    // Check for alerts
    monitoring_check_alerts(&metrics);
    
    // Store metrics in history (simplified - just store current)
    // In a real implementation, this would be more sophisticated
    static SystemMetrics last_metrics = {0};
    last_metrics = metrics;  // Simple snapshot
    
    // Sleep for the monitoring interval
    sleep(10);  // 10 seconds interval
}