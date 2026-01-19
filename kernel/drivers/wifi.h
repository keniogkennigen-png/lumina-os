/**
 * LuminaOS Generic WiFi Driver Header
 * 
 * Header file for the WiFi driver containing data structures,
 * function prototypes, and definitions for wireless networking.
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#ifndef LUMINA_WIFI_DRIVER_H
#define LUMINA_WIFI_DRIVER_H

#include "driver_framework.h"

/**
 * WiFi driver version
 */
#define WIFI_DRIVER_VERSION "1.0.0"

/**
 * WiFi IOCTL request codes
 */
#define WIFI_IOCTL_SCAN                 _IO(IOCTL_BASE, 0x20)
#define WIFI_IOCTL_GET_SCAN_RESULTS     _IO(IOCTL_BASE, 0x21)
#define WIFI_IOCTL_CONNECT              _IO(IOCTL_BASE, 0x22)
#define WIFI_IOCTL_DISCONNECT           _IO(IOCTL_BASE, 0x23)
#define WIFI_IOCTL_GET_STATUS           _IO(IOCTL_BASE, 0x24)
#define WIFI_IOCTL_SET_MODE             _IO(IOCTL_BASE, 0x25)
#define WIFI_IOCTL_SET_AUTH             _IO(IOCTL_BASE, 0x26)
#define WIFI_IOCTL_SET_ENCRYPTION       _IO(IOCTL_BASE, 0x27)
#define WIFI_IOCTL_SET_POWER_SAVE       _IO(IOCTL_BASE, 0x28)
#define WIFI_IOCTL_GET_SIGNAL           _IO(IOCTL_BASE, 0x29)
#define WIFI_IOCTL_GET_RSSI             _IO(IOCTL_BASE, 0x2A)
#define WIFI_IOCTL_GET_LINK_QUALITY     _IO(IOCTL_BASE, 0x2B)
#define WIFI_IOCTL_SET_MAC_ADDRESS      _IO(IOCTL_BASE, 0x2C)
#define WIFI_IOCTL_GET_AP_INFO          _IO(IOCTL_BASE, 0x2D)
#define WIFI_IOCTL_ADD_NETWORK          _IO(IOCTL_BASE, 0x2E)
#define WIFI_IOCTL_REMOVE_NETWORK       _IO(IOCTL_BASE, 0x2F)
#define WIFI_IOCTL_LIST_NETWORKS        _IO(IOCTL_BASE, 0x30)
#define WIFI_IOCTL_SET_REGULATORY_DOMAIN _IO(IOCTL_BASE, 0x31)
#define WIFI_IOCTL_GET_REGULATORY_DOMAIN _IO(IOCTL_BASE, 0x32)
#define WIFI_IOCTL_SET_TX_POWER         _IO(IOCTL_BASE, 0x33)
#define WIFI_IOCTL_GET_TX_POWER         _IO(IOCTL_BASE, 0x34)
#define WIFI_IOCTL_SET_ANTENNA          _IO(IOCTL_BASE, 0x35)
#define WIFI_IOCTL_GET_ANTENNA          _IO(IOCTL_BASE, 0x36)

/**
 * WiFi security types
 */
typedef enum {
    WIFI_SECURITY_OPEN = 0,
    WIFI_SECURITY_WEP,
    WIFI_SECURITY_WPA,
    WIFI_SECURITY_WPA2,
    WIFI_SECURITY_WPA3,
    WIFI_SECURITY_WPA_WPA2,
    WIFI_SECURITY_WPA2_WPA3,
    WIFI_SECURITY_EAP,
    WIFI_SECURITY_ENTERPRISE,
    WIFI_SECURITY_UNKNOWN
} WiFiSecurityType;

/**
 * WiFi operation modes
 */
typedef enum {
    WIFI_MODE_STATION = 0,
    WIFI_MODE_AP,
    WIFI_MODE_ADHOC,
    WIFI_MODE_MONITOR,
    WIFI_MODE_MESH,
    WIFI_MODE_UNKNOWN
} WiFiOperationMode;

/**
 * WiFi band types
 */
typedef enum {
    WIFI_BAND_2_4_GHZ = 0,
    WIFI_BAND_5_GHZ,
    WIFI_BAND_6_GHZ,
    WIFI_BAND_60_GHZ,
    WIFI_BAND_DUAL,
    WIFI_BAND_UNKNOWN
} WiFiBand;

/**
 * WiFi connection state
 */
