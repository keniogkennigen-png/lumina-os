/**
 * @file main.c
 * @brief Open Office 套件主程式
 *
 * 原生辦公室套件，包含文件處理、試算表和簡報三個主要應用程式。
 * 提供完整的文件編輯、格式化和輸出功能。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#include "office.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================================
 * 常數定義
 * ============================================================================ */

#define OFFICE_APP_NAME     "Lumina Office"
#define OFFICE_APP_VERSION  "1.0.0"
#define OFFICE_DEFAULT_WIDTH  1200
#define OFFICE_DEFAULT_HEIGHT 800
#define OFFICE_TOOLBAR_HEIGHT 56
#define OFFICE_STATUSBAR_HEIGHT 24
#define OFFICE_TAB_HEIGHT      32

/* ============================================================================
 * Office 應用程式結構
 * ============================================================================ */

/**
 * @brief 辦公文檔結構
 */
typedef struct {
    char name[256];               /**< 文件名稱 */
    char filepath[512];           /**< 檔案路徑 */
    uint32_t type;                /**< 文件類型 (WORD/SPREADSHEET/PRESENTATION) */
    uint32_t modification_time;   /**< 修改時間 */
    bool modified;                /**< 是否已修改 */
    void* internal_data;          /**< 內部資料 */
} office_document_t;

/**
 * @brief Office 上下文結構
 */
typedef struct {
    office_document_t** documents;     /**< 開啟的文件 */
    size_t document_count;             /**< 文件數量 */
    size_t document_capacity;          /**< 文件容量 */
    uint32_t active_document;          /**< 目前文件索引 */
    app_window_t* main_window;         /**< 主視窗 */
    app_widget_t* tab_bar;             /**< 標籤列 */
    app_widget_t* menu_bar;            /**< 功能表列 */
    app_widget_t* toolbar;             /**< 工具列 */
    app_widget_t* viewport;            /**< 視口區域 */
    app_widget_t* status_bar;          /**< 狀態列 */
    app_widget_t* sidebar;             /**< 側邊欄 */
    app_widget_t* search_bar;          /**< 搜尋欄 */
    app_color_t bg_color;              /**< 背景顏色 */
    app_color_t accent_color;          /**< 強調顏色 */
    office_config_t config;            /**< 配置 */
    char template_path[512];           /**< 範本路徑 */
    char recent_files[10][512];        /**< 最近開啟 */
    size_t recent_count;               /**< 最近數量 */
} office_context_t;

/* ============================================================================
 * 工具函式
 * ============================================================================ */

/**
 * @brief 取得目前時間
 * @return uint32_t 時間戳記
 */
static uint32_t office_get_time(void) {
    return (uint32_t)(__builtin_rdtsc() / 1000000);
}

/**
 * @brief 格式化檔案大小
 * @param size 位元組大小
 * @return char* 格式化字串
 */
static char* office_format_size(uint64_t size) {
    static char buffer[32];
    if (size < 1024) {
        snprintf(buffer, sizeof(buffer), "%lu B", size);
    } else if (size < 1024 * 1024) {
        snprintf(buffer, sizeof(buffer), "%.1f KB", size / 1024.0f);
    } else if (size < 1024 * 1024 * 1024) {
        snprintf(buffer, sizeof(buffer), "%.1f MB", size / (1024.0f * 1024.0f));
    } else {
        snprintf(buffer, sizeof(buffer), "%.2f GB", size / (1024.0f * 1024.0f * 1024.0f));
    }
    return buffer;
}

/**
 * @brief 取得文件類型名稱
 * @param type 文件類型
 * @return const char* 類型名稱
 */
static const char* office_get_type_name(uint32_t type) {
    switch (type) {
        case OFFICE_DOC_WORD: return "文件";
        case OFFICE_DOC_SPREADSHEET: return "試算表";
        case OFFICE_DOC_PRESENTATION: return "簡報";
        default: return "未知";
    }
}

/**
 * @brief 取得副檔名
 * @param filename 檔案名稱
 * @return const char* 副檔名
 */
static const char* office_get_extension(const char* filename) {
    const char* dot = strrchr(filename, '.');
    return dot ? dot + 1 : "";
}

/**
 * @brief 檢查文件類型
 * @param filename 檔案名稱
 * @return uint32_t 文件類型
 */
static uint32_t office_detect_type(const char* filename) {
    const char* ext = office_get_extension(filename);
    if (strcasecmp(ext, "odt") == 0 || strcasecmp(ext, "doc") == 0 ||
        strcasecmp(ext, "docx") == 0 || strcasecmp(ext, "txt") == 0) {
        return OFFICE_DOC_WORD;
    } else if (strcasecmp(ext, "ods") == 0 || strcasecmp(ext, "xls") == 0 ||
               strcasecmp(ext, "xlsx") == 0 || strcasecmp(ext, "csv") == 0) {
        return OFFICE_DOC_SPREADSHEET;
    } else if (strcasecmp(ext, "odp") == 0 || strcasecmp(ext, "ppt") == 0 ||
               strcasecmp(ext, "pptx") == 0) {
        return OFFICE_DOC_PRESENTATION;
    }
    return OFFICE_DOC_UNKNOWN;
}

/* ============================================================================
 * 文件管理函式
 * ============================================================================ */

/**
 * @brief 建立新文件
 * @param ctx Office 上下文
 * @param type 文件類型
 * @return office_document_t* 新文件指標
 */
