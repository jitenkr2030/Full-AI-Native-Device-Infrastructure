/**
 * AutoAgent - ExoStack Integration C Client Implementation
 * 
 * Implementation of communication bridge between AutoAgent (C) and ExoStack (Python).
 * 
 * Author: MiniMax Agent
 * Date: 2025-11-29
 * Version: 1.0.0
 */

#include "exostack_client.h"
#include <json-c/json.h>
#include <sys/resource.h>
#include <sys/sysinfo.h>
#include <netdb.h>
#include <fcntl.h>

// Client structure definition
struct exostack_client {
    char server_url[512];
    char auth_token[EXOSTACK_TOKEN_SIZE];
    int timeout_seconds;
    bool verify_ssl;
    CURL* curl_handle;
    pthread_mutex_t mutex;
    int retry_count;
};

// JSON response structure for curl
struct memory_struct {
    char *memory;
    size_t size;
};

// Global curl initialization flag
static bool curl_initialized = false;

/**
 * Initialize curl library
 */
static void init_curl() {
    if (!curl_initialized) {
        curl_global_init(CURL_GLOBAL_ALL);
        curl_initialized = true;
    }
}

/**
 * Cleanup curl library
 */
static void cleanup_curl() {
    if (curl_initialized) {
        curl_global_cleanup();
        curl_initialized = false;
    }
}

/**
 * Memory allocation callback for curl
 */
static size_t curl_write_memory_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct memory_struct *mem = (struct memory_struct *)userp;

    char *ptr = (char *)realloc(mem->memory, mem->size + realsize + 1);
    if (ptr == NULL) {
        exostack_log_error("Memory allocation failed for curl response");
        return 0;
    }

    mem->memory = ptr;
    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;

    return realsize;
}

/**
 * Perform HTTP request with retry logic
 */
static exostack_status_t perform_http_request(exostack_client_t* client, 
                                             const char* url, 
                                             const char* method,
                                             const char* data,
                                             exostack_response_t* response) {
    CURLcode res;
    struct memory_struct chunk;
    
    if (!client || !url || !response) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    chunk.memory = (char *)malloc(1);
    chunk.size = 0;

    pthread_mutex_lock(&client->mutex);

    curl_easy_reset(client->curl_handle);
    curl_easy_setopt(client->curl_handle, CURLOPT_URL, url);
    curl_easy_setopt(client->curl_handle, CURLOPT_WRITFUNCTION, curl_write_memory_callback);
    curl_easy_setopt(client->curl_handle, CURLOPT_WRITEDATA, (void *)&chunk);
    curl_easy_setopt(client->curl_handle, CURLOPT_TIMEOUT, client->timeout_seconds);
    curl_easy_setopt(client->curl_handle, CURLOPT_CONNECTTIMEOUT, 10);
    curl_easy_setopt(client->curl_handle, CURLOPT_SSL_VERIFYPEER, client->verify_ssl);
    curl_easy_setopt(client->curl_handle, CURLOPT_USERAGENT, "AutoAgent-ExoStack-Client/1.0");

    // Set headers
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    
    if (strlen(client->auth_token) > 0) {
        char auth_header[EXOSTACK_TOKEN_SIZE + 20];
        snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", client->auth_token);
        headers = curl_slist_append(headers, auth_header);
    }
    
    curl_easy_setopt(client->curl_handle, CURLOPT_HTTPHEADER, headers);

    // Set request method
    if (strcmp(method, "POST") == 0) {
        curl_easy_setopt(client->curl_handle, CURLOPT_POST, 1L);
        if (data) {
            curl_easy_setopt(client->curl_handle, CURLOPT_POSTFIELDS, data);
        }
    } else if (strcmp(method, "GET") == 0) {
        curl_easy_setopt(client->curl_handle, CURLOPT_HTTPGET, 1L);
    } else if (strcmp(method, "PUT") == 0) {
        curl_easy_setopt(client->curl_handle, CURLOPT_CUSTOMREQUEST, "PUT");
        if (data) {
            curl_easy_setopt(client->curl_handle, CURLOPT_POSTFIELDS, data);
        }
    } else if (strcmp(method, "DELETE") == 0) {
        curl_easy_setopt(client->curl_handle, CURLOPT_CUSTOMREQUEST, "DELETE");
    }

    // Perform request with retries
    res = curl_easy_perform(client->curl_handle);
    
    int retry_attempt = 0;
    while (res != CURLE_OK && retry_attempt < client->retry_count) {
        exostack_log_info("Request failed, retrying... (%d/%d)", retry_attempt + 1, client->retry_count);
        sleep(1 << retry_attempt); // Exponential backoff
        res = curl_easy_perform(client->curl_handle);
        retry_attempt++;
    }

    if (res != CURLE_OK) {
        response->status_code = -1;
        strncpy(response->error_message, curl_easy_strerror(res), sizeof(response->error_message) - 1);
        free(chunk.memory);
        curl_slist_free_all(headers);
        pthread_mutex_unlock(&client->mutex);
        return EXOSTACK_ERROR_NETWORK;
    }

    // Get response info
    long response_code;
    curl_easy_getinfo(client->curl_handle, CURLINFO_RESPONSE_CODE, &response_code);
    response->status_code = (int)response_code;
    
    if (chunk.size > 0) {
        size_t copy_size = (chunk.size < sizeof(response->body) - 1) ? chunk.size : sizeof(response->body) - 1;
        memcpy(response->body, chunk.memory, copy_size);
        response->body[copy_size] = '\0';
        response->body_size = copy_size;
    } else {
        response->body[0] = '\0';
        response->body_size = 0;
    }

    free(chunk.memory);
    curl_slist_free_all(headers);
    pthread_mutex_unlock(&client->mutex);

    if (response_code >= 400) {
        return EXOSTACK_ERROR_RESPONSE;
    }

    return EXOSTACK_SUCCESS;
}

