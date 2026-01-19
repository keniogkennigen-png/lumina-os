/**
 * @file assistant.h
 * @brief AI Assistant Application Header File
 *
 * This file defines the public interface for the AI Assistant application,
 * providing natural language processing, conversation management, and smart features.
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef AI_ASSISTANT_H
#define AI_ASSISTANT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "apps/app_framework.h"

/**
 * @brief AI Assistant Conversation Types
 */
typedef enum {
    AI_CHAT_GENERAL,           /**< General conversation */
    AI_CHAT_CODE_ASSIST,       /**< Code assistance */
    AI_CHAT_WRITING,           /**< Writing assistance */
    AI_CHAT_ANALYSIS,          /**< Analysis assistance */
    AI_CHAT_SYSTEM,            /**< System operation */
    AI_CHAT_CREATIVE,          /**< Creative generation */
    AI_CHAT_EDUCATIONAL,       /**< Educational assistance */
    AI_CHAT_TYPE_COUNT         /**< Type count */
} ai_chat_type_t;

/**
 * @brief AI Assistant States
 */
typedef enum {
    AI_STATE_IDLE,             /**< Idle state */
    AI_STATE_THINKING,         /**< Thinking */
    AI_STATE_TYPING,           /**< Outputting response */
    AI_STATE_LISTENING,        /**< Listening for input */
    AI_STATE_PROCESSING,       /**< Processing */
    AI_STATE_ERROR,            /**< Error state */
    AI_STATE_COUNT             /**< State count */
} ai_state_t;

/**
 * @brief Conversation Message Structure
 */
typedef struct {
    char* content;             /**< Message content */
    bool is_user;              /**< User message flag */
    uint64_t timestamp;        /**< Timestamp */
    ai_chat_type_t type;       /**< Message type */
    uint32_t message_id;       /**< Message ID */
} ai_message_t;

/**
 * @brief Conversation Session Structure
 */
typedef struct {
    ai_message_t* messages;    /**< Message array */
    size_t message_count;      /**< Message count */
    size_t capacity;           /**< Capacity */
    uint32_t session_id;       /**< Session ID */
    char* title;               /**< Session title */
    ai_chat_type_t current_type; /**< Current conversation type */
} ai_session_t;

/**
 * @brief AI Response Configuration
 */
typedef struct {
    uint32_t max_tokens;       /**< Maximum token count */
    float temperature;         /**< Generation temperature */
    float top_p;               /**< Top-p sampling */
    bool streaming;            /**< Stream output flag */
    bool show_thinking;        /**< Show thinking process */
    char* system_prompt;       /**< System prompt */
} ai_response_config_t;

/**
 * @brief Quick Reply Structure
 */
typedef struct {
    char* trigger;             /**< Trigger keyword */
    char* response;            /**< Response content */
    ai_chat_type_t context;    /**< Applicable context */
} ai_quick_reply_t;

/**
 * @brief Voice Input Configuration
 */
typedef struct {
    bool enabled;              /**< Voice enabled flag */
    uint32_t sample_rate;      /**< Sample rate */
    uint32_t buffer_size;      /**< Buffer size */
    bool noise_cancellation;   /**< Noise cancellation */
    char* language;            /**< Language setting */
} ai_voice_config_t;

/**
 * @brief Smart Suggestion Structure
 */
typedef struct {
    char* suggestion_text;     /**< Suggestion text */
    ai_chat_type_t category;   /**< Suggestion category */
    uint32_t priority;         /**< Priority level */
    void (*action)(void);      /**< Action function */
} ai_suggestion_t;

/**
 * @brief Text Completion Result
 */
typedef struct {
    char* completed_text;      /**< Completed text */
    float confidence;          /**< Confidence level */
    uint32_t start_position;   /**< Start position */
    uint32_t end_position;     /**< End position */
} ai_completion_t;

/**
 * @brief AI Assistant Context
 */
typedef struct ai_assistant_context ai_assistant_context_t;

/**
 * @brief AI Assistant Application Structure
 */
typedef struct {
    ai_assistant_context_t* ctx;           /**< Internal context */
    app_window_t* main_window;             /**< Main window */
    app_widget_t* chat_container;          /**< Chat container */
    app_widget_t* input_field;             /**< Input field */
    app_widget_t* send_button;             /**< Send button */
    app_widget_t* suggestion_panel;        /**< Suggestion panel */
    app_widget_t* type_selector;           /**< Type selector */
    app_widget_t* voice_button;            /**< Voice button */
    app_widget_t* history_button;          /**< History button */
    app_widget_t* settings_button;         /**< Settings button */
    ai_session_t* current_session;         /**< Current session */
    ai_state_t current_state;              /**< Current state */
    ai_voice_config_t voice_config;        /**< Voice configuration */
    ai_response_config_t response_config;  /**< Response configuration */
} ai_assistant_app_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Create AI Assistant Application
 * @return ai_assistant_app_t* Application pointer
 */
