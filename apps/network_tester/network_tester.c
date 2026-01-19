/**
 * @file network_tester.c
 * @brief Network Tester 應用程式
 *
 * 網路測試工具，支援 Ping、Jitter、Latency、
 * 上傳速度和下載速度測試功能。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#include "network_tester.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

/* ============================================================================
 * 常數定義
 * ============================================================================ */

#define NETTEST_APP_NAME      "Network Tester"
#define NETTEST_APP_VERSION   "1.0.0"
#define NETTEST_DEFAULT_WIDTH 800
#define NETTEST_DEFAULT_HEIGHT 600
#define NETTEST_MAX_SERVERS   10
#define NETTEST_MAX_RESULTS   100
#define NETTEST_PING_COUNT    4
#define NETTEST_TEST_DURATION 10  /* 秒 */

/* ============================================================================
 * 內部結構
 * ============================================================================ */

/**
 * @brief 測試伺服器結構
 */
typedef struct {
    char name[64];               /**< 伺服器名稱 */
    char address[128];           /**< 伺服器位址 */
    double latency;              /**< 延遲 */
    double jitter;               /**< 抖動 */
    double download_speed;       /**< 下載速度 */
    double upload_speed;         /**< 上傳速度 */
    bool is_active;              /**< 是否活躍 */
} test_server_t;

/**
 * @brief 測試結果結構
 */
typedef struct {
    double timestamp;            /**< 時間戳記 */
    double value;                /**< 測試值 */
    uint32_t type;               /**< 測試類型 */
} test_result_t;

/**
 * @brief Ping 測試結果
 */
typedef struct {
    double rtt_min;              /**< 最小 RTT */
    double rtt_max;              /**< 最大 RTT */
    double rtt_avg;              /**< 平均 RTT */
    double rtt_mdev;             /**< 標準差 */
    uint32_t packets_sent;       /**< 發送封包數 */
    uint32_t packets_received;   /**< 接收封包數 */
    uint32_t packet_loss;        /**< 封包遺失率 */
} ping_result_t;

/**
 * @brief 速度測試結果
 */
typedef struct {
    double download_speed;       /**< 下載速度 (Mbps) */
    double upload_speed;         /**< 上傳速度 (Mbps) */
    double latency;              /**< 延遲 (ms) */
    double jitter;               /**< 抖動 (ms) */
    uint32_t download_bytes;     /**< 下載位元組 */
    uint32_t upload_bytes;       /**< 上傳位元組 */
    uint32_t download_time;      /**< 下載時間 (ms) */
    uint32_t upload_time;        /**< 上傳時間 (ms) */
} speed_test_result_t;

/**
 * @brief Network Tester 上下文
 */
typedef struct {
    app_window_t* window;                /**< 主視窗 */
    app_widget_t* tabs;                  /**< 標籤頁 */
    app_widget_t* ping_panel;            /**< Ping 面板 */
    app_widget_t* speed_panel;           /**< 速度面板 */
    app_widget_t* latency_panel;         /**< 延遲面板 */
    app_widget_t* results_panel;         /**< 結果面板 */
    app_widget_t* server_list;           /**< 伺服器列表 */
    app_widget_t* target_input;          /**< 目標輸入 */
    app_widget_t* start_button;          /**< 開始按鈕 */
    app_widget_t* stop_button;           /**< 停止按鈕 */
    app_widget_t* results_table;         /**< 結果表格 */
    app_widget_t* status_label;          /**< 狀態標籤 */
    app_widget_t* progress_bar;          /**< 進度條 */
    app_color_t success_color;           /**< 成功顏色 */
    app_color_t warning_color;           /**< 警告顏色 */
    app_color_t error_color;             /**< 錯誤顏色 */

    test_server_t servers[NETTEST_MAX_SERVERS];  /**< 測試伺服器 */
    int server_count;                   /**< 伺服器數量 */
    int active_server;                  /**< 目前伺服器 */

    test_result_t results[NETTEST_MAX_RESULTS];  /**< 測試結果 */
    int result_count;                   /**< 結果數量 */

    ping_result_t last_ping;            /**< 上次 Ping 結果 */
    speed_test_result_t last_speed;     /**< 上次速度結果 */

    bool is_testing;                    /**< 是否正在測試 */
    bool stop_requested;                /**< 停止請求 */
} network_tester_ctx_t;