typedef enum {
    WIFI_STATE_DISCONNECTED = 0,
    WIFI_STATE_SCANNING,
    WIFI_STATE_CONNECTING,
    WIFI_STATE_CONNECTED,
    WIFI_STATE_AUTHENTICATING,
    WIFI_STATE_4WAY_HANDSHAKE,
    WIFI_STATE_GROUP_KEY_HANDSHAKE,
    WIFI_STATE_COMPLETED,
    WIFI_STATE_DISCONNECTING,
    WIFI_STATE_RECONNECTING
} WiFiConnectionState;

/**
 * WiFi authentication methods
 */
typedef enum {
    WIFI_AUTH_OPEN = 0,
    WIFI_AUTH_SHARED_KEY,
    WIFI_AUTH_WPA_PSK,
    WIFI_AUTH_WPA_EAP,
    WIFI_AUTH_WPA2_PSK,
    WIFI_AUTH_WPA2_EAP,
    WIFI_AUTH_WPA3_SAE,
    WIFI_AUTH_WPA3_EAP,
    WIFI_AUTH_OWE,
    WIFI_AUTH_DPP,
    WIFI_AUTH_UNKNOWN
} WiFiAuthenticationMethod;

/**
 * WiFi encryption types
 */
typedef enum {
    WIFI_ENCRYPTION_NONE = 0,
    WIFI_ENCRYPTION_WEP,
    WIFI_ENCRYPTION_TKIP,
    WIFI_ENCRYPTION_CCMP,
    WIFI_ENCRYPTION_GCMP,
    WIFI_ENCRYPTION_GCMP_256,
    WIFI_ENCRYPTION_BIP,
    WIFI_ENCRYPTION_UNKNOWN
} WiFiEncryptionType;

/**
 * WiFi channel information
 */
typedef struct {
    uint8_t channel_number;
    WiFiBand band;
    uint32_t frequency;
    uint8_t max_tx_power;
    int dfs_required;
    int active;
} WiFiChannel;

/**
 * WiFi access point information
 */
typedef struct {
    char ssid[33];              /* SSID string (up to 32 characters + null) */
    uint8_t bssid[6];           /* BSSID (MAC address) */
    WiFiSecurityType security;
    WiFiBand band;
    int8_t signal_strength;     /* Signal strength in dBm */
    uint8_t signal_percent;     /* Signal strength as percentage */
    uint8_t channel;
    uint32_t frequency;
    uint16_t beacon_interval;
    uint16_t capability;
    uint8_t wps_supported;
    uint8_t wpa_version;
    uint8_t rsn_version;
    uint8_t* ie_data;           /* Information element data */
    uint16_t ie_length;
    uint64_t last_seen;         /* Timestamp of last beacon received */
    int8_t noise_level;         /* Noise level in dBm */
    uint16_t connection_count;
} WiFiAccessPoint;

/**
 * WiFi network configuration
 */
typedef struct {
    char ssid[33];
    char password[64];
    WiFiSecurityType security;
    WiFiAuthenticationMethod auth_method;
    WiFiEncryptionType encryption;
    uint8_t bssid[6];           /* Specific BSSID to connect to (optional) */
    uint8_t channel;            /* Specific channel (optional) */
    int hidden_network;         /* Hidden network flag */
    int priority;               /* Network priority */
    int auto_connect;           /* Auto-connect flag */
    int save_credential;        /* Save credentials flag */
} WiFiNetworkConfig;

/**
 * WiFi connection parameters
 */
typedef struct {
    WiFiNetworkConfig* config;
    WiFiAccessPoint* access_point;
    WiFiConnectionState state;
    uint8_t sta_address[6];     /* Local station address */
    uint8_t ap_address[6];      /* AP BSSID */
    int16_t rssi;               /* Current RSSI */
    uint8_t link_quality;       /* Link quality percentage */
    uint32_t tx_rate;           /* Current TX rate in Mbps */
    uint32_t rx_rate;           /* Current RX rate in Mbps */
    uint64_t bytes_sent;        /* Total bytes sent */
    uint64_t bytes_received;    /* Total bytes received */
    uint64_t last_activity;     /* Last activity timestamp */
} WiFiConnection;

/**
 * WiFi device statistics
 */
typedef struct {
    uint64_t bytes_transmitted;
    uint64_t bytes_received;
    uint64_t packets_transmitted;
    uint64_t packets_received;
    uint64_t tx_errors;
    uint64_t rx_errors;
    uint64_t tx_dropped;
    uint64_t rx_dropped;
    uint64_t retry_count;
    uint64_t frame_retry_count;
    uint64_t beacon_count;
    uint64_t association_count;
    uint64_t disassociation_count;
    int16_t current_rssi;
    uint8_t current_signal_percent;
    uint8_t current_link_quality;
    uint32_t current_tx_rate;
    uint32_t current_rx_rate;
    uint32_t channel;
    uint64_t scan_count;
    uint64_t scan_duration_ms;
} WiFiStatistics;

