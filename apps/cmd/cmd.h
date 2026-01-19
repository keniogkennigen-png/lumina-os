/**
 * @file cmd.h
 * @brief Command Line Interface 標頭檔
 *
 * 此檔案定義原生命令列介面的公共介面，
 * 提供類似 Windows CMD 的指令執行環境。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef CMD_H
#define CMD_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/**
 * @brief CMD 應用程式結構
 */
typedef struct cmd_context cmd_context_t;

/* ============================================================================
 * 核心 API 函式
 * ============================================================================ */

/**
 * @brief 建立 CMD 應用程式
 * @return cmd_context_t* CMD 上下文指標
 */
cmd_context_t* cmd_create(void);

/**
 * @brief 銷毀 CMD 應用程式
 * @param ctx CMD 上下文指標
 */
void cmd_destroy(cmd_context_t* ctx);

/**
 * @brief 執行 CMD 主迴圈
 * @param ctx CMD 上下文指標
 */
void cmd_run(cmd_context_t* ctx);

/**
 * @brief 快速啟動 CMD
 */
void cmd_quick_start(void);

/**
 * @brief 執行單一指令
 * @param ctx CMD 上下文指標
 * @param command 指令字串
 * @return int 執行結果
 */
int cmd_execute_command(cmd_context_t* ctx, const char* command);

/**
 * @brief 從腳本執行指令
 * @param ctx CMD 上下文指標
 * @param script_path 腳本路徑
 * @return int 執行結果
 */
int cmd_execute_script(cmd_context_t* ctx, const char* script_path);

/**
 * @brief 取得最後離開碼
 * @param ctx CMD 上下文指標
 * @return int 離開碼
 */
int cmd_get_exit_code(cmd_context_t* ctx);

/**
 * @brief 設定離開碼
 * @param ctx CMD 上下文指標
 * @param code 離開碼
 */
void cmd_set_exit_code(cmd_context_t* ctx, int code);

/**
 * @brief 設定提示字串
 * @param ctx CMD 上下文指標
 * @param prompt 提示字串
 */
void cmd_set_prompt(cmd_context_t* ctx, const char* prompt);

/**
 * @brief 啟用/停用回顯
 * @param ctx CMD 上下文指標
 * @param enabled 是否啟用
 */
void cmd_set_echo(cmd_context_t* ctx, bool enabled);

/**
 * @brief 清除畫面
 * @param ctx CMD 上下文指標
 */
void cmd_clear_screen(cmd_context_t* ctx);

/**
 * @brief 取得指令歷史數量
 * @param ctx CMD 上下文指標
 * @return int 歷史數量
 */
int cmd_get_history_count(cmd_context_t* ctx);

/**
 * @brief 取得指令歷史
 * @param ctx CMD 上下文指標
 * @param index 歷史索引
 * @return const char* 指令字串
 */
const char* cmd_get_history(cmd_context_t* ctx, int index);

/**
 * @brief 清除指令歷史
 * @param ctx CMD 上下文指標
 */
void cmd_clear_history(cmd_context_t* ctx);

/**
 * @brief 新增環境變數
 * @param ctx CMD 上下文指標
 * @param name 變數名稱
 * @param value 變數值
 * @return bool 執行結果
 */
bool cmd_set_variable(cmd_context_t* ctx, const char* name, const char* value);

/**
 * @brief 取得環境變數
 * @param ctx CMD 上下文指標
 * @param name 變數名稱
 * @return const char* 變數值
 */
const char* cmd_get_variable(cmd_context_t* ctx, const char* name);

/**
 * @brief 移除環境變數
 * @param ctx CMD 上下文指標
 * @param name 變數名稱
 * @return bool 執行結果
 */
bool cmd_unset_variable(cmd_context_t* ctx, const char* name);

/**
 * @brief 取得所有環境變數
 * @param ctx CMD 上下文指標
 * @param names 輸出變數名稱陣列
 * @param values 輸出變數值陣列
 * @param max_count 最大數量
 * @return int 實際數量
 */
int cmd_get_all_variables(cmd_context_t* ctx, char** names, char** values, int max_count);

/**
 * @brief 變更目前目錄
 * @param ctx CMD 上下文指標
 * @param path 目錄路徑
 * @return bool 執行結果
 */
bool cmd_change_directory(cmd_context_t* ctx, const char* path);

/**
 * @brief 取得目前目錄
 * @param ctx CMD 上下文指標
 * @return const char* 目錄路徑
 */
const char* cmd_get_current_directory(cmd_context_t* ctx);

/**
 * @brief 輸出文字到終端機
 * @param ctx CMD 上下文指標
 * @param format 格式字串
 * @param ... 可變參數
 */
void cmd_print(cmd_context_t* ctx, const char* format, ...);

/**
 * @brief 輸出錯誤到終端機
 * @param ctx CMD 上下文指標
 * @param format 格式字串
 * @param ... 可變參數
 */
void cmd_print_error(cmd_context_t* ctx, const char* format, ...);

/**
 * @brief 設定字型
 * @param ctx CMD 上下文指標
 * @param font_name 字型名稱
 * @param font_size 字型大小
 */
void cmd_set_font(cmd_context_t* ctx, const char* font_name, uint32_t font_size);

/**
 * @brief 設定文字顏色
 * @param ctx CMD 上下文指標
 * @param color 顏色值
 */
void cmd_set_text_color(cmd_context_t* ctx, uint32_t color);

/**
 * @brief 設定背景顏色
 * @param ctx CMD 上下文指標
 * @param color 顏色值
 */
void cmd_set_background_color(cmd_context_t* ctx, uint32_t color);

/**
 * @brief 暫停執行
 * @param ctx CMD 上下文指標
 * @param message 提示訊息
 */
void cmd_pause(cmd_context_t* ctx, const char* message);

/**
 * @brief 等待使用者輸入
 * @param ctx CMD 上下文指標
 * @param prompt 提示字串
 * @param buffer 輸出緩衝區
 * @param buffer_size 緩衝區大小
 * @return bool 是否有輸入
 */
bool cmd_input(cmd_context_t* ctx, const char* prompt, char* buffer, size_t buffer_size);

/**
 * @brief 取得 CMD 版本
 * @return const char* 版本字串
 */
const char* cmd_get_version(void);

/**
 * @brief 取得 CMD 名稱
 * @return const char* 名稱字串
 */
const char* cmd_get_name(void);

#endif /* CMD_H */
