/**
 * @file regedit.c
 * @brief Registry Editor 應用程式
 *
 * 系統登錄編輯器，提供登錄表的檢視、編輯和管理功能。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#include "regedit.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================================
 * 常數定義
 * ============================================================================ */

#define REGEDIT_APP_NAME      "Registry Editor"
#define REGEDIT_APP_VERSION   "1.0.0"
#define REGEDIT_DEFAULT_WIDTH 900
#define REGEDIT_DEFAULT_HEIGHT 600
#define REGEDIT_MAX_KEYS      1000
#define REGEDIT_MAX_VALUES    500

/* ============================================================================
 * 內部結構
 * ============================================================================ */

/**
 * @brief 登錄值結構
 */
typedef struct {
    char name[256];                     /**< 值名稱 */
    uint32_t type;                      /**< 值類型 */
    uint8_t* data;                      /**< 值資料 */
    uint32_t data_size;                 /**< 資料大小 */
    uint32_t dword_value;               /**< DWORD 值 */
    char* string_value;                 /**< 字串值 */
} reg_value_t;

/**
 * @brief 登錄鍵結構
 */
typedef struct {
    char name[256];                     /**< 鍵名稱 */
    char path[512];                     /**< 完整路徑 */
    reg_value_t* values;                /**< 值列表 */
    int value_count;                    /**< 值數量 */
    char** subkeys;                     /**< 子鍵列表 */
    int subkey_count;                   /**< 子鍵數量 */
    uint32_t last_modified;             /**< 最後修改時間 */
    uint32_t security;                  /**< 安全描述元 */
} reg_key_t;

/**
 * @brief 搜尋結果結構
 */
typedef struct {
    char key_path[512];                 /**< 鍵路徑 */
    char value_name[256];               /**< 值名稱 */
    uint8_t* value_data;                /**< 值資料 */
    uint32_t data_size;                 /**< 資料大小 */
} reg_search_result_t;

/**
 * @brief Registry Editor 上下文
 */
typedef struct {
    app_window_t* window;               /**< 主視窗 */
    app_widget_t* tree_view;            /**< 樹狀檢視 */
    app_widget_t* list_view;            /**< 清單檢視 */
    app_widget_t* status_bar;           /**< 狀態列 */
    app_widget_t* toolbar;              /**< 工具列 */
    app_widget_t* address_bar;          /**< 位址列 */
    app_widget_t* search_box;           /**< 搜尋框 */
    app_widget_t* favorites_menu;       /**< 我的最愛功能表 */

    reg_key_t* current_key;             /**< 目前選取的鍵 */
    char current_path[512];             /**< 目前路徑 */
    reg_key_t* favorites[20];           /**< 我的最愛 */
    int favorite_count;                 /**< 我的最愛數量 */

    reg_value_t* clipboard_value;       /**< 剪貼簿值 */
    char clipboard_key[512];            /**< 剪貼簿鍵 */

    bool show_hidden_values;            /**< 顯示隱藏值 */
    bool confirm_delete;                /**< 刪除時確認 */
} regedit_ctx_t;

/* ============================================================================
 * 工具函式
 * ============================================================================ */

/**
 * @brief 取得值類型名稱
 * @param type 值類型
 * @return const char* 類型名稱
 */
static const char* get_value_type_name(uint32_t type) {
    switch (type) {
        case REG_NONE: return "REG_NONE";
        case REG_SZ: return "REG_SZ";
        case REG_EXPAND_SZ: return "REG_EXPAND_SZ";
        case REG_BINARY: return "REG_BINARY";
        case REG_DWORD: return "REG_DWORD";
        case REG_DWORD_LITTLE_ENDIAN: return "REG_DWORD_LITTLE_ENDIAN";
        case REG_DWORD_BIG_ENDIAN: return "REG_DWORD_BIG_ENDIAN";
        case REG_LINK: return "REG_LINK";
        case REG_MULTI_SZ: return "REG_MULTI_SZ";
        case REG_RESOURCE_LIST: return "REG_RESOURCE_LIST";
        case REG_FULL_RESOURCE_DESCRIPTOR: return "REG_FULL_RESOURCE_DESCRIPTOR";
        case REG_RESOURCE_REQUIREMENTS_LIST: return "REG_RESOURCE_REQUIREMENTS_LIST";
        case REG_QWORD: return "REG_QWORD";
        case REG_QWORD_LITTLE_ENDIAN: return "REG_QWORD_LITTLE_ENDIAN";
        default: return "未知類型";
    }
}

