/**
 * @file office.h
 * @brief Open Office 套件標頭檔
 *
 * 此檔案定義 Lumina Office 辦公室套件的公共介面，
 * 包含文件處理、試算表和簡報三個主要應用程式的 API。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef OFFICE_H
#define OFFICE_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/* ============================================================================
 * 常數定義
 * ============================================================================ */

/**
 * @brief Office 版本資訊
 */
#define OFFICE_VERSION       "1.0.0"
#define OFFICE_NAME          "Lumina Office"

/**
 * @brief 文件類型
 */
#define OFFICE_DOC_UNKNOWN       0
#define OFFICE_DOC_WORD          1   /**< 文件 (.odt, .doc, .docx) */
#define OFFICE_DOC_SPREADSHEET   2   /**< 試算表 (.ods, .xls, .xlsx) */
#define OFFICE_DOC_PRESENTATION  3   /**< 簡報 (.odp, .ppt, .pptx) */

/**
 * @brief Office 命令 ID
 */
#define OFFICE_CMD_NEW               0x1000
#define OFFICE_CMD_NEW_WORD          0x1001
#define OFFICE_CMD_NEW_SPREADSHEET   0x1002
#define OFFICE_CMD_NEW_PRESENTATION  0x1003
#define OFFICE_CMD_OPEN              0x1004
#define OFFICE_CMD_CLOSE             0x1005
#define OFFICE_CMD_SAVE              0x1006
#define OFFICE_CMD_SAVE_AS           0x1007
#define OFFICE_CMD_EXPORT_PDF        0x1008
#define OFFICE_CMD_PRINT             0x1009
#define OFFICE_CMD_EXIT              0x100A
#define OFFICE_CMD_UNDO              0x100B
#define OFFICE_CMD_REDO              0x100C
#define OFFICE_CMD_CUT               0x100D
#define OFFICE_CMD_COPY              0x100E
#define OFFICE_CMD_PASTE             0x100F
#define OFFICE_CMD_SELECT_ALL        0x1010
#define OFFICE_CMD_FIND              0x1011
#define OFFICE_CMD_REPLACE           0x1012
#define OFFICE_CMD_VIEW_TOOLBAR      0x1013
#define OFFICE_CMD_VIEW_SIDEBAR      0x1014
#define OFFICE_CMD_VIEW_STATUSBAR    0x1015
#define OFFICE_CMD_ZOOM_IN           0x1016
#define OFFICE_CMD_ZOOM_OUT          0x1017
#define OFFICE_CMD_ZOOM_100          0x1018
#define OFFICE_CMD_INSERT_IMAGE      0x1019
#define OFFICE_CMD_INSERT_TABLE      0x101A
#define OFFICE_CMD_INSERT_CHART      0x101B
#define OFFICE_CMD_INSERT_LINK       0x101C
#define OFFICE_CMD_INSERT_PAGE_BREAK 0x101D
#define OFFICE_CMD_INSERT_PAGE_NUM   0x101E
#define OFFICE_CMD_FORMAT_BOLD       0x101F
#define OFFICE_CMD_FORMAT_ITALIC     0x1020
#define OFFICE_CMD_FORMAT_UNDERLINE  0x1021
#define OFFICE_CMD_FONT              0x1022
#define OFFICE_CMD_PARAGRAPH         0x1023
#define OFFICE_CMD_BULLETS           0x1024
#define OFFICE_CMD_NUMBERING         0x1025
#define OFFICE_CMD_HELP              0x1026
#define OFFICE_CMD_SHORTCUTS         0x1027
#define OFFICE_CMD_ABOUT             0x1028

/* ============================================================================
 * 結構定義
 * ============================================================================ */

/**
 * @brief Office 配置結構
 */
typedef struct {
    bool show_toolbar;           /**< 顯示工具列 */
    bool show_sidebar;           /**< 顯示側邊欄 */
    bool show_statusbar;         /**< 顯示狀態列 */
    bool smooth_scrolling;       /**< 平滑捲動 */
    bool auto_save;              /**< 自動儲存 */
    uint32_t auto_save_interval; /**< 自動儲存間隔 (秒) */
    uint32_t default_zoom;       /**< 預設縮放 */
    char default_font[64];       /**< 預設字型 */
    uint32_t default_font_size;  /**< 預設字型大小 */
    char template_path[256];     /**< 範本路徑 */
    char language[16];           /**< 語言 */
} office_config_t;

/**
 * @brief 字型屬性結構
 */