static office_document_t* office_create_document(office_context_t* ctx, uint32_t type) {
    office_document_t* doc = malloc(sizeof(office_document_t));
    if (!doc) return NULL;

    memset(doc, 0, sizeof(office_document_t));
    doc->type = type;
    doc->modification_time = office_get_time();
    doc->modified = false;

    /* 根據類型建立內部資料 */
    switch (type) {
        case OFFICE_DOC_WORD:
            strcpy(doc->name, "無標題文件");
            doc->internal_data = word_processor_create();
            break;
        case OFFICE_DOC_SPREADSHEET:
            strcpy(doc->name, "無標題試算表");
            doc->internal_data = spreadsheet_create();
            break;
        case OFFICE_DOC_PRESENTATION:
            strcpy(doc->name, "無標題簡報");
            doc->internal_data = presentation_create();
            break;
    }

    return doc;
}

/**
 * @brief 開啟文件
 * @param ctx Office 上下文
 * @param filepath 檔案路徑
 * @return office_document_t* 文件指標
 */
static office_document_t* office_open_document(office_context_t* ctx, const char* filepath) {
    FILE* f = fopen(filepath, "rb");
    if (!f) return NULL;

    fclose(f);

    uint32_t type = office_detect_type(filepath);
    if (type == OFFICE_DOC_UNKNOWN) return NULL;

    office_document_t* doc = malloc(sizeof(office_document_t));
    if (!doc) return NULL;

    memset(doc, 0, sizeof(office_document_t));

    const char* filename = strrchr(filepath, '/');
    filename = filename ? filename + 1 : filepath;
    strncpy(doc->name, filename, sizeof(doc->name) - 1);
    strncpy(doc->filepath, filepath, sizeof(doc->filepath) - 1);
    doc->type = type;
    doc->modification_time = office_get_time();
    doc->modified = false;

    /* 根據類型載入內部資料 */
    switch (type) {
        case OFFICE_DOC_WORD:
            doc->internal_data = word_processor_load(filepath);
            break;
        case OFFICE_DOC_SPREADSHEET:
            doc->internal_data = spreadsheet_load(filepath);
            break;
        case OFFICE_DOC_PRESENTATION:
            doc->internal_data = presentation_load(filepath);
            break;
    }

    return doc;
}

/**
 * @brief 關閉文件
 * @param ctx Office 上下文
 * @param index 文件索引
 */
static void office_close_document_at(office_context_t* ctx, size_t index) {
    if (index >= ctx->document_count) return;

    office_document_t* doc = ctx->documents[index];

    /* 釋放內部資料 */
    switch (doc->type) {
        case OFFICE_DOC_WORD:
            word_processor_destroy(doc->internal_data);
            break;
        case OFFICE_DOC_SPREADSHEET:
            spreadsheet_destroy(doc->internal_data);
            break;
        case OFFICE_DOC_PRESENTATION:
            presentation_destroy(doc->internal_data);
            break;
    }

    free(doc);

    /* 移動陣列元素 */
    for (size_t i = index; i < ctx->document_count - 1; i++) {
        ctx->documents[i] = ctx->documents[i + 1];
    }

    ctx->document_count--;
    ctx->active_document = (ctx->document_count > 0) ? (ctx->active_document > 0 ?
                           ctx->active_document - 1 : 0) : 0;
}

/**
 * @brief 儲存文件
 * @param ctx Office 上下文
 * @param index 文件索引
 * @return bool 儲存結果
 */
static bool office_save_document(office_context_t* ctx, size_t index) {
    if (index >= ctx->document_count) return false;

    office_document_t* doc = ctx->documents[index];

    /* 如果沒有路徑，開啟儲存對話框 */
    if (strlen(doc->filepath) == 0) {
        char new_path[512] = "";
        if (app_show_save_dialog("儲存檔案", doc->filepath, sizeof(doc->filepath), false)) {
            strcpy(doc->filepath, new_path);
        } else {
            return false;
        }
    }

    bool result = false;

    switch (doc->type) {
        case OFFICE_DOC_WORD:
            result = word_processor_save(doc->internal_data, doc->filepath);
            break;
        case OFFICE_DOC_SPREADSHEET:
            result = spreadsheet_save(doc->internal_data, doc->filepath);
            break;
        case OFFICE_DOC_PRESENTATION:
            result = presentation_save(doc->internal_data, doc->filepath);
            break;
    }

    if (result) {
        doc->modified = false;
        doc->modification_time = office_get_time();
    }

    return result;
}

/* ============================================================================
 * UI 建立函式
 * ============================================================================ */

/**
 * @brief 建立功能表列
 * @param ctx Office 上下文
 */