/**
 * Build API URL
 */
static exostack_status_t build_api_url(exostack_client_t* client, 
                                      const char* endpoint, 
                                      char* url, 
                                      size_t url_size) {
    if (!client || !endpoint || !url || url_size == 0) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    int len = snprintf(url, url_size, "%s/api/%s/%s", 
                      client->server_url, EXOSTACK_API_VERSION, endpoint);
    
    if (len < 0 || len >= (int)url_size) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    return EXOSTACK_SUCCESS;
}

// Core client functions

exostack_client_t* exostack_client_init(const char* server_url, 
                                      int timeout_seconds, 
                                      bool verify_ssl) {
    if (!server_url) {
        return NULL;
    }

    init_curl();

    exostack_client_t* client = (exostack_client_t*)malloc(sizeof(exostack_client_t));
    if (!client) {
        exostack_log_error("Failed to allocate memory for client");
        return NULL;
    }

    // Initialize client structure
    memset(client, 0, sizeof(exostack_client_t));
    EXOSTACK_STRING_COPY(client->server_url, server_url, sizeof(client->server_url));
    client->timeout_seconds = timeout_seconds > 0 ? timeout_seconds : EXOSTACK_DEFAULT_TIMEOUT;
    client->verify_ssl = verify_ssl;
    client->retry_count = EXOSTACK_MAX_RETRIES;

    // Initialize curl handle
    client->curl_handle = curl_easy_init();
    if (!client->curl_handle) {
        exostack_log_error("Failed to initialize curl handle");
        free(client);
        return NULL;
    }

    // Initialize mutex
    if (pthread_mutex_init(&client->mutex, NULL) != 0) {
        exostack_log_error("Failed to initialize mutex");
        curl_easy_cleanup(client->curl_handle);
        free(client);
        return NULL;
    }

    exostack_log_info("ExoStack client initialized for %s", server_url);
    return client;
}

exostack_status_t exostack_client_free(exostack_client_t* client) {
    if (!client) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    if (client->curl_handle) {
        curl_easy_cleanup(client->curl_handle);
    }

    pthread_mutex_destroy(&client->mutex);
    free(client);

    cleanup_curl();
    return EXOSTACK_SUCCESS;
}

