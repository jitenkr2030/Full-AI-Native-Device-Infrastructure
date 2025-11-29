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

#include "streaming_module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>

// Global state variables
static int g_streaming_initialized = 0;
static pthread_mutex_t g_streaming_mutex = PTHREAD_MUTEX_INITIALIZER;
static AdaptiveStreamConfig g_active_streams[16];  // Support up to 16 streams
static StreamAdaptation g_stream_adaptations[16];  // Adaptation state for each stream
static int g_stream_count = 0;
static int g_next_stream_id = 1;

// Callbacks
static BandwidthChangeCallback g_bandwidth_callback = NULL;
static QualityChangeCallback g_quality_callback = NULL;

// Streaming optimization thread
static pthread_t g_optimization_thread;
static int g_optimization_thread_running = 0;

// Default configuration
static const int DEFAULT_TARGET_BANDWIDTH = 2048;  // 2 Mbps
static const int DEFAULT_QUALITY_LEVEL = 5;  // Medium quality
static const int DEFAULT_FRAME_RATE = 30;
static const int DEFAULT_BUFFER_SIZE = 5;  // 5 frames

int streaming_init(void) {
    if (g_streaming_initialized) {
        printf("Adaptive Streaming module already initialized\n");
        return 0;
    }
    
    printf("Initializing Adaptive Streaming module (Phase 2)...\n");
    
    // Initialize stream configurations
    memset(g_active_streams, 0, sizeof(g_active_streams));
    for (int i = 0; i < 16; i++) {
        g_active_streams[i].target_bandwidth_kbps = -1;  // Mark as unused
    }
    
    // Initialize stream adaptations
    memset(g_stream_adaptations, 0, sizeof(g_stream_adaptations));
    for (int i = 0; i < 16; i++) {
        g_stream_adaptations[i].display_index = -1;  // Mark as unused
    }
    
    g_streaming_initialized = 1;
    g_stream_count = 0;
    
    printf("Adaptive Streaming module initialized successfully\n");
    printf("Adaptive Streaming module: Max concurrent streams: 16\n");
    printf("Adaptive Streaming module: Default target bandwidth: %d Kbps\n", DEFAULT_TARGET_BANDWIDTH);
    printf("Adaptive Streaming module: Default quality level: %d\n", DEFAULT_QUALITY_LEVEL);
    
    return 0;
}

int streaming_cleanup(void) {
    if (!g_streaming_initialized) {
        return 0;
    }
    
    g_streaming_initialized = 0;
    g_optimization_thread_running = 0;
    pthread_mutex_destroy(&g_streaming_mutex);
    
    printf("Adaptive Streaming module cleaned up\n");
    printf("Adaptive Streaming module: Total streams created: %d\n", g_stream_count);
    
    return 0;
}

int streaming_create_stream_config(const char* stream_name, int target_bandwidth_kbps) {
    if (!g_streaming_initialized || !stream_name) {
        return -1;
    }
    
    if (target_bandwidth_kbps <= 0) {
        target_bandwidth_kbps = DEFAULT_TARGET_BANDWIDTH;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    // Find available stream slot
    int stream_index = -1;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps == -1) {
            stream_index = i;
            break;
        }
    }
    
    if (stream_index == -1) {
        pthread_mutex_unlock(&g_streaming_mutex);
        printf("Adaptive Streaming: No available stream slots\n");
        return -1;
    }
    
    // Create new stream configuration
    AdaptiveStreamConfig* stream = &g_active_streams[stream_index];
    stream->target_bandwidth_kbps = target_bandwidth_kbps;
    stream->current_bitrate_kbps = target_bandwidth_kbps;
    stream->max_bitrate_kbps = target_bandwidth_kbps * 2;
    stream->min_bitrate_kbps = target_bandwidth_kbps / 4;
    stream->adaptive_resolution = 1;
    stream->frame_rate = DEFAULT_FRAME_RATE;
    stream->quality_level = DEFAULT_QUALITY_LEVEL;
    stream->compression_algorithm = 1;  // Default to LZ4
    stream->frame_skip_enabled = 0;
    stream->adaptive_quality = 1;
    stream->latency_ms = 50;
    stream->buffer_size_frames = DEFAULT_BUFFER_SIZE;
    stream->bandwidth_efficiency = 0.85;
    stream->optimization_mode = 0;  // Quality priority
    
    // Initialize adaptation state
    StreamAdaptation* adaptation = &g_stream_adaptations[stream_index];
    adaptation->display_index = 0;
    adaptation->current_bitrate_kbps = target_bandwidth_kbps;
    adaptation->quality_factor = 1.0;
    adaptation->frame_drop_count = 0;
    adaptation->fps_actual = DEFAULT_FRAME_RATE;
    adaptation->resolution_scale = 100;  // 100% resolution
    adaptation->compression_ratio = 0.15;  // 15% compression
    adaptation->network_utilization = 0.8;  // 80% network utilization
    adaptation->last_adjustment = time(NULL);
    
    int stream_id = g_next_stream_id++;
    g_stream_count++;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Created stream #%d: %s\n", stream_id, stream_name);
    printf("Adaptive Streaming: Target bandwidth: %d Kbps\n", target_bandwidth_kbps);
    printf("Adaptive Streaming: Quality level: %d\n", DEFAULT_QUALITY_LEVEL);
    
    return stream_id;
}

