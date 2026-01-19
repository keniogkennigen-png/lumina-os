/**
 * @file task_manager.c
 * @brief Task Manager 應用程式
 *
 * 系統程序管理員，顯示執行中的程序、記憶體使用量、
 * 網路使用情況和連接埠資訊。
 *
 * @author MiniMax Agent
 * @date 2025
 */

#include "task_manager.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

/* ============================================================================
 * 常數定義
 * ============================================================================ */

#define TASKMGR_APP_NAME      "Task Manager"
#define TASKMGR_APP_VERSION   "1.0.0"
#define TASKMGR_DEFAULT_WIDTH 1000
#define TASKMGR_DEFAULT_HEIGHT 700
#define TASKMGR_MAX_PROCESSES  500
#define TASKMGR_MAX_PORTS      100
#define TASKMGR_REFRESH_RATE   1000  /* ms */

/* ============================================================================
 * 內部結構
 * ============================================================================ */

/**
 * @brief 程序資訊結構
 */
typedef struct {
    uint32_t pid;                    /**< 程序 ID */
    uint32_t ppid;                   /**< 父程序 ID */
    char name[256];                  /**< 程序名稱 */
    char user[64];                   /**< 使用者名稱 */
    uint64_t memory_usage;           /**< 記憶體使用量 (bytes) */
    uint64_t cpu_usage;              /**< CPU 使用率 (%) */
    uint64_t disk_read;              /**< 磁碟讀取速率 */
    uint64_t disk_write;             /**< 磁碟寫入速率 */
    uint64_t network_in;             /**< 網路輸入速率 */
    uint64_t network_out;            /**< 網路輸出速率 */
    uint32_t thread_count;           /**< 執行緒數量 */
    uint32_t handle_count;           /**< handle 數量 */
    uint32_t priority;               /**< 優先權 */
    char status[32];                 /**< 狀態 */
    uint64_t uptime;                 /**< 執行時間 */
    char command_line[512];          /**< 命令列 */
    uint64_t timestamp;              /**< 時間戳記 */
} process_info_t;

/**
 * @brief 網路連線結構
 */
typedef struct {
    uint32_t local_port;             /**< 本地連接埠 */
    char local_address[64];          /**< 本地位址 */
    uint32_t remote_port;            /**< 遠端連接埠 */
    char remote_address[64];         /**< 遠端位址 */
    uint32_t protocol;               /**< 通訊協定 (TCP/UDP) */
    uint32_t state;                  /**< 連線狀態 */
    uint64_t bytes_sent;             /**< 傳送位元組 */
    uint64_t bytes_received;         /**< 接收位元組 */
    uint32_t pid;                    /**< 所屬程序 ID */
    char process_name[256];          /**< 程序名稱 */
} network_connection_t;

/**
 * @brief 記憶體資訊結構
 */
typedef struct {
    uint64_t total_physical;         /**< 總實體記憶體 */
    uint64_t available_physical;     /**< 可用實體記憶體 */
    uint64_t used_physical;          /**< 已使用實體記憶體 */
    uint64_t total_virtual;          /**< 總虛擬記憶體 */
    uint64_t available_virtual;      /**< 可用虛擬記憶體 */
    uint64_t used_virtual;           /**< 已使用虛擬記憶體 */
    uint64_t total_page;             /**< 分頁檔總大小 */
    uint64_t available_page;         /**< 分頁檔可用 */
    uint64_t kernel_memory;          /**< 核心記憶體 */
    uint64_t system_pte;             /**< 系統分頁表格項目 */
} memory_info_t;

/**
 * @brief CPU 資訊結構
 */
typedef struct {
    char name[128];                  /**< CPU 名稱 */
    uint32_t cores;                  /**< 核心數 */
    uint32_t threads;                /**< 執行緒數 */
    uint64_t speed;                  /**< 時脈 (MHz) */
    double usage;                    /**< 目前使用率 */
    uint64_t total_time;             /**< 總時間 */
    uint64_t idle_time;              /**< 閒置時間 */
} cpu_info_t;

/**
 * @brief Task Manager 上下文
 */