exostack_status_t exostack_register_device(exostack_client_t* client,
                                          exostack_device_info_t* device_info,
                                          char* token, 
                                          size_t token_size) {
    if (!client || !device_info || !token) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    exostack_response_t response;
    memset(&response, 0, sizeof(response));

    // Build request data
    char request_data[8192];
    snprintf(request_data, sizeof(request_data),
             "{\"device_id\":\"%s\",\"hostname\":\"%s\",\"os_type\":\"%s\",\"os_version\":\"%s\",\"cpu_model\":\"%s\",\"memory_total\":%lu,\"disk_total\":%lu,\"agent_version\":\"%s\",\"security_level\":\"%s\",\"business_criticality\":\"%s\"}",
             device_info->device_id,
             device_info->hostname,
             device_info->os_type,
             device_info->os_version,
             device_info->cpu_model ? device_info->cpu_model : "",
             device_info->memory_total,
             device_info->disk_total,
             device_info->agent_version,
             device_info->security_level,
             device_info->business_criticality);

    // Build URL
    char url[1024];
    exostack_status_t status = build_api_url(client, "auth/register", url, sizeof(url));
    if (status != EXOSTACK_SUCCESS) {
        return status;
    }

    // Perform request
    status = perform_http_request(client, url, "POST", request_data, &response);
    if (status != EXOSTACK_SUCCESS) {
        return status;
    }

    // Parse response to get token
    json_object* json_response = json_tokener_parse(response.body);
    if (!json_response) {
        exostack_log_error("Failed to parse JSON response");
        return EXOSTACK_ERROR_JSON_PARSE;
    }

    json_object* token_obj;
    if (!json_object_object_get_ex(json_response, "token", &token_obj)) {
        json_object_put(json_response);
        exostack_log_error("Token not found in response");
        return EXOSTACK_ERROR_RESPONSE;
    }

    const char* token_str = json_object_get_string(token_obj);
    if (!token_str) {
        json_object_put(json_response);
        return EXOSTACK_ERROR_RESPONSE;
    }

    strncpy(token, token_str, token_size - 1);
    token[token_size - 1] = '\0';
    
    // Store token in client
    strncpy(client->auth_token, token_str, sizeof(client->auth_token) - 1);
    client->auth_token[sizeof(client->auth_token) - 1] = '\0';

    json_object_put(json_response);
    exostack_log_info("Device registered successfully: %s", device_info->device_id);
    
    return EXOSTACK_SUCCESS;
}

exostack_status_t exostack_set_token(exostack_client_t* client, const char* token) {
    if (!client || !token) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    strncpy(client->auth_token, token, sizeof(client->auth_token) - 1);
    client->auth_token[sizeof(client->auth_token) - 1] = '\0';
    
    return EXOSTACK_SUCCESS;
}

// Telemetry functions