int streaming_set_stream_quality(int stream_id, int quality_level) {
    if (!g_streaming_initialized || stream_id <= 0 || quality_level < 0 || quality_level > 10) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    int old_quality = stream->quality_level;
    stream->quality_level = quality_level;
    
    // Adjust bitrate based on quality level
    double quality_factor = quality_level / 10.0;
    stream->current_bitrate_kbps = (int)(stream->target_bandwidth_kbps * quality_factor);
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Set quality level %d for stream #%d (old: %d)\n", 
           quality_level, stream_id, old_quality);
    
    if (g_quality_callback) {
        g_quality_callback(stream_id, old_quality, quality_level);
    }
    
    return 0;
}

int streaming_set_bandwidth_limit(int stream_id, int bandwidth_kbps) {
    if (!g_streaming_initialized || stream_id <= 0 || bandwidth_kbps <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    int old_bandwidth = stream->target_bandwidth_kbps;
    stream->target_bandwidth_kbps = bandwidth_kbps;
    stream->current_bitrate_kbps = bandwidth_kbps;
    stream->max_bitrate_kbps = bandwidth_kbps * 2;
    stream->min_bitrate_kbps = bandwidth_kbps / 4;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Set bandwidth limit %d Kbps for stream #%d (old: %d)\n", 
           bandwidth_kbps, stream_id, old_bandwidth);
    
    if (g_bandwidth_callback) {
        g_bandwidth_callback(stream_id, old_bandwidth, bandwidth_kbps);
    }
    
    return 0;
}

int streaming_set_optimization_mode(int stream_id, int mode) {
    if (!g_streaming_initialized || stream_id <= 0 || mode < 0 || mode > 2) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    stream->optimization_mode = mode;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Set optimization mode %s for stream #%d\n", 
           streaming_optimization_mode_to_string(mode), stream_id);
    
    return 0;
}

