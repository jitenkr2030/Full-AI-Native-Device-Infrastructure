#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include "../../../modules/ai_smart/include/ai_smart_module.h"

// Test function declarations
void test_initialization(void);
void test_predictive_analytics(void);
void test_incident_detection(void);
void test_self_healing(void);
void test_data_collection(void);
void test_statistics_and_reporting(void);
void test_configuration(void);

// Helper functions
void print_separator(const char* title);
void print_result(const char* test_name, int result);
void print_prediction(const Prediction* pred);
void print_anomaly(const Anomaly* anomaly);
void print_action(const HealingAction* action);

int main() {
    printf("AI Smart Module Test Suite\n");
    printf("==========================\n\n");
    
    // Initialize the module
    if (ai_smart_init() != 0) {
        printf("ERROR: Failed to initialize AI Smart module\n");
        return 1;
    }
    
    printf("AI Smart module initialized successfully\n\n");
    
    // Run tests
    test_initialization();
    test_data_collection();
    test_predictive_analytics();
    test_incident_detection();
    test_self_healing();
    test_statistics_and_reporting();
    test_configuration();
    
    // Cleanup
    if (ai_smart_cleanup() != 0) {
        printf("ERROR: Failed to cleanup AI Smart module\n");
        return 1;
    }
    
    printf("\nAll tests completed!\n");
    return 0;
}

void print_separator(const char* title) {
    printf("\n--- %s ---\n", title);
}

void print_result(const char* test_name, int result) {
    printf("[%s] %s: %s\n", result == 0 ? "PASS" : "FAIL", test_name, 
           result == 0 ? "SUCCESS" : "FAILED");
}

void print_prediction(const Prediction* pred) {
    printf("  Prediction ID: %u\n", pred->id);
    printf("  Type: %d\n", pred->type);
    printf("  Device ID: %u\n", pred->device_id);
    printf("  Confidence: %.2f%%\n", pred->confidence * 100);
    printf("  Description: %s\n", pred->description);
    printf("  Recommendations: %s\n", pred->recommendations);
}

void print_anomaly(const Anomaly* anomaly) {
    printf("  Anomaly ID: %u\n", anomaly->id);
    printf("  Metric: %s\n", anomaly->metric_name);
    printf("  Value: %.2f\n", anomaly->value);
    printf("  Anomaly Score: %.2f\n", anomaly->anomaly_score);
    printf("  Context: %s\n", anomaly->context);
}

void print_action(const HealingAction* action) {
    printf("  Action ID: %u\n", action->id);
    printf("  Type: %d\n", action->type);
    printf("  Description: %s\n", action->description);
    printf("  Status: %d\n", action->status);
    printf("  Result: %s\n", action->result_message);
}

void test_initialization(void) {
    print_separator("Initialization Tests");
    
    // Test re-initialization
    int result = ai_smart_init();
    print_result("Re-initialization", result);
    
    // Test module interface
    result = ai_smart_module_init();
    print_result("Module interface init", result);
}

