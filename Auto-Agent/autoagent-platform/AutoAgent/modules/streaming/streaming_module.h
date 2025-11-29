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

#if !defined(__StreamingModule__)
#define __StreamingModule__

#include <pthread.h>
#include <time.h>
#include "../../src/autoagent_defines.h"

#ifdef __cplusplus
extern "C" {
#endif

// Adaptive streaming module initialization and control
int streaming_init(void);
int streaming_cleanup(void);

// Stream configuration and control
int streaming_create_stream_config(const char* stream_name, int target_bandwidth_kbps);
int streaming_set_stream_quality(int stream_id, int quality_level);
int streaming_set_bandwidth_limit(int stream_id, int bandwidth_kbps);
int streaming_set_optimization_mode(int stream_id, int mode);  // quality, latency, bandwidth
int streaming_get_stream_config(int stream_id, AdaptiveStreamConfig* config);
int streaming_get_all_streams(AdaptiveStreamConfig* streams, int max_streams);

// Adaptive quality management
int streaming_adapt_resolution(int stream_id, int display_index, double quality_factor);
int streaming_adapt_bitrate(int stream_id, int new_bitrate_kbps);
int streaming_auto_optimize(int stream_id);
int streaming_get_adaptation_stats(int stream_id, StreamAdaptation* stats);

// Bandwidth monitoring and optimization
int streaming_get_current_bandwidth(int stream_id);
int streaming_get_network_utilization(int stream_id);
int streaming_monitor_bandwidth_quality(int stream_id, double* quality_score);
int streaming_set_adaptive_bitrate(int stream_id, int enabled);

// Compression and encoding settings
int streaming_set_compression_algorithm(int stream_id, int algorithm);
int streaming_set_frame_skip(int stream_id, int enabled);
int streaming_set_buffer_size(int stream_id, int buffer_size_frames);
int streaming_set_latency_target(int stream_id, int latency_ms);

// Stream monitoring and statistics
typedef void (*BandwidthChangeCallback)(int stream_id, int old_bandwidth, int new_bandwidth);
typedef void (*QualityChangeCallback)(int stream_id, int old_quality, int new_quality);
int streaming_register_bandwidth_callback(BandwidthChangeCallback callback);
int streaming_register_quality_callback(QualityChangeCallback callback);

// Performance optimization
int streaming_optimize_for_latency(int stream_id);
int streaming_optimize_for_quality(int stream_id);
int streaming_optimize_for_bandwidth(int stream_id);
int streaming_get_performance_metrics(int stream_id, double* fps, double* bandwidth_efficiency);

// Real-time adjustment
int streaming_adjust_quality_realtime(int stream_id, double network_condition);
int streaming_handle_network_issues(int stream_id, const char* issue_type);
int streaming_recovery_mode(int stream_id, int recovery_level);

// Stream health and status
int streaming_get_stream_health(int stream_id);
int streaming_get_latency_ms(int stream_id);
int streaming_get_actual_fps(int stream_id, int display_index);
int streaming_get_compression_ratio(int stream_id);

// Quality levels and presets
int streaming_apply_quality_preset(int stream_id, int preset);  // 0=ultra, 1=high, 2=medium, 3=low
int streaming_get_quality_preset_settings(int preset, int* resolution, int* bitrate, int* fps);

// Utility functions
void streaming_log_stream_info(AdaptiveStreamConfig* config);
const char* streaming_optimization_mode_to_string(int mode);
const char* streaming_compression_algorithm_to_string(int algorithm);

#ifdef __cplusplus
}
#endif

#endif // __StreamingModule__