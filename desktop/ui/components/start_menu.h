/*
 * LuminaOS Start Menu Header
 * Windows 11 style Start menu with pinned apps and recommendations
 */

#ifndef __START_MENU_H
#define __START_MENU_H

#include <stdint.h>
#include <stdbool.h>
#include "kernel/libc/list.h"
#include "window.h"

/*
 * Start menu section types
 */
typedef enum {
    SECTION_PINNED = 0,
    SECTION_RECOMMENDED,
    SECTION_SEARCH,
    SECTION_POWER
} start_menu_section_t;

/*
 * Start menu item
 */
typedef struct {
    char app_id[64];
    char name[128];
    char description[256];
    uint32_t *icon;
    int icon_width;
    int icon_height;
    window_t *window;
    bool running;
    time_t last_used;
    list_t list;
} start_menu_item_t;

/*
 * Start menu section
 */
typedef struct {
    start_menu_section_t type;
    char title[64];
    list_t items;
    int visible_count;
    void (*on_item_click)(start_menu_item_t *item, void *data);
    void *callback_data;
} start_menu_section_t;

/*
 * Search box state
 */
typedef struct {
    bool focused;
    bool typing;
    char query[256];
    list_t results;
    int selected_result;
    bool show_keyboard;
} search_state_t;

/*
 * User profile
 */
typedef struct {
    char name[128];
    uint32_t *avatar;
    int avatar_width;
    int avatar_height;
    bool locked;
    bool signed_in;
} user_profile_t;

/*
 * Power menu
 */
typedef enum {
    POWER_SLEEP = 0,
    POWER_SHUTDOWN,
    POWER_RESTART,
    POWER_LOCK,
    POWER_SIGN_OUT
} power_action_t;

/*
 * Start menu structure
 */
typedef struct {
    window_t *window;

    /* Size and layout */
    int width;
    int height;
    int item_size;
    int item_spacing;
    int column_count;
    int row_count;

    /* Sections */
    start_menu_section_t sections[4];
    int section_count;

    /* Search */
    search_state_t search;

    /* User profile */
    user_profile_t user;

    /* Pinned items */
    list_t pinned_items;
    int pinned_count;

    /* Recommended items */
    list_t recommended_items;
    int recommended_count;

    /* Recently used */
    list_t recent_items;
    int recent_count;

    /* State */
    bool visible;
    bool animating;
    int animation_offset;
    animation_type_t animation_type;
    int selected_item;
    int selected_section;

    /* Theme */
    bool dark_mode;
    bool show_recommended_section;
    bool show_recent_files;
    int max_recommended_items;
    int max_pinned_items;
} start_menu_t;

/*
 * Start menu configuration
 */
typedef struct {
    int width;
    int height;
    int item_size;
    int column_count;
    int row_count;
    int max_pinned_items;
    int max_recommended_items;
    bool show_recommended_section;
    bool show_recent_files;
    bool dark_mode;
    bool search_on_type;
} start_menu_config_t;

/*
 * Start menu functions
 */
start_menu_t *start_menu_create(window_t *parent);
void start_menu_destroy(start_menu_t *menu);

/*
 * Configuration
 */
void start_menu_load_config(start_menu_t *menu, start_menu_config_t *config);
void start_menu_save_config(start_menu_t *menu, start_menu_config_t *config);

/*
 * Visibility
 */
void start_menu_show(start_menu_t *menu);
void start_menu_hide(start_menu_t *menu);
void start_menu_toggle(start_menu_t *menu);
bool start_menu_is_visible(start_menu_t *menu);

/*
 * Position
 */
void start_menu_position(start_menu_t *menu);
void start_menu_set_position(start_menu_t *menu, int x, int y);

/*
 * Item management
 */
start_menu_item_t *start_menu_add_pinned(start_menu_t *menu, const char *app_id,
                                          const char *name, uint32_t *icon,
                                          int width, int height);
void start_menu_remove_pinned(start_menu_t *menu, start_menu_item_t *item);
void start_menu_reorder_pinned(start_menu_t *menu, start_menu_item_t *item,
                                int new_position);
list_t *start_menu_get_pinned(start_menu_t *menu);

/*
 * Recommended items
 */
void start_menu_update_recommended(start_menu_t *menu);
void start_menu_add_recommended(start_menu_t *menu, const char *app_id,
                                 const char *name, uint32_t *icon,
                                 int width, int height);
void start_menu_clear_recommended(start_menu_t *menu);

/*
 * Search
 */
void start_menu_focus_search(start_menu_t *menu);
void start_menu_blur_search(start_menu_t *menu);
void start_menu_search(start_menu_t *menu, const char *query);
void start_menu_clear_search(start_menu_t *menu);
bool start_menu_is_search_focused(start_menu_t *menu);

/*
 * User profile
 */
void start_menu_set_user_name(start_menu_t *menu, const char *name);
void start_menu_set_user_avatar(start_menu_t *menu, uint32_t *data,
                                 int width, int height);
void start_menu_set_user_locked(start_menu_t *menu, bool locked);
void start_menu_set_user_signed_in(start_menu_t *menu, bool signed_in);

/*
 * Power menu
 */
void start_menu_show_power_menu(start_menu_t *menu);
void start_menu_hide_power_menu(start_menu_t *menu);
void start_menu_power_action(start_menu_t *menu, power_action_t action);

/*
 * Selection
 */
void start_menu_select_item(start_menu_t *menu, int index);
void start_menu_select_next(start_menu_t *menu);
void start_menu_select_prev(start_menu_t *menu);
void start_menu_select_up(start_menu_t *menu);
void start_menu_select_down(start_menu_t *menu);
void start_menu_activate_selected(start_menu_t *menu);
int start_menu_get_selected(start_menu_t *menu);

/*
 * Keyboard navigation
 */
void start_menu_navigate(start_menu_t *menu, key_event_t *key);
void start_menu_handle_key(start_menu_t *menu, key_event_t *key);

/*
 * Painting
 */
void start_menu_paint(start_menu_t *menu, painter_t *painter,
                      int x, int y, int width, int height);
void start_menu_paint_item(start_menu_t *menu, painter_t *painter,
                           start_menu_item_t *item, int x, int y,
                           int width, int height, bool selected);
void start_menu_paint_search(start_menu_t *menu, painter_t *painter,
                             int x, int y, int width, int height);
void start_menu_paint_user(start_menu_t *menu, painter_t *painter,
                           int x, int y, int width, int height);
void start_menu_paint_power(start_menu_t *menu, painter_t *painter,
                            int x, int y, int width, int height);

/*
 * Hit testing
 */
start_menu_item_t *start_menu_hit_test(start_menu_t *menu, int x, int y);
start_menu_section_t *start_menu_hit_section(start_menu_t *menu, int x, int y);

/*
 * Animation
 */
void start_menu_start_animation(start_menu_t *menu, animation_type_t type);
void start_menu_update_animation(start_menu_t *menu);
void start_menu_cancel_animation(start_menu_t *menu);

/*
 * Theming
 */
void start_menu_set_dark_mode(start_menu_t *menu, bool enable);
void start_menu_set_theme_color(start_menu_t *menu, uint32_t color);

#endif /* __START_MENU_H */
