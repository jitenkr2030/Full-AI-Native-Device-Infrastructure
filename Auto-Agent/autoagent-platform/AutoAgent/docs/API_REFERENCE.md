# AutoAgent API Reference

## Overview

AutoAgent provides a comprehensive API for system monitoring, AI automation, security management, and auto-healing capabilities. The API is designed to be modular, extensible, and secure.

## Table of Contents

- [Core API](#core-api)
- [Monitoring API](#monitoring-api)
- [AI API](#ai-api)
- [Security API](#security-api)
- [Healing API](#healing-api)
- [Communication API](#communication-api)
- [Configuration API](#configuration-api)
- [Error Handling](#error-handling)

## Core API

### Initialize AutoAgent
```c
int autoagent_init(void);
```
Initializes all AutoAgent modules.

**Returns:**
- `0` - Success
- `-1` - Initialization failed

### Get Current System Metrics
```c
SystemMetrics* get_system_metrics(void);
```
Retrieves current system metrics.

**Returns:**
- Pointer to SystemMetrics structure
- `NULL` on error

### Main Event Loop
```c
void autoagent_main_loop(void);
```
Starts the main AutoAgent processing loop.

## Monitoring API

### Initialize Monitoring
```c
int monitoring_init(void);
```
Initializes the monitoring module.

### Update Metrics
```c
int monitoring_update_metrics(SystemMetrics* metrics);
```
Updates system metrics.

**Parameters:**
- `metrics` - Pointer to SystemMetrics structure to populate

**Returns:**
- `0` - Success
- `-1` - Error

### Get Process List
```c
ProcessDetails* monitoring_get_process_list(int* count);
```
Retrieves list of running processes.

**Parameters:**
- `count` - Pointer to integer to receive process count

**Returns:**
- Array of ProcessDetails structures
- `NULL` on error

### Get Network Interfaces
```c
NetworkInterface* monitoring_get_network_interfaces(int* count);
```
Retrieves network interface information.

**Parameters:**
- `count` - Pointer to integer to receive interface count

**Returns:**
- Array of NetworkInterface structures
- `NULL` on error

### Get Disk Information
```c
DiskInfo* monitoring_get_disk_info_list(int* count);
```
Retrieves disk information.

**Parameters:**
- `count` - Pointer to integer to receive disk count

**Returns:**
- Array of DiskInfo structures
- `NULL` on error

### Check Process Status
```c
int monitoring_is_process_running(const char* process_name);
```
Checks if a process is running.

**Parameters:**
- `process_name` - Name of the process to check

**Returns:**
- `1` - Process is running
- `0` - Process is not running
- `-1` - Error

### Terminate Process
```c
int monitoring_kill_process(const char* process_name);
```
Terminates a process by name.

**Parameters:**
- `process_name` - Name of the process to terminate

**Returns:**
- Number of processes terminated
- `-1` - Error

## AI API

### Initialize AI Module
```c
int ai_init(void);
```
Initializes the AI and automation module.

### Process Metrics with AI
```c
void ai_process_metrics(SystemMetrics* metrics);
```
Processes metrics through AI analysis.

**Parameters:**
- `metrics` - Pointer to SystemMetrics structure

### Get AI Analysis
```c
void ai_get_analysis(AIAnalysis* analysis);
```
Retrieves AI analysis results.

**Parameters:**
- `analysis` - Pointer to AIAnalysis structure to populate

### Trigger AI Action
```c
int ai_trigger_action(const char* action_name, void* context);
```
Triggers a specific AI action.

**Parameters:**
- `action_name` - Name of the action to trigger
- `context` - Context data for the action

**Returns:**
- `0` - Success
- `-1` - Action not found or failed

## Security API

### Initialize Security Module
```c
int security_init(void);
```
Initializes the security module.

### Perform Security Scan
```c
void security_perform_scan(void);
```
Performs comprehensive security scan.

### Get Security Threats
```c
SecurityThreat* security_get_threats(int* count);
```
Retrieves detected security threats.

**Parameters:**
- `count` - Pointer to integer to receive threat count

**Returns:**
- Array of SecurityThreat structures
- `NULL` on error

### Quarantine Process
```c
int security_quarantine_process(const char* process_name);
```
Quarantines a suspicious process.

**Parameters:**
- `process_name` - Name of the process to quarantine

**Returns:**
- `0` - Success
- `-1` - Process not found

### Whitelist Process
```c
int security_whitelist_process(const char* process_name);
```
Adds a process to the whitelist.

**Parameters:**
- `process_name` - Name of the process to whitelist

**Returns:**
- `0` - Success
- `-1` - Process not found

## Healing API

### Initialize Healing Module
```c
int healing_init(void);
```
Initializes the auto-healing module.

### Process Metrics for Healing
```c
void healing_process_metrics(SystemMetrics* metrics);
```
Processes metrics for auto-healing.

**Parameters:**
- `metrics` - Pointer to SystemMetrics structure

### Perform Healing Action
```c
int healing_perform_action(int action_id, void* context);
```
Performs a specific healing action.

**Parameters:**
- `action_id` - ID of the action to perform
- `context` - Context data for the action

**Returns:**
- `0` - Success
- `-1` - Action failed

### Get Overall Health Score
```c
int healing_get_overall_health_score(void);
```
Retrieves overall system health score (0-100).

**Returns:**
- Health score (0-100)

### Get Healing Performance Stats
```c
HealingAction* healing_get_performance_stats(int* count);
```
Retrieves healing action performance statistics.

**Parameters:**
- `count` - Pointer to integer to receive action count

**Returns:**
- Array of HealingAction structures
- `NULL` on error

## Communication API

### Initialize Communication
```c
int communication_init(void);
```
Initializes the communication module.

### Send Message
```c
int communication_send_message(const char* data, size_t length);
```
Sends a message to the server.

**Parameters:**
- `data` - Message data
- `length` - Message length

**Returns:**
- `0` - Success
- `-1` - Error

### Process Messages
```c
void communication_process_messages(void);
```
Processes incoming messages.

## Configuration API

### Load Configuration
```c
int config_load(const char* config_file);
```
Loads configuration from file.

**Parameters:**
- `config_file` - Path to configuration file

**Returns:**
- `0` - Success
- `-1` - Error

### Save Configuration
```c
int config_save(const char* config_file);
```
Saves configuration to file.

**Parameters:**
- `config_file` - Path to configuration file

**Returns:**
- `0` - Success
- `-1` - Error

### Update Configuration
```c
int config_update(const char* key, const char* value);
```
Updates a configuration value.

**Parameters:**
- `key` - Configuration key
- `value` - New value

**Returns:**
- `0` - Success
- `-1` - Error

## Data Structures

### SystemMetrics
```c
typedef struct {
    double cpu_usage;              // CPU usage percentage
    double cpu_temperature;        // CPU temperature in Celsius
    int cpu_cores;                 // Number of CPU cores
    size_t total_memory;           // Total system memory in bytes
    size_t used_memory;            // Used system memory in bytes
    size_t available_memory;       // Available system memory in bytes
    double disk_usage;             // Disk usage percentage
    double disk_io_read;           // Disk read rate in bytes/sec
    double disk_io_write;          // Disk write rate in bytes/sec
    int network_connections;       // Number of network connections
    double network_bytes_sent;     // Bytes sent
    double network_bytes_received; // Bytes received
    double network_latency;        // Network latency in milliseconds
    double battery_level;          // Battery level percentage (-1 if not available)
    double temperature_sensors[32]; // Temperature sensor readings
    int thermal_sensor_count;      // Number of thermal sensors
} SystemMetrics;
```

### ProcessDetails
```c
typedef struct {
    int pid;                       // Process ID
    char process_name[256];        // Process name
    char executable_path[1024];    // Full path to executable
    double cpu_percent;            // CPU usage percentage
    size_t memory_usage;           // Memory usage in bytes
    time_t creation_time;          // Process creation time
    char status[32];               // Process status
    int parent_pid;                // Parent process ID
    unsigned long long io_read_bytes;  // I/O read bytes
    unsigned long long io_write_bytes; // I/O write bytes
} ProcessDetails;
```

### AIAnalysis
```c
typedef struct {
    int anomaly_count;             // Number of anomalies detected
    double confidence_scores[10];  // Confidence scores for anomalies
    char recommendations[10][512]; // AI recommendations
    int recommendation_count;      // Number of recommendations
    char predictions[5][256];      // Predictions
    int prediction_count;          // Number of predictions
    double risk_level;             // Overall risk level
    char threat_level[32];         // Threat level string
} AIAnalysis;
```

### SecurityThreat
```c
typedef struct {
    char threat_type[64];          // Type of threat
    char description[512];         // Threat description
    int severity;                  // Severity level (1-10)
    char source_process[256];      // Source process
    char target_file[1024];        // Target file (if applicable)
    time_t detection_time;         // Detection timestamp
    int action_taken;              // Action taken (0=none, 1=quarantined, etc.)
} SecurityThreat;
```

### HealingAction
```c
typedef struct {
    int id;                        // Action ID
    char name[128];                // Action name
    char description[256];         // Action description
    int priority;                  // Priority (1-10)
    int max_retries;               // Maximum retry attempts
    int timeout_seconds;           // Timeout in seconds
    int enabled;                   // Whether action is enabled
    double success_rate;           // Success rate (0.0-1.0)
    int execution_count;           // Number of executions
    int success_count;             // Number of successful executions
    time_t last_execution;         // Last execution time
} HealingAction;
```

## Error Handling

All API functions return integer status codes where applicable:

- `0` - Success
- `-1` - Error or failure
- Positive values - Success with additional information (e.g., count values)

Error conditions are logged through the logging system. Enable debug logging to get detailed error information.

## Usage Examples

### Basic Monitoring Setup
```c
// Initialize AutoAgent
if (autoagent_init() != 0) {
    fprintf(stderr, "Failed to initialize AutoAgent\n");
    return 1;
}

// Get current metrics
SystemMetrics* metrics = get_system_metrics();
if (metrics) {
    printf("CPU Usage: %.1f%%\n", metrics->cpu_usage);
    printf("Memory Usage: %.1f%%\n", 
           100.0 * (double)metrics->used_memory / (double)metrics->total_memory);
}
```

### AI-Driven Process Management
```c
// Process metrics through AI
ai_process_metrics(metrics);

// Get AI analysis
AIAnalysis analysis;
ai_get_analysis(&analysis);

printf("Anomalies detected: %d\n", analysis.anomaly_count);
printf("Risk level: %.2f\n", analysis.risk_level);

for (int i = 0; i < analysis.recommendation_count; i++) {
    printf("Recommendation: %s\n", analysis.recommendations[i]);
}
```

### Security Scanning
```c
// Perform security scan
security_perform_scan();

// Get detected threats
int threat_count;
SecurityThreat* threats = security_get_threats(&threat_count);

for (int i = 0; i < threat_count; i++) {
    printf("Threat: %s - %s (Severity: %d)\n",
           threats[i].threat_type,
           threats[i].description,
           threats[i].severity);
}
```

### Auto-Healing
```c
// Process metrics for healing
healing_process_metrics(metrics);

// Get overall health score
int health_score = healing_get_overall_health_score();
printf("System Health Score: %d/100\n", health_score);

// Check if health is poor and trigger healing
if (health_score < 60) {
    healing_perform_action(HEALING_ACTION_MEMORY_CLEANUP, metrics);
    healing_perform_action(HEALING_ACTION_SYSTEM_OPTIMIZATION, metrics);
}
```

## Thread Safety

All AutoAgent API functions are thread-safe. Internal mutexes are used to protect shared data structures. However, applications should avoid long-running operations in the main thread to prevent blocking other modules.

## Performance Considerations

- Metrics are cached and updated at regular intervals
- AI analysis is performed asynchronously
- Security scans can be resource-intensive
- Healing actions may have side effects

## See Also

- [AutoAgent User Guide](USER_GUIDE.md)
- [AutoAgent Configuration](CONFIGURATION.md)
- [AutoAgent Architecture](ARCHITECTURE.md)