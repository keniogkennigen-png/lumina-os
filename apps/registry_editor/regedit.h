/**
 * @file regedit.h
 * @brief Registry Editor Header File
 *
 * This file defines the public interface for the system registry editor,
 * providing registry viewing, editing, and management functionality.
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef REGEDIT_H
#define REGEDIT_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/* ============================================================================
 * Registry Value Type Constants
 * ============================================================================ */

#define REG_NONE             0   /**< No type */
#define REG_SZ               1   /**< String */
#define REG_EXPAND_SZ        2   /**< Expandable string */
#define REG_BINARY           3   /**< Binary */
#define REG_DWORD            4   /**< 32-bit integer */
#define REG_DWORD_LITTLE_ENDIAN  4   /**< 32-bit little-endian integer */
#define REG_DWORD_BIG_ENDIAN     5   /**< 32-bit big-endian integer */
#define REG_LINK             6   /**< Symbolic link */
#define REG_MULTI_SZ         7   /**< Multi-string */
#define REG_RESOURCE_LIST    8   /**< Resource list */
#define REG_FULL_RESOURCE_DESCRIPTOR 9   /**< Full resource descriptor */
#define REG_RESOURCE_REQUIREMENTS_LIST 10 /**< Resource requirements list */
#define REG_QWORD            11  /**< 64-bit integer */
#define REG_QWORD_LITTLE_ENDIAN 11  /**< 64-bit little-endian integer */

/* ============================================================================
 * Predefined Registry Root Keys
 * ============================================================================ */

#define HKEY_CLASSES_ROOT        ((void*)1)
#define HKEY_CURRENT_USER        ((void*)2)
#define HKEY_LOCAL_MACHINE       ((void*)3)
#define HKEY_USERS               ((void*)4)
#define HKEY_CURRENT_CONFIG      ((void*)5)
#define HKEY_DYN_DATA            ((void*)6)

/**
 * @brief Registry Value Structure
 */
typedef struct {
    char name[256];                       /**< Value name */
    uint32_t type;                        /**< Value type */
    uint8_t* data;                        /**< Value data (raw) */
    uint32_t data_size;                   /**< Data size */
    uint32_t dword_value;                 /**< DWORD value */
    uint64_t qword_value;                 /**< QWORD value */
    char* string_value;                   /**< String value */
    char** multi_strings;                 /**< Multi-string value */
    int string_count;                     /**< String count */
} reg_value_t;

/**
 * @brief Registry Key Structure
 */
typedef struct {
    char name[256];                       /**< Key name */
    char path[512];                       /**< Full path */
    void* parent_key;                     /**< Parent key pointer */
    reg_value_t* values;                  /**< Value list */
    int value_count;                      /**< Value count */
    char** subkeys;                       /**< Subkey name list */
    int subkey_count;                     /**< Subkey count */
    uint32_t class_name[256];             /**< Class name */
    uint32_t last_modified;               /**< Last modified time (timestamp) */
    uint32_t security_descriptor;         /**< Security descriptor */
    uint32_t security_mask;               /**< Security mask */
    uint32_t volatile_flags;              /**< Volatile flags */
} reg_key_t;

/**
 * @brief Registry File Structure
 */
typedef struct {
    reg_key_t* root_key;                  /**< Root key */
    char file_path[512];                  /**< File path */
    bool is_modified;                     /**< Modified flag */
    uint32_t file_size;                   /**< File size */
    uint32_t key_count;                   /**< Key count */
    uint32_t value_count;                 /**< Value count */
} reg_file_t;

/**
 * @brief Export Options Structure
 */
typedef struct {
    bool export_range;                    /**< Export range */
    reg_key_t* start_key;                 /**< Start key */
    bool export_data;                     /**< Export data */
    bool export_permissions;              /**< Export permissions */
    bool unicode_format;                  /**< Unicode format */
    bool include_timestamp;               /**< Include timestamp */
} export_options_t;

/**
 * @brief Search Options Structure
 */
typedef struct {
    bool search_keys;                     /**< Search keys */
    bool search_values;                   /**< Search values */
    bool search_data;                     /**< Search data */
    bool match_case;                      /**< Match case */
    bool match_whole_string;              /**< Whole word match */
    bool use_regex;                       /**< Use regular expression */
    uint32_t max_results;                 /**< Maximum results */
} search_options_t;

/**
 * @brief Search Result Structure
 */
typedef struct {
    reg_key_t* key;                       /**< Parent key */
    char key_path[512];                   /**< Key path */
    char value_name[256];                 /**< Value name (if found in value) */
    uint8_t* data;                        /**< Data pointer */
    uint32_t data_offset;                 /**< Data offset */
    uint32_t line_number;                 /**< Line number (for display) */
} search_result_t;

