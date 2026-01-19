/*
 * LuminaOS Taskbar Header
 * Windows 11 style taskbar with centered icons and rounded corners
 */

#ifndef __TASKBAR_H
#define __TASKBAR_H

#include <stdint.h>
#include <stdbool.h>
#include "kernel/libc/list.h"
#include "window.h"

/*
 * Taskbar position
 */
typedef enum {
    TASKBAR_BOTTOM = 0,
    TASKBAR_TOP,
    TASKBAR_LEFT,
    TASKBAR_RIGHT
} taskbar_position_t;

/*
 * Taskbar item types
 */
typedef enum {
    TASKBAR_ITEM_APP = 0,
    TASKBAR_ITEM_PINNED,
    TASKBAR_ITEM_RUNNING,
    TASKBAR_ITEM_SYSTEM
} taskbar_item_type_t;

/*
 * Taskbar item
 */
typedef struct {
    taskbar_item_type_t type;
    window_t *window;
    char app_id[64];
    char name[128];
    uint32_t *icon;
    int icon_width;
    int icon_height;
    bool running;
    bool has_unread;
    int badge_count;
    list_t list;
} taskbar_item_t;

/*
 * System tray item
 */
typedef struct {
    char name[64];
    uint32_t *icon;
    int icon_width;
    int icon_height;
    void (*on_click)(void *data);
    void *data;
    list_t list;
} systray_item_t;

/*
 * Clock state
 */
typedef struct {
    int hour;
    int minute;
    int second;
    int day;
    int month;
    int year;
    char time_str[16];
    char date_str[32];
} clock_state_t;

/*
 * Taskbar structure
 */
typedef struct {
    window_t *window;
    taskbar_position_t position;

    /* Size and layout */
    int height;
    int item_size;
    int item_spacing;
    int padding_left;
    int padding_right;

    /* Items */
    list_t items;
    list_t pinned_items;
    list_t running_items;
    taskbar_item_t *active_item;

    /* System tray */
    list_t systray_items;
    int systray_x;

    /* Clock */
    clock_state_t clock;
    bool clock_24h;

    /* State */
    bool auto_hide;
    bool show_labels;
    bool show_badges;
    bool on_top;

    /* Animation */
    bool animating;
    int target_offset;
    int current_offset;
} taskbar_t;

/*
 * Taskbar configuration
 */
typedef struct {
    int height;
    int item_size;
    int item_spacing;
    bool auto_hide;
    bool show_labels;
    bool show_badges;
    bool clock_24h;
    bool dark_mode;
} taskbar_config_t;

/*
 * Taskbar functions
 */
taskbar_t *taskbar_create(window_t *parent);
void taskbar_destroy(taskbar_t *taskbar);

/*
 * Configuration
 */
void taskbar_load_config(taskbar_t *taskbar, taskbar_config_t *config);
void taskbar_save_config(taskbar_t *taskbar, taskbar_config_t *config);

/*
 * Item management */
taskbar_item_t *taskbar_add_item(taskbar_t *taskbar, const char *app_id,
                                  const char *name, uint32_t *icon,
                                  int width, int height);
void taskbar_remove_item(taskbar_t *taskbar, taskbar_item_t *item);
void taskbar_update_item(taskbar_item_t *item, const char *name,
                         uint32_t *icon, int width, int height);
void taskbar_set_running(taskbar_t *taskbar, taskbar_item_t *item, bool running);
void taskbar_set_active(taskbar_t *taskbar, taskbar_item_t *item);
void taskbar_set_badge(taskbar_item_t *item, int count);
void taskbar_clear_badges(taskbar_t *taskbar);

/*
 * Pin management
 */
void taskbar_pin_app(taskbar_t *taskbar, const char *app_id);
void taskbar_unpin_app(taskbar_t *taskbar, const char *app_id);
bool taskbar_is_pinned(taskbar_t *taskbar, const char *app_id);
list_t *taskbar_get_pinned(taskbar_t *taskbar);

/*
 * System tray
 */
systray_item_t *taskbar_add_systray(taskbar_t *taskbar, const char *name,
                                     uint32_t *icon, int width, int height,
                                     void (*on_click)(void *), void *data);
void taskbar_remove_systray(taskbar_t *taskbar, systray_item_t *item);

/*
 * Visibility
 */
void taskbar_show(taskbar_t *taskbar);
void taskbar_hide(taskbar_t *taskbar);
void taskbar_toggle(taskbar_t *taskbar);
bool taskbar_is_visible(taskbar_t *taskbar);

/*
 * Position
 */
void taskbar_set_position(taskbar_t *taskbar, taskbar_position_t position);
taskbar_position_t taskbar_get_position(taskbar_t *taskbar);

/*
 * Auto-hide
 */
void taskbar_set_auto_hide(taskbar_t *taskbar, bool enable);
bool taskbar_get_auto_hide(taskbar_t *taskbar);

/*
 * Updates
 */
void taskbar_update_clock(taskbar_t *taskbar);
void taskbar_refresh(taskbar_t *taskbar);
void taskbar_on_app_opened(taskbar_t *taskbar, window_t *win);
void taskbar_on_app_closed(taskbar_t *taskbar, window_t *win);
void taskbar_on_app_focus(taskbar_t *taskbar, window_t *win);

/*
 * Layout calculations
 */
int taskbar_calc_item_x(taskbar_t *taskbar, taskbar_item_t *item);
int taskbar_calc_item_y(taskbar_t *taskbar);
int taskbar_calc_systray_x(taskbar_t *taskbar);

/*
 * Drawing
 */
void taskbar_paint(taskbar_t *taskbar, painter_t *painter,
                   int x, int y, int width, int height);
void taskbar_paint_item(taskbar_t *taskbar, painter_t *painter,
                        taskbar_item_t *item, int x, int y, int size);
void taskbar_paint_clock(taskbar_t *taskbar, painter_t *painter,
                         int x, int y, int width, int height);
void taskbar_paint_systray(taskbar_t *taskbar, painter_t *painter,
                           int x, int y);

/*
 * Hit testing
 */
taskbar_item_t *taskbar_hit_test(taskbar_t *taskbar, int x, int y);
systray_item_t *taskbar_systray_hit_test(taskbar_t *taskbar, int x, int y);

/*
 * Animation
 */
void taskbar_start_animation(taskbar_t *taskbar, int target_offset);
void taskbar_update_animation(taskbar_t *taskbar);
void taskbar_cancel_animation(taskbar_t *taskbar);

#endif /* __TASKBAR_H */