typedef struct {
    char name[64];               /**< 字型名稱 */
    uint32_t size;               /**< 字型大小 */
    bool bold;                   /**< 粗體 */
    bool italic;                 /**< 斜體 */
    bool underline;              /**< 底線 */
    bool strikethrough;          /**< 刪除線 */
    uint32_t color;              /**< 文字顏色 */
    uint32_t bg_color;           /**< 背景顏色 */
    bool subscript;              /**< 下標 */
    bool superscript;            /**< 上標 */
} font_style_t;

/**
 * @brief 段落屬性結構
 */
typedef struct {
    uint32_t align;              /**< 對齊方式 */
    uint32_t indent_left;        /**< 左縮排 */
    uint32_t indent_right;       /**< 右縮排 */
    uint32_t indent_first;       /**< 首行縮排 */
    uint32_t spacing_before;     /**< 段落前間距 */
    uint32_t spacing_after;      /**< 段落後間距 */
    uint32_t line_spacing;       /**< 行距 */
    uint32_t tabs[32];           /**< Tab 位置陣列 */
    uint32_t tab_count;          /**< Tab 數量 */
} paragraph_style_t;

/**
 * @brief 儲存格格式結構
 */
typedef struct {
    char format[32];             /**< 數字格式 */
    uint32_t decimals;           /**< 小數位數 */
    bool thousands_sep;          /**< 千位分隔符 */
    uint32_t bg_color;           /**< 背景顏色 */
    uint32_t text_color;         /**< 文字顏色 */
    uint32_t border_top;         /**< 上邊框 */
    uint32_t border_bottom;      /**< 下邊框 */
    uint32_t border_left;        /**< 左邊框 */
    uint32_t border_right;       /**< 右邊框 */
    font_style_t font;           /**< 字型 */
    uint32_t h_align;            /**< 水平對齊 */
    uint32_t v_align;            /**< 垂直對齊 */
    uint32_t text_wrap;          /**< 文字換行 */
    uint32_t rotation;           /**< 旋轉角度 */
} cell_format_t;

/**
 * @brief 表格結構
 */
typedef struct {
    uint32_t row_count;          /**< 列數 */
    uint32_t col_count;          /**< 欄數 */
    float* row_heights;          /**< 列高度 */
    float* col_widths;           /**< 欄寬度 */
    cell_format_t** formats;     /**< 儲存格格式 */
    char*** values;              /**< 儲存格值 */
    bool* merged_cells;          /**< 合併儲存格 */
    uint32_t* merge_span;        /**< 合併範圍 */
} table_data_t;

/**
 * @brief 圖片結構
 */
typedef struct {
    char path[512];              /**< 圖片路徑 */
    uint8_t* data;               /**< 圖片資料 */
    uint32_t width;              /**< 寬度 */
    uint32_t height;             /**< 高度 */
    uint32_t format;             /**< 格式 */
    float scale_x;               /**< X 縮放 */
    float scale_y;               /**< Y 縮放 */
    uint32_t rotation;           /**< 旋轉角度 */
    uint32_t opacity;            /**< 透明度 */
} image_data_t;

/**
 * @brief 超連結結構
 */
typedef struct {
    char text[512];              /**< 顯示文字 */
    char url[512];               /**< 連結網址 */
    uint32_t page_num;           /**< 頁碼 (文件內連結) */
    char anchor[128];            /**< 錨點 */
} hyperlink_t;

/**
 * @brief Office 文件基底結構 (內部)
 */
typedef struct office_document {
    uint32_t type;               /**< 文件類型 */
    char name[256];              /**< 文件名稱 */
    char filepath[512];          /**< 檔案路徑 */
    bool modified;               /**< 是否已修改 */
    void* internal;              /**< 內部資料 */
    struct office_document* next;/**< 下一個文件 */
} office_document_t;

/* ============================================================================
 * Word Processor (文件處理) API
 * ============================================================================ */

/**
 * @brief 文件內容結構
 */
typedef struct word_processor word_processor_t;

/**
 * @brief 建立文件處理器
 * @return word_processor_t* 文件處理器指標
 */
word_processor_t* word_processor_create(void);

/**
 * @brief 載入文件
 * @param filepath 檔案路徑
 * @return word_processor_t* 文件處理器指標
 */
word_processor_t* word_processor_load(const char* filepath);

/**
 * @brief 銷毀文件處理器
 * @param wp 文件處理器指標
 */
void word_processor_destroy(word_processor_t* wp);

/**
 * @brief 顯示文件內容
 * @param wp 文件處理器指標
 */
void word_processor_show(word_processor_t* wp);

/**
 * @brief 取得文件內容
 * @param wp 文件處理器指標
 * @return const char* 文件文字內容
 */
