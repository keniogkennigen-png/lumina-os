/**
 * @file device_manager.c
 * @brief Device Manager 應用程式
 *
 * 系統裝置管理員，提供硬體裝置的檢視、管理和驅動程式更新功能。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#include "device_manager.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================================
 * 常數定義
 * ============================================================================ */

#define DEVMGR_APP_NAME       "Device Manager"
#define DEVMGR_APP_VERSION    "1.0.0"
#define DEVMGR_DEFAULT_WIDTH  900
#define DEVMGR_DEFAULT_HEIGHT 650

/* ============================================================================
 * 內部結構
 * ============================================================================ */

/**
 * @brief 裝置資訊結構
 */
typedef struct {
    uint32_t id;                        /**< 裝置 ID */
    char name[256];                     /**< 裝置名稱 */
    char type[64];                      /**< 裝置類型 */
    char manufacturer[128];             /**< 製造商 */
    char description[512];              /**< 描述 */
    char hardware_id[128];              /**< 硬體 ID */
    char driver_provider[128];          /**< 驅動程式供應商 */
    char driver_version[64];            /**< 驅動程式版本 */
    char driver_date[64];               /**< 驅動程式日期 */
    char location[128];                 /**< 位置 */
    uint32_t status;                    /**< 狀態 */
    uint32_t configuration;             /**< 配置狀態 */
    bool is_enabled;                    /**< 是否已啟用 */
    bool has_problem;                   /**< 是否有問題 */
    char problem_code[32];              /**< 問題代碼 */
    char solution[512];                 /**< 解決方案 */
} device_info_t;

/**
 * @brief 類別統計結構
 */
typedef struct {
    char category[64];                  /**< 類別名稱 */
    int total_devices;                  /**< 裝置總數 */
    int problem_devices;                /**< 有問題的裝置數 */
} category_stat_t;

/**
 * @brief Device Manager 上下文
 */
typedef struct {
    app_window_t* window;               /**< 主視窗 */
    app_widget_t* tree_view;            /**< 樹狀檢視 */
    app_widget_t* device_list;          /**< 裝置清單 */
    app_widget_t* details_panel;        /**< 詳細資訊面板 */
    app_widget_t* toolbar;              /**< 工具列 */
    app_widget_t* status_bar;           /**< 狀態列 */
    app_widget_t* search_box;           /**< 搜尋框 */
    app_widget_t* refresh_button;       /**< 重新整理按鈕 */
    app_widget_t* properties_button;    /**< 內容按鈕 */
    app_widget_t* disable_button;       /**< 停用按鈕 */
    app_widget_t* enable_button;        /**< 啟用按鈕 */
    app_widget_t* update_driver_button; /**< 更新驅動按鈕 */

    device_info_t* devices;             /**< 裝置列表 */
    int device_count;                   /**< 裝置數量 */

    category_stat_t categories[20];     /**< 類別統計 */
    int category_count;                 /**< 類別數量 */

    device_info_t* selected_device;     /**< 選取的裝置 */
    int selected_category;              /**< 選取的類別 */

    bool show_hidden_devices;           /**< 顯示隱藏裝置 */
    bool show_disconnected_devices;     /**< 顯示已中斷連線的裝置 */
} device_manager_ctx_t;

/* ============================================================================
 * 工具函式
 * ============================================================================ */

/**
 * @brief 取得狀態文字
 * @param status 狀態碼
 * @return const char* 狀態文字
 */
static const char* get_status_text(uint32_t status) {
    switch (status) {
        case 0: return "正常";
        case 1: return "有問題";
        case 2: return "已停用";
        case 3: return "已拔除";
        case 4: return "未知";
        default: return "未知";
    }
}

/**
 * @brief 取得狀態圖示
 * @param status 狀態碼
 * @return int 圖示 ID
 */
static int get_status_icon(uint32_t status) {
    switch (status) {
        case 0: return ICON_OK;
        case 1: return ICON_WARNING;
        case 2: return ICON_DISABLED;
        case 3: return ICON_REMOVED;
        default: return ICON_UNKNOWN;
    }
}

/* ============================================================================
 * 裝置資訊收集函式
 * ============================================================================ */

/**
 * @brief 重新整理裝置列表
 * @param ctx 管理員上下文
 */
