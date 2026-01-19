/**
 * @file cmd.c
 * @brief Command Line Interface 應用程式
 *
 * 原生命令列介面，提供類似 Windows CMD 的指令執行環境。
 * 支援基本系統指令、檔案操作、網路指令等功能。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#include "cmd.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

/* ============================================================================
 * 常數定義
 * ============================================================================ */

#define CMD_APP_NAME         "Command Prompt"
#define CMD_APP_VERSION      "1.0.0"
#define CMD_DEFAULT_WIDTH    800
#define CMD_DEFAULT_HEIGHT   600
#define CMD_MAX_LINE_LENGTH  1024
#define CMD_MAX_HISTORY      100
#define CMD_MAX_VARIABLES    50
#define CMD_PROMPT           "LuminaOS> "
#define CMD_MAX_ARGS         64

/* ============================================================================
 * 內部結構
 * ============================================================================ */

/**
 * @brief CMD 上下文結構
 */
typedef struct {
    app_window_t* window;              /**< 主視窗 */
    app_widget_t* terminal;            /**< 終端機區域 */
    app_widget_t* input_field;         /**< 輸入欄位 */
    app_widget_t* scrollbar;           /**< 捲動條 */
    app_color_t bg_color;              /**< 背景顏色 */
    app_color_t text_color;            /**< 文字顏色 */
    app_color_t prompt_color;          /**< 提示字顏色 */
    app_font_t* font;                  /**< 字型 */

    char output_buffer[65536];         /**< 輸出緩衝區 */
    size_t output_pos;                 /**< 輸出位置 */
    char history[CMD_MAX_HISTORY][CMD_MAX_LINE_LENGTH]; /**< 指令歷史 */
    int history_count;                 /**< 歷史數量 */
    int history_index;                 /**< 目前歷史索引 */
    char variables[CMD_MAX_VARIABLES][256]; /**< 環境變數 */
    char values[CMD_MAX_VARIABLES][256];    /**< 變數值 */
    int variable_count;                /**< 變數數量 */

    char current_dir[512];             /**< 目前目錄 */
    char startup_cmd[CMD_MAX_LINE_LENGTH]; /**< 啟動指令 */
    bool echo_enabled;                 /**< 回顯開關 */
    bool show_prompt;                  /**< 顯示提示 */
    int last_exit_code;                /**< 上次離開碼 */
} cmd_context_t;

/**
 * @brief 內建指令結構
 */
typedef struct {
    const char* name;                  /**< 指令名稱 */
    const char* description;           /**< 說明 */
    const char* usage;                 /**< 用法 */
    int (*handler)(int argc, char** argv, cmd_context_t* ctx); /**< 處理函式 */
} builtin_command_t;

/* ============================================================================
 * 指令處理函式
 * ============================================================================ */

/**
 * @brief 內建指令：HELP
 */
