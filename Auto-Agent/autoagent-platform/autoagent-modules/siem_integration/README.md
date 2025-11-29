# SIEM Integration Module

## Overview

The SIEM Integration Module provides comprehensive integration capabilities with popular SIEM (Security Information and Event Management) platforms. This module enables real-time event forwarding, normalization, and health monitoring across multiple SIEM systems.

**Version:** 1.0.0  
**Build Date:** 2025.11.29  
**Author:** MiniMax Agent

## Supported Platforms

### 🔷 Splunk Enterprise Security
- Real-time event forwarding
- Splunk HTTP Event Collector (HEC) support
- Authentication via API key or credentials
- SSL/TLS encryption support
- Custom field mapping

### 🔷 Elastic Security (Elastic Stack)
- Elasticsearch index integration
- Logstash pipeline support
- Basic authentication and API key support
- Bulk indexing for high-performance scenarios
- Custom index templates

### 🔷 IBM QRadar
- Offense and event forwarding
- QRadar REST API integration
- Authentication via credentials
- Custom event format support
- High-availability connections

## Key Features

### 📊 Event Normalization
- Standardized event format across all platforms
- Automatic field mapping and enrichment
- Custom field support with flexible schema
- Confidence scoring and threat classification
- ISO 8601 timestamp normalization

### ⚡ Real-time Processing
- High-performance event queue (up to 50,000 events)
- Asynchronous processing with background threads
- Configurable event rate limiting (up to 10,000/sec)
- Event batching for optimal performance
- Memory-efficient streaming architecture

### 🔍 Health Monitoring
- Real-time connection status monitoring
- Automatic health checks and reporting
- Connection failure detection and alerting
- Statistics tracking and performance metrics
- Automatic reconnection with configurable intervals

### 🔧 Configuration Management
- Flexible configuration system
- Runtime configuration updates
- Persistent configuration storage
- Multiple SIEM platform support
- Environment-specific configurations

### 📈 Statistics and Analytics
- Event processing metrics
- Connection statistics
- Performance monitoring
- Error tracking and analysis
- Historical data reporting

## Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                    SIEM Integration Module                      │
├─────────────────────────────────────────────────────────────────┤
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐                │
│  │   Splunk    │ │   Elastic   │ │   QRadar    │                │
│  │ Integration │ │ Integration │ │ Integration │                │
│  └─────────────┘ └─────────────┘ └─────────────┘                │
├─────────────────────────────────────────────────────────────────┤
│                     Event Processing Pipeline                   │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐                │
│  │ Normalizer  │ │   Router    │ │  Forwarder  │                │
│  └─────────────┘ └─────────────┘ └─────────────┘                │
├─────────────────────────────────────────────────────────────────┤
│              Background Processing Threads                      │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐                │
│  │   Event     │ │    Health   │ │    Auto     │                │
│  │  Processor  │ │   Monitor   │ │   Reconnect │                │
│  └─────────────┘ └─────────────┘ └─────────────┘                │
└─────────────────────────────────────────────────────────────────┘
```

## Installation

### Prerequisites
- GCC compiler with C99 support
- pthread library
- libcurl for HTTP communications
- OpenSSL for secure connections
- Jansson for JSON processing

### Build from Source

```bash
# Clone the module
cd modules/siem_integration

# Build release version
make release

# Or build debug version
make debug

# Run tests
make test

# Install to system
sudo make install
```

### Dependency Check

```bash
# Check for required dependencies
make check-deps
```

## Configuration

### Module Configuration

```c
// Initialize module configuration
SIEMModuleConfig config = {
    .enable_splunk = true,
    .enable_elastic = true,
    .enable_qradar = true,
    .max_events_per_second = 5000,
    .event_queue_size = 10000,
    .enable_health_monitoring = true,
    .health_check_interval = 30,
    .enable_auto_reconnect = true,
    .reconnect_interval = 60,
    .enable_event_batching = true,
    .batch_size = 100,
    .enable_compression = false
};

// Apply configuration
siem_integration_set_config(&config);
```

### Splunk Configuration

```c
// Configure Splunk connection
SIEMConfig splunk_config = {
    .name = "Production Splunk",
    .host = "splunk.example.com",
    .port = 8088,
    .username = "admin",
    .api_key = "your-splunk-api-key",
    .use_ssl = true,
    .verify_cert = true,
    .connection_timeout = 30,
    .read_timeout = 60,
    .enabled = true,
    .platform = SIEM_PLATFORM_SPLUNK,
    .max_events_per_second = 1000
};

// Add Splunk platform
siem_integration_add_siem_platform(&splunk_config);
```

### Elastic Configuration

```c
// Configure Elastic Security connection
SIEMConfig elastic_config = {
    .name = "Production Elastic",
    .host = "elastic.example.com",
    .port = 9200,
    .username = "elastic",
    .api_key = "your-elastic-api-key",
    .use_ssl = true,
    .verify_cert = true,
    .connection_timeout = 30,
    .read_timeout = 60,
    .enabled = true,
    .platform = SIEM_PLATFORM_ELASTIC,
    .max_events_per_second = 2000
};

