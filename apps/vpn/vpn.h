/**
 * @file vpn.h
 * @brief VPN Client Header File
 *
 * This file defines the public interface for the VPN client,
 * supporting connection management for multiple VPN protocols.
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef VPN_H
#define VPN_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/* ============================================================================
 * Constants Definition
 * ============================================================================ */

#define VPN_APP_NAME         "VPN Client"
#define VPN_APP_VERSION      "1.0.0"

/**
 * @brief VPN Protocol Types
 */
typedef enum {
    VPN_PROTOCOL_OPENVPN_UDP,   /**< OpenVPN UDP */
    VPN_PROTOCOL_OPENVPN_TCP,   /**< OpenVPN TCP */
    VPN_PROTOCOL_IKEV2,         /**< IKEv2 */
    VPN_PROTOCOL_WIREGUARD,     /**< WireGuard */
    VPN_PROTOCOL_L2TP,          /**< L2TP/IPsec */
    VPN_PROTOCOL_PPTP,          /**< PPTP */
    VPN_PROTOCOL_SSTP,          /**< SSTP */
    VPN_PROTOCOL_COUNT          /**< Protocol count */
} vpn_protocol_t;

/**
 * @brief Connection State
 */
typedef enum {
    VPN_STATE_DISCONNECTED,     /**< Disconnected */
    VPN_STATE_CONNECTING,       /**< Connecting */
    VPN_STATE_CONNECTED,        /**< Connected */
    VPN_STATE_DISCONNECTING,    /**< Disconnecting */
    VPN_STATE_PAUSED,           /**< Paused */
    VPN_STATE_RECONNECTING,     /**< Reconnecting */
    VPN_STATE_ERROR,            /**< Error */
    VPN_STATE_COUNT             /**< State count */
} vpn_state_t;

/**
 * @brief Log Levels
 */
typedef enum {
    LOG_DEBUG,                  /**< Debug */
    LOG_INFO,                   /**< Information */
    LOG_SUCCESS,                /**< Success */
    LOG_WARNING,                /**< Warning */
    LOG_ERROR,                  /**< Error */
    LOG_COUNT                   /**< Level count */
} log_level_t;

/**
 * @brief VPN Server Structure
 */
typedef struct {
    uint32_t id;                        /**< Server ID */
    char name[128];                     /**< Server name */
    char hostname[256];                 /**< Hostname */
    char ip_address[64];                /**< IP address */
    uint32_t port;                      /**< Port */
    char country[64];                   /**< Country */
    char country_code[8];               /**< Country code */
    char city[64];                      /**< City */
    uint32_t load;                      /**< Load percentage */
    double latency;                     /**< Latency (ms) */
    uint32_t bandwidth;                 /**< Bandwidth (Mbps) */
    bool is_premium;                    /**< Premium server flag */
    bool is_online;                     /**< Online status */
    char supported_protocols[256];      /**< Supported protocols */
    uint32_t ping_count;                /**< Ping test count */
} vpn_server_t;

/**
 * @brief VPN Profile Structure
 */
typedef struct {
    uint32_t id;                        /**< Profile ID */
    char name[128];                     /**< Profile name */
    char server[256];                   /**< Server hostname */
    uint32_t protocol;                  /**< Connection protocol */
    char username[128];                 /**< Username */
    char password[128];                 /**< Password (encrypted) */
    char certificate_path[512];         /**< Certificate path */
    char ca_certificate[512];           /**< CA certificate path */
    char private_key[512];              /**< Private key path */
    char ta_key[512];                   /**< TLS auth key */
    bool auto_connect;                  /**< Auto connect */
    bool kill_switch;                   /**< Kill switch */
    bool split_tunneling;               /**< Split tunneling */
    char dns_servers[256];              /**< DNS servers */
    char local_network[256];            /**< Local network exclusion */
    char excluded_apps[1024];           /**< Excluded applications */
    uint32_t port;                      /**< Port */
    uint32_t mtu;                       /**< MTU */
    uint32_t max_retries;               /**< Maximum retry attempts */
    uint32_t retry_interval;            /**< Retry interval (seconds) */
    uint32_t last_connected;            /**< Last connection time */
    uint32_t total_bytes_sent;          /**< Total bytes sent */
    uint32_t total_bytes_received;      /**< Total bytes received */
    uint32_t total_connection_time;     /**< Total connection time */
} vpn_profile_t;

