/*
 * LuminaOS Application Framework
 * Base application infrastructure for native apps
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include "apps/app_framework.h"
#include "kernel/mm/memory.h"
#include "kernel/vfs/vfs.h"

/* Application registry */
static app_registry_t *app_registry = NULL;

/* Application state */
static app_state_t *current_app = NULL;
static app_state_t *foreground_app = NULL;

/* Application events */
#define APP_EVENT_PAINT        1
#define APP_EVENT_KEYDOWN      2
#define APP_EVENT_KEYUP        3
#define APP_EVENT_MOUSEDOWN    4
#define APP_EVENT_MOUSEUP      5
#define APP_EVENT_MOUSEMOVE    6
#define APP_EVENT_RESIZE       7
#define APP_EVENT_CLOSE        8
#define APP_EVENT_FOCUS        9
#define APP_EVENT_BLUR         10
#define APP_EVENT_TIMER        11

/*
 * Initialize application framework
 */
int app_framework_init(void) {
    app_registry = kmalloc(sizeof(app_registry_t));
    if (!app_registry) {
        return -1;
    }

    memset(app_registry, 0, sizeof(app_registry_t));
    INIT_LIST_HEAD(&app_registry->apps);
    INIT_LIST_HEAD(&app_registry->running_apps);
    app_registry->app_count = 0;
    app_registry->next_app_id = 1;

    return 0;
}

/*
 * Register an application
 */
int app_register(app_info_t *info) {
    if (!app_registry || !info) {
        return -1;
    }

    app_entry_t *entry = kmalloc(sizeof(app_entry_t));
    if (!entry) {
        return -1;
    }

    entry->info = info;
    entry->state = APP_STATE_STOPPED;
    entry->instance = NULL;
    entry->next = NULL;

    list_add(&entry->list, &app_registry->apps);
    app_registry->app_count++;

    return 0;
}

/*
 * Launch an application
 */
app_instance_t *app_launch(const char *app_id, int argc, char **argv) {
    if (!app_registry || !app_id) {
        return NULL;
    }

    /* Find application */
    app_entry_t *entry;
    list_for_each(entry, &app_registry->apps) {
        if (strcmp(entry->info->app_id, app_id) == 0) {
            break;
        }
        entry = NULL;
    }

    if (!entry || !entry->info->main) {
        return NULL;
    }

    /* Create instance */
    app_instance_t *instance = kmalloc(sizeof(app_instance_t));
    if (!instance) {
        return NULL;
    }

    memset(instance, 0, sizeof(app_instance_t));
    instance->app_id = app_id;
    instance->state = APP_STATE_RUNNING;
    instance->argc = argc;
    instance->argv = argv;
    instance->window = NULL;
    instance->instance_id = app_registry->next_app_id++;
    instance->main_func = entry->info->main;

    /* Initialize application */
    if (entry->info->init) {
        if (entry->info->init(instance, argc, argv) < 0) {
            kfree(instance);
            return NULL;
        }
    }

    /* Create window if specified */
    if (entry->info->window_config) {
        instance->window = window_create(
            entry->info->window_config->title,
            entry->info->window_config->x,
            entry->info->window_config->y,
            entry->info->window_config->width,
            entry->info->window_config->height
        );

        if (instance->window) {
            window_set_style(instance->window, entry->info->window_config->style);
            window_set_theme_color(instance->window, COLOR_ACCENT_BLUE);
            window_enable_dark_mode(instance->window, true);
            window_show(instance->window);
        }
    }

    /* Add to running apps */
    list_add(&instance->running_list, &app_registry->running_apps);

    /* Run main function */
    if (instance->main_func) {
        instance->main_func(instance, argc, argv);
    }

    return instance;
}

/*
 * Terminate an application
 */