/**
 * @brief Favorites Item Structure
 */
typedef struct {
    char name[128];                       /**< Display name */
    char path[512];                       /**< Registry path */
    char description[256];                /**< Description */
    uint32_t timestamp;                   /**< Added time */
} reg_favorite_t;

/**
 * @brief Permission Structure
 */
typedef struct {
    char user[128];                       /**< User name */
    uint32_t read_permission;             /**< Read permission */
    uint32_t write_permission;            /**< Write permission */
    uint32_t delete_permission;           /**< Delete permission */
    uint32_t set_permission;              /**< Set permission */
} reg_permission_t;

/**
 * @brief Registry Editor Application Structure
 */
typedef struct {
    void* internal;                       /**< Internal data */
    app_window_t* window;                 /**< Main window */
    app_widget_t* tree_view;              /**< Tree view */
    app_widget_t* list_view;              /**< List view */
    app_widget_t* status_bar;             /**< Status bar */
    app_widget_t* toolbar;                /**< Toolbar */
    app_widget_t* address_bar;            /**< Address bar */
    app_widget_t* search_box;             /**< Search box */
    app_widget_t* search_results;         /**< Search results */
    app_widget_t* favorites_menu;         /**< Favorites menu */

    reg_key_t* current_key;               /**< Currently selected key */
    reg_key_t* clipboard_key;             /**< Clipboard key */
    reg_value_t* clipboard_value;         /**< Clipboard value */
    char current_path[512];               /**< Current path */
    char search_path[512];                /**< Search path */

    reg_favorite_t* favorites;            /**< Favorites list */
    int favorite_count;                   /**< Favorites count */
    int max_favorites;                    /**< Maximum favorites */

    reg_file_t* current_file;             /**< Currently open registry file */

    search_result_t* search_results;      /**< Search results list */
    int search_result_count;              /**< Search result count */
    int current_search_index;             /**< Current search result index */

    bool show_hidden_keys;                /**< Show hidden keys */
    bool show_system_keys;                /**< Show system keys */
    bool confirm_delete;                  /**< Confirm on delete */
    bool confirm_modify;                  /**< Confirm on modify */
    bool auto_refresh;                    /**< Auto refresh */
} regedit_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Create Registry Editor
 * @return regedit_t* Editor pointer
 */
regedit_t* regedit_create(void);

/**
 * @brief Destroy Registry Editor
 * @param re Editor pointer
 */
void regedit_destroy(regedit_t* re);

/**
 * @brief Run Registry Editor
 * @param re Editor pointer
 */
void regedit_run(regedit_t* re);

/**
 * @brief Quick Start Registry Editor
 */
void regedit_quick_start(void);

/* ============================================================================
 * Key Management API
 * ============================================================================ */

/**
 * @brief Open Registry Path
 * @param re Editor pointer
 * @param path Registry path
 * @return reg_key_t* Opened key pointer
 */
reg_key_t* regedit_open_key(regedit_t* re, const char* path);

/**
 * @brief Close Key
 * @param re Editor pointer
 * @param key Key pointer
 */
void regedit_close_key(regedit_t* re, reg_key_t* key);

/**
 * @brief Create New Key
 * @param re Editor pointer
 * @param parent_key Parent key
 * @param name New key name
 * @return reg_key_t* Created new key
 */
reg_key_t* regedit_create_key(regedit_t* re, reg_key_t* parent_key, const char* name);

/**
 * @brief Delete Key
 * @param re Editor pointer
 * @param parent_key Parent key
 * @param name Key name
 * @param recursive Recursive delete flag
 * @return bool Delete result
 */
bool regedit_delete_key(regedit_t* re, reg_key_t* parent_key, const char* name, bool recursive);

/**
 * @brief Rename Key
 * @param re Editor pointer
 * @param key Key pointer
 * @param new_name New name
 * @return bool Rename result
 */
bool regedit_rename_key(regedit_t* re, reg_key_t* key, const char* new_name);

/**
 * @brief Copy Key
 * @param re Editor pointer
 * @param source_key Source key
 * @param dest_key Destination key
 * @param name Key name
 * @return bool Copy result
 */
bool regedit_copy_key(regedit_t* re, reg_key_t* source_key, reg_key_t* dest_key, const char* name);

/**
 * @brief Get Subkey List
 * @param re Editor pointer
 * @param key Key pointer
 * @param count Output subkey count
 * @return char** Subkey name pointer array
 */
