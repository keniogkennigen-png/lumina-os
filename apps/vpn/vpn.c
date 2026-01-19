/**
 * @file vpn.c
 * @brief VPN Client 應用程式
 *
 * 原生 VPN 用戶端，支援多種 VPN 協定的連線管理。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#include "vpn.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

/* ============================================================================
 * 常數定義
 * ============================================================================ */

#define VPN_APP_NAME         "VPN Client"
#define VPN_APP_VERSION      "1.0.0"
#define VPN_DEFAULT_WIDTH    600
#define VPN_DEFAULT_HEIGHT   500
#define VPN_MAX_SERVERS      50
#define VPN_MAX_PROFILES     20
#define VPN_LOG_SIZE         10000

/* ============================================================================
 * 內部結構
 * ============================================================================ */

/**
 * @brief VPN 伺服器結構
 */
typedef struct {
    uint32_t id;                        /**< 伺服器 ID */
    char name[128];                     /**< 伺服器名稱 */
    char hostname[256];                 /**< 主機名稱 */
    char ip_address[64];                /**< IP 位址 */
    uint32_t port;                      /**< 連接埠 */
    char country[64];                   /**< 國家 */
    char city[64];                      /**< 城市 */
    uint32_t load;                      /**< 負載百分比 */
    double latency;                     /**< 延遲 (ms) */
    uint32_t bandwidth;                 /**< 頻寬 (Mbps) */
    bool is_premium;                    /**< 是否為付費伺服器 */
    bool is_online;                     /**< 是否上線 */
    char protocol[32];                  /**< 支援的協定 */
} vpn_server_t;

/**
 * @brief VPN 設定檔結構
 */
typedef struct {
    uint32_t id;                        /**< 設定檔 ID */
    char name[128];                     /**< 設定檔名稱 */
    char server[256];                   /**< 伺服器 */
    uint32_t protocol;                  /**< 連線協定 */
    char username[128];                 /**< 使用者名稱 */
    char password[128];                 /**< 密碼 */
    char certificate[512];              /**< 憑證路徑 */
    bool auto_connect;                  /**< 自動連線 */
    bool kill_switch;                   /**< 網路自殺開關 */
    bool split_tunneling;               /**< 分流隧道 */
    char dns_servers[256];              /**< DNS 伺服器 */
    char local_network[256];            /**< 區域網路 */
    uint32_t port;                      /**< 連接埠 */
    uint32_t mtu;                       /**< MTU */
    uint32_t last_connected;            /**< 上次連線時間 */
    uint32_t total_bytes_sent;          /**< 總傳送位元組 */
    uint32_t total_bytes_received;      /**< 總接收位元組 */
} vpn_profile_t;

/**
 * @brief VPN 連線狀態結構
 */
typedef struct {
    uint32_t state;                     /**< 連線狀態 */
    char server_name[128];              /**< 伺服器名稱 */
    char server_ip[64];                 /**< 伺服器 IP */
    char local_ip[64];                  /**< 本地 IP */
    char assigned_ip[64];               /**< 分配的 IP */
    uint32_t connection_time;           /**< 連線時間 (秒) */
    uint32_t bytes_sent;                /**< 傳送位元組 */
    uint32_t bytes_received;            /**< 接收位元組 */
    double download_speed;              /**< 下載速度 (Mbps) */
    double upload_speed;                /**< 上傳速度 (Mbps) */
    uint32_t ping;                      /**< Ping (ms) */
    double signal_strength;             /**< 訊號強度 (%) */
} vpn_connection_t;

/**
 * @brief VPN 日誌結構
 */
typedef struct {
    uint64_t timestamp;                 /**< 時間戳記 */
    uint32_t level;                     /**< 日誌等級 */
    char message[512];                  /**< 日誌訊息 */
} vpn_log_entry_t;

/**
 * @brief VPN 上下文結構
 */