exostack_status_t exostack_send_system_telemetry(exostack_client_t* client,
                                                 const char* agent_id,
                                                 int64_t timestamp,
                                                 exostack_system_metrics_t* metrics,
                                                 exostack_process_info_t* processes,
                                                 int process_count) {
    if (!client || !agent_id || !metrics) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    exostack_response_t response;
    memset(&response, 0, sizeof(response));

    // Build telemetry JSON
    char json_buffer[EXOSTACK_JSON_BUFFER_SIZE];
    char* json_ptr = json_buffer;
    size_t json_size = sizeof(json_buffer);
    int written;

    // Start JSON structure
    written = snprintf(json_ptr, json_size,
                      "{\"agent_id\":\"%s\",\"timestamp\":%lld,\"system\":{\"cpu_usage_percent\":%.2f,\"memory_usage_percent\":%.2f,\"disk_usage_percent\":%.2f,\"network_bytes_sent\":%lu,\"network_bytes_recv\":%lu,\"load_average_1min\":%.2f,\"load_average_5min\":%.2f,\"load_average_15min\":%.2f,\"process_count\":%u,\"thread_count\":%u,\"uptime_seconds\":%lu}",
                      agent_id, 
                      timestamp,
                      metrics->cpu_usage_percent,
                      metrics->memory_usage_percent,
                      metrics->disk_usage_percent,
                      metrics->network_bytes_sent,
                      metrics->network_bytes_recv,
                      metrics->load_average_1min,
                      metrics->load_average_5min,
                      metrics->load_average_15min,
                      metrics->process_count,
                      metrics->thread_count,
                      metrics->uptime_seconds);

    if (written < 0 || written >= (int)json_size) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    json_ptr += written;
    json_size -= written;

    // Add processes if any
    if (processes && process_count > 0) {
        written = snprintf(json_ptr, json_size, ",\"processes\":[");
        if (written < 0 || written >= (int)json_size) {
            return EXOSTACK_ERROR_INVALID_PARAM;
        }
        json_ptr += written;
        json_size -= written;

        for (int i = 0; i < process_count && json_size > 0; i++) {
            written = snprintf(json_ptr, json_size,
                              "%s{\"pid\":%d,\"name\":\"%s\",\"command_line\":\"%s\",\"user\":\"%s\",\"cpu_percent\":%.2f,\"memory_percent\":%.2f,\"memory_rss\":%lu,\"memory_vms\":%lu,\"status\":\"%s\",\"start_time\":\"%s\",\"parent_pid\":%d,\"risk_score\":%.2f}",
                              i > 0 ? "," : "",
                              processes[i].pid,
                              processes[i].name,
                              processes[i].command_line,
                              processes[i].user,
                              processes[i].cpu_percent,
                              processes[i].memory_percent,
                              processes[i].memory_rss,
                              processes[i].memory_vms,
                              processes[i].status,
                              processes[i].start_time,
                              processes[i].parent_pid,
                              processes[i].risk_score);

            if (written < 0 || written >= (int)json_size) {
                return EXOSTACK_ERROR_INVALID_PARAM;
            }
            json_ptr += written;
            json_size -= written;
        }

        written = snprintf(json_ptr, json_size, "]}");
        if (written < 0 || written >= (int)json_size) {
            return EXOSTACK_ERROR_INVALID_PARAM;
        }
        json_ptr += written;
        json_size -= written;
    } else {
        written = snprintf(json_ptr, json_size, "}");
        if (written < 0 || written >= (int)json_size) {
            return EXOSTACK_ERROR_INVALID_PARAM;
        }
        json_ptr += written;
    }

    // Build URL
    char url[1024];
    exostack_status_t status = build_api_url(client, "telemetry/system", url, sizeof(url));
    if (status != EXOSTACK_SUCCESS) {
        return status;
    }

    // Perform request
    status = perform_http_request(client, url, "POST", json_buffer, &response);
    if (status != EXOSTACK_SUCCESS) {
        exostack_log_error("Failed to send telemetry: %s", response.error_message);
        return status;
    }

    exostack_log_info("Telemetry sent successfully for agent: %s", agent_id);
    return EXOSTACK_SUCCESS;
}

