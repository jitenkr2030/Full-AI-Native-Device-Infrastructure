/*
AutoAgent Network Resilience Module Header
Phase 1: Core Remote Desktop Foundation - Auto-reconnect
Version: 1.0.0
Copyright 2025 AutoAgent Development Team
*/

#ifndef __NetworkResilienceModule__
#define __NetworkResilienceModule__

#include "autoagent_defines.h"

// Function declarations
int networkresilience_init(void);
int networkresilience_cleanup(void);
int networkresilience_start_monitoring(void);
int networkresilience_stop_monitoring(void);
int networkresilience_connect_to_server(const char* host, int port);
int networkresilience_disconnect(void);
int networkresilience_test_connection(void);
int networkresilience_get_connection_status(void);
int networkresilience_set_reconnect_policy(int auto_reconnect);
int networkresilience_set_heartbeat_interval(int seconds);
int networkresilience_adapt_quality(double latency_ms, double bandwidth_kbps);

// Module interface functions
extern int networkresilience_init_module(void);
extern int networkresilience_cleanup_module(void);

#endif // __NetworkResilienceModule__