/**
 * WiFi regulatory domain
 */
typedef struct {
    char country_code[3];       /* ISO country code */
    uint8_t environment;        /* Environment indicator */
    WiFiBand allowed_bands;
    uint8_t max_tx_power_2g;    /* Max TX power for 2.4GHz in dBm */
    uint8_t max_tx_power_5g;    /* Max TX power for 5GHz in dBm */
    uint8_t max_tx_power_6g;    /* Max TX power for 6GHz in dBm */
} WiFiRegulatoryDomain;

/**
 * WiFi power save modes
 */
typedef enum {
    WIFI_POWER_SAVE_OFF = 0,
    WIFI_POWER_SAVE_PS_POLL,
    WIFI_POWER_SAVE_UAPSD,
    WIFI_POWER_SAVE_WMM,
    WIFI_POWER_SAVE_WMM_PS
} WiFiPowerSaveMode;

/**
 * WiFi TX power level
 */
typedef struct {
    uint8_t level;              /* Power level (0-100) */
    uint8_t tx_power_dbm;       /* TX power in dBm */
    int auto_power;             /* Auto TX power control */
} WiFiTxPower;

/**
 * WiFi antenna configuration
 */
typedef struct {
    uint8_t antenna_available;  /* Number of antennas */
    uint8_t antenna_selected;   /* Currently selected antenna */
    uint8_t antenna_diversity;  /* Antenna diversity mode */
    int tx_antenna_mask;
    int rx_antenna_mask;
} WiFiAntennaConfig;

/**
 * WiFi driver configuration
 */
typedef struct {
    char interface_name[16];
    WiFiOperationMode mode;
    WiFiBand band_preference;
    int channels_2g[14];        /* Enabled 2.4GHz channels */
    int channels_5g[42];        /* Enabled 5GHz channels */
    int channels_6g[59];        /* Enabled 6GHz channels */
    int auto_channel;
    uint8_t regulatory_domain[3];
    WiFiPowerSaveMode power_save;
    int frameburst;
    int amsdu;
    int ampdu;
    uint8_t ampdu_density;
    uint8_t ampdu_factor;
    int greenfield;
    int wmm;
    int uapsd;
    int wps_enabled;
} WiFiDriverConfig;

/**
 * Scan parameters
 */
typedef struct {
    WiFiBand band;              /* Band to scan (0 = all) */
    int8_t scan_type;           /* Active or passive scan */
    uint32_t min_channel_time;
    uint32_t max_channel_time;
    uint32_t probe_delay;
    uint8_t ssid[33];           /* Specific SSID to scan for (optional) */
    int hidden_ssid;            /* Scan for hidden SSIDs */
    uint8_t bssid[6];           /* Specific BSSID to scan for (optional) */
} WiFiScanParams;

/**
 * Saved network entry
 */
typedef struct {
    char ssid[33];
    WiFiSecurityType security;
    uint8_t bssid[6];
    uint8_t priority;
    uint8_t flags;
    uint8_t wep_key[5][27];     /* WEP keys */
    int wep_tx_key;
    uint8_t psk[32];            /* WPA/WPA2 PSK */
    uint8_t sae_password[128];  /* SAE password */
    uint8_t enterprise_identity[64];
    uint64_t last_connected;
    uint64_t connection_count;
} SavedNetworkEntry;

/**
 * WiFi mesh configuration
 */
typedef struct {
    char mesh_id[33];
    uint8_t mesh_address[6];
    uint8_t peer_address[6];
    int mesh_connected;
    uint32_t mesh_fwd_rate;
    uint32_t mesh_mcast_rate;
} WiFiMeshConfig;

/**
 * WiFi WPA/RSN information element
 */
typedef struct {
    uint16_t version;
    uint16_t group_cipher;
    uint16_t pairwise_cipher_count;
    uint16_t pairwise_ciphers[4];
    uint16_t auth_ suite_count;
    uint16_t auth_suites[4];
    uint16_t capabilities;
    uint8_t pmkid_count;
    uint8_t pmkid[32][16];
    uint8_t group_mgmt_cipher;
} WiFiRSNIe;

/**
 * WiFi device capabilities
 */
