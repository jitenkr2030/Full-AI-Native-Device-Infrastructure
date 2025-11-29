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

AutoAgent - Hardware Monitoring Module
Version: 1.0.0
*/

#include "hardwaremonitor_module.h"
#include <ctype.h>

// Module state
static int hardwaremonitor_initialized = 0;
static pthread_t monitoring_thread;
static pthread_mutex_t hardwaremonitor_mutex = PTHREAD_MUTEX_INITIALIZER;
static int monitoring_active = 0;
static unsigned long long monitoring_updates = 0;
static unsigned long long monitoring_errors = 0;

// Configuration
static MonitoringConfig monitoring_config = {
    .monitoring_enabled = 1,
    .monitoring_interval_seconds = 30,
    .alert_threshold_cpu = 85,
    .alert_threshold_memory = 90,
    .alert_threshold_disk = 90,
    .alert_threshold_temperature = 75,
    .log_directory = "/var/log/autoagent/hardware"
};

// Global hardware data caches
static CPUInfo cpu_data[32];
static GPUInfo gpu_data[16];
static MemoryInfo memory_data[8];
static DiskInfo disk_data[32];
static BatteryInfo battery_data[8];
static FanInfo fan_data[16];
static MotherboardInfo motherboard_data;
static HardwareSensor sensor_data[512];

// Module initialization
int hardwaremonitor_init(void) {
    if (hardwaremonitor_initialized) {
        printf("Hardware Monitor module already initialized\n");
        return 0;
    }

    printf("Hardware Monitor module: Initializing comprehensive hardware monitoring...\n");
    
    pthread_mutex_lock(&hardwaremonitor_mutex);
    
    // Initialize data structures
    memset(cpu_data, 0, sizeof(cpu_data));
    memset(gpu_data, 0, sizeof(gpu_data));
    memset(memory_data, 0, sizeof(memory_data));
    memset(disk_data, 0, sizeof(disk_data));
    memset(battery_data, 0, sizeof(battery_data));
    memset(fan_data, 0, sizeof(fan_data));
    memset(&motherboard_data, 0, sizeof(motherboard_data));
    memset(sensor_data, 0, sizeof(sensor_data));
    
    // Detect hardware components
    int cpu_count = hardwaremonitor_detect_cpus();
    int gpu_count = hardwaremonitor_detect_gpus();
    int memory_count = hardwaremonitor_detect_memory();
    int disk_count = hardwaremonitor_detect_disks();
    int fan_count = hardwaremonitor_detect_fans();
    int sensor_count = hardwaremonitor_detect_sensors();
    
    printf("Hardware Monitor module: Detected %d CPU(s), %d GPU(s), %d memory module(s), %d disk(s), %d fan(s), %d sensor(s)\n",
           cpu_count, gpu_count, memory_count, disk_count, fan_count, sensor_count);
    
    // Start monitoring thread
    if (monitoring_config.monitoring_enabled) {
        if (pthread_create(&monitoring_thread, NULL, hardwaremonitor_monitoring_thread, NULL) != 0) {
            printf("Hardware Monitor module: Failed to create monitoring thread\n");
            monitoring_errors++;
            pthread_mutex_unlock(&hardwaremonitor_mutex);
            return -1;
        }
        monitoring_active = 1;
        printf("Hardware Monitor module: Started background monitoring thread\n");
    }
    
    hardwaremonitor_initialized = 1;
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    
    printf("Hardware Monitor module: Initialization completed successfully\n");
    return 0;
}

// Module cleanup
void hardwaremonitor_cleanup(void) {
    if (!hardwaremonitor_initialized) {
        return;
    }

    printf("Hardware Monitor module: Cleaning up...\n");
    
    pthread_mutex_lock(&hardwaremonitor_mutex);
    
    // Stop monitoring thread
    if (monitoring_active) {
        monitoring_active = 0;
        pthread_join(monitoring_thread, NULL);
    }
    
    hardwaremonitor_initialized = 0;
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    
    printf("Hardware Monitor module: Cleanup completed\n");
}

