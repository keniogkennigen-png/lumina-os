/**
 * @file task_manager.h
 * @brief Task Manager Header File
 *
 * This file defines the public interface for the system process manager,
 * providing process monitoring, memory usage, network status, and port information.
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/**
 * @brief Process Sorting Methods
 */
typedef enum {
    PROCESS_SORT_NAME,          /**< Sort by name */
    PROCESS_SORT_PID,           /**< Sort by PID */
    PROCESS_SORT_CPU,           /**< Sort by CPU usage */
    PROCESS_SORT_MEMORY,        /**< Sort by memory usage */
    PROCESS_SORT_DISK,          /**< Sort by disk usage */
    PROCESS_SORT_NETWORK,       /**< Sort by network usage */
    PROCESS_SORT_THREADS,       /**< Sort by thread count */
    PROCESS_SORT_USER,          /**< Sort by user */
    PROCESS_SORT_COUNT          /**< Sort method count */
} process_sort_t;

/**
 * @brief Network Connection State
 */
typedef enum {
    NETCONN_CLOSED,             /**< Closed */
    NETCONN_LISTENING,          /**< Listening */
    NETCONN_ESTABLISHED,        /**< Established */
    NETCONN_SYN_SENT,           /**< SYN sent */
    NETCONN_SYN_RECEIVED,       /**< SYN received */
    NETCONN_FIN_WAIT_1,         /**< FIN wait 1 */
    NETCONN_FIN_WAIT_2,         /**< FIN wait 2 */
    NETCONN_TIME_WAIT,          /**< Time wait */
    NETCONN_CLOSE_WAIT,         /**< Close wait */
    NETCONN_CLOSING,            /**< Closing */
    NETCONN_LAST_ACK,           /**< Last ACK */
    NETCONN_COUNT               /**< State count */
} netconn_state_t;

/**
 * @brief Process Information Structure
 */
typedef struct {
    uint32_t pid;                       /**< Process ID */
    uint32_t ppid;                      /**< Parent process ID */
    char name[128];                     /**< Process name */
    char user[64];                      /**< User name */
    uint64_t memory_usage;              /**< Memory usage (bytes) */
    uint64_t memory_peak;               /**< Memory peak */
    uint64_t memory_working_set;        /**< Working set */
    uint64_t cpu_usage;                 /**< CPU usage (%) */
    uint64_t cpu_time;                  /**< CPU time */
    uint64_t disk_read;                 /**< Disk read rate (bytes/s) */
    uint64_t disk_write;                /**< Disk write rate (bytes/s) */
    uint64_t network_in;                /**< Network input rate (bytes/s) */
    uint64_t network_out;               /**< Network output rate (bytes/s) */
    uint32_t handle_count;              /**< Handle count */
    uint32_t thread_count;              /**< Thread count */
    uint32_t priority;                  /**< Priority */
    uint32_t io_priority;               /**< I/O priority */
    char status[32];                    /**< Status */
    uint64_t uptime;                    /**< Uptime (ms) */
    char command_line[512];             /**< Command line */
    char executable_path[512];          /**< Executable path */
    char description[256];              /**< Description */
    uint64_t timestamp;                 /**< Timestamp */
    bool is_system;                     /**< System process flag */
    bool is_service;                    /**< Service flag */
    bool is_hidden;                     /**< Hidden flag */
} process_info_t;

/**
 * @brief Service Information Structure
 */
typedef struct {
    uint32_t id;                        /**< Service ID */
    char name[128];                     /**< Service name */
    char display_name[256];             /**< Display name */
    char description[512];              /**< Description */
    uint32_t state;                     /**< State */
    uint32_t start_type;                /**< Start type */
    uint32_t pid;                       /**< Process ID */
    char path[512];                     /**< Executable path */
    uint64_t memory_usage;              /**< Memory usage */
    uint64_t cpu_usage;                 /**< CPU usage */
    uint32_t uptime;                    /**< Uptime */
} service_info_t;

