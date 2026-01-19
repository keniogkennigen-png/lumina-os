/**
 * @file device_manager.h
 * @brief Device Manager Header File
 *
 * This file defines the public interface for the system device manager,
 * providing hardware device viewing, management, and driver update functionality.
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/**
 * @brief Device Types
 */
typedef enum {
    DEVICE_TYPE_UNKNOWN,          /**< Unknown */
    DEVICE_TYPE_PROCESSOR,        /**< Processor */
    DEVICE_TYPE_MEMORY,           /**< Memory */
    DEVICE_TYPE_DISPLAY,          /**< Display adapter */
    DEVICE_TYPE_AUDIO,            /**< Sound card */
    DEVICE_TYPE_NETWORK,          /**< Network adapter */
    DEVICE_TYPE_STORAGE,          /**< Storage controller */
    DEVICE_TYPE_USB,              /**< USB controller */
    DEVICE_TYPE_BLUETOOTH,        /**< Bluetooth */
    DEVICE_TYPE_WIFI,             /**< Wi-Fi */
    DEVICE_TYPE_KEYBOARD,         /**< Keyboard */
    DEVICE_TYPE_MOUSE,            /**< Mouse */
    DEVICE_TYPE_PRINTER,          /**< Printer */
    DEVICE_TYPE_SCANNER,          /**< Scanner */
    DEVICE_TYPE_CAMERA,           /**< Camera */
    DEVICE_TYPE_GAMEPAD,          /**< Game controller */
    DEVICE_TYPE_SENSOR,           /**< Sensor */
    DEVICE_TYPE_POWER,            /**< Power management */
    DEVICE_TYPE_SECURITY,         /**< Security */
    DEVICE_TYPE_SYSTEM,           /**< System device */
    DEVICE_TYPE_PORT,             /**< Port */
    DEVICE_TYPE_MONITOR,          /**< Monitor */
    DEVICE_TYPE_COUNT             /**< Type count */
} device_type_t;

/**
 * @brief Device Status
 */
typedef enum {
    DEVICE_STATUS_OK,             /**< OK */
    DEVICE_STATUS_WARNING,        /**< Warning */
    DEVICE_STATUS_ERROR,          /**< Error */
    DEVICE_STATUS_DISABLED,       /**< Disabled */
    DEVICE_STATUS_REMOVED,        /**< Removed */
    DEVICE_STATUS_UNKNOWN,        /**< Unknown */
    DEVICE_STATUS_COUNT           /**< Status count */
} device_status_t;

/**
 * @brief Driver Status
 */
typedef enum {
    DRIVER_STATUS_INSTALLED,      /**< Installed */
    DRIVER_STATUS_OUTDATED,       /**< Outdated */
    DRIVER_STATUS_MISSING,        /**< Missing */
    DRIVER_STATUS_DISABLED,       /**< Disabled */
    DRIVER_STATUS_SIGNED,         /**< Signed */
    DRIVER_STATUS_UNSIGNED,       /**< Unsigned */
    DRIVER_STATUS_COUNT           /**< Status count */
} driver_status_t;

/**
 * @brief Device Information Structure
 */
typedef struct {
    uint32_t id;                          /**< Device ID */
    char name[256];                       /**< Device name */
    char type[64];                        /**< Device type */
    char manufacturer[128];               /**< Manufacturer */
    char description[512];                /**< Description */
    char hardware_id[128];                /**< Hardware ID */
    char compatible_ids[512];             /**< Compatible IDs */
    char location[128];                   /**< Location */
    char bus_info[128];                   /**< Bus information */
    device_type_t type_id;                /**< Device type ID */
    device_status_t status;               /**< Device status */
    uint32_t problem_code;                /**< Problem code */
    char problem_text[512];               /**< Problem text */
    bool is_enabled;                      /**< Enabled flag */
    bool is_present;                      /**< Present flag */
    bool is_hidden;                       /**< Hidden flag */
} device_info_t;

