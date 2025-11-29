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

#if !defined(__RecordingModule__)
#define __RecordingModule__

#include <pthread.h>
#include <time.h>
#include "../../src/autoagent_defines.h"

#ifdef __cplusplus
extern "C" {
#endif

// Session recording module initialization and control
int recording_init(void);
int recording_cleanup(void);

// Recording session management
int recording_start_session(const char* name, const char* output_path, int video_codec, int quality);
int recording_stop_session(int session_id);
int recording_pause_session(int session_id);
int recording_resume_session(int session_id);
int recording_get_session_status(int session_id, SessionRecording* status);
int recording_get_all_sessions(SessionRecording* sessions, int max_sessions);

// Recording control and configuration
int recording_set_video_settings(int session_id, int resolution_width, int resolution_height, int frame_rate);
int recording_set_audio_settings(int session_id, int audio_enabled, int sample_rate);
int recording_set_compression_level(int session_id, int compression_level);
int recording_enable_auto_split(int session_id, int segment_duration_minutes);
int recording_add_annotations(int session_id, const char* text, time_t timestamp);
int recording_set_marker(int session_id, const char* marker_name, time_t timestamp);

// Recording file management
int recording_get_recorded_files(const char* session_name, RecordingSegment* files, int max_files);
int recording_delete_recording(int session_id);
int recording_delete_segment(const char* filename);
int recording_export_recording(int session_id, const char* export_path, int format);
int recording_merge_segments(const char* session_name, const char** segment_files, int count);

// Recording statistics and quality
void recording_get_storage_statistics(unsigned long long* total_bytes, int* file_count, double* avg_quality_score);
int recording_get_current_quality_score(int session_id);
int recording_get_bitrate_usage(int session_id);
int recording_get_disk_usage(void);

// Recording monitoring and events
typedef void (*RecordingEventCallback)(int session_id, const char* event_type, const char* details);
int recording_register_event_callback(RecordingEventCallback callback);
int recording_unregister_event_callback(RecordingEventCallback callback);

// Live streaming during recording
int recording_start_live_stream(int session_id, const char* stream_url);
int recording_stop_live_stream(int session_id);
int recording_get_stream_status(int session_id);

// Advanced recording features
int recording_enable_cursor_recording(int session_id, int capture_cursor);
int recording_enable_keystroke_recording(int session_id, int capture_keys);
int recording_set_password_protection(int session_id, const char* password);
int recording_get_recording_progress(int session_id, double* progress_percent, time_t* time_remaining);

// Utility functions
void recording_log_session_info(SessionRecording* session);
const char* recording_status_to_string(int status);
const char* recording_codec_to_string(int codec);
int recording_estimate_file_size(int duration_seconds, int resolution_width, int resolution_height, int quality);

#ifdef __cplusplus
}
#endif

#endif // __RecordingModule__