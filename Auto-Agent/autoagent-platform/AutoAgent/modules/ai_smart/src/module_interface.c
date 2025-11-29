#include "../include/ai_smart_module.h"

// Module interface functions required by build system
int module_ai_smart_init(void) {
    return ai_smart_module_init();
}

int module_ai_smart_update_loop(void) {
    return ai_smart_module_update_loop();
}

// Additional module interface functions
int ai_smart_module_init(void) {
    return ai_smart_init();
}

int ai_smart_module_update_loop(void) {
    // This function would be called by the main monitoring loop
    // It can perform lightweight updates without starting separate threads
    
    // Collect current system data for analysis
    DriveSMARTData drive_data;
    ThermalData thermal_data;
    NetworkData network_data;
    MemoryData memory_data;
    CPUData cpu_data;
    
    // Mock data collection (in real implementation, this would read actual system data)
    memset(&drive_data, 0, sizeof(drive_data));
    drive_data.device_id = 0;
    drive_data.reallocated_sectors = 100;
    drive_data.temperature = 42;
    clock_gettime(CLOCK_REALTIME, &drive_data.timestamp);
    
    memset(&thermal_data, 0, sizeof(thermal_data));
    thermal_data.cpu_temp = 45.5;
    thermal_data.gpu_temp = 55.2;
    clock_gettime(CLOCK_REALTIME, &thermal_data.timestamp);
    
    memset(&network_data, 0, sizeof(network_data));
    network_data.interface_id = 0;
    network_data.latency_ms = 25.3;
    network_data.packet_loss_percent = 0.1;
    clock_gettime(CLOCK_REALTIME, &network_data.timestamp);
    
    memset(&memory_data, 0, sizeof(memory_data));
    memory_data.total_memory = 16777216; // 16GB in KB
    memory_data.used_memory = 8388608; // 8GB in KB
    clock_gettime(CLOCK_REALTIME, &memory_data.timestamp);
    
    memset(&cpu_data, 0, sizeof(cpu_data));
    cpu_data.cpu_usage_percent = 35.7;
    clock_gettime(CLOCK_REALTIME, &cpu_data.timestamp);
    
    // Add data to the system
    ai_smart_add_drive_data(&drive_data);
    ai_smart_add_thermal_data(&thermal_data);
    ai_smart_add_network_data(&network_data);
    ai_smart_add_memory_data(&memory_data);
    ai_smart_add_cpu_data(&cpu_data);
    
    // Check for anomalies
    Anomaly anomaly;
    if (ai_smart_detect_cpu_anomaly(cpu_data.cpu_usage_percent, &anomaly) == 0) {
        // Anomaly detected - could trigger alerts or actions
        ai_smart_create_action(ACTION_SEND_ALERT, 0, NULL);
    }
    
    return 0;
}

int ai_smart_module_start(void) {
    return ai_smart_start();
}

int ai_smart_module_stop(void) {
    return ai_smart_stop();
}

int ai_smart_module_cleanup(void) {
    return ai_smart_cleanup();
}