/**
 * @brief Driver Information Structure
 */
typedef struct {
    uint32_t id;                          /**< Driver ID */
    uint32_t device_id;                   /**< Associated device ID */
    char name[128];                       /**< Driver name */
    char provider[128];                   /**< Provider */
    char version[64];                     /**< Version */
    char date[32];                        /**< Date */
    char inf_file[256];                   /**< INF file */
    char path[512];                       /**< Path */
    driver_status_t status;               /**< Status */
    bool is_active;                       /**< Active flag */
    bool is_signed;                       /**< Signed flag */
    char signer[128];                     /**< Signer */
    uint32_t rank;                        /**< Rank */
} driver_info_t;

/**
 * @brief Resource Usage Structure
 */
typedef struct {
    uint64_t memory_used;                 /**< Memory used */
    uint64_t memory_peak;                 /**< Memory peak */
    uint32_t handles;                     /**< Handle count */
    uint32_t threads;                     /**< Thread count */
    uint32_t interrupt_rate;              /**< Interrupt rate */
    uint64_t dma_channels;                /**< DMA channels */
    uint64_t io_ports;                    /**< I/O ports */
} device_resources_t;

/**
 * @brief Device Tree Node Structure
 */
typedef struct device_tree_node {
    char name[128];                       /**< Node name */
    device_type_t type;                   /**< Device type */
    int device_count;                     /**< Device count */
    int problem_count;                    /**< Problem device count */
    struct device_tree_node* children;    /**< Child nodes */
    int child_count;                      /**< Child node count */
    device_info_t** devices;              /**< Device list */
    struct device_tree_node* parent;      /**< Parent node */
} device_tree_node_t;

/**
 * @brief Category Statistics Structure
 */
typedef struct {
    char category[64];                    /**< Category name */
    device_type_t type_id;                /**< Type ID */
    int total_devices;                    /**< Total devices */
    int problem_devices;                  /**< Problem devices */
    int disabled_devices;                 /**< Disabled devices */
    int removed_devices;                  /**< Removed devices */
} category_stat_t;

/**
 * @brief Device Manager Application Structure
 */
typedef struct {
    void* internal;                       /**< Internal data */
    app_window_t* window;                 /**< Main window */
    app_widget_t* tree_view;              /**< Tree view */
    app_widget_t* device_list;            /**< Device list */
    app_widget_t* details_view;           /**< Details view */
    app_widget_t* toolbar;                /**< Toolbar */
    app_widget_t* status_bar;             /**< Status bar */
    app_widget_t* search_box;             /**< Search box */

    device_info_t* devices;               /**< Device list */
    size_t device_count;                  /**< Device count */
    driver_info_t* drivers;               /**< Driver list */
    size_t driver_count;                  /**< Driver count */

    device_tree_node_t* tree_root;        /**< Device tree root node */
    category_stat_t* categories;          /**< Category statistics */
    size_t category_count;                /**< Category count */

    device_info_t* selected_device;       /**< Selected device */
    device_tree_node_t* selected_category;/**< Selected category */

    bool show_hidden;                     /**< Show hidden devices */
    bool show_disconnected;               /**< Show disconnected devices */
    bool show_by_type;                    /**< Group by type */
    bool show_by_connection;              /**< Group by connection */
} device_manager_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Create Device Manager
 * @return device_manager_t* Manager pointer
 */
device_manager_t* device_manager_create(void);

/**
 * @brief Destroy Device Manager
 * @param dm Manager pointer
 */
void device_manager_destroy(device_manager_t* dm);

/**
 * @brief Run Device Manager
 * @param dm Manager pointer
 */
void device_manager_run(device_manager_t* dm);

/**
 * @brief Quick Start Device Manager
 */
void device_manager_quick_start(void);

/* ============================================================================
 * Device Management API
 * ============================================================================ */