// Hardware detection functions
int hardwaremonitor_detect_cpus(void) {
    FILE *cpuinfo = fopen("/proc/cpuinfo", "r");
    if (!cpuinfo) {
        printf("Hardware Monitor: Cannot open /proc/cpuinfo\n");
        return 0;
    }
    
    char line[1024];
    int cpu_count = 0;
    int current_cpu = -1;
    
    while (fgets(line, sizeof(line), cpuinfo)) {
        if (strncmp(line, "processor", 9) == 0) {
            current_cpu = atoi(strchr(line, ':') + 2);
            if (current_cpu < 32 && current_cpu >= 0) {
                cpu_count++;
            }
        } else if (strncmp(line, "model name", 10) == 0) {
            if (current_cpu >= 0 && current_cpu < 32) {
                strncpy(cpu_data[current_cpu].cpu_name, 
                       strchr(line, ':') + 2, sizeof(cpu_data[current_cpu].cpu_name) - 1);
                cpu_data[current_cpu].cpu_name[strlen(cpu_data[current_cpu].cpu_name) - 1] = '\0'; // Remove newline
                cpu_data[current_cpu].cpu_id = current_cpu;
            }
        } else if (strncmp(line, "vendor_id", 9) == 0) {
            if (current_cpu >= 0 && current_cpu < 32) {
                strncpy(cpu_data[current_cpu].cpu_vendor, 
                       strchr(line, ':') + 2, sizeof(cpu_data[current_cpu].cpu_vendor) - 1);
                cpu_data[current_cpu].cpu_vendor[strlen(cpu_data[current_cpu].cpu_vendor) - 1] = '\0';
            }
        }
    }
    
    fclose(cpuinfo);
    return cpu_count;
}

int hardwaremonitor_detect_gpus(void) {
    // Try to detect NVIDIA GPUs using nvidia-smi
    FILE *nvidia_smi = popen("nvidia-smi -L 2>/dev/null", "r");
    if (nvidia_smi) {
        char line[1024];
        int gpu_count = 0;
        
        while (fgets(line, sizeof(line), nvidia_smi) && gpu_count < 16) {
            if (strstr(line, "GPU ")) {
                gpu_data[gpu_count].gpu_id = gpu_count;
                strncpy(gpu_data[gpu_count].gpu_vendor, "NVIDIA", sizeof(gpu_data[gpu_count].gpu_vendor));
                
                // Parse GPU name
                char *name_start = strchr(line, ':');
                if (name_start) {
                    name_start += 2; // Skip ": "
                    char *name_end = strchr(name_start, '(');
                    if (name_end) {
                        int name_len = name_end - name_start;
                        if (name_len < sizeof(gpu_data[gpu_count].gpu_name)) {
                            strncpy(gpu_data[gpu_count].gpu_name, name_start, name_len);
                            gpu_data[gpu_count].gpu_name[name_len] = '\0';
                        }
                    }
                }
                gpu_count++;
            }
        }
        pclose(nvidia_smi);
        
        if (gpu_count > 0) {
            return gpu_count;
        }
    }
    
    // Try to detect AMD GPUs using lspci
    FILE *lspci = popen("lspci | grep -i vga", "r");
    if (lspci) {
        char line[1024];
        int gpu_count = 0;
        
        while (fgets(line, sizeof(line), lspci) && gpu_count < 16) {
            if (strstr(line, "AMD") || strstr(line, "ATI")) {
                gpu_data[gpu_count].gpu_id = gpu_count;
                strncpy(gpu_data[gpu_count].gpu_vendor, "AMD", sizeof(gpu_data[gpu_count].gpu_vendor));
                
                // Parse GPU name
                char *name_start = strchr(line, ':');
                if (name_start) {
                    name_start += 2;
                    name_start = strchr(name_start, ':'); // Skip vendor:device
                    if (name_start) {
                        name_start += 2;
                        char *name_end = strchr(name_start, '\n');
                        if (name_end) {
                            int name_len = name_end - name_start;
                            if (name_len < sizeof(gpu_data[gpu_count].gpu_name)) {
                                strncpy(gpu_data[gpu_count].gpu_name, name_start, name_len);
                                gpu_data[gpu_count].gpu_name[name_len] = '\0';
                            }
                        }
                    }
                }
                gpu_count++;
            }
        }
        pclose(lspci);
        
        return gpu_count;
    }
    
    return 0;
}