static void office_create_menu_bar(office_context_t* ctx) {
    ctx->menu_bar = app_create_menubar(ctx->main_window);

    /* 檔案功能表 */
    app_menu_item_t* file_menu = app_menubar_add_item(ctx->menu_bar, "檔案");
    app_menubar_add_subitem(file_menu, "新增", "Ctrl+N", OFFICE_CMD_NEW);
    app_menubar_add_subitem(file_menu, "開啟", "Ctrl+O", OFFICE_CMD_OPEN);
    app_menubar_add_separator(file_menu);
    app_menubar_add_subitem(file_menu, "儲存", "Ctrl+S", OFFICE_CMD_SAVE);
    app_menubar_add_subitem(file_menu, "另存新檔", "Ctrl+Shift+S", OFFICE_CMD_SAVE_AS);
    app_menubar_add_separator(file_menu);
    app_menubar_add_subitem(file_menu, "匯出 PDF", "", OFFICE_CMD_EXPORT_PDF);
    app_menubar_add_subitem(file_menu, "列印", "Ctrl+P", OFFICE_CMD_PRINT);
    app_menubar_add_separator(file_menu);
    app_menubar_add_subitem(file_menu, "關閉", "Ctrl+W", OFFICE_CMD_CLOSE);
    app_menubar_add_subitem(file_menu, "結束", "Alt+F4", OFFICE_CMD_EXIT);

    /* 編輯功能表 */
    app_menu_item_t* edit_menu = app_menubar_add_item(ctx->menu_bar, "編輯");
    app_menubar_add_subitem(edit_menu, "復原", "Ctrl+Z", OFFICE_CMD_UNDO);
    app_menubar_add_subitem(edit_menu, "取消復原", "Ctrl+Y", OFFICE_CMD_REDO);
    app_menubar_add_separator(edit_menu);
    app_menubar_add_subitem(edit_menu, "剪下", "Ctrl+X", OFFICE_CMD_CUT);
    app_menubar_add_subitem(edit_menu, "複製", "Ctrl+C", OFFICE_CMD_COPY);
    app_menubar_add_subitem(edit_menu, "貼上", "Ctrl+V", OFFICE_CMD_PASTE);
    app_menubar_add_separator(edit_menu);
    app_menubar_add_subitem(edit_menu, "全選", "Ctrl+A", OFFICE_CMD_SELECT_ALL);
    app_menubar_add_subitem(edit_menu, "尋找", "Ctrl+F", OFFICE_CMD_FIND);
    app_menubar_add_subitem(edit_menu, "取代", "Ctrl+H", OFFICE_CMD_REPLACE);

    /* 檢視功能表 */
    app_menu_item_t* view_menu = app_menubar_add_item(ctx->menu_bar, "檢視");
    app_menubar_add_subitem(view_menu, "工具列", "", OFFICE_CMD_VIEW_TOOLBAR);
    app_menubar_add_subitem(view_menu, "側邊欄", "", OFFICE_CMD_VIEW_SIDEBAR);
    app_menubar_add_subitem(view_menu, "狀態列", "", OFFICE_CMD_VIEW_STATUSBAR);
    app_menubar_add_separator(view_menu);
    app_menubar_add_subitem(view_menu, "放大", "Ctrl++", OFFICE_CMD_ZOOM_IN);
    app_menubar_add_subitem(view_menu, "縮小", "Ctrl+-", OFFICE_CMD_ZOOM_OUT);
    app_menubar_add_subitem(view_menu, "100%", "Ctrl+0", OFFICE_CMD_ZOOM_100);

    /* 插入功能表 */
    app_menu_item_t* insert_menu = app_menubar_add_item(ctx->menu_bar, "插入");
    app_menubar_add_subitem(insert_menu, "圖片", "", OFFICE_CMD_INSERT_IMAGE);
    app_menubar_add_subitem(insert_menu, "表格", "", OFFICE_CMD_INSERT_TABLE);
    app_menubar_add_subitem(insert_menu, "圖表", "", OFFICE_CMD_INSERT_CHART);
    app_menubar_add_subitem(insert_menu, "超連結", "Ctrl+K", OFFICE_CMD_INSERT_LINK);
    app_menubar_add_subitem(insert_menu, "分頁符號", "", OFFICE_CMD_INSERT_PAGE_BREAK);
    app_menubar_add_subitem(insert_menu, "頁碼", "", OFFICE_CMD_INSERT_PAGE_NUM);

    /* 格式功能表 */
    app_menu_item_t* format_menu = app_menubar_add_item(ctx->menu_bar, "格式");
    app_menubar_add_subitem(format_menu, "粗體", "Ctrl+B", OFFICE_CMD_FORMAT_BOLD);
    app_menubar_add_subitem(format_menu, "斜體", "Ctrl+I", OFFICE_CMD_FORMAT_ITALIC);
    app_menubar_add_subitem(format_menu, "底線", "Ctrl+U", OFFICE_CMD_FORMAT_UNDERLINE);
    app_menubar_add_separator(format_menu);
    app_menubar_add_subitem(format_menu, "字型", "", OFFICE_CMD_FONT);
    app_menubar_add_subitem(format_menu, "段落", "", OFFICE_CMD_PARAGRAPH);
    app_menubar_add_subitem(format_menu, "項目符號", "", OFFICE_CMD_BULLETS);
    app_menubar_add_subitem(format_menu, "編號", "", OFFICE_CMD_NUMBERING);

    /* 說明功能表 */
    app_menu_item_t* help_menu = app_menubar_add_item(ctx->menu_bar, "說明");
    app_menubar_add_subitem(help_menu, "說明內容", "F1", OFFICE_CMD_HELP);
    app_menubar_add_subitem(help_menu, "鍵盤快速鍵", "", OFFICE_CMD_SHORTCUTS);
    app_menubar_add_separator(help_menu);
    app_menubar_add_subitem(help_menu, "關於", "", OFFICE_CMD_ABOUT);
}

/**
 * @brief 建立工具列
 * @param ctx Office 上下文
 */