/**
 * @brief Refresh Device List
 * @param dm Manager pointer
 */
void device_manager_refresh_devices(device_manager_t* dm);

/**
 * @brief Get Device List
 * @param dm Manager pointer
 * @param count Output device count
 * @return device_info_t** Device pointer array
 */
device_info_t** device_manager_get_devices(device_manager_t* dm, size_t* count);

/**
 * @brief Get Device Tree
 * @param dm Manager pointer
 * @return device_tree_node_t* Device tree root node
 */
device_tree_node_t* device_manager_get_device_tree(device_manager_t* dm);

/**
 * @brief Get Category Statistics
 * @param dm Manager pointer
 * @param count Output category count
 * @return category_stat_t** Category statistics pointer array
 */
category_stat_t** device_manager_get_category_stats(device_manager_t* dm, size_t* count);

/**
 * @brief Get Devices by Type
 * @param dm Manager pointer
 * @param type Device type
 * @param count Output device count
 * @return device_info_t** Device pointer array
 */
device_info_t** device_manager_get_devices_by_type(device_manager_t* dm, device_type_t type, size_t* count);

/**
 * @brief Get Devices by Status
 * @param dm Manager pointer
 * @param status Device status
 * @param count Output device count
 * @return device_info_t** Device pointer array
 */
device_info_t** device_manager_get_devices_by_status(device_manager_t* dm, device_status_t status, size_t* count);

/**
 * @brief Search Devices
 * @param dm Manager pointer
 * @param query Search query
 * @param count Output device count
 * @return device_info_t** Device pointer array
 */
device_info_t** device_manager_search_devices(device_manager_t* dm, const char* query, size_t* count);

/**
 * @brief Get Device Details
 * @param dm Manager pointer
 * @param device_id Device ID
 * @return device_info_t* Device info pointer
 */
device_info_t* device_manager_get_device_info(device_manager_t* dm, uint32_t device_id);

/**
 * @brief Get Device Count
 * @param dm Manager pointer
 * @return size_t Device count
 */
size_t device_manager_get_device_count(device_manager_t* dm);

/**
 * @brief Get Problem Device Count
 * @param dm Manager pointer
 * @return int Problem device count
 */
int device_manager_get_problem_count(device_manager_t* dm);

/* ============================================================================
 * Driver Management API
 * ============================================================================ */

/**
 * @brief Refresh Driver List
 * @param dm Manager pointer
 */
void device_manager_refresh_drivers(device_manager_t* dm);

/**
 * @brief Get Driver List
 * @param dm Manager pointer
 * @param count Output driver count
 * @return driver_info_t** Driver pointer array
 */
driver_info_t** device_manager_get_drivers(device_manager_t* dm, size_t* count);

/**
 * @brief Get Device Driver
 * @param dm Manager pointer
 * @param device_id Device ID
 * @return driver_info_t* Driver pointer
 */
driver_info_t* device_manager_get_device_driver(device_manager_t* dm, uint32_t device_id);

/**
 * @brief Update Driver
 * @param dm Manager pointer
 * @param device_id Device ID
 * @return bool Update result
 */
bool device_manager_update_driver(device_manager_t* dm, uint32_t device_id);

/**
 * @brief Rollback Driver
 * @param dm Manager pointer
 * @param device_id Device ID
 * @return bool Rollback result
 */
bool device_manager_rollback_driver(device_manager_t* dm, uint32_t device_id);

/**
 * @brief Disable Device
 * @param dm Manager pointer
 * @param device_id Device ID
 * @return bool Disable result
 */
bool device_manager_disable_device(device_manager_t* dm, uint32_t device_id);

/**
 * @brief Enable Device
 * @param dm Manager pointer
 * @param device_id Device ID
 * @return bool Enable result
 */
bool device_manager_enable_device(device_manager_t* dm, uint32_t device_id);