const char* word_processor_get_text(word_processor_t* wp);

/**
 * @brief 設定文件內容
 * @param wp 文件處理器指標
 * @param text 文字內容
 */
void word_processor_set_text(word_processor_t* wp, const char* text);

/**
 * @brief 插入文字
 * @param wp 文件處理器指標
 * @param text 插入文字
 * @param position 插入位置
 */
void word_processor_insert_text(word_processor_t* wp, const char* text, uint32_t position);

/**
 * @brief 刪除文字
 * @param wp 文件處理器指標
 * @param start 起始位置
 * @param length 刪除長度
 */
void word_processor_delete_text(word_processor_t* wp, uint32_t start, uint32_t length);

/**
 * @brief 取得目前游標位置
 * @param wp 文件處理器指標
 * @return uint32_t 游標位置
 */
uint32_t word_processor_get_cursor(word_processor_t* wp);

/**
 * @brief 設定游標位置
 * @param wp 文件處理器指標
 * @param position 游標位置
 */
void word_processor_set_cursor(word_processor_t* wp, uint32_t position);

/**
 * @brief 選取文字範圍
 * @param wp 文件處理器指標
 * @param start 起始位置
 * @param end 結束位置
 */
void word_processor_select_range(word_processor_t* wp, uint32_t start, uint32_t end);

/**
 * @brief 取得選取範圍
 * @param wp 文件處理器指標
 * @param start 輸出起始位置
 * @param end 輸出結束位置
 */
void word_processor_get_selection(word_processor_t* wp, uint32_t* start, uint32_t* end);

/**
 * @brief 取得選取文字
 * @param wp 文件處理器指標
 * @return char* 選取文字
 */
char* word_processor_get_selection_text(word_processor_t* wp);

/**
 * @brief 設定字型樣式
 * @param wp 文件處理器指標
 * @param style 字型樣式
 */
void word_processor_set_font_style(word_processor_t* wp, font_style_t* style);

/**
 * @brief 取得字型樣式
 * @param wp 文件處理器指標
 * @param position 文字位置
 * @return font_style_t* 字型樣式
 */
font_style_t* word_processor_get_font_style(word_processor_t* wp, uint32_t position);

/**
 * @brief 設定段落樣式
 * @param wp 文件處理器指標
 * @param style 段落樣式
 */
void word_processor_set_paragraph_style(word_processor_t* wp, paragraph_style_t* style);

/**
 * @brief 插入圖片
 * @param wp 文件處理器指標
 * @param image 圖片資料
 * @param position 插入位置
 */
void word_processor_insert_image(word_processor_t* wp, image_data_t* image, uint32_t position);

/**
 * @brief 插入表格
 * @param wp 文件處理器指標
 * @param table 表格資料
 * @param position 插入位置
 */
void word_processor_insert_table(word_processor_t* wp, table_data_t* table, uint32_t position);

/**
 * @brief 插入超連結
 * @param wp 文件處理器指標
 * @param link 超連結資料
 * @param position 插入位置
 */
void word_processor_insert_hyperlink(word_processor_t* wp, hyperlink_t* link, uint32_t position);

/**
 * @brief 插入分頁符號
 * @param wp 文件處理器指標
 * @param position 插入位置
 */
void word_processor_insert_page_break(word_processor_t* wp, uint32_t position);

/**
 * @brief 插入頁碼
 * @param wp 文件處理器指標
 * @param position 插入位置
 * @param format 格式
 */
void word_processor_insert_page_number(word_processor_t* wp, uint32_t position, const char* format);

/**
 * @brief 復原
 * @param wp 文件處理器指標
 * @return bool 是否有可復原的動作
 */
bool word_processor_undo(word_processor_t* wp);

/**
 * @brief 重做
 * @param wp 文件處理器指標
 * @return bool 是否有可重做的動作
 */
bool word_processor_redo(word_processor_t* wp);

/**
 * @brief 儲存文件
 * @param wp 文件處理器指標
 * @param filepath 檔案路徑
 * @return bool 儲存結果
 */
bool word_processor_save(word_processor_t* wp, const char* filepath);

/**
 * @brief 匯出為 PDF
 * @param wp 文件處理器指標
 * @param pdf_path PDF 路徑
 * @return bool 匯出結果
 */
bool word_processor_export_pdf(word_processor_t* wp, const char* pdf_path);

/**
 * @brief 尋找文字
 * @param wp 文件處理器指標
 * @param query 搜尋文字
 * @param case_sensitive 是否區分大小寫
 * @param whole_word 是否全字匹配
 * @return int 匹配數量
 */