exostack_status_t exostack_send_security_events(exostack_client_t* client,
                                                const char* agent_id,
                                                int64_t timestamp,
                                                exostack_security_event_t* events,
                                                int event_count) {
    if (!client || !agent_id || !events || event_count <= 0) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    exostack_response_t response;
    memset(&response, 0, sizeof(response));

    // Build events JSON
    char json_buffer[EXOSTACK_JSON_BUFFER_SIZE];
    char* json_ptr = json_buffer;
    size_t json_size = sizeof(json_buffer);
    int written;

    written = snprintf(json_ptr, json_size,
                      "{\"agent_id\":\"%s\",\"timestamp\":%lld,\"events\":[",
                      agent_id, timestamp);

    if (written < 0 || written >= (int)json_size) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    json_ptr += written;
    json_size -= written;

    for (int i = 0; i < event_count && json_size > 0; i++) {
        const char* severity_str;
        switch (events[i].severity) {
            case SECURITY_LOW: severity_str = "LOW"; break;
            case SECURITY_MEDIUM: severity_str = "MEDIUM"; break;
            case SECURITY_HIGH: severity_str = "HIGH"; break;
            case SECURITY_CRITICAL: severity_str = "CRITICAL"; break;
            default: severity_str = "UNKNOWN"; break;
        }

        written = snprintf(json_ptr, json_size,
                          "%s{\"event_id\":\"%s\",\"event_type\":\"%s\",\"severity\":\"%s\",\"description\":\"%s\",\"source_ip\":\"%s\",\"target_process\":\"%s\",\"file_path\":\"%s\",\"user\":\"%s\",\"risk_score\":%.2f,\"false_positive_probability\":%.2f}",
                          i > 0 ? "," : "",
                          events[i].event_id,
                          events[i].event_type,
                          severity_str,
                          events[i].description,
                          events[i].source_ip,
                          events[i].target_process,
                          events[i].file_path,
                          events[i].user,
                          events[i].risk_score,
                          events[i].false_positive_probability);

        if (written < 0 || written >= (int)json_size) {
            return EXOSTACK_ERROR_INVALID_PARAM;
        }
        json_ptr += written;
        json_size -= written;
    }

    written = snprintf(json_ptr, json_size, "]}");
    if (written < 0 || written >= (int)json_size) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }
    json_ptr += written;

    // Build URL
    char url[1024];
    exostack_status_t status = build_api_url(client, "telemetry/security", url, sizeof(url));
    if (status != EXOSTACK_SUCCESS) {
        return status;
    }

    // Perform request
    status = perform_http_request(client, url, "POST", json_buffer, &response);
    if (status != EXOSTACK_SUCCESS) {
        exostack_log_error("Failed to send security events: %s", response.error_message);
        return status;
    }

    exostack_log_info("Security events sent successfully: %d events for agent %s", event_count, agent_id);
    return EXOSTACK_SUCCESS;
}

// Command execution functions

exostack_status_t exostack_get_commands(exostack_client_t* client,
                                       const char* agent_id,
                                       exostack_command_t* commands,
                                       int max_commands,
                                       int* actual_count) {
    if (!client || !agent_id || !commands || !actual_count || max_commands <= 0) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    exostack_response_t response;
    memset(&response, 0, sizeof(response));

    // Build URL with query parameters
    char url[1024];
    exostack_status_t status = build_api_url(client, "commands", url, sizeof(url));
    if (status != EXOSTACK_SUCCESS) {
        return status;
    }

    // Add agent_id and limit as query parameters
    char full_url[1280];
    snprintf(full_url, sizeof(full_url), "%s/%s?limit=%d", url, agent_id, max_commands);

    // Perform request
    status = perform_http_request(client, full_url, "GET", NULL, &response);
    if (status != EXOSTACK_SUCCESS) {
        exostack_log_error("Failed to get commands: %s", response.error_message);
        return status;
    }

    // Parse response
    return exostack_parse_commands_json(response.body, commands, max_commands, actual_count);
}

exostack_status_t exostack_acknowledge_command(exostack_client_t* client,
                                              const char* command_id,
                                              const char* status,
                                              const char* result,
                                              const char* error,
                                              int64_t timestamp) {
    if (!client || !command_id || !status) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    exostack_response_t response;
    memset(&response, 0, sizeof(response));

    // Build request data
    char request_data[1024];
    snprintf(request_data, sizeof(request_data),
             "{\"command_id\":\"%s\",\"status\":\"%s\",\"result\":\"%s\",\"error\":\"%s\",\"timestamp\":%lld}",
             command_id, status, result ? result : "", error ? error : "", timestamp);

    // Build URL
    char url[1024];
    snprintf(url, sizeof(url), "%s/api/%s/commands/%s/ack", 
             client->server_url, EXOSTACK_API_VERSION, command_id);

    // Perform request
    exostack_status_t status_code = perform_http_request(client, url, "POST", request_data, &response);
    if (status_code != EXOSTACK_SUCCESS) {
        exostack_log_error("Failed to acknowledge command: %s", response.error_message);
        return status_code;
    }

    exostack_log_info("Command acknowledged: %s - %s", command_id, status);
    return EXOSTACK_SUCCESS;
}

// Health and monitoring functions