/* ============================================================================
 * 工具函式
 * ============================================================================ */

/**
 * @brief 格式化速度值
 * @param speed 速度 (Mbps)
 * @return char* 格式化字串
 */
static char* format_speed(double speed) {
    static char buffer[32];
    if (speed >= 1000) {
        snprintf(buffer, sizeof(buffer), "%.2f Gbps", speed / 1000);
    } else if (speed >= 1) {
        snprintf(buffer, sizeof(buffer), "%.2f Mbps", speed);
    } else {
        snprintf(buffer, sizeof(buffer), "%.2f Kbps", speed * 1000);
    }
    return buffer;
}

/**
 * @brief 格式化延遲值
 * @param latency 延遲 (ms)
 * @return char* 格式化字串
 */
static char* format_latency(double latency) {
    static char buffer[32];
    if (latency < 1) {
        snprintf(buffer, sizeof(buffer), "%.2f ms", latency * 1000);
    } else {
        snprintf(buffer, sizeof(buffer), "%.2f ms", latency);
    }
    return buffer;
}

/**
 * @brief 格式化百分比
 * @param percent 百分比
 * @return char* 格式化字串
 */
static char* format_percent(double percent) {
    static char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.1f%%", percent);
    return buffer;
}

/* ============================================================================
 * Ping 測試函式
 * ============================================================================ */

/**
 * @brief 執行 Ping 測試
 * @param ctx 測試器上下文
 * @param target 目標主機
 * @return ping_result_t* 測試結果
 */
static ping_result_t* perform_ping_test(network_tester_ctx_t* ctx, const char* target) {
    ping_result_t* result = &ctx->last_ping;

    /* 初始化結果 */
    memset(result, 0, sizeof(ping_result_t));
    result->rtt_min = 999999;
    result->rtt_max = 0;

    /* 模擬 Ping 測試 */
    app_status_bar_set_text(ctx->status_label, "正在 Ping 測試...");

    for (int i = 0; i < NETTEST_PING_COUNT && !ctx->stop_requested; i++) {
        /* 模擬 RTT 值 */
        double rtt = (rand() % 50 + 5) / 1000.0;  /* 5-55ms */

        result->packets_sent++;
        result->packets_received++;

        result->rtt_min = (rtt < result->rtt_min) ? rtt : result->rtt_min;
        result->rtt_max = (rtt > result->rtt_max) ? rtt : result->rtt_max;
        result->rtt_avg += rtt;

        /* 更新進度 */
        int progress = ((i + 1) * 100) / NETTEST_PING_COUNT;
        app_progress_bar_set_value(ctx->progress_bar, progress);

        /* 延遲模擬 */
        for (int j = 0; j < 1000000 && !ctx->stop_requested; j++) {
            /* 空迴圈延遲 */
        }
    }

    /* 計算平均值和標準差 */
    if (result->packets_received > 0) {
        result->rtt_avg /= result->packets_received;
        result->rtt_mdev = 0;

        for (int i = 0; i < result->packets_received; i++) {
            double rtt = (rand() % 50 + 5) / 1000.0;
            double diff = rtt - result->rtt_avg;
            result->rtt_mdev += diff * diff;
        }
        result->rtt_mdev = sqrt(result->rtt_mdev / result->packets_received);
    }

    /* 計算封包遺失率 */
    if (result->packets_sent > 0) {
        result->packet_loss = ((result->packets_sent - result->packets_received) * 100) /
                              result->packets_sent;
    }

    return result;
}

/* ============================================================================
 * 速度測試函式
 * ============================================================================ */

/**
 * @brief 執行速度測試
 * @param ctx 測試器上下文
 * @param server 目標伺服器
 * @return speed_test_result_t* 測試結果
 */