/**
 * @brief VPN Connection Status Structure
 */
typedef struct {
    vpn_state_t state;                  /**< Connection state */
    char server_name[128];              /**< Server name */
    char server_ip[64];                 /**< Server IP */
    char server_country[64];            /**< Server country */
    char local_ip[64];                  /**< Local IP */
    char assigned_ip[64];               /**< Assigned IP */
    char dns1[64];                      /**< DNS server 1 */
    char dns2[64];                      /**< DNS server 2 */
    uint32_t connection_time;           /**< Connection time (seconds) */
    uint64_t bytes_sent;                /**< Bytes sent */
    uint64_t bytes_received;            /**< Bytes received */
    double download_speed;              /**< Download speed (Mbps) */
    double upload_speed;                /**< Upload speed (Mbps) */
    uint32_t ping;                      /**< Ping (ms) */
    double signal_strength;             /**< Signal strength (%) */
    uint32_t packets_sent;              /**< Packets sent */
    uint32_t packets_received;          /**< Packets received */
    uint32_t packets_lost;              /**< Packets lost */
    char tunnel_type[32];               /**< Tunnel type */
    char cipher[64];                    /**< Encryption method */
    char auth[64];                      /**< Authentication method */
} vpn_connection_t;

/**
 * @brief VPN Statistics Structure
 */
typedef struct {
    uint64_t total_bytes_sent;          /**< Total bytes sent */
    uint64_t total_bytes_received;      /**< Total bytes received */
    uint64_t total_bytes_total;         /**< Total traffic */
    uint32_t total_connection_time;     /**< Total connection time */
    uint32_t total_connections;         /**< Total connections */
    uint32_t successful_connections;    /**< Successful connections */
    uint32_t failed_connections;        /**< Failed connections */
    uint32_t average_ping;              /**< Average ping */
} vpn_statistics_t;

/**
 * @brief VPN Client Application Structure
 */
typedef struct {
    void* internal;                     /**< Internal data */
    app_window_t* window;               /**< Main window */
    app_widget_t* server_list;          /**< Server list */
    app_widget_t* profile_combo;        /**< Profile dropdown */
    app_widget_t* connect_button;       /**< Connect button */
    app_widget_t* disconnect_button;    /**< Disconnect button */
    app_widget_t* status_panel;         /**< Status panel */
    app_widget_t* log_view;             /**< Log view */
    app_widget_t* settings_panel;       /**< Settings panel */
    app_widget_t* stats_panel;          /**< Statistics panel */
    app_widget_t* status_icon;          /**< Status icon */
    app_widget_t* status_label;         /**< Status label */
    app_widget_t* ip_label;             /**< IP label */
    app_widget_t* time_label;           /**< Time label */
    app_widget_t* speed_label;          /**< Speed label */
    app_widget_t* kill_switch_check;    /**< Kill switch checkbox */
    app_widget_t* auto_connect_check;   /**< Auto connect checkbox */
    app_widget_t* protocol_combo;       /**< Protocol dropdown */

    vpn_server_t* servers;              /**< Server list */
    size_t server_count;                /**< Server count */
    vpn_profile_t* profiles;            /**< Profile list */
    size_t profile_count;               /**< Profile count */
    int active_profile;                 /**< Current profile */
    int active_server;                  /**< Current server */

    vpn_connection_t connection;        /**< Current connection */
    vpn_statistics_t statistics;        /**< Statistics */

    bool is_connected;                  /**< Connected flag */
    bool is_connecting;                 /**< Connecting flag */
    bool is_paused;                     /**< Paused flag */
    bool kill_switch_enabled;           /**< Kill switch enabled */
    bool auto_connect_enabled;          /**< Auto connect enabled */
    bool show_notifications;            /**< Show notifications */
    bool start_minimized;               /**< Start minimized */
} vpn_client_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Create VPN Client
 * @return vpn_client_t* Client pointer
 */
vpn_client_t* vpn_create(void);

/**
 * @brief Destroy VPN Client
 * @param vpn Client pointer
 */
void vpn_destroy(vpn_client_t* vpn);

/**
 * @brief Run VPN Client
 * @param vpn Client pointer
 */
