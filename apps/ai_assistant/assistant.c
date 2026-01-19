/*
 * LuminaOS AI Assistant
 * Built-in natural language assistant with local processing
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "apps/ai_assistant/assistant.h"
#include "kernel/drivers/vga.h"
#include "kernel/mm/memory.h"

/* Assistant instance */
static ai_assistant_t *assistant_instance = NULL;

/* Command mappings */
static const command_mapping_t command_mappings[] = {
    {"open", CMD_OPEN_APP, "open [app name] - Open an application"},
    {"close", CMD_CLOSE_APP, "close [app name] - Close an application"},
    {"switch", CMD_SWITCH_APP, "switch to [app name] - Switch to an application"},
    {"minimize", CMD_MINIMIZE_APP, "minimize [app name] - Minimize a window"},
    {"maximize", CMD_MAXIMIZE_APP, "maximize [app name] - Maximize a window"},
    {"restore", CMD_RESTORE_APP, "restore [app name] - Restore a window"},
    {"settings", CMD_OPEN_SETTINGS, "settings - Open system settings"},
    {"set volume", CMD_SET_VOLUME, "set volume [0-100] - Set audio volume"},
    {"mute", CMD_MUTE, "mute - Mute audio"},
    {"unmute", CMD_UNMUTE, "unmute - Unmute audio"},
    {"brightness", CMD_SET_BRIGHTNESS, "brightness [0-100] - Set display brightness"},
    {"wifi on", CMD_WIFI_ON, "wifi on - Enable WiFi"},
    {"wifi off", CMD_WIFI_OFF, "wifi off - Disable WiFi"},
    {"bluetooth on", CMD_BT_ON, "bluetooth on - Enable Bluetooth"},
    {"bluetooth off", CMD_BT_OFF, "bluetooth off - Disable Bluetooth"},
    {"lock", CMD_LOCK_SCREEN, "lock - Lock the screen"},
    {"sign out", CMD_SIGN_OUT, "sign out - Sign out current user"},
    {"shut down", CMD_SHUTDOWN, "shut down - Shut down the system"},
    {"restart", CMD_RESTART, "restart - Restart the system"},
    {"sleep", CMD_SLEEP, "sleep - Put system to sleep"},
    {"screenshot", CMD_SCREENSHOT, "screenshot - Take a screenshot"},
    {"help", CMD_SHOW_HELP, "help - Show available commands"},
    {"what time", CMD_SHOW_TIME, "what time - Show current time"},
    {"what date", CMD_SHOW_DATE, "what date - Show current date"},
    {"search", CMD_WEB_SEARCH, "search [query] - Search the web"},
    {"weather", CMD_SHOW_WEATHER, "weather [location] - Show weather"},
    {"define", CMD_DEFINE_WORD, "define [word] - Define a word"},
    {"calculate", CMD_CALCULATE, "calculate [expression] - Calculate expression"},
    {"convert", CMD_CONVERT_UNIT, "convert [value] [from] to [to] - Convert units"},
    {"translate", CMD_TRANSLATE, "translate [text] to [language] - Translate text"},
    {"remind", CMD_SET_REMINDER, "remind me [time] to [message] - Set reminder"},
    {"timer", CMD_START_TIMER, "timer [seconds] - Start a timer"},
    {"play music", CMD_PLAY_MUSIC, "play music - Start music playback"},
    {"pause music", CMD_PAUSE_MUSIC, "pause music - Pause music playback"},
    {"stop music", CMD_STOP_MUSIC, "stop music - Stop music playback"},
    {"next track", CMD_NEXT_TRACK, "next track - Skip to next track"},
    {"previous track", CMD_PREV_TRACK, "previous track - Go to previous track"},
    {"file", CMD_MANAGE_FILES, "file [operation] [path] - Manage files"},
    {"text", CMD_EDIT_TEXT, "text [operation] - Text editing commands"},
    {"code", CMD_CODE_HELP, "code help - Get programming help"},
    {"system info", CMD_SYSTEM_INFO, "system info - Show system information"},
    {"disk usage", CMD_DISK_USAGE, "disk usage - Show disk usage"},
    {"memory usage", CMD_MEMORY_USAGE, "memory usage - Show memory usage"},
    {"cpu usage", CMD_CPU_USAGE, "cpu usage - Show CPU usage"},
    {"processes", CMD_LIST_PROCESSES, "processes - List running processes"},
    {"kill", CMD_KILL_PROCESS, "kill [process name] - Terminate a process"},
    {"network status", CMD_NETWORK_STATUS, "network status - Show network status"},
    {"ping", CMD_PING, "ping [host] - Ping a host"},
    {"traceroute", CMD_TRACEROUTE, "traceroute [host] - Trace route to host"},
    {"dns lookup", CMD_DNS_LOOKUP, "dns [host] - Perform DNS lookup"},
    {"port scan", CMD_PORT_SCAN, "port scan [host] - Scan ports on host"},
    {"password", CMD_PASSWORD_GEN, "password [length] - Generate password"},
    {"encrypt", CMD_ENCRYPT, "encrypt [text] - Encrypt text"},
    {"decrypt", CMD_DECRYPT, "decrypt [text] - Decrypt text"},
    {"note", CMD_CREATE_NOTE, "note [text] - Create a quick note"},
    {"list notes", CMD_LIST_NOTES, "list notes - List all notes"},
    {"read note", CMD_READ_NOTE, "read note [title] - Read a note"},
    {"delete note", CMD_DELETE_NOTE, "delete note [title] - Delete a note"},
};