static void office_create_toolbar(office_context_t* ctx) {
    if (!ctx->config.show_toolbar) return;

    ctx->toolbar = app_create_toolbar(ctx->main_window, OFFICE_TOOLBAR_HEIGHT);
    app_toolbar_set_color(ctx->toolbar, &ctx->accent_color);

    /* 新建按鈕 */
    app_widget_t* new_btn = app_toolbar_add_button(ctx->toolbar, "📄 新建", 70);
    app_widget_set_tooltip(new_btn, "新建文件 (Ctrl+N)");

    /* 開啟按鈕 */
    app_widget_t* open_btn = app_toolbar_add_button(ctx->toolbar, "📂 開啟", 70);
    app_widget_set_tooltip(open_btn, "開啟檔案 (Ctrl+O)");

    /* 儲存按鈕 */
    app_widget_t* save_btn = app_toolbar_add_button(ctx->toolbar, "💾 儲存", 70);
    app_widget_set_tooltip(save_btn, "儲存檔案 (Ctrl+S)");

    /* 列印按鈕 */
    app_widget_t* print_btn = app_toolbar_add_button(ctx->toolbar, "🖨️ 列印", 70);
    app_widget_set_tooltip(print_btn, "列印 (Ctrl+P)");

    app_toolbar_add_separator(ctx->toolbar);

    /* 剪下、複製、貼上 */
    app_widget_t* cut_btn = app_toolbar_add_button(ctx->toolbar, "✂️", 36);
    app_widget_set_tooltip(cut_btn, "剪下 (Ctrl+X)");

    app_widget_t* copy_btn = app_toolbar_add_button(ctx->toolbar, "📋", 36);
    app_widget_set_tooltip(copy_btn, "複製 (Ctrl+C)");

    app_widget_t* paste_btn = app_toolbar_add_button(ctx->toolbar, "📥", 36);
    app_widget_set_tooltip(paste_btn, "貼上 (Ctrl+V)");

    app_toolbar_add_separator(ctx->toolbar);

    /* 復原、重做 */
    app_widget_t* undo_btn = app_toolbar_add_button(ctx->toolbar, "↩️", 36);
    app_widget_set_tooltip(undo_btn, "復原 (Ctrl+Z)");

    app_widget_t* redo_btn = app_toolbar_add_button(ctx->toolbar, "↪️", 36);
    app_widget_set_tooltip(redo_btn, "取消復原 (Ctrl+Y)");

    app_toolbar_add_separator(ctx->toolbar);

    /* 字型選擇 */
    app_widget_t* font_combo = app_toolbar_add_combo_box(ctx->toolbar, "Arial", 120);
    app_combo_box_add_item(font_combo, "Arial");
    app_combo_box_add_item(font_combo, "Calibri");
    app_combo_box_add_item(font_combo, "Times New Roman");
    app_combo_box_add_item(font_combo, "Consolas");

    /* 字型大小 */
    app_widget_t* size_combo = app_toolbar_add_combo_box(ctx->toolbar, "12", 60);
    app_combo_box_add_item(size_combo, "8");
    app_combo_box_add_item(size_combo, "10");
    app_combo_box_add_item(size_combo, "12");
    app_combo_box_add_item(size_combo, "14");
    app_combo_box_add_item(size_combo, "16");
    app_combo_box_add_item(size_combo, "18");
    app_combo_box_add_item(size_combo, "24");
    app_combo_box_add_item(size_combo, "36");
    app_combo_box_add_item(size_combo, "48");
    app_combo_box_add_item(size_combo, "72");

    app_toolbar_add_separator(ctx->toolbar);

    /* 粗體、斜體、底線 */
    app_widget_t* bold_btn = app_toolbar_add_button(ctx->toolbar, "B", 36);
    app_widget_set_tooltip(bold_btn, "粗體 (Ctrl+B)");
    app_button_set_style(bold_btn, APP_BUTTON_STYLE_TOGGLE);

    app_widget_t* italic_btn = app_toolbar_add_button(ctx->toolbar, "I", 36);
    app_widget_set_tooltip(italic_btn, "斜體 (Ctrl+I)");
    app_button_set_style(italic_btn, APP_BUTTON_STYLE_TOGGLE);

    app_widget_t* underline_btn = app_toolbar_add_button(ctx->toolbar, "U", 36);
    app_widget_set_tooltip(underline_btn, "底線 (Ctrl+U)");
    app_button_set_style(underline_btn, APP_BUTTON_STYLE_TOGGLE);

    app_toolbar_add_separator(ctx->toolbar);

    /* 對齊方式 */
    app_widget_t* align_left_btn = app_toolbar_add_button(ctx->toolbar, "⬅", 36);
    app_widget_set_tooltip(align_left_btn, "靠左對齊");

    app_widget_t* align_center_btn = app_toolbar_add_button(ctx->toolbar, "⬌", 36);
    app_widget_set_tooltip(align_center_btn, "置中對齊");

    app_widget_t* align_right_btn = app_toolbar_add_button(ctx->toolbar, "➡", 36);
    app_widget_set_tooltip(align_right_btn, "靠右對齊");

    app_widget_t* align_justify_btn = app_toolbar_add_button(ctx->toolbar, "≡", 36);
    app_widget_set_tooltip(align_justify_btn, "左右對齊");

    app_toolbar_add_separator(ctx->toolbar);

    /* 項目符號、編號 */
    app_widget_t* bullets_btn = app_toolbar_add_button(ctx->toolbar, "•", 36);
    app_widget_set_tooltip(bullets_btn, "項目符號");

    app_widget_t* numbering_btn = app_toolbar_add_button(ctx->toolbar, "1.", 36);
    app_widget_set_tooltip(numbering_btn, "編號");

    /* 綁定用戶資料 */
    app_widget_set_user_data(new_btn, ctx);
    app_widget_set_user_data(open_btn, ctx);
    app_widget_set_user_data(save_btn, ctx);
    app_widget_set_user_data(print_btn, ctx);
    app_widget_set_user_data(cut_btn, ctx);
    app_widget_set_user_data(copy_btn, ctx);
    app_widget_set_user_data(paste_btn, ctx);
    app_widget_set_user_data(undo_btn, ctx);
    app_widget_set_user_data(redo_btn, ctx);
}

