/*
 * LuminaOS Web Browser Header
 * Minimal web browser with tabbed navigation
 */

#ifndef __BROWSER_H
#define __BROWSER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * Maximums
 */
#define MAX_TABS           16
#define MAX_LINKS          256
#define MAX_BOOKMARKS      64
#define MAX_HISTORY        256
#define MAX_URL_LENGTH     1024
#define MAX_TITLE_LENGTH   256

/*
 * Focus elements
 */
typedef enum {
    FOCUS_NONE = 0,
    FOCUS_URL_BAR,
    FOCUS_SEARCH_BAR,
    FOCUS_PAGE,
    FOCUS_TABS,
    FOCUS_BOOKMARKS
} focus_element_t;

/*
 * Page state
 */
typedef enum {
    PAGE_NONE = 0,
    PAGE_LOADING,
    PAGE_LOADED,
    PAGE_ERROR
} page_state_t;

/*
 * Parsed URL structure
 */
typedef struct {
    char scheme[16];
    char host[256];
    char path[512];
    char query[512];
    char fragment[256];
    int port;
} parsed_url_t;

/*
 * Link structure
 */
typedef struct {
    char url[MAX_URL_LENGTH];
    char text[256];
    int x, y;
    int width, height;
} link_t;

/*
 * Form field
 */
typedef struct {
    char name[128];
    char value[1024];
    char type[32];
} form_field_t;

/*
 * Form structure
 */
typedef struct {
    char action[512];
    char method[16];
    form_field_t fields[32];
    int field_count;
} form_t;

/*
 * History entry
 */
typedef struct {
    char url[MAX_URL_LENGTH];
    char title[MAX_TITLE_LENGTH];
} history_entry_t;

/*
 * Bookmark
 */
typedef struct {
    char url[MAX_URL_LENGTH];
    char title[MAX_TITLE_LENGTH];
} bookmark_t;

/*
 * Tab structure
 */
typedef struct {
    char url[MAX_URL_LENGTH];
    char title[MAX_TITLE_LENGTH];
    char user_agent[256];

    /* Page state */
    page_state_t state;
    bool loading;
    int progress;
    bool can_go_back;
    bool can_go_forward;

    /* Page content */
    char *page_data;
    size_t page_size;
    int scroll_offset;

    /* Parsed URL */
    parsed_url_t parsed_url;

    /* Links */
    link_t *links;
    size_t link_count;

    /* Forms */
    form_t *forms;
    size_t form_count;

    /* JavaScript context */
    void *js_context;
} browser_tab_t;

/*
 * Browser configuration
 */
typedef struct {
    char homepage[256];
    bool enable_javascript;
    bool load_images;
    bool enable_cookies;
    bool enable_plugins;
    int max_cache_size;
    char search_engine[128];
    bool private_browsing;
} browser_config_t;

/*
 * Browser state
 */
typedef struct {
    /* Tabs */
    browser_tab_t *tabs;
    size_t tab_count;
    size_t active_tab;

    /* URL bar */
    char url_buffer[MAX_URL_LENGTH];

    /* Focus */
    focus_element_t focused_element;

    /* Status */
    const char *status_message;

    /* Bookmarks */
    bookmark_t *bookmarks;
    size_t bookmark_count;

    /* History */
    history_entry_t history[MAX_HISTORY];
    size_t history_head;
    size_t history_count;

    /* Configuration */
    browser_config_t config;

    /* Home page */
    char home_url[256];

    /* Download queue */
    char *downloads[16];
    size_t download_count;

    /* Application reference */
    void *app;
} browser_t;

/*
 * Browser constants
 */
#define URL_BAR_HEIGHT     40
#define TAB_HEIGHT         32
#define TAB_MIN_WIDTH      100

/*
 * Function declarations
 */
int browser_init(browser_t *browser, int argc, char **argv);
void browser_main(browser_t *browser, int argc, char **argv);
void browser_cleanup(browser_t *browser);

/*
 * Tab management
 */
browser_tab_t *browser_create_tab(browser_t *browser);
int browser_close_tab(browser_t *browser, size_t index);
int browser_set_active_tab(browser_t *browser, size_t index);
browser_tab_t *browser_get_active_tab(browser_t *browser);

/*
 * Navigation
 */
int browser_navigate(browser_t *browser, const char *url);
int browser_reload(browser_t *browser);
void browser_stop(browser_t *browser);
int browser_go_back(browser_t *browser);
int browser_go_forward(browser_t *browser);

/*
 * URL handling
 */
void browser_parse_url(browser_t *browser, const char *url,
                       parsed_url_t *parsed);
void browser_resolve_url(browser_t *browser, const char *base,
                         const char *relative, char *result,
                         size_t result_size);
char *browser_url_encode(const char *str);
char *browser_url_decode(const char *str);

/*
 * Page loading
 */