int hardwaremonitor_detect_memory(void) {
    FILE *meminfo = fopen("/proc/meminfo", "r");
    if (!meminfo) {
        printf("Hardware Monitor: Cannot open /proc/meminfo\n");
        return 0;
    }
    
    char line[1024];
    int memory_count = 0;
    
    while (fgets(line, sizeof(line), meminfo)) {
        if (strncmp(line, "MemTotal:", 9) == 0) {
            unsigned long mem_total_kb;
            sscanf(line + 9, "%lu", &mem_total_kb);
            
            memory_data[0].memory_id = 0;
            memory_data[0].total_memory_mb = mem_total_kb / 1024;
            memory_data[0].module_name[0] = '\0'; // System-wide memory
            memory_count = 1;
            break;
        }
    }
    
    fclose(meminfo);
    return memory_count;
}

int hardwaremonitor_detect_disks(void) {
    // Simple disk detection using /proc/partitions
    FILE *partitions = fopen("/proc/partitions", "r");
    if (!partitions) {
        return 0;
    }
    
    char line[1024];
    int disk_count = 0;
    
    while (fgets(line, sizeof(line), partitions)) {
        if (disk_count >= 32) break;
        
        unsigned long major, minor, blocks;
        char name[256];
        
        if (sscanf(line, "%lu %lu %lu %s", &major, &minor, &blocks, name) == 4) {
            // Filter out partitions (names ending with numbers)
            int is_partition = 0;
            for (char *p = name + strlen(name) - 1; p >= name && isdigit(*p); p--) {
                is_partition = 1;
            }
            
            if (!is_partition && (major == 8 || major == 259 || major == 3 || major == 22 || major == 33)) {
                disk_data[disk_count].disk_id = disk_count;
                strncpy(disk_data[disk_count].device_path, name, sizeof(disk_data[disk_count].device_path));
                disk_count++;
            }
        }
    }
    
    fclose(partitions);
    return disk_count;
}

int hardwaremonitor_detect_fans(void) {
    // Try to detect fans from sysfs
    FILE *fan_dirs = popen("find /sys/class/hwmon -name '*fan*' 2>/dev/null", "r");
    if (!fan_dirs) {
        return 0;
    }
    
    char line[1024];
    int fan_count = 0;
    
    while (fgets(line, sizeof(line), fan_dirs) && fan_count < 16) {
        line[strlen(line) - 1] = '\0'; // Remove newline
        
        char fan_label[1024];
        snprintf(fan_label, sizeof(fan_label), "%s/name", line);
        
        FILE *label_file = fopen(fan_label, "r");
        if (label_file) {
            if (fgets(line, sizeof(line), label_file)) {
                line[strlen(line) - 1] = '\0'; // Remove newline
                strncpy(fan_data[fan_count].fan_name, line, sizeof(fan_data[fan_count].fan_name));
                fan_data[fan_count].fan_id = fan_count;
                fan_count++;
            }
            fclose(label_file);
        }
    }
    
    pclose(fan_dirs);
    return fan_count;
}

int hardwaremonitor_detect_sensors(void) {
    // Detect thermal sensors
    FILE *thermal_dirs = popen("find /sys/class/thermal -name 'thermal_zone*' 2>/dev/null", "r");
    if (!thermal_dirs) {
        return 0;
    }
    
    char line[1024];
    int sensor_count = 0;
    
    while (fgets(line, sizeof(line), thermal_dirs) && sensor_count < 512) {
        line[strlen(line) - 1] = '\0'; // Remove newline
        
        char temp_file[1024];
        snprintf(temp_file, sizeof(temp_file), "%s/temp", line);
        
        FILE *temp = fopen(temp_file, "r");
        if (temp) {
            if (fgets(line, sizeof(line), temp)) {
                double temp_millidegrees = atoi(line) / 1000.0;
                
                sensor_data[sensor_count].sensor_id = sensor_count;
                sensor_data[sensor_count].current_value = temp_millidegrees;
                sensor_data[sensor_count].warning_threshold = 70.0;
                sensor_data[sensor_count].critical_threshold = 85.0;
                strcpy(sensor_data[sensor_count].sensor_type, "temperature");
                strcpy(sensor_data[sensor_count].unit, "C");
                strcpy(sensor_data[sensor_count].source, "thermal_zone");
                sensor_count++;
            }
            fclose(temp);
        }
    }
    
    pclose(thermal_dirs);
    return sensor_count;
}