int word_processor_find(word_processor_t* wp, const char* query,
                        bool case_sensitive, bool whole_word);

/**
 * @brief 取代文字
 * @param wp 文件處理器指標
 * @param find_text 尋找文字
 * @param replace_text 取代文字
 * @param replace_all 是否全部取代
 * @return int 取代數量
 */
int word_processor_replace(word_processor_t* wp, const char* find_text,
                           const char* replace_text, bool replace_all);

/**
 * @brief 設定縮放比例
 * @param wp 文件處理器指標
 * @param zoom 縮放比例
 */
void word_processor_set_zoom(word_processor_t* wp, uint32_t zoom);

/**
 * @brief 取得總頁數
 * @param wp 文件處理器指標
 * @return uint32_t 總頁數
 */
uint32_t word_processor_get_page_count(word_processor_t* wp);

/**
 * @brief 前往指定頁面
 * @param wp 文件處理器指標
 * @param page_num 頁碼
 */
void word_processor_goto_page(word_processor_t* wp, uint32_t page_num);

/* ============================================================================
 * Spreadsheet (試算表) API
 * ============================================================================ */

/**
 * @brief 試算表結構
 */
typedef struct spreadsheet spreadsheet_t;

/**
 * @brief 儲存格範圍結構
 */
typedef struct {
    uint32_t row_start;      /**< 起始列 */
    uint32_t col_start;      /**< 起始欄 */
    uint32_t row_end;        /**< 結束列 */
    uint32_t col_end;        /**< 結束欄 */
} cell_range_t;

/**
 * @brief 圖表類型
 */
typedef enum {
    CHART_NONE = 0,
    CHART_COLUMN,
    CHART_BAR,
    CHART_LINE,
    CHART_PIE,
    CHART_AREA,
    CHART_SCATTER,
    CHART_RADAR,
    CHART_COMBO
} chart_type_t;

/**
 * @brief 圖表結構
 */
typedef struct {
    char title[128];             /**< 標題 */
    char x_axis[64];             /**< X 軸標籤 */
    char y_axis[64];             /**< Y 軸標籤 */
    chart_type_t type;           /**< 圖表類型 */
    cell_range_t data_range;     /**< 資料範圍 */
    cell_range_t label_range;    /**< 標籤範圍 */
    bool show_legend;            /**< 顯示圖例 */
    bool show_grid;              /**< 顯示網格 */
    uint32_t bg_color;           /**< 背景顏色 */
} chart_data_t;

/**
 * @brief 建立試算表
 * @return spreadsheet_t* 試算表指標
 */
spreadsheet_t* spreadsheet_create(void);

/**
 * @brief 載入試算表
 * @param filepath 檔案路徑
 * @return spreadsheet_t* 試算表指標
 */
spreadsheet_t* spreadsheet_load(const char* filepath);

/**
 * @brief 銷毀試算表
 * @param ss 試算表指標
 */
void spreadsheet_destroy(spreadsheet_t* ss);

/**
 * @brief 顯示試算表
 * @param ss 試算表指標
 */
void spreadsheet_show(spreadsheet_t* ss);

/**
 * @brief 取得工作表數量
 * @param ss 試算表指標
 * @return uint32_t 工作表數量
 */
uint32_t spreadsheet_get_sheet_count(spreadsheet_t* ss);

/**
 * @brief 新增工作表
 * @param ss 試算表指標
 * @param name 工作表名稱
 * @return uint32_t 工作表索引
 */
uint32_t spreadsheet_add_sheet(spreadsheet_t* ss, const char* name);

/**
 * @brief 選擇工作表
 * @param ss 試算表指標
 * @param index 工作表索引
 */
void spreadsheet_select_sheet(spreadsheet_t* ss, uint32_t index);

/**
 * @brief 取得目前工作表索引
 * @param ss 試算表指標
 * @return uint32_t 工作表索引
 */
uint32_t spreadsheet_get_current_sheet(spreadsheet_t* ss);

/**
 * @brief 取得工作表名稱
 * @param ss 試算表指標
 * @param index 工作表索引
 * @return const char* 工作表名稱
 */
const char* spreadsheet_get_sheet_name(spreadsheet_t* ss, uint32_t index);

/**
 * @brief 設定工作表名稱
 * @param ss 試算表指標
 * @param index 工作表索引
 * @param name 新名稱
 */
void spreadsheet_set_sheet_name(spreadsheet_t* ss, uint32_t index, const char* name);

/**
 * @brief 取得列數
 * @param ss 試算表指標
 * @return uint32_t 列數
 */
uint32_t spreadsheet_get_row_count(spreadsheet_t* ss);