static void refresh_devices(device_manager_ctx_t* ctx) {
    /* 模擬裝置資訊 */
    ctx->device_count = 15;

    device_info_t dev0 = {
        .id = 1,
        .name = "Lumina Graphics Processor",
        .type = "顯示卡",
        .manufacturer = "MiniMax Agent",
        .description = "Lumina 整合式顯示卡",
        .hardware_id = "VEN_0001&DEV_0001",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "PCI 匯流排 0, 裝置 2, 功能 0",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[0] = dev0;

    device_info_t dev1 = {
        .id = 2,
        .name = "Intel(R) Core(TM) i7-9700K",
        .type = "處理器",
        .manufacturer = "Intel Corporation",
        .description = "8 核心處理器",
        .hardware_id = "CPU_0001",
        .driver_provider = "Intel",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "處理器 0",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[1] = dev1;

    device_info_t dev2 = {
        .id = 3,
        .name = "Lumina High Definition Audio",
        .type = "音效卡",
        .manufacturer = "MiniMax Agent",
        .description = "高解析度音效控制器",
        .hardware_id = "VEN_0002&DEV_0002",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "PCI 匯流排 0, 裝置 31, 功能 3",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[2] = dev2;

    device_info_t dev3 = {
        .id = 4,
        .name = "Lumina Ethernet Controller",
        .type = "網路介面卡",
        .manufacturer = "MiniMax Agent",
        .description = "千兆乙太網路控制器",
        .hardware_id = "VEN_0003&DEV_0003",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "PCI 匯流排 0, 裝置 25, 功能 0",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[3] = dev3;

    device_info_t dev4 = {
        .id = 5,
        .name = "Lumina USB 3.0 Host Controller",
        .type = "USB 控制器",
        .manufacturer = "MiniMax Agent",
        .description = "USB 3.0 主控制器",
        .hardware_id = "VEN_0004&DEV_0004",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "PCI 匯流排 0, 裝置 26, 功能 0",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[4] = dev4;

    device_info_t dev5 = {
        .id = 6,
        .name = "Lumina SATA Controller",
        .type = "儲存控制器",
        .manufacturer = "MiniMax Agent",
        .description = "SATA AHCI 控制器",
        .hardware_id = "VEN_0005&DEV_0005",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "PCI 匯流排 0, 裝置 31, 功能 2",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[5] = dev5;

    device_info_t dev6 = {
        .id = 7,
        .name = "Lumina Bluetooth Adapter",
        .type = "Bluetooth",
        .manufacturer = "MiniMax Agent",
        .description = "Bluetooth 5.0 轉接器",
        .hardware_id = "VEN_0006&DEV_0006",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "USB 匯流排",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[6] = dev6;

    device_info_t dev7 = {
        .id = 8,
        .name = "Lumina Wi-Fi Adapter",
        .type = "網路介面卡",
        .manufacturer = "MiniMax Agent",
        .description = "Wi-Fi 6 無線網路卡",
        .hardware_id = "VEN_0007&DEV_0007",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "PCI 匯流排 0, 裝置 27, 功能 0",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[7] = dev7;

    device_info_t dev8 = {
        .id = 9,
        .name = "Lumina Input Device",
        .type = "人體介面裝置",
        .manufacturer = "MiniMax Agent",
        .description = "鍵盤/滑鼠控制器",
        .hardware_id = "VEN_0008&DEV_0008",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "USB 匯流排",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[8] = dev8;

    device_info_t dev9 = {
        .id = 10,
        .name = "Lumina USB Hub",
        .type = "USB 集線器",
        .manufacturer = "MiniMax Agent",
        .description = "USB 2.0 集線器",
        .hardware_id = "VEN_0009&DEV_0009",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "USB 匯流排",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[9] = dev9;

    device_info_t dev10 = {
        .id = 11,
        .name = "Lumina Memory Controller",
        .type = "系統記憶體",
        .manufacturer = "MiniMax Agent",
        .description = "記憶體控制器",
        .hardware_id = "VEN_0010&DEV_0010",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "記憶體匯流排",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[10] = dev10;

    device_info_t dev11 = {
        .id = 12,
        .name = "Lumina Power Management",
        .type = "系統裝置",
        .manufacturer = "MiniMax Agent",
        .description = "電源管理控制器",
        .hardware_id = "VEN_0011&DEV_0011",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "系統匯流排",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[11] = dev11;

    device_info_t dev12 = {
        .id = 13,
        .name = "Lumina Security Device",
        .type = "安全性裝置",
        .manufacturer = "MiniMax Agent",
        .description = "硬體安全性模組",
        .hardware_id = "VEN_0012&DEV_0012",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "系統匯流排",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[12] = dev12;

    device_info_t dev13 = {
        .id = 14,
        .name = "Lumina Virtual Device",
        .type = "系統裝置",
        .manufacturer = "MiniMax Agent",
        .description = "虛擬裝置",
        .hardware_id = "VEN_0013&DEV_0013",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "虛擬匯流排",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[13] = dev13;

    device_info_t dev14 = {
        .id = 15,
        .name = "Lumina Printer Port",
        .type = "連接埠",
        .manufacturer = "MiniMax Agent",
        .description = "印表機連接埠",
        .hardware_id = "VEN_0014&DEV_0014",
        .driver_provider = "MiniMax Agent",
        .driver_version = "1.0.0.0",
        .driver_date = "2025-01-01",
        .location = "LPT1",
        .status = 0,
        .configuration = 0,
        .is_enabled = true,
        .has_problem = false
    };
    ctx->devices[14] = dev14;

    /* 更新類別統計 */
    ctx->category_count = 10;
    strcpy(ctx->categories[0].category, "顯示卡");
    ctx->categories[0].total_devices = 1;
    ctx->categories[0].problem_devices = 0;

    strcpy(ctx->categories[1].category, "處理器");
    ctx->categories[1].total_devices = 1;
    ctx->categories[1].problem_devices = 0;

    strcpy(ctx->categories[2].category, "音效卡");
    ctx->categories[2].total_devices = 1;
    ctx->categories[2].problem_devices = 0;

    strcpy(ctx->categories[3].category, "網路介面卡");
    ctx->categories[3].total_devices = 2;
    ctx->categories[3].problem_devices = 0;

    strcpy(ctx->categories[4].category, "USB 控制器");
    ctx->categories[4].total_devices = 1;
    ctx->categories[4].problem_devices = 0;

    strcpy(ctx->categories[5].category, "儲存控制器");
    ctx->categories[5].total_devices = 1;
    ctx->categories[5].problem_devices = 0;

    strcpy(ctx->categories[6].category, "Bluetooth");
    ctx->categories[6].total_devices = 1;
    ctx->categories[6].problem_devices = 0;

    strcpy(ctx->categories[7].category, "人體介面裝置");
    ctx->categories[7].total_devices = 1;
    ctx->categories[7].problem_devices = 0;

    strcpy(ctx->categories[8].category, "系統裝置");
    ctx->categories[8].total_devices = 4;
    ctx->categories[8].problem_devices = 0;

    strcpy(ctx->categories[9].category, "連接埠");
    ctx->categories[9].total_devices = 1;
    ctx->categories[9].problem_devices = 0;
}

/**
 * @brief 取得類別名稱
 * @param type 裝置類型
 * @return const char* 類別名稱
 */
static const char* get_category_name(const char* type) {
    if (strcmp(type, "顯示卡") == 0) return "顯示卡";
    if (strcmp(type, "處理器") == 0) return "處理器";
    if (strcmp(type, "音效卡") == 0) return "音效卡";
    if (strcmp(type, "網路介面卡") == 0) return "網路介面卡";
    if (strcmp(type, "Bluetooth") == 0) return "Bluetooth";
    return "其他裝置";
}

/* ============================================================================
 * UI 建立函式
 * ============================================================================ */

/**
 * @brief 建立工具列
 * @param ctx 管理員上下文
 */
static void create_toolbar(device_manager_ctx_t* ctx) {
    ctx->toolbar = app_create_toolbar(ctx->window, 50);

    ctx->refresh_button = app_toolbar_add_button(ctx->toolbar, "重新整理", 90);
    app_widget_set_tooltip(ctx->refresh_button, "重新整理裝置列表");

    app_toolbar_add_separator(ctx->toolbar);

    ctx->properties_button = app_toolbar_add_button(ctx->toolbar, "內容", 70);
    app_widget_set_tooltip(ctx->properties_button, "檢視裝置內容");

    app_toolbar_add_separator(ctx->toolbar);

    ctx->enable_button = app_toolbar_add_button(ctx->toolbar, "啟用", 70);
    app_widget_set_tooltip(ctx->enable_button, "啟用選取的裝置");

    ctx->disable_button = app_toolbar_add_button(ctx->toolbar, "停用", 70);
    app_widget_set_tooltip(ctx->disable_button, "停用選取的裝置");

    app_toolbar_add_separator(ctx->toolbar);

    ctx->update_driver_button = app_toolbar_add_button(ctx->toolbar, "更新驅動", 100);
    app_widget_set_tooltip(ctx->update_driver_button, "更新驅動程式");

    /* 搜尋框 */
    ctx->search_box = app_toolbar_add_text_field(ctx->toolbar, "搜尋裝置...", 150);
    app_widget_set_tooltip(ctx->search_box, "輸入裝置名稱進行搜尋");

    app_widget_set_user_data(ctx->refresh_button, ctx);
    app_widget_set_user_data(ctx->properties_button, ctx);
    app_widget_set_user_data(ctx->enable_button, ctx);
    app_widget_set_user_data(ctx->disable_button, ctx);
    app_widget_set_user_data(ctx->update_driver_button, ctx);
}

/**
 * @brief 建立樹狀檢視
 * @param ctx 管理員上下文
 */
static void create_tree_view(device_manager_ctx_t* ctx) {
    ctx->tree_view = app_create_tree_view(ctx->window, 0, 55, 300, 540);

    /* 建立類別節點 */
    app_tree_node_t* root = app_tree_view_add_root(ctx->tree_view, "裝置類型");

    app_tree_node_t* display_node = app_tree_add_child(root, "顯示卡");
    app_tree_set_badge(display_node, 1);

    app_tree_node_t* processor_node = app_tree_add_child(root, "處理器");
    app_tree_set_badge(processor_node, 1);

    app_tree_node_t* audio_node = app_tree_add_child(root, "音效卡");
    app_tree_set_badge(audio_node, 1);

    app_tree_node_t* network_node = app_tree_add_child(root, "網路介面卡");
    app_tree_set_badge(network_node, 2);

    app_tree_node_t* bluetooth_node = app_tree_add_child(root, "Bluetooth");
    app_tree_set_badge(bluetooth_node, 1);

    app_tree_node_t* usb_node = app_tree_add_child(root, "USB 控制器");
    app_tree_set_badge(usb_node, 1);

    app_tree_node_t* storage_node = app_tree_add_child(root, "儲存控制器");
    app_tree_set_badge(storage_node, 1);

    app_tree_node_t* hid_node = app_tree_add_child(root, "人體介面裝置");
    app_tree_set_badge(hid_node, 1);

    app_tree_node_t* system_node = app_tree_add_child(root, "系統裝置");
    app_tree_set_badge(system_node, 4);

    app_tree_node_t* ports_node = app_tree_add_child(root, "連接埠");
    app_tree_set_badge(ports_node, 1);
}

/**
 * @brief 建立裝置清單
 * @param ctx 管理員上下文
 */
static void create_device_list(device_manager_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 305, 55, 300, 540);
    app_widget_t* label = app_create_label(panel, "裝置", 10, 10, 280, 25);

    ctx->device_list = app_create_list_view(panel, 10, 40, 280, 490);

    /* 填充裝置清單 */
    for (int i = 0; i < ctx->device_count; i++) {
        app_list_add_item(ctx->device_list, ctx->devices[i].name,
                          get_status_icon(ctx->devices[i].status));
    }
}

/**
 * @brief 建立詳細資訊面板
 * @param ctx 管理員上下文
 */
static void create_details_panel(device_manager_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 610, 55, 280, 540);
    app_widget_t* label = app_create_label(panel, "詳細資訊", 10, 10, 260, 25);

    /* 裝置名稱 */
    app_widget_t* name_label = app_create_label(panel, "裝置名稱:", 10, 45, 100, 20);
    app_widget_t* name_value = app_create_label(panel, "", 120, 45, 150, 20);

    /* 類型 */
    app_widget_t* type_label = app_create_label(panel, "類型:", 10, 70, 100, 20);
    app_widget_t* type_value = app_create_label(panel, "", 120, 70, 150, 20);

    /* 製造商 */
    app_widget_t* mfr_label = app_create_label(panel, "製造商:", 10, 95, 100, 20);
    app_widget_t* mfr_value = app_create_label(panel, "", 120, 95, 150, 20);

    /* 位置 */
    app_widget_t* location_label = app_create_label(panel, "位置:", 10, 120, 100, 20);
    app_widget_t* location_value = app_create_label(panel, "", 120, 120, 150, 20);

    /* 狀態 */
    app_widget_t* status_label = app_create_label(panel, "狀態:", 10, 145, 100, 20);
    app_widget_t* status_value = app_create_label(panel, "", 120, 145, 150, 20);

    /* 驅動程式版本 */
    app_widget_t* driver_label = app_create_label(panel, "驅動程式版本:", 10, 170, 120, 20);
    app_widget_t* driver_value = app_create_label(panel, "", 130, 170, 140, 20);

    /* 驅動程式日期 */
    app_widget_t* date_label = app_create_label(panel, "驅動程式日期:", 10, 195, 120, 20);
    app_widget_t* date_value = app_create_label(panel, "", 130, 195, 140, 20);

    /* 硬體 ID */
    app_widget_t* hw_label = app_create_label(panel, "硬體 ID:", 10, 220, 100, 20);
    app_widget_t* hw_value = app_create_label(panel, "", 120, 220, 150, 40);

    ctx->details_panel = panel;
}

/**
 * @brief 建立狀態列
 * @param ctx 管理員上下文
 */
static void create_statusbar(device_manager_ctx* ctx) {
    ctx->status_bar = app_create_status_bar(ctx->window, 0, 600, 900, 30);
    app_status_bar_set_text(ctx->status_bar, "就緒");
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
    device_manager_ctx_t* ctx = (device_manager_ctx_t*)user_data;
    const char* text = app_button_get_text(widget);

    if (strcmp(text, "重新整理") == 0 || strcmp(text, "重新整理") == 0) {
        refresh_devices(ctx);
        app_status_bar_set_text(ctx->status_bar, "已重新整理");
    } else if (strcmp(text, "內容") == 0 || strcmp(text, "內容") == 0) {
        app_show_message_box("裝置內容", "這是裝置內容對話框", APP_MESSAGE_BOX_OK);
    } else if (strcmp(text, "啟用") == 0) {
        app_status_bar_set_text(ctx->status_bar, "裝置已啟用");
    } else if (strcmp(text, "停用") == 0) {
        app_status_bar_set_text(ctx->status_bar, "裝置已停用");
    } else if (strcmp(text, "更新驅動") == 0) {
        app_status_bar_set_text(ctx->status_bar, "正在檢查驅動程式更新...");
    }
}

/**
 * @brief 選取變更事件處理
 * @param list 清單檢視
 * @param index 選取索引
 * @param user_data 使用者資料
 */
static void on_selection_changed(app_widget_t* list, int index, void* user_data) {
    device_manager_ctx_t* ctx = (device_manager_ctx_t*)user_data;

    if (index >= 0 && index < ctx->device_count) {
        ctx->selected_device = &ctx->devices[index];
        /* 更新詳細資訊面板 */
    }
}

/**
 * @brief 視窗關閉事件處理
 * @param window 視窗
 * @param user_data 使用者資料
 */
static void on_close(app_window_t* window, void* user_data) {
    device_manager_ctx_t* ctx = (device_manager_ctx_t*)user_data;
    free(ctx);
}

/* ============================================================================
 * 主程式函式
 * ============================================================================ */

/**
 * @brief 建立 Device Manager
 * @return device_manager_ctx_t* 管理員上下文
 */
device_manager_ctx_t* device_manager_create(void) {
    device_manager_ctx_t* ctx = malloc(sizeof(device_manager_ctx_t));
    if (!ctx) return NULL;

    memset(ctx, 0, sizeof(device_manager_ctx_t));

    /* 初始化設定 */
    ctx->show_hidden_devices = false;
    ctx->show_disconnected_devices = false;

    /* 建立視窗 */
    ctx->window = app_create_window(DEVMGR_APP_NAME, DEVMGR_DEFAULT_WIDTH, DEVMGR_DEFAULT_HEIGHT);
    if (!ctx->window) {
        free(ctx);
        return NULL;
    }

    app_window_set_minimum_size(ctx->window, 800, 600);

    /* 建立 UI */
    create_toolbar(ctx);
    create_tree_view(ctx);
    create_device_list(ctx);
    create_details_panel(ctx);
    create_statusbar(ctx);

    /* 初始化資料 */
    refresh_devices(ctx);

    /* 綁定事件 */
    app_window_set_on_close(ctx->window, on_close, ctx);

    return ctx;
}

/**
 * @brief 執行 Device Manager
 * @param ctx 管理員上下文
 */
void device_manager_run(device_manager_ctx_t* ctx) {
    if (!ctx) return;

    app_window_show(ctx->window);
    app_main_loop();
}

/**
 * @brief 快速啟動 Device Manager
 */
void device_manager_quick_start(void) {
    device_manager_ctx_t* ctx = device_manager_create();
    if (ctx) {
        device_manager_run(ctx);
    }
}

#endif /* DEVICE_MANAGER_C */
