/**
 * @file network_tester.h
 * @brief Network Tester Header File
 *
 * This file defines the public interface for the network testing tool,
 * supporting Ping, Jitter, Latency, Speed, and Bandwidth tests.
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef NETWORK_TESTER_H
#define NETWORK_TESTER_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/**
 * @brief Test Types
 */
typedef enum {
    TEST_PING,           /**< Ping test */
    TEST_SPEED,          /**< Speed test */
    TEST_LATENCY,        /**< Latency test */
    TEST_JITTER,         /**< Jitter test */
    TEST_BANDWIDTH,      /**< Bandwidth test */
    TEST_DNS,            /**< DNS lookup */
    TEST_TRACEROUTE,     /**< Route trace */
    TEST_TYPE_COUNT      /**< Test type count */
} test_type_t;

/**
 * @brief Test Status
 */
typedef enum {
    TEST_STATUS_IDLE,            /**< Idle */
    TEST_STATUS_RUNNING,         /**< Running */
    TEST_STATUS_COMPLETED,       /**< Completed */
    TEST_STATUS_STOPPED,         /**< Stopped */
    TEST_STATUS_ERROR,           /**< Error */
    TEST_STATUS_COUNT            /**< Status count */
} test_status_t;

/**
 * @brief Ping Result Structure
 */
typedef struct {
    double min_rtt;              /**< Minimum RTT (ms) */
    double max_rtt;              /**< Maximum RTT (ms) */
    double avg_rtt;              /**< Average RTT (ms) */
    double mdev;                 /**< Mean deviation (ms) */
    uint32_t packets_sent;       /**< Packets sent */
    uint32_t packets_received;   /**< Packets received */
    uint32_t packet_loss_percent;/**< Packet loss (%) */
    uint32_t ttl;                /**< TTL value */
} ping_result_t;

/**
 * @brief Speed Test Result Structure
 */
typedef struct {
    double download_speed;       /**< Download speed (Mbps) */
    double upload_speed;         /**< Upload speed (Mbps) */
    double latency;              /**< Latency (ms) */
    double jitter;               /**< Jitter (ms) */
    uint32_t download_bytes;     /**< Download bytes */
    uint32_t upload_bytes;       /**< Upload bytes */
    uint32_t download_time_ms;   /**< Download time (ms) */
    uint32_t upload_time_ms;     /**< Upload time (ms) */
} speed_result_t;

/**
 * @brief Latency Test Result Structure
 */
typedef struct {
    double min_latency;          /**< Minimum latency (ms) */
    double max_latency;          /**< Maximum latency (ms) */
    double avg_latency;          /**< Average latency (ms) */
    double jitter;               /**< Jitter (ms) */
    uint32_t samples;            /**< Sample count */
} latency_result_t;

/**
 * @brief Bandwidth Test Result Structure
 */
typedef struct {
    double bandwidth;            /**< Bandwidth (Mbps) */
    double throughput;           /**< Throughput (Mbps) */
    double utilization;          /**< Utilization (%) */
    uint32_t bytes_transferred;  /**< Transferred bytes */
    uint32_t duration_ms;        /**< Duration (ms) */
} bandwidth_result_t;

/**
 * @brief Server Information Structure
 */
typedef struct {
    char name[128];              /**< Server name */
    char address[256];           /**< Server address */
    double latency;              /**< Latency (ms) */
    double download_speed;       /**< Download speed (Mbps) */
    double upload_speed;         /**< Upload speed (Mbps) */
    bool is_default;             /**< Default flag */
    bool is_premium;             /**< Premium flag */
} server_info_t;

/**
 * @brief Test History Record Structure
 */
typedef struct {
    uint64_t timestamp;          /**< Timestamp */
    test_type_t type;            /**< Test type */
    char target[256];            /**< Test target */
    double result_value;         /**< Result value */
    char result_unit[16];        /**< Result unit */
    char details[512];           /**< Details */
} test_history_t;

/**
 * @brief Network Tester Application Structure
 */
typedef struct network_tester {
    void* internal;              /**< Internal data */
    app_window_t* window;        /**< Main window */
    app_widget_t* tab_widget;    /**< Tab widget */
    app_widget_t* status_bar;    /**< Status bar */
    app_widget_t* progress_bar;  /**< Progress bar */
    app_widget_t* result_view;   /**< Result view */
    app_widget_t* history_view;  /**< History view */
    test_status_t status;        /**< Current status */
    test_history_t* history;     /**< Test history */
    size_t history_count;        /**< History count */
    server_info_t* servers;      /**< Server list */
    size_t server_count;         /**< Server count */
} network_tester_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Create Network Tester
 * @return network_tester_t* Tester pointer
 */