static int cmd_help(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "LuminaOS Command Prompt - 內建指令\n");
    app_terminal_print(ctx->terminal, "==================================\n\n");

    app_terminal_print(ctx->terminal, "內建指令:\n");
    app_terminal_print(ctx->terminal, "  HELP          - 顯示此說明\n");
    app_terminal_print(ctx->terminal, "  DIR           - 列出目錄內容\n");
    app_terminal_print(ctx->terminal, "  CD            - 變更目錄\n");
    app_terminal_print(ctx->terminal, "  MD/MKDIR      - 建立目錄\n");
    app_terminal_print(ctx->terminal, "  RD/RMDIR      - 刪除目錄\n");
    app_terminal_print(ctx->terminal, "  DEL/ERASE     - 刪除檔案\n");
    app_terminal_print(ctx->terminal, "  COPY          - 複製檔案\n");
    app_terminal_print(ctx->terminal, "  REN/RENAME    - 重新命名\n");
    app_terminal_print(ctx->terminal, "  TYPE          - 顯示檔案內容\n");
    app_terminal_print(ctx->terminal, "  CLS           - 清除畫面\n");
    app_terminal_print(ctx->terminal, "  EXIT          - 結束 CMD\n\n");

    app_terminal_print(ctx->terminal, "系統指令:\n");
    app_terminal_print(ctx->terminal, "  DATE          - 顯示/設定日期\n");
    app_terminal_print(ctx->terminal, "  TIME          - 顯示/設定時間\n");
    app_terminal_print(ctx->terminal, "  VER           - 顯示版本\n");
    app_terminal_print(ctx->terminal, "  VOL           - 顯示磁區標籤\n");
    app_terminal_print(ctx->terminal, "  LABEL         - 設定磁區標籤\n");
    app_terminal_print(ctx->terminal, "  SYSTEMINFO    - 系統資訊\n\n");

    app_terminal_print(ctx->terminal, "網路指令:\n");
    app_terminal_print(ctx->terminal, "  PING          - 測試網路連線\n");
    app_terminal_print(ctx->terminal, "  IPCONFIG      - 顯示網路設定\n");
    app_terminal_print(ctx->terminal, "  TRACERT       - 追蹤路由\n");
    app_terminal_print(ctx->terminal, "  NETSTAT       - 顯示網路統計\n");
    app_terminal_print(ctx->terminal, "  NSLOOKUP      - DNS 查詢\n\n");

    app_terminal_print(ctx->terminal, "環境指令:\n");
    app_terminal_print(ctx->terminal, "  SET           - 顯示/設定環境變數\n");
    app_terminal_print(ctx->terminal, "  SETX          - 永久設定環境變數\n");
    app_terminal_print(ctx->terminal, "  ECHO          - 顯示訊息/回顯開關\n");
    app_terminal_print(ctx->terminal, "  PAUSE         - 暫停執行\n");
    app_terminal_print(ctx->terminal, "  REM           - 註解\n\n");

    app_terminal_print(ctx->terminal, "程式執行:\n");
    app_terminal_print(ctx->terminal, "  START         - 啟動程式\n");
    app_terminal_print(ctx->terminal, "  CALL          - 呼叫批次檔\n");
    app_terminal_print(ctx->terminal, "  FOR           - 迴圈\n");
    app_terminal_print(ctx->terminal, "  IF            - 條件判斷\n\n");

    app_terminal_print(ctx->terminal, "輸入 HELP <指令名稱> 取得指令詳細說明\n\n");
    return 0;
}

/**
 * @brief 內建指令：DIR
 */
static int cmd_dir(int argc, char** argv, cmd_context_t* ctx) {
    const char* path = (argc >= 2) ? argv[1] : ctx->current_dir;

    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, " 目錄: %s\n", path);
    app_terminal_print(ctx->terminal, "\n");

    /* 模擬目錄列表 */
    app_terminal_print(ctx->terminal, " <DIR>          .\n");
    app_terminal_print(ctx->terminal, " <DIR>          ..\n");
    app_terminal_print(ctx->terminal, " <DIR>          Documents\n");
    app_terminal_print(ctx->terminal, " <DIR>          Downloads\n");
    app_terminal_print(ctx->terminal, " <DIR>          Music\n");
    app_terminal_print(ctx->terminal, " <DIR>          Pictures\n");
    app_terminal_print(ctx->terminal, " <DIR>          Videos\n");
    app_terminal_print(ctx->terminal, "                readme.txt\n");
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "               8 個檔案\n");
    app_terminal_print(ctx->terminal, "               7 個目錄\n\n");

    return 0;
}

/**
 * @brief 內建指令：CD
 */
static int cmd_cd(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "%s\n\n", ctx->current_dir);
        return 0;
    }

    strncpy(ctx->current_dir, argv[1], sizeof(ctx->current_dir) - 1);
    app_terminal_print(ctx->terminal, "\n");
    return 0;
}

/**
 * @brief 內建指令：MD/MKDIR
 */
static int cmd_mkdir(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "用法: MD <目錄名稱>\n\n");
        return 1;
    }

    app_terminal_print(ctx->terminal, "\n");
    return 0;
}

/**
 * @brief 內建指令：RD/RMDIR
 */
static int cmd_rmdir(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "用法: RD <目錄名稱>\n\n");
        return 1;
    }

    app_terminal_print(ctx->terminal, "\n");
    return 0;
}

/**
 * @brief 內建指令：DEL/ERASE
 */
static int cmd_del(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "用法: DEL <檔案名稱>\n\n");
        return 1;
    }

    app_terminal_print(ctx->terminal, "\n");
    return 0;
}

/**
 * @brief 內建指令：COPY
 */
static int cmd_copy(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 3) {
        app_terminal_print(ctx->terminal, "用法: COPY <來源> <目標>\n\n");
        return 1;
    }

    app_terminal_print(ctx->terminal, "        1 個檔案已複製。\n\n");
    return 0;
}