void vpn_run(vpn_client_t* vpn);

/**
 * @brief Quick Start VPN Client
 */
void vpn_quick_start(void);

/* ============================================================================
 * Server Management API
 * ============================================================================ */

/**
 * @brief Refresh Server List
 * @param vpn Client pointer
 */
void vpn_refresh_servers(vpn_client_t* vpn);

/**
 * @brief Get Server List
 * @param vpn Client pointer
 * @param count Output server count
 * @return vpn_server_t** Server pointer array
 */
vpn_server_t** vpn_get_servers(vpn_client_t* vpn, size_t* count);

/**
 * @brief Get Servers by Country
 * @param vpn Client pointer
 * @param country Country code
 * @param count Output server count
 * @return vpn_server_t** Server pointer array
 */
vpn_server_t** vpn_get_servers_by_country(vpn_client_t* vpn, const char* country, size_t* count);

/**
 * @brief Get Best Server
 * @param vpn Client pointer
 * @return vpn_server_t* Best server pointer
 */
vpn_server_t* vpn_get_best_server(vpn_client_t* vpn);

/**
 * @brief Test Server Latency
 * @param vpn Client pointer
 * @param server Server
 * @return double Latency (ms)
 */
double vpn_test_server_latency(vpn_client_t* vpn, vpn_server_t* server);

/**
 * @brief Add Custom Server
 * @param vpn Client pointer
 * @param server Server information
 * @return bool Add result
 */
bool vpn_add_server(vpn_client_t* vpn, vpn_server_t* server);

/**
 * @brief Remove Server
 * @param vpn Client pointer
 * @param server_id Server ID
 * @return bool Remove result
 */
bool vpn_remove_server(vpn_client_t* vpn, uint32_t server_id);

/* ============================================================================
 * Connection Management API
 * ============================================================================ */

/**
 * @brief Connect to Server
 * @param vpn Client pointer
 * @param server Server
 * @param protocol Connection protocol
 * @return bool Connection result
 */
bool vpn_connect(vpn_client_t* vpn, vpn_server_t* server, vpn_protocol_t protocol);

/**
 * @brief Connect to Profile
 * @param vpn Client pointer
 * @param profile_id Profile ID
 * @return bool Connection result
 */
bool vpn_connect_profile(vpn_client_t* vpn, uint32_t profile_id);

/**
 * @brief Disconnect
 * @param vpn Client pointer
 * @return bool Disconnect result
 */
bool vpn_disconnect(vpn_client_t* vpn);

/**
 * @brief Pause Connection
 * @param vpn Client pointer
 * @return bool Pause result
 */
bool vpn_pause(vpn_client_t* vpn);

/**
 * @brief Resume Connection
 * @param vpn Client pointer
 * @return bool Resume result
 */
bool vpn_resume(vpn_client_t* vpn);

/**
 * @brief Reconnect
 * @param vpn Client pointer
 * @return bool Reconnect result
 */
bool vpn_reconnect(vpn_client_t* vpn);

/**
 * @brief Get Connection Status
 * @param vpn Client pointer
 * @return vpn_connection_t* Connection status pointer
 */
vpn_connection_t* vpn_get_connection_status(vpn_client_t* vpn);

/**
 * @brief Get Current State
 * @param vpn Client pointer
 * @return vpn_state_t Current state
 */
vpn_state_t vpn_get_state(vpn_client_t* vpn);

/* ============================================================================
 * Profile Management API
 * ============================================================================ */

/**
 * @brief Create New Profile
 * @param vpn Client pointer
 * @return uint32_t New profile ID
 */
uint32_t vpn_create_profile(vpn_client_t* vpn);

/**
 * @brief Get Profile List
 * @param vpn Client pointer
 * @param count Output profile count
 * @return vpn_profile_t** Profile pointer array
 */
vpn_profile_t** vpn_get_profiles(vpn_client_t* vpn, size_t* count);

/**
 * @brief Get Profile
 * @param vpn Client pointer
 * @param profile_id Profile ID
 * @return vpn_profile_t* Profile pointer
 */
vpn_profile_t* vpn_get_profile(vpn_client_t* vpn, uint32_t profile_id);

/**
 * @brief Update Profile
 * @param vpn Client pointer
 * @param profile Profile pointer
 * @return bool Update result
 */