char** regedit_get_subkeys(regedit_t* re, reg_key_t* key, int* count);

/**
 * @brief Expand All Subkeys
 * @param re Editor pointer
 * @param key Key pointer
 */
void regedit_expand_all(regedit_t* re, reg_key_t* key);

/* ============================================================================
 * Value Management API
 * ============================================================================ */

/**
 * @brief Get Value List
 * @param re Editor pointer
 * @param key Key pointer
 * @param count Output value count
 * @return reg_value_t** Value pointer array
 */
reg_value_t** regedit_get_values(regedit_t* re, reg_key_t* key, int* count);

/**
 * @brief Get Value
 * @param re Editor pointer
 * @param key Key pointer
 * @param name Value name
 * @return reg_value_t* Value pointer
 */
reg_value_t* regedit_get_value(regedit_t* re, reg_key_t* key, const char* name);

/**
 * @brief Set String Value
 * @param re Editor pointer
 * @param key Key pointer
 * @param name Value name
 * @param data String data
 * @return bool Set result
 */
bool regedit_set_string_value(regedit_t* re, reg_key_t* key, const char* name, const char* data);

/**
 * @brief Set DWORD Value
 * @param re Editor pointer
 * @param key Key pointer
 * @param name Value name
 * @param data DWORD data
 * @return bool Set result
 */
bool regedit_set_dword_value(regedit_t* re, reg_key_t* key, const char* name, uint32_t data);

/**
 * @brief Set Binary Value
 * @param re Editor pointer
 * @param key Key pointer
 * @param name Value name
 * @param data Binary data
 * @param size Data size
 * @return bool Set result
 */
bool regedit_set_binary_value(regedit_t* re, reg_key_t* key, const char* name,
                               const uint8_t* data, uint32_t size);

/**
 * @brief Set Multi-String Value
 * @param re Editor pointer
 * @param key Key pointer
 * @param name Value name
 * @param strings String array
 * @param count String count
 * @return bool Set result
 */
bool regedit_set_multi_string_value(regedit_t* re, reg_key_t* key, const char* name,
                                     char** strings, int count);

/**
 * @brief Delete Value
 * @param re Editor pointer
 * @param key Key pointer
 * @param name Value name
 * @return bool Delete result
 */
bool regedit_delete_value(regedit_t* re, reg_key_t* key, const char* name);

/**
 * @brief Rename Value
 * @param re Editor pointer
 * @param key Key pointer
 * @param old_name Old name
 * @param new_name New name
 * @return bool Rename result
 */
bool regedit_rename_value(regedit_t* re, reg_key_t* key, const char* old_name, const char* new_name);

/**
 * @brief Copy Value
 * @param re Editor pointer
 * @param source_key Source key
 * @param value_name Value name
 * @param dest_key Destination key
 * @return bool Copy result
 */
bool regedit_copy_value(regedit_t* re, reg_key_t* source_key, const char* value_name,
                         reg_key_t* dest_key);

/* ============================================================================
 * Clipboard API
 * ============================================================================ */

/**
 * @brief Copy Key to Clipboard
 * @param re Editor pointer
 * @param key Key pointer
 * @return bool Copy result
 */
bool regedit_copy_key_to_clipboard(regedit_t* re, reg_key_t* key);

/**
 * @brief Paste Key from Clipboard
 * @param re Editor pointer
 * @param parent_key Parent key
 * @return reg_key_t* Pasted key
 */
reg_key_t* regedit_paste_key_from_clipboard(regedit_t* re, reg_key_t* parent_key);

/**
 * @brief Copy Value to Clipboard
 * @param re Editor pointer
 * @param key Key pointer
 * @param value_name Value name
 * @return bool Copy result
 */
bool regedit_copy_value_to_clipboard(regedit_t* re, reg_key_t* key, const char* value_name);

/**
 * @brief Paste Value from Clipboard
 * @param re Editor pointer
 * @param key Key pointer
 * @return bool Paste result
 */
bool regedit_paste_value_from_clipboard(regedit_t* re, reg_key_t* key);

/**
 * @brief Clear Clipboard
 * @param re Editor pointer
 */
void regedit_clear_clipboard(regedit_t* re);

/* ============================================================================
 * Search API
 * ============================================================================ */

/**
 * @brief Execute Search
 * @param re Editor pointer
 * @param query Search query
 * @param options Search options
 * @return int Search result count
 */
int regedit_search(regedit_t* re, const char* query, search_options_t* options);

/**
 * @brief Get Search Result
 * @param re Editor pointer
 * @param index Result index
 * @return search_result_t* Search result pointer
 */
