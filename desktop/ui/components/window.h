/*
 * LuminaOS Window Header
 * Windows 11 style window management
 */

#ifndef __WINDOW_H
#define __WINDOW_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "kernel/libc/list.h"
#include "desktop/ui/colors.h"
#include "desktop/ui/renderer/renderer.h"

/*
 * Window styles
 */
#define WINDOW_STYLE_BORDERLESS    0x00000000
#define WINDOW_STYLE_CLIENT        0x00000001
#define WINDOW_STYLE_CAPTION       0x00000002
#define WINDOW_STYLE_CLOSE         0x00000004
#define WINDOW_STYLE_MINIMIZE      0x00000008
#define WINDOW_STYLE_MAXIMIZE      0x00000010
#define WINDOW_STYLE_RESIZE        0x00000020
#define WINDOW_STYLE_SYSMENU       0x00000040
#define WINDOW_STYLE_DROPSHADOW    0x00000080
#define WINDOW_STYLE_ACRYLIC       0x00000100
#define WINDOW_STYLE_MICA          0x00000200
#define WINDOW_STYLE_TRANSPARENT   0x00000400

/*
 * Window states
 */
typedef enum {
    WINDOW_STATE_NORMAL = 0,
    WINDOW_STATE_MINIMIZED,
    WINDOW_STATE_MAXIMIZED,
    WINDOW_STATE_FULLSCREEN,
    WINDOW_STATE_MODAL
} window_state_t;

/*
 * Window type flags
 */
typedef enum {
    WINDOW_TYPE_NORMAL = 0,
    WINDOW_TYPE_TOOL,
    WINDOW_TYPE_DIALOG,
    WINDOW_TYPE_POPUP,
    WINDOW_TYPE_SPLASH
} window_type_t;

/*
 * Z-order levels
 */
typedef enum {
    Z_ORDER_BOTTOM = 0,
    Z_ORDER_NORMAL = 1,
    Z_ORDER_TOP = 2,
    Z_ORDER_TOPMOST = 3
} z_order_t;

/*
 * Animation types
 */
typedef enum {
    ANIMATION_NONE = 0,
    ANIMATION_FADE_IN,
    ANIMATION_FADE_OUT,
    ANIMATION_SLIDE_LEFT,
    ANIMATION_SLIDE_RIGHT,
    ANIMATION_SLIDE_UP,
    ANIMATION_SLIDE_DOWN,
    ANIMATION_SCALE,
    ANIMATION_RESIZE
} animation_type_t;

/*
 * Animation state
 */
typedef struct {
    animation_type_t type;
    uint64_t start_time;
    uint32_t duration;
    float from_value;
    float to_value;
    float current_value;
    bool active;
    bool complete;
} animation_state_t;

/*
 * Window properties
 */
typedef struct {
    /* Client area */
    int client_x;
    int client_y;
    int client_width;
    int client_height;

    /* Window icon */
    uint32_t *icon_data;
    int icon_width;
    int icon_height;

    /* Theme */
    bool dark_mode;
    uint32_t theme_color;
    float acrylic_opacity;
    bool show_acrylic;
} window_properties_t;

/*
 * Window callbacks
 */
typedef void (*window_event_callback_t)(window_t *win, void *data);
typedef void (*window_paint_callback_t)(window_t *win, painter_t *painter,
                                         int x, int y, int width, int height);

/*
 * Window structure
 */
struct window {
    /* Window ID */
    uint32_t id;
    char title[WINDOW_MAX_TITLE];

    /* Position and size */
    int x, y;
    int width, height;

    /* Minimum/maximum size */
    int min_width, min_height;
    int max_width, max_height;

    /* Style and state */
    uint32_t style;
    window_state_t state;
    window_type_t type;
    z_order_t z_order;

    /* Buffer */
    uint32_t *buffer;
    int buffer_width, buffer_height;
    size_t buffer_size;

    /* Parent/owner */
    window_t *parent;
    window_t *owner;

    /* Children */
    list_t children;

    /* Z-order list */
    list_t list;