typedef struct {
    app_window_t* window;            /**< 主視窗 */
    app_widget_t* tabs;              /**< 標籤頁 */
    app_widget_t* processes_table;   /**< 程序表格 */
    app_widget_t* services_table;    /**< 服務表格 */
    app_widget_t* performance_tab;   /**< 效能標籤 */
    app_widget_t* app_history_table; /**< 應用程式歷程 */
    app_widget_t* startup_tab;       /**< 啟動標籤 */
    app_widget_t* network_tab;       /**< 網路標籤 */
    app_widget_t* memory_chart;      /**< 記憶體圖表 */
    app_widget_t* cpu_chart;         /**< CPU 圖表 */
    app_widget_t* network_chart;     /**< 網路圖表 */
    app_widget_t* disk_chart;        /**< 磁碟圖表 */
    app_widget_t* status_bar;        /**< 狀態列 */
    app_widget_t* process_count_label;   /**< 程序數量標籤 */
    app_widget_t* cpu_usage_label;   /**< CPU 使用率標籤 */
    app_widget_t* memory_usage_label;/**< 記憶體使用率標籤 */
    app_widget_t* refresh_button;    /**< 重新整理按鈕 */
    app_widget_t* end_task_button;   /**< 結束工作按鈕 */
    app_widget_t* new_task_button;   /**< 新增工作按鈕 */

    process_info_t processes[TASKMGR_MAX_PROCESSES]; /**< 程序列表 */
    int process_count;               /**< 程序數量 */
    network_connection_t connections[TASKMGR_MAX_PORTS]; /**< 網路連線 */
    int connection_count;            /**< 連線數量 */
    memory_info_t memory;            /**< 記憶體資訊 */
    cpu_info_t cpu;                  /**< CPU 資訊 */
    uint64_t last_cpu_time;          /**< 上次 CPU 時間 */
    uint64_t last_idle_time;         /**< 上次閒置時間 */

    bool auto_refresh;               /**< 自動重新整理 */
    uint32_t refresh_interval;       /**< 重新整理間隔 */
    bool show_hidden_processes;      /**< 顯示隱藏程序 */
    bool show_services;              /**< 顯示服務 */

    uint64_t history_cpu[60];        /**< CPU 歷史 */
    uint64_t history_memory[60];     /**< 記憶體歷史 */
    uint64_t history_network[60];    /**< 網路歷史 */
    int history_index;               /**< 歷史索引 */
} task_manager_ctx_t;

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
 * @brief 格式化百分比
 * @param value 值
 * @param total 總和
 * @return char* 格式化字串
 */
static char* format_percent(double value) {
    static char buffer[16];
    snprintf(buffer, sizeof(buffer), "%.1f%%", value);
    return buffer;
}

/**
 * @brief 取得程序狀態名稱
 * @param state 狀態碼
 * @return const char* 狀態名稱
 */
static const char* get_process_state(uint32_t state) {
    switch (state) {
        case 0: return "執行中";
        case 1: return "暫停";
        case 2: return "就緒";
        case 3: return "等待";
        case 4: return "結束";
        default: return "未知";
    }
}

/**
 * @brief 取得連線狀態名稱
 * @param state 狀態碼
 * @return const char* 狀態名稱
 */
static const char* get_connection_state(uint32_t state) {
    switch (state) {
        case 0: return "CLOSED";
        case 1: return "LISTENING";
        case 2: return "ESTABLISHED";
        case 3: return "SYN_SENT";
        case 4: return "SYN_RECEIVED";
        case 5: return "FIN_WAIT_1";
        case 6: return "FIN_WAIT_2";
        case 7: return "TIME_WAIT";
        case 8: return "CLOSE_WAIT";
        case 9: return "CLOSING";
        case 10: return "LAST_ACK";
        default: return "UNKNOWN";
    }
}

/* ============================================================================
 * 程序資訊收集函式
 * ============================================================================ */

/**
 * @brief 重新整理程序列表
 * @param ctx 管理員上下文
 */