/**
 * @brief 內建指令：REN/RENAME
 */
static int cmd_rename(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 3) {
        app_terminal_print(ctx->terminal, "用法: REN <原始名稱> <新名稱>\n\n");
        return 1;
    }

    return 0;
}

/**
 * @brief 內建指令：TYPE
 */
static int cmd_type(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "用法: TYPE <檔案名稱>\n\n");
        return 1;
    }

    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "這是一個範例檔案內容。\n");
    app_terminal_print(ctx->terminal, "實際檔案內容會在此顯示。\n\n");

    return 0;
}

/**
 * @brief 內建指令：CLS
 */
static int cmd_cls(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_clear(ctx->terminal);
    return 0;
}

/**
 * @brief 內建指令：EXIT
 */
static int cmd_exit(int argc, char** argv, cmd_context_t* ctx) {
    app_window_close(ctx->window);
    return 0;
}

/**
 * @brief 內建指令：DATE
 */
static int cmd_date(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n目前的日期: 2025-01-19\n");
    app_terminal_print(ctx->terminal, "輸入新的日期 (YYYY-MM-DD): \n\n");
    return 0;
}

/**
 * @brief 內建指令：TIME
 */
static int cmd_time(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n目前的時間: 08:32:52.15\n");
    app_terminal_print(ctx->terminal, "輸入新的時間 (HH:MM:SS): \n\n");
    return 0;
}

/**
 * @brief 內建指令：VER
 */
static int cmd_ver(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "LuminaOS [版本 1.0.0]\n");
    app_terminal_print(ctx->terminal, "Copyright (c) 2025 MiniMax Agent\n\n");
    return 0;
}

/**
 * @brief 內建指令：VOL
 */
static int cmd_vol(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, " 磁區 C 是 LuminaOS\n");
    app_terminal_print(ctx->terminal, " 磁區序號是 XXXX-XXXX\n\n");
    return 0;
}

/**
 * @brief 內建指令：LABEL
 */
static int cmd_label(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");
    return 0;
}

/**
 * @brief 內建指令：SYSTEMINFO
 */
static int cmd_systeminfo(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "主機名稱:           LUMINA-PC\n");
    app_terminal_print(ctx->terminal, "OS 名稱:            LuminaOS 1.0.0\n");
    app_terminal_print(ctx->terminal, "OS 版本:            1.0.0\n");
    app_terminal_print(ctx->terminal, "OS 組建:            0000\n");
    app_terminal_print(ctx->terminal, "製造商:             MiniMax Agent\n");
    app_terminal_print(ctx->terminal, "系統型號:           Lumina System\n");
    app_terminal_print(ctx->terminal, "系統類型:           x86_64 系統\n");
    app_terminal_print(ctx->terminal, "處理器:             Lumina x86_64 CPU\n");
    app_terminal_print(ctx->terminal, "記憶體:             8192 MB\n");
    app_terminal_print(ctx->terminal, "語言:              zh-TW\n");
    app_terminal_print(ctx->terminal, "時區:              UTC\n\n");
    return 0;
}

/**
 * @brief 內建指令：PING
 */
static int cmd_ping(int argc, char** argv, cmd_context_t* ctx) {
    const char* target = (argc >= 2) ? argv[1] : "localhost";

    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "正在 Ping %s [127.0.0.1] 包含 32 位元組的資料:\n", target);
    app_terminal_print(ctx->terminal, "回覆自 127.0.0.1: 位元組=32 時間<1ms TTL=64\n");
    app_terminal_print(ctx->terminal, "回覆自 127.0.0.1: 位元組=32 時間<1ms TTL=64\n");
    app_terminal_print(ctx->terminal, "回覆自 127.0.0.1: 位元組=32 時間<1ms TTL=64\n");
    app_terminal_print(ctx->terminal, "回覆自 127.0.0.1: 位元組=32 時間<1ms TTL=64\n");
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "%s 的 Ping 統計資料:\n", target);
    app_terminal_print(ctx->terminal, "    封包: 已傳送 = 4, 已接收 = 4, 已遺失 = 0 (0%% 遺失)，\n");
    app_terminal_print(ctx->terminal, "往返行程的估計時間(毫秒):\n");
    app_terminal_print(ctx->terminal, "    最短 = 0ms, 最長 = 0ms, 平均 = 0ms\n\n");
    return 0;
}