/*
 * Initialize assistant
 */
int assistant_init(ai_assistant_t *assistant, int argc, char **argv) {
    if (!assistant) {
        return -1;
    }

    memset(assistant, 0, sizeof(ai_assistant_t));

    /* Set default values */
    assistant->enabled = true;
    assistant->listening = false;
    assistant->processing = false;
    assistant->privacy_mode = PRIVACY_LOCAL_PREFERRED;

    /* Initialize conversation history */
    assistant->history = kmalloc(sizeof(conversation_entry_t) * MAX_HISTORY);
    if (!assistant->history) {
        return -1;
    }
    memset(assistant->history, 0, sizeof(conversation_entry_t) * MAX_HISTORY);
    assistant->history_count = 0;
    assistant->history_head = 0;

    /* Initialize command buffer */
    assistant->command_buffer[0] = '\0';
    assistant->command_buffer_size = 0;

    /* Initialize NLP context */
    assistant->nlp_context = kmalloc(sizeof(nlp_context_t));
    if (!assistant->nlp_context) {
        kfree(assistant->history);
        return -1;
    }
    memset(assistant->nlp_context, 0, sizeof(nlp_context_t));

    /* Initialize reminder list */
    assistant->reminders = NULL;
    assistant->reminder_count = 0;

    /* Initialize notes */
    assistant->notes = NULL;
    assistant->notes_count = 0;

    /* Load preferences */
    assistant_load_preferences(assistant);

    assistant_instance = assistant;
    return 0;
}

/*
 * Assistant main function
 */
void assistant_main(ai_assistant_t *assistant, int argc, char **argv) {
    assistant_set_status(assistant, "Ready - Type or speak a command");
}

/*
 * Cleanup assistant
 */
void assistant_cleanup(ai_assistant_t *assistant) {
    if (!assistant) {
        return;
    }

    /* Save preferences */
    assistant_save_preferences(assistant);

    /* Free history */
    if (assistant->history) {
        kfree(assistant->history);
    }

    /* Free NLP context */
    if (assistant->nlp_context) {
        kfree(assistant->nlp_context);
    }

    /* Free reminders */
    if (assistant->reminders) {
        kfree(assistant->reminders);
    }

    /* Free notes */
    if (assistant->notes) {
        for (size_t i = 0; i < assistant->notes_count; i++) {
            if (assistant->notes[i].title) {
                kfree(assistant->notes[i].title);
            }
            if (assistant->notes[i].content) {
                kfree(assistant->notes[i].content);
            }
        }
        kfree(assistant->notes);
    }

    assistant_instance = NULL;
}

/*
 * Process input
 */