exostack_status_t exostack_health_check(exostack_client_t* client,
                                       exostack_response_t* response) {
    if (!client || !response) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    char url[1024];
    exostack_status_t status = build_api_url(client, "health", url, sizeof(url));
    if (status != EXOSTACK_SUCCESS) {
        return status;
    }

    return perform_http_request(client, url, "GET", NULL, response);
}

// Utility functions

int64_t exostack_get_timestamp() {
    return (int64_t)time(NULL);
}

exostack_status_t exostack_events_to_json(exostack_security_event_t* events,
                                         int event_count,
                                         char* json_output,
                                         size_t buffer_size) {
    if (!events || event_count <= 0 || !json_output || buffer_size == 0) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    // This is a simplified version - the full implementation would build proper JSON
    // For now, just return error to indicate not implemented
    return EXOSTACK_ERROR_UNKNOWN;
}

exostack_status_t exostack_parse_commands_json(const char* json_input,
                                               exostack_command_t* commands,
                                               int max_commands,
                                               int* actual_count) {
    if (!json_input || !commands || !actual_count || max_commands <= 0) {
        return EXOSTACK_ERROR_INVALID_PARAM;
    }

    json_object* json_response = json_tokener_parse(json_input);
    if (!json_response) {
        exostack_log_error("Failed to parse commands JSON response");
        return EXOSTACK_ERROR_JSON_PARSE;
    }

    json_object* commands_array;
    if (!json_object_object_get_ex(json_response, "commands", &commands_array)) {
        json_object_put(json_response);
        return EXOSTACK_ERROR_RESPONSE;
    }

    int command_count = json_object_array_length(commands_array);
    *actual_count = (command_count < max_commands) ? command_count : max_commands;

    for (int i = 0; i < *actual_count; i++) {
        json_object* command_obj = json_object_array_get_idx(commands_array, i);
        if (!command_obj) continue;

        json_object* command_id_obj, *command_type_obj, *payload_obj, *timestamp_obj, *priority_obj, *requires_confirmation_obj;

        if (json_object_object_get_ex(command_obj, "command_id", &command_id_obj)) {
            const char* command_id = json_object_get_string(command_id_obj);
            if (command_id) {
                strncpy(commands[i].command_id, command_id, sizeof(commands[i].command_id) - 1);
            }
        }

        if (json_object_object_get_ex(command_obj, "command_type", &command_type_obj)) {
            const char* command_type = json_object_get_string(command_type_obj);
            if (command_type) {
                strncpy(commands[i].command_type, command_type, sizeof(commands[i].command_type) - 1);
            }
        }

        if (json_object_object_get_ex(command_obj, "payload", &payload_obj)) {
            const char* payload = json_object_get_string(payload_obj);
            if (payload) {
                strncpy(commands[i].payload, payload, sizeof(commands[i].payload) - 1);
            }
        }

        if (json_object_object_get_ex(command_obj, "priority", &priority_obj)) {
            const char* priority = json_object_get_string(priority_obj);
            if (priority) {
                if (strcmp(priority, "critical") == 0) {
                    commands[i].priority = COMMAND_PRIORITY_CRITICAL;
                } else if (strcmp(priority, "high") == 0) {
                    commands[i].priority = COMMAND_PRIORITY_HIGH;
                } else if (strcmp(priority, "low") == 0) {
                    commands[i].priority = COMMAND_PRIORITY_LOW;
                } else {
                    commands[i].priority = COMMAND_PRIORITY_NORMAL;
                }
            }
        }

        if (json_object_object_get_ex(command_obj, "requires_confirmation", &requires_confirmation_obj)) {
            commands[i].requires_confirmation = json_object_get_boolean(requires_confirmation_obj);
        }
    }

    json_object_put(json_response);
    return EXOSTACK_SUCCESS;
}

// Logging functions
void exostack_log_error(const char* format, ...) {
    va_list args;
    va_start(args, format);
    fprintf(stderr, "[EXOSTACK-ERROR] ");
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");
    va_end(args);
}

void exostack_log_info(const char* format, ...) {
    va_list args;
    va_start(args, format);
    printf("[EXOSTACK-INFO] ");
    vprintf(format, args);
    printf("\n");
    va_end(args);
}