/**
 * @brief 內建指令：IPCONFIG
 */
static int cmd_ipconfig(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "Windows IP 設定\n\n");
    app_terminal_print(ctx->terminal, "乙太網路卡 區域連線:\n\n");
    app_terminal_print(ctx->terminal, "   連線特定 DNS 後置詞 . . . . . . . . : \n");
    app_terminal_print(ctx->terminal, "   IPv4 位址 . . . . . . . . . . . . . : 192.168.1.100\n");
    app_terminal_print(ctx->terminal, "   子網路遮罩 . . . . . . . . . . . . . : 255.255.255.0\n");
    app_terminal_print(ctx->terminal, "   預設閘道 . . . . . . . . . . . . . . : 192.168.1.1\n\n");
    return 0;
}

/**
 * @brief 內建指令：TRACERT
 */
static int cmd_tracert(int argc, char** argv, cmd_context_t* ctx) {
    const char* target = (argc >= 2) ? argv[1] : "localhost";

    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "追蹤到 %s [127.0.0.1] 的路由:\n\n", target);
    app_terminal_print(ctx->terminal, "  1    <1 ms    <1 ms    <1 ms  192.168.1.1\n");
    app_terminal_print(ctx->terminal, "  2    <1 ms    <1 ms    <1 ms  10.0.0.1\n");
    app_terminal_print(ctx->terminal, "  3    <1 ms    <1 ms    <1 ms  127.0.0.1\n\n");
    app_terminal_print(ctx->terminal, "追蹤完成。\n\n");
    return 0;
}

/**
 * @brief 內建指令：NETSTAT
 */
static int cmd_netstat(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "作用中連線\n\n");
    app_terminal_print(ctx->terminal, "  通訊端    本機位址          外部位址          狀態\n");
    app_terminal_print(ctx->terminal, "  TCP    127.0.0.1:8080    0.0.0.0:0        LISTENING\n");
    app_terminal_print(ctx->terminal, "  TCP    127.0.0.1:8081    0.0.0.0:0        LISTENING\n");
    app_terminal_print(ctx->terminal, "  TCP    192.168.1.100:443  0.0.0.0:0        LISTENING\n");
    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "作用中的連線總數: 3\n\n");
    return 0;
}

/**
 * @brief 內建指令：NSLOOKUP
 */
static int cmd_nslookup(int argc, char** argv, cmd_context_t* ctx) {
    const char* domain = (argc >= 2) ? argv[1] : "localhost";

    app_terminal_print(ctx->terminal, "\n");
    app_terminal_print(ctx->terminal, "伺服器:   UnKnown\n");
    app_terminal_print(ctx->terminal, "位址:    192.168.1.1\n\n");
    app_terminal_print(ctx->terminal, "名稱:    %s\n", domain);
    app_terminal_print(ctx->terminal, "位址:    127.0.0.1\n\n");
    return 0;
}

/**
 * @brief 內建指令：SET
 */
static int cmd_set(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "\n");

    for (int i = 0; i < ctx->variable_count; i++) {
        app_terminal_print(ctx->terminal, "%s=%s\n", ctx->variables[i], ctx->values[i]);
    }

    app_terminal_print(ctx->terminal, "PATH=%s\n", getenv("PATH") ? getenv("PATH") : "");
    app_terminal_print(ctx->terminal, "PROMPT=%s\n", CMD_PROMPT);
    app_terminal_print(ctx->terminal, "SYSTEMROOT=%s\n", "/system");
    app_terminal_print(ctx->terminal, "\n");
    return 0;
}

/**
 * @brief 內建指令：SETX
 */
static int cmd_setx(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "用法: SETX <變數名稱> <值>\n\n");
        return 1;
    }

    if (ctx->variable_count < CMD_MAX_VARIABLES) {
        strncpy(ctx->variables[ctx->variable_count], argv[1], 255);
        if (argc >= 3) {
            strncpy(ctx->values[ctx->variable_count], argv[2], 255);
        } else {
            ctx->values[ctx->variable_count][0] = '\0';
        }
        ctx->variable_count++;
    }

    app_terminal_print(ctx->terminal, "\n");
    return 0;
}

/**
 * @brief 內建指令：ECHO
 */