network_tester_t* network_tester_create(void);

/**
 * @brief Destroy Network Tester
 * @param tester Tester pointer
 */
void network_tester_destroy(network_tester_t* tester);

/**
 * @brief Run Network Tester
 * @param tester Tester pointer
 */
void network_tester_run(network_tester_t* tester);

/**
 * @brief Quick Start Network Tester
 */
void network_tester_quick_start(void);

/* ============================================================================
 * Ping Test API
 * ============================================================================ */

/**
 * @brief Execute Ping Test
 * @param tester Tester pointer
 * @param target Target host
 * @param count Send count
 * @param timeout Timeout (ms)
 * @return ping_result_t* Test result
 */
ping_result_t* network_tester_ping(network_tester_t* tester, const char* target,
                                    uint32_t count, uint32_t timeout);

/**
 * @brief Execute Continuous Ping
 * @param tester Tester pointer
 * @param target Target host
 * @param interval Interval (ms)
 */
void network_tester_ping_continuous(network_tester_t* tester, const char* target,
                                     uint32_t interval);

/**
 * @brief Stop Continuous Ping
 * @param tester Tester pointer
 */
void network_tester_ping_stop(network_tester_t* tester);

/**
 * @brief Get Ping Result
 * @param tester Tester pointer
 * @return ping_result_t* Test result
 */
ping_result_t* network_tester_get_ping_result(network_tester_t* tester);

/* ============================================================================
 * Speed Test API
 * ============================================================================ */

/**
 * @brief Execute Speed Test
 * @param tester Tester pointer
 * @param server Server (NULL for auto-select)
 * @return speed_result_t* Test result
 */
speed_result_t* network_tester_speed_test(network_tester_t* tester, const char* server);

/**
 * @brief Execute Download Speed Test
 * @param tester Tester pointer
 * @param server Server
 * @return double Download speed (Mbps)
 */
double network_tester_download_speed(network_tester_t* tester, const char* server);

/**
 * @brief Execute Upload Speed Test
 * @param tester Tester pointer
 * @param server Server
 * @return double Upload speed (Mbps)
 */
double network_tester_upload_speed(network_tester_t* tester, const char* server);

/**
 * @brief Get Speed Test Result
 * @param tester Tester pointer
 * @return speed_result_t* Test result
 */
speed_result_t* network_tester_get_speed_result(network_tester_t* tester);

/* ============================================================================
 * Latency and Jitter Test API
 * ============================================================================ */

/**
 * @brief Execute Latency Test
 * @param tester Tester pointer
 * @param target Target host
 * @param samples Sample count
 * @return latency_result_t* Test result
 */
latency_result_t* network_tester_latency_test(network_tester_t* tester, const char* target,
                                               uint32_t samples);

/**
 * @brief Execute Jitter Test
 * @param tester Tester pointer
 * @param target Target host
 * @param duration Duration (seconds)
 * @return latency_result_t* Test result
 */
latency_result_t* network_tester_jitter_test(network_tester_t* tester, const char* target,
                                               uint32_t duration);

/**
 * @brief Get Latency Test Result
 * @param tester Tester pointer
 * @return latency_result_t* Test result
 */
latency_result_t* network_tester_get_latency_result(network_tester_t* tester);

/* ============================================================================
 * Bandwidth Test API
 * ============================================================================ */

/**
 * @brief Execute Bandwidth Test
 * @param tester Tester pointer
 * @param target Target host
 * @param duration Duration (seconds)
 * @return bandwidth_result_t* Test result
 */
bandwidth_result_t* network_tester_bandwidth_test(network_tester_t* tester, const char* target,
                                                   uint32_t duration);

/**
 * @brief Get Bandwidth Test Result
 * @param tester Tester pointer
 * @return bandwidth_result_t* Test result
 */
bandwidth_result_t* network_tester_get_bandwidth_result(network_tester_t* tester);

/* ============================================================================
 * Server Management API
 * ============================================================================ */

/**
 * @brief Get Available Server List
 * @param tester Tester pointer
 * @return server_info_t** Server pointer array
 */
server_info_t** network_tester_get_servers(network_tester_t* tester, size_t* count);

/**
 * @brief Add Custom Server
 * @param tester Tester pointer
 * @param name Server name
 * @param address Server address
 * @return bool Result
 */
bool network_tester_add_server(network_tester_t* tester, const char* name, const char* address);

