/*
AutoAgent Remote Desktop Module Header
Phase 1: Core Remote Desktop Foundation - Cursor Sharing
Version: 1.0.0
Copyright 2025 AutoAgent Development Team
*/

#ifndef __RemoteDesktopModule__
#define __RemoteDesktopModule__

#include "autoagent_defines.h"

// Function declarations
int remotedesktop_init(void);
int remotedesktop_cleanup(void);
int remotedesktop_start_cursor_sharing(void);
int remotedesktop_stop_cursor_sharing(void);
int remotedesktop_send_cursor_position(RemoteCursor* cursor);
int remotedesktop_receive_cursor_update(void);
int remotedesktop_set_display(int display_index);
int remotedesktop_get_display_info(void);
int remotedesktop_send_keyboard_input(const char* keys);
int remotedesktop_send_mouse_click(int button, int x, int y);

// Module interface functions
extern int remotedesktop_init_module(void);
extern int remotedesktop_cleanup_module(void);

#endif // __RemoteDesktopModule__