/**
 * @brief 建立標籤列
 * @param ctx Office 上下文
 */
static void office_create_tab_bar(office_context_t* ctx) {
    ctx->tab_bar = app_create_tab_bar(ctx->main_window, OFFICE_TOOLBAR_HEIGHT);
    app_tab_bar_set_closable(ctx->tab_bar, true);
}

/**
 * @brief 建立側邊欄
 * @param ctx Office 上下文
 */
static void office_create_sidebar(office_context_t* ctx) {
    if (!ctx->config.show_sidebar) return;

    ctx->sidebar = app_create_sidebar(ctx->main_window, 250,
        OFFICE_TOOLBAR_HEIGHT + OFFICE_TAB_HEIGHT,
        250,
        OFFICE_DEFAULT_HEIGHT - OFFICE_TOOLBAR_HEIGHT - OFFICE_TAB_HEIGHT - OFFICE_STATUSBAR_HEIGHT);

    /* 側邊欄頁面 */
    app_sidebar_add_page(ctx->sidebar, "導航", "📑");
    app_sidebar_add_page(ctx->sidebar, "屬性", "⚙️");
    app_sidebar_add_page(ctx->sidebar, "樣式", "🎨");
    app_sidebar_add_page(ctx->sidebar, "外掛", "🔌");
}

/**
 * @brief 建立狀態列
 * @param ctx Office 上下文
 */
static void office_create_statusbar(office_context_t* ctx) {
    ctx->status_bar = app_create_status_bar(ctx->main_window,
        0, OFFICE_DEFAULT_HEIGHT - OFFICE_STATUSBAR_HEIGHT,
        OFFICE_DEFAULT_WIDTH, OFFICE_STATUSBAR_HEIGHT);
    app_status_bar_set_text(ctx->status_bar, "就緒");
}

/**
 * @brief 建立視口區域
 * @param ctx Office 上下文
 */
static void office_create_viewport(office_context_t* ctx) {
    int x = ctx->config.show_sidebar ? 260 : 20;
    int y = OFFICE_TOOLBAR_HEIGHT + OFFICE_TAB_HEIGHT + 10;
    int width = OFFICE_DEFAULT_WIDTH - x - 20;
    int height = OFFICE_DEFAULT_HEIGHT - y - OFFICE_STATUSBAR_HEIGHT - 30;

    ctx->viewport = app_create_viewport(ctx->main_window, x, y, width, height);
    app_viewport_set_background_color(ctx->viewport, &ctx->bg_color);
}

/* ============================================================================
 * 命令處理函式
 * ============================================================================ */

/**
 * @brief 執行新建命令
 * @param ctx Office 上下文
 * @param type 文件類型
 */
static void office_cmd_new(office_context_t* ctx, uint32_t type) {
    office_document_t* doc = office_create_document(ctx, type);
    if (!doc) return;

    /* 添加到文件列表 */
    if (ctx->document_count >= ctx->document_capacity) {
        size_t new_capacity = ctx->document_capacity * 2 + 1;
        office_document_t** new_docs = realloc(ctx->documents, new_capacity * sizeof(office_document_t*));
        if (!new_docs) {
            free(doc);
            return;
        }
        ctx->documents = new_docs;
        ctx->document_capacity = new_capacity;
    }

    ctx->documents[ctx->document_count++] = doc;
    ctx->active_document = ctx->document_count - 1;

    /* 更新 UI */
    app_tab_bar_add_tab(ctx->tab_bar, doc->name, doc->modified ? "*" : "");
    app_tab_bar_set_active(ctx->tab_bar, ctx->active_document);

    /* 根據類型初始化視圖 */
    switch (type) {
        case OFFICE_DOC_WORD:
            word_processor_show(doc->internal_data);
            break;
        case OFFICE_DOC_SPREADSHEET:
            spreadsheet_show(doc->internal_data);
            break;
        case OFFICE_DOC_PRESENTATION:
            presentation_show(doc->internal_data);
            break;
    }

    app_status_bar_set_text(ctx->status_bar, "已新建文件");
}

/**
 * @brief 執行開啟命令
 * @param ctx Office 上下文
 */