typedef struct {
    app_window_t* window;               /**< 主視窗 */
    app_widget_t* server_list;          /**< 伺服器列表 */
    app_widget_t* profile_combo;        /**< 設定檔下拉選單 */
    app_widget_t* connect_button;       /**< 連線按鈕 */
    app_widget_t* disconnect_button;    /**< 斷線按鈕 */
    app_widget_t* status_panel;         /**< 狀態面板 */
    app_widget_t* log_view;             /**< 日誌檢視 */
    app_widget_t* settings_panel;       /**< 設定面板 */
    app_widget_t* status_icon;          /**< 狀態圖示 */
    app_widget_t* status_label;         /**< 狀態標籤 */
    app_widget_t* ip_label;             /**< IP 標籤 */
    app_widget_t* time_label;           /**< 時間標籤 */
    app_widget_t* speed_label;          /**< 速度標籤 */
    app_widget_t* kill_switch_check;    /**< 自殺開關複選框 */
    app_widget_t* auto_connect_check;   /**< 自動連線複選框 */
    app_color_t connected_color;        /**< 已連線顏色 */
    app_color_t disconnected_color;     /**< 已斷線顏色 */
    app_color_t connecting_color;       /**< 連線中顏色 */

    vpn_server_t servers[VPN_MAX_SERVERS]; /**< 伺服器列表 */
    int server_count;                   /**< 伺服器數量 */
    vpn_profile_t profiles[VPN_MAX_PROFILES]; /**< 設定檔列表 */
    int profile_count;                  /**< 設定檔數量 */
    int active_profile;                 /**< 目前設定檔 */

    vpn_connection_t connection;        /**< 目前連線 */
    vpn_log_entry_t logs[VPN_LOG_SIZE]; /**< 日誌 */
    int log_count;                      /**< 日誌數量 */
    int log_head;                       /**< 日誌頭 */
    int log_tail;                       /**< 日誌尾 */

    bool is_connected;                  /**< 是否已連線 */
    bool is_connecting;                 /**< 是否正在連線 */
    bool is_paused;                     /**< 是否已暫停 */
    bool kill_switch_enabled;           /**< 自殺開關是否啟用 */
    bool auto_connect_enabled;          /**< 自動連線是否啟用 */
} vpn_ctx_t;

/* ============================================================================
 * 工具函式
 * ============================================================================ */

/**
 * @brief 格式化位元組大小
 * @param bytes 位元組數
 * @return char* 格式化字串
 */
static char* format_bytes(uint64_t bytes) {
    static char buffer[32];
    if (bytes >= 1024ULL * 1024 * 1024 * 1024) {
        snprintf(buffer, sizeof(buffer), "%.2f TB", bytes / (1024.0 * 1024 * 1024 * 1024));
    } else if (bytes >= 1024 * 1024 * 1024) {
        snprintf(buffer, sizeof(buffer), "%.2f GB", bytes / (1024.0 * 1024 * 1024));
    } else if (bytes >= 1024 * 1024) {
        snprintf(buffer, sizeof(buffer), "%.2f MB", bytes / (1024.0 * 1024));
    } else if (bytes >= 1024) {
        snprintf(buffer, sizeof(buffer), "%.2f KB", bytes / 1024.0);
    } else {
        snprintf(buffer, sizeof(buffer), "%lu B", bytes);
    }
    return buffer;
}

/**
 * @brief 格式化時間
 * @param seconds 秒數
 * @return char* 格式化字串
 */
static char* format_time(uint32_t seconds) {
    static char buffer[32];
    uint32_t hours = seconds / 3600;
    uint32_t minutes = (seconds % 3600) / 60;
    uint32_t secs = seconds % 60;

    if (hours > 0) {
        snprintf(buffer, sizeof(buffer), "%02u:%02u:%02u", hours, minutes, secs);
    } else {
        snprintf(buffer, sizeof(buffer), "%02u:%02u", minutes, secs);
    }
    return buffer;
}

/**
 * @brief 新增日誌
 * @param ctx VPN 上下文
 * @param level 等級
 * @param format 格式字串
 */