// Background monitoring thread
void *hardwaremonitor_monitoring_thread(void *arg) {
    while (monitoring_active) {
        pthread_mutex_lock(&hardwaremonitor_mutex);
        
        // Update all hardware data
        hardwaremonitor_read_cpu_stats(NULL);
        hardwaremonitor_read_gpu_stats(NULL);
        hardwaremonitor_read_memory_stats(NULL);
        hardwaremonitor_read_disk_stats(NULL);
        
        // Update sensor data
        for (int i = 0; i < 512; i++) {
            if (sensor_data[i].sensor_id >= 0) {
                hardwaremonitor_read_sensor_data(&sensor_data[i]);
            }
        }
        
        monitoring_updates++;
        pthread_mutex_unlock(&hardwaremonitor_mutex);
        
        sleep(monitoring_config.monitoring_interval_seconds);
    }
    
    return NULL;
}

// Data reading functions
int hardwaremonitor_read_cpu_stats(CPUInfo *cpu_info) {
    FILE *stat = fopen("/proc/stat", "r");
    if (!stat) {
        monitoring_errors++;
        return -1;
    }
    
    char line[1024];
    int cpu_id = 0;
    
    while (fgets(line, sizeof(line), stat) && cpu_id < 32) {
        if (strncmp(line, "cpu ", 4) == 0) {
            unsigned long user, nice, system, idle, iowait, irq, softirq, steal;
            sscanf(line + 5, "%lu %lu %lu %lu %lu %lu %lu %lu",
                   &user, &nice, &system, &idle, &iowait, &irq, &softirq, &steal);
            
            unsigned long total = user + nice + system + idle + iowait + irq + softirq + steal;
            if (total > 0) {
                cpu_data[cpu_id].usage_percent = ((double)(total - idle) / total) * 100.0;
            }
            
            // Get CPU temperature (simplified)
            hardwaremonitor_get_cpu_temperature(cpu_id, &cpu_data[cpu_id].temperature_celsius);
        } else if (strncmp(line, "cpu", 3) == 0 && isdigit(line[3])) {
            cpu_id++;
        }
    }
    
    fclose(stat);
    return 0;
}

int hardwaremonitor_read_gpu_stats(GPUInfo *gpu_info) {
    // Read NVIDIA GPU stats if available
    FILE *nvidia_stats = popen("nvidia-smi --query-gpu=utilization.gpu,memory.used,memory.total,temperature.gpu,power.draw --format=csv,noheader,nounits 2>/dev/null", "r");
    if (nvidia_stats) {
        char line[1024];
        int gpu_id = 0;
        
        while (fgets(line, sizeof(line), nvidia_stats) && gpu_id < 16) {
            double utilization, mem_used, mem_total, temp, power;
            if (sscanf(line, "%lf,%lf,%lf,%lf,%lf", &utilization, &mem_used, &mem_total, &temp, &power) == 5) {
                gpu_data[gpu_id].gpu_utilization_percent = utilization;
                gpu_data[gpu_id].memory_used_mb = mem_used;
                gpu_data[gpu_id].memory_size_mb = mem_total;
                gpu_data[gpu_id].memory_usage_percent = (mem_used / mem_total) * 100.0;
                gpu_data[gpu_id].temperature_celsius = temp;
                gpu_data[gpu_id].power_usage_w = power;
            }
            gpu_id++;
        }
        pclose(nvidia_stats);
        return 0;
    }
    
    return -1;
}