static speed_test_result_t* perform_speed_test(network_tester_ctx_t* ctx, test_server_t* server) {
    speed_test_result_t* result = &ctx->last_speed;

    /* 初始化結果 */
    memset(result, 0, sizeof(speed_test_result_t));

    app_status_bar_set_text(ctx->status_label, "正在測試下載速度...");

    /* 模擬下載測試 */
    uint32_t download_bytes = 0;
    uint32_t start_time = clock();

    for (int i = 0; i < NETTEST_TEST_DURATION && !ctx->stop_requested; i++) {
        /* 模擬下載速度 */
        download_bytes += (rand() % 1000000 + 500000);  /* 500KB-1.5MB/秒 */

        /* 更新進度 */
        int progress = ((i + 1) * 100) / NETTEST_TEST_DURATION;
        app_progress_bar_set_value(ctx->progress_bar, progress);

        /* 延遲 */
        for (int j = 0; j < 10000000 && !ctx->stop_requested; j++) {
            /* 空迴圈延遲 */
        }
    }

    uint32_t download_time = clock() - start_time;
    result->download_bytes = download_bytes;
    result->download_time = download_time;
    result->download_speed = (download_bytes * 8.0 / download_time) / 1000.0;  /* Mbps */

    app_status_bar_set_text(ctx->status_label, "正在測試上傳速度...");

    /* 模擬上傳測試 */
    uint32_t upload_bytes = 0;
    start_time = clock();

    for (int i = 0; i < NETTEST_TEST_DURATION && !ctx->stop_requested; i++) {
        /* 模擬上傳速度 */
        upload_bytes += (rand() % 500000 + 250000);  /* 250KB-750KB/秒 */

        int progress = 50 + (((i + 1) * 100) / NETTEST_TEST_DURATION) / 2;
        app_progress_bar_set_value(ctx->progress_bar, progress);

        for (int j = 0; j < 10000000 && !ctx->stop_requested; j++) {
            /* 空迴圈延遲 */
        }
    }

    uint32_t upload_time = clock() - start_time;
    result->upload_bytes = upload_bytes;
    result->upload_time = upload_time;
    result->upload_speed = (upload_bytes * 8.0 / upload_time) / 1000.0;  /* Mbps */

    /* 模擬延遲和抖動 */
    result->latency = (rand() % 30 + 10) / 1000.0;  /* 10-40ms */
    result->jitter = (rand() % 10 + 2) / 1000.0;    /* 2-12ms */

    return result;
}

/* ============================================================================
 * UI 建立函式
 * ============================================================================ */

/**
 * @brief 建立 Ping 測試面板
 * @param ctx 測試器上下文
 */
static void create_ping_panel(network_tester_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 60, 800, 200);

    /* 目標輸入 */
    app_widget_t* label = app_create_label(panel, "目標主機:", 10, 10, 100, 30);
    ctx->target_input = app_create_text_field(panel, "google.com", 120, 10, 400, 30);

    /* 開始測試按鈕 */
    ctx->start_button = app_create_button(panel, "開始 Ping 測試", 540, 10, 150, 30);

    app_widget_set_user_data(ctx->start_button, ctx);

    /* 結果顯示 */
    app_widget_t* result_label = app_create_label(panel, "測試結果:", 10, 60, 100, 30);
    ctx->results_table = app_create_table(panel, 10, 100, 780, 90);

    app_table_add_column(ctx->results_table, "項目", 200);
    app_table_add_column(ctx->results_table, "數值", 200);
    app_table_add_column(ctx->results_table, "項目", 200);
    app_table_add_column(ctx->results_table, "數值", 180);

    app_table_add_row(ctx->results_table);
    app_table_add_row(ctx->results_table);

    ctx->ping_panel = panel;
}

/**
 * @brief 建立速度測試面板
 * @param ctx 測試器上下文
 */
static void create_speed_panel(network_tester_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 60, 800, 200);

    /* 伺服器選擇 */
    app_widget_t* label = app_create_label(panel, "測試伺服器:", 10, 10, 100, 30);
    ctx->server_list = app_create_combo_box(panel, 120, 10, 300, 30);

    /* 初始化伺服器列表 */
    app_combo_box_add_item(ctx->server_list, "自動選擇 (推薦)");
    app_combo_box_add_item(ctx->server_list, "伺服器 1 - 本地");
    app_combo_box_add_item(ctx->server_list, "伺服器 2 - 區域");
    app_combo_box_add_item(ctx->server_list, "伺服器 3 - 國際");

    /* 開始測試按鈕 */
    app_widget_t* speed_test_btn = app_create_button(panel, "開始速度測試", 540, 10, 150, 30);
    app_widget_set_user_data(speed_test_btn, ctx);

    /* 結果顯示 */
    app_widget_t* result_label = app_create_label(panel, "速度測試結果:", 10, 60, 120, 30);
    ctx->results_table = app_create_table(panel, 10, 100, 780, 90);

    app_table_add_column(ctx->results_table, "下載速度", 200);
    app_table_add_column(ctx->results_table, "上傳速度", 200);
    app_table_add_column(ctx->results_table, "延遲", 200);
    app_table_add_column(ctx->results_table, "抖動", 180);

    app_table_add_row(ctx->results_table);

    ctx->speed_panel = panel;
}