/**
 * @brief Network Connection Information Structure
 */
typedef struct {
    uint32_t id;                        /**< Connection ID */
    uint32_t protocol;                  /**< Protocol (6=TCP, 17=UDP) */
    char local_address[64];             /**< Local address */
    uint32_t local_port;                /**< Local port */
    char remote_address[64];            /**< Remote address */
    uint32_t remote_port;               /**< Remote port */
    uint32_t state;                     /**< Connection state */
    uint64_t bytes_sent;                /**< Bytes sent */
    uint64_t bytes_received;            /**< Bytes received */
    uint64_t packets_sent;              /**< Packets sent */
    uint64_t packets_received;          /**< Packets received */
    uint32_t pid;                       /**< Process ID */
    char process_name[128];             /**< Process name */
    uint32_t connection_age;            /**< Connection age */
} network_connection_t;

/**
 * @brief Memory Information Structure
 */
typedef struct {
    uint64_t total_physical;            /**< Total physical memory */
    uint64_t available_physical;        /**< Available physical memory */
    uint64_t used_physical;             /**< Used physical memory */
    uint64_t cached_physical;           /**< Cached memory */
    uint64_t paged_pool;                /**< Paged pool */
    uint64_t nonpaged_pool;             /**< Non-paged pool */
    uint64_t total_virtual;             /**< Total virtual memory */
    uint64_t available_virtual;         /**< Available virtual memory */
    uint64_t used_virtual;              /**< Used virtual memory */
    uint64_t total_page;                /**< Total page file */
    uint64_t available_page;            /**< Available page file */
    uint64_t system_code;               /**< System code size */
    uint64_t system_driver;             /**< System driver size */
} memory_info_t;

/**
 * @brief CPU Information Structure
 */
typedef struct {
    char name[128];                     /**< CPU name */
    char architecture[32];              /**< Architecture */
    uint32_t cores;                     /**< Core count */
    uint32_t threads;                   /**< Thread count */
    uint64_t speed;                     /**< Clock speed (MHz) */
    uint64_t bus_speed;                 /**< Bus clock (MHz) */
    double usage;                       /**< Current usage */
    uint64_t total_time;                /**< Total time */
    uint64_t idle_time;                 /**< Idle time */
    uint64_t kernel_time;               /**< Kernel time */
    uint64_t user_time;                 /**< User time */
    uint64_t interrupt_time;            /**< Interrupt time */
    uint32_t interrupts;                /**< Interrupt count */
    uint32_t context_switches;          /**< Context switch count */
} cpu_info_t;

/**
 * @brief Disk Information Structure
 */
typedef struct {
    char name[32];                      /**< Disk name */
    char model[128];                    /**< Model */
    uint64_t total_size;                /**< Total size */
    uint64_t available_size;            /**< Available size */
    uint64_t used_size;                 /**< Used size */
    double usage_percent;               /**< Usage percentage */
    uint64_t read_rate;                 /**< Read rate */
    uint64_t write_rate;                /**< Write rate */
    uint64_t queue_length;              /**< Queue length */
    uint32_t avg_response_time;         /**< Average response time */
} disk_info_t;

/**
 * @brief Network Interface Information Structure
 */
typedef struct {
    char name[64];                      /**< Interface name */
    char description[256];              /**< Description */
    char mac_address[32];               /**< MAC address */
    char ip_address[64];                /**< IP address */
    char subnet_mask[64];               /**< Subnet mask */
    char gateway[64];                   /**< Gateway */
    bool is_connected;                  /**< Connected flag */
    double speed;                       /**< Speed (Mbps) */
    uint64_t bytes_sent;                /**< Bytes sent */
    uint64_t bytes_received;            /**< Bytes received */
    uint64_t packets_sent;              /**< Packets sent */
    uint64_t packets_received;          /**< Packets received */
    uint64_t errors_in;                 /**< Input errors */
    uint64_t errors_out;                /**< Output errors */
} network_interface_t;

