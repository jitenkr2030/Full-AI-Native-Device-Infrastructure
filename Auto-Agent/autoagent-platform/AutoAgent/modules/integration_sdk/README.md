# Integration SDK Module - Week 3 Implementation

The Integration SDK Module is **Week 3** of the AutoAgent enterprise automation platform, providing a comprehensive framework for dynamic plugin loading, registration, lifecycle management, and event-driven communication between plugins.

## Overview

This module enables AutoAgent to function as a sophisticated plugin platform with:

1. **Dynamic Plugin Loading** - Load and unload plugins at runtime with safety checks
2. **Plugin Registration & Lifecycle Management** - Complete plugin lifecycle from load to unload
3. **Event System for Plugin Communication** - Asynchronous event-driven communication
4. **Comprehensive API for Plugin Development** - Full SDK for plugin developers

## Architecture

### Core Components

```
integration_sdk_module/
├── include/
│   └── integration_sdk_module.h     # Main API definitions
├── src/
│   └── integration_sdk_module.c     # Core implementation
├── data/                            # Runtime data storage
├── tests/
│   └── test_integration_sdk.c       # Comprehensive test suite
├── examples/
│   └── sample_plugin.c              # Sample plugin template
└── Makefile                         # Build configuration
```

### Key Features

- **Multi-threaded Architecture** with dedicated background threads for event processing
- **Plugin Discovery & Auto-loading** with configurable directories
- **Event Queue Management** with configurable limits and priorities
- **Plugin Statistics & Monitoring** with health checks and performance metrics
- **Configuration Persistence** with automatic save/restore
- **Resource Management** with memory tracking and cleanup

## API Reference

### Module Lifecycle

```c
// Initialize the module
int integration_sdk_module_init(void);

// Start the module (loads plugins, starts threads)
int integration_sdk_module_start(void);

// Stop the module (stops plugins, stops threads)
int integration_sdk_module_stop(void);

// Cleanup resources
int integration_sdk_module_cleanup(void);

// Get module state
int integration_sdk_module_get_state(ModuleState* state);

// Get module version
int integration_sdk_module_get_version(char* version, size_t version_size);
```

### Plugin Management

```c
// Load a plugin from file path
int integration_sdk_load_plugin(const char* plugin_path, PluginLoadResult* result);

// Unload a plugin by name
int integration_sdk_unload_plugin(const char* plugin_name);

// Start a plugin
int integration_sdk_start_plugin(const char* plugin_name);

// Stop a plugin
int integration_sdk_stop_plugin(const char* plugin_name);

// Restart a plugin
int integration_sdk_restart_plugin(const char* plugin_name);

// Get plugin information
int integration_sdk_get_plugin_info(const char* plugin_name, PluginRegistration* info);

// List all loaded plugins
int integration_sdk_list_plugins(PluginRegistration* plugins, int* count);

// Enable/disable a plugin
int integration_sdk_enable_plugin(const char* plugin_name);
int integration_sdk_disable_plugin(const char* plugin_name);

// Set plugin priority
int integration_sdk_set_plugin_priority(const char* plugin_name, PluginPriority priority);

// Check if plugin is loaded
int integration_sdk_is_plugin_loaded(const char* plugin_name);

// Get plugin count
int integration_sdk_get_plugin_count(void);
```

### Plugin Registration (for plugin developers)

```c
// Register a plugin with the SDK
int integration_sdk_register_plugin(PluginRegistration* registration);

// Unregister a plugin
int integration_sdk_unregister_plugin(const char* plugin_name);

// Get plugin handle
int integration_sdk_get_plugin_handle(const char* plugin_name, void** handle);
```

### Event System

```c
// Subscribe to events
int integration_sdk_subscribe_event(const char* plugin_name, EventType event_type,
                                   PluginHandleEventFunc callback, void* user_data);

// Unsubscribe from events
int integration_sdk_unsubscribe_event(const char* plugin_name, EventType event_type);

// Publish events (synchronous)
int integration_sdk_publish_event(EventType event_type, const char* source_plugin,
                                 void* data, size_t data_size);

// Publish events (asynchronous)
int integration_sdk_publish_event_async(EventType event_type, const char* source_plugin,
                                       void* data, size_t data_size);

// Get event history
int integration_sdk_get_event_history(PluginEvent* events, int* count);

// Wait for specific event
int integration_sdk_wait_for_event(EventType event_type, int timeout_ms, PluginEvent* event);

// Create unique event ID
int integration_sdk_create_event_id(char* event_id, size_t event_id_size);
```