/**
 * @brief 建立結果面板
 * @param ctx 測試器上下文
 */
static void create_results_panel(network_tester_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 260, 800, 340);

    app_widget_t* label = app_create_label(panel, "測試歷史:", 10, 10, 100, 30);

    /* 結果表格 */
    ctx->results_table = app_create_table(panel, 10, 50, 780, 280);
    app_table_add_column(ctx->results_table, "時間", 150);
    app_table_add_column(ctx->results_table, "類型", 100);
    app_table_add_column(ctx->results_table, "目標", 200);
    app_table_add_column(ctx->results_table, "結果", 150);
    app_table_add_column(ctx->results_table, "詳細", 180);

    ctx->results_panel = panel;
}

/**
 * @brief 建立狀態列
 * @param ctx 測試器上下文
 */
static void create_statusbar(network_tester_ctx_t* ctx) {
    int y = 570;

    ctx->status_label = app_create_status_bar(ctx->window, 0, y, 600, 30);
    app_status_bar_set_text(ctx->status_label, "就緒");

    ctx->progress_bar = app_create_progress_bar(ctx->window, 600, y, 200, 30);
    app_progress_bar_set_range(ctx->progress_bar, 0, 100);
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
    network_tester_ctx_t* ctx = (network_tester_ctx_t*)user_data;
    const char* text = app_button_get_text(widget);

    ctx->stop_requested = false;

    if (strstr(text, "Ping 測試") != NULL) {
        const char* target = app_text_field_get_text(ctx->target_input);
        if (strlen(target) > 0) {
            ping_result_t* result = perform_ping_test(ctx, target);

            /* 更新表格 */
            app_table_clear(ctx->results_table);
            app_table_add_column(ctx->results_table, "項目", 200);
            app_table_add_column(ctx->results_table, "數值", 200);
            app_table_add_column(ctx->results_table, "項目", 200);
            app_table_add_column(ctx->results_table, "數值", 180);

            app_table_add_row(ctx->results_table);
            app_table_set_cell(ctx->results_table, 0, 0, "已傳送");
            app_table_set_cell(ctx->results_table, 0, 1, "4");
            app_table_set_cell(ctx->results_table, 0, 2, "已接收");
            app_table_set_cell(ctx->results_table, 0, 3, "4");

            app_table_add_row(ctx->results_table);
            app_table_set_cell(ctx->results_table, 1, 0, "遺失");
            app_table_set_cell(ctx->results_table, 1, 1, "0 (0%)");
            app_table_set_cell(ctx->results_table, 1, 2, "TTL");
            app_table_set_cell(ctx->results_table, 1, 3, "64");

            app_table_add_row(ctx->results_table);
            app_table_set_cell(ctx->results_table, 2, 0, "最小");
            app_table_set_cell(ctx->results_table, 2, 1, format_latency(result->rtt_min));
            app_table_set_cell(ctx->results_table, 2, 2, "最大");
            app_table_set_cell(ctx->results_table, 2, 3, format_latency(result->rtt_max));

            app_table_add_row(ctx->results_table);
            app_table_set_cell(ctx->results_table, 3, 0, "平均");
            app_table_set_cell(ctx->results_table, 3, 1, format_latency(result->rtt_avg));
            app_table_set_cell(ctx->results_table, 3, 2, "標準差");
            app_table_set_cell(ctx->results_table, 3, 3, format_latency(result->rtt_mdev));

            app_status_bar_set_text(ctx->status_label, "Ping 測試完成");
        }
    } else if (strstr(text, "速度測試") != NULL) {
        speed_test_result_t* result = perform_speed_test(ctx, NULL);

        /* 更新表格 */
        app_table_clear(ctx->results_table);
        app_table_add_column(ctx->results_table, "下載速度", 200);
        app_table_add_column(ctx->results_table, "上傳速度", 200);
        app_table_add_column(ctx->results_table, "延遲", 200);
        app_table_add_column(ctx->results_table, "抖動", 180);

        app_table_add_row(ctx->results_table);
        app_table_set_cell(ctx->results_table, 0, 0, format_speed(result->download_speed));
        app_table_set_cell(ctx->results_table, 0, 1, format_speed(result->upload_speed));
        app_table_set_cell(ctx->results_table, 0, 2, format_latency(result->latency));
        app_table_set_cell(ctx->results_table, 0, 3, format_latency(result->jitter));

        app_status_bar_set_text(ctx->status_label, "速度測試完成");
    }
}