/**
 * @brief 取得欄數
 * @param ss 試算表指標
 * @return uint32_t 欄數
 */
uint32_t spreadsheet_get_col_count(spreadsheet_t* ss);

/**
 * @brief 設定列數
 * @param ss 試算表指標
 * @param count 列數
 */
void spreadsheet_set_row_count(spreadsheet_t* ss, uint32_t count);

/**
 * @brief 設定欄數
 * @param ss 試算表指標
 * @param count 欄數
 */
void spreadsheet_set_col_count(spreadsheet_t* ss, uint32_t count);

/**
 * @brief 取得儲存格值
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 * @return const char* 儲存格值
 */
const char* spreadsheet_get_cell_value(spreadsheet_t* ss, uint32_t row, uint32_t col);

/**
 * @brief 設定儲存格值
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 * @param value 儲存格值
 */
void spreadsheet_set_cell_value(spreadsheet_t* ss, uint32_t row, uint32_t col, const char* value);

/**
 * @brief 取得儲存格公式
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 * @return const char* 公式
 */
const char* spreadsheet_get_cell_formula(spreadsheet_t* ss, uint32_t row, uint32_t col);

/**
 * @brief 設定儲存格公式
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 * @param formula 公式
 */
void spreadsheet_set_cell_formula(spreadsheet_t* ss, uint32_t row, uint32_t col, const char* formula);

/**
 * @brief 取得儲存格格式
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 * @return cell_format_t* 儲存格格式
 */
cell_format_t* spreadsheet_get_cell_format(spreadsheet_t* ss, uint32_t row, uint32_t col);

/**
 * @brief 設定儲存格格式
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 * @param format 儲存格格式
 */
void spreadsheet_set_cell_format(spreadsheet_t* ss, uint32_t row, uint32_t col, cell_format_t* format);

/**
 * @brief 設定儲存格範圍格式
 * @param ss 試算表指標
 * @param range 儲存格範圍
 * @param format 儲存格格式
 */
void spreadsheet_set_range_format(spreadsheet_t* ss, cell_range_t* range, cell_format_t* format);

/**
 * @brief 合併儲存格
 * @param ss 試算表指標
 * @param range 儲存格範圍
 */
void spreadsheet_merge_cells(spreadsheet_t* ss, cell_range_t* range);

/**
 * @brief 取消合併儲存格
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 */
void spreadsheet_unmerge_cells(spreadsheet_t* ss, uint32_t row, uint32_t col);

/**
 * @brief 插入圖表
 * @param ss 試算表指標
 * @param chart 圖表資料
 * @param row 插入列
 * @param col 插入欄
 */
void spreadsheet_insert_chart(spreadsheet_t* ss, chart_data_t* chart, uint32_t row, uint32_t col);

/**
 * @brief 插入圖片
 * @param ss 試算表指標
 * @param image 圖片資料
 * @param row 插入列
 * @param col 插入欄
 */
void spreadsheet_insert_image(spreadsheet_t* ss, image_data_t* image, uint32_t row, uint32_t col);

/**
 * @brief 插入表格
 * @param ss 試算表指標
 * @param table 表格資料
 * @param row 插入列
 * @param col 插入欄
 */
void spreadsheet_insert_table(spreadsheet_t* ss, table_data_t* table, uint32_t row, uint32_t col);

/**
 * @brief 凍結窗格
 * @param ss 試算表指標
 * @param row 凍結列數
 * @param col 凍結欄數
 */
void spreadsheet_freeze_panes(spreadsheet_t* ss, uint32_t row, uint32_t col);

/**
 * @brief 取消凍結窗格
 * @param ss 試算表指標
 */
void spreadsheet_unfreeze_panes(spreadsheet_t* ss);

/**
 * @brief 隱藏欄
 * @param ss 試算表指標
 * @param col 欄索引
 */
void spreadsheet_hide_column(spreadsheet_t* ss, uint32_t col);

/**
 * @brief 隱藏列
 * @param ss 試算表指標
 * @param row 列索引
 */
void spreadsheet_hide_row(spreadsheet_t* ss, uint32_t row);

/**
 * @brief 顯示欄
 * @param ss 試算表指標
 * @param col 欄索引
 */
void spreadsheet_show_column(spreadsheet_t* ss, uint32_t col);

/**
 * @brief 顯示列
 * @param ss 試算表指標
 * @param row 列索引
 */
void spreadsheet_show_row(spreadsheet_t* ss, uint32_t row);

/**
 * @brief 設定欄寬
 * @param ss 試算表指標
 * @param col 欄索引
 * @param width 寬度
 */