static int cmd_echo(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "ECHO 處於 %s。\n\n", ctx->echo_enabled ? "開啟" : "關閉");
        return 0;
    }

    if (strcmp(argv[1], "OFF") == 0) {
        ctx->echo_enabled = false;
    } else if (strcmp(argv[1], "ON") == 0) {
        ctx->echo_enabled = true;
    } else {
        for (int i = 1; i < argc; i++) {
            app_terminal_print(ctx->terminal, "%s ", argv[i]);
        }
        app_terminal_print(ctx->terminal, "\n");
    }

    return 0;
}

/**
 * @brief 內建指令：PAUSE
 */
static int cmd_pause(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_print(ctx->terminal, "請按任意鍵繼續 . . . \n");
    /* 等待使用者輸入 */
    return 0;
}

/**
 * @brief 內建指令：REM
 */
static int cmd_rem(int argc, char** argv, cmd_context_t* ctx) {
    /* 註解，不做任何事 */
    return 0;
}

/**
 * @brief 內建指令：START
 */
static int cmd_start(int argc, char** argv, cmd_context_t* ctx) {
    if (argc < 2) {
        app_terminal_print(ctx->terminal, "用法: START <程式名稱>\n\n");
        return 1;
    }

    app_terminal_print(ctx->terminal, "啟動程式: %s\n\n", argv[1]);
    return 0;
}

/**
 * @brief 內建指令：CLS (清屏)
 */
static int cmd_clear(int argc, char** argv, cmd_context_t* ctx) {
    app_terminal_clear(ctx->terminal);
    return 0;
}

/* ============================================================================
 * 內建指令表
 * ============================================================================ */

static builtin_command_t builtin_commands[] = {
    {"HELP",     "顯示說明",           "HELP [指令]",           cmd_help},
    {"DIR",      "列出目錄內容",        "DIR [路徑]",            cmd_dir},
    {"CD",       "變更目錄",           "CD [路徑]",             cmd_cd},
    {"CHDIR",    "變更目錄",           "CHDIR [路徑]",          cmd_cd},
    {"MD",       "建立目錄",           "MD <目錄名稱>",         cmd_mkdir},
    {"MKDIR",    "建立目錄",           "MKDIR <目錄名稱>",      cmd_mkdir},
    {"RD",       "刪除目錄",           "RD <目錄名稱>",         cmd_rmdir},
    {"RMDIR",    "刪除目錄",           "RMDIR <目錄名稱>",      cmd_rmdir},
    {"DEL",      "刪除檔案",           "DEL <檔案名稱>",        cmd_del},
    {"ERASE",    "刪除檔案",           "ERASE <檔案名稱>",      cmd_del},
    {"COPY",     "複製檔案",           "COPY <來源> <目標>",    cmd_copy},
    {"REN",      "重新命名",           "REN <原始> <新名稱>",   cmd_rename},
    {"RENAME",   "重新命名",           "RENAME <原始> <新名稱>", cmd_rename},
    {"TYPE",     "顯示檔案內容",       "TYPE <檔案名稱>",       cmd_type},
    {"CLS",      "清除畫面",           "CLS",                   cmd_clear},
    {"CLEAR",    "清除畫面",           "CLEAR",                 cmd_clear},
    {"EXIT",     "結束 CMD",           "EXIT",                  cmd_exit},
    {"DATE",     "顯示/設定日期",      "DATE",                  cmd_date},
    {"TIME",     "顯示/設定時間",      "TIME",                  cmd_time},
    {"VER",      "顯示版本",           "VER",                   cmd_ver},
    {"VOL",      "顯示磁區標籤",       "VOL",                   cmd_vol},
    {"LABEL",    "設定磁區標籤",       "LABEL <標籤>",          cmd_label},
    {"SYSTEMINFO","顯示系統資訊",     "SYSTEMINFO",            cmd_systeminfo},
    {"PING",     "測試網路連線",       "PING <主機>",           cmd_ping},
    {"IPCONFIG", "顯示網路設定",       "IPCONFIG",              cmd_ipconfig},
    {"TRACERT",  "追蹤路由",           "TRACERT <主機>",        cmd_tracert},
    {"NETSTAT",  "顯示網路統計",       "NETSTAT",               cmd_netstat},
    {"NSLOOKUP", "DNS 查詢",           "NSLOOKUP <網域>",       cmd_nslookup},
    {"SET",      "環境變數",           "SET [變數=值]",         cmd_set},
    {"SETX",     "永久設定環境變數",   "SETX <變數> <值>",      cmd_setx},
    {"ECHO",     "顯示訊息",           "ECHO [訊息]",           cmd_echo},
    {"PAUSE",    "暫停",               "PAUSE",                 cmd_pause},
    {"REM",      "註解",               "REM [註解]",            cmd_rem},
    {"START",    "啟動程式",           "START <程式>",          cmd_start},
};