### Configuration Management

```c
// Save plugin configuration
int integration_sdk_save_plugin_config(const char* plugin_name, const char* config_data, size_t config_size);

// Load plugin configuration
int integration_sdk_load_plugin_config(const char* plugin_name, char* config_data, size_t* config_size);

// Get plugin configuration
int integration_sdk_get_plugin_config(const char* plugin_name, PluginConfig* config);

// Get SDK configuration
int integration_sdk_get_sdk_config(SDKConfig* config);

// Set SDK configuration
int integration_sdk_set_sdk_config(const SDKConfig* config);
```

### Statistics & Monitoring

```c
// Get plugin statistics
int integration_sdk_get_plugin_statistics(const char* plugin_name, PluginStatistics* stats);

// Get SDK statistics
int integration_sdk_get_sdk_statistics(SDKStatistics* stats);

// Reset plugin statistics
int integration_sdk_reset_plugin_statistics(const char* plugin_name);

// Get plugin memory usage
int integration_sdk_get_plugin_memory_usage(const char* plugin_name);

// Check plugin health
int integration_sdk_check_plugin_health(const char* plugin_name);
```

### Discovery & Auto-loading

```c
// Discover plugins in directory
int integration_sdk_discover_plugins(const char* directory, PluginRegistration* plugins, int* count);

// Auto-load plugins from default directory
int integration_sdk_auto_load_plugins(void);

// Auto-load plugins from specific directory
int integration_sdk_auto_load_from_directory(const char* directory);

// Validate plugin file
int integration_sdk_validate_plugin(const char* plugin_path);
```

### Resource Management

```c
// Reload plugin
int integration_sdk_reload_plugin(const char* plugin_name);

// Get event queue size
int integration_sdk_get_event_queue_size(void);

// Clear event queue
int integration_sdk_clear_event_queue(void);

// Set max events per second
int integration_sdk_set_max_events_per_second(int max_events);
```

### Logging & Debugging

```c
// Enable/disable plugin logging
int integration_sdk_enable_plugin_logging(const char* plugin_name);
int integration_sdk_disable_plugin_logging(const char* plugin_name);

// Get plugin logs
int integration_sdk_get_plugin_logs(const char* plugin_name, char* logs, size_t* log_size);

// Set SDK log level
int integration_sdk_set_log_level(int level);

// Get error message
char* integration_sdk_get_error_message(void);
```

## Plugin Development

### Required Plugin Functions

Every plugin must implement the following functions:

```c
// Plugin initialization - called when plugin is loaded
void* plugin_init(void);

// Plugin start - called when plugin should start processing
int plugin_start(void* instance);

// Plugin stop - called when plugin should stop processing
int plugin_stop(void* instance);

// Plugin cleanup - called when plugin is being unloaded
void plugin_cleanup(void* instance);

// Plugin event handler - called when plugin receives events
int plugin_handle_event(void* instance, int event_type, void* data);

// Plugin information functions
const char* plugin_get_name(void* instance);
const char* plugin_get_version(void* instance);
const char* plugin_get_description(void* instance);
```

### Sample Plugin Implementation

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Plugin instance structure
typedef struct {
    char name[128];
    char version[64];
    int running;
} PluginInstance;

// Plugin initialization
void* plugin_init() {
    PluginInstance* instance = malloc(sizeof(PluginInstance));
    if (!instance) return NULL;
    
    strcpy(instance->name, "MyPlugin");
    strcpy(instance->version, "1.0.0");
    instance->running = 0;
    
    return instance;
}

// Plugin start
int plugin_start(void* instance) {
    if (!instance) return -1;
    
    PluginInstance* plugin = (PluginInstance*)instance;
    plugin->running = 1;
    
    printf("MyPlugin: Started successfully\n");
    return 0;
}

// Plugin stop
int plugin_stop(void* instance) {
    if (!instance) return -1;
    
    PluginInstance* plugin = (PluginInstance*)instance;
    plugin->running = 0;
    
    printf("MyPlugin: Stopped successfully\n");
    return 0;
}

// Plugin cleanup
void plugin_cleanup(void* instance) {
    if (instance) {
        free(instance);
        printf("MyPlugin: Cleaned up\n");
    }
}