int app_terminate(app_instance_t *instance) {
    if (!instance || instance->state != APP_STATE_RUNNING) {
        return -1;
    }

    instance->state = APP_STATE_STOPPED;

    /* Call cleanup */
    app_entry_t *entry;
    list_for_each(entry, &app_registry->apps) {
        if (strcmp(entry->info->app_id, instance->app_id) == 0) {
            if (entry->info->cleanup) {
                entry->info->cleanup(instance);
            }
            break;
        }
    }

    /* Destroy window */
    if (instance->window) {
        window_destroy(instance->window);
    }

    /* Remove from running list */
    list_del(&instance->running_list);

    /* Free resources */
    kfree(instance);

    return 0;
}

/*
 * Send event to application
 */
int app_send_event(app_instance_t *instance, app_event_t *event) {
    if (!instance || !event) {
        return -1;
    }

    app_entry_t *entry;
    list_for_each(entry, &app_registry->apps) {
        if (strcmp(entry->info->app_id, instance->app_id) == 0) {
            if (entry->info->event_handler) {
                return entry->info->event_handler(instance, event);
            }
            break;
        }
    }

    return 0;
}

/*
 * Get running applications
 */
size_t app_get_running(app_instance_t **instances, size_t max_count) {
    if (!app_registry || !instances || max_count == 0) {
        return 0;
    }

    size_t count = 0;
    app_instance_t *instance;

    list_for_each(instance, &app_registry->running_apps) {
        if (count >= max_count) {
            break;
        }
        instances[count++] = instance;
    }

    return count;
}

/*
 * Focus application
 */
int app_focus(app_instance_t *instance) {
    if (!instance || instance->state != APP_STATE_RUNNING) {
        return -1;
    }

    foreground_app = instance;

    if (instance->window) {
        window_focus(instance->window);
    }

    return 0;
}

/*
 * Get foreground application
 */
app_instance_t *app_get_foreground(void) {
    return foreground_app;
}

/*
 * Application paint handler
 */
void app_on_paint(app_instance_t *instance, painter_t *painter,
                  int x, int y, int width, int height) {
    if (!instance || !painter) {
        return;
    }

    /* Fill background */
    uint32_t bg_color = COLOR_DARK_BACKGROUND;
    if (instance->dark_mode) {
        bg_color = COLOR_DARK_BACKGROUND;
    } else {
        bg_color = COLOR_LIGHT_BACKGROUND;
    }

    renderer_fill_rect(x, y, width, height, bg_color);

    /* Call application paint handler */
    app_entry_t *entry;
    list_for_each(entry, &app_registry->apps) {
        if (strcmp(entry->info->app_id, instance->app_id) == 0) {
            if (entry->info->paint) {
                entry->info->paint(instance, painter, x, y, width, height);
            }
            break;
        }
    }
}

/*
 * App-to-app communication
 */
int app_send_message(app_instance_t *from, app_instance_t *to,
                     uint32_t message_id, void *data, size_t size) {
    if (!from || !to || from->state != APP_STATE_RUNNING ||
        to->state != APP_STATE_RUNNING) {
        return -1;
    }

    app_message_t msg;
    msg.from = from->app_id;
    msg.to = to->app_id;
    msg.message_id = message_id;
    msg.data = data;
    msg.size = size;
    msg.timestamp = 0;

    /* Call message handler */
    app_entry_t *entry;
    list_for_each(entry, &app_registry->apps) {
        if (strcmp(entry->info->app_id, to->app_id) == 0) {
            if (entry->info->message_handler) {
                return entry->info->message_handler(to, &msg);
            }
            break;
        }
    }

    return 0;
}

/*
 * Get application info
 */
app_info_t *app_get_info(const char *app_id) {
    if (!app_id) {
        return NULL;
    }

    app_entry_t *entry;
    list_for_each(entry, &app_registry->apps) {
        if (strcmp(entry->info->app_id, app_id) == 0) {
            return entry->info;
        }
    }

    return NULL;
}

/*
 * Get application count
 */
size_t app_get_count(void) {
    return app_registry ? app_registry->app_count : 0;
}