void test_data_collection(void) {
    print_separator("Data Collection Tests");
    
    // Test drive data
    DriveSMARTData drive_data = {
        .device_id = 0,
        .reads_total = 1000000,
        .writes_total = 500000,
        .read_errors = 10,
        .write_errors = 5,
        .reallocated_sectors = 25,
        .temperature = 42
    };
    clock_gettime(CLOCK_REALTIME, &drive_data.timestamp);
    
    int result = ai_smart_add_drive_data(&drive_data);
    print_result("Add drive data", result);
    
    // Test thermal data
    ThermalData thermal_data = {
        .sensor_id = 0,
        .cpu_temp = 45.5,
        .gpu_temp = 55.2,
        .chipset_temp = 38.0,
        .ambient_temp = 25.0,
        .fan_rpm = 2500
    };
    clock_gettime(CLOCK_REALTIME, &thermal_data.timestamp);
    
    result = ai_smart_add_thermal_data(&thermal_data);
    print_result("Add thermal data", result);
    
    // Test network data
    NetworkData network_data = {
        .interface_id = 0,
        .latency_ms = 25.3,
        .jitter_ms = 2.1,
        .packet_loss_percent = 0.1,
        .bytes_sent = 1000000,
        .bytes_received = 2000000,
        .connection_status = 1
    };
    clock_gettime(CLOCK_REALTIME, &network_data.timestamp);
    
    result = ai_smart_add_network_data(&network_data);
    print_result("Add network data", result);
    
    // Test memory data
    MemoryData memory_data = {
        .total_memory = 16777216, // 16GB in KB
        .used_memory = 8388608, // 8GB in KB
        .free_memory = 4194304, // 4GB in KB
        .cache_memory = 4194304 // 4GB in KB
    };
    clock_gettime(CLOCK_REALTIME, &memory_data.timestamp);
    
    result = ai_smart_add_memory_data(&memory_data);
    print_result("Add memory data", result);
    
    // Test CPU data
    CPUData cpu_data = {
        .cpu_usage_percent = 35.7,
        .num_cores = 8,
        .load_average_1m = 1.2,
        .load_average_5m = 1.5,
        .load_average_15m = 1.8
    };
    clock_gettime(CLOCK_REALTIME, &cpu_data.timestamp);
    
    result = ai_smart_add_cpu_data(&cpu_data);
    print_result("Add CPU data", result);
}

void test_predictive_analytics(void) {
    print_separator("Predictive Analytics Tests");
    
    // Test drive failure prediction
    Prediction prediction;
    int result = ai_smart_predict_drive_failure(0, &prediction);
    print_result("Drive failure prediction", result);
    if (result == 0) {
        printf("Drive failure prediction generated:\n");
        print_prediction(&prediction);
    }
    
    // Test thermal issue prediction
    result = ai_smart_predict_thermal_issue(0, &prediction);
    print_result("Thermal issue prediction", result);
    if (result == 0) {
        printf("Thermal issue prediction generated:\n");
        print_prediction(&prediction);
    }
    
    // Test network down prediction
    result = ai_smart_predict_network_down(0, &prediction);
    print_result("Network down prediction", result);
    if (result == 0) {
        printf("Network down prediction generated:\n");
        print_prediction(&prediction);
    }
    
    // Test memory leak prediction
    result = ai_smart_predict_memory_leak(1234, &prediction);
    print_result("Memory leak prediction", result);
    if (result == 0) {
        printf("Memory leak prediction generated:\n");
        print_prediction(&prediction);
    }
    
    // Test CPU spike prediction
    result = ai_smart_predict_cpu_spike(0, &prediction);
    print_result("CPU spike prediction", result);
    if (result == 0) {
        printf("CPU spike prediction generated:\n");
        print_prediction(&prediction);
    }
}

void test_incident_detection(void) {
    print_separator("Incident Detection Tests");
    
    // Test CPU anomaly detection
    Anomaly anomaly;
    int result = ai_smart_detect_cpu_anomaly(95.5, &anomaly);
    print_result("CPU anomaly detection", result);
    if (result == 0) {
        printf("CPU anomaly detected:\n");
        print_anomaly(&anomaly);
    }
    
    // Test login anomaly detection
    LoginData login_data = {
        .username = "testuser",
        .source_ip = "192.168.1.100",
        .success = 1
    };
    time_t current_time = time(NULL);
    login_data.login_time = *(struct timespec*)&current_time;
    
    result = ai_smart_detect_login_anomaly(&login_data, &anomaly);
    print_result("Login anomaly detection", result);
    if (result == 0) {
        printf("Login anomaly detected:\n");
        print_anomaly(&anomaly);
    }
    
    // Test malware behavior detection
    ProcessData process_data = {
        .pid = 5678,
        .process_name = "suspicious_process",
        .cpu_time = 1000000,
        .memory_usage = 2000000000, // 2GB
        .network_connections = 75,
        .file_descriptors = 1200
    };
    clock_gettime(CLOCK_REALTIME, &process_data.timestamp);
    
    result = ai_smart_detect_malware_behavior(&process_data, &anomaly);
    print_result("Malware behavior detection", result);
    if (result == 0) {
        printf("Malware behavior detected:\n");
        print_anomaly(&anomaly);
    }
    
    // Test network anomaly detection
    NetworkData network_data = {
        .interface_id = 0,
        .latency_ms = 150.0, // High latency
        .jitter_ms = 10.0,
        .packet_loss_percent = 8.0, // High packet loss
        .connection_status = 1
    };
    clock_gettime(CLOCK_REALTIME, &network_data.timestamp);
    
    result = ai_smart_detect_network_anomaly(&network_data, &anomaly);
    print_result("Network anomaly detection", result);
    if (result == 0) {
        printf("Network anomaly detected:\n");
        print_anomaly(&anomaly);
    }
}