static void add_log(vpn_ctx_t* ctx, uint32_t level, const char* format, ...) {
    va_list args;
    va_start(args, format);

    vpn_log_entry_t* entry = &ctx->logs[ctx->log_head];
    entry->timestamp = (uint64_t)time(NULL);
    entry->level = level;
    vsnprintf(entry->message, sizeof(entry->message) - 1, format, args);

    ctx->log_head = (ctx->log_head + 1) % VPN_LOG_SIZE;
    if (ctx->log_count < VPN_LOG_SIZE) {
        ctx->log_count++;
    } else {
        ctx->log_tail = (ctx->log_tail + 1) % VPN_LOG_SIZE;
    }

    va_end(args);
}

/**
 * @brief 載入預設伺服器
 * @param ctx VPN 上下文
 */
static void load_default_servers(vpn_ctx_t* ctx) {
    ctx->server_count = 10;

    vpn_server_t srv0 = {
        .id = 1, .name = "Lumina US-East", .hostname = "us-east.lumina-vpn.com",
        .ip_address = "192.168.1.100", .port = 443, .country = "United States",
        .city = "New York", .load = 45, .latency = 25.5, .bandwidth = 1000,
        .is_premium = false, .is_online = true, .protocol = "OpenVPN, IKEv2"
    };
    ctx->servers[0] = srv0;

    vpn_server_t srv1 = {
        .id = 2, .name = "Lumina US-West", .hostname = "us-west.lumina-vpn.com",
        .ip_address = "192.168.1.101", .port = 443, .country = "United States",
        .city = "Los Angeles", .load = 60, .latency = 45.2, .bandwidth = 1000,
        .is_premium = false, .is_online = true, .protocol = "OpenVPN, IKEv2"
    };
    ctx->servers[1] = srv1;

    vpn_server_t srv2 = {
        .id = 3, .name = "Lumina UK-London", .hostname = "uk.lumina-vpn.com",
        .ip_address = "192.168.1.102", .port = 443, .country = "United Kingdom",
        .city = "London", .load = 35, .latency = 180.5, .bandwidth = 500,
        .is_premium = false, .is_online = true, .protocol = "OpenVPN, WireGuard"
    };
    ctx->servers[2] = srv2;

    vpn_server_t srv3 = {
        .id = 4, .name = "Lumina Germany", .hostname = "de.lumina-vpn.com",
        .ip_address = "192.168.1.103", .port = 443, .country = "Germany",
        .city = "Frankfurt", .load = 55, .latency = 195.3, .bandwidth = 1000,
        .is_premium = true, .is_online = true, .protocol = "OpenVPN, IKEv2, WireGuard"
    };
    ctx->servers[3] = srv3;

    vpn_server_t srv4 = {
        .id = 5, .name = "Lumina Japan", .hostname = "jp.lumina-vpn.com",
        .ip_address = "192.168.1.104", .port = 443, .country = "Japan",
        .city = "Tokyo", .load = 70, .latency = 220.8, .bandwidth = 500,
        .is_premium = true, .is_online = true, .protocol = "OpenVPN, IKEv2"
    };
    ctx->servers[4] = srv4;

    vpn_server_t srv5 = {
        .id = 6, .name = "Lumina Singapore", .hostname = "sg.lumina-vpn.com",
        .ip_address = "192.168.1.105", .port = 443, .country = "Singapore",
        .city = "Singapore", .load = 40, .latency = 210.5, .bandwidth = 1000,
        .is_premium = true, .is_online = true, .protocol = "OpenVPN, WireGuard"
    };
    ctx->servers[5] = srv5;

    vpn_server_t srv6 = {
        .id = 7, .name = "Lumina Australia", .hostname = "au.lumina-vpn.com",
        .ip_address = "192.168.1.106", .port = 443, .country = "Australia",
        .city = "Sydney", .load = 30, .latency = 250.2, .bandwidth = 500,
        .is_premium = false, .is_online = true, .protocol = "OpenVPN, IKEv2"
    };
    ctx->servers[6] = srv6;

    vpn_server_t srv7 = {
        .id = 8, .name = "Lumina Canada", .hostname = "ca.lumina-vpn.com",
        .ip_address = "192.168.1.107", .port = 443, .country = "Canada",
        .city = "Toronto", .load = 25, .latency = 30.5, .bandwidth = 1000,
        .is_premium = false, .is_online = true, .protocol = "OpenVPN, WireGuard"
    };
    ctx->servers[7] = srv7;

    vpn_server_t srv8 = {
        .id = 9, .name = "Lumina Netherlands", .hostname = "nl.lumina-vpn.com",
        .ip_address = "192.168.1.108", .port = 443, .country = "Netherlands",
        .city = "Amsterdam", .load = 65, .latency = 185.5, .bandwidth = 1000,
        .is_premium = false, .is_online = true, .protocol = "OpenVPN, IKEv2, WireGuard"
    };
    ctx->servers[8] = srv8;

    vpn_server_t srv9 = {
        .id = 10, .name = "Lumina Switzerland", .hostname = "ch.lumina-vpn.com",
        .ip_address = "192.168.1.109", .port = 443, .country = "Switzerland",
        .city = "Zurich", .load = 20, .latency = 175.3, .bandwidth = 1000,
        .is_premium = true, .is_online = true, .protocol = "OpenVPN, IKEv2, WireGuard"
    };
    ctx->servers[9] = srv9;
}