static void refresh_processes(task_manager_ctx_t* ctx) {
    /* 模擬程序資訊 */
    ctx->process_count = 10;

    process_info_t proc0 = {
        .pid = 1,
        .ppid = 0,
        .name = "systemd",
        .user = "root",
        .memory_usage = 256 * 1024 * 1024,
        .cpu_usage = 0.5,
        .thread_count = 12,
        .handle_count = 150,
        .priority = 8,
        .status = "執行中",
        .uptime = 3600000
    };
    ctx->processes[0] = proc0;

    process_info_t proc1 = {
        .pid = 2,
        .ppid = 0,
        .name = "kthreadd",
        .user = "root",
        .memory_usage = 128 * 1024 * 1024,
        .cpu_usage = 0.1,
        .thread_count = 4,
        .handle_count = 50,
        .priority = 0,
        .status = "執行中",
        .uptime = 3600000
    };
    ctx->processes[1] = proc1;

    process_info_t proc2 = {
        .pid = 100,
        .ppid = 1,
        .name = "compositor",
        .user = "lumina",
        .memory_usage = 512 * 1024 * 1024,
        .cpu_usage = 5.2,
        .thread_count = 8,
        .handle_count = 200,
        .priority = 8,
        .status = "執行中",
        .uptime = 1800000
    };
    ctx->processes[2] = proc2;

    process_info_t proc3 = {
        .pid = 101,
        .ppid = 1,
        .name = "window_manager",
        .user = "lumina",
        .memory_usage = 384 * 1024 * 1024,
        .cpu_usage = 3.1,
        .thread_count = 6,
        .handle_count = 180,
        .priority = 8,
        .status = "執行中",
        .uptime = 1800000
    };
    ctx->processes[3] = proc3;

    process_info_t proc4 = {
        .pid = 102,
        .ppid = 100,
        .name = "file_explorer",
        .user = "lumina",
        .memory_usage = 256 * 1024 * 1024,
        .cpu_usage = 2.0,
        .thread_count = 5,
        .handle_count = 120,
        .priority = 8,
        .status = "執行中",
        .uptime = 900000
    };
    ctx->processes[4] = proc4;

    process_info_t proc5 = {
        .pid = 200,
        .ppid = 100,
        .name = "terminal",
        .user = "lumina",
        .memory_usage = 128 * 1024 * 1024,
        .cpu_usage = 0.5,
        .thread_count = 3,
        .handle_count = 60,
        .priority = 8,
        .status = "執行中",
        .uptime = 600000
    };
    ctx->processes[5] = proc5;

    process_info_t proc6 = {
        .pid = 201,
        .ppid = 200,
        .name = "bash",
        .user = "lumina",
        .memory_usage = 64 * 1024 * 1024,
        .cpu_usage = 0.1,
        .thread_count = 1,
        .handle_count = 30,
        .priority = 8,
        .status = "執行中",
        .uptime = 300000
    };
    ctx->processes[6] = proc6;

    process_info_t proc7 = {
        .pid = 300,
        .ppid = 100,
        .name = "text_editor",
        .user = "lumina",
        .memory_usage = 192 * 1024 * 1024,
        .cpu_usage = 1.0,
        .thread_count = 4,
        .handle_count = 80,
        .priority = 8,
        .status = "執行中",
        .uptime = 1200000
    };
    ctx->processes[7] = proc7;

    process_info_t proc8 = {
        .pid = 400,
        .ppid = 1,
        .name = "network_manager",
        .user = "root",
        .memory_usage = 96 * 1024 * 1024,
        .cpu_usage = 0.3,
        .thread_count = 4,
        .handle_count = 70,
        .priority = 8,
        .status = "執行中",
        .uptime = 3600000
    };
    ctx->processes[8] = proc8;

    process_info_t proc9 = {
        .pid = 500,
        .ppid = 1,
        .name = "audio_service",
        .user = "root",
        .memory_usage = 64 * 1024 * 1024,
        .cpu_usage = 0.2,
        .thread_count = 3,
        .handle_count = 40,
        .priority = 8,
        .status = "執行中",
        .uptime = 3600000
    };
    ctx->processes[9] = proc9;

    /* 更新程序數量標籤 */
    char label_text[64];
    snprintf(label_text, sizeof(label_text), "程序: %d", ctx->process_count);
    app_label_set_text(ctx->process_count_label, label_text);
}

/**
 * @brief 重新整理記憶體資訊
 * @param ctx 管理員上下文
 */