void spreadsheet_set_col_width(spreadsheet_t* ss, uint32_t col, float width);

/**
 * @brief 設定列高
 * @param ss 試算表指標
 * @param row 列索引
 * @param height 高度
 */
void spreadsheet_set_row_height(spreadsheet_t* ss, uint32_t row, float height);

/**
 * @brief 取得選取範圍
 * @param ss 試算表指標
 * @return cell_range_t* 選取範圍
 */
cell_range_t* spreadsheet_get_selection(spreadsheet_t* ss);

/**
 * @brief 設定選取範圍
 * @param ss 試算表指標
 * @param range 選取範圍
 */
void spreadsheet_set_selection(spreadsheet_t* ss, cell_range_t* range);

/**
 * @brief 取得目前儲存格
 * @param ss 試算表指標
 * @param row 輸出列索引
 * @param col 輸出欄索引
 */
void spreadsheet_get_current_cell(spreadsheet_t* ss, uint32_t* row, uint32_t* col);

/**
 * @brief 設定目前儲存格
 * @param ss 試算表指標
 * @param row 列索引
 * @param col 欄索引
 */
void spreadsheet_set_current_cell(spreadsheet_t* ss, uint32_t row, uint32_t col);

/**
 * @brief 排序範圍
 * @param ss 試算表指標
 * @param range 排序範圍
 * @param sort_col 排序欄
 * @param ascending 是否升序
 */
void spreadsheet_sort_range(spreadsheet_t* ss, cell_range_t* range,
                            uint32_t sort_col, bool ascending);

/**
 * @brief 自動篩選
 * @param ss 試算表指標
 * @param range 篩選範圍
 */
void spreadsheet_auto_filter(spreadsheet_t* ss, cell_range_t* range);

/**
 * @brief 移除篩選
 * @param ss 試算表指標
 */
void spreadsheet_remove_filter(spreadsheet_t* ss);

/**
 * @brief 計算公式
 * @param ss 試算表指標
 * @return bool 計算結果
 */
bool spreadsheet_calculate(spreadsheet_t* ss);

/**
 * @brief 儲存試算表
 * @param ss 試算表指標
 * @param filepath 檔案路徑
 * @return bool 儲存結果
 */
bool spreadsheet_save(spreadsheet_t* ss, const char* filepath);

/**
 * @brief 匯出為 PDF
 * @param ss 試算表指標
 * @param pdf_path PDF 路徑
 * @return bool 匯出結果
 */
bool spreadsheet_export_pdf(spreadsheet_t* ss, const char* pdf_path);

/**
 * @brief 設定縮放比例
 * @param ss 試算表指標
 * @param zoom 縮放比例
 */
void spreadsheet_set_zoom(spreadsheet_t* ss, uint32_t zoom);

/* ============================================================================
 * Presentation (簡報) API
 * ============================================================================ */

/**
 * @brief 簡報結構
 */
typedef struct presentation presentation_t;

/**
 * @brief 投影片佈局類型
 */
typedef enum {
    LAYOUT_TITLE = 0,
    LAYOUT_TITLE_CONTENT,
    LAYOUT_TWO_COLUMNS,
    LAYOUT_TITLE_ONLY,
    LAYOUT_BLANK,
    LAYOUT_TITLE_IMAGE,
    LAYOUT_IMAGE_TITLE,
    LAYOUT_TITLE_TABLE,
    LAYOUT_TITLE_CHART,
    LAYOUT_TITLE_VIDEO
} slide_layout_t;

/**
 * @brief 投影片結構
 */
typedef struct {
    uint32_t slide_num;          /**< 投影片編號 */
    char title[256];             /**< 標題 */
    char notes[4096];            /**< 備註 */
    uint32_t background_color;   /**< 背景顏色 */
    image_data_t* background_image;/**< 背景圖片 */
    slide_layout_t layout;       /**< 佈局類型 */
    table_data_t* table;         /**< 表格 */
    chart_data_t* chart;         /**< 圖表 */
    image_data_t* image;         /**< 圖片 */
    char** bullet_items;         /**< 項目符號列表 */
    uint32_t bullet_count;       /**< 項目數量 */
    hyperlink_t** hyperlinks;    /**< 超連結 */
    uint32_t hyperlink_count;    /**< 超連結數量 */
    bool hidden;                 /**< 是否隱藏 */
    uint32_t transition;         /**< 轉場效果 */
    uint32_t duration;           /**< 持續時間 */
} slide_data_t;

/**
 * @brief 建立簡報
 * @return presentation_t* 簡報指標
 */