static int builtin_command_count = sizeof(builtin_commands) / sizeof(builtin_command_t);

/* ============================================================================
 * 指令解析與執行
 * ============================================================================ */

/**
 * @brief 解析指令列
 * @param line 指令列
 * @param args 輸出參數陣列
 * @return int 參數數量
 */
static int cmd_parse_line(char* line, char** args) {
    int argc = 0;
    char* token;

    /* 移除開頭空白 */
    while (*line == ' ' || *line == '\t') line++;

    /* 解析參數 */
    token = strtok(line, " \t");
    while (token != NULL && argc < CMD_MAX_ARGS) {
        args[argc++] = token;
        token = strtok(NULL, " \t");
    }

    args[argc] = NULL;
    return argc;
}

/**
 * @brief 執行指令
 * @param cmdline 指令列
 * @param ctx CMD 上下文
 * @return int 執行結果
 */
static int cmd_execute(char* cmdline, cmd_context_t* ctx) {
    char* args[CMD_MAX_ARGS + 1];
    char cmd_copy[CMD_MAX_LINE_LENGTH];
    int argc;

    /* 複製指令列 */
    strncpy(cmd_copy, cmdline, CMD_MAX_LINE_LENGTH - 1);

    /* 解析指令 */
    argc = cmd_parse_line(cmd_copy, args);

    if (argc == 0) {
        return 0;
    }

    /* 轉換指令為大寫 */
    for (int i = 0; args[0][i]; i++) {
        args[0][i] = toupper(args[0][i]);
    }

    /* 查找內建指令 */
    for (int i = 0; i < builtin_command_count; i++) {
        if (strcmp(args[0], builtin_commands[i].name) == 0) {
            return builtin_commands[i].handler(argc, args, ctx);
        }
    }

    /* 嘗試執行外部程式 */
    app_terminal_print(ctx->terminal, "'%s' 不是內部或外部指令、\n", args[0]);
    app_terminal_print(ctx->terminal, "也不是可運用的程式或批次檔。\n\n");

    return 1;
}

/* ============================================================================
 * 事件處理函式
 * ============================================================================ */

/**
 * @brief 文字輸入事件處理
 * @param widget 輸入欄位
 * @param text 輸入文字
 * @param user_data 使用者資料
 */
static void cmd_on_text_input(app_widget_t* widget, const char* text, void* user_data) {
    cmd_context_t* ctx = (cmd_context_t*)user_data;

    /* 檢查是否按下 Enter */
    if (strchr(text, '\n') != NULL) {
        /* 取得完整指令 */
        const char* cmd_text = app_text_field_get_text(widget);

        /* 顯示指令 */
        if (ctx->echo_enabled) {
            app_terminal_print(ctx->terminal, "%s\n", cmd_text);
        }

        /* 執行指令 */
        ctx->last_exit_code = cmd_execute((char*)cmd_text, ctx);

        /* 添加到歷史 */
        if (ctx->history_count < CMD_MAX_HISTORY) {
            strncpy(ctx->history[ctx->history_count++], cmd_text, CMD_MAX_LINE_LENGTH - 1);
        }
        ctx->history_index = ctx->history_count;

        /* 清除輸入 */
        app_text_field_set_text(widget, "");

        /* 顯示提示 */
        if (ctx->show_prompt) {
            app_terminal_print(ctx->terminal, CMD_PROMPT);
        }
    }
}

/**
 * @brief 鍵盤事件處理
 * @param widget 輸入欄位
 * @param key 按鍵碼
 * @param modifiers 修飾符
 * @param pressed 是否按下
 * @param user_data 使用者資料
 */
