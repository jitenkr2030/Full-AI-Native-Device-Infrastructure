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

#if !defined(__HardwareMonitorModule__)
#define __HardwareMonitorModule__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>

#include "../../src/autoagent_defines.h"

// Module initialization function
int hardwaremonitor_init(void);

// Module cleanup function
void hardwaremonitor_cleanup(void);

// Hardware monitoring functions
int hardwaremonitor_get_cpu_info(CPUInfo *cpu_info, int max_cpus);
int hardwaremonitor_get_gpu_info(GPUInfo *gpu_info, int max_gpus);
int hardwaremonitor_get_memory_info(MemoryInfo *memory_info, int max_memory);
int hardwaremonitor_get_disk_info(DiskInfo *disk_info, int max_disks);
int hardwaremonitor_get_battery_info(BatteryInfo *battery_info, int max_batteries);
int hardwaremonitor_get_fan_info(FanInfo *fan_info, int max_fans);
int hardwaremonitor_get_motherboard_info(MotherboardInfo *mb_info);
int hardwaremonitor_get_all_sensors(HardwareSensor *sensors, int max_sensors);
int hardwaremonitor_set_alert_threshold(char *sensor_type, double warning, double critical);

// Background monitoring
void *hardwaremonitor_monitoring_thread(void *arg);

// Utility functions
int hardwaremonitor_read_cpu_stats(CPUInfo *cpu_info);
int hardwaremonitor_read_gpu_stats(GPUInfo *gpu_info);
int hardwaremonitor_read_memory_stats(MemoryInfo *memory_info);
int hardwaremonitor_read_disk_stats(DiskInfo *disk_info);
int hardwaremonitor_read_sensor_data(HardwareSensor *sensor);
int hardwaremonitor_parse_sysfs_sensor(const char *path, HardwareSensor *sensor);
int hardwaremonitor_get_system_temperature(double *temperature);
int hardwaremonitor_get_cpu_temperature(int cpu_id, double *temperature);

// Status and statistics
int hardwaremonitor_get_status(void);
int hardwaremonitor_get_sensor_count(void);
int hardwaremonitor_get_monitoring_active(void);
void hardwaremonitor_get_monitoring_statistics(unsigned long long *updates, unsigned long long *errors);

#endif // __HardwareMonitorModule__