// Add Elastic platform
siem_integration_add_siem_platform(&elastic_config);
```

### QRadar Configuration

```c
// Configure QRadar connection
SIEMConfig qradar_config = {
    .name = "Production QRadar",
    .host = "qradar.example.com",
    .port = 443,
    .username = "admin",
    .password = "your-password",
    .use_ssl = true,
    .verify_cert = true,
    .connection_timeout = 30,
    .read_timeout = 60,
    .enabled = true,
    .platform = SIEM_PLATFORM_QRADAR,
    .max_events_per_second = 1500
};

// Add QRadar platform
siem_integration_add_siem_platform(&qradar_config);
```

## Usage Examples

### Basic Event Processing

```c
#include "siem_integration_module.h"

// Initialize the module
siem_integration_module_init();

// Start the module
siem_integration_module_start();

// Create and process an event
NormalizedEvent event = {0};
snprintf(event.hostname, sizeof(event.hostname), "web-server-01");
snprintf(event.user, sizeof(event.user), "jdoe");
snprintf(event.action, sizeof(event.action), "login");
snprintf(event.severity, sizeof(event.severity), "high");
snprintf(event.message, sizeof(event.message), "User login from suspicious location");

// Generate event ID
snprintf(event.event_id, sizeof(event.event_id), "EVT_%llu", (unsigned long long)time(NULL));
event.timestamp = time(NULL) * 1000;

// Process the event
siem_integration_process_event(&event);
```

### Asynchronous Event Processing

```c
// Process events asynchronously for better performance
for (int i = 0; i < 1000; i++) {
    NormalizedEvent event;
    // ... populate event ...
    
    if (siem_integration_process_event_async(&event) != 0) {
        printf("Event queue full, dropping event %d\n", i);
        break;
    }
}
```

### Event Normalization

```c
// Normalize raw events from various sources
const char* raw_json = "{\"timestamp\":\"2025-11-29T14:56:22Z\",\"user\":\"testuser\",\"action\":\"login\",\"result\":\"success\"}";

NormalizedEvent normalized;
int result = siem_integration_normalize_event(raw_json, strlen(raw_json), &normalized);

if (result == 0) {
    printf("Normalized event ID: %s\n", normalized.event_id);
    printf("Source: %s@%s\n", normalized.user, normalized.hostname);
}
```

### Connection Management

```c
// Connect to all configured SIEM platforms
siem_integration_connect_siem_platform(SIEM_PLATFORM_SPLUNK);
siem_integration_connect_siem_platform(SIEM_PLATFORM_ELASTIC);
siem_integration_connect_siem_platform(SIEM_PLATFORM_QRADAR);

// Check connection status
SIEMConnectionState state;
siem_integration_get_connection_status(SIEM_PLATFORM_SPLUNK, &state);
printf("Splunk connection state: %s\n", siem_connection_state_to_string(state));

// Test connection
bool connected;
siem_integration_test_connection(SIEM_PLATFORM_SPLUNK, &connected);
if (connected) {
    printf("Splunk is connected and ready\n");
}
```

### Health Monitoring

```c
// Get health status
SIEMHealthStatus health;
siem_integration_get_health_status(&health);

printf("Module health: %s\n", health.healthy ? "HEALTHY" : "UNHEALTHY");
printf("Active platforms: %d/%d\n", health.active_platforms, health.total_platforms);

// Enable health monitoring
siem_integration_enable_health_monitoring(true);
siem_integration_set_health_check_interval(30);  // Check every 30 seconds
```

### Statistics and Monitoring

```c
// Get processing statistics
SIEMStatistics stats;
siem_integration_get_statistics(&stats);

printf("Events received: %llu\n", stats.events_received);
printf("Events normalized: %llu\n", stats.events_normalized);
printf("Events forwarded: %llu\n", stats.events_forwarded);
printf("Events failed: %llu\n", stats.events_failed);
printf("Active connections: %u\n", stats.active_connections);
printf("Average processing time: %.2f ms\n", stats.average_processing_time_ms);