presentation_t* presentation_create(void);

/**
 * @brief 載入簡報
 * @param filepath 檔案路徑
 * @return presentation_t* 簡報指標
 */
presentation_t* presentation_load(const char* filepath);

/**
 * @brief 銷毀簡報
 * @param pres 簡報指標
 */
void presentation_destroy(presentation_t* pres);

/**
 * @brief 顯示簡報
 * @param pres 簡報指標
 */
void presentation_show(presentation_t* pres);

/**
 * @brief 新增投影片
 * @param pres 簡報指標
 * @param layout 佈局類型
 * @return uint32_t 投影片索引
 */
uint32_t presentation_add_slide(presentation_t* pres, slide_layout_t layout);

/**
 * @brief 插入投影片
 * @param pres 簡報指標
 * @param index 插入位置
 * @param layout 佈局類型
 * @return uint32_t 投影片索引
 */
uint32_t presentation_insert_slide(presentation_t* pres, uint32_t index, slide_layout_t layout);

/**
 * @brief 刪除投影片
 * @param pres 簡報指標
 * @param index 投影片索引
 */
void presentation_delete_slide(presentation_t* pres, uint32_t index);

/**
 * @brief 複製投影片
 * @param pres 簡報指標
 * @param index 投影片索引
 * @return uint32_t 新投影片索引
 */
uint32_t presentation_duplicate_slide(presentation_t* pres, uint32_t index);

/**
 * @brief 取得投影片數量
 * @param pres 簡報指標
 * @return uint32_t 投影片數量
 */
uint32_t presentation_get_slide_count(presentation_t* pres);

/**
 * @brief 取得投影片資料
 * @param pres 簡報指標
 * @param index 投影片索引
 * @return slide_data_t* 投影片資料
 */
slide_data_t* presentation_get_slide(presentation_t* pres, uint32_t index);

/**
 * @brief 設定投影片標題
 * @param pres 簡報指標
 * @param index 投影片索引
 * @param title 標題
 */
void presentation_set_slide_title(presentation_t* pres, uint32_t index, const char* title);

/**
 * @brief 取得投影片標題
 * @param pres 簡報指標
 * @param index 投影片索引
 * @return const char* 標題
 */
const char* presentation_get_slide_title(presentation_t* pres, uint32_t index);

/**
 * @brief 設定投影片背景
 * @param pres 簡報指標
 * @param index 投影片索引
 * @param color 背景顏色
 */
void presentation_set_slide_background(presentation_t* pres, uint32_t index, uint32_t color);

/**
 * @brief 設定投影片背景圖片
 * @param pres 簡報指標
 * @param index 投影片索引
 * @param image 背景圖片
 */
void presentation_set_slide_background_image(presentation_t* pres, uint32_t index, image_data_t* image);

/**
 * @brief 設定投影片備註
 * @param pres 簡報指標
 * @param index 投影片索引
 * @param notes 備註內容
 */
void presentation_set_slide_notes(presentation_t* pres, uint32_t index, const char* notes);

/**
 * @brief 取得投影片備註
 * @param pres 簡報指標
 * @param index 投影片索引
 * @return const char* 備註內容
 */
const char* presentation_get_slide_notes(presentation_t* pres, uint32_t index);

/**
 * @brief 隱藏投影片
 * @param pres 簡報指標
 * @param index 投影片索引
 * @param hidden 是否隱藏
 */
void presentation_hide_slide(presentation_t* pres, uint32_t index, bool hidden);

/**
 * @brief 前往下一張投影片
 * @param pres 簡報指標
 */
void presentation_next_slide(presentation_t* pres);

/**
 * @brief 前往上一張投影片
 * @param pres 簡報指標
 */
void presentation_prev_slide(presentation_t* pres);

/**
 * @brief 前往指定投影片
 * @param pres 簡報指標
 * @param index 投影片索引
 */
void presentation_goto_slide(presentation_t* pres, uint32_t index);

/**
 * @brief 取得目前投影片
 * @param pres 簡報指標
 * @return uint32_t 目前投影片索引
 */
uint32_t presentation_get_current_slide(presentation_t* pres);

/**
 * @brief 設定投影片轉場
 * @param pres 簡報指標
 * @param index 投影片索引
 * @param transition 轉場效果
 */
void presentation_set_slide_transition(presentation_t* pres, uint32_t index, uint32_t transition);

/**
 * @brief 插入圖片到投影片
 * @param pres 簡報指標
 * @param slide_index 投影片索引
 * @param image 圖片資料
 * @param x X 位置
 * @param y Y 位置
 * @param width 寬度
 * @param height 高度
 */