    /* Callbacks */
    window_paint_callback_t on_paint;
    window_event_callback_t on_close;
    window_event_callback_t on_focus;
    window_event_callback_t on_blur;
    window_event_callback_t on_move;
    window_event_callback_t on_resize;
    window_event_callback_t on_key;
    window_event_callback_t on_mouse;
    void *callback_data;

    /* Theme and appearance */
    window_properties_t props;

    /* Animation state */
    animation_state_t animation;

    /* Visibility */
    bool visible;
    bool animating;

    /* Focus and capture */
    bool focused;
    bool captured;
    cursor_shape_t cursor_shape;

    /* Dirty region */
    bool dirty;
    int dirty_x, dirty_y, dirty_width, dirty_height;

    /* Client area offset */
    int caption_height;
    int border_size;

    /* DPI scaling */
    float dpi_scale;

    /* Private data */
    void *private_data;

    /* Reference count */
    uint32_t ref_count;
};

/*
 * Window manager state
 */
typedef struct {
    bool initialized;
    uint32_t next_window_id;
    window_t *focused_window;
    window_t *capture_window;
    list_t windows;
    list_t z_order_list;
    uint32_t default_caption_height;
    uint32_t default_border_size;
    float default_dpi_scale;
    bool dark_mode;
    uint32_t theme_color;
} window_manager_state_t;

/*
 * Window management functions
 */
int window_manager_init(void);
void window_manager_shutdown(void);
window_t *window_create_root(int width, int height);
window_t *window_create(const char *title, int x, int y, int width, int height);
void window_destroy(window_t *win);
void window_show(window_t *win);
void window_hide(window_t *win);
void window_set_position(window_t *win, int x, int y);
void window_move(window_t *win, int x, int y);
void window_resize(window_t *win, int width, int height);
void window_set_size(window_t *win, int width, int height);
void window_set_min_size(window_t *win, int width, int height);
void window_set_max_size(window_t *win, int width, int height);
void window_set_title(window_t *win, const char *title);
void window_set_style(window_t *win, uint32_t style);
void window_set_state(window_t *win, window_state_t state);
void window_set_z_order(window_t *win, z_order_t order);
void window_focus(window_t *win);
void window_capture_mouse(window_t *win);
void window_release_mouse(window_t *win);

/*
 * Window properties
 */
void window_set_theme_color(window_t *win, uint32_t color);
void window_enable_dark_mode(window_t *win, bool enable);
void window_enable_acrylic(window_t *win, bool enable, float opacity);
void window_set_icon(window_t *win, uint32_t *data, int width, int height);
void window_set_dpi_scale(window_t *win, float scale);

/*
 * Window hit testing
 */
bool window_contains_point(window_t *win, int x, int y);
bool window_hit_caption(window_t *win, int x, int y);
bool window_hit_client(window_t *win, int x, int y);
uint32_t window_hit_resize_edge(window_t *win, int x, int y);
cursor_shape_t window_get_resize_cursor(window_t *win, int x, int y);

/*
 * Window visibility
 */
bool window_is_visible(window_t *win);
void window_invalidate(window_t *win);
void window_invalidate_rect(window_t *win, int x, int y, int width, int height);
void window_update(window_t *win);

/*
 * Window buffer management
 */
int window_resize_buffer(window_t *win, int width, int height);
void window_mark_dirty(window_t *win, int x, int y, int width, int height);

/*
 * Window event sending
 */
void window_send_event(window_t *win, event_type_t type);
void window_send_paint(window_t *win, int x, int y, int width, int height);
void window_send_key(window_t *win, key_event_t *key, bool pressed);
void window_send_mouse(window_t *win, int x, int y, mouse_event_type_t type,
                       int button);

/*
 * Window animations
 */
void window_set_animation(window_t *win, animation_type_t type,
                          uint32_t duration, float from, float to);
void window_update_animations(window_t *win);
void window_cancel_animation(window_t *win);

/*
 * Window painting
 */
void window_begin_paint(window_t *win);
void window_end_paint(window_t *win);
void window_paint(window_t *win, painter_t *painter,
                  int x, int y, int width, int height);

/*
 * Window manager access
 */
window_manager_state_t *window_manager_get_state(void);

/*
 * External declarations
 */
extern window_manager_state_t window_manager;

#endif /* __WINDOW_H */