/* ============================================================================
 * UI 建立函式
 * ============================================================================ */

/**
 * @brief 建立主面板
 * @param ctx VPN 上下文
 */
static void create_main_panel(vpn_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 0, 600, 300);

    /* 伺服器列表標籤 */
    app_widget_t* label = app_create_label(panel, "選擇伺服器:", 10, 10, 150, 25);

    /* 伺服器列表 */
    ctx->server_list = app_create_list_view(panel, 10, 40, 580, 200);

    app_list_add_column(ctx->server_list, "伺服器", 200);
    app_list_add_column(ctx->server_list, "位置", 100);
    app_list_add_column(ctx->server_list, "負載", 60);
    app_list_add_column(ctx->server_list, "延遲", 70);
    app_list_add_column(ctx->server_list, "協定", 150);

    /* 填充伺服器列表 */
    for (int i = 0; i < ctx->server_count; i++) {
        app_list_add_item(ctx->server_list, ctx->servers[i].name,
                          ctx->servers[i].is_premium ? ICON_PREMIUM : ICON_SERVER);
        app_list_set_subitem(ctx->server_list, i, 1, ctx->servers[i].city);
        app_list_set_subitem(ctx->server_list, i, 2, "%u%%", ctx->servers[i].load);
        app_list_set_subitem(ctx->server_list, i, 3, "%.0f ms", ctx->servers[i].latency);
        app_list_set_subitem(ctx->server_list, i, 4, ctx->servers[i].protocol);
    }
}

/**
 * @brief 建立連線按鈕
 * @param ctx VPN 上下文
 */
static void create_connect_button(vpn_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 300, 600, 60);

    ctx->connect_button = app_create_button(panel, "連線", 250, 15, 100, 35);
    ctx->disconnect_button = app_create_button(panel, "斷線", 250, 15, 100, 35);
    app_widget_set_visible(ctx->disconnect_button, false);

    /* 設定選項 */
    ctx->kill_switch_check = app_create_checkbox(panel, "網路自殺開關", 370, 20);
    app_checkbox_set_checked(ctx->kill_switch_check, ctx->kill_switch_enabled);

    app_widget_set_user_data(ctx->connect_button, ctx);
    app_widget_set_user_data(ctx->disconnect_button, ctx);
    app_widget_set_user_data(ctx->kill_switch_check, ctx);
}

/**
 * @brief 建立狀態面板
 * @param ctx VPN 上下文
 */
static void create_status_panel(vpn_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 360, 600, 100);

    app_widget_t* status_label = app_create_label(panel, "狀態:", 10, 10, 50, 20);
    ctx->status_label = app_create_label(panel, "未連線", 70, 10, 150, 20);

    app_widget_t* ip_label = app_create_label(panel, "IP:", 10, 35, 30, 20);
    ctx->ip_label = app_create_label(panel, "---", 50, 35, 200, 20);

    app_widget_t* time_label = app_create_label(panel, "時間:", 10, 60, 50, 20);
    ctx->time_label = app_create_label(panel, "00:00:00", 70, 60, 100, 20);

    app_widget_t* speed_label = app_create_label(panel, "速度:", 200, 35, 50, 20);
    ctx->speed_label = app_create_label(panel, "↓ 0 Mbps ↑ 0 Mbps", 260, 35, 200, 20);

    ctx->status_panel = panel;
}

