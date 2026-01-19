/*
 * LuminaOS Desktop Compositor
 * Window compositing engine with Windows 11 Fluent Design
 * Implements Acrylic/Mica materials and blur effects
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include "desktop/compositor/compositor.h"
#include "desktop/ui/renderer/renderer.h"
#include "kernel/drivers/framebuffer.h"
#include "kernel/mm/memory.h"

/* Compositor state */
static compositor_state_t compositor = {
    .initialized = false,
    .running = false,
    .mode = COMPOSITOR_MODE_DESKTOP,
    .focused_window = NULL,
    .active_window = NULL,
    .root_window = NULL,
    .overlay = NULL
};

/* Window list */
static list_t windows = LIST_INIT(windows);

/* Damage regions */
static list_t damage_regions = LIST_INIT(damage_regions);

/* Output refresh timer */
static uint64_t last_frame_time = 0;
static uint32_t target_fps = 60;
static uint32_t frame_time_us = 16667;  /* 60 FPS = 16.667ms */

/*
 * Initialize the compositor
 */
int compositor_init(framebuffer_info_t *fb_info) {
    if (compositor.initialized) {
        return -1;
    }

    /* Initialize window manager */
    if (window_manager_init() < 0) {
        return -1;
    }

    /* Initialize renderer */
    if (renderer_init(fb_info) < 0) {
        return -1;
    }

    /* Initialize blur engine for Acrylic effects */
    if (blur_init() < 0) {
        return -1;
    }

    /* Create root window */
    compositor.root_window = window_create_root(fb_info->width, fb_info->height);
    if (!compositor.root_window) {
        return -1;
    }

    /* Create taskbar */
    compositor.taskbar = taskbar_create(compositor.root_window);
    if (!compositor.taskbar) {
        return -1;
    }

    /* Create start menu (initially hidden) */
    compositor.start_menu = start_menu_create(compositor.root_window);
    if (!compositor.start_menu) {
        return -1;
    }

    /* Initialize cursor */
    cursor_init(fb_info);

    /* Set up damage tracking */
    INIT_LIST_HEAD(&damage_regions);

    compositor.fb_info = *fb_info;
    compositor.initialized = true;
    compositor.running = true;

    return 0;
}

/*
 * Shutdown the compositor
 */
void compositor_shutdown(void) {
    if (!compositor.initialized) {
        return;
    }

    compositor.running = false;

    /* Free all windows */
    list_t *entry, *tmp;
    list_for_each_safe(entry, tmp, &windows) {
        window_t *win = list_entry(entry, window_t, list);
        window_destroy(win);
    }

    /* Shutdown components */
    blur_shutdown();
    renderer_shutdown();
    window_manager_shutdown();

    compositor.initialized = false;
}

/*
 * Main compositor loop
 */
void compositor_run(void) {
    if (!compositor.initialized || !compositor.running) {
        return;
    }

    while (compositor.running) {
        uint64_t frame_start = get_tick_count();

        /* Handle pending events */
        compositor_handle_events();

        /* Update animations */
        compositor_update_animations();

        /* Render the scene */
        compositor_render();

        /* Wait for next frame */
        uint64_t frame_end = get_tick_count();
        uint64_t elapsed = frame_end - frame_start;

        if (elapsed < frame_time_us) {
            sleep_us(frame_time_us - elapsed);
        }
    }
}

/*
 * Handle compositor events
 */
void compositor_handle_events(void) {
    event_t event;

    while (event_queue_pop(&event)) {
        switch (event.type) {
        case EVENT_WINDOW_CREATED:
            compositor_on_window_created(event.window);
            break;

        case EVENT_WINDOW_DESTROYED:
            compositor_on_window_destroyed(event.window);
            break;

        case EVENT_WINDOW_FOCUS:
            compositor_on_window_focus(event.window);
            break;

        case EVENT_WINDOW_MOVE:
            compositor_on_window_move(event.window, event.x, event.y);
            break;

        case EVENT_WINDOW_RESIZE:
            compositor_on_window_resize(event.window, event.width, event.height);
            break;

        case EVENT_KEY_PRESS:
            compositor_on_key_press(event.key);
            break;

        case EVENT_KEY_RELEASE:
            compositor_on_key_release(event.key);
            break;

        case EVENT_MOUSE_MOVE:
            compositor_on_mouse_move(event.x, event.y);
            break;

        case EVENT_MOUSE_BUTTON:
            compositor_on_mouse_button(event.button, event.pressed);
            break;

        case EVENT_MOUSE_WHEEL:
            compositor_on_mouse_wheel(event.delta);
            break;

        case EVENT_TIMER:
            compositor_on_timer(event.timer_id);
            break;

        default:
            break;
        }
    }
}

/*
 * Render the composited scene
 */