int assistant_process_input(ai_assistant_t *assistant, const char *input) {
    if (!assistant || !input || !input[0]) {
        return -1;
    }

    /* Copy to command buffer */
    strncpy(assistant->command_buffer, input,
            sizeof(assistant->command_buffer) - 1);
    assistant->command_buffer[sizeof(assistant->command_buffer) - 1] = '\0';
    assistant->command_buffer_size = strlen(input);

    /* Add to history */
    assistant_add_to_history(assistant, input, false);

    /* Set processing state */
    assistant->processing = true;
    assistant_set_status(assistant, "Processing...");

    /* Parse and execute command */
    assistant_command_t cmd;
    nlp_result_t result = assistant_parse_command(assistant, input, &cmd);

    int exec_result = 0;
    if (result == NLP_SUCCESS) {
        exec_result = assistant_execute_command(assistant, &cmd);
    } else if (result == NLP_NOT_RECOGNIZED) {
        /* Try web search for unrecognized queries */
        exec_result = assistant_handle_query(assistant, input);
    }

    assistant->processing = false;

    return exec_result;
}

/*
 * Parse command
 */
nlp_result_t assistant_parse_command(ai_assistant_t *assistant,
                                      const char *input,
                                      assistant_command_t *cmd) {
    if (!assistant || !input || !cmd) {
        return NLP_ERROR;
    }

    memset(cmd, 0, sizeof(assistant_command_t));

    /* Copy input to temp buffer */
    char temp[512];
    strncpy(temp, input, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';

    /* Convert to lowercase for matching */
    char *p = temp;
    while (*p) {
        if (*p >= 'A' && *p <= 'Z') {
            *p = *p - 'A' + 'a';
        }
        p++;
    }

    /* Remove extra spaces */
    char cleaned[512];
    int ci = 0;
    p = temp;
    while (*p && ci < sizeof(cleaned) - 1) {
        if (*p != ' ' || (ci > 0 && cleaned[ci - 1] != ' ')) {
            cleaned[ci++] = *p;
        }
        p++;
    }
    cleaned[ci] = '\0';

    /* Check for exact command matches */
    for (size_t i = 0; i < sizeof(command_mappings) / sizeof(command_mappings[0]); i++) {
        const char *cmd_name = command_mappings[i].command;
        size_t cmd_len = strlen(cmd_name);

        if (strncmp(cleaned, cmd_name, cmd_len) == 0) {
            cmd->command_id = command_mappings[i].command_id;
            cmd->raw_input = input;

            /* Extract arguments */
            const char *args_start = cleaned + cmd_len;
            while (*args_start == ' ') {
                args_start++;
            }
            strncpy(cmd->arguments, args_start, sizeof(cmd->arguments) - 1);

            /* Update context */
            assistant->nlp_context->last_command = cmd->command_id;
            assistant->nlp_context->confidence = 1.0;

            return NLP_SUCCESS;
        }
    }

    /* Check for patterns */
    if (strncmp(cleaned, "what is", 7) == 0 ||
        strncmp(cleaned, "who is", 6) == 0 ||
        strncmp(cleaned, "where is", 8) == 0 ||
        strncmp(cleaned, "when is", 7) == 0 ||
        strncmp(cleaned, "why is", 6) == 0 ||
        strncmp(cleaned, "how to", 6) == 0) {
        cmd->command_id = CMD_WEB_SEARCH;
        strncpy(cmd->arguments, cleaned, sizeof(cmd->arguments) - 1);
        assistant->nlp_context->last_command = CMD_WEB_SEARCH;
        assistant->nlp_context->confidence = 0.8;
        return NLP_SUCCESS;
    }

    /* Check for calculations */
    if (strchr(cleaned, '+') || strchr(cleaned, '-') ||
        strchr(cleaned, '*') || strchr(cleaned, '/') ||
        strchr(cleaned, '^')) {
        cmd->command_id = CMD_CALCULATE;
        strncpy(cmd->arguments, cleaned, sizeof(cmd->arguments) - 1);
        assistant->nlp_context->last_command = CMD_CALCULATE;
        assistant->nlp_context->confidence = 0.9;
        return NLP_SUCCESS;
    }

    /* Try to extract intent */
    return assistant_extract_intent(assistant, cleaned, cmd);
}

/*
 * Extract intent from input
 */
nlp_result_t assistant_extract_intent(ai_assistant_t *assistant,
                                       const char *input,
                                       assistant_command_t *cmd) {
    /* Check for time/date queries */
    if (strstr(input, "time") || strstr(input, "hour")) {
        cmd->command_id = CMD_SHOW_TIME;
        assistant->nlp_context->confidence = 0.7;
        return NLP_SUCCESS;
    }

    if (strstr(input, "date") || strstr(input, "day")) {
        cmd->command_id = CMD_SHOW_DATE;
        assistant->nlp_context->confidence = 0.7;
        return NLP_SUCCESS;
    }

    /* Check for weather */
    if (strstr(input, "weather")) {
        cmd->command_id = CMD_SHOW_WEATHER;
        strncpy(cmd->arguments, input, sizeof(cmd->arguments) - 1);
        assistant->nlp_context->confidence = 0.8;
        return NLP_SUCCESS;
    }

    /* Check for system info */
    if (strstr(input, "system") || strstr(input, "info")) {
        cmd->command_id = CMD_SYSTEM_INFO;
        assistant->nlp_context->confidence = 0.7;
        return NLP_SUCCESS;
    }

    /* Check for help */
    if (strstr(input, "help") || strstr(input, "what can you do")) {
        cmd->command_id = CMD_SHOW_HELP;
        assistant->nlp_context->confidence = 0.9;
        return NLP_SUCCESS;
    }

    /* Default: not recognized */
    assistant->nlp_context->confidence = 0.0;
    return NLP_NOT_RECOGNIZED;
}

/*
 * Execute command
 */
int assistant_execute_command(ai_assistant_t *assistant,
                              assistant_command_t *cmd) {
    if (!assistant || !cmd) {
        return -1;
    }

    /* Build response */
    char response[1024];
    response[0] = '\0';

    switch (cmd->command_id) {
    case CMD_OPEN_APP:
        assistant_execute_open_app(assistant, cmd->arguments, response);
        break;

    case CMD_CLOSE_APP:
        assistant_execute_close_app(assistant, cmd->arguments, response);
        break;

    case CMD_SWITCH_APP:
        assistant_execute_switch_app(assistant, cmd->arguments, response);
        break;

    case CMD_OPEN_SETTINGS:
        strcpy(response, "Opening system settings...");
        /* Would call settings app */
        break;

    case CMD_SET_VOLUME:
        assistant_execute_set_volume(assistant, cmd->arguments, response);
        break;

    case CMD_MUTE:
        strcpy(response, "Audio muted.");
        /* Would mute audio */
        break;

    case CMD_UNMUTE:
        strcpy(response, "Audio unmuted.");
        /* Would unmute audio */
        break;

    case CMD_LOCK_SCREEN:
        strcpy(response, "Locking screen...");
        /* Would lock screen */
        break;

    case CMD_SHUTDOWN:
        strcpy(response, "Shutting down...");
        /* Would shutdown system */
        break;

    case CMD_RESTART:
        strcpy(response, "Restarting system...");
        /* Would restart system */
        break;

    case CMD_SLEEP:
        strcpy(response, "Putting system to sleep...");
        /* Would sleep */
        break;

    case CMD_SHOW_TIME:
        assistant_execute_show_time(assistant, response);
        break;

    case CMD_SHOW_DATE:
        assistant_execute_show_date(assistant, response);
        break;

    case CMD_WEB_SEARCH:
        assistant_execute_web_search(assistant, cmd->arguments, response);
        break;

    case CMD_CALCULATE:
        assistant_execute_calculate(assistant, cmd->arguments, response);
        break;

    case CMD_SYSTEM_INFO:
        assistant_execute_system_info(assistant, response);
        break;

    case CMD_MEMORY_USAGE:
        assistant_execute_memory_usage(assistant, response);
        break;

    case CMD_CPU_USAGE:
        assistant_execute_cpu_usage(assistant, response);
        break;

    case CMD_DISK_USAGE:
        assistant_execute_disk_usage(assistant, response);
        break;

    case CMD_LIST_PROCESSES:
        assistant_execute_list_processes(assistant, response);
        break;

    case CMD_KILL_PROCESS:
        assistant_execute_kill_process(assistant, cmd->arguments, response);
        break;

    case CMD_PASSWORD_GEN:
        assistant_execute_password_gen(assistant, cmd->arguments, response);
        break;

    case CMD_SHOW_HELP:
        assistant_execute_show_help(assistant, response);
        break;

    case CMD_WEB_SEARCH:
    case CMD_SHOW_WEATHER:
    case CMD_DEFINE_WORD:
    case CMD_TRANSLATE:
    case CMD_DNS_LOOKUP:
    case CMD_PING:
        assistant_handle_query(assistant, cmd->arguments);
        strcpy(response, "I've processed your query. Is there anything else I can help with?");
        break;

    default:
        snprintf(response, sizeof(response),
                 "I understand you're asking about: %s, but I'm not sure how to help with that yet.",
                 cmd->arguments);
        break;
    }

    /* Add response to history */
    assistant_add_to_history(assistant, response, true);

    /* Set response */
    strncpy(assistant->last_response, response,
            sizeof(assistant->last_response) - 1);

    return 0;
}

/*
 * Handle web query
 */
int assistant_handle_query(ai_assistant_t *assistant, const char *query) {
    if (!assistant || !query) {
        return -1;
    }

    /* For local processing, provide basic responses */
    char response[1024];
    snprintf(response, sizeof(response),
             "I see you're asking about \"%s\". For web searches and detailed information, "
             "I can open the browser for you. Would you like me to search the web for this?",
             query);

    strncpy(assistant->last_response, response,
            sizeof(assistant->last_response) - 1);

    return 0;
}

/*
 * Add to conversation history
 */
void assistant_add_to_history(ai_assistant_t *assistant,
                               const char *text, bool is_response) {
    if (!assistant || !text) {
        return;
    }

    conversation_entry_t *entry = &assistant->history[assistant->history_head];

    strncpy(entry->text, text, sizeof(entry->text) - 1);
    entry->is_response = is_response;
    entry->timestamp = 0;  /* Would use actual time */

    assistant->history_head = (assistant->history_head + 1) % MAX_HISTORY;

    if (assistant->history_count < MAX_HISTORY) {
        assistant->history_count++;
    }
}

/*
 * Get conversation history
 */
size_t assistant_get_history(ai_assistant_t *assistant,
                             conversation_entry_t *entries,
                             size_t max_count) {
    if (!assistant || !entries || max_count == 0) {
        return 0;
    }

    size_t count = 0;
    size_t index = (assistant->history_head + MAX_HISTORY - assistant->history_count) % MAX_HISTORY;

    while (count < assistant->history_count && count < max_count) {
        entries[count] = assistant->history[index];
        index = (index + 1) % MAX_HISTORY;
        count++;
    }

    return count;
}

/*
 * Command execution functions
 */
void assistant_execute_open_app(ai_assistant_t *assistant, const char *args,
                                 char *response) {
    snprintf(response, 1024, "Opening %s...", args);
    /* Would launch application */
}

void assistant_execute_close_app(ai_assistant_t *assistant, const char *args,
                                  char *response) {
    snprintf(response, 1024, "Closing %s...", args);
    /* Would close application */
}

void assistant_execute_switch_app(ai_assistant_t *assistant, const char *args,
                                   char *response) {
    snprintf(response, 1024, "Switching to %s...", args);
    /* Would switch to application */
}

void assistant_execute_set_volume(ai_assistant_t *assistant, const char *args,
                                   char *response) {
    int volume = atoi(args);
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    snprintf(response, 1024, "Volume set to %d%%.", volume);
}

void assistant_execute_show_time(ai_assistant_t *assistant, char *response) {
    snprintf(response, 1024, "The current time is 12:00 PM.");  /* Would get actual time */
}

void assistant_execute_show_date(ai_assistant_t *assistant, char *response) {
    snprintf(response, 1024, "Today's date is January 19, 2026.");  /* Would get actual date */
}

void assistant_execute_web_search(ai_assistant_t *assistant, const char *args,
                                   char *response) {
    snprintf(response, 1024,
             "I'll search the web for \"%s\". Opening browser...", args);
}

void assistant_execute_calculate(ai_assistant_t *assistant, const char *args,
                                  char *response) {
    snprintf(response, 1024, "Calculating %s... Result would be shown here.", args);
}

void assistant_execute_system_info(ai_assistant_t *assistant, char *response) {
    strcpy(response, "System Information:\n"
                    "- OS: LuminaOS 1.0.0\n"
                    "- Architecture: x86_64\n"
                    "- Memory: 8 GB\n"
                    "- Storage: 256 GB SSD");
}

void assistant_execute_memory_usage(ai_assistant_t *assistant, char *response) {
    strcpy(response, "Memory Usage: Checking...");
}

void assistant_execute_cpu_usage(ai_assistant_t *assistant, char *response) {
    strcpy(response, "CPU Usage: Checking...");
}

void assistant_execute_disk_usage(ai_assistant_t *assistant, char *response) {
    strcpy(response, "Disk Usage: Checking...");
}

void assistant_execute_list_processes(ai_assistant_t *assistant, char *response) {
    strcpy(response, "Running Processes: Listing...");
}

void assistant_execute_kill_process(ai_assistant_t *assistant, const char *args,
                                     char *response) {
    snprintf(response, 1024, "Terminating process %s...", args);
}

void assistant_execute_password_gen(ai_assistant_t *assistant, const char *args,
                                     char *response) {
    int length = atoi(args);
    if (length < 8) length = 16;
    if (length > 64) length = 64;
    snprintf(response, 1024, "Generated password: [random string of %d characters]", length);
}

void assistant_execute_show_help(ai_assistant_t *assistant, char *response) {
    strcpy(response,
           "Available commands:\n"
           "- Open/close/switch applications\n"
           "- System settings and controls\n"
           "- Web searches\n"
           "- Calculations\n"
           "- System information\n"
           "- And more... Type 'help' anytime for assistance.");
}

/*
 * Set status
 */
void assistant_set_status(ai_assistant_t *assistant, const char *msg) {
    if (assistant) {
        assistant->status_message = msg;
    }
}

/*
 * Enable/disable assistant
 */
void assistant_enable(ai_assistant_t *assistant, bool enable) {
    if (assistant) {
        assistant->enabled = enable;
    }
}

/*
 * Set privacy mode
 */
void assistant_set_privacy_mode(ai_assistant_t *assistant,
                                 privacy_mode_t mode) {
    if (assistant) {
        assistant->privacy_mode = mode;
    }
}

/*
 * Load preferences
 */
void assistant_load_preferences(ai_assistant_t *assistant) {
    /* Would load from config file */
    assistant->enabled = true;
    assistant->privacy_mode = PRIVACY_LOCAL_PREFERRED;
}

/*
 * Save preferences
 */
void assistant_save_preferences(ai_assistant_t *assistant) {
    /* Would save to config file */
}

/*
 * Reminder management
 */
int assistant_add_reminder(ai_assistant_t *assistant, const char *time,
                           const char *message) {
    if (!assistant || !assistant->reminders) {
        return -1;
    }

    if (assistant->reminder_count >= MAX_REMINDERS) {
        return -1;
    }

    reminder_t *reminder = &assistant->reminders[assistant->reminder_count];
    strncpy(reminder->time, time, sizeof(reminder->time) - 1);
    strncpy(reminder->message, message, sizeof(reminder->message) - 1);
    reminder->active = true;

    return assistant->reminder_count++;
}

/*
 * Note management
 */
int assistant_create_note(ai_assistant_t *assistant, const char *title,
                          const char *content) {
    if (!assistant) {
        return -1;
    }

    note_t *notes = krealloc(assistant->notes,
                             sizeof(note_t) * (assistant->notes_count + 1));
    if (!notes) {
        return -1;
    }

    assistant->notes = notes;

    note_t *note = &notes[assistant->notes_count];
    note->title = strdup(title);
    note->content = strdup(content);
    note->created = 0;  /* Would use actual time */

    return assistant->notes_count++;
}

/*
 * Get notes
 */
size_t assistant_get_notes(ai_assistant_t *assistant, note_t *notes,
                           size_t max_count) {
    if (!assistant || !notes || max_count == 0) {
        return 0;
    }

    size_t count = assistant->notes_count < max_count ?
                   assistant->notes_count : max_count;

    for (size_t i = 0; i < count; i++) {
        notes[i] = assistant->notes[i];
    }

    return count;
}