// Plugin event handler
int plugin_handle_event(void* instance, int event_type, void* data) {
    printf("MyPlugin: Received event type %d\n", event_type);
    return 0;
}

// Plugin information functions
const char* plugin_get_name(void* instance) {
    return instance ? ((PluginInstance*)instance)->name : "Unknown";
}

const char* plugin_get_version(void* instance) {
    return instance ? ((PluginInstance*)instance)->version : "0.0.0";
}

const char* plugin_get_description(void* instance) {
    return "My custom plugin for AutoAgent";
}
```

### Building a Plugin

```bash
# Compile plugin as shared library
gcc -shared -fPIC -o my_plugin.so my_plugin.c

# Load plugin using SDK
PluginLoadResult result;
integration_sdk_load_plugin("./my_plugin.so", &result);

if (result.success) {
    printf("Plugin loaded successfully: %s\n", result.plugin->name);
}
```

## Event Types

The SDK supports the following event types:

- `EVENT_PLUGIN_LOADED` - Triggered when a plugin is loaded
- `EVENT_PLUGIN_UNLOADED` - Triggered when a plugin is unloaded
- `EVENT_PLUGIN_ERROR` - Triggered when a plugin encounters an error
- `EVENT_DATA_RECEIVED` - Generic data event
- `EVENT_TIMER_EXPIRED` - Timer-related events
- `EVENT_CUSTOM` - Custom events defined by plugins

## Plugin States

Plugins can be in the following states:

- `PLUGIN_STATE_UNLOADED` - Plugin is not loaded
- `PLUGIN_STATE_LOADING` - Plugin is being loaded
- `PLUGIN_STATE_LOADED` - Plugin is loaded but not started
- `PLUGIN_STATE_INITIALIZING` - Plugin is initializing
- `PLUGIN_STATE_RUNNING` - Plugin is running and processing
- `PLUGIN_STATE_STOPPING` - Plugin is being stopped
- `PLUGIN_STATE_STOPPED` - Plugin is stopped
- `PLUGIN_STATE_ERROR` - Plugin is in error state

## Configuration

### SDK Configuration Structure

```c
typedef struct {
    int max_plugins;                    // Maximum number of plugins
    int max_events_per_second;          // Event rate limiting
    int auto_load_enabled;              // Enable auto-loading
    int event_logging_enabled;          // Enable event logging
    char plugin_directory[512];         // Plugin search directory
    char config_directory[512];         // Configuration directory
} SDKConfig;
```

### Default Configuration

```c
SDKConfig default_config = {
    .max_plugins = 100,
    .max_events_per_second = 1000,
    .auto_load_enabled = 1,
    .event_logging_enabled = 1,
    .plugin_directory = "./plugins",
    .config_directory = "./plugin_configs"
};
```

## Statistics

### Plugin Statistics

```c
typedef struct {
    unsigned long events_processed;     // Number of events processed
    unsigned long events_failed;        // Number of failed events
    unsigned long memory_usage;         // Memory usage in bytes
    unsigned long runtime_ms;           // Runtime in milliseconds
    int error_count;                    // Number of errors
    time_t last_error_time;             // Time of last error
} PluginStatistics;
```

### SDK Statistics

```c
typedef struct {
    unsigned int total_plugins_loaded;  // Total plugins loaded since start
    unsigned int active_plugins;        // Currently active plugins
    unsigned int total_events_processed; // Total events processed
    unsigned long sdk_runtime_ms;       // SDK runtime in milliseconds
    int memory_usage_kb;                // SDK memory usage in KB
} SDKStatistics;
```

## Threading Model

The Integration SDK uses multiple background threads:

1. **Event Processor Thread** - Processes events from the queue and distributes them to subscribed plugins
2. **Plugin Monitor Thread** - Monitors plugin health and attempts to restart failed plugins
3. **Auto-save Thread** - Periodically saves plugin configurations to disk

All threads are properly synchronized using mutexes and are cleanly shutdown when the module stops.

## Error Handling

The SDK provides comprehensive error handling:

- Plugin loading failures are caught and reported
- Plugin runtime errors trigger recovery mechanisms
- Event queue overflow is handled gracefully
- Memory allocation failures are managed safely
- Thread synchronization issues are prevented

## Memory Management

The SDK includes automatic memory management:

- Plugin instances are properly allocated and freed
- Event data is automatically cleaned up after processing
- Configuration data is managed with proper bounds checking
- Plugin handles are properly managed and closed
- Memory leaks are prevented through proper cleanup

## Security Considerations

- Plugin validation prevents loading of malicious code
- Function pointer validation ensures required functions exist
- Memory bounds checking prevents buffer overflows
- Input sanitization for plugin names and paths
- Safe string operations with bounds checking

## Build System

### Building the Module

```bash
# Build module and tests
make

