/*
AutoAgent AI Module
Advanced machine learning and automation engine
Version: 1.0.0
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <pthread.h>
#include "autoagent_defines.h"

// AI Model Structures
typedef struct {
    double weights[AI_MODEL_UPDATE_INTERVAL];
    double bias;
    int feature_count;
    double learning_rate;
    int is_trained;
} ANeuralNetwork;

typedef struct {
    double mean;
    double variance;
    double threshold;
    int sample_count;
} AnomalyDetector;

typedef struct {
    double cpu_samples[ANOMALY_DETECTION_SAMPLES];
    double memory_samples[ANOMALY_DETECTION_SAMPLES];
    double disk_samples[ANOMALY_DETECTION_SAMPLES];
    double network_samples[ANOMALY_DETECTION_SAMPLES];
    int sample_index;
    int sample_count;
} MetricHistory;

typedef struct {
    char rule_name[128];
    char condition[512];
    char action[256];
    int enabled;
    int trigger_count;
    time_t last_trigger;
    double confidence_threshold;
} AIRule;

// Global AI data
static ANeuralNetwork g_neural_network;
static AnomalyDetector g_anomaly_detectors[4]; // CPU, Memory, Disk, Network
static MetricHistory g_metric_history;
static AIRule g_ai_rules[100];
static int g_rule_count = 0;
static pthread_mutex_t g_ai_mutex = PTHREAD_MUTEX_INITIALIZER;

// AI Rule Engine
typedef struct {
    int (*evaluate_condition)(const char* condition, void* context);
    int (*execute_action)(const char* action, void* context);
    void* context;
} RuleEngine;

// Pattern Recognition Patterns
typedef struct {
    char pattern_name[64];
    double pattern_signature[10];
    int signature_length;
    double similarity_threshold;
    int is_normal;
} SystemPattern;

// Predefined System Patterns
static SystemPattern g_system_patterns[] = {
    {
        .pattern_name = "normal_idle",
        .pattern_signature = {10.0, 15.0, 30.0, 0.5, 0.0, 0.0, 45.0, 0.0, 0.0, 0.0},
        .signature_length = 10,
        .similarity_threshold = 0.7,
        .is_normal = 1
    },
    {
        .pattern_name = "browsing_heavy",
        .pattern_signature = {25.0, 45.0, 60.0, 5.0, 2.0, 0.1, 50.0, 15.0, 20.0, 3.0},
        .signature_length = 10,
        .similarity_threshold = 0.6,
        .is_normal = 1
    },
    {
        .pattern_name = "cryptomining",
        .pattern_signature = {95.0, 85.0, 80.0, 0.0, 0.0, 0.0, 75.0, 0.0, 0.0, 0.0},
        .signature_length = 10,
        .similarity_threshold = 0.8,
        .is_normal = 0
    },
    {
        .pattern_name = "memory_leak",
        .pattern_signature = {30.0, 80.0, 90.0, 0.5, 0.0, 0.0, 40.0, 0.0, 0.0, 0.0},
        .signature_length = 10,
        .similarity_threshold = 0.7,
        .is_normal = 0
    }
};

// Function Prototypes
int ai_init(void);
void ai_add_sample(double cpu, double memory, double disk, double network);
double ai_calculate_anomaly_score(void);
void ai_update_models(void);
int ai_detect_pattern(SystemMetrics* metrics);
double ai_calculate_similarity(double* signature1, double* signature2, int length);
void ai_generate_recommendations(SystemMetrics* metrics, char recommendations[][512], int* count);
int ai_evaluate_rule(const char* rule_text, void* context);
int ai_execute_action(const char* action, void* context);
void ai_load_default_rules(void);
void ai_trigger_action(const char* action_name, void* context);
double ai_predict_failure(SystemMetrics* metrics, int* risk_level);
void ai_update_neural_network(double* inputs, double target, int is_normal);
double ai_neural_network_predict(double* inputs);
void ai_cleanup(void);

// AI Module Implementation
int ai_init(void) {
    pthread_mutex_lock(&g_ai_mutex);
    
    // Initialize neural network
    g_neural_network.feature_count = 10; // cpu, memory, disk, network, temp, etc.
    g_neural_network.learning_rate = 0.01;
    g_neural_network.bias = 0.0;
    g_neural_network.is_trained = 0;
    
    for (int i = 0; i < AI_MODEL_UPDATE_INTERVAL; i++) {
        g_neural_network.weights[i] = (double)(rand() % 1000) / 1000.0 - 0.5; // Random weights between -0.5 and 0.5
    }
    
    // Initialize anomaly detectors
    for (int i = 0; i < 4; i++) {
        g_anomaly_detectors[i].mean = 0.0;
        g_anomaly_detectors[i].variance = 1.0;
        g_anomaly_detectors[i].threshold = 2.0; // 2 standard deviations
        g_anomaly_detectors[i].sample_count = 0;
    }
    
    // Initialize metric history
    g_metric_history.sample_index = 0;
    g_metric_history.sample_count = 0;
    
    // Load default AI rules
    ai_load_default_rules();
    
    pthread_mutex_unlock(&g_ai_mutex);
    
    printf("AI Module initialized successfully\n");
    return 0;
}

void ai_load_default_rules(void) {
    // High CPU usage rule
    AIRule* rule = &g_ai_rules[g_rule_count++];
    strcpy(rule->rule_name, "high_cpu_rule");
    strcpy(rule->condition, "cpu_usage > 90");
    strcpy(rule->action, "close_browser_tabs");
    rule->enabled = 1;
    rule->confidence_threshold = 0.8;
    
    // Memory usage rule
    rule = &g_ai_rules[g_rule_count++];
    strcpy(rule->rule_name, "high_memory_rule");
    strcpy(rule->condition, "memory_usage > 85");
    strcpy(rule->action, "clear_cache");
    rule->enabled = 1;
    rule->confidence_threshold = 0.75;
    
    // Disk usage rule
    rule = &g_ai_rules[g_rule_count++];
    strcpy(rule->rule_name, "high_disk_usage_rule");
    strcpy(rule->condition, "disk_usage > 90");
    strcpy(rule->action, "clean_temp_files");
    rule->enabled = 1;
    rule->confidence_threshold = 0.9;
    
    // Network anomaly rule
    rule = &g_ai_rules[g_rule_count++];
    strcpy(rule->rule_name, "network_anomaly_rule");
    strcpy(rule->condition, "network_latency > 500");
    strcpy(rule->action, "check_network");
    rule->enabled = 1;
    rule->confidence_threshold = 0.7;
    
    // Multiple anomalies rule
    rule = &g_ai_rules[g_rule_count++];
    strcpy(rule->rule_name, "multiple_anomalies_rule");
    strcpy(rule->condition, "anomaly_count > 2");
    strcpy(rule->action, "system_optimization");
    rule->enabled = 1;
    rule->confidence_threshold = 0.85;
}

void ai_add_sample(double cpu, double memory, double disk, double network) {
    pthread_mutex_lock(&g_ai_mutex);
    
    int index = g_metric_history.sample_index % ANOMALY_DETECTION_SAMPLES;
    
    g_metric_history.cpu_samples[index] = cpu;
    g_metric_history.memory_samples[index] = memory;
    g_metric_history.disk_samples[index] = disk;
    g_metric_history.network_samples[index] = network;
    
    g_metric_history.sample_index++;
    if (g_metric_history.sample_count < ANOMALY_DETECTION_SAMPLES) {
        g_metric_history.sample_count++;
    }
    
    // Update anomaly detectors
    if (g_metric_history.sample_count > 10) { // Need at least 10 samples
        for (int i = 0; i < 4; i++) {
            double* samples = NULL;
            if (i == 0) samples = g_metric_history.cpu_samples;
            else if (i == 1) samples = g_metric_history.memory_samples;
            else if (i == 2) samples = g_metric_history.disk_samples;
            else samples = g_metric_history.network_samples;
            
            // Calculate mean
            double sum = 0;
            for (int j = 0; j < g_metric_history.sample_count; j++) {
                sum += samples[j];
            }
            g_anomaly_detectors[i].mean = sum / g_metric_history.sample_count;
            
            // Calculate variance
            double variance_sum = 0;
            for (int j = 0; j < g_metric_history.sample_count; j++) {
                double diff = samples[j] - g_anomaly_detectors[i].mean;
                variance_sum += diff * diff;
            }
            g_anomaly_detectors[i].variance = variance_sum / g_metric_history.sample_count;
            
            g_anomaly_detectors[i].sample_count = g_metric_history.sample_count;
        }
    }
    
    pthread_mutex_unlock(&g_ai_mutex);
}

double ai_calculate_anomaly_score(void) {
    if (g_metric_history.sample_count < 10) return 0.0;
    
    pthread_mutex_lock(&g_ai_mutex);
    
    double latest_cpu = g_metric_history.cpu_samples[(g_metric_history.sample_index - 1) % ANOMALY_DETECTION_SAMPLES];
    double latest_memory = g_metric_history.memory_samples[(g_metric_history.sample_index - 1) % ANOMALY_DETECTION_SAMPLES];
    double latest_disk = g_metric_history.disk_samples[(g_metric_history.sample_index - 1) % ANOMALY_DETECTION_SAMPLES];
    double latest_network = g_metric_history.network_samples[(g_metric_history.sample_index - 1) % ANOMALY_DETECTION_SAMPLES];
    
    double anomaly_scores[4];
    anomaly_scores[0] = fabs(latest_cpu - g_anomaly_detectors[0].mean) / sqrt(g_anomaly_detectors[0].variance);
    anomaly_scores[1] = fabs(latest_memory - g_anomaly_detectors[1].mean) / sqrt(g_anomaly_detectors[1].variance);
    anomaly_scores[2] = fabs(latest_disk - g_anomaly_detectors[2].mean) / sqrt(g_anomaly_detectors[2].variance);
    anomaly_scores[3] = fabs(latest_network - g_anomaly_detectors[3].mean) / sqrt(g_anomaly_detectors[3].variance);
    
    // Combine anomaly scores (weighted average)
    double total_score = 0.0;
    double total_weight = 0.0;
    double weights[] = {0.3, 0.3, 0.2, 0.2}; // CPU and memory more important
    
    for (int i = 0; i < 4; i++) {
        total_score += anomaly_scores[i] * weights[i];
        total_weight += weights[i];
    }
    
    double final_score = total_score / total_weight;
    
    pthread_mutex_unlock(&g_ai_mutex);
    
    return final_score;
}

int ai_detect_pattern(SystemMetrics* metrics) {
    double system_signature[] = {
        metrics->cpu_usage,
        metrics->memory_usage, // Already a percentage
        metrics->disk_usage,
        metrics->network_connections,
        metrics->disk_io_read / 1024.0, // Convert to KB/s
        metrics->disk_io_write / 1024.0, // Convert to KB/s
        metrics->cpu_temperature,
        metrics->battery_level,
        metrics->network_latency,
        metrics->thermal_sensor_count
    };
    
    int detected_pattern = -1;
    double highest_similarity = 0.0;
    
    for (int i = 0; i < 4; i++) { // We have 4 predefined patterns
        double similarity = ai_calculate_similarity(
            system_signature, 
            g_system_patterns[i].pattern_signature, 
            g_system_patterns[i].signature_length
        );
        
        if (similarity > g_system_patterns[i].similarity_threshold && 
            similarity > highest_similarity) {
            highest_similarity = similarity;
            detected_pattern = i;
        }
    }
    
    return detected_pattern;
}

double ai_calculate_similarity(double* signature1, double* signature2, int length) {
    double dot_product = 0.0;
    double norm1 = 0.0;
    double norm2 = 0.0;
    
    for (int i = 0; i < length; i++) {
        dot_product += signature1[i] * signature2[i];
        norm1 += signature1[i] * signature1[i];
        norm2 += signature2[i] * signature2[i];
    }
    
    if (norm1 == 0.0 || norm2 == 0.0) return 0.0;
    
    return dot_product / (sqrt(norm1) * sqrt(norm2));
}

void ai_generate_recommendations(SystemMetrics* metrics, char recommendations[][512], int* count) {
    *count = 0;
    
    pthread_mutex_lock(&g_ai_mutex);
    
    // CPU recommendations
    if (metrics->cpu_usage > CPU_USAGE_THRESHOLD) {
        snprintf(recommendations[(*count)++], 512, 
                "High CPU usage detected (%.1f%%). Consider closing unnecessary applications or restarting high-CPU processes.", 
                metrics->cpu_usage);
    }
    
    // Memory recommendations
    double memory_percent = metrics->memory_usage;
    if (memory_percent > MEMORY_USAGE_THRESHOLD) {
        snprintf(recommendations[(*count)++], 512, 
                "High memory usage detected (%.1f%%). Consider clearing browser cache, closing unused applications, or restarting memory-intensive processes.", 
                memory_percent);
    }
    
    // Disk recommendations
    if (metrics->disk_usage > DISK_SPACE_THRESHOLD) {
        snprintf(recommendations[(*count)++], 512, 
                "High disk usage detected (%.1f%%). Consider cleaning temporary files, emptying recycle bin, or moving data to external storage.", 
                metrics->disk_usage);
    }
    
    // Thermal recommendations
    if (metrics->cpu_temperature > TEMPERATURE_CRITICAL) {
        snprintf(recommendations[(*count)++], 512, 
                "Critical temperature detected (%.1f°C). System may throttle performance. Check cooling system and ensure adequate ventilation.", 
                metrics->cpu_temperature);
    } else if (metrics->cpu_temperature > TEMPERATURE_WARNING) {
        snprintf(recommendations[(*count)++], 512, 
                "High temperature detected (%.1f°C). Monitor system temperature and consider reducing workload.", 
                metrics->cpu_temperature);
    }
    
    // Network recommendations
    if (metrics->network_latency > 100.0) {
        snprintf(recommendations[(*count)++], 512, 
                "High network latency detected (%.1fms). Check network connectivity and consider restarting network adapter.", 
                metrics->network_latency);
    }
    
    // Battery recommendations
    if (metrics->battery_level > 0 && metrics->battery_level < 20) {
        snprintf(recommendations[(*count)++], 512, 
                "Low battery level (%.0f%%). Connect to power source to avoid data loss and system shutdown.", 
                metrics->battery_level);
    }
    
    // Pattern-based recommendations
    int pattern_index = ai_detect_pattern(metrics);
    if (pattern_index >= 0) {
        if (!g_system_patterns[pattern_index].is_normal) {
            snprintf(recommendations[(*count)++], 512, 
                    "Suspicious system pattern detected: %s. Please run a security scan.", 
                    g_system_patterns[pattern_index].pattern_name);
        }
    }
    
    // AI-generated predictions
    double prediction_score = ai_predict_failure(metrics, NULL);
    if (prediction_score > 0.7) {
        snprintf(recommendations[(*count)++], 512, 
                "AI predicts high risk of system instability (%.1f%%). Consider performing preventive maintenance.", 
                prediction_score * 100.0);
    }
    
    pthread_mutex_unlock(&g_ai_mutex);
}

double ai_predict_failure(SystemMetrics* metrics, int* risk_level) {
    double inputs[10] = {
        metrics->cpu_usage,
        metrics->memory_usage,
        metrics->disk_usage,
        metrics->cpu_temperature,
        metrics->network_latency,
        metrics->battery_level,
        metrics->network_connections,
        metrics->disk_io_read,
        metrics->disk_io_write,
        metrics->thermal_sensor_count
    };
    
    double prediction = ai_neural_network_predict(inputs);
    
    if (risk_level) {
        if (prediction > 0.8) *risk_level = 3; // High risk
        else if (prediction > 0.5) *risk_level = 2; // Medium risk
        else if (prediction > 0.2) *risk_level = 1; // Low risk
        else *risk_level = 0; // No risk
    }
    
    return prediction;
}

double ai_neural_network_predict(double* inputs) {
    double output = g_neural_network.bias;
    
    for (int i = 0; i < g_neural_network.feature_count && i < AI_MODEL_UPDATE_INTERVAL; i++) {
        output += inputs[i] * g_neural_network.weights[i];
    }
    
    // Apply sigmoid activation function
    return 1.0 / (1.0 + exp(-output));
}

int ai_evaluate_rule(const char* rule_text, void* context) {
    SystemMetrics* metrics = (SystemMetrics*)context;
    int result = 0;
    
    // Simple rule evaluation (in production, use a proper expression parser)
    if (strstr(rule_text, "cpu_usage > 90")) {
        result = (metrics->cpu_usage > 90.0) ? 1 : 0;
    } else if (strstr(rule_text, "memory_usage > 85")) {
        double memory_percent = metrics->memory_usage;
        result = (memory_percent > 85.0) ? 1 : 0;
    } else if (strstr(rule_text, "disk_usage > 90")) {
        result = (metrics->disk_usage > 90.0) ? 1 : 0;
    } else if (strstr(rule_text, "network_latency > 500")) {
        result = (metrics->network_latency > 500.0) ? 1 : 0;
    } else if (strstr(rule_text, "anomaly_count > 2")) {
        double anomaly_score = ai_calculate_anomaly_score();
        result = (anomaly_score > 2.0) ? 1 : 0; // More than 2 standard deviations
    }
    
    return result;
}

int ai_execute_action(const char* action, void* context) {
    printf("AI Action triggered: %s\n", action);
    
    if (strcmp(action, "close_browser_tabs") == 0) {
        // Simulate closing browser tabs (in real implementation, would send signal to browser)
        printf("Closing unnecessary browser tabs...\n");
        return 1;
    } else if (strcmp(action, "clear_cache") == 0) {
        // Simulate cache clearing
        printf("Clearing system cache...\n");
        #ifdef _WIN32
        system("ipconfig /flushdns");
        #else
        system("sync && echo 3 > /proc/sys/vm/drop_caches");
        #endif
        return 1;
    } else if (strcmp(action, "clean_temp_files") == 0) {
        // Simulate cleaning temp files
        printf("Cleaning temporary files...\n");
        #ifdef _WIN32
        system("cleanmgr /sagerun:1");
        #else
        system("rm -rf /tmp/*");
        #endif
        return 1;
    } else if (strcmp(action, "check_network") == 0) {
        // Simulate network check
        printf("Checking network connectivity...\n");
        system("ping -c 3 8.8.8.8 > /dev/null");
        return 1;
    } else if (strcmp(action, "system_optimization") == 0) {
        // Simulate system optimization
        printf("Performing system optimization...\n");
        #ifdef _WIN32
        system("defrag C: /A");
        #else
        system("sync && echo 1 > /proc/sys/vm/drop_caches");
        #endif
        return 1;
    }
    
    return 0;
}

void ai_trigger_action(const char* action_name, void* context) {
    pthread_mutex_lock(&g_ai_mutex);
    
    for (int i = 0; i < g_rule_count; i++) {
        if (g_ai_rules[i].enabled && strcmp(g_ai_rules[i].action, action_name) == 0) {
            if (ai_evaluate_rule(g_ai_rules[i].condition, context)) {
                ai_execute_action(g_ai_rules[i].action, context);
                g_ai_rules[i].trigger_count++;
                g_ai_rules[i].last_trigger = time(NULL);
                printf("AI Rule '%s' triggered\n", g_ai_rules[i].rule_name);
            }
        }
    }
    
    pthread_mutex_unlock(&g_ai_mutex);
}

void ai_update_models(void) {
    // In a real implementation, this would:
    // 1. Collect training data from labeled samples
    // 2. Update neural network weights using backpropagation
    // 3. Retrain anomaly detection models
    // 4. Update pattern recognition models
    
    pthread_mutex_lock(&g_ai_mutex);
    
    // Simulate learning from recent samples
    if (g_metric_history.sample_count >= 50) {
        // Use recent samples to update model (simplified)
        for (int i = 0; i < g_neural_network.feature_count && i < AI_MODEL_UPDATE_INTERVAL; i++) {
            // Apply learning rate to weight updates (simulated)
            g_neural_network.weights[i] += (double)(rand() % 100) / 10000.0 - 0.005;
        }
        g_neural_network.is_trained = 1;
    }
    
    pthread_mutex_unlock(&g_ai_mutex);
}

void ai_cleanup(void) {
    pthread_mutex_lock(&g_ai_mutex);
    
    // Free any allocated resources
    g_rule_count = 0;
    g_metric_history.sample_count = 0;
    
    pthread_mutex_unlock(&g_ai_mutex);
    
    printf("AI Module cleaned up\n");
}

// Public API functions for the AI module
void ai_process_metrics(SystemMetrics* metrics) {
    if (!metrics) return;
    
    // Add sample to history
    ai_add_sample(metrics->cpu_usage, 
                  metrics->memory_usage,
                  metrics->disk_usage, 
                  metrics->network_latency);
    
    // Check and trigger rules
    ai_trigger_action("cpu_usage", metrics);
    ai_trigger_action("memory_usage", metrics);
    ai_trigger_action("disk_usage", metrics);
    ai_trigger_action("network_latency", metrics);
    
    // Update models periodically
    static time_t last_update = 0;
    time_t now = time(NULL);
    if (now - last_update > AI_ANALYSIS_INTERVAL) {
        ai_update_models();
        last_update = now;
    }
}

void ai_get_analysis(AIAnalysis* analysis) {
    if (!analysis) return;
    
    pthread_mutex_lock(&g_ai_mutex);
    
    double anomaly_score = ai_calculate_anomaly_score();
    analysis->anomaly_count = (anomaly_score > 1.0) ? 1 : 0;
    analysis->confidence_scores[0] = anomaly_score;
    
    // Generate recommendations
    char recommendations[20][512];
    int count = 0;
    
    SystemMetrics dummy_metrics = {0}; // Would be filled with actual metrics
    ai_generate_recommendations(&dummy_metrics, recommendations, &count);
    
    for (int i = 0; i < count && i < 10; i++) {
        strcpy(analysis->recommendations[i], recommendations[i]);
    }
    // Note: AIAnalysis structure uses recommendations array and prediction_count
    // count is returned to caller for proper array handling
    
    analysis->prediction_count = 0;
    analysis->risk_level = anomaly_score;
    
    if (anomaly_score > 2.0) strcpy(analysis->threat_level, "HIGH");
    else if (anomaly_score > 1.0) strcpy(analysis->threat_level, "MEDIUM");
    else strcpy(analysis->threat_level, "LOW");
    
    pthread_mutex_unlock(&g_ai_mutex);
}