// Reset statistics
siem_integration_reset_statistics();
```

## API Reference

### Module Lifecycle Functions

#### `siem_integration_module_init()`
Initialize the SIEM integration module.

**Returns:** 0 on success, -1 on failure

#### `siem_integration_module_start()`
Start the SIEM integration module and background threads.

**Returns:** 0 on success, -1 on failure

#### `siem_integration_module_stop()`
Stop the SIEM integration module and disconnect from all platforms.

**Returns:** 0 on success, -1 on failure

#### `siem_integration_module_cleanup()`
Clean up module resources and free memory.

**Returns:** 0 on success, -1 on failure

### Configuration Functions

#### `siem_integration_set_config(const SIEMModuleConfig* config)`
Set module configuration.

**Parameters:**
- `config`: Pointer to module configuration structure

**Returns:** 0 on success, -1 on failure

#### `siem_integration_get_config(SIEMModuleConfig* config)`
Get current module configuration.

**Parameters:**
- `config`: Pointer to configuration structure to populate

**Returns:** 0 on success, -1 on failure

### Event Processing Functions

#### `siem_integration_process_event(const NormalizedEvent* event)`
Process a normalized event synchronously.

**Parameters:**
- `event`: Pointer to normalized event structure

**Returns:** 0 on success, -1 on failure

#### `siem_integration_process_event_async(const NormalizedEvent* event)`
Process a normalized event asynchronously.

**Parameters:**
- `event`: Pointer to normalized event structure

**Returns:** 0 on success, -1 on failure

#### `siem_integration_normalize_event(const char* raw_event, int raw_event_len, NormalizedEvent* normalized)`
Normalize a raw event to standard format.

**Parameters:**
- `raw_event`: Raw event data
- `raw_event_len`: Length of raw event data
- `normalized`: Pointer to normalized event structure

**Returns:** 0 on success, -1 on failure

### Connection Management Functions

#### `siem_integration_connect_siem_platform(SIEMPlatformType platform)`
Connect to a specific SIEM platform.

**Parameters:**
- `platform`: Platform type (SIEM_PLATFORM_SPLUNK, etc.)

**Returns:** 0 on success, -1 on failure

#### `siem_integration_disconnect_siem_platform(SIEMPlatformType platform)`
Disconnect from a specific SIEM platform.

**Parameters:**
- `platform`: Platform type

**Returns:** 0 on success, -1 on failure

### Statistics and Monitoring Functions

#### `siem_integration_get_statistics(SIEMStatistics* stats)`
Get module statistics.

**Parameters:**
- `stats`: Pointer to statistics structure

**Returns:** 0 on success, -1 on failure

#### `siem_integration_get_health_status(SIEMHealthStatus* health)`
Get module health status.

**Parameters:**
- `health`: Pointer to health status structure

**Returns:** 0 on success, -1 on failure

## Development

### Building and Testing

```bash
# Build release version
make release

# Build debug version
make debug

# Run tests
make test

# Run with memory checking
make memory-check

# Run with coverage analysis
make coverage
```

### Code Quality

```bash
# Run linting
make lint

# Format code
make format
```

### Sample Plugins

```bash
# Generate sample plugins
make samples
```

This creates:
- `sample_splunk_plugin.c` - Basic Splunk integration example
- `sample_elastic_plugin.c` - Basic Elastic Security example
- `sample_qradar_plugin.c` - Basic QRadar example

## Performance Tuning

### Event Queue Configuration
```c
// For high-volume environments
config.event_queue_size = 50000;  // Increase queue size
config.max_events_per_second = 10000;  // Increase throughput
config.enable_event_batching = true;  // Enable batching
config.batch_size = 500;  // Larger batches for efficiency
```

### Connection Optimization
```c
// For stable, high-bandwidth connections
config.connection_timeout = 60;  // Longer timeout
config.read_timeout = 120;  // Longer read timeout
config.max_retries = 5;  // More retries
config.reconnect_interval = 30;  // Faster reconnection
```

### Memory Management
```c
// For memory-constrained environments
config.enable_compression = true;  // Enable event compression
config.batch_size = 50;  // Smaller batches
```

## Troubleshooting

### Connection Issues

1. **Verify network connectivity:**
   ```bash
   telnet splunk.example.com 8088
   ```

2. **Check SSL certificates:**
   ```bash
   openssl s_client -connect elastic.example.com:9200
   ```

3. **Validate credentials:**
   - Ensure API keys are correct
   - Check user permissions
   - Verify SSL/TLS settings

### Performance Issues

1. **Monitor event queue:**
   ```c
   int queue_size = siem_integration_get_event_queue_size();
   printf("Queue size: %d\n", queue_size);
   ```

2. **Check connection status:**
   ```c
   SIEMHealthStatus health;
   siem_integration_get_health_status(&health);
   ```

3. **Review statistics:**
   ```c
   SIEMStatistics stats;
   siem_integration_get_statistics(&stats);
   ```

### Common Error Codes

- **-1**: Invalid parameters or module not initialized
- **-2**: Connection timeout
- **-3**: Authentication failure
- **-4**: Event queue full
- **-5**: Invalid event format

## Security Considerations

### Data Protection
- All connections support SSL/TLS encryption
- API keys are stored securely
- Event data is validated before transmission

### Authentication
- Support for API keys, usernames/passwords
- Certificate-based authentication
- Secure credential storage

### Network Security
- Configurable certificate verification
- Connection timeouts to prevent hanging
- Automatic reconnection with backoff

## License

This module is part of the AutoAgent project. See the main project license for details.

## Support

For issues and feature requests, please refer to the main AutoAgent project repository.

## Changelog

### Version 1.0.0 (2025-11-29)
- Initial release
- Support for Splunk, Elastic Security, and QRadar
- Event normalization and forwarding
- Health monitoring and statistics
- Comprehensive test suite
- Performance optimization
