/*
Copyright 2025 AutoAgent Development Team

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
*/

#if !defined(__MultiMonitorModule__)
#define __MultiMonitorModule__

#include <pthread.h>
#include <time.h>
#include "../../src/autoagent_defines.h"

#ifdef __cplusplus
extern "C" {
#endif

// Multi-monitor module initialization and control
int multimonitor_init(void);
int multimonitor_cleanup(void);
int multimonitor_get_display_count(void);
int multimonitor_get_all_displays(DisplayInfo* displays, int max_displays);
int multimonitor_get_current_display(void);
int multimonitor_switch_primary_display(int display_index);
int multimonitor_set_display_position(int display_index, int x, int y);
int multimonitor_enable_display(int display_index);
int multimonitor_disable_display(int display_index);
int multimonitor_set_resolution(int display_index, int width, int height);
int multimonitor_set_refresh_rate(int display_index, int refresh_rate);
int multimonitor_rotate_display(int display_index, int degrees);

// Advanced display management
int multimonitor_get_virtual_resolution(int* width, int* height);
int multimonitor_set_virtual_resolution(int width, int height);
int multimonitor_is_multiscreen_enabled(void);
int multimonitor_detect_displays(void);
int multimonitor_calibrate_displays(void);
int multimonitor_get_display_hotplug_events(void);

// Display information and status
DisplayInfo* multimonitor_get_display_info(int display_index);
int multimonitor_is_display_enabled(int display_index);
int multimonitor_get_display_brightness(int display_index);
int multimonitor_set_display_brightness(int display_index, int brightness);
int multimonitor_get_display_scale(int display_index);
int multimonitor_set_display_scale(int display_index, double scale);

// Event handling and notifications
typedef void (*DisplayChangeCallback)(DisplayInfo* displays, int count);
int multimonitor_register_change_callback(DisplayChangeCallback callback);
int multimonitor_unregister_change_callback(DisplayChangeCallback callback);

// Utility functions
void multimonitor_log_display_info(DisplayInfo* displays, int count);
const char* multimonitor_rotation_to_string(int rotation);
const char* multimonitor_status_to_string(int status);

#ifdef __cplusplus
}
#endif

#endif // __MultiMonitorModule__