/**
 * @brief 格式化值資料
 * @param value 值指標
 * @return char* 格式化字串
 */
static char* format_value_data(reg_value_t* value) {
    static char buffer[1024];

    switch (value->type) {
        case REG_SZ:
        case REG_EXPAND_SZ:
            if (value->string_value) {
                strncpy(buffer, value->string_value, sizeof(buffer) - 1);
            } else {
                strcpy(buffer, "(空)");
            }
            break;

        case REG_DWORD:
        case REG_DWORD_LITTLE_ENDIAN:
            snprintf(buffer, sizeof(buffer), "0x%08X (%u)", value->dword_value, value->dword_value);
            break;

        case REG_QWORD:
        case REG_QWORD_LITTLE_ENDIAN:
            snprintf(buffer, sizeof(buffer), "0x%016llX", value->dword_value);
            break;

        case REG_BINARY:
            snprintf(buffer, sizeof(buffer), "二進制資料 (%u 位元組)", value->data_size);
            break;

        case REG_MULTI_SZ:
            strncpy(buffer, "多字串值", sizeof(buffer) - 1);
            break;

        default:
            snprintf(buffer, sizeof(buffer), "類型: %u", value->type);
    }

    return buffer;
}

/**
 * @brief 載入預設登錄內容
 * @param ctx 編輯器上下文
 */