static void office_cmd_open(office_context_t* ctx) {
    char filepath[512] = "";

    if (app_show_open_dialog("開啟檔案",
        "所有支援的檔案 (*.odt;*.doc;*.docx;*.ods;*.xls;*.xlsx;*.odp;*.ppt;*.pptx;*.txt;*.csv)\0*.odt;*.doc;*.docx;*.ods;*.xls;*.xlsx;*.odp;*.ppt;*.pptx;*.txt;*.csv\0"
        "文件 (*.odt;*.doc;*.docx;*.txt)\0*.odt;*.doc;*.docx;*.txt\0"
        "試算表 (*.ods;*.xls;*.xlsx;*.csv)\0*.ods;*.xls;*.xlsx;*.csv\0"
        "簡報 (*.odp;*.ppt;*.pptx)\0*.odp;*.ppt;*.pptx\0"
        "所有檔案 (*.*)\0*.*\0",
        filepath, sizeof(filepath), false)) {

        if (strlen(filepath) > 0) {
            office_document_t* doc = office_open_document(ctx, filepath);
            if (doc) {
                /* 添加到文件列表 */
                if (ctx->document_count >= ctx->document_capacity) {
                    size_t new_capacity = ctx->document_capacity * 2 + 1;
                    office_document_t** new_docs = realloc(ctx->documents, new_capacity * sizeof(office_document_t*));
                    if (new_docs) {
                        ctx->documents = new_docs;
                        ctx->document_capacity = new_capacity;
                    }
                }

                ctx->documents[ctx->document_count++] = doc;
                ctx->active_document = ctx->document_count - 1;

                app_tab_bar_add_tab(ctx->tab_bar, doc->name, "");
                app_tab_bar_set_active(ctx->tab_bar, ctx->active_document);

                /* 顯示文件內容 */
                switch (doc->type) {
                    case OFFICE_DOC_WORD:
                        word_processor_show(doc->internal_data);
                        break;
                    case OFFICE_DOC_SPREADSHEET:
                        spreadsheet_show(doc->internal_data);
                        break;
                    case OFFICE_DOC_PRESENTATION:
                        presentation_show(doc->internal_data);
                        break;
                }

                /* 添加到最近開啟 */
                if (ctx->recent_count < 10) {
                    strcpy(ctx->recent_files[ctx->recent_count++], filepath);
                }

                app_status_bar_set_text(ctx->status_bar, "已開啟檔案");
            }
        }
    }
}

/**
 * @brief 執行儲存命令
 * @param ctx Office 上下文
 */
static void office_cmd_save(office_context_t* ctx) {
    if (ctx->document_count == 0) return;

    office_document_t* doc = ctx->documents[ctx->active_document];
    if (office_save_document(ctx, ctx->active_document)) {
        app_status_bar_set_text(ctx->status_bar, "檔案已儲存");
    }
}

/**
 * @brief 執行另存新檔命令
 * @param ctx Office 上下文
 */
static void office_cmd_save_as(office_context_t* ctx) {
    if (ctx->document_count == 0) return;

    office_document_t* doc = ctx->documents[ctx->active_document];
    char new_path[512] = "";

    if (app_show_save_dialog("另存新檔", new_path, sizeof(new_path), false)) {
        if (strlen(new_path) > 0) {
            strcpy(doc->filepath, new_path);
            office_save_document(ctx, ctx->active_document);
            app_status_bar_set_text(ctx->status_bar, "檔案已另存");
        }
    }
}

/**
 * @brief 執行關閉命令
 * @param ctx Office 上下文
 */
static void office_cmd_close(office_context_t* ctx) {
    if (ctx->document_count == 0) return;

    office_document_t* doc = ctx->documents[ctx->active_document];

    if (doc->modified) {
        /* 詢問是否儲存 */
        app_message_box_t* msg = app_create_message_box("儲存變更",
            "文件已修改，是否儲存？", APP_MESSAGE_BOX_YES_NO_CANCEL);
        int result = app_message_box_show(msg);

        if (result == APP_MESSAGE_BOX_YES) {
            office_save_document(ctx, ctx->active_document);
        } else if (result == APP_MESSAGE_BOX_CANCEL) {
            return;
        }
    }

    app_tab_bar_remove_tab(ctx->tab_bar, ctx->active_document);
    office_close_document_at(ctx, ctx->active_document);
    app_status_bar_set_text(ctx->status_bar, "文件已關閉");
}

/**
 * @brief 執行匯出 PDF 命令
 * @param ctx Office 上下文
 */
static void office_cmd_export_pdf(office_context_t* ctx) {
    if (ctx->document_count == 0) return;

    office_document_t* doc = ctx->documents[ctx->active_document];
    char pdf_path[512] = "";

    /* 更改副檔名為 .pdf */
    strcpy(pdf_path, doc->filepath);
    char* ext = strrchr(pdf_path, '.');
    if (ext) {
        strcpy(ext, ".pdf");
    } else {
        strcat(pdf_path, ".pdf");
    }

    if (app_show_save_dialog("匯出 PDF", pdf_path, sizeof(pdf_path), false)) {
        bool result = false;
        switch (doc->type) {
            case OFFICE_DOC_WORD:
                result = word_processor_export_pdf(doc->internal_data, pdf_path);
                break;
            case OFFICE_DOC_SPREADSHEET:
                result = spreadsheet_export_pdf(doc->internal_data, pdf_path);
                break;
            case OFFICE_DOC_PRESENTATION:
                result = presentation_export_pdf(doc->internal_data, pdf_path);
                break;
        }

        if (result) {
            app_status_bar_set_text(ctx->status_bar, "PDF 匯出完成");
        }
    }
}

/**
 * @brief 執行命令
 * @param ctx Office 上下文
 * @param command 命令 ID
 */