/**
 * @brief Remove Server
 * @param tester Tester pointer
 * @param address Server address
 * @return bool Result
 */
bool network_tester_remove_server(network_tester_t* tester, const char* address);

/**
 * @brief Test Server Latency
 * @param tester Tester pointer
 * @param server Server address
 * @return double Latency (ms)
 */
double network_tester_test_server_latency(network_tester_t* tester, const char* server);

/**
 * @brief Auto-select Best Server
 * @param tester Tester pointer
 * @return server_info_t* Best server
 */
server_info_t* network_tester_auto_select_server(network_tester_t* tester);

/* ============================================================================
 * History API
 * ============================================================================ */

/**
 * @brief Get Test History
 * @param tester Tester pointer
 * @param count Output count
 * @return test_history_t** History pointer array
 */
test_history_t** network_tester_get_history(network_tester_t* tester, size_t* count);

/**
 * @brief Clear Test History
 * @param tester Tester pointer
 */
void network_tester_clear_history(network_tester_t* tester);

/**
 * @brief Export Test History
 * @param tester Tester pointer
 * @param filepath Output path
 * @return bool Result
 */
bool network_tester_export_history(network_tester_t* tester, const char* filepath);

/**
 * @brief Import Test History
 * @param tester Tester pointer
 * @param filepath Import path
 * @return bool Result
 */
bool network_tester_import_history(network_tester_t* tester, const char* filepath);

/* ============================================================================
 * Test Control API
 * ============================================================================ */

/**
 * @brief Start Test
 * @param tester Tester pointer
 * @param type Test type
 * @param target Test target
 * @return bool Result
 */
bool network_tester_start_test(network_tester_t* tester, test_type_t type, const char* target);

/**
 * @brief Stop Test
 * @param tester Tester pointer
 */
void network_tester_stop_test(network_tester_t* tester);

/**
 * @brief Pause Test
 * @param tester Tester pointer
 */
void network_tester_pause_test(network_tester_t* tester);

/**
 * @brief Resume Test
 * @param tester Tester pointer
 */
void network_tester_resume_test(network_tester_t* tester);

/**
 * @brief Get Current Test Status
 * @param tester Tester pointer
 * @return test_status_t Current status
 */
test_status_t network_tester_get_status(network_tester_t* tester);

/**
 * @brief Get Test Progress
 * @param tester Tester pointer
 * @return uint32_t Progress (0-100)
 */
uint32_t network_tester_get_progress(network_tester_t* tester);

/* ============================================================================
 * Settings API
 * ============================================================================ */

/**
 * @brief Set Ping Parameters
 * @param tester Tester pointer
 * @param count Send count
 * @param timeout Timeout
 * @param packet_size Packet size
 */
void network_tester_set_ping_params(network_tester_t* tester, uint32_t count,
                                     uint32_t timeout, uint32_t packet_size);

/**
 * @brief Set Speed Test Parameters
 * @param tester Tester pointer
 * @param duration Duration
 * @param auto_server Auto-select server flag
 */
void network_tester_set_speed_params(network_tester_t* tester, uint32_t duration,
                                      bool auto_server);

/**
 * @brief Save Settings
 * @param tester Tester pointer
 * @param filepath Settings file path
 * @return bool Result
 */
bool network_tester_save_settings(network_tester_t* tester, const char* filepath);

/**
 * @brief Load Settings
 * @param tester Tester pointer
 * @param filepath Settings file path
 * @return bool Result
 */
bool network_tester_load_settings(network_tester_t* tester, const char* filepath);

/**
 * @brief Reset to Default Settings
 * @param tester Tester pointer
 */
void network_tester_reset_settings(network_tester_t* tester);

/* ============================================================================
 * Utility API
 * ============================================================================ */

/**
 * @brief Format Speed Value
 * @param speed Speed (Mbps)
 * @return const char* Formatted string
 */
const char* network_tester_format_speed(double speed);

/**
 * @brief Format Latency Value
 * @param latency Latency (ms)
 * @return const char* Formatted string
 */
const char* network_tester_format_latency(double latency);

/**
 * @brief Format Bandwidth Value
 * @param bandwidth Bandwidth (Mbps)
 * @return const char* Formatted string
 */
const char* network_tester_format_bandwidth(double bandwidth);

/**
 * @brief Get Network Tester Version
 * @return const char* Version string
 */
const char* network_tester_get_version(void);

/**
 * @brief Get Network Tester Name
 * @return const char* Name string
 */
const char* network_tester_get_name(void);

#endif /* NETWORK_TESTER_H */