static void load_default_registry(regedit_ctx_t* ctx) {
    /* 模擬載入 HKLM */
    reg_key_t* hklm = malloc(sizeof(reg_key_t));
    strcpy(hklm->name, "HKEY_LOCAL_MACHINE");
    strcpy(hklm->path, "HKEY_LOCAL_MACHINE");
    hklm->value_count = 0;
    hklm->subkey_count = 4;
    hklm->subkeys = malloc(4 * sizeof(char*));
    hklm->subkeys[0] = strdup("HARDWARE");
    hklm->subkeys[1] = strdup("SAM");
    hklm->subkeys[2] = strdup("SOFTWARE");
    hklm->subkeys[3] = strdup("SYSTEM");

    reg_key_t* software = malloc(sizeof(reg_key_t));
    strcpy(software->name, "SOFTWARE");
    strcpy(software->path, "HKEY_LOCAL_MACHINE\\SOFTWARE");
    software->value_count = 2;

    reg_value_t* val1 = malloc(sizeof(reg_value_t));
    strcpy(val1->name, "Version");
    val1->type = REG_SZ;
    val1->string_value = strdup("1.0.0.0");
    val1->data_size = strlen(val1->string_value) + 1;
    software->values = val1;
    software->value_count = 1;

    reg_value_t* val2 = malloc(sizeof(reg_value_t));
    strcpy(val2->name, "BuildNumber");
    val2->type = REG_DWORD;
    val2->dword_value = 1000;
    val2->data_size = 4;

    reg_key_t* system = malloc(sizeof(reg_key_t));
    strcpy(system->name, "SYSTEM");
    strcpy(system->path, "HKEY_LOCAL_MACHINE\\SYSTEM");
    system->value_count = 3;

    reg_value_t* sysval1 = malloc(sizeof(reg_value_t));
    strcpy(sysval1->name, "CurrentControlSet");
    sysval1->type = REG_SZ;
    sysval1->string_value = strdup("ControlSet001");
    system->values = sysval1;
    system->value_count = 1;

    reg_key_t* hardware = malloc(sizeof(reg_key_t));
    strcpy(hardware->name, "HARDWARE");
    strcpy(hardware->path, "HKEY_LOCAL_MACHINE\\HARDWARE");
    hardware->value_count = 1;

    reg_value_t* hwval1 = malloc(sizeof(reg_value_t));
    strcpy(hwval1->name, "Description");
    hwval1->type = REG_SZ;
    hwval1->string_value = strdup("Lumina System");
    hardware->values = hwval1;

    reg_key_t* hkcu = malloc(sizeof(reg_key_t));
    strcpy(hkcu->name, "HKEY_CURRENT_USER");
    strcpy(hkcu->path, "HKEY_CURRENT_USER");
    hkcu->value_count = 0;
    hkcu->subkey_count = 5;
    hkcu->subkeys = malloc(5 * sizeof(char*));
    hkcu->subkeys[0] = strdup("AppEvents");
    hkcu->subkeys[1] = strdup("Console");
    hkcu->subkeys[2] = strdup("Control Panel");
    hkcu->subkeys[3] = strdup("Environment");
    hkcu->subkeys[4] = strdup("Software");

    reg_key_t* hkcr = malloc(sizeof(reg_key_t));
    strcpy(hkcr->name, "HKEY_CLASSES_ROOT");
    strcpy(hkcr->path, "HKEY_CLASSES_ROOT");
    hkcr->value_count = 0;
    hkcr->subkey_count = 2;
    hkcr->subkeys = malloc(2 * sizeof(char*));
    hkcr->subkeys[0] = strdup("*");
    hkcr->subkeys[1] = strdup("Directory");

    reg_key_t* hkcu_sw = malloc(sizeof(reg_key_t));
    strcpy(hkcu_sw->name, "Software");
    strcpy(hkcu_sw->path, "HKEY_CURRENT_USER\\Software");
    hkcu_sw->value_count = 2;

    reg_value_t* swval1 = malloc(sizeof(reg_value_t));
    strcpy(swval1->name, "Version");
    swval1->type = REG_SZ;
    swval1->string_value = strdup("1.0.0.0");
    hkcu_sw->values = swval1;
    hkcu_sw->value_count = 1;

    reg_value_t* swval2 = malloc(sizeof(reg_value_t));
    strcpy(swval2->name, "LastUser");
    swval2->type = REG_SZ;
    swval2->string_value = strdup("lumina");
    hkcu_sw->value_count = 2;

    /* 初始化樹狀檢視 */
    app_tree_node_t* root = app_tree_view_add_root(ctx->tree_view, "登錄");

    app_tree_node_t* hklm_node = app_tree_add_child(root, "HKEY_LOCAL_MACHINE (HKLM)");
    app_tree_add_child(hklm_node, "HARDWARE");
    app_tree_add_child(hklm_node, "SAM");
    app_tree_add_child(hklm_node, "SOFTWARE");
    app_tree_add_child(hklm_node, "SYSTEM");

    app_tree_node_t* hkcu_node = app_tree_add_child(root, "HKEY_CURRENT_USER (HKCU)");
    app_tree_add_child(hkcu_node, "AppEvents");
    app_tree_add_child(hkcu_node, "Console");
    app_tree_add_child(hkcu_node, "Control Panel");
    app_tree_add_child(hkcu_node, "Environment");
    app_tree_add_child(hkcu_node, "Software");

    app_tree_node_t* hkcr_node = app_tree_add_child(root, "HKEY_CLASSES_ROOT (HKCR)");
    app_tree_add_child(hkcr_node, "*");
    app_tree_add_child(hkcr_node, "Directory");

    app_tree_node_t* hku_node = app_tree_add_child(root, "HKEY_USERS (HKU)");
    app_tree_add_child(hku_node, ".DEFAULT");

    app_tree_node_t* hkcc_node = app_tree_add_child(root, "HKEY_CURRENT_CONFIG (HKCC)");
}

/* ============================================================================
 * UI 建立函式
 * ============================================================================ */

/**
 * @brief 建立工具列
 * @param ctx 編輯器上下文
 */