/**
 * @brief Uninstall Device
 * @param dm Manager pointer
 * @param device_id Device ID
 * @param remove_driver Remove driver flag
 * @return bool Uninstall result
 */
bool device_manager_uninstall_device(device_manager_t* dm, uint32_t device_id, bool remove_driver);

/**
 * @brief Scan for New Hardware
 * @param dm Manager pointer
 * @return bool Scan result
 */
bool device_manager_scan_hardware(device_manager_t* dm);

/* ============================================================================
 * Resource Management API
 * ============================================================================ */

/**
 * @brief Get Device Resource Usage
 * @param dm Manager pointer
 * @param device_id Device ID
 * @return device_resources_t* Resource usage pointer
 */
device_resources_t* device_manager_get_device_resources(device_manager_t* dm, uint32_t device_id);

/**
 * @brief Get All Device Resource Statistics
 * @param dm Manager pointer
 * @param total_memory Output total memory usage
 * @param total_handles Output total handle count
 * @param total_threads Output total thread count
 */
void device_manager_get_resource_stats(device_manager_t* dm, uint64_t* total_memory,
                                        uint32_t* total_handles, uint32_t* total_threads);

/* ============================================================================
 * Display Settings API
 * ============================================================================ */

/**
 * @brief Set View Mode
 * @param dm Manager pointer
 * @param show_by_type Group by type flag
 * @param show_by_connection Group by connection flag
 */
void device_manager_set_view_mode(device_manager_t* dm, bool show_by_type, bool show_by_connection);

/**
 * @brief Set Filter Options
 * @param dm Manager pointer
 * @param show_hidden Show hidden devices flag
 * @param show_disconnected Show disconnected devices flag
 */
void device_manager_set_filter_options(device_manager_t* dm, bool show_hidden, bool show_disconnected);

/**
 * @brief Export Device List
 * @param dm Manager pointer
 * @param filepath Output file path
 * @param format Output format (txt, csv, xml)
 * @return bool Export result
 */
bool device_manager_export_devices(device_manager_t* dm, const char* filepath, const char* format);

/**
 * @brief Import Device Settings
 * @param dm Manager pointer
 * @param filepath Import file path
 * @return bool Import result
 */
bool device_manager_import_settings(device_manager_t* dm, const char* filepath);

/* ============================================================================
 * Settings API
 * ============================================================================ */

/**
 * @brief Save Settings
 * @param dm Manager pointer
 * @param filepath Settings file path
 * @return bool Save result
 */
bool device_manager_save_settings(device_manager_t* dm, const char* filepath);

/**
 * @brief Load Settings
 * @param dm Manager pointer
 * @param filepath Settings file path
 * @return bool Load result
 */
bool device_manager_load_settings(device_manager_t* dm, const char* filepath);

/**
 * @brief Reset to Default Settings
 * @param dm Manager pointer
 */
void device_manager_reset_settings(device_manager_t* dm);

/* ============================================================================
 * Utility API
 * ============================================================================ */

/**
 * @brief Get Type Name
 * @param type Device type
 * @return const char* Type name
 */
const char* device_manager_get_type_name(device_type_t type);

/**
 * @brief Get Status Name
 * @param status Device status
 * @return const char* Status name
 */
const char* device_manager_get_status_name(device_status_t status);

/**
 * @brief Get Device Counts
 * @param dm Manager pointer
 * @param total Output total count
 * @param normal Output normal count
 * @param warning Output warning count
 * @param error Output error count
 * @param disabled Output disabled count
 */
void device_manager_get_counts(device_manager_t* dm, int* total, int* normal,
                                int* warning, int* error, int* disabled);

/**
 * @brief Get Device Manager Version
 * @return const char* Version string
 */
const char* device_manager_get_version(void);

/**
 * @brief Get Device Manager Name
 * @return const char* Name string
 */
const char* device_manager_get_name(void);

#endif /* DEVICE_MANAGER_H */