static void refresh_memory(task_manager_ctx_t* ctx) {
    /* 模擬記憶體資訊 */
    ctx->memory.total_physical = 8ULL * 1024 * 1024 * 1024;  /* 8 GB */
    ctx->memory.available_physical = 4ULL * 1024 * 1024 * 1024;  /* 4 GB */
    ctx->memory.used_physical = ctx->memory.total_physical - ctx->memory.available_physical;

    ctx->memory.total_virtual = 16ULL * 1024 * 1024 * 1024;  /* 16 GB */
    ctx->memory.available_virtual = 8ULL * 1024 * 1024 * 1024;  /* 8 GB */
    ctx->memory.used_virtual = ctx->memory.total_virtual - ctx->memory.available_virtual;

    /* 更新記憶體標籤 */
    char mem_text[128];
    snprintf(mem_text, sizeof(mem_text), "記憶體: %s / %s (%.1f%%)",
        format_bytes(ctx->memory.used_physical),
        format_bytes(ctx->memory.total_physical),
        (double)ctx->memory.used_physical / ctx->memory.total_physical * 100);
    app_label_set_text(ctx->memory_usage_label, mem_text);
}

/**
 * @brief 重新整理 CPU 資訊
 * @param ctx 管理員上下文
 */
static void refresh_cpu(task_manager_ctx_t* ctx) {
    /* 模擬 CPU 使用率 */
    ctx->cpu.usage = 15.5 + (rand() % 20 - 10);

    /* 更新 CPU 標籤 */
    char cpu_text[64];
    snprintf(cpu_text, sizeof(cpu_text), "CPU: %.1f%%", ctx->cpu.usage);
    app_label_set_text(ctx->cpu_usage_label, cpu_text);

    /* 更新歷史資料 */
    ctx->history_cpu[ctx->history_index] = (uint64_t)(ctx->cpu.usage);
    ctx->history_memory[ctx->history_index] = (ctx->memory.used_physical * 100) /
                                               ctx->memory.total_physical;
    ctx->history_network[ctx->history_index] = (rand() % 100);

    ctx->history_index = (ctx->history_index + 1) % 60;
}

/**
 * @brief 重新整理網路連線
 * @param ctx 管理員上下文
 */
static void refresh_connections(task_manager_ctx_t* ctx) {
    /* 模擬網路連線 */
    ctx->connection_count = 5;

    network_connection_t conn0 = {
        .local_port = 80,
        .local_address = "0.0.0.0",
        .remote_port = 0,
        .remote_address = "0.0.0.0",
        .protocol = 6,  /* TCP */
        .state = 1,     /* LISTENING */
        .pid = 400,
        .process_name = "network_manager"
    };
    ctx->connections[0] = conn0;

    network_connection_t conn1 = {
        .local_port = 443,
        .local_address = "0.0.0.0",
        .remote_port = 0,
        .remote_address = "0.0.0.0",
        .protocol = 6,
        .state = 1,
        .pid = 400,
        .process_name = "network_manager"
    };
    ctx->connections[1] = conn1;

    network_connection_t conn2 = {
        .local_port = 54321,
        .local_address = "192.168.1.100",
        .remote_port = 443,
        .remote_address = "142.250.185.78",
        .protocol = 6,
        .state = 2,     /* ESTABLISHED */
        .bytes_sent = 1024 * 1024,
        .bytes_received = 2048 * 1024,
        .pid = 400,
        .process_name = "network_manager"
    };
    ctx->connections[2] = conn2;

    network_connection_t conn3 = {
        .local_port = 54322,
        .local_address = "192.168.1.100",
        .remote_port = 80,
        .remote_address = "93.184.216.34",
        .protocol = 6,
        .state = 2,
        .bytes_sent = 512 * 1024,
        .bytes_received = 1024 * 1024,
        .pid = 300,
        .process_name = "text_editor"
    };
    ctx->connections[3] = conn3;

    network_connection_t conn4 = {
        .local_port = 53,
        .local_address = "0.0.0.0",
        .remote_port = 0,
        .remote_address = "0.0.0.0",
        .protocol = 17, /* UDP */
        .state = 1,
        .pid = 400,
        .process_name = "network_manager"
    };
    ctx->connections[4] = conn4;
}

/* ============================================================================
 * UI 建立函式
 * ============================================================================ */

/**
 * @brief 建立程序標籤頁
 * @param ctx 管理員上下文
 */