ai_assistant_app_t* ai_assistant_create(void);

/**
 * @brief Destroy AI Assistant Application
 * @param app Application pointer
 */
void ai_assistant_destroy(ai_assistant_app_t* app);

/**
 * @brief Initialize AI Assistant System
 * @param app Application pointer
 * @return int Initialization result (0 for success)
 */
int ai_assistant_init(ai_assistant_app_t* app);

/**
 * @brief Show AI Assistant Window
 * @param app Application pointer
 */
void ai_assistant_show(ai_assistant_app_t* app);

/**
 * @brief Hide AI Assistant Window
 * @param app Application pointer
 */
void ai_assistant_hide(ai_assistant_app_t* app);

/**
 * @brief Run AI Assistant Main Loop
 * @param app Application pointer
 */
void ai_assistant_run(ai_assistant_app_t* app);

/* ============================================================================
 * Conversation Management API
 * ============================================================================ */

/**
 * @brief Create New Conversation Session
 * @param app Application pointer
 * @param type Conversation type
 * @return uint32_t Session ID
 */
uint32_t ai_create_session(ai_assistant_app_t* app, ai_chat_type_t type);

/**
 * @brief Close Current Session
 * @param app Application pointer
 */
void ai_close_session(ai_assistant_app_t* app);

/**
 * @brief Load History Session
 * @param app Application pointer
 * @param session_id Session ID
 * @return bool Load result
 */
bool ai_load_session(ai_assistant_app_t* app, uint32_t session_id);

/**
 * @brief Save Current Session
 * @param app Application pointer
 * @return bool Save result
 */
bool ai_save_session(ai_assistant_app_t* app);

/**
 * @brief Get All Sessions List
 * @param app Application pointer
 * @param count Output session count
 * @return ai_session_t** Session pointer array
 */
ai_session_t** ai_list_sessions(ai_assistant_app_t* app, size_t* count);

/**
 * @brief Send User Message
 * @param app Application pointer
 * @param message Message content
 * @return bool Send result
 */
bool ai_send_message(ai_assistant_app_t* app, const char* message);

/**
 * @brief Get AI Response
 * @param app Application pointer
 * @param prompt Prompt text
 * @param config Response configuration
 * @return char* Response content
 */
char* ai_get_response(ai_assistant_app_t* app, const char* prompt, ai_response_config_t* config);

/**
 * @brief Clear Conversation History
 * @param app Application pointer
 */
void ai_clear_history(ai_assistant_app_t* app);

/* ============================================================================
 * Smart Features API
 * ============================================================================ */

/**
 * @brief Get Text Completion Suggestions
 * @param app Application pointer
 * @param partial_text Partial text
 * @param max_suggestions Maximum suggestions
 * @return ai_completion_t** Completion suggestion array
 */
ai_completion_t** ai_get_completions(ai_assistant_app_t* app, const char* partial_text, uint32_t max_suggestions);

/**
 * @brief Translate Text
 * @param app Application pointer
 * @param text Source text
 * @param source_lang Source language
 * @param target_lang Target language
 * @return char* Translation result
 */
char* ai_translate(ai_assistant_app_t* app, const char* text, const char* source_lang, const char* target_lang);

/**
 * @brief Summarize Text
 * @param app Application pointer
 * @param text Source text
 * @param max_length Maximum length
 * @return char* Summary result
 */
char* ai_summarize(ai_assistant_app_t* app, const char* text, uint32_t max_length);

/**
 * @brief Analyze Text Sentiment
 * @param app Application pointer
 * @param text Text to analyze
 * @return float Sentiment score (-1.0 to 1.0)
 */
float ai_analyze_sentiment(ai_assistant_app_t* app, const char* text);

/**
 * @brief Generate Creative Content
 * @param app Application pointer
 * @param prompt Creative prompt
 * @param content_type Content type
 * @return char* Generated content
 */
char* ai_generate_creative(ai_assistant_app_t* app, const char* prompt, const char* content_type);

/**
 * @brief Code Analysis and Explanation
 * @param app Application pointer
 * @param code Code
 * @param language Programming language
 * @return char* Analysis result
 */
char* ai_analyze_code(ai_assistant_app_t* app, const char* code, const char* language);

/**
 * @brief Fix Code Errors
 * @param app Application pointer
 * @param code Original code
 * @param error_desc Error description
 * @return char* Fixed code
 */
char* ai_fix_code(ai_assistant_app_t* app, const char* code, const char* error_desc);

/* ============================================================================
 * Quick Reply API
 * ============================================================================ */

/**
 * @brief Add Quick Reply
 * @param app Application pointer
 * @param trigger Trigger keyword
 * @param response Response content
 * @param context Applicable context
 */
void ai_add_quick_reply(ai_assistant_app_t* app, const char* trigger, const char* response, ai_chat_type_t context);

