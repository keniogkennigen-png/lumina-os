/*
 * LuminaOS Application Framework Header
 * Base application infrastructure for native apps
 */

#ifndef __APP_FRAMEWORK_H
#define __APP_FRAMEWORK_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "kernel/libc/list.h"
#include "desktop/ui/components/window.h"

/*
 * Application states
 */
typedef enum {
    APP_STATE_STOPPED = 0,
    APP_STATE_RUNNING = 1,
    APP_STATE_PAUSED = 2,
    APP_STATE_SUSPENDED = 3
} app_state_t;

/*
 * Application window configuration
 */
typedef struct {
    char *title;
    int x, y;
    int width, height;
    uint32_t style;
    bool resizable;
    bool maximizable;
    bool minimizable;
    bool closable;
} app_window_config_t;

/*
 * Application information
 */
typedef struct {
    const char *app_id;
    const char *name;
    const char *version;
    const char *description;
    const char *author;
    const char *license;
    const char *icon_path;
    const char *category;
    app_window_config_t *window_config;
    bool system_app;
    bool background_app;
} app_info_t;

/*
 * Application instance
 */
typedef struct app_instance {
    const char *app_id;
    uint32_t instance_id;
    app_state_t state;
    int argc;
    char **argv;
    window_t *window;
    void *private_data;
    void *(*main_func)(struct app_instance *, int, char **);
    list_t running_list;
    list_t event_queue;
    bool dark_mode;
    uint32_t theme_color;
} app_instance_t;

/*
 * Application entry in registry
 */
typedef struct {
    app_info_t *info;
    app_state_t state;
    app_instance_t *instance;
    list_t list;
} app_entry_t;

/*
 * Application registry
 */
typedef struct {
    list_t apps;
    list_t running_apps;
    size_t app_count;
    uint32_t next_app_id;
    spinlock_t lock;
} app_registry_t;

/*
 * Application events
 */
typedef struct {
    uint32_t type;
    int x, y;
    int width, height;
    uint32_t key_code;
    uint32_t modifiers;
    int button;
    bool pressed;
    int delta;
    void *data;
    size_t data_size;
} app_event_t;

/*
 * Application message (IPC)
 */
typedef struct {
    const char *from;
    const char *to;
    uint32_t message_id;
    void *data;
    size_t size;
    uint64_t timestamp;
} app_message_t;

/*
 * Application lifecycle callbacks
 */
typedef int (*app_init_t)(app_instance_t *instance, int argc, char **argv);
typedef void (*app_main_t)(app_instance_t *instance, int argc, char **argv);
typedef void (*app_cleanup_t)(app_instance_t *instance);
typedef int (*app_event_handler_t)(app_instance_t *instance, app_event_t *event);
typedef void (*app_paint_t)(app_instance_t *instance, painter_t *painter,
                            int x, int y, int width, int height);
typedef int (*app_message_handler_t)(app_instance_t *instance, app_message_t *msg);

/*
 * Application operations
 */
typedef struct {
    app_init_t init;
    app_main_t main;
    app_cleanup_t cleanup;
    app_event_handler_t event_handler;
    app_paint_t paint;
    app_message_handler_t message_handler;
} app_ops_t;

/*
 * Application framework initialization
 */
int app_framework_init(void);

/*
 * Register an application
 */
int app_register(app_info_t *info);

/*
 * Launch an application
 */
app_instance_t *app_launch(const char *app_id, int argc, char **argv);

/*
 * Terminate an application
 */
int app_terminate(app_instance_t *instance);

/*
 * Send event to application
 */
int app_send_event(app_instance_t *instance, app_event_t *event);

/*
 * Get running applications
 */
size_t app_get_running(app_instance_t **instances, size_t max_count);

/*
 * Focus application
 */
int app_focus(app_instance_t *instance);

/*
 * Get foreground application
 */
app_instance_t *app_get_foreground(void);

/*
 * Paint handler
 */
void app_on_paint(app_instance_t *instance, painter_t *painter,
                  int x, int y, int width, int height);

/*
 * App-to-app communication
 */
int app_send_message(app_instance_t *from, app_instance_t *to,
                     uint32_t message_id, void *data, size_t size);

/*
 * Get application info
 */
app_info_t *app_get_info(const char *app_id);

/*
 * Get application count
 */
size_t app_get_count(void);

/*
 * Macro for registering applications
 */
#define APP_REGISTER(app_id, name, version, description, author, license, category) \
    static app_info_t app_info_##app_id = { \
        .app_id = #app_id, \
        .name = name, \
        .version = version, \
        .description = description, \
        .author = author, \
        .license = license, \
        .category = category, \
        .icon_path = "/usr/share/icons/" #app_id ".png", \
        .system_app = false, \
        .background_app = false, \
        .window_config = NULL, \
    }; \
    static void __app_init_##app_id(void) __attribute__((constructor)); \
    static void __app_init_##app_id(void) { \
        app_register(&app_info_##app_id); \
    }

#endif /* __APP_FRAMEWORK_H */