static void create_processes_tab(task_manager_ctx_t* ctx) {
    app_widget_t* tab = app_create_tab_page(ctx->tabs, "程序");

    /* 工具列 */
    app_widget_t* toolbar = app_create_toolbar(tab, 40);

    ctx->refresh_button = app_toolbar_add_button(toolbar, "重新整理", 80);
    ctx->end_task_button = app_toolbar_add_button(toolbar, "結束工作", 80);
    ctx->new_task_button = app_toolbar_add_button(toolbar, "新工作", 80);
    app_toolbar_add_separator(toolbar);
    app_widget_t* view_menu = app_toolbar_add_combo_box(toolbar, "所有程序", 120);
    app_combo_box_add_item(view_menu, "所有程序");
    app_combo_box_add_item(view_menu, "背景程序");
    app_combo_box_add_item(view_menu, "使用者程序");

    /* 程序表格 */
    ctx->processes_table = app_create_table(tab, 0, 45, 980, 550);

    app_table_add_column(ctx->processes_table, "名稱", 150);
    app_table_add_column(ctx->processes_table, "PID", 60);
    app_table_add_column(ctx->processes_table, "狀態", 80);
    app_table_add_column(ctx->processes_table, "CPU", 60);
    app_table_add_column(ctx->processes_table, "記憶體", 100);
    app_table_add_column(ctx->processes_table, "磁碟", 100);
    app_table_add_column(ctx->processes_table, "網路", 100);
    app_table_add_column(ctx->processes_table, "執行緒", 60);
    app_table_add_column(ctx->processes_table, "使用者", 100);
    app_table_add_column(ctx->processes_table, "命令列", 170);

    /* 填充表格資料 */
    for (int i = 0; i < ctx->process_count; i++) {
        app_table_add_row(ctx->processes_table);
        app_table_set_cell(ctx->processes_table, i, 0, ctx->processes[i].name);
        app_table_set_cell(ctx->processes_table, i, 1, "%u", ctx->processes[i].pid);
        app_table_set_cell(ctx->processes_table, i, 2, ctx->processes[i].status);
        app_table_set_cell(ctx->processes_table, i, 3, "%.1f%%", ctx->processes[i].cpu_usage);
        app_table_set_cell(ctx->processes_table, i, 4, format_bytes(ctx->processes[i].memory_usage));
        app_table_set_cell(ctx->processes_table, i, 5, "%lu KB/s", ctx->processes[i].disk_read / 1024);
        app_table_set_cell(ctx->processes_table, i, 6, "%lu KB/s", ctx->processes[i].network_in / 1024);
        app_table_set_cell(ctx->processes_table, i, 7, "%u", ctx->processes[i].thread_count);
        app_table_set_cell(ctx->processes_table, i, 8, ctx->processes[i].user);
    }
}

/**
 * @brief 建立效能標籤頁
 * @param ctx 管理員上下文
 */