/**
 * @brief Application History Structure
 */
typedef struct {
    uint64_t timestamp;                 /**< Timestamp */
    char name[128];                     /**< Application name */
    uint32_t pid;                       /**< PID */
    uint64_t duration;                  /**< Duration */
    uint64_t peak_memory;               /**< Peak memory */
    uint64_t cpu_time;                  /**< CPU time */
    uint32_t launch_count;              /**< Launch count */
} app_history_t;

/**
 * @brief Task Manager Application Structure
 */
typedef struct {
    void* internal;                     /**< Internal data */
    app_window_t* window;               /**< Main window */
    app_widget_t* tab_widget;           /**< Tab widget */
    app_widget_t* process_table;        /**< Process table */
    app_widget_t* service_table;        /**< Service table */
    app_widget_t* network_table;        /**< Network table */
    app_widget_t* performance_view;     /**< Performance view */
    app_widget_t* status_bar;           /**< Status bar */
    app_widget_t* cpu_chart;            /**< CPU chart */
    app_widget_t* memory_chart;         /**< Memory chart */
    app_widget_t* network_chart;        /**< Network chart */
    app_widget_t* disk_chart;           /**< Disk chart */

    process_info_t* processes;          /**< Process list */
    size_t process_count;               /**< Process count */
    service_info_t* services;           /**< Service list */
    size_t service_count;               /**< Service count */
    network_connection_t* connections;  /**< Network connection list */
    size_t connection_count;            /**< Connection count */
    network_interface_t* interfaces;    /**< Network interface list */
    size_t interface_count;             /**< Interface count */
    app_history_t* app_history;         /**< Application history */
    size_t history_count;               /**< History count */

    memory_info_t memory;               /**< Memory info */
    cpu_info_t cpu;                     /**< CPU info */
    disk_info_t* disks;                 /**< Disk list */
    size_t disk_count;                  /**< Disk count */

    bool auto_refresh;                  /**< Auto refresh */
    uint32_t refresh_interval;          /**< Refresh interval */
    bool show_services;                 /**< Show services */
    bool show_background_processes;     /**< Show background processes */
    bool show_hidden_processes;         /**< Show hidden processes */
    process_sort_t sort_order;          /**< Sort order */
    bool sort_ascending;                /**< Ascending order */
} task_manager_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Create Task Manager
 * @return task_manager_t* Manager pointer
 */
task_manager_t* task_manager_create(void);

/**
 * @brief Destroy Task Manager
 * @param tm Manager pointer
 */
void task_manager_destroy(task_manager_t* tm);

/**
 * @brief Run Task Manager
 * @param tm Manager pointer
 */
void task_manager_run(task_manager_t* tm);

/**
 * @brief Quick Start Task Manager
 */
void task_manager_quick_start(void);

/* ============================================================================
 * Process Management API
 * ============================================================================ */

/**
 * @brief Refresh Process List
 * @param tm Manager pointer
 */
void task_manager_refresh_processes(task_manager_t* tm);

/**
 * @brief Get Process List
 * @param tm Manager pointer
 * @param count Output process count
 * @return process_info_t** Process pointer array
 */
process_info_t** task_manager_get_processes(task_manager_t* tm, size_t* count);

/**
 * @brief Get Process Information
 * @param tm Manager pointer
 * @param pid Process ID
 * @return process_info_t* Process info pointer
 */
process_info_t* task_manager_get_process_info(task_manager_t* tm, uint32_t pid);

/**
 * @brief End Process
 * @param tm Manager pointer
 * @param pid Process ID
 * @param force Force end flag
 * @return bool Result
 */
bool task_manager_end_process(task_manager_t* tm, uint32_t pid, bool force);

/**
 * @brief Suspend Process
 * @param tm Manager pointer
 * @param pid Process ID
 * @return bool Result
 */
bool task_manager_suspend_process(task_manager_t* tm, uint32_t pid);