int hardwaremonitor_read_memory_stats(MemoryInfo *memory_info) {
    FILE *meminfo = fopen("/proc/meminfo", "r");
    if (!meminfo) {
        monitoring_errors++;
        return -1;
    }
    
    char line[1024];
    unsigned long mem_total = 0, mem_free = 0, mem_available = 0, mem_cached = 0, mem_buffers = 0, swap_total = 0, swap_free = 0;
    
    while (fgets(line, sizeof(line), meminfo)) {
        sscanf(line, "MemTotal: %lu", &mem_total);
        sscanf(line, "MemFree: %lu", &mem_free);
        sscanf(line, "MemAvailable: %lu", &mem_available);
        sscanf(line, "Cached: %lu", &mem_cached);
        sscanf(line, "Buffers: %lu", &mem_buffers);
        sscanf(line, "SwapTotal: %lu", &swap_total);
        sscanf(line, "SwapFree: %lu", &swap_free);
    }
    
    fclose(meminfo);
    
    if (mem_total > 0) {
        memory_data[0].total_memory_mb = mem_total / 1024;
        memory_data[0].used_memory_mb = (mem_total - mem_available) / 1024;
        memory_data[0].free_memory_mb = mem_free / 1024;
        memory_data[0].available_memory_mb = mem_available / 1024;
        memory_data[0].cached_memory_mb = mem_cached / 1024;
        memory_data[0].buffer_memory_mb = mem_buffers / 1024;
        memory_data[0].usage_percent = ((double)(mem_total - mem_available) / mem_total) * 100.0;
        memory_data[0].swap_total_mb = swap_total / 1024;
        memory_data[0].swap_used_mb = (swap_total - swap_free) / 1024;
        memory_data[0].swap_usage_percent = swap_total > 0 ? ((double)(swap_total - swap_free) / swap_total) * 100.0 : 0.0;
    }
    
    return 0;
}

int hardwaremonitor_read_disk_stats(DiskInfo *disk_info) {
    FILE *df = popen("df -k --output=source,target,size,used,avail,pcent 2>/dev/null", "r");
    if (!df) {
        return -1;
    }
    
    char line[1024];
    int disk_count = 0;
    
    // Skip header
    fgets(line, sizeof(line), df);
    
    while (fgets(line, sizeof(line), df) && disk_count < 32) {
        char source[256], target[256];
        unsigned long size_kb, used_kb, avail_kb;
        char percent[16];
        
        if (sscanf(line, "%s %s %lu %lu %lu %s", source, target, &size_kb, &used_kb, &avail_kb, percent) == 6) {
            if (strchr(source, '/') && strcmp(target, "/") != 0) continue; // Skip tmpfs, proc, etc.
            
            disk_data[disk_count].disk_id = disk_count;
            strncpy(disk_data[disk_count].device_path, source, sizeof(disk_data[disk_count].device_path));
            strncpy(disk_data[disk_count].mount_point, target, sizeof(disk_data[disk_count].mount_point));
            
            disk_data[disk_count].total_size_gb = size_kb / (1024 * 1024);
            disk_data[disk_count].used_size_gb = used_kb / (1024 * 1024);
            disk_data[disk_count].free_size_gb = avail_kb / (1024 * 1024);
            
            // Parse percentage (remove % sign)
            char *percent_str = strchr(percent, '%');
            if (percent_str) {
                *percent_str = '\0';
                disk_data[disk_count].usage_percent = atof(percent);
            }
            
            disk_count++;
        }
    }
    
    pclose(df);
    return 0;
}

int hardwaremonitor_read_sensor_data(HardwareSensor *sensor) {
    if (strcmp(sensor->sensor_type, "temperature") == 0) {
        char temp_file[1024];
        snprintf(temp_file, sizeof(temp_file), "/sys/class/thermal/thermal_zone%d/temp", sensor->sensor_id);
        
        FILE *temp = fopen(temp_file, "r");
        if (temp) {
            char temp_str[256];
            if (fgets(temp_str, sizeof(temp_str), temp)) {
                double temp_millidegrees = atoi(temp_str) / 1000.0;
                sensor->current_value = temp_millidegrees;
                
                if (sensor->current_value >= sensor->critical_threshold) {
                    sensor->status = 2; // Critical
                } else if (sensor->current_value >= sensor->warning_threshold) {
                    sensor->status = 1; // Warning
                } else {
                    sensor->status = 0; // Normal
                }
            }
            fclose(temp);
        }
    }
    
    sensor->last_update = time(NULL);
    return 0;
}

// Utility functions
int hardwaremonitor_get_cpu_temperature(int cpu_id, double *temperature) {
    char temp_file[1024];
    snprintf(temp_file, sizeof(temp_file), "/sys/class/thermal/thermal_zone%d/temp", cpu_id);
    
    FILE *temp = fopen(temp_file, "r");
    if (temp) {
        char temp_str[256];
        if (fgets(temp_str, sizeof(temp_str), temp)) {
            *temperature = atoi(temp_str) / 1000.0;
            fclose(temp);
            return 0;
        }
        fclose(temp);
    }
    
    return -1;
}

