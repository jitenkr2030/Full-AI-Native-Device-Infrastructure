#ifndef AI_SMART_MODULE_H
#define AI_SMART_MODULE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <curl/curl.h>

// Module configuration
#define AI_SMART_MAX_DEVICES 256
#define AI_SMART_MAX_PREDICTIONS 512
#define AI_SMART_MAX_ANOMALIES 1024
#define AI_SMART_MAX_ACTIONS 64
#define AI_SMART_HISTORY_SIZE 10000

// Machine learning model types
typedef enum {
    ML_LINEAR_REGRESSION,
    ML_LOGISTIC_REGRESSION,
    ML_NEURAL_NETWORK,
    ML_DECISION_TREE,
    ML_RANDOM_FOREST,
    ML_SVM,
    ML_ANOMALY_DETECTION
} MLModelType;

// Prediction types
typedef enum {
    PRED_DRIVE_FAILURE,
    PRED_THERMAL_ISSUE,
    PRED_NETWORK_DOWN,
    PRED_MEMORY_LEAK,
    PRED_CPU_SPIKE,
    PRED_LOGIN_ANOMALY,
    PRED_MALWARE_BEHAVIOR,
    PRED_NETWORK_TRAFFIC_ANOMALY
} PredictionType;

// Incident severity levels
typedef enum {
    INCIDENT_LOW,
    INCIDENT_MEDIUM,
    INCIDENT_HIGH,
    INCIDENT_CRITICAL
} IncidentSeverity;

// Self-healing action types
typedef enum {
    ACTION_RESTART_SERVICE,
    ACTION_CLEAR_TEMP,
    ACTION_REPAIR_NETWORK,
    ACTION_APPLY_PATCH,
    ACTION_QUARANTINE_PROCESS,
    ACTION_RESTART_SYSTEM,
    ACTION_SEND_ALERT
} ActionType;

// Prediction structure
typedef struct {
    unsigned int id;
    PredictionType type;
    unsigned int device_id;
    double confidence;
    unsigned long predicted_time;
    unsigned long warning_time;
    char description[256];
    char recommendations[512];
    struct timespec timestamp;
    int is_active;
} Prediction;

// Anomaly detection result
typedef struct {
    unsigned int id;
    unsigned long timestamp;
    char metric_name[64];
    double value;
    double threshold_upper;
    double threshold_lower;
    double anomaly_score;
    char context[256];
    struct timespec detection_time;
} Anomaly;

// Self-healing action
typedef struct {
    unsigned int id;
    ActionType type;
    unsigned int target_id;
    char description[256];
    struct timespec created_time;
    struct timespec executed_time;
    int status; // 0=pending, 1=executing, 2=completed, 3=failed
    char result_message[256];
} HealingAction;

// Drive SMART data
typedef struct {
    unsigned int device_id;
    unsigned long reads_total;
    unsigned long writes_total;
    unsigned long read_errors;
    unsigned long write_errors;
    unsigned long reallocated_sectors;
    unsigned long pending_sectors;
    unsigned short temperature;
    unsigned short reallocated_sectors_raw;
    unsigned long power_on_hours;
    struct timespec timestamp;
} DriveSMARTData;

// Temperature sensor data
typedef struct {
    unsigned int sensor_id;
    double cpu_temp;
    double gpu_temp;
    double chipset_temp;
    double ambient_temp;
    double fan_rpm;
    struct timespec timestamp;
} ThermalData;

// Network connectivity data
typedef struct {
    unsigned int interface_id;
    double latency_ms;
    double jitter_ms;
    double packet_loss_percent;
    unsigned int bytes_sent;
    unsigned int bytes_received;
    int connection_status; // 0=down, 1=up
    struct timespec timestamp;
} NetworkData;

// Memory usage data
typedef struct {
    unsigned long total_memory;
    unsigned long used_memory;
    unsigned long free_memory;
    unsigned long shared_memory;
    unsigned long cache_memory;
    unsigned long buffers_memory;
    struct timespec timestamp;
} MemoryData;

// CPU usage data
typedef struct {
    double cpu_usage_percent;
    unsigned int num_cores;
    double load_average_1m;
    double load_average_5m;
    double load_average_15m;
    struct timespec timestamp;
} CPUData;

// Login security data
typedef struct {
    char username[64];
    char source_ip[16];
    int success;
    struct timespec login_time;
    char user_agent[256];
    char session_id[128];
} LoginData;

// Process behavior data
typedef struct {
    unsigned int pid;
    char process_name[128];
    unsigned long cpu_time;
    unsigned long memory_usage;
    unsigned int network_connections;
    unsigned int file_descriptors;
    char parent_process[128];
    struct timespec timestamp;
} ProcessData;

// Machine learning model structure
typedef struct {
    MLModelType type;
    void* model_data;
    int is_trained;
    struct timespec trained_time;
    double accuracy;
    char feature_names[512];
} MLModel;