static void create_toolbar(regedit_ctx_t* ctx) {
    ctx->toolbar = app_create_toolbar(ctx->window, 45);

    app_widget_t* back_btn = app_toolbar_add_button(ctx->toolbar, "◀", 35);
    app_widget_t* forward_btn = app_toolbar_add_button(ctx->toolbar, "▶", 35);
    app_widget_t* up_btn = app_toolbar_add_button(ctx->toolbar, "↑", 35);
    app_widget_set_tooltip(back_btn, "向後");
    app_widget_set_tooltip(forward_btn, "向前");
    app_widget_set_tooltip(up_btn, "上一層");

    app_toolbar_add_separator(ctx->toolbar);

    app_widget_t* refresh_btn = app_toolbar_add_button(ctx->toolbar, "重新整理", 80);
    app_widget_set_tooltip(refresh_btn, "重新整理");

    app_toolbar_add_separator(ctx->toolbar);

    app_widget_t* add_key_btn = app_toolbar_add_button(ctx->toolbar, "新增機碼", 80);
    app_widget_t* add_value_btn = app_toolbar_add_button(ctx->toolbar, "新增值", 80);
    app_toolbar_add_separator(ctx->toolbar);
    app_widget_t* modify_btn = app_toolbar_add_button(ctx->toolbar, "修改", 70);
    app_widget_t* delete_btn = app_toolbar_add_button(ctx->toolbar, "刪除", 70);
    app_widget_t* rename_btn = app_toolbar_add_button(ctx->toolbar, "重新命名", 90);
    app_toolbar_add_separator(ctx->toolbar);
    app_widget_t* export_btn = app_toolbar_add_button(ctx->toolbar, "匯出", 70);
    app_widget_t* search_btn = app_toolbar_add_button(ctx->toolbar, "搜尋", 70);

    app_widget_set_user_data(back_btn, ctx);
    app_widget_set_user_data(forward_btn, ctx);
    app_widget_set_user_data(up_btn, ctx);
    app_widget_set_user_data(refresh_btn, ctx);
    app_widget_set_user_data(add_key_btn, ctx);
    app_widget_set_user_data(add_value_btn, ctx);
    app_widget_set_user_data(modify_btn, ctx);
    app_widget_set_user_data(delete_btn, ctx);
    app_widget_set_user_data(rename_btn, ctx);
    app_widget_set_user_data(export_btn, ctx);
    app_widget_set_user_data(search_btn, ctx);
}

/**
 * @brief 建立樹狀檢視
 * @param ctx 編輯器上下文
 */
static void create_tree_view(regedit_ctx_t* ctx) {
    ctx->tree_view = app_create_tree_view(ctx->window, 0, 50, 250, 500);
}

/**
 * @brief 建立清單檢視
 * @param ctx 編輯器上下文
 */
static void create_list_view(regedit_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 255, 50, 640, 500);

    ctx->list_view = app_create_list_view(panel, 0, 0, 640, 500);

    app_list_add_column(ctx->list_view, "名稱", 200);
    app_list_add_column(ctx->list_view, "類型", 150);
    app_list_add_column(ctx->list_view, "資料", 290);
}

/**
 * @brief 建立位址列
 * @param ctx 編輯器上下文
 */
static void create_address_bar(regedit_ctx_t* ctx) {
    app_widget_t* panel = app_create_panel(ctx->window, 0, 0, 900, 30);
    app_widget_t* label = app_create_label(panel, "位址:", 5, 5, 50, 20);
    ctx->address_bar = app_create_text_field(panel, "HKEY_LOCAL_MACHINE\\SOFTWARE", 60, 5, 750, 20);
    ctx->address_bar = ctx->address_bar; /* 防止未使用警告 */
}

/**
 * @brief 建立狀態列
 * @param ctx 編輯器上下文
 */
static void create_statusbar(regedit_ctx_t* ctx) {
    ctx->status_bar = app_create_status_bar(ctx->window, 0, 555, 900, 25);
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
    regedit_ctx_t* ctx = (regedit_ctx_t*)user_data;
    const char* text = app_button_get_text(widget);

    if (strstr(text, "重新整理") != NULL) {
        app_status_bar_set_text(ctx->status_bar, "已重新整理");
    } else if (strstr(text, "新增機碼") != NULL) {
        app_show_input_dialog("新增機碼", "請輸入新機碼名稱:", "", NULL);
    } else if (strstr(text, "新增值") != NULL) {
        app_show_input_dialog("新增值", "請輸入新值名稱:", "", NULL);
    } else if (strstr(text, "修改") != NULL) {
        app_show_message_box("修改", "這是修改對話框", APP_MESSAGE_BOX_OK);
    } else if (strstr(text, "刪除") != NULL) {
        app_show_message_box("刪除", "確定要刪除選取的項目嗎?", APP_MESSAGE_BOX_YES_NO);
    } else if (strstr(text, "重新命名") != NULL) {
        app_show_input_dialog("重新命名", "請輸入新名稱:", "", NULL);
    } else if (strstr(text, "匯出") != NULL) {
        app_show_save_dialog("匯出登錄檔", "regedit.reg", NULL, false);
    } else if (strstr(text, "搜尋") != NULL) {
        const char* query = app_text_field_get_text(ctx->search_box);
        if (strlen(query) > 0) {
            app_status_bar_set_text(ctx->status_bar, "正在搜尋...");
        }
    }
}