static void create_performance_tab(task_manager_ctx_t* ctx) {
    app_widget_t* tab = app_create_tab_page(ctx->tabs, "效能");

    /* CPU 圖表區域 */
    app_widget_t* cpu_panel = app_create_panel(tab, 10, 10, 480, 200);
    app_widget_t* cpu_label = app_create_label(cpu_panel, "CPU 使用率", 10, 10, 100, 25);
    ctx->cpu_chart = app_create_chart(cpu_panel, 10, 40, 460, 150);
    app_chart_set_range(ctx->cpu_chart, 0, 100);

    /* 記憶體圖表區域 */
    app_widget_t* mem_panel = app_create_panel(tab, 500, 10, 480, 200);
    app_widget_t* mem_label = app_create_label(mem_panel, "記憶體使用量", 10, 10, 120, 25);
    ctx->memory_chart = app_create_chart(mem_panel, 10, 40, 460, 150);
    app_chart_set_range(ctx->memory_chart, 0, 100);

    /* 網路圖表區域 */
    app_widget_t* net_panel = app_create_panel(tab, 10, 220, 480, 150);
    app_widget_t* net_label = app_create_label(net_panel, "網路活動", 10, 10, 100, 25);
    ctx->network_chart = app_create_chart(net_panel, 10, 40, 460, 100);
    app_chart_set_range(ctx->network_chart, 0, 100);

    /* 磁碟圖表區域 */
    app_widget_t* disk_panel = app_create_panel(tab, 500, 220, 480, 150);
    app_widget_t* disk_label = app_create_label(disk_panel, "磁碟活動", 10, 10, 100, 25);
    ctx->disk_chart = app_create_chart(disk_panel, 10, 40, 460, 100);
    app_chart_set_range(ctx->disk_chart, 0, 100);

    /* 詳細資訊區域 */
    app_widget_t* info_panel = app_create_panel(tab, 10, 380, 970, 200);

    app_widget_t* cpu_info_label = app_create_label(info_panel, "CPU 資訊:", 10, 10, 100, 25);
    app_widget_t* cpu_info = app_create_label(info_panel, "處理器: Lumina x86_64\n核心數: 4\n執行緒數: 8\n時脈: 2400 MHz",
        10, 40, 230, 80);

    app_widget_t* mem_info_label = app_create_label(info_panel, "記憶體資訊:", 260, 10, 120, 25);
    app_widget_t* mem_info = app_create_label(info_panel, "總計: 8 GB\n可用: 4 GB\n已使用: 4 GB\n分頁檔: 4 GB",
        260, 40, 230, 80);

    app_widget_t* disk_info_label = app_create_label(info_panel, "磁碟資訊:", 510, 10, 100, 25);
    app_widget_t* disk_info = app_create_label(info_panel, "磁碟 C:\n總計: 256 GB\n可用: 200 GB\n已使用: 56 GB",
        510, 40, 230, 80);

    app_widget_t* network_info_label = app_create_label(info_panel, "網路資訊:", 760, 10, 100, 25);
    app_widget_t* network_info = app_create_label(info_panel, "乙太網路\nIPv4: 192.168.1.100\n連線狀態: 已連線\n速度: 1 Gbps",
        760, 40, 200, 80);
}

/**
 * @brief 建立網路標籤頁
 * @param ctx 管理員上下文
 */
static void create_network_tab(task_manager_ctx_t* ctx) {
    app_widget_t* tab = app_create_tab_page(ctx->tabs, "網路");

    /* 網路連線表格 */
    ctx->network_tab = app_create_table(tab, 10, 10, 970, 500);

    app_table_add_column(ctx->network_tab, "程序", 150);
    app_table_add_column(ctx->network_tab, "PID", 60);
    app_table_add_column(ctx->network_tab, "通訊協定", 80);
    app_table_add_column(ctx->network_tab, "本地位址", 120);
    app_table_add_column(ctx->network_tab, "本地連接埠", 100);
    app_table_add_column(ctx->network_tab, "遠端位址", 120);
    app_table_add_column(ctx->network_tab, "遠端連接埠", 100);
    app_table_add_column(ctx->network_tab, "狀態", 100);
    app_table_add_column(ctx->network_tab, "傳送", 80);
    app_table_add_column(ctx->network_tab, "接收", 80);

    /* 填充表格資料 */
    for (int i = 0; i < ctx->connection_count; i++) {
        app_table_add_row(ctx->network_tab);
        app_table_set_cell(ctx->network_tab, i, 0, ctx->connections[i].process_name);
        app_table_set_cell(ctx->network_tab, i, 1, "%u", ctx->connections[i].pid);
        app_table_set_cell(ctx->network_tab, i, 2, (ctx->connections[i].protocol == 6) ? "TCP" : "UDP");
        app_table_set_cell(ctx->network_tab, i, 3, ctx->connections[i].local_address);
        app_table_set_cell(ctx->network_tab, i, 4, "%u", ctx->connections[i].local_port);
        app_table_set_cell(ctx->network_tab, i, 5, ctx->connections[i].remote_address);
        app_table_set_cell(ctx->network_tab, i, 6, "%u", ctx->connections[i].remote_port);
        app_table_set_cell(ctx->network_tab, i, 7, get_connection_state(ctx->connections[i].state));
        app_table_set_cell(ctx->network_tab, i, 8, format_bytes(ctx->connections[i].bytes_sent));
        app_table_set_cell(ctx->network_tab, i, 9, format_bytes(ctx->connections[i].bytes_received));
    }
}

/**
 * @brief 建立狀態列
 * @param ctx 管理員上下文
 */