static void office_execute_command(office_context_t* ctx, uint32_t command) {
    if (ctx->document_count == 0 && command != OFFICE_CMD_NEW &&
        command != OFFICE_CMD_OPEN && command != OFFICE_CMD_EXIT &&
        command != OFFICE_CMD_ABOUT && command != OFFICE_CMD_HELP) {
        return;
    }

    switch (command) {
        case OFFICE_CMD_NEW_WORD:
            office_cmd_new(ctx, OFFICE_DOC_WORD);
            break;
        case OFFICE_CMD_NEW_SPREADSHEET:
            office_cmd_new(ctx, OFFICE_DOC_SPREADSHEET);
            break;
        case OFFICE_CMD_NEW_PRESENTATION:
            office_cmd_new(ctx, OFFICE_DOC_PRESENTATION);
            break;
        case OFFICE_CMD_OPEN:
            office_cmd_open(ctx);
            break;
        case OFFICE_CMD_SAVE:
            office_cmd_save(ctx);
            break;
        case OFFICE_CMD_SAVE_AS:
            office_cmd_save_as(ctx);
            break;
        case OFFICE_CMD_CLOSE:
            office_cmd_close(ctx);
            break;
        case OFFICE_CMD_EXPORT_PDF:
            office_cmd_export_pdf(ctx);
            break;
        case OFFICE_CMD_PRINT:
            app_status_bar_set_text(ctx->status_bar, "列印功能");
            break;
        case OFFICE_CMD_EXIT:
            app_window_close(ctx->main_window);
            break;
        case OFFICE_CMD_UNDO:
            if (ctx->document_count > 0) {
                office_document_t* doc = ctx->documents[ctx->active_document];
                switch (doc->type) {
                    case OFFICE_DOC_WORD:
                        word_processor_undo(doc->internal_data);
                        break;
                }
            }
            break;
        case OFFICE_CMD_REDO:
            if (ctx->document_count > 0) {
                office_document_t* doc = ctx->documents[ctx->active_document];
                switch (doc->type) {
                    case OFFICE_DOC_WORD:
                        word_processor_redo(doc->internal_data);
                        break;
                }
            }
            break;
        case OFFICE_CMD_FIND:
            app_status_bar_set_text(ctx->status_bar, "搜尋功能");
            break;
        case OFFICE_CMD_ZOOM_IN:
            app_status_bar_set_text(ctx->status_bar, "放大");
            break;
        case OFFICE_CMD_ZOOM_OUT:
            app_status_bar_set_text(ctx->status_bar, "縮小");
            break;
        case OFFICE_CMD_VIEW_TOOLBAR:
            ctx->config.show_toolbar = !ctx->config.show_toolbar;
            if (ctx->config.show_toolbar) {
                office_create_toolbar(ctx);
            } else if (ctx->toolbar) {
                app_widget_destroy(ctx->toolbar);
                ctx->toolbar = NULL;
            }
            break;
        case OFFICE_CMD_VIEW_SIDEBAR:
            ctx->config.show_sidebar = !ctx->config.show_sidebar;
            if (ctx->config.show_sidebar) {
                office_create_sidebar(ctx);
            } else if (ctx->sidebar) {
                app_widget_destroy(ctx->sidebar);
                ctx->sidebar = NULL;
            }
            break;
        case OFFICE_CMD_ABOUT:
            app_show_message_box("關於", "Lumina Office\n版本 " OFFICE_APP_VERSION "\n\n原生辦公室套件");
            break;
        case OFFICE_CMD_HELP:
            app_status_bar_set_text(ctx->status_bar, "說明功能");
            break;
    }
}

/* ============================================================================
 * 事件處理函式
 * ============================================================================ */

/**
 * @brief 按鈕點擊事件處理
 * @param widget 按鈕元件
 * @param user_data 使用者資料
 */
static void office_on_button_click(app_widget_t* widget, void* user_data) {
    office_context_t* ctx = (office_context_t*)user_data;
    office_execute_command(ctx, OFFICE_CMD_OPEN);
}

/**
 * @brief 功能表選擇事件處理
 * @param menu 功能表項目
 * @param command 命令 ID
 * @param user_data 使用者資料
 */
static void office_on_menu_select(app_menu_item_t* menu, uint32_t command, void* user_data) {
    office_context_t* ctx = (office_context_t*)user_data;
    office_execute_command(ctx, command);
}

/**
 * @brief 標籤切換事件處理
 * @param tab_bar 標籤列
 * @param index 新索引
 * @param user_data 使用者資料
 */
static void office_on_tab_change(app_widget_t* tab_bar, int index, void* user_data) {
    office_context_t* ctx = (office_context_t*)user_data;
    ctx->active_document = index;
}

/**
 * @brief 標籤關閉事件處理
 * @param tab_bar 標籤列
 * @param index 關閉索引
 * @param user_data 使用者資料
 */
static void office_on_tab_close(app_widget_t* tab_bar, int index, void* user_data) {
    office_context_t* ctx = (office_context_t*)user_data;
    ctx->active_document = index;
    office_cmd_close(ctx);
}

/**
 * @brief 鍵盤事件處理
 * @param widget 視窗元件
 * @param key 按鍵碼
 * @param modifiers 修飾符
 * @param pressed 是否按下
 * @param user_data 使用者資料
 */