bool vpn_update_profile(vpn_client_t* vpn, vpn_profile_t* profile);

/**
 * @brief Delete Profile
 * @param vpn Client pointer
 * @param profile_id Profile ID
 * @return bool Delete result
 */
bool vpn_delete_profile(vpn_client_t* vpn, uint32_t profile_id);

/**
 * @brief Import Profile
 * @param vpn Client pointer
 * @param filepath Import file path
 * @return uint32_t Imported profile ID
 */
uint32_t vpn_import_profile(vpn_client_t* vpn, const char* filepath);

/**
 * @brief Export Profile
 * @param vpn Client pointer
 * @param profile_id Profile ID
 * @param filepath Export file path
 * @return bool Export result
 */
bool vpn_export_profile(vpn_client_t* vpn, uint32_t profile_id, const char* filepath);

/**
 * @brief Copy Profile
 * @param vpn Client pointer
 * @param profile_id Source profile ID
 * @param new_name New name
 * @return uint32_t Copied profile ID
 */
uint32_t vpn_copy_profile(vpn_client_t* vpn, uint32_t profile_id, const char* new_name);

/* ============================================================================
 * Statistics API
 * ============================================================================ */

/**
 * @brief Get Connection Statistics
 * @param vpn Client pointer
 * @return vpn_statistics_t* Statistics pointer
 */
vpn_statistics_t* vpn_get_statistics(vpn_client_t* vpn);

/**
 * @brief Reset Statistics
 * @param vpn Client pointer
 */
void vpn_reset_statistics(vpn_client_t* vpn);

/**
 * @brief Get Session Stats
 * @param vpn Client pointer
 * @param bytes_sent Output bytes sent
 * @param bytes_received Output bytes received
 * @param connection_time Output connection time
 */
void vpn_get_session_stats(vpn_client_t* vpn, uint64_t* bytes_sent,
                           uint64_t* bytes_received, uint32_t* connection_time);

/* ============================================================================
 * Settings API
 * ============================================================================ */

/**
 * @brief Set Kill Switch
 * @param vpn Client pointer
 * @param enabled Enable flag
 */
void vpn_set_kill_switch(vpn_client_t* vpn, bool enabled);

/**
 * @brief Set Auto Connect
 * @param vpn Client pointer
 * @param enabled Enable flag
 */
void vpn_set_auto_connect(vpn_client_t* vpn, bool enabled);

/**
 * @brief Set Start Minimized
 * @param vpn Client pointer
 * @param enabled Enable flag
 */
void vpn_set_start_minimized(vpn_client_t* vpn, bool enabled);

/**
 * @brief Save Settings
 * @param vpn Client pointer
 * @param filepath Settings file path
 * @return bool Save result
 */
bool vpn_save_settings(vpn_client_t* vpn, const char* filepath);

/**
 * @brief Load Settings
 * @param vpn Client pointer
 * @param filepath Settings file path
 * @return bool Load result
 */
bool vpn_load_settings(vpn_client_t* vpn, const char* filepath);

/**
 * @brief Reset to Default Settings
 * @param vpn Client pointer
 */
void vpn_reset_settings(vpn_client_t* vpn);

/* ============================================================================
 * Utility API
 * ============================================================================ */

/**
 * @brief Get Protocol Name
 * @param protocol Protocol
 * @return const char* Protocol name
 */
const char* vpn_get_protocol_name(vpn_protocol_t protocol);

/**
 * @brief Get State Name
 * @param state State
 * @return const char* State name
 */
const char* vpn_get_state_name(vpn_state_t state);

/**
 * @brief Format Speed
 * @param speed Speed (Mbps)
 * @return const char* Formatted string
 */
const char* vpn_format_speed(double speed);

/**
 * @brief Format Bytes
 * @param bytes Byte count
 * @return const char* Formatted string
 */
const char* vpn_format_bytes(uint64_t bytes);

/**
 * @brief Format Time
 * @param seconds Seconds
 * @return const char* Formatted string
 */
const char* vpn_format_time(uint32_t seconds);

/**
 * @brief Get VPN Client Version
 * @return const char* Version string
 */
const char* vpn_get_version(void);

/**
 * @brief Get VPN Client Name
 * @return const char* Name string
 */
const char* vpn_get_name(void);

#endif /* VPN_H */