/**
 * @brief Resume Process
 * @param tm Manager pointer
 * @param pid Process ID
 * @return bool Result
 */
bool task_manager_resume_process(task_manager_t* tm, uint32_t pid);

/**
 * @brief Set Process Priority
 * @param tm Manager pointer
 * @param pid Process ID
 * @param priority Priority
 * @return bool Result
 */
bool task_manager_set_priority(task_manager_t* tm, uint32_t pid, uint32_t priority);

/**
 * @brief Get Process Path
 * @param tm Manager pointer
 * @param pid Process ID
 * @return const char* Executable path
 */
const char* task_manager_get_process_path(task_manager_t* tm, uint32_t pid);

/**
 * @brief Search Process
 * @param tm Manager pointer
 * @param name Process name
 * @param count Output count
 * @return process_info_t** Process pointer array
 */
process_info_t** task_manager_find_process(task_manager_t* tm, const char* name, size_t* count);

/**
 * @brief Sort Process List
 * @param tm Manager pointer
 * @param sort Sort method
 * @param ascending Ascending flag
 */
void task_manager_sort_processes(task_manager_t* tm, process_sort_t sort, bool ascending);

/**
 * @brief Get Process Count
 * @param tm Manager pointer
 * @return size_t Process count
 */
size_t task_manager_get_process_count(task_manager_t* tm);

/* ============================================================================
 * Service Management API
 * ============================================================================ */

/**
 * @brief Refresh Service List
 * @param tm Manager pointer
 */
void task_manager_refresh_services(task_manager_t* tm);

/**
 * @brief Get Service List
 * @param tm Manager pointer
 * @param count Output service count
 * @return service_info_t** Service pointer array
 */
service_info_t** task_manager_get_services(task_manager_t* tm, size_t* count);

/**
 * @brief Start Service
 * @param tm Manager pointer
 * @param service_name Service name
 * @return bool Result
 */
bool task_manager_start_service(task_manager_t* tm, const char* service_name);

/**
 * @brief Stop Service
 * @param tm Manager pointer
 * @param service_name Service name
 * @return bool Result
 */
bool task_manager_stop_service(task_manager_t* tm, const char* service_name);

/**
 * @brief Restart Service
 * @param tm Manager pointer
 * @param service_name Service name
 * @return bool Result
 */
bool task_manager_restart_service(task_manager_t* tm, const char* service_name);

/**
 * @brief Set Service Start Type
 * @param tm Manager pointer
 * @param service_name Service name
 * @param start_type Start type
 * @return bool Result
 */
bool task_manager_set_service_start_type(task_manager_t* tm, const char* service_name, uint32_t start_type);

/* ============================================================================
 * Network Connection API
 * ============================================================================ */

/**
 * @brief Refresh Network Connections
 * @param tm Manager pointer
 */
void task_manager_refresh_connections(task_manager_t* tm);

/**
 * @brief Get Network Connection List
 * @param tm Manager pointer
 * @param count Output connection count
 * @return network_connection_t** Connection pointer array
 */
network_connection_t** task_manager_get_connections(task_manager_t* tm, size_t* count);

/**
 * @brief Get Process Network Connections
 * @param tm Manager pointer
 * @param pid Process ID
 * @param count Output connection count
 * @return network_connection_t** Connection pointer array
 */
network_connection_t** task_manager_get_process_connections(task_manager_t* tm, uint32_t pid, size_t* count);

/**
 * @brief Get Network Interface List
 * @param tm Manager pointer
 * @param count Output interface count
 * @return network_interface_t** Interface pointer array
 */
network_interface_t** task_manager_get_interfaces(task_manager_t* tm, size_t* count);

/**
 * @brief Close Network Connection
 * @param tm Manager pointer
 * @param connection_id Connection ID
 * @return bool Result
 */
bool task_manager_close_connection(task_manager_t* tm, uint32_t connection_id);

/* ============================================================================
 * System Information API
 * ============================================================================ */

