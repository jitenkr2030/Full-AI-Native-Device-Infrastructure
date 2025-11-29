/**
 * AutoAgent Communication & Collaboration Module (Phase 7)
 * 
 * This module provides comprehensive communication and collaboration features
 * including remote chat, multi-admin sessions, voice calls, notes, audit logs,
 * and real-time alerts integration with Slack, Telegram, Email, and Webhooks.
 * 
 * Author: MiniMax Agent
 * Version: 7.0.0
 * Date: 2025-11-29
 */

#ifndef COMMUNICATION_MODULE_H
#define COMMUNICATION_MODULE_H

#include <pthread.h>
#include "../../src/autoagent_defines.h"

// Module version and capabilities
#define COMMUNICATION_MODULE_VERSION "7.0.0"
#define COMMUNICATION_MODULE_FEATURES (FEATURE_REMOTE_CHAT | FEATURE_MULTI_ADMIN_SESSION | FEATURE_VOICE_CALLS | FEATURE_DEVICE_NOTES | FEATURE_AUDIT_LOGS | FEATURE_REAL_TIME_ALERTS)

// Maximum limits
#define MAX_CHAT_SESSIONS 100
#define MAX_PARTICIPANTS_PER_SESSION 50
#define MAX_MESSAGES_PER_SESSION 10000
#define MAX_ADMIN_USERS 1000
#define MAX_DEVICE_NOTES 10000
#define MAX_AUDIT_LOGS 100000
#define MAX_ALERT_CONFIGS 100
#define MAX_INTEGRATION_CONFIGS 100

// Module initialization and cleanup
int communication_init(void);
int communication_cleanup(void);

// Chat Session Management
int communication_create_chat_session(const char* session_name, int device_id, const char* device_name, int* session_id);
int communication_join_chat_session(int session_id, const char* admin_id, const char* admin_name);
int communication_leave_chat_session(int session_id, const char* admin_id);
int communication_close_chat_session(int session_id);
int communication_get_chat_sessions(ChatSession** sessions, int* count);
int communication_get_session_messages(int session_id, ChatMessage** messages, int* count, int offset, int limit);

// Chat Message Operations
int communication_send_message(int session_id, const char* sender_id, const char* message_text, const char* message_type);
int communication_edit_message(int session_id, int message_id, const char* new_message_text);
int communication_delete_message(int session_id, int message_id);
int communication_upload_file(int session_id, const char* sender_id, const char* file_path, const char* file_name);
int communication_download_file(int session_id, int message_id, const char* download_path);

// Multi-Admin Session Management
int communication_create_multi_admin_session(const char* session_name, const char* session_type, const char* session_password, int* session_id);
int communication_invite_participant(int session_id, const char* admin_id, const char* admin_name);
int communication_remove_participant(int session_id, const char* admin_id);
int communication_get_multi_admin_sessions(MultiAdminSession** sessions, int* count);
int communication_get_session_status(int session_id, MultiAdminSession* session_info);
int communication_start_session_recording(int session_id, const char* recording_path);
int communication_stop_session_recording(int session_id);
int communication_end_multi_admin_session(int session_id);

// Voice Call Management
int communication_start_voice_call(int chat_session_id, const char* admin_name, const char* voice_server_url, int audio_quality, int* call_id);
int communication_answer_voice_call(int call_id, const char* admin_name);
int communication_end_voice_call(int call_id);
int communication_get_voice_call_status(int call_id, VoiceCall* call_info);
int communication_set_audio_quality(int call_id, int audio_quality);
int communication_mute_audio(int call_id, const char* admin_id);
int communication_unmute_audio(int call_id, const char* admin_id);
int communication_get_call_history(VoiceCall** calls, int* count, int offset, int limit);

// Device Notes Management
int communication_create_note(int device_id, const char* device_name, const char* admin_name, const char* title, const char* content, const char* category, int priority);
int communication_update_note(int note_id, const char* title, const char* content, const char* category, int priority);
int communication_delete_note(int note_id);
int communication_get_device_notes(int device_id, DeviceNote** notes, int* count, int offset, int limit);
int communication_search_notes(const char* search_term, DeviceNote** notes, int* count);
int communication_attach_file_to_note(int note_id, const char* file_path, const char* file_name);
int communication_share_note(int note_id, const char* shared_with);
int communication_get_note_categories(char** categories, int* count);