static void office_on_key_event(app_widget_t* widget, uint32_t key, uint32_t modifiers,
                                 bool pressed, void* user_data) {
    office_context_t* ctx = (office_context_t*)user_data;

    if (!pressed) return;

    if (modifiers & APP_MODIFIER_CTRL) {
        switch (key) {
            case APP_KEY_N:
                /* 開啟新建選單 */
                break;
            case APP_KEY_O:
                office_cmd_open(ctx);
                break;
            case APP_KEY_S:
                if (modifiers & APP_MODIFIER_SHIFT) {
                    office_cmd_save_as(ctx);
                } else {
                    office_cmd_save(ctx);
                }
                break;
            case APP_KEY_W:
                office_cmd_close(ctx);
                break;
            case APP_KEY_P:
                office_execute_command(ctx, OFFICE_CMD_PRINT);
                break;
            case APP_KEY_F:
                office_execute_command(ctx, OFFICE_CMD_FIND);
                break;
            case APP_KEY_H:
                office_execute_command(ctx, OFFICE_CMD_REPLACE);
                break;
            case APP_KEY_A:
                office_execute_command(ctx, OFFICE_CMD_SELECT_ALL);
                break;
            case APP_KEY_Z:
                office_execute_command(ctx, OFFICE_CMD_UNDO);
                break;
            case APP_KEY_Y:
                office_execute_command(ctx, OFFICE_CMD_REDO);
                break;
            case APP_KEY_EQUAL:
                office_execute_command(ctx, OFFICE_CMD_ZOOM_IN);
                break;
            case APP_KEY_MINUS:
                office_execute_command(ctx, OFFICE_CMD_ZOOM_OUT);
                break;
            case APP_KEY_0:
                office_execute_command(ctx, OFFICE_CMD_ZOOM_100);
                break;
        }
    } else if (modifiers & APP_MODIFIER_ALT) {
        if (key == APP_KEY_F4) {
            app_window_close(ctx->main_window);
        }
    } else {
        switch (key) {
            case APP_KEY_ESCAPE:
                app_window_close(ctx->main_window);
                break;
        }
    }
}

/**
 * @brief 視窗關閉事件處理
 * @param window 視窗
 * @param user_data 使用者資料
 */
static void office_on_close(app_window_t* window, void* user_data) {
    office_context_t* ctx = (office_context_t*)user_data;

    /* 關閉所有文件 */
    while (ctx->document_count > 0) {
        office_cmd_close(ctx);
    }

    /* 清理資源 */
    free(ctx->documents);
    free(ctx);
}

/**
 * @brief 視窗大小變更事件處理
 * @param window 視窗
 * @param width 新寬度
 * @param height 新高度
 * @param user_data 使用者資料
 */
static void office_on_resize(app_window_t* window, int width, int height, void* user_data) {
    /* 重新調整 UI 元件大小 */
}

/* ============================================================================
 * 主程式函式
 * ============================================================================ */

/**
 * @brief 建立 Office 應用程式
 * @return office_context_t* Office 上下文
 */
office_context_t* office_create(void) {
    office_context_t* ctx = malloc(sizeof(office_context_t));
    if (!ctx) return NULL;

    memset(ctx, 0, sizeof(office_context_t));

    /* 初始化顏色 */
    ctx->bg_color.r = 255;
    ctx->bg_color.g = 255;
    ctx->bg_color.b = 255;
    ctx->bg_color.a = 255;

    ctx->accent_color.r = 0;
    ctx->accent_color.g = 120;
    ctx->accent_color.b = 212;
    ctx->accent_color.a = 255;

    /* 初始化配置 */
    ctx->config.show_toolbar = true;
    ctx->config.show_sidebar = true;
    ctx->config.show_statusbar = true;
    ctx->config.default_zoom = 100;

    /* 初始化文件容量 */
    ctx->document_capacity = 4;
    ctx->documents = calloc(ctx->document_capacity, sizeof(office_document_t*));

    /* 建立主視窗 */
    ctx->main_window = app_create_window(OFFICE_APP_NAME, OFFICE_DEFAULT_WIDTH, OFFICE_DEFAULT_HEIGHT);
    if (!ctx->main_window) {
        free(ctx->documents);
        free(ctx);
        return NULL;
    }

    app_window_set_minimum_size(ctx->main_window, 800, 600);
    app_window_set_background_color(ctx->main_window, &ctx->bg_color);

    /* 建立 UI */
    office_create_menu_bar(ctx);
    office_create_tab_bar(ctx);
    office_create_toolbar(ctx);
    office_create_sidebar(ctx);
    office_create_statusbar(ctx);
    office_create_viewport(ctx);

    /* 綁定事件 */
    app_window_set_on_key_event(ctx->main_window, office_on_key_event, ctx);
    app_window_set_on_menu_select(ctx->main_window, office_on_menu_select, ctx);
    app_window_set_on_tab_change(ctx->main_window, office_on_tab_change, ctx);
    app_window_set_on_tab_close(ctx->main_window, office_on_tab_close, ctx);
    app_window_set_on_resize(ctx->main_window, office_on_resize, ctx);
    app_window_set_on_close(ctx->main_window, office_on_close, ctx);

    return ctx;
}

/**
 * @brief 執行 Office 應用程式
 * @param ctx Office 上下文
 */
void office_run(office_context_t* ctx) {
    if (!ctx) return;

    app_window_show(ctx->main_window);
    app_main_loop();
}

/**
 * @brief 從命令列開啟
 * @param argc 參數數量
 * @param argv 參數陣列
 * @return int 執行結果
 */
int office_from_commandline(int argc, char** argv) {
    office_context_t* ctx = office_create();

    if (!ctx) return -1;

    /* 處理命令列參數 */
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-') {
            office_document_t* doc = office_open_document(ctx, argv[i]);
            if (doc) {
                if (ctx->document_count >= ctx->document_capacity) {
                    ctx->document_capacity *= 2;
                    office_document_t** new_docs = realloc(ctx->documents,
                        ctx->document_capacity * sizeof(office_document_t*));
                    if (new_docs) {
                        ctx->documents = new_docs;
                    }
                }
                ctx->documents[ctx->document_count++] = doc;
            }
        }
    }

    office_run(ctx);
    return 0;
}

#endif /* OFFICE_C */