void presentation_insert_image(presentation_t* pres, uint32_t slide_index,
                                image_data_t* image, float x, float y,
                                float width, float height);

/**
 * @brief 插入文字方塊到投影片
 * @param pres 簡報指標
 * @param slide_index 投影片索引
 * @param text 文字內容
 * @param x X 位置
 * @param y Y 位置
 * @param width 寬度
 * @param height 高度
 * @param style 字型樣式
 */
void presentation_insert_textbox(presentation_t* pres, uint32_t slide_index,
                                  const char* text, float x, float y,
                                  float width, float height, font_style_t* style);

/**
 * @brief 插入圖表到投影片
 * @param pres 簡報指標
 * @param slide_index 投影片索引
 * @param chart 圖表資料
 * @param x X 位置
 * @param y Y 位置
 * @param width 寬度
 * @param height 高度
 */
void presentation_insert_chart(presentation_t* pres, uint32_t slide_index,
                                chart_data_t* chart, float x, float y,
                                float width, float height);

/**
 * @brief 插入表格到投影片
 * @param pres 簡報指標
 * @param slide_index 投影片索引
 * @param table 表格資料
 * @param x X 位置
 * @param y Y 位置
 * @param width 寬度
 * @param height 高度
 */
void presentation_insert_table(presentation_t* pres, uint32_t slide_index,
                                table_data_t* table, float x, float y,
                                float width, float height);

/**
 * @brief 插入項目符號
 * @param pres 簡報指標
 * @param slide_index 投影片索引
 * @param items 項目陣列
 * @param count 項目數量
 */
void presentation_insert_bullets(presentation_t* pres, uint32_t slide_index,
                                  char** items, uint32_t count);

/**
 * @brief 插入超連結
 * @param pres 簡報指標
 * @param slide_index 投影片索引
 * @param link 超連結資料
 */
void presentation_insert_hyperlink(presentation_t* pres, uint32_t slide_index, hyperlink_t* link);

/**
 * @brief 開始投影片放映
 * @param pres 簡報指標
 */
void presentation_start_slideshow(presentation_t* pres);

/**
 * @brief 結束投影片放映
 * @param pres 簡報指標
 */
void presentation_end_slideshow(presentation_t* pres);

/**
 * @brief 切換到全螢幕放映
 * @param pres 簡報指標
 */
void presentation_fullscreen(presentation_t* pres);

/**
 * @brief 儲存簡報
 * @param pres 簡報指標
 * @param filepath 檔案路徑
 * @return bool 儲存結果
 */
bool presentation_save(presentation_t* pres, const char* filepath);

/**
 * @brief 匯出為 PDF
 * @param pres 簡報指標
 * @param pdf_path PDF 路徑
 * @return bool 匯出結果
 */
bool presentation_export_pdf(presentation_t* pres, const char* pdf_path);

/**
 * @brief 匯出為圖片
 * @param pres 簡報指標
 * @param path 輸出路徑
 * @param format 圖片格式
 * @return bool 匯出結果
 */
bool presentation_export_images(presentation_t* pres, const char* path, uint32_t format);

/**
 * @brief 設定縮放比例
 * @param pres 簡報指標
 * @param zoom 縮放比例
 */
void presentation_set_zoom(presentation_t* pres, uint32_t zoom);

/**
 * @brief 重新排序投影片
 * @param pres 簡報指標
 * @param from_index 來源索引
 * @param to_index 目標索引
 */
void presentation_reorder_slide(presentation_t* pres, uint32_t from_index, uint32_t to_index);

/* ============================================================================
 * Office 核心 API
 * ============================================================================ */

/**
 * @brief 建立 Office 應用程式
 * @return void* Office 上下文指標
 */
void* office_create(void);

/**
 * @brief 執行 Office 應用程式
 * @param ctx Office 上下文指標
 */
void office_run(void* ctx);

/**
 * @brief 從命令列開啟
 * @param argc 參數數量
 * @param argv 參數陣列
 * @return int 執行結果
 */
int office_from_commandline(int argc, char** argv);

/**
 * @brief 取得 Office 版本
 * @return const char* 版本字串
 */
const char* office_get_version(void);

/**
 * @brief 取得 Office 名稱
 * @return const char* 名稱字串
 */
const char* office_get_name(void);

/**
 * @brief 取得預設配置
 * @return office_config_t 預設配置
 */
office_config_t office_get_default_config(void);

/**
 * @brief 顯示關於對話框
 */
void office_show_about(void);

/**
 * @brief 顯示說明
 */
void office_show_help(void);

#endif /* OFFICE_H */