void compositor_render(void) {
    /* Begin frame */
    renderer_begin_frame();

    /* Mark entire screen as damaged initially */
    compositor_damage_all();

    /* Process damage regions */
    list_t *entry;
    list_for_each(entry, &damage_regions) {
        damage_region_t *damage = list_entry(entry, damage_region_t, list);

        /* Render damage region */
        renderer_render_region(damage);
    }

    /* Clear damage regions */
    list_t *tmp;
    list_for_each_safe(entry, tmp, &damage_regions) {
        damage_region_t *damage = list_entry(entry, damage_region_t, list);
        list_del(entry);
        kfree(damage);
    }

    /* Render all windows in z-order */
    window_t *win;
    list_for_each_entry(win, &windows, list) {
        if (window_is_visible(win)) {
            renderer_render_window(win);
        }
    }

    /* Render overlay */
    if (compositor.overlay) {
        renderer_render_window(compositor.overlay);
    }

    /* Render cursor */
    renderer_render_cursor();

    /* End frame */
    renderer_end_frame();
}

/*
 * Update window animations
 */
void compositor_update_animations(void) {
    window_t *win;
    list_for_each_entry(win, &windows, list) {
        /* Update window animations */
        window_update_animations(win);

        /* Check for animation completion */
        if (win->animating) {
            compositor_damage_window(win);
        }
    }
}

/*
 * Add a damage region
 */
void compositor_damage_region(int x, int y, int width, int height) {
    damage_region_t *damage = kmalloc(sizeof(damage_region_t));
    if (!damage) {
        return;
    }

    damage->x = x;
    damage->y = y;
    damage->width = width;
    damage->height = height;

    list_add(&damage->list, &damage_regions);
}

/*
 * Mark entire screen as damaged
 */
void compositor_damage_all(void) {
    compositor_damage_region(0, 0, compositor.fb_info.width,
                             compositor.fb_info.height);
}

/*
 * Damage a specific window's area
 */
void compositor_damage_window(window_t *win) {
    compositor_damage_region(win->x, win->y, win->width, win->height);
}

/*
 * Event handlers
 */
void compositor_on_window_created(window_t *win) {
    list_add_tail(&win->list, &windows);
    window_set_z_order(win, Z_ORDER_NORMAL);
    compositor_damage_window(win);
}

void compositor_on_window_destroyed(window_t *win) {
    list_del(&win->list);
    if (compositor.focused_window == win) {
        compositor.focused_window = NULL;
    }
    if (compositor.active_window == win) {
        compositor.active_window = NULL;
    }
}

void compositor_on_window_focus(window_t *win) {
    if (compositor.focused_window == win) {
        return;
    }

    /* Bring to front */
    list_del(&win->list);
    list_add(&win->list, &windows);

    compositor.focused_window = win;

    /* Send focus event to window */
    window_send_event(win, EVENT_FOCUS_GAINED);
}

void compositor_on_window_move(window_t *win, int x, int y) {
    /* Damage old and new positions */
    compositor_damage_region(win->x, win->y, win->width, win->height);
    compositor_damage_region(x, y, win->width, win->height);

    win->x = x;
    win->y = y;
}

void compositor_on_window_resize(window_t *win, int width, int height) {
    /* Reallocate buffer if needed */
    window_resize_buffer(win, width, height);

    compositor_damage_window(win);
}

void compositor_on_key_press(key_event_t *key) {
    /* Pass to active window */
    if (compositor.active_window) {
        window_send_key(compositor.active_window, key, true);
    }

    /* Global shortcuts */
    switch (key->key_code) {
    case KEY_LWIN:
    case KEY_RWIN:
        /* Toggle start menu */
        compositor_toggle_start_menu();
        break;

    case KEY_TAB:
        /* Task switcher */
        compositor_task_switch();
        break;

    case KEY_ESCAPE:
        /* Close start menu if open */
        if (compositor.start_menu->visible) {
            start_menu_hide(compositor.start_menu);
        }
        break;
    }
}

void compositor_on_key_release(key_event_t *key) {
    /* Pass to active window */
    if (compositor.active_window) {
        window_send_key(compositor.active_window, key, false);
    }
}