/**
 * @brief Remove Quick Reply
 * @param app Application pointer
 * @param trigger Trigger keyword
 */
void ai_remove_quick_reply(ai_assistant_app_t* app, const char* trigger);

/**
 * @brief Get Quick Reply
 * @param app Application pointer
 * @param input Input text
 * @return ai_quick_reply_t* Matched response
 */
ai_quick_reply_t* ai_get_quick_reply(ai_assistant_app_t* app, const char* input);

/* ============================================================================
 * Smart Suggestion API
 * ============================================================================ */

/**
 * @brief Get Smart Suggestions
 * @param app Application pointer
 * @param max_count Maximum suggestion count
 * @return ai_suggestion_t** Suggestion array
 */
ai_suggestion_t** ai_get_suggestions(ai_assistant_app_t* app, uint32_t max_count);

/**
 * @brief Execute Suggestion Action
 * @param app Application pointer
 * @param suggestion Suggestion pointer
 */
void ai_execute_suggestion(ai_assistant_app_t* app, ai_suggestion_t* suggestion);

/**
 * @brief Update Suggestions Based on Context
 * @param app Application pointer
 * @param context Context text
 */
void ai_update_suggestions(ai_assistant_app_t* app, const char* context);

/* ============================================================================
 * Voice Features API
 * ============================================================================ */

/**
 * @brief Start Voice Input
 * @param app Application pointer
 * @return bool Start result
 */
bool ai_voice_start(ai_assistant_app_t* app);

/**
 * @brief Stop Voice Input
 * @param app Application pointer
 * @return char* Recognized text
 */
char* ai_voice_stop(ai_assistant_app_t* app);

/**
 * @brief Toggle Voice Input State
 * @param app Application pointer
 */
void ai_voice_toggle(ai_assistant_app_t* app);

/**
 * @brief Set Voice Configuration
 * @param app Application pointer
 * @param config Voice configuration
 */
void ai_set_voice_config(ai_assistant_app_t* app, ai_voice_config_t* config);

/* ============================================================================
 * Event Handling API
 * ============================================================================ */

/**
 * @brief Handle Text Input Event
 * @param app Application pointer
 * @param text Input text
 */
void ai_handle_text_input(ai_assistant_app_t* app, const char* text);

/**
 * @brief Handle Button Click Event
 * @param app Application pointer
 * @param button_id Button ID
 */
void ai_handle_button_click(ai_assistant_app_t* app, uint32_t button_id);

/**
 * @brief Handle Window Close Event
 * @param app Application pointer
 */
void ai_handle_window_close(ai_assistant_app_t* app);

/**
 * @brief Handle Setting Change Event
 * @param app Application pointer
 * @param setting_id Setting ID
 * @param value New value
 */
void ai_handle_setting_change(ai_assistant_app_t* app, uint32_t setting_id, void* value);

/* ============================================================================
 * State Management API
 * ============================================================================ */

/**
 * @brief Get Current State
 * @param app Application pointer
 * @return ai_state_t Current state
 */
ai_state_t ai_get_state(ai_assistant_app_t* app);

/**
 * @brief Set Current State
 * @param app Application pointer
 * @param state New state
 */
void ai_set_state(ai_assistant_app_t* app, ai_state_t state);

/**
 * @brief Get State String Description
 * @param state State
 * @return const char* State description
 */
const char* ai_get_state_string(ai_state_t state);

/**
 * @brief Get Conversation Type Name
 * @param type Conversation type
 * @return const char* Type name
 */
const char* ai_get_type_name(ai_chat_type_t type);

/* ============================================================================
 * System Integration API
 * ============================================================================ */

/**
 * @brief Execute System Command
 * @param app Application pointer
 * @param command Command
 * @return char* Execution result
 */
char* ai_execute_command(ai_assistant_app_t* app, const char* command);

/**
 * @brief Query System Information
 * @param app Application pointer
 * @param info_type Information type
 * @return char* System information
 */
char* ai_query_system(ai_assistant_app_t* app, const char* info_type);

/**
 * @brief Open File or Application
 * @param app Application pointer
 * @param path File path
 * @return bool Execution result
 */
bool ai_open_file(ai_assistant_app_t* app, const char* path);

/* ============================================================================
 * Default Configuration
 * ============================================================================ */

/**
 * @brief Get Default Response Configuration
 * @return ai_response_config_t Default configuration
 */
ai_response_config_t ai_get_default_config(void);

/**
 * @brief Get Default Voice Configuration
 * @return ai_voice_config_t Default configuration
 */
ai_voice_config_t ai_get_default_voice_config(void);

/**
 * @brief Initialize Default Quick Replies
 * @param app Application pointer
 */
void ai_init_default_quick_replies(ai_assistant_app_t* app);

/**
 * @brief Initialize Default Smart Suggestions
 * @param app Application pointer
 */
void ai_init_default_suggestions(ai_assistant_app_t* app);

#endif /* AI_ASSISTANT_H */