// Main AI Smart module structure
typedef struct {
    int initialized;
    pthread_mutex_t mutex;
    pthread_t analytics_thread;
    pthread_t detection_thread;
    pthread_t healing_thread;
    
    // Data storage
    Prediction predictions[AI_SMART_MAX_PREDICTIONS];
    Anomaly anomalies[AI_SMART_MAX_ANOMALIES];
    HealingAction actions[AI_SMART_MAX_ACTIONS];
    
    // Data buffers
    DriveSMARTData drive_history[AI_SMART_HISTORY_SIZE];
    ThermalData thermal_history[AI_SMART_HISTORY_SIZE];
    NetworkData network_history[AI_SMART_HISTORY_SIZE];
    MemoryData memory_history[AI_SMART_HISTORY_SIZE];
    CPUData cpu_history[AI_SMART_HISTORY_SIZE];
    LoginData login_history[AI_SMART_HISTORY_SIZE];
    ProcessData process_history[AI_SMART_HISTORY_SIZE];
    
    // Buffer indices
    unsigned int drive_index;
    unsigned int thermal_index;
    unsigned int network_index;
    unsigned int memory_index;
    unsigned int cpu_index;
    unsigned int login_index;
    unsigned int process_index;
    
    // Counters
    unsigned int prediction_count;
    unsigned int anomaly_count;
    unsigned int action_count;
    
    // Models
    MLModel drive_failure_model;
    MLModel thermal_model;
    MLModel network_model;
    MLModel memory_leak_model;
    MLModel cpu_anomaly_model;
    MLModel login_anomaly_model;
    MLModel malware_detection_model;
    MLModel network_traffic_model;
    
    // Configuration
    int prediction_interval_seconds;
    int detection_sensitivity;
    int auto_healing_enabled;
    int min_confidence_threshold;
} AISmartModule;

// Function declarations
int ai_smart_init(void);
int ai_smart_cleanup(void);
int ai_smart_start(void);
int ai_smart_stop(void);

// Predictive analytics functions
int ai_smart_predict_drive_failure(unsigned int device_id, Prediction* prediction);
int ai_smart_predict_thermal_issue(unsigned int device_id, Prediction* prediction);
int ai_smart_predict_network_down(unsigned int interface_id, Prediction* prediction);
int ai_smart_predict_memory_leak(unsigned int process_id, Prediction* prediction);
int ai_smart_predict_cpu_spike(unsigned int core_id, Prediction* prediction);

// Incident detection functions
int ai_smart_detect_cpu_anomaly(double current_usage, Anomaly* anomaly);
int ai_smart_detect_login_anomaly(const LoginData* login, Anomaly* anomaly);
int ai_smart_detect_malware_behavior(const ProcessData* process, Anomaly* anomaly);
int ai_smart_detect_network_anomaly(const NetworkData* network, Anomaly* anomaly);

// Self-healing functions
int ai_smart_create_action(ActionType type, unsigned int target_id, HealingAction* action);
int ai_smart_execute_action(unsigned int action_id);
int ai_smart_auto_heal_critical_issue(unsigned int issue_id);

// Data collection functions
int ai_smart_add_drive_data(const DriveSMARTData* data);
int ai_smart_add_thermal_data(const ThermalData* data);
int ai_smart_add_network_data(const NetworkData* data);
int ai_smart_add_memory_data(const MemoryData* data);
int ai_smart_add_cpu_data(const CPUData* data);
int ai_smart_add_login_data(const LoginData* data);
int ai_smart_add_process_data(const ProcessData* data);

// Query functions
int ai_smart_get_active_predictions(unsigned int max_count, Prediction* predictions);
int ai_smart_get_recent_anomalies(unsigned int max_count, Anomaly* anomalies);
int ai_smart_get_pending_actions(unsigned int max_count, HealingAction* actions);
int ai_smart_get_prediction_by_id(unsigned int id, Prediction* prediction);
int ai_smart_get_anomaly_by_id(unsigned int id, Anomaly* anomaly);
int ai_smart_get_action_by_id(unsigned int id, HealingAction* action);

// Machine learning functions
int ai_smart_train_models(void);
int ai_smart_update_model(MLModelType type, void* new_data, size_t data_size);
int ai_smart_save_models(const char* filepath);
int ai_smart_load_models(const char* filepath);
double ai_smart_calculate_model_accuracy(MLModelType type);

// Statistics and reporting
int ai_smart_get_statistics(unsigned long* total_predictions, 
                           unsigned long* total_anomalies, 
                           unsigned long* total_actions,
                           unsigned long* successful_actions);
int ai_smart_generate_report(char* report_buffer, size_t buffer_size);

// Configuration management
int ai_smart_set_prediction_interval(unsigned int seconds);
int ai_smart_set_detection_sensitivity(unsigned int sensitivity);
int ai_smart_set_auto_healing(int enabled);
int ai_smart_set_confidence_threshold(unsigned int threshold);

#endif // AI_SMART_MODULE_H