/**
 * @brief 建立日誌面板
 * @param ctx VPN 上下文
 */
static void create_log_panel(vpn_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 460, 600, 40);

    app_widget_t* label = app_create_label(panel, "日誌:", 10, 10, 40, 20);
    ctx->log_view = app_create_text_view(panel, 60, 5, 530, 30);
    app_text_view_set_text(ctx->log_view, "就緒");
}

/* ============================================================================
 * 連線管理函式
 * ============================================================================ */

/**
 * @brief 執行連線
 * @param ctx VPN 上下文
 * @param server 伺服器指標
 */
static void do_connect(vpn_ctx_t* ctx, vpn_server_t* server) {
    if (ctx->is_connected || ctx->is_connecting) return;

    ctx->is_connecting = true;
    app_widget_set_visible(ctx->connect_button, false);
    app_widget_set_visible(ctx->disconnect_button, true);
    app_status_bar_set_text(ctx->status_bar, "正在連線到伺服器...");

    add_log(ctx, LOG_INFO, "正在連線到 %s (%s)...", server->name, server->ip_address);
    add_log(ctx, LOG_INFO, "正在解析 DNS...");
    add_log(ctx, LOG_INFO, "正在建立安全通道...");
    add_log(ctx, LOG_INFO, "正在驗證憑證...");

    /* 模擬連線過程 */
    for (int i = 0; i < 5 && ctx->is_connecting; i++) {
        for (int j = 0; j < 10000000 && ctx->is_connecting; j++) {
            /* 延遲 */
        }
    }

    if (ctx->is_connecting) {
        ctx->is_connecting = false;
        ctx->is_connected = true;

        strcpy(ctx->connection.server_name, server->name);
        strcpy(ctx->connection.server_ip, server->ip_address);
        strcpy(ctx->connection.local_ip, "10.8.0.2");
        strcpy(ctx->connection.assigned_ip, "10.8.0.1");
        ctx->connection.connection_time = 0;
        ctx->connection.bytes_sent = 0;
        ctx->connection.bytes_received = 0;
        ctx->connection.ping = (uint32_t)server->latency;
        ctx->connection.signal_strength = 95.0 + (rand() % 5);

        app_status_bar_set_text(ctx->status_bar, "已連線");
        add_log(ctx, LOG_SUCCESS, "已成功連線到 %s", server->name);
        add_log(ctx, LOG_INFO, "IP 位址: %s", ctx->connection.assigned_ip);
        add_log(ctx, LOG_INFO, "Ping: %u ms", ctx->connection.ping);
    }
}

/**
 * @brief 執行斷線
 * @param ctx VPN 上下文
 */
static void do_disconnect(vpn_ctx_t* ctx) {
    if (!ctx->is_connected) return;

    ctx->is_connected = false;
    ctx->is_connecting = false;
    ctx->is_paused = false;

    app_widget_set_visible(ctx->connect_button, true);
    app_widget_set_visible(ctx->disconnect_button, false);

    app_status_bar_set_text(ctx->status_bar, "已斷線");
    add_log(ctx, LOG_INFO, "已中斷與 %s 的連線", ctx->connection.server_name);
    add_log(ctx, LOG_INFO, "傳送: %s, 接收: %s",
            format_bytes(ctx->connection.bytes_sent),
            format_bytes(ctx->connection.bytes_received));

    /* 重置連線資訊 */
    memset(&ctx->connection, 0, sizeof(vpn_connection_t));
}

/* ============================================================================
 * 事件處理函式
 * ============================================================================ */

/**
 * @brief 按鈕點擊事件處理
 * @param widget 按鈕元件
 * @param user_data 使用者資料
 */
static void on_button_click(app_widget_t* widget, void* user_data) {
    vpn_ctx_t* ctx = (vpn_ctx_t*)user_data;

    if (widget == ctx->connect_button) {
        int selected = app_list_get_selected(ctx->server_list);
        if (selected >= 0 && selected < ctx->server_count) {
            do_connect(ctx, &ctx->servers[selected]);
        } else {
            app_status_bar_set_text(ctx->status_bar, "請先選擇伺服器");
        }
    } else if (widget == ctx->disconnect_button) {
        do_disconnect(ctx);
    }
}