int browser_load_page(browser_t *browser, browser_tab_t *tab);
int browser_load_internal_page(browser_t *browser, browser_tab_t *tab,
                               const char *page);
int browser_load_file(browser_t *browser, browser_tab_t *tab,
                      const char *filepath);
int browser_load_http(browser_t *browser, browser_tab_t *tab);
void browser_load_error(browser_t *browser, browser_tab_t *tab,
                        const char *error);
void browser_parse_html(browser_t *browser, browser_tab_t *tab);

/*
 * Link handling
 */
int browser_click_link(browser_t *browser, size_t link_index);
void browser_follow_link(browser_t *browser, const char *url);
void browser_download_link(browser_t *browser, const char *url);

/*
 * Bookmarks
 */
int browser_add_bookmark(browser_t *browser, const char *url,
                         const char *title);
int browser_remove_bookmark(browser_t *browser, const char *url);
bool browser_is_bookmarked(browser_t *browser, const char *url);
bookmark_t *browser_get_bookmarks(browser_t *browser, size_t *count);
void browser_load_bookmarks(browser_t *browser);
void browser_save_bookmarks(browser_t *browser);

/*
 * History
 */
void browser_add_history(browser_t *browser, const char *url,
                         const char *title);
history_entry_t *browser_get_history(browser_t *browser, size_t *count);
void browser_clear_history(browser_t *browser);

/*
 * Focus and input
 */
void browser_set_focus(browser_t *browser, focus_element_t element);
void browser_on_key(browser_t *browser, int key, bool pressed);
void browser_on_click(browser_t *browser, int x, int y);
void browser_on_scroll(browser_t *browser, int delta);
void browser_on_resize(browser_t *browser, int width, int height);

/*
 * Status
 */
void browser_set_status(browser_t *browser, const char *msg);
const char *browser_get_status(browser_t *browser);

/*
 * Display functions
 */
void browser_get_url_string(browser_t *browser, char *buf, size_t len);
void browser_get_title_string(browser_t *browser, char *buf, size_t len);

/*
 * Configuration
 */
void browser_load_config(browser_t *browser, browser_config_t *config);
void browser_save_config(browser_t *browser, browser_config_t *config);

/*
 * Paint function for UI integration
 */
void browser_paint(browser_t *browser, painter_t *painter,
                   int x, int y, int width, int height);

/*
 * Event handlers
 */
void browser_on_url_enter(browser_t *browser, const char *url);
void browser_on_search(browser_t *browser, const char *query);
void browser_on_tab_click(browser_t *browser, size_t tab_index);
void browser_on_back_click(browser_t *browser);
void browser_on_forward_click(browser_t *browser);
void browser_on_refresh_click(browser_t *browser);
void browser_on_stop_click(browser_t *browser);
void browser_on_home_click(browser_t *browser);
void browser_on_bookmarks_click(browser_t *browser);
void browser_on_menu_click(browser_t *browser, int x, int y);

/*
 * Downloads
 */
int browser_start_download(browser_t *browser, const char *url,
                           const char *filename);
void browser_cancel_download(browser_t *browser, size_t download_index);
void browser_show_downloads(browser_t *browser);

/*
 * Printing
 */
void browser_print_page(browser_t *browser);

/*
 * Find in page
 */
int browser_find(browser_t *browser, const char *query, bool case_sensitive);
void browser_find_next(browser_t *browser);
void browser_find_prev(browser_t *browser);
void browser_clear_find(browser_t *browser);

/*
 * Zoom
 */
void browser_zoom_in(browser_t *browser);
void browser_zoom_out(browser_t *browser);
void browser_zoom_reset(browser_t *browser);
void browser_set_zoom(browser_t *browser, float zoom);

/*
 * Security
 */
typedef enum {
    SECURITY_NONE = 0,
    SECURITY_INSECURE,
    SECURITY_SECURE,
    SECURITY_VERIFIED
} security_level_t;

security_level_t browser_get_security(browser_t *browser);
void browser_show_security_info(browser_t *browser);
void browser_manage_certificates(browser_t *browser);

/*
 * Cookies
 */
void browser_set_cookie(browser_t *browser, const char *domain,
                        const char *name, const char *value);
char *browser_get_cookie(browser_t *browser, const char *domain,
                         const char *name);
void browser_clear_cookies(browser_t *browser);
void browser_show_cookies(browser_t *browser);

/*
 * Cache
 */
void browser_clear_cache(browser_t *browser);
void browser_show_cache_info(browser_t *browser);
void browser_set_cache_size(browser_t *browser, size_t size);

/*
 * Private browsing
 */
void browser_start_private(browser_t *browser);
void browser_end_private(browser_t *browser);
bool browser_is_private(browser_t *browser);

/*
 * External declarations
 */
extern browser_t *browser_instance;

#endif /* __BROWSER_H */
