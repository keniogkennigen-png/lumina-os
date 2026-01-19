/*
 * LuminaOS Desktop Compositor Header
 * Window compositing engine with Windows 11 Fluent Design
 */

#ifndef __COMPOSITOR_H
#define __COMPOSITOR_H

#include <stdint.h>
#include <stdbool.h>
#include "kernel/libc/list.h"
#include "desktop/ui/components/window.h"
#include "desktop/ui/components/taskbar.h"
#include "desktop/ui/components/start_menu.h"

/*
 * Compositor modes
 */
typedef enum {
    COMPOSITOR_MODE_DESKTOP = 0,
    COMPOSITOR_MODE_LOCKED = 1,
    COMPOSITOR_MODE_FULLSCREEN = 2,
    COMPOSITOR_MODE_PRESENTATION = 3
} compositor_mode_t;

/*
 * Event types
 */
typedef enum {
    EVENT_NONE = 0,
    EVENT_WINDOW_CREATED,
    EVENT_WINDOW_DESTROYED,
    EVENT_WINDOW_FOCUS,
    EVENT_WINDOW_MOVE,
    EVENT_WINDOW_RESIZE,
    EVENT_KEY_PRESS,
    EVENT_KEY_RELEASE,
    EVENT_MOUSE_MOVE,
    EVENT_MOUSE_BUTTON,
    EVENT_MOUSE_WHEEL,
    EVENT_TIMER,
    EVENT_QUIT
} event_type_t;

/*
 * Key event
 */
typedef struct {
    event_type_t type;
    uint8_t key_code;
    uint8_t scan_code;
    bool pressed;
    bool repeat;
    uint8_t modifiers;
} key_event_t;

/*
 * Mouse event
 */
typedef struct {
    event_type_t type;
    int x;
    int y;
    int button;
    bool pressed;
    int delta;
} mouse_event_t;

/*
 * Generic event
 */
typedef struct {
    event_type_t type;
    union {
        key_event_t key;
        mouse_event_t mouse;
        window_t *window;
        struct {
            int x, y;
        };
        struct {
            int width, height;
        };
        int timer_id;
    };
} event_t;

/*
 * Damage region
 */
typedef struct {
    int x, y;
    int width, height;
    list_t list;
} damage_region_t;

/*
 * Compositor state
 */
typedef struct {
    bool initialized;
    bool running;
    compositor_mode_t mode;

    window_t *focused_window;
    window_t *active_window;
    window_t *root_window;
    window_t *overlay;
    taskbar_t *taskbar;
    start_menu_t *start_menu;

    framebuffer_info_t fb_info;

    /* Drag state */
    bool dragging;
    window_t *drag_window;
    int drag_start_x, drag_start_y;
    int drag_win_x, drag_win_y;

    /* Resize state */
    bool resizing;
    window_t *resize_window;
    int resize_start_x, resize_start_y;
    int resize_win_width, resize_win_height;
    uint32_t resize_edge;
} compositor_state_t;

/*
 * Timer IDs
 */
#define TIMER_ANIMATION     1
#define TIMER_CURSOR_BLINK  2

/*
 * Resize edges
 */
#define EDGE_LEFT           0x01
#define EDGE_RIGHT          0x02
#define EDGE_TOP            0x04
#define EDGE_BOTTOM         0x08
#define EDGE_TOPLEFT        0x05
#define EDGE_TOPRIGHT       0x06
#define EDGE_BOTTOMLEFT     0x09
#define EDGE_BOTTOMRIGHT    0x0A

/*
 * Mouse button definitions
 */
#define MOUSE_BUTTON_LEFT   0
#define MOUSE_BUTTON_RIGHT  1
#define MOUSE_BUTTON_MIDDLE 2
#define MOUSE_BUTTON_X1     3
#define MOUSE_BUTTON_X2     4

/*
 * Mouse event types
 */
typedef enum {
    MOUSE_MOVE = 0,
    MOUSE_BUTTON_DOWN,
    MOUSE_BUTTON_UP,
    MOUSE_WHEEL
} mouse_event_type_t;

/*
 * Cursor shapes
 */
typedef enum {
    CURSOR_ARROW = 0,
    CURSOR_IBEAM,
    CURSOR_WAIT,
    CURSOR_CROSS,
    CURSOR_UPARROW,
    CURSOR_SIZENWSE,
    CURSOR_SIZENESW,
    CURSOR_SIZEWE,
    CURSOR_SIZENS,
    CURSOR_SIZEALL,
    CURSOR_NO,
    CURSOR_HAND,
    CURSOR_HELP
} cursor_shape_t;

/*
 * Compositor initialization
 */
int compositor_init(framebuffer_info_t *fb_info);
void compositor_shutdown(void);

/*
 * Main loop
 */
void compositor_run(void);

/*
 * Event handling
 */
void compositor_handle_events(void);

/*
 * Rendering
 */
void compositor_render(void);
void compositor_update_animations(void);

/*
 * Damage tracking
 */
void compositor_damage_region(int x, int y, int width, int height);
void compositor_damage_all(void);
void compositor_damage_window(window_t *win);

/*
 * Event handlers
 */
void compositor_on_window_created(window_t *win);
void compositor_on_window_destroyed(window_t *win);
void compositor_on_window_focus(window_t *win);
void compositor_on_window_move(window_t *win, int x, int y);
void compositor_on_window_resize(window_t *win, int width, int height);
void compositor_on_key_press(key_event_t *key);
void compositor_on_key_release(key_event_t *key);
void compositor_on_mouse_move(int x, int y);
void compositor_on_mouse_button(int button, bool pressed);
void compositor_on_mouse_wheel(int delta);
void compositor_on_timer(int timer_id);

/*
 * Window management
 */
void compositor_toggle_start_menu(void);
void compositor_task_switch(void);

/*
 * Overlay management
 */
void compositor_show_overlay(window_t *overlay);
void compositor_hide_overlay(void);

/*
 * Mode control
 */
void compositor_set_mode(compositor_mode_t mode);

/*
 * State access
 */
compositor_state_t *compositor_get_state(void);

/*
 * Event queue functions
 */
int event_queue_init(void);
int event_queue_push(event_t *event);
int event_queue_pop(event_t *event);

/*
 * Cursor functions
 */
void cursor_init(framebuffer_info_t *fb_info);
void cursor_set_position(int x, int y);
void cursor_get_position(int *x, int *y);
void cursor_set_shape(cursor_shape_t shape);
void cursor_toggle_blink(void);

/*
 * External declarations
 */
extern compositor_state_t compositor;

#endif /* __COMPOSITOR_H */