# Build debug version
make debug

# Build release version
make release

# Run tests
make run-test

# Clean build artifacts
make clean
```

### Building a Sample Plugin

```bash
# Generate sample plugin template
make sample-plugin

# Build sample plugin
make build-sample
```

### Additional Targets

```bash
# Install system-wide
make install

# Run memory leak check (requires valgrind)
make check-memory

# Run static analysis (requires cppcheck)
make check-static

# Format code (requires clang-format)
make format

# Build documentation (requires doxygen)
make docs
```

## Testing

The module includes comprehensive test coverage:

- Module initialization and lifecycle
- Plugin loading and unloading
- Event system functionality
- Configuration management
- Resource management
- Error handling scenarios
- Threading behavior

Run tests with:
```bash
make run-test
```

## Usage Examples

### Basic Plugin Loading

```c
// Initialize SDK
integration_sdk_module_init();
integration_sdk_module_start();

// Load a plugin
PluginLoadResult result;
int status = integration_sdk_load_plugin("./my_plugin.so", &result);

if (status == 0 && result.success) {
    printf("Loaded plugin: %s v%s\n", result.plugin->name, result.plugin->version);
    
    // Plugin is automatically started if auto_start is enabled
    // Manual start if needed:
    // integration_sdk_start_plugin(result.plugin->name);
}

// Clean up
integration_sdk_module_stop();
integration_sdk_module_cleanup();
```

### Event Publishing and Subscription

```c
// Subscribe to events
integration_sdk_subscribe_event("my_plugin", EVENT_CUSTOM, my_event_handler, user_data);

// Publish event
char event_data[] = "Hello, Plugin!";
integration_sdk_publish_event(EVENT_CUSTOM, "publisher", event_data, strlen(event_data));

// Or asynchronously
integration_sdk_publish_event_async(EVENT_CUSTOM, "publisher", event_data, strlen(event_data));
```

### Plugin Management

```c
// List all plugins
PluginRegistration plugins[MAX_PLUGINS];
int count = MAX_PLUGINS;
integration_sdk_list_plugins(plugins, &count);

for (int i = 0; i < count; i++) {
    printf("Plugin: %s v%s - State: %d\n", 
           plugins[i].name, plugins[i].version, plugins[i].state);
}

// Get plugin statistics
PluginStatistics stats;
integration_sdk_get_plugin_statistics("my_plugin", &stats);
printf("Events processed: %lu\n", stats.events_processed);
```

## Troubleshooting

### Common Issues

1. **Plugin won't load**: Check that the plugin implements all required functions
2. **Segmentation fault**: Ensure plugin instance is properly initialized
3. **Event not received**: Verify plugin is subscribed to the event type
4. **High memory usage**: Check for memory leaks in plugin code
5. **Plugin state errors**: Monitor plugin health and check error logs

### Debug Logging

Enable detailed logging:
```c
integration_sdk_set_log_level(3); // High verbosity

// Enable plugin-specific logging
integration_sdk_enable_plugin_logging("my_plugin");
```

### Memory Debugging

Run with valgrind:
```bash
make check-memory
```

## Performance

The Integration SDK is designed for high performance:

- Multi-threaded event processing
- Lock-free queue operations where possible
- Efficient plugin lifecycle management
- Minimal memory overhead
- Configurable rate limiting

### Performance Tips

1. Use asynchronous event publishing for high-frequency events
2. Implement efficient event handlers in plugins
3. Use appropriate plugin priorities for critical functionality
4. Monitor plugin statistics for performance optimization
5. Configure appropriate event queue sizes

## Future Enhancements

Planned features for future versions:

- Plugin hot-swapping without restarting SDK
- Distributed plugin communication across multiple AutoAgent instances
- Plugin dependency management
- Plugin marketplace integration
- Advanced plugin security sandboxing
- Plugin performance profiling tools

## License

Copyright 2006 - 2025 AutoAgent Development Team

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.

See the License for the specific language governing permissions and
limitations under the License.