int streaming_get_stream_config(int stream_id, AdaptiveStreamConfig* config) {
    if (!g_streaming_initialized || !config || stream_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    *config = *stream;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    return 0;
}

int streaming_get_all_streams(AdaptiveStreamConfig* streams, int max_streams) {
    if (!g_streaming_initialized || !streams || max_streams <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    int count = 0;
    for (int i = 0; i < 16 && count < max_streams; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1) {
            streams[count] = g_active_streams[i];
            count++;
        }
    }
    
    pthread_mutex_unlock(&g_streaming_mutex);
    return count;
}

int streaming_adapt_resolution(int stream_id, int display_index, double quality_factor) {
    if (!g_streaming_initialized || stream_id <= 0 || quality_factor <= 0.0 || quality_factor > 2.0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_stream_adaptations[i].display_index >= 0 && i == (stream_id % 16)) {
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    if (!adaptation) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    int old_scale = adaptation->resolution_scale;
    adaptation->resolution_scale = (int)(100 * quality_factor);
    adaptation->quality_factor = quality_factor;
    adaptation->last_adjustment = time(NULL);
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Adapted resolution for stream #%d, display %d: %d%% (old: %d%%)\n", 
           stream_id, display_index, adaptation->resolution_scale, old_scale);
    
    return 0;
}

int streaming_adapt_bitrate(int stream_id, int new_bitrate_kbps) {
    if (!g_streaming_initialized || stream_id <= 0 || new_bitrate_kbps <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    if (!stream || !adaptation) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    int old_bitrate = adaptation->current_bitrate_kbps;
    stream->current_bitrate_kbps = new_bitrate_kbps;
    adaptation->current_bitrate_kbps = new_bitrate_kbps;
    adaptation->last_adjustment = time(NULL);
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Adapted bitrate for stream #%d: %d Kbps (old: %d Kbps)\n", 
           stream_id, new_bitrate_kbps, old_bitrate);
    
    return 0;
}

int streaming_auto_optimize(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    if (!stream || !adaptation) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    // Simulate auto-optimization based on network conditions
    double network_condition = 0.75;  // Simulated 75% good network condition
    
    if (network_condition > 0.8) {
        // Good network - increase quality
        adaptation->quality_factor *= 1.1;
        adaptation->resolution_scale = (int)(100 * adaptation->quality_factor);
        adaptation->current_bitrate_kbps = (int)(stream->target_bandwidth_kbps * 1.2);
        printf("Adaptive Streaming: Auto-optimized stream #%d - increased quality\n", stream_id);
    } else if (network_condition < 0.5) {
        // Poor network - decrease quality
        adaptation->quality_factor *= 0.9;
        adaptation->resolution_scale = (int)(100 * adaptation->quality_factor);
        adaptation->current_bitrate_kbps = (int)(stream->target_bandwidth_kbps * 0.8);
        adaptation->frame_drop_count += 5;  // Simulate frame drops
        printf("Adaptive Streaming: Auto-optimized stream #%d - decreased quality\n", stream_id);
    }
    
    adaptation->last_adjustment = time(NULL);
    pthread_mutex_unlock(&g_streaming_mutex);
    
    return 0;
}

int streaming_get_adaptation_stats(int stream_id, StreamAdaptation* stats) {
    if (!g_streaming_initialized || !stats || stream_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_stream_adaptations[i].display_index >= 0 && i == (stream_id % 16)) {
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    if (!adaptation) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    *stats = *adaptation;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    return 0;
}

int streaming_get_current_bandwidth(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return 0;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_stream_adaptations[i].display_index >= 0 && i == (stream_id % 16)) {
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    return adaptation ? adaptation->current_bitrate_kbps : 0;
}

int streaming_get_network_utilization(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return 0;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_stream_adaptations[i].display_index >= 0 && i == (stream_id % 16)) {
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    return adaptation ? (int)(adaptation->network_utilization * 100) : 0;
}

int streaming_monitor_bandwidth_quality(int stream_id, double* quality_score) {
    if (!g_streaming_initialized || !quality_score || stream_id <= 0) {
        return -1;
    }
    
    // Simulate quality score calculation
    *quality_score = 0.85;  // 85% quality score
    
    printf("Adaptive Streaming: Quality score for stream #%d: %.2f\n", stream_id, *quality_score);
    return 0;
}

int streaming_set_adaptive_bitrate(int stream_id, int enabled) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    stream->adaptive_quality = enabled;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: %s adaptive bitrate for stream #%d\n", 
           enabled ? "Enabled" : "Disabled", stream_id);
    
    return 0;
}

int streaming_set_compression_algorithm(int stream_id, int algorithm) {
    if (!g_streaming_initialized || stream_id <= 0 || algorithm < 0 || algorithm > 3) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    stream->compression_algorithm = algorithm;
    
    // Update compression ratio based on algorithm
    switch (algorithm) {
        case 0: stream->bandwidth_efficiency = 1.0; break;  // No compression
        case 1: stream->bandwidth_efficiency = 0.85; break; // LZ4
        case 2: stream->bandwidth_efficiency = 0.70; break; // ZLIB
        case 3: stream->bandwidth_efficiency = 0.60; break; // ZSTD
        default: stream->bandwidth_efficiency = 0.85; break;
    }
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Set compression algorithm %s for stream #%d\n", 
           streaming_compression_algorithm_to_string(algorithm), stream_id);
    
    return 0;
}

int streaming_set_frame_skip(int stream_id, int enabled) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    stream->frame_skip_enabled = enabled;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: %s frame skipping for stream #%d\n", 
           enabled ? "Enabled" : "Disabled", stream_id);
    
    return 0;
}

int streaming_set_buffer_size(int stream_id, int buffer_size_frames) {
    if (!g_streaming_initialized || stream_id <= 0 || buffer_size_frames <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    stream->buffer_size_frames = buffer_size_frames;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Set buffer size %d frames for stream #%d\n", 
           buffer_size_frames, stream_id);
    
    return 0;
}