/**
 * @brief Refresh Memory Information
 * @param tm Manager pointer
 */
void task_manager_refresh_memory(task_manager_t* tm);

/**
 * @brief Get Memory Information
 * @param tm Manager pointer
 * @return memory_info_t* Memory info pointer
 */
memory_info_t* task_manager_get_memory_info(task_manager_t* tm);

/**
 * @brief Refresh CPU Information
 * @param tm Manager pointer
 */
void task_manager_refresh_cpu(task_manager_t* tm);

/**
 * @brief Get CPU Information
 * @param tm Manager pointer
 * @return cpu_info_t* CPU info pointer
 */
cpu_info_t* task_manager_get_cpu_info(task_manager_t* tm);

/**
 * @brief Refresh Disk Information
 * @param tm Manager pointer
 */
void task_manager_refresh_disks(task_manager_t* tm);

/**
 * @brief Get Disk Information
 * @param tm Manager pointer
 * @param count Output disk count
 * @return disk_info_t** Disk pointer array
 */
disk_info_t** task_manager_get_disk_info(task_manager_t* tm, size_t* count);

/**
 * @brief Get Full System Information
 * @param tm Manager pointer
 */
void task_manager_refresh_all(task_manager_t* tm);

/* ============================================================================
 * History API
 * ============================================================================ */

/**
 * @brief Get Application History
 * @param tm Manager pointer
 * @param count Output count
 * @return app_history_t** History pointer array
 */
app_history_t** task_manager_get_app_history(task_manager_t* tm, size_t* count);

/**
 * @brief Clear Application History
 * @param tm Manager pointer
 */
void task_manager_clear_history(task_manager_t* tm);

/**
 * @brief Export Application History
 * @param tm Manager pointer
 * @param filepath Output path
 * @return bool Result
 */
bool task_manager_export_history(task_manager_t* tm, const char* filepath);

/* ============================================================================
 * Settings API
 * ============================================================================ */

/**
 * @brief Set Auto Refresh
 * @param tm Manager pointer
 * @param enabled Enable flag
 */
void task_manager_set_auto_refresh(task_manager_t* tm, bool enabled);

/**
 * @brief Set Refresh Interval
 * @param tm Manager pointer
 * @param interval Interval (ms)
 */
void task_manager_set_refresh_interval(task_manager_t* tm, uint32_t interval);

/**
 * @brief Set Display Options
 * @param tm Manager pointer
 * @param show_services Show services
 * @param show_background Show background processes
 * @param show_hidden Show hidden processes
 */
void task_manager_set_display_options(task_manager_t* tm, bool show_services,
                                       bool show_background, bool show_hidden);

/**
 * @brief Save Settings
 * @param tm Manager pointer
 * @param filepath Settings file path
 * @return bool Result
 */
bool task_manager_save_settings(task_manager_t* tm, const char* filepath);

/**
 * @brief Load Settings
 * @param tm Manager pointer
 * @param filepath Settings file path
 * @return bool Result
 */
bool task_manager_load_settings(task_manager_t* tm, const char* filepath);

/* ============================================================================
 * Utility API
 * ============================================================================ */

/**
 * @brief Format Byte Size
 * @param bytes Byte count
 * @return const char* Formatted string
 */
const char* task_manager_format_bytes(uint64_t bytes);

/**
 * @brief Format Percentage
 * @param value Value
 * @param total Total
 * @return const char* Formatted string
 */
const char* task_manager_format_percent(double value, double total);

/**
 * @brief Format Time
 * @param ms Milliseconds
 * @return const char* Formatted string
 */
const char* task_manager_format_time(uint64_t ms);

/**
 * @brief Get Task Manager Version
 * @return const char* Version string
 */
const char* task_manager_get_version(void);

/**
 * @brief Get Task Manager Name
 * @return const char* Name string
 */
const char* task_manager_get_name(void);

#endif /* TASK_MANAGER_H */