void compositor_on_mouse_move(int x, int y) {
    cursor_set_position(x, y);

    /* Hit testing */
    window_t *hit = NULL;
    list_for_each_entry_reverse(hit, &windows, list) {
        if (window_contains_point(hit, x, y)) {
            break;
        }
    }

    /* Update cursor shape based on hit window */
    cursor_shape_t shape = CURSOR_ARROW;

    if (hit) {
        /* Check window borders for resize */
        cursor_shape_t resize = window_get_resize_cursor(hit, x, y);
        if (resize != CURSOR_ARROW) {
            shape = resize;
        } else {
            shape = hit->cursor_shape;
        }
    }

    cursor_set_shape(shape);

    /* Handle window dragging */
    if (compositor.dragging && compositor.drag_window) {
        int dx = x - compositor.drag_start_x;
        int dy = y - compositor.drag_start_y;
        window_move(compositor.drag_window,
                    compositor.drag_win_x + dx,
                    compositor.drag_win_y + dy);
    }

    /* Handle window resizing */
    if (compositor.resizing && compositor.resize_window) {
        int dx = x - compositor.resize_start_x;
        int dy = y - compositor.resize_start_y;
        window_resize(compositor.resize_window,
                      compositor.resize_win_width +
                          (compositor.resize_edge & EDGE_RIGHT ? dx : -dx),
                      compositor.resize_win_height +
                          (compositor.resize_edge & EDGE_BOTTOM ? dy : -dy));
    }

    /* Pass to window under cursor */
    if (hit && hit != compositor.root_window) {
        window_send_mouse(hit, x - hit->x, y - hit->y, MOUSE_MOVE, 0);
    }
}

void compositor_on_mouse_button(int button, bool pressed) {
    int x, y;
    cursor_get_position(&x, &y);

    if (pressed) {
        /* Find window under cursor */
        window_t *hit = NULL;
        list_for_each_entry_reverse(hit, &windows, list) {
            if (window_contains_point(hit, x, y)) {
                break;
            }
        }

        if (hit && hit != compositor.root_window) {
            /* Focus the window */
            compositor_on_window_focus(hit);

            /* Check for caption bar hit */
            if (window_hit_caption(hit, x - hit->x, y - hit->y)) {
                /* Start dragging */
                compositor.dragging = true;
                compositor.drag_window = hit;
                compositor.drag_start_x = x;
                compositor.drag_start_y = y;
                compositor.drag_win_x = hit->x;
                compositor.drag_win_y = hit->y;
            }

            /* Check for resize edge */
            uint32_t edge = window_hit_resize_edge(hit, x - hit->x, y - hit->y);
            if (edge) {
                compositor.resizing = true;
                compositor.resize_window = hit;
                compositor.resize_start_x = x;
                compositor.resize_start_y = y;
                compositor.resize_win_width = hit->width;
                compositor.resize_win_height = hit->height;
                compositor.resize_edge = edge;
            }

            /* Send mouse down */
            window_send_mouse(hit, x - hit->x, y - hit->y,
                              MOUSE_BUTTON_DOWN, button);
        }
    } else {
        /* Stop dragging/resizing */
        compositor.dragging = false;
        compositor.drag_window = NULL;
        compositor.resizing = false;
        compositor.resize_window = NULL;
    }
}

void compositor_on_mouse_wheel(int delta) {
    /* Pass to focused window */
    if (compositor.focused_window) {
        window_send_mouse(compositor.focused_window, 0, 0,
                          MOUSE_WHEEL, delta);
    }
}

void compositor_on_timer(int timer_id) {
    /* Handle compositor timers */
    switch (timer_id) {
    case TIMER_ANIMATION:
        compositor_update_animations();
        break;
    case TIMER_CURSOR_BLINK:
        cursor_toggle_blink();
        break;
    }
}

/*
 * Toggle start menu visibility
 */
void compositor_toggle_start_menu(void) {
    if (compositor.start_menu->visible) {
        start_menu_hide(compositor.start_menu);
    } else {
        start_menu_show(compositor.start_menu);
    }
}

/*
 * Task switcher
 */
void compositor_task_switch(void) {
    /* Cycle through windows */
    window_t *win = compositor.focused_window;
    if (!win) {
        list_for_each_entry(win, &windows, list) {
            if (window_is_visible(win)) {
                compositor_on_window_focus(win);
                break;
            }
        }
    } else {
        /* Find next window */
        list_t *entry = win->list.next;
        if (entry == &windows) {
            entry = windows.next;
        }

        while (entry != &windows) {
            window_t *next = list_entry(entry, window_t, list);
            if (window_is_visible(next)) {
                compositor_on_window_focus(next);
                break;
            }
            entry = entry->next;
        }
    }
}

/*
 * Show overlay
 */
void compositor_show_overlay(window_t *overlay) {
    compositor.overlay = overlay;
    compositor_damage_all();
}

/*
 * Hide overlay
 */
void compositor_hide_overlay(void) {
    compositor.overlay = NULL;
    compositor_damage_all();
}

/*
 * Set compositor mode
 */
void compositor_set_mode(compositor_mode_t mode) {
    compositor.mode = mode;
    compositor_damage_all();
}

/*
 * Get compositor state
 */
compositor_state_t *compositor_get_state(void) {
    return &compositor;
}