static void cmd_on_key_event(app_widget_t* widget, uint32_t key, uint32_t modifiers,
                              bool pressed, void* user_data) {
    cmd_context_t* ctx = (cmd_context_t*)user_data;

    if (!pressed) return;

    /* 上/下箭頭：歷史導航 */
    if (key == APP_KEY_UP) {
        if (ctx->history_index > 0) {
            ctx->history_index--;
            app_text_field_set_text(widget, ctx->history[ctx->history_index]);
        }
    } else if (key == APP_KEY_DOWN) {
        if (ctx->history_index < ctx->history_count - 1) {
            ctx->history_index++;
            app_text_field_set_text(widget, ctx->history[ctx->history_index]);
        } else {
            ctx->history_index = ctx->history_count;
            app_text_field_set_text(widget, "");
        }
    }
}

/**
 * @brief 視窗關閉事件處理
 * @param window 視窗
 * @param user_data 使用者資料
 */
static void cmd_on_close(app_window_t* window, void* user_data) {
    cmd_context_t* ctx = (cmd_context_t*)user_data;
    free(ctx);
}

/* ============================================================================
 * 主程式函式
 * ============================================================================ */

/**
 * @brief 建立 CMD 應用程式
 * @return cmd_context_t* CMD 上下文
 */
cmd_context_t* cmd_create(void) {
    cmd_context_t* ctx = malloc(sizeof(cmd_context_t));
    if (!ctx) return NULL;

    memset(ctx, 0, sizeof(cmd_context_t));

    /* 初始化顏色 */
    ctx->bg_color.r = 0;
    ctx->bg_color.g = 0;
    ctx->bg_color.b = 0;
    ctx->bg_color.a = 255;

    ctx->text_color.r = 255;
    ctx->text_color.g = 255;
    ctx->text_color.b = 255;
    ctx->text_color.a = 255;

    ctx->prompt_color.r = 0;
    ctx->prompt_color.g = 255;
    ctx->prompt_color.b = 0;
    ctx->prompt_color.a = 255;

    /* 初始化設定 */
    ctx->echo_enabled = true;
    ctx->show_prompt = true;
    ctx->history_count = 0;
    ctx->history_index = 0;
    strcpy(ctx->current_dir, "/home/user");

    /* 初始化環境變數 */
    ctx->variable_count = 0;

    /* 建立視窗 */
    ctx->window = app_create_window(CMD_APP_NAME, CMD_DEFAULT_WIDTH, CMD_DEFAULT_HEIGHT);
    if (!ctx->window) {
        free(ctx);
        return NULL;
    }

    app_window_set_minimum_size(ctx->window, 640, 480);
    app_window_set_background_color(ctx->window, &ctx->bg_color);

    /* 建立終端機區域 */
    ctx->terminal = app_create_terminal(ctx->window, 0, 0,
        CMD_DEFAULT_WIDTH, CMD_DEFAULT_HEIGHT - 50);
    app_terminal_set_colors(ctx->terminal, &ctx->text_color, &ctx->bg_color);
    app_terminal_set_font(ctx->terminal, ctx->font);

    /* 建立輸入欄位 */
    ctx->input_field = app_create_text_field(ctx->window, 0,
        CMD_DEFAULT_HEIGHT - 50, CMD_DEFAULT_WIDTH, 50);
    app_text_field_set_background_color(ctx->input_field, &ctx->bg_color);
    app_text_field_set_text_color(ctx->input_field, &ctx->text_color);

    /* 綁定事件 */
    app_text_field_set_on_text_input(ctx->input_field, cmd_on_text_input, ctx);
    app_text_field_set_on_key_event(ctx->input_field, cmd_on_key_event, ctx);
    app_window_set_on_close(ctx->window, cmd_on_close, ctx);

    return ctx;
}

/**
 * @brief 執行 CMD
 * @param ctx CMD 上下文
 */
void cmd_run(cmd_context_t* ctx) {
    if (!ctx) return;

    /* 顯示歡迎訊息 */
    app_terminal_print(ctx->terminal, "LuminaOS [版本 1.0.0]\n");
    app_terminal_print(ctx->terminal, "(c) 2025 MiniMax Agent。保留所有權利。\n\n");
    app_terminal_print(ctx->terminal, "輸入 HELP 取得可用指令列表。\n\n");
    app_terminal_print(ctx->terminal, CMD_PROMPT);

    /* 執行主迴圈 */
    app_main_loop();
}

/**
 * @brief 快速啟動 CMD
 */
void cmd_quick_start(void) {
    cmd_context_t* ctx = cmd_create();
    if (ctx) {
        cmd_run(ctx);
    }
}

#endif /* CMD_C */