// Audit Log Management
int communication_get_audit_logs(AuditLog** logs, int* count, int offset, int limit);
int communication_search_audit_logs(const char* search_term, const char* start_date, const char* end_date, AuditLog** logs, int* count);
int communication_export_audit_logs(const char* start_date, const char* end_date, const char* export_path);
int communication_get_device_history(int device_id, AuditLog** logs, int* count, int offset, int limit);
int communication_get_admin_activity(const char* admin_id, AuditLog** logs, int* count, int offset, int limit);
int communication_clear_audit_logs(const char* older_than_date);

// Alert Configuration Management
int communication_create_alert_config(const char* name, const char* description, const char* condition, const char* message_template, const char* severity);
int communication_update_alert_config(int config_id, const char* name, const char* description, const char* condition, const char* message_template, const char* severity);
int communication_delete_alert_config(int config_id);
int communication_get_alert_configs(AlertConfiguration** configs, int* count);
int communication_test_alert_config(int config_id);
int communication_enable_alert_config(int config_id);
int communication_disable_alert_config(int config_id);

// Slack Integration Management
int communication_add_slack_webhook(const char* webhook_url, const char* channel_name, const char* bot_token, const char* username);
int communication_update_slack_webhook(int webhook_id, const char* webhook_url, const char* channel_name, const char* bot_token, const char* username);
int communication_delete_slack_webhook(int webhook_id);
int communication_test_slack_webhook(int webhook_id);
int communication_get_slack_webhooks(SlackIntegration** webhooks, int* count);

// Telegram Integration Management
int communication_add_telegram_bot(const char* bot_token, const char* chat_id, const char* bot_name);
int communication_update_telegram_bot(int bot_id, const char* bot_token, const char* chat_id, const char* bot_name);
int communication_delete_telegram_bot(int bot_id);
int communication_test_telegram_bot(int bot_id);
int communication_get_telegram_bots(TelegramIntegration** bots, int* count);

// Email Integration Management
int communication_add_email_config(const char* smtp_server, int smtp_port, const char* username, const char* password, int use_tls, int use_ssl, const char* sender_email, const char* default_recipient);
int communication_update_email_config(int config_id, const char* smtp_server, int smtp_port, const char* username, const char* password, int use_tls, int use_ssl, const char* sender_email, const char* default_recipient);
int communication_delete_email_config(int config_id);
int communication_test_email_config(int config_id);
int communication_get_email_configs(EmailIntegration** configs, int* count);

// Webhook Integration Management
int communication_add_webhook(const char* webhook_url, const char* secret_key, const char* event_type, const char* payload_template);
int communication_update_webhook(int webhook_id, const char* webhook_url, const char* secret_key, const char* event_type, const char* payload_template);
int communication_delete_webhook(int webhook_id);
int communication_test_webhook(int webhook_id);
int communication_get_webhooks(WebhookIntegration** webhooks, int* count);

// Notification Management
int communication_send_notification(const char* message, const char* recipient, const char* notification_type, const char* severity);
int communication_get_notification_history(NotificationLog** logs, int* count, int offset, int limit);
int communication_retry_failed_notifications(void);
int communication_clear_notification_history(void);

// Admin User Management
int communication_create_admin_user(const char* name, const char* email, const char* role, const char* department, const char* phone);
int communication_update_admin_user(int admin_id, const char* name, const char* email, const char* role, const char* department, const char* phone, int status);
int communication_delete_admin_user(int admin_id);
int communication_get_admin_users(AdminUser** admins, int* count);
int communication_get_admin_user(int admin_id, AdminUser* admin_info);
int communication_authenticate_admin(const char* email, const char* password, int* admin_id);

// Configuration Management
int communication_get_config(CommunicationConfig* config);
int communication_set_config(const CommunicationConfig* config);
int communication_start_communication_services(void);
int communication_stop_communication_services(void);
int communication_restart_communication_services(void);
int communication_get_communication_status(void);

// Utility Functions
int communication_log_event(const char* event_type, const char* device_id, const char* admin_id, const char* description, int success);
int communication_generate_session_token(const char* session_type, char* token, int token_length);
int communication_validate_session(int session_id, const char* token, const char* admin_id);
int communication_encrypt_message(const char* plain_text, char* encrypted_text, const char* encryption_key);
int communication_decrypt_message(const char* encrypted_text, char* plain_text, const char* encryption_key);

// Background Processing Thread Functions
void* communication_chat_monitoring_thread(void* arg);
void* communication_voice_call_thread(void* arg);
void* communication_alert_processing_thread(void* arg);
void* communication_notification_delivery_thread(void* arg);
void* communication_audit_cleanup_thread(void* arg);

// Command Processing
int communication_process_command(int command_id, const void* input_data, void* output_data);

#endif // COMMUNICATION_MODULE_H