// Public API functions
int hardwaremonitor_get_cpu_info(CPUInfo *cpu_info, int max_cpus) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 32 && count < max_cpus; i++) {
        if (cpu_data[i].cpu_id >= 0) {
            memcpy(&cpu_info[count], &cpu_data[i], sizeof(CPUInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_get_gpu_info(GPUInfo *gpu_info, int max_gpus) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 16 && count < max_gpus; i++) {
        if (gpu_data[i].gpu_id >= 0) {
            memcpy(&gpu_info[count], &gpu_data[i], sizeof(GPUInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_get_memory_info(MemoryInfo *memory_info, int max_memory) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 8 && count < max_memory; i++) {
        if (memory_data[i].memory_id >= 0) {
            memcpy(&memory_info[count], &memory_data[i], sizeof(MemoryInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_get_disk_info(DiskInfo *disk_info, int max_disks) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 32 && count < max_disks; i++) {
        if (disk_data[i].disk_id >= 0) {
            memcpy(&disk_info[count], &disk_data[i], sizeof(DiskInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_get_battery_info(BatteryInfo *battery_info, int max_batteries) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    // Check if battery exists
    FILE *battery_capacity = fopen("/sys/class/power_supply/BAT0/capacity", "r");
    if (battery_capacity) {
        char capacity_str[256];
        if (fgets(capacity_str, sizeof(capacity_str), battery_capacity)) {
            battery_data[0].battery_id = 0;
            battery_data[0].current_capacity_mwh = atoi(capacity_str);
            battery_data[0].capacity_mwh = 100; // Default capacity
            battery_data[0].health_percent = 100.0;
            
            // Get charging state
            FILE *status_file = fopen("/sys/class/power_supply/BAT0/status", "r");
            if (status_file) {
                char status_str[256];
                if (fgets(status_str, sizeof(status_str), status_file)) {
                    if (strstr(status_str, "Charging")) {
                        battery_data[0].charging_state = 1;
                    } else if (strstr(status_str, "Full")) {
                        battery_data[0].charging_state = 2;
                    } else {
                        battery_data[0].charging_state = 0;
                    }
                }
                fclose(status_file);
            }
            
            memcpy(&battery_info[count], &battery_data[0], sizeof(BatteryInfo));
            count = 1;
        }
        fclose(battery_capacity);
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_get_fan_info(FanInfo *fan_info, int max_fans) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 16 && count < max_fans; i++) {
        if (fan_data[i].fan_id >= 0) {
            memcpy(&fan_info[count], &fan_data[i], sizeof(FanInfo));
            count++;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_get_motherboard_info(MotherboardInfo *mb_info) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    memcpy(mb_info, &motherboard_data, sizeof(MotherboardInfo));
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return 0;
}

int hardwaremonitor_get_all_sensors(HardwareSensor *sensors, int max_sensors) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 512 && count < max_sensors; i++) {
        if (sensor_data[i].sensor_id >= 0) {
            memcpy(&sensors[count], &sensor_data[i], sizeof(HardwareSensor));
            count++;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_set_alert_threshold(char *sensor_type, double warning, double critical) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    
    for (int i = 0; i < 512; i++) {
        if (sensor_data[i].sensor_id >= 0 && 
            strcmp(sensor_data[i].sensor_type, sensor_type) == 0) {
            sensor_data[i].warning_threshold = warning;
            sensor_data[i].critical_threshold = critical;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return 0;
}

// Status functions
int hardwaremonitor_get_status(void) {
    return hardwaremonitor_initialized ? 1 : 0;
}

int hardwaremonitor_get_sensor_count(void) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    int count = 0;
    
    for (int i = 0; i < 512; i++) {
        if (sensor_data[i].sensor_id >= 0) {
            count++;
        }
    }
    
    pthread_mutex_unlock(&hardwaremonitor_mutex);
    return count;
}

int hardwaremonitor_get_monitoring_active(void) {
    return monitoring_active;
}

void hardwaremonitor_get_monitoring_statistics(unsigned long long *updates, unsigned long long *errors) {
    pthread_mutex_lock(&hardwaremonitor_mutex);
    *updates = monitoring_updates;
    *errors = monitoring_errors;
    pthread_mutex_unlock(&hardwaremonitor_mutex);
}