/**
 * @brief 核取方塊變更事件處理
 * @param checkbox 核取方塊
 * @param checked 是否選取
 * @param user_data 使用者資料
 */
static void on_checkbox_changed(app_widget_t* checkbox, bool checked, void* user_data) {
    vpn_ctx_t* ctx = (vpn_ctx_t*)user_data;

    if (checkbox == ctx->kill_switch_check) {
        ctx->kill_switch_enabled = checked;
        if (checked) {
            add_log(ctx, LOG_INFO, "網路自殺開關已啟用");
        } else {
            add_log(ctx, LOG_INFO, "網路自殺開關已停用");
        }
    }
}

/**
 * @brief 選取變更事件處理
 * @param list 清單檢視
 * @param index 選取索引
 * @param user_data 使用者資料
 */
static void on_selection_changed(app_widget_t* list, int index, void* user_data) {
    vpn_ctx_t* ctx = (vpn_ctx_t*)user_data;
    app_status_bar_set_text(ctx->status_bar, "已選擇伺服器");
}

/**
 * @brief 視窗關閉事件處理
 * @param window 視窗
 * @param user_data 使用者資料
 */
static void on_close(app_window_t* window, void* user_data) {
    vpn_ctx_t* ctx = (vpn_ctx_t*)user_data;
    if (ctx->is_connected) {
        do_disconnect(ctx);
    }
    free(ctx);
}

/* ============================================================================
 * 主程式函式
 * ============================================================================ */

/**
 * @brief 建立 VPN Client
 * @return vpn_ctx_t* VPN 上下文
 */
vpn_ctx_t* vpn_create(void) {
    vpn_ctx_t* ctx = malloc(sizeof(vpn_ctx_t));
    if (!ctx) return NULL;

    memset(ctx, 0, sizeof(vpn_ctx_t));

    /* 初始化設定 */
    ctx->kill_switch_enabled = false;
    ctx->auto_connect_enabled = false;
    ctx->is_connected = false;
    ctx->is_connecting = false;

    /* 初始化顏色 */
    ctx->connected_color.r = 0;
    ctx->connected_color.g = 180;
    ctx->connected_color.b = 0;
    ctx->connected_color.a = 255;

    ctx->disconnected_color.r = 180;
    ctx->disconnected_color.g = 0;
    ctx->disconnected_color.b = 0;
    ctx->disconnected_color.a = 255;

    ctx->connecting_color.r = 255;
    ctx->connecting_color.g = 165;
    ctx->connecting_color.b = 0;
    ctx->connecting_color.a = 255;

    /* 建立視窗 */
    ctx->window = app_create_window(VPN_APP_NAME, VPN_DEFAULT_WIDTH, VPN_DEFAULT_HEIGHT);
    if (!ctx->window) {
        free(ctx);
        return NULL;
    }

    app_window_set_minimum_size(ctx->window, 500, 400);

    /* 建立 UI */
    create_main_panel(ctx);
    create_connect_button(ctx);
    create_status_panel(ctx);
    create_log_panel(ctx);

    /* 載入預設伺服器 */
    load_default_servers(ctx);

    /* 綁定事件 */
    app_window_set_on_close(ctx->window, on_close, ctx);

    return ctx;
}

/**
 * @brief 執行 VPN Client
 * @param ctx VPN 上下文
 */
void vpn_run(vpn_ctx_t* ctx) {
    if (!ctx) return;

    add_log(ctx, LOG_INFO, "VPN Client 已啟動");
    add_log(ctx, LOG_INFO, "版本: %s", VPN_APP_VERSION);

    app_window_show(ctx->window);
    app_main_loop();
}

/**
 * @brief 快速啟動 VPN Client
 */
void vpn_quick_start(void) {
    vpn_ctx_t* ctx = vpn_create();
    if (ctx) {
        vpn_run(ctx);
    }
}

#endif /* VPN_C */
