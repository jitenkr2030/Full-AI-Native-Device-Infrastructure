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

#if !defined(__EventMonitorModule__)
#define __EventMonitorModule__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>
#include <sys/inotify.h>
#include <dirent.h>
#include <sys/stat.h>

#include "../../src/autoagent_defines.h"

// Module initialization function
int eventmonitor_init(void);

// Module cleanup function
void eventmonitor_cleanup(void);

// Event retrieval functions
int eventmonitor_get_usb_events(USBDeviceEvent *events, int max_events);
int eventmonitor_get_registry_changes(RegistryChangeEvent *events, int max_events);
int eventmonitor_get_filesystem_events(FileSystemEvent *events, int max_events);
int eventmonitor_get_system_errors(SystemErrorEvent *events, int max_events);
int eventmonitor_get_network_changes(NetworkChangeEvent *events, int max_events);
int eventmonitor_get_power_events(PowerEvent *events, int max_events);

// Event filtering and configuration
int eventmonitor_set_monitoring_filter(const char *event_type, int enabled);
int eventmonitor_add_filesystem_monitor(const char *path, int watch_mask);
int eventmonitor_remove_filesystem_monitor(const char *path);

// Background monitoring
void *eventmonitor_monitoring_thread(void *arg);

// Utility functions
int eventmonitor_scan_usb_devices(void);
int eventmonitor_check_system_errors(void);
int eventmonitor_monitor_power_events(void);
int eventmonitor_detect_network_changes(void);
int eventmonitor_parse_udev_events(void);
int eventmonitor_read_syslog_events(void);

// Status and statistics
int eventmonitor_get_status(void);
int eventmonitor_get_event_count(void);
int eventmonitor_get_monitoring_active(void);
void eventmonitor_get_monitoring_statistics(unsigned long long *events_captured, unsigned long long *events_filtered);

#endif // __EventMonitorModule__