/**
 * @brief 樹節點選取事件處理
 * @param tree 樹狀檢視
 * @param node 選取的節點
 * @param user_data 使用者資料
 */
static void on_tree_selection(app_widget_t* tree, app_tree_node_t* node, void* user_data) {
    regedit_ctx_t* ctx = (regedit_ctx_t*)user_data;
    const char* path = app_tree_get_node_path(node);

    if (path) {
        strncpy(ctx->current_path, path, sizeof(ctx->current_path) - 1);
        app_text_field_set_text(ctx->address_bar, path);

        /* 更新清單檢視 */
        app_list_clear(ctx->list_view);

        /* 模擬顯示預設值 */
        app_list_add_item(ctx->list_view, "(預設值)", ICON_VALUE);
        app_list_set_subitem(ctx->list_view, 0, 1, "REG_SZ");
        app_list_set_subitem(ctx->list_view, 0, 2, "(值未設定)");

        app_list_add_item(ctx->list_view, "Version", ICON_VALUE);
        app_list_set_subitem(ctx->list_view, 1, 1, "REG_SZ");
        app_list_set_subitem(ctx->list_view, 1, 2, "1.0.0.0");

        app_status_bar_set_text(ctx->status_bar, "就緒");
    }
}

/**
 * @brief 搜尋框輸入事件處理
 * @param text_field 文字欄位
 * @param text 輸入文字
 * @param user_data 使用者資料
 */
static void on_search_input(app_widget_t* text_field, const char* text, void* user_data) {
    regedit_ctx_t* ctx = (regedit_ctx_t*)user_data;
    if (strlen(text) > 2) {
        /* 執行搜尋 */
    }
}

/**
 * @brief 視窗關閉事件處理
 * @param window 視窗
 * @param user_data 使用者資料
 */
static void on_close(app_window_t* window, void* user_data) {
    regedit_ctx_t* ctx = (regedit_ctx_t*)user_data;
    free(ctx);
}

/* ============================================================================
 * 主程式函式
 * ============================================================================ */

/**
 * @brief 建立 Registry Editor
 * @return regedit_ctx_t* 編輯器上下文
 */
regedit_ctx_t* regedit_create(void) {
    regedit_ctx_t* ctx = malloc(sizeof(regedit_ctx_t));
    if (!ctx) return NULL;

    memset(ctx, 0, sizeof(regedit_ctx_t));

    /* 初始化設定 */
    ctx->show_hidden_values = false;
    ctx->confirm_delete = true;
    strcpy(ctx->current_path, "HKEY_LOCAL_MACHINE\\SOFTWARE");

    /* 建立視窗 */
    ctx->window = app_create_window(REGEDIT_APP_NAME, REGEDIT_DEFAULT_WIDTH, REGEDIT_DEFAULT_HEIGHT);
    if (!ctx->window) {
        free(ctx);
        return NULL;
    }

    app_window_set_minimum_size(ctx->window, 800, 500);

    /* 建立 UI */
    create_address_bar(ctx);
    create_toolbar(ctx);
    create_tree_view(ctx);
    create_list_view(ctx);
    create_statusbar(ctx);

    /* 載入預設登錄內容 */
    load_default_registry(ctx);

    /* 綁定事件 */
    app_window_set_on_close(ctx->window, on_close, ctx);

    return ctx;
}

/**
 * @brief 執行 Registry Editor
 * @param ctx 編輯器上下文
 */
void regedit_run(regedit_ctx_t* ctx) {
    if (!ctx) return;

    app_window_show(ctx->window);
    app_main_loop();
}

/**
 * @brief 快速啟動 Registry Editor
 */
void regedit_quick_start(void) {
    regedit_ctx_t* ctx = regedit_create();
    if (ctx) {
        regedit_run(ctx);
    }
}

#endif /* REGEDIT_C */
