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

#if !defined(__DragDropModule__)
#define __DragDropModule__

#include <pthread.h>
#include <time.h>
#include "../../src/autoagent_defines.h"

#ifdef __cplusplus
extern "C" {
#endif

// Drag & Drop module initialization and control
int dragdrop_init(void);
int dragdrop_cleanup(void);

// File transfer operations
int dragdrop_transfer_file(const char* source, const char* dest, int mode);
int dragdrop_transfer_files(FileTransfer* transfers, int count);
int dragdrop_get_transfer_status(int transfer_id, FileTransfer* status);
int dragdrop_cancel_transfer(int transfer_id);
int dragdrop_get_all_transfers(FileTransfer* transfers, int max_transfers);

// Drag and drop operations
int dragdrop_start_drag_operation(const char* source, const char** files, int file_count);
int dragdrop_update_drag_progress(int operation_id, int progress);
int dragdrop_complete_drag_operation(int operation_id, const char* drop_target);
int dragdrop_cancel_drag_operation(int operation_id);

// Drag feedback and validation
int dragdrop_validate_drop_target(const char* target, const char** files, int file_count);
int dragdrop_get_drop_feedback(const char* target, const char** files, int file_count);
int dragdrop_get_allowed_effects(const char* source, const char* target);

// Advanced transfer features
int dragdrop_set_transfer_options(int compression_enabled, int encryption_enabled);
int dragdrop_resume_transfer(int transfer_id);
int dragdrop_split_large_file(const char* file_path, int chunk_size_kb);
int dragdrop_merge_file_chunks(const char* base_name, int chunk_count);

// Progress monitoring
typedef void (*TransferProgressCallback)(FileTransfer* transfer, int progress);
typedef void (*TransferCompleteCallback)(FileTransfer* transfer, int status);
int dragdrop_register_progress_callback(TransferProgressCallback callback);
int dragdrop_register_complete_callback(TransferCompleteCallback callback);

// Statistics and reporting
void dragdrop_get_transfer_statistics(unsigned long long* total_bytes, int* total_transfers, double* avg_speed_kbps);
int dragdrop_get_active_transfer_count(void);
int dragdrop_get_queue_length(void);

// Utility functions
void dragdrop_log_transfer_info(FileTransfer* transfer);
const char* dragdrop_status_to_string(int status);
const char* dragdrop_mode_to_string(int mode);

#ifdef __cplusplus
}
#endif

#endif // __DragDropModule__