typedef struct {
    uint16_t interface_mode;    /* Supported interface modes */
    uint16_t cipher_suites;     /* Supported cipher suites */
    uint8_t max_scan_ssids;
    uint8_t max_roaming_time;
    uint16_t hw_version;
    uint16_t sw_version;
    uint32_t fw_version;
    uint8_t num_antennas;
    uint8_t tx_antenna_mask;
    uint8_t rx_antenna_mask;
    uint8_t max_tx_power;
    uint8_t min_tx_power;
    uint32_t freq_range_min;
    uint32_t freq_range_max;
    int40_t max_ampdu_length;
    uint8_t max_ampdu_density;
    uint8_t max_mcs[16];
    uint8_t supported_channels;
} WiFiDeviceCaps;

/**
 * Function prototypes
 */

/**
 * Initialize WiFi driver
 * @return 0 on success, negative error code on failure
 */
int wifi_driver_init(void);

/**
 * Probe for WiFi devices
 * @return Number of devices found, negative error code on failure
 */
int wifi_driver_probe(void);

/**
 * Remove WiFi device
 * @param device_id Device to remove
 * @return 0 on success, negative error code on failure
 */
int wifi_driver_remove(uint32_t device_id);

/**
 * Read from WiFi device
 */
ssize_t wifi_driver_read(uint32_t device_id, void* buffer, size_t count, uint64_t offset);

/**
 * Write to WiFi device
 */
ssize_t wifi_driver_write(uint32_t device_id, const void* buffer, size_t count, uint64_t offset);

/**
 * Control WiFi device
 */
int wifi_driver_ioctl(uint32_t device_id, uint32_t request, void* arg);

/**
 * Handle WiFi device interrupt
 */
int wifi_driver_interrupt(uint32_t device_id);

/**
 * Suspend WiFi device
 */
int wifi_driver_suspend(uint32_t device_id);

/**
 * Resume WiFi device
 */
int wifi_driver_resume(uint32_t device_id);

/**
 * Clean up WiFi driver
 */
void wifi_driver_cleanup(void);

/**
 * Start WiFi scan
 * @param params Scan parameters
 * @return 0 on success, negative error code on failure
 */
int wifi_start_scan(WiFiScanParams* params);

/**
 * Get scan results
 * @param results Array to store access points
 * @param max_results Maximum number of results to return
 * @return Number of access points found
 */
int wifi_get_scan_results(WiFiAccessPoint* results, int max_results);

/**
 * Connect to network
 * @param config Network configuration
 * @return 0 on success, negative error code on failure
 */
int wifi_connect(WiFiNetworkConfig* config);

/**
 * Disconnect from network
 * @return 0 on success, negative error code on failure
 */
int wifi_disconnect(void);

/**
 * Get connection status
 * @param status Pointer to store connection status
 * @return 0 on success, negative error code on failure
 */
int wifi_get_status(WiFiConnection* status);

/**
 * Add saved network
 * @param network Network configuration to save
 * @return 0 on success, negative error code on failure
 */
int wifi_add_network(WiFiNetworkConfig* network);

/**
 * Remove saved network
 * @param ssid SSID of network to remove
 * @return 0 on success, negative error code on failure
 */
int wifi_remove_network(const char* ssid);

/**
 * List saved networks
 * @param networks Array to store network list
 * @param max_count Maximum number of networks to return
 * @return Number of saved networks
 */
int wifi_list_networks(SavedNetworkEntry* networks, int max_count);

/**
 * Get device statistics
 * @param stats Pointer to store statistics
 * @return 0 on success, negative error code on failure
 */
int wifi_get_statistics(WiFiStatistics* stats);

/**
 * Clear device statistics
 * @return 0 on success, negative error code on failure
 */
int wifi_clear_statistics(void);

/**
 * Set operating mode
 * @param mode Operating mode to set
 * @return 0 on success, negative error code on failure
 */
int wifi_set_mode(WiFiOperationMode mode);

/**
 * Get operating mode
 * @param mode Pointer to store current mode
 * @return 0 on success, negative error code on failure
 */
int wifi_get_mode(WiFiOperationMode* mode);

/**
 * Set regulatory domain
 * @param country_code ISO country code
 * @return 0 on success, negative error code on failure
 */
int wifi_set_regulatory_domain(const char* country_code);

/**
 * Get regulatory domain
 * @param domain Pointer to store regulatory domain
 * @return 0 on success, negative error code on failure
 */
int wifi_get_regulatory_domain(WiFiRegulatoryDomain* domain);

/**
 * Set TX power
 * @param power TX power configuration
 * @return 0 on success, negative error code on failure
 */