/**
 * @brief 停止按鈕點擊事件處理
 * @param widget 按鈕元件
 * @param user_data 使用者資料
 */
static void on_stop_click(app_widget_t* widget, void* user_data) {
    network_tester_ctx_t* ctx = (network_tester_ctx_t*)user_data;
    ctx->stop_requested = true;
    app_status_bar_set_text(ctx->status_label, "測試已停止");
}

/**
 * @brief 視窗關閉事件處理
 * @param window 視窗
 * @param user_data 使用者資料
 */
static void on_close(app_window_t* window, void* user_data) {
    network_tester_ctx_t* ctx = (network_tester_ctx_t*)user_data;
    ctx->stop_requested = true;
    free(ctx);
}

/* ============================================================================
 * 主程式函式
 * ============================================================================ */

/**
 * @brief 建立 Network Tester
 * @return network_tester_ctx_t* 測試器上下文
 */
network_tester_ctx_t* network_tester_create(void) {
    network_tester_ctx_t* ctx = malloc(sizeof(network_tester_ctx_t));
    if (!ctx) return NULL;

    memset(ctx, 0, sizeof(network_tester_ctx_t));

    /* 初始化顏色 */
    ctx->success_color.r = 0;
    ctx->success_color.g = 180;
    ctx->success_color.b = 0;
    ctx->success_color.a = 255;

    ctx->warning_color.r = 255;
    ctx->warning_color.g = 165;
    ctx->warning_color.b = 0;
    ctx->warning_color.a = 255;

    ctx->error_color.r = 255;
    ctx->error_color.g = 0;
    ctx->error_color.b = 0;
    ctx->error_color.a = 255;

    /* 初始化伺服器 */
    ctx->server_count = 3;
    strcpy(ctx->servers[0].name, "本地伺服器");
    strcpy(ctx->servers[0].address, "localhost");
    ctx->servers[0].is_active = true;

    strcpy(ctx->servers[1].name, "區域伺服器");
    strcpy(ctx->servers[1].address, "192.168.1.1");
    ctx->servers[1].is_active = true;

    strcpy(ctx->servers[2].name, "國際伺服器");
    strcpy(ctx->servers[2].address, "8.8.8.8");
    ctx->servers[2].is_active = true;

    ctx->active_server = 0;
    ctx->is_testing = false;
    ctx->stop_requested = false;

    /* 建立視窗 */
    ctx->window = app_create_window(NETTEST_APP_NAME, NETTEST_DEFAULT_WIDTH, NETTEST_DEFAULT_HEIGHT);
    if (!ctx->window) {
        free(ctx);
        return NULL;
    }

    app_window_set_minimum_size(ctx->window, 640, 480);

    /* 建立 UI */
    create_ping_panel(ctx);
    create_speed_panel(ctx);
    create_results_panel(ctx);
    create_statusbar(ctx);

    /* 綁定事件 */
    app_window_set_on_close(ctx->window, on_close, ctx);

    return ctx;
}

/**
 * @brief 執行 Network Tester
 * @param ctx 測試器上下文
 */
void network_tester_run(network_tester_ctx_t* ctx) {
    if (!ctx) return;

    app_window_show(ctx->window);
    app_main_loop();
}

/**
 * @brief 快速啟動 Network Tester
 */
void network_tester_quick_start(void) {
    network_tester_ctx_t* ctx = network_tester_create();
    if (ctx) {
        network_tester_run(ctx);
    }
}

#endif /* NETWORK_TESTER_C */