static void create_statusbar(task_manager_ctx_t* ctx) {
    int y = 650;

    ctx->process_count_label = app_create_status_bar(ctx->window, 0, y, 200, 30);
    app_status_bar_set_text(ctx->process_count_label, "程序: 0");

    ctx->cpu_usage_label = app_create_status_bar(ctx->window, 200, y, 200, 30);
    app_status_bar_set_text(ctx->cpu_usage_label, "CPU: 0%");

    ctx->memory_usage_label = app_create_status_bar(ctx->window, 400, y, 300, 30);
    app_status_bar_set_text(ctx->memory_usage_label, "記憶體: 0%");

    ctx->status_bar = app_create_status_bar(ctx->window, 700, y, 300, 30);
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
    task_manager_ctx_t* ctx = (task_manager_ctx_t*)user_data;
    const char* text = app_button_get_text(widget);

    if (strcmp(text, "重新整理") == 0 || strcmp(text, "重新整理") == 0) {
        refresh_processes(ctx);
        refresh_memory(ctx);
        refresh_cpu(ctx);
        refresh_connections(ctx);
        app_status_bar_set_text(ctx->status_bar, "已重新整理");
    } else if (strstr(text, "結束工作") != NULL) {
        /* 取得選取的程序 */
        int selected = app_table_get_selected_row(ctx->processes_table);
        if (selected >= 0 && selected < ctx->process_count) {
            char msg[256];
            snprintf(msg, sizeof(msg), "確定要結束程序 '%s' (PID: %u) 嗎?",
                ctx->processes[selected].name, ctx->processes[selected].pid);
            app_show_message_box("結束工作", msg, APP_MESSAGE_BOX_YES_NO);
        }
    } else if (strstr(text, "新工作") != NULL) {
        app_show_input_dialog("新工作", "請輸入要啟動的程式名稱:", "", NULL);
    }
}

/**
 * @brief 視窗關閉事件處理
 * @param window 視窗
 * @param user_data 使用者資料
 */
static void on_close(app_window_t* window, void* user_data) {
    task_manager_ctx_t* ctx = (task_manager_ctx_t*)user_data;
    ctx->auto_refresh = false;
    free(ctx);
}

/* ============================================================================
 * 主程式函式
 * ============================================================================ */

/**
 * @brief 建立 Task Manager
 * @return task_manager_ctx_t* 管理員上下文
 */
task_manager_ctx_t* task_manager_create(void) {
    task_manager_ctx_t* ctx = malloc(sizeof(task_manager_ctx_t));
    if (!ctx) return NULL;

    memset(ctx, 0, sizeof(task_manager_ctx_t));

    /* 初始化設定 */
    ctx->auto_refresh = true;
    ctx->refresh_interval = TASKMGR_REFRESH_RATE;
    ctx->show_hidden_processes = false;
    ctx->history_index = 0;

    /* 初始化 CPU 資訊 */
    strcpy(ctx->cpu.name, "Lumina x86_64 CPU");
    ctx->cpu.cores = 4;
    ctx->cpu.threads = 8;
    ctx->cpu.speed = 2400;

    /* 建立視窗 */
    ctx->window = app_create_window(TASKMGR_APP_NAME, TASKMGR_DEFAULT_WIDTH, TASKMGR_DEFAULT_HEIGHT);
    if (!ctx->window) {
        free(ctx);
        return NULL;
    }

    app_window_set_minimum_size(ctx->window, 800, 600);

    /* 建立標籤頁 */
    ctx->tabs = app_create_tab_bar(ctx->window, 30);

    /* 建立各標籤頁 */
    create_processes_tab(ctx);
    create_performance_tab(ctx);
    create_network_tab(ctx);

    /* 建立狀態列 */
    create_statusbar(ctx);

    /* 初始化資料 */
    refresh_processes(ctx);
    refresh_memory(ctx);
    refresh_cpu(ctx);
    refresh_connections(ctx);

    /* 綁定事件 */
    app_window_set_on_close(ctx->window, on_close, ctx);

    return ctx;
}

/**
 * @brief 執行 Task Manager
 * @param ctx 管理員上下文
 */
void task_manager_run(task_manager_ctx_t* ctx) {
    if (!ctx) return;

    app_window_show(ctx->window);
    app_main_loop();
}

/**
 * @brief 快速啟動 Task Manager
 */
void task_manager_quick_start(void) {
    task_manager_ctx_t* ctx = task_manager_create();
    if (ctx) {
        task_manager_run(ctx);
    }
}

#endif /* TASK_MANAGER_C */