int wifi_set_tx_power(WiFiTxPower* power);

/**
 * Get TX power
 * @param power Pointer to store TX power
 * @return 0 on success, negative error code on failure
 */
int wifi_get_tx_power(WiFiTxPower* power);

/**
 * Set antenna configuration
 * @param antenna Antenna configuration
 * @return 0 on success, negative error code on failure
 */
int wifi_set_antenna(WiFiAntennaConfig* antenna);

/**
 * Get antenna configuration
 * @param antenna Pointer to store antenna configuration
 * @return 0 on success, negative error code on failure
 */
int wifi_get_antenna(WiFiAntennaConfig* antenna);

/**
 * Set MAC address
 * @param mac New MAC address
 * @return 0 on success, negative error code on failure
 */
int wifi_set_mac_address(uint8_t* mac);

/**
 * Get MAC address
 * @param mac Buffer to store MAC address
 * @return 0 on success, negative error code on failure
 */
int wifi_get_mac_address(uint8_t* mac);

/**
 * Get current RSSI
 * @param rssi Pointer to store RSSI value
 * @return 0 on success, negative error code on failure
 */
int wifi_get_rssi(int16_t* rssi);

/**
 * Get signal quality
 * @param quality Pointer to store signal quality (0-100)
 * @return 0 on success, negative error code on failure
 */
int wifi_get_signal_quality(uint8_t* quality);

/**
 * Set power save mode
 * @param mode Power save mode
 * @return 0 on success, negative error code on failure
 */
int wifi_set_power_save(WiFiPowerSaveMode mode);

/**
 * Get power save mode
 * @param mode Pointer to store power save mode
 * @return 0 on success, negative error code on failure
 */
int wifi_get_power_save(WiFiPowerSaveMode* mode);

/**
 * Associate with access point
 * @param bssid BSSID of access point
 * @return 0 on success, negative error code on failure
 */
int wifi_associate(uint8_t* bssid);

/**
 * Disassociate from access point
 * @param reason Disconnection reason code
 * @return 0 on success, negative error code on failure
 */
int wifi_disassociate(uint8_t reason);

/**
 * Send authentication request
 * @param bssid Target BSSID
 * @param auth_method Authentication method
 * @return 0 on success, negative error code on failure
 */
int wifi_authenticate(uint8_t* bssid, WiFiAuthenticationMethod auth_method);

/**
 * Send association request
 * @param bssid Target BSSID
 * @param ssid Network SSID
 * @return 0 on success, negative error code on failure
 */
int wifi_associate_request(uint8_t* bssid, char* ssid);

/**
 * Process received frame
 * @param frame_data Frame data
 * @param frame_length Frame length
 */
void wifi_process_frame(uint8_t* frame_data, uint16_t frame_length);

/**
 * Get device capabilities
 * @param caps Pointer to store capabilities
 * @return 0 on success, negative error code on failure
 */
int wifi_get_caps(WiFiDeviceCaps* caps);

/**
 * Parse RSN information element
 * @param ie_data IE data
 * @param ie_length IE length
 * @param rsn Pointer to RSN structure
 * @return 0 on success, negative error code on failure
 */
int wifi_parse_rsn_ie(uint8_t* ie_data, uint16_t ie_length, WiFiRSNIe* rsn);

/**
 * Parse WPA information element
 * @param ie_data IE data
 * @param ie_length IE length
 * @param rsn Pointer to RSN structure
 * @return 0 on success, negative error code on failure
 */
int wifi_parse_wpa_ie(uint8_t* ie_data, uint16_t ie_length, WiFiRSNIe* rsn);

/**
 * Calculate WPA PMK
 * @param password Password
 * @param ssid SSID
 * @param ssid_length SSID length
 * @param pmk Output PMK buffer (32 bytes)
 */
void wifi_calculate_pmk(const char* password, uint8_t* ssid, uint8_t ssid_length, uint8_t* pmk);

/**
 * Calculate WPA PTK
 * @param pmk PMK
 * @param bssid BSSID
 * @param sta_address Station address
 * @param anonce ANonce
 * @param snonce SNonce
 * @param ptk Output PTK buffer
 * @param ptk_length PTK length
 */
void wifi_calculate_ptk(uint8_t* pmk, uint8_t* bssid, uint8_t* sta_address,
                        uint8_t* anonce, uint8_t* snonce, uint8_t* ptk, uint16_t* ptk_length);

/**
 * Driver entry point
 */
int driver_entry(void);

/**
 * Driver exit point
 */
void driver_exit(void);

#endif /* LUMINA_WIFI_DRIVER_H */