void test_self_healing(void) {
    print_separator("Self-Healing Tests");
    
    // Test action creation
    HealingAction action;
    int result = ai_smart_create_action(ACTION_RESTART_SERVICE, 1234, &action);
    print_result("Create restart service action", result);
    if (result == 0) {
        printf("Action created:\n");
        print_action(&action);
        
        // Test action execution
        result = ai_smart_execute_action(action.id);
        print_result("Execute restart service action", result);
        if (result == 0) {
            // Get updated action status
            HealingAction updated_action;
            ai_smart_get_action_by_id(action.id, &updated_action);
            printf("Action after execution:\n");
            print_action(&updated_action);
        }
    }
    
    // Test other action types
    result = ai_smart_create_action(ACTION_CLEAR_TEMP, 1234, &action);
    print_result("Create clear temp action", result);
    
    result = ai_smart_create_action(ACTION_REPAIR_NETWORK, 0, &action);
    print_result("Create network repair action", result);
    
    result = ai_smart_create_action(ACTION_SEND_ALERT, 0, &action);
    print_result("Create alert action", result);
    
    // Test auto-healing
    result = ai_smart_auto_heal_critical_issue(100);
    print_result("Auto-heal critical issue", result);
}

void test_statistics_and_reporting(void) {
    print_separator("Statistics and Reporting Tests");
    
    // Test statistics retrieval
    unsigned long total_predictions, total_anomalies, total_actions, successful_actions;
    int result = ai_smart_get_statistics(&total_predictions, &total_anomalies, 
                                        &total_actions, &successful_actions);
    print_result("Get statistics", result);
    if (result == 0) {
        printf("Statistics:\n");
        printf("  Total predictions: %lu\n", total_predictions);
        printf("  Total anomalies: %lu\n", total_anomalies);
        printf("  Total actions: %lu\n", total_actions);
        printf("  Successful actions: %lu\n", successful_actions);
    }
    
    // Test query functions
    Prediction predictions[10];
    int count = ai_smart_get_active_predictions(10, predictions);
    printf("Active predictions: %d\n", count);
    
    Anomaly anomalies[10];
    count = ai_smart_get_recent_anomalies(10, anomalies);
    printf("Recent anomalies: %d\n", count);
    
    HealingAction actions[10];
    count = ai_smart_get_pending_actions(10, actions);
    printf("Pending actions: %d\n", count);
    
    // Test report generation
    char report_buffer[2048];
    int report_length = ai_smart_generate_report(report_buffer, sizeof(report_buffer));
    print_result("Generate report", report_length > 0 ? 0 : -1);
    if (report_length > 0) {
        printf("Report:\n%s\n", report_buffer);
    }
}

void test_configuration(void) {
    print_separator("Configuration Tests");
    
    // Test configuration setting
    int result = ai_smart_set_prediction_interval(600); // 10 minutes
    print_result("Set prediction interval", result);
    
    result = ai_smart_set_detection_sensitivity(2.5); // 2.5-sigma
    print_result("Set detection sensitivity", result);
    
    result = ai_smart_set_auto_healing(0); // Disable
    print_result("Disable auto healing", result);
    
    result = ai_smart_set_confidence_threshold(80); // 80%
    print_result("Set confidence threshold", result);
    
    // Re-enable auto healing
    result = ai_smart_set_auto_healing(1);
    print_result("Re-enable auto healing", result);
}