int streaming_set_latency_target(int stream_id, int latency_ms) {
    if (!g_streaming_initialized || stream_id <= 0 || latency_ms <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    if (!stream) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    stream->latency_ms = latency_ms;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    printf("Adaptive Streaming: Set latency target %d ms for stream #%d\n", 
           latency_ms, stream_id);
    
    return 0;
}

int streaming_register_bandwidth_callback(BandwidthChangeCallback callback) {
    if (!g_streaming_initialized) {
        return -1;
    }
    
    g_bandwidth_callback = callback;
    printf("Adaptive Streaming: Bandwidth change callback registered\n");
    return 0;
}

int streaming_register_quality_callback(QualityChangeCallback callback) {
    if (!g_streaming_initialized) {
        return -1;
    }
    
    g_quality_callback = callback;
    printf("Adaptive Streaming: Quality change callback registered\n");
    return 0;
}

int streaming_optimize_for_latency(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return -1;
    }
    
    streaming_set_optimization_mode(stream_id, 1);  // Latency priority
    streaming_set_buffer_size(stream_id, 2);  // Smaller buffer for lower latency
    streaming_set_compression_algorithm(stream_id, 1);  // Fast compression
    streaming_set_frame_skip(stream_id, 1);  // Enable frame skipping
    
    printf("Adaptive Streaming: Optimized stream #%d for latency\n", stream_id);
    return 0;
}

int streaming_optimize_for_quality(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return -1;
    }
    
    streaming_set_optimization_mode(stream_id, 0);  // Quality priority
    streaming_set_buffer_size(stream_id, 8);  // Larger buffer for quality
    streaming_set_compression_algorithm(stream_id, 3);  // Best compression
    streaming_set_frame_skip(stream_id, 0);  // Disable frame skipping
    
    printf("Adaptive Streaming: Optimized stream #%d for quality\n", stream_id);
    return 0;
}

int streaming_optimize_for_bandwidth(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return -1;
    }
    
    streaming_set_optimization_mode(stream_id, 2);  // Bandwidth priority
    streaming_set_compression_algorithm(stream_id, 3);  // Maximum compression
    streaming_set_frame_skip(stream_id, 1);  // Enable frame skipping
    streaming_set_stream_quality(stream_id, 3);  // Lower quality
    
    printf("Adaptive Streaming: Optimized stream #%d for bandwidth\n", stream_id);
    return 0;
}

int streaming_get_performance_metrics(int stream_id, double* fps, double* bandwidth_efficiency) {
    if (!g_streaming_initialized || !fps || !bandwidth_efficiency || stream_id <= 0) {
        return -1;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    if (!stream || !adaptation) {
        pthread_mutex_unlock(&g_streaming_mutex);
        return -1;
    }
    
    *fps = adaptation->fps_actual;
    *bandwidth_efficiency = stream->bandwidth_efficiency;
    
    pthread_mutex_unlock(&g_streaming_mutex);
    return 0;
}

int streaming_adjust_quality_realtime(int stream_id, double network_condition) {
    if (!g_streaming_initialized || stream_id <= 0 || network_condition < 0.0 || network_condition > 1.0) {
        return -1;
    }
    
    // Adjust quality based on network condition
    int new_quality_level = (int)(network_condition * 10);
    new_quality_level = (new_quality_level < 1) ? 1 : (new_quality_level > 10) ? 10 : new_quality_level;
    
    streaming_set_stream_quality(stream_id, new_quality_level);
    streaming_adapt_resolution(stream_id, 0, network_condition);
    
    printf("Adaptive Streaming: Adjusted quality for stream #%d based on network condition: %.2f\n", 
           stream_id, network_condition);
    
    return 0;
}

int streaming_handle_network_issues(int stream_id, const char* issue_type) {
    if (!g_streaming_initialized || !issue_type) {
        return -1;
    }
    
    if (strcmp(issue_type, "high_latency") == 0) {
        streaming_set_latency_target(stream_id, 100);  // Higher latency tolerance
        streaming_set_frame_skip(stream_id, 1);  // Enable frame skipping
        printf("Adaptive Streaming: Handled high latency for stream #%d\n", stream_id);
    } else if (strcmp(issue_type, "low_bandwidth") == 0) {
        streaming_set_bandwidth_limit(stream_id, 512);  // Reduce to 512 Kbps
        streaming_set_stream_quality(stream_id, 2);  // Lower quality
        printf("Adaptive Streaming: Handled low bandwidth for stream #%d\n", stream_id);
    } else if (strcmp(issue_type, "packet_loss") == 0) {
        streaming_set_buffer_size(stream_id, 10);  // Increase buffer
        streaming_set_compression_algorithm(stream_id, 2);  // Better compression
        printf("Adaptive Streaming: Handled packet loss for stream #%d\n", stream_id);
    }
    
    return 0;
}

int streaming_recovery_mode(int stream_id, int recovery_level) {
    if (!g_streaming_initialized || stream_id <= 0 || recovery_level < 0 || recovery_level > 5) {
        return -1;
    }
    
    printf("Adaptive Streaming: Activated recovery mode level %d for stream #%d\n", 
           recovery_level, stream_id);
    
    // Simulate recovery actions
    streaming_set_buffer_size(stream_id, 5 + recovery_level);  // Increase buffer size
    streaming_set_latency_target(stream_id, 100 + (recovery_level * 20));  // Increase latency tolerance
    
    return 0;
}

int streaming_get_stream_health(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return 0;
    }
    
    // Simulate health calculation
    return 85;  // 85% health score
}

