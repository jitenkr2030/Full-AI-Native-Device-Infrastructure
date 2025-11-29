/*
AutoAgent Clipboard Module Header
Phase 1: Core Remote Desktop Foundation - Clipboard Sync
Version: 1.0.0
Copyright 2025 AutoAgent Development Team
*/

#ifndef __ClipboardModule__
#define __ClipboardModule__

#include "autoagent_defines.h"

// Function declarations
int clipboard_init(void);
int clipboard_cleanup(void);
int clipboard_start_sync(void);
int clipboard_stop_sync(void);
int clipboard_get_text(char* buffer, size_t size);
int clipboard_set_text(const char* text);
int clipboard_get_files(char files[][1024], int max_files, int* file_count);
int clipboard_set_files(const char* files[], int file_count);
int clipboard_sync_with_remote(ClipboardData* remote_data);
int clipboard_handle_remote_update(ClipboardData* data);
int clipboard_set_sync_mode(int mode);

// Module interface functions
extern int clipboard_init_module(void);
extern int clipboard_cleanup_module(void);

#endif // __ClipboardModule__