search_result_t* regedit_get_search_result(regedit_t* re, int index);

/**
 * @brief Clear Search Results
 * @param re Editor pointer
 */
void regedit_clear_search(regedit_t* re);

/**
 * @brief Go to Search Result
 * @param re Editor pointer
 * @param index Result index
 */
void regedit_goto_search_result(regedit_t* re, int index);

/**
 * @brief Get Search Result Count
 * @param re Editor pointer
 * @return int Result count
 */
int regedit_get_search_count(regedit_t* re);

/* ============================================================================
 * Import/Export API
 * ============================================================================ */

/**
 * @brief Export Registry File
 * @param re Editor pointer
 * @param filepath Output file path
 * @param options Export options
 * @return bool Export result
 */
bool regedit_export(regedit_t* re, const char* filepath, export_options_t* options);

/**
 * @brief Import Registry File
 * @param re Editor pointer
 * @param filepath Input file path
 * @return bool Import result
 */
bool regedit_import(regedit_t* re, const char* filepath);

/**
 * @brief Compare Registry Files
 * @param re Editor pointer
 * @param file1 First file
 * @param file2 Second file
 * @param differences Output difference count
 * @return bool Compare result
 */
bool regedit_compare(regedit_t* re, const char* file1, const char* file2, int* differences);

/* ============================================================================
 * Favorites API
 * ============================================================================ */

/**
 * @brief Add to Favorites
 * @param re Editor pointer
 * @param key Key pointer
 * @param name Display name
 * @return bool Add result
 */
bool regedit_add_favorite(regedit_t* re, reg_key_t* key, const char* name);

/**
 * @brief Remove from Favorites
 * @param re Editor pointer
 * @param index Index
 * @return bool Remove result
 */
bool regedit_remove_favorite(regedit_t* re, int index);

/**
 * @brief Go to Favorite
 * @param re Editor pointer
 * @param index Index
 */
void regedit_goto_favorite(regedit_t* re, int index);

/**
 * @brief Get Favorites List
 * @param re Editor pointer
 * @param count Output count
 * @return reg_favorite_t** Favorites pointer array
 */
reg_favorite_t** regedit_get_favorites(regedit_t* re, int* count);

/* ============================================================================
 * Permission Management API
 * ============================================================================ */

/**
 * @brief Get Key Permissions
 * @param re Editor pointer
 * @param key Key pointer
 * @param count Output permission count
 * @return reg_permission_t** Permission pointer array
 */
reg_permission_t** regedit_get_permissions(regedit_t* re, reg_key_t* key, int* count);

/**
 * @brief Set Key Permissions
 * @param re Editor pointer
 * @param key Key pointer
 * @param permission Permission pointer
 * @return bool Set result
 */
bool regedit_set_permission(regedit_t* re, reg_key_t* key, reg_permission_t* permission);

/* ============================================================================
 * Display Settings API
 * ============================================================================ */

/**
 * @brief Set Display Options
 * @param re Editor pointer
 * @param show_hidden Show hidden keys
 * @param show_system Show system keys
 * @param auto_refresh Auto refresh
 */
void regedit_set_display_options(regedit_t* re, bool show_hidden, bool show_system, bool auto_refresh);

/**
 * @brief Set Confirm Options
 * @param re Editor pointer
 * @param confirm_delete Delete confirm
 * @param confirm_modify Modify confirm
 */
void regedit_set_confirm_options(regedit_t* re, bool confirm_delete, bool confirm_modify);

/**
 * @brief Save Settings
 * @param re Editor pointer
 * @param filepath Settings file path
 * @return bool Save result
 */
bool regedit_save_settings(regedit_t* re, const char* filepath);

/**
 * @brief Load Settings
 * @param re Editor pointer
 * @param filepath Settings file path
 * @return bool Load result
 */
bool regedit_load_settings(regedit_t* re, const char* filepath);

/* ============================================================================
 * Utility API
 * ============================================================================ */

/**
 * @brief Get Value Type Name
 * @param type Value type
 * @return const char* Type name
 */
const char* regedit_get_value_type_name(uint32_t type);

/**
 * @brief Format Value Data
 * @param value Value pointer
 * @param buffer Output buffer
 * @param buffer_size Buffer size
 */
void regedit_format_value_data(reg_value_t* value, char* buffer, size_t buffer_size);

/**
 * @brief Get Registry Editor Version
 * @return const char* Version string
 */
const char* regedit_get_version(void);

/**
 * @brief Get Registry Editor Name
 * @return const char* Name string
 */
const char* regedit_get_name(void);

#endif /* REGEDIT_H */