int streaming_get_latency_ms(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return 0;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    AdaptiveStreamConfig* stream = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_active_streams[i].target_bandwidth_kbps != -1 && i == (stream_id % 16)) {
            stream = &g_active_streams[i];
            break;
        }
    }
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    return stream ? stream->latency_ms : 0;
}

int streaming_get_actual_fps(int stream_id, int display_index) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return 0;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_stream_adaptations[i].display_index >= 0 && i == (stream_id % 16)) {
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    return adaptation ? adaptation->fps_actual : 0;
}

int streaming_get_compression_ratio(int stream_id) {
    if (!g_streaming_initialized || stream_id <= 0) {
        return 0;
    }
    
    pthread_mutex_lock(&g_streaming_mutex);
    
    StreamAdaptation* adaptation = NULL;
    for (int i = 0; i < 16; i++) {
        if (g_stream_adaptations[i].display_index >= 0 && i == (stream_id % 16)) {
            adaptation = &g_stream_adaptations[i];
            break;
        }
    }
    
    pthread_mutex_unlock(&g_streaming_mutex);
    
    return adaptation ? (int)(adaptation->compression_ratio * 100) : 0;
}

int streaming_apply_quality_preset(int stream_id, int preset) {
    if (!g_streaming_initialized || stream_id <= 0 || preset < 0 || preset > 3) {
        return -1;
    }
    
    int resolution, bitrate, fps;
    streaming_get_quality_preset_settings(preset, &resolution, &bitrate, &fps);
    
    streaming_set_stream_quality(stream_id, bitrate / 200);  // Convert bitrate to quality level
    
    printf("Applied quality preset %d to stream #%d: %dx%d @ %d Kbps\n", 
           preset, stream_id, resolution, resolution / 16 * 9, bitrate);
    
    return 0;
}

int streaming_get_quality_preset_settings(int preset, int* resolution, int* bitrate, int* fps) {
    if (!resolution || !bitrate || !fps || preset < 0 || preset > 3) {
        return -1;
    }
    
    switch (preset) {
        case 0:  // Ultra
            *resolution = 3840;  // 4K
            *bitrate = 10000;   // 10 Mbps
            *fps = 60;
            break;
        case 1:  // High
            *resolution = 1920;  // 1080p
            *bitrate = 5000;    // 5 Mbps
            *fps = 60;
            break;
        case 2:  // Medium
            *resolution = 1280;  // 720p
            *bitrate = 2500;    // 2.5 Mbps
            *fps = 30;
            break;
        case 3:  // Low
            *resolution = 854;   // 480p
            *bitrate = 1000;    // 1 Mbps
            *fps = 30;
            break;
        default:
            *resolution = 1920;
            *bitrate = 2000;
            *fps = 30;
            break;
    }
    
    return 0;
}

void streaming_log_stream_info(AdaptiveStreamConfig* config) {
    printf("\n=== Adaptive Streaming Configuration ===\n");
    printf("Target Bandwidth: %d Kbps\n", config->target_bandwidth_kbps);
    printf("Current Bitrate: %d Kbps\n", config->current_bitrate_kbps);
    printf("Quality Level: %d/10\n", config->quality_level);
    printf("Frame Rate: %d FPS\n", config->frame_rate);
    printf("Latency Target: %d ms\n", config->latency_ms);
    printf("Buffer Size: %d frames\n", config->buffer_size_frames);
    printf("Bandwidth Efficiency: %.1f%%\n", config->bandwidth_efficiency * 100);
    printf("Optimization Mode: %s\n", streaming_optimization_mode_to_string(config->optimization_mode));
    printf("Compression: %s\n", streaming_compression_algorithm_to_string(config->compression_algorithm));
    printf("Adaptive Quality: %s\n", config->adaptive_quality ? "Yes" : "No");
    printf("Frame Skip: %s\n", config->frame_skip_enabled ? "Enabled" : "Disabled");
}

const char* streaming_optimization_mode_to_string(int mode) {
    switch (mode) {
        case 0: return "Quality Priority";
        case 1: return "Latency Priority";
        case 2: return "Bandwidth Priority";
        default: return "Unknown";
    }
}

const char* streaming_compression_algorithm_to_string(int algorithm) {
    switch (algorithm) {
        case 0: return "None";
        case 1: return "LZ4";
        case 2: return "ZLIB";
        case 3: return "ZSTD";
        default: return "Unknown";
    }
}
