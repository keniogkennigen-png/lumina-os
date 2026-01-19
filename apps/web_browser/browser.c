/*
 * LuminaOS Web Browser
 * Minimal web browser with tabbed navigation
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "apps/web_browser/browser.h"
#include "kernel/drivers/vga.h"
#include "kernel/mm/memory.h"

/* Browser instance */
static browser_t *browser_instance = NULL;

/* URL schemes */
static const char *url_schemes[] = {
    "http://",
    "https://",
    "ftp://",
    "file://",
    NULL
};

/*
 * Initialize browser
 */
int browser_init(browser_t *browser, int argc, char **argv) {
    if (!browser) {
        return -1;
    }

    memset(browser, 0, sizeof(browser_t));

    /* Set default values */
    browser->tabs = NULL;
    browser->tab_count = 0;
    browser->active_tab = 0;
    browser->focused_element = FOCUS_URL_BAR;

    /* Create initial tab */
    browser_tab_t *tab = browser_create_tab(browser);
    if (!tab) {
        return -1;
    }

    browser->tabs = tab;
    browser->tab_count = 1;
    browser->active_tab = 0;

    /* Set default home page */
    strncpy(browser->home_url, "lumina://newtab", sizeof(browser->home_url) - 1);

    /* Navigate to home page if URL provided */
    if (argc > 1) {
        browser_navigate(browser, argv[1]);
    } else {
        browser_navigate(browser, browser->home_url);
    }

    /* Initialize bookmarks */
    browser->bookmarks = NULL;
    browser->bookmark_count = 0;

    /* Initialize history */
    browser->history_head = 0;
    browser->history_count = 0;

    /* Load bookmarks from storage */
    browser_load_bookmarks(browser);

    browser_instance = browser;
    return 0;
}

/*
 * Browser main function
 */
void browser_main(browser_t *browser, int argc, char **argv) {
    browser_set_status(browser, "Ready - Enter URL or search");
}

/*
 * Cleanup browser
 */
void browser_cleanup(browser_t *browser) {
    if (!browser) {
        return;
    }

    /* Close all tabs */
    while (browser->tab_count > 0) {
        browser_close_tab(browser, 0);
    }

    /* Free bookmarks */
    if (browser->bookmarks) {
        kfree(browser->bookmarks);
    }

    /* Save bookmarks */
    browser_save_bookmarks(browser);

    browser_instance = NULL;
}

/*
 * Create new tab
 */
browser_tab_t *browser_create_tab(browser_t *browser) {
    browser_tab_t *tab = kmalloc(sizeof(browser_tab_t));
    if (!tab) {
        return NULL;
    }

    memset(tab, 0, sizeof(browser_tab_t));

    /* Initialize tab state */
    tab->url[0] = '\0';
    tab->title[0] = '\0';
    tab->loading = false;
    tab->progress = 0;
    tab->can_go_back = false;
    tab->can_go_forward = false;

    /* Initialize page buffer */
    tab->page_data = NULL;
    tab->page_size = 0;
    tab->scroll_offset = 0;

    /* Initialize forms */
    tab->forms = NULL;
    tab->form_count = 0;

    /* Initialize links */
    tab->links = NULL;
    tab->link_count = 0;

    /* Initialize JavaScript state */
    tab->js_context = NULL;

    /* Set default user agent */
    strncpy(tab->user_agent, "LuminaOS/1.0", sizeof(tab->user_agent) - 1);

    return tab;
}

/*
 * Close tab
 */
int browser_close_tab(browser_t *browser, size_t index) {
    if (index >= browser->tab_count) {
        return -1;
    }

    browser_tab_t *tab = &browser->tabs[index];

    /* Free page data */
    if (tab->page_data) {
        kfree(tab->page_data);
    }

    /* Free forms */
    if (tab->forms) {
        kfree(tab->forms);
    }

    /* Free links */
    if (tab->links) {
        kfree(tab->links);
    }

    /* Close JavaScript context */
    if (tab->js_context) {
        js_destroy_context(tab->js_context);
    }

    /* Free tab */
    kfree(tab);

    /* Update tab array */
    for (size_t i = index; i < browser->tab_count - 1; i++) {
        browser->tabs[i] = browser->tabs[i + 1];
    }

    browser->tab_count--;

    /* Adjust active tab */
    if (browser->active_tab >= browser->tab_count) {
        browser->active_tab = browser->tab_count > 0 ? browser->tab_count - 1 : 0;
    }

    return 0;
}

/*
 * Navigate to URL
 */
int browser_navigate(browser_t *browser, const char *url) {
    if (!browser || !url) {
        return -1;
    }

    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab) {
        return -1;
    }

    /* Copy URL */
    strncpy(tab->url, url, sizeof(tab->url) - 1);
    tab->url[sizeof(tab->url) - 1] = '\0';

    /* Parse URL */
    browser_parse_url(browser, url, &tab->parsed_url);

    /* Add to history */
    browser_add_history(browser, url, tab->title);

    /* Start loading */
    tab->loading = true;
    tab->progress = 0;

    browser_set_status(browser, "Loading...");

    /* Request page load */
    return browser_load_page(browser, tab);
}

/*
 * Parse URL
 */
void browser_parse_url(browser_t *browser, const char *url,
                       parsed_url_t *parsed) {
    if (!url || !parsed) {
        return;
    }

    memset(parsed, 0, sizeof(parsed_url_t));

    /* Find scheme */
    const char *scheme_end = strstr(url, "://");
    if (scheme_end) {
        size_t scheme_len = scheme_end - url;
        if (scheme_len < sizeof(parsed->scheme)) {
            strncpy(parsed->scheme, url, scheme_len);
            parsed->scheme[scheme_len] = '\0';
        }
        parsed->host = scheme_end + 3;
    } else {
        strcpy(parsed->scheme, "http");
        parsed->host = url;
    }

    /* Find path */
    const char *path_start = strchr(parsed->host, '/');
    if (path_start) {
        size_t host_len = path_start - parsed->host;
        if (host_len < sizeof(parsed->host)) {
            strncpy(parsed->host, url + (parsed->host - url), host_len);
            parsed->host[host_len] = '\0';
        }
        strncpy(parsed->path, path_start, sizeof(parsed->path) - 1);
    } else {
        strncpy(parsed->host, parsed->host, sizeof(parsed->host) - 1);
        strcpy(parsed->path, "/");
    }

    /* Find port */
    const char *port_start = strchr(parsed->host, ':');
    if (port_start) {
        size_t host_len = port_start - parsed->host;
        if (host_len < sizeof(parsed->host)) {
            strncpy(parsed->host, url + (parsed->host - url), host_len);
            parsed->host[host_len] = '\0';
        }
        parsed->port = atoi(port_start + 1);
    } else {
        parsed->port = 80;  /* Default HTTP port */
    }

    /* Find fragment */
    const char *fragment_start = strchr(parsed->path, '#');
    if (fragment_start) {
        strncpy(parsed->fragment, fragment_start + 1, sizeof(parsed->fragment) - 1);
        ((char *)fragment_start)[0] = '\0';
    }

    /* Find query */
    const char *query_start = strchr(parsed->path, '?');
    if (query_start) {
        strncpy(parsed->query, query_start + 1, sizeof(parsed->query) - 1);
        ((char *)query_start)[0] = '\0';
    }
}

/*
 * Load page
 */
int browser_load_page(browser_t *browser, browser_tab_t *tab) {
    if (!browser || !tab) {
        return -1;
    }

    /* Handle special URLs */
    if (strncmp(tab->url, "lumina://", 9) == 0) {
        return browser_load_internal_page(browser, tab, tab->url + 9);
    }

    /* Handle file:// URLs */
    if (strncmp(tab->url, "file://", 7) == 0) {
        return browser_load_file(browser, tab, tab->url + 7);
    }

    /* Handle http/https URLs */
    if (strncmp(tab->url, "http://", 7) == 0 ||
        strncmp(tab->url, "https://", 8) == 0) {
        return browser_load_http(browser, tab);
    }

    /* Treat as search or URL */
    char full_url[1024];

    /* Check if it looks like a URL */
    if (strchr(tab->url, '.') != NULL &&
        strchr(tab->url, ' ') == NULL) {
        /* Add scheme if missing */
        snprintf(full_url, sizeof(full_url), "http://%s", tab->url);
    } else {
        /* Treat as search */
        snprintf(full_url, sizeof(full_url), "https://www.google.com/search?q=%s",
                 browser_url_encode(tab->url));
    }

    strncpy(tab->url, full_url, sizeof(tab->url) - 1);
    return browser_load_http(browser, tab);
}

/*
 * Load internal page
 */
int browser_load_internal_page(browser_t *browser, browser_tab_t *tab,
                               const char *page) {
    if (strcmp(page, "newtab") == 0 ||
        strcmp(page, "blank") == 0) {
        /* New tab / blank page */
        tab->page_data = strdup("<html><head><title>New Tab</title></head>"
                                "<body style='margin:0;padding:20px;font-family:sans-serif;'>"
                                "<h1>New Tab</h1>"
                                "<p>Enter a URL above to browse the web.</p>"
                                "<h2>Bookmarks</h2>"
                                "<ul id='bookmarks'></ul>"
                                "</body></html>");
        if (tab->page_data) {
            tab->page_size = strlen(tab->page_data);
        }
        strcpy(tab->title, "New Tab - Lumina Browser");
    } else if (strcmp(page, "settings") == 0) {
        /* Settings page */
        tab->page_data = strdup("<html><head><title>Settings</title></head>"
                                "<body style='margin:0;padding:20px;font-family:sans-serif;'>"
                                "<h1>Browser Settings</h1>"
                                "<form>"
                                "<label>Homepage: <input type='text' name='homepage' value=''/></label><br><br>"
                                "<label><input type='checkbox' name='js' checked> Enable JavaScript</label><br>"
                                "<label><input type='checkbox' name='images' checked> Load images</label><br>"
                                "<label><input type='checkbox' name='cookies' checked> Accept cookies</label><br><br>"
                                "<button type='button'>Save Settings</button>"
                                "</form>"
                                "</body></html>");
        if (tab->page_data) {
            tab->page_size = strlen(tab->page_data);
        }
        strcpy(tab->title, "Settings - Lumina Browser");
    } else {
        /* Unknown internal page */
        tab->page_data = strdup("<html><head><title>Error</title></head>"
                                "<body style='margin:0;padding:20px;font-family:sans-serif;'>"
                                "<h1>Page Not Found</h1>"
                                "<p>The requested internal page was not found.</p>"
                                "</body></html>");
        if (tab->page_data) {
            tab->page_size = strlen(tab->page_data);
        }
        strcpy(tab->title, "Error - Lumina Browser");
    }

    tab->loading = false;
    tab->progress = 100;

    /* Parse HTML and extract links */
    browser_parse_html(browser, tab);

    browser_set_status(browser, "Page loaded");

    return 0;
}

/*
 * Load file from local filesystem
 */
int browser_load_file(browser_t *browser, browser_tab_t *tab,
                      const char *filepath) {
    vfs_file_t *file;
    int result = vfs_open(filepath, VFS_O_RDONLY, &file);
    if (result < 0) {
        browser_load_error(browser, tab, "File not found");
        return -1;
    }

    /* Read file */
    char *data = kmalloc(1024 * 1024);  /* 1MB max */
    if (!data) {
        vfs_close(file);
        browser_load_error(browser, tab, "Out of memory");
        return -1;
    }

    ssize_t bytes = vfs_read(file, data, 1024 * 1024 - 1);
    vfs_close(file);

    if (bytes < 0) {
        kfree(data);
        browser_load_error(browser, tab, "Error reading file");
        return -1;
    }

    data[bytes] = '\0';

    /* Free old page data */
    if (tab->page_data) {
        kfree(tab->page_data);
    }

    tab->page_data = data;
    tab->page_size = bytes + 1;
    strcpy(tab->title, filepath);

    /* Parse HTML */
    browser_parse_html(browser, tab);

    tab->loading = false;
    tab->progress = 100;

    browser_set_status(browser, "File loaded");

    return 0;
}

/*
 * Load page via HTTP
 */
int browser_load_http(browser_t *browser, browser_tab_t *tab) {
    /* This would integrate with the network stack */
    /* For now, simulate loading */
    tab->loading = true;
    tab->progress = 0;

    /* Simulate progress */
    for (int i = 0; i <= 100; i += 10) {
        tab->progress = i;
        /* In real implementation, would yield here */
    }

    /* For demo, show HTTP page */
    char *data = kmalloc(1024);
    if (data) {
        snprintf(data, 1024,
                 "<html><head><title>%s</title></head>"
                 "<body style='margin:0;padding:20px;font-family:sans-serif;'>"
                 "<h1>%s</h1>"
                 "<p>This is a demo page for %s</p>"
                 "<p>HTTP pages would be loaded from the network.</p>"
                 "<hr>"
                 "<p><a href='lumina://newtab'>Back to New Tab</a></p>"
                 "</body></html>",
                 tab->url, tab->url, tab->url);

        if (tab->page_data) {
            kfree(tab->page_data);
        }

        tab->page_data = data;
        tab->page_size = strlen(data);
        strcpy(tab->title, tab->url);
    }

    /* Parse HTML */
    browser_parse_html(browser, tab);

    tab->loading = false;
    tab->progress = 100;
    tab->can_go_back = browser->history_count > 0;
    tab->can_go_forward = false;

    browser_set_status(browser, "Page loaded");

    return 0;
}

/*
 * Load error page
 */
void browser_load_error(browser_t *browser, browser_tab_t *tab,
                        const char *error) {
    char *data = kmalloc(1024);
    if (data) {
        snprintf(data, 1024,
                 "<html><head><title>Error</title></head>"
                 "<body style='margin:0;padding:20px;font-family:sans-serif;'>"
                 "<h1>Page Load Error</h1>"
                 "<p style='color:red;'>%s</p>"
                 "<p><a href='javascript:history.back()'>Go Back</a></p>"
                 "</body></html>",
                 error);

        if (tab->page_data) {
            kfree(tab->page_data);
        }

        tab->page_data = data;
        tab->page_size = strlen(data);
        strcpy(tab->title, "Error");
    }

    tab->loading = false;
    browser_set_status(browser, error);
}

/*
 * Parse HTML
 */
void browser_parse_html(browser_t *browser, browser_tab_t *tab) {
    if (!tab->page_data || !tab->links) {
        return;
    }

    /* Free old links */
    if (tab->links) {
        kfree(tab->links);
        tab->links = NULL;
    }

    tab->link_count = 0;

    /* Find all <a> tags */
    char *html = tab->page_data;
    char *end = html + tab->page_size;

    while (html < end && tab->link_count < MAX_LINKS) {
        char *tag_start = strstr(html, "<a ");
        if (!tag_start) {
            break;
        }

        char *href_start = strstr(tag_start, "href=\"");
        if (!href_start) {
            html = tag_start + 1;
            continue;
        }

        href_start += 6;
        char *href_end = strchr(href_start, '"');
        if (!href_end || href_end >= end) {
            break;
        }

        /* Extract link */
        size_t href_len = href_end - href_start;
        if (href_len < sizeof(tab->links[tab->link_count].url)) {
            strncpy(tab->links[tab->link_count].url, href_start, href_len);
            tab->links[tab->link_count].url[href_len] = '\0';

            /* Find link text */
            char *text_start = href_end + 1;
            char *text_end = strstr(text_start, "</a>");
            if (text_end) {
                size_t text_len = text_end - text_start;
                if (text_len < sizeof(tab->links[tab->link_count].text)) {
                    strncpy(tab->links[tab->link_count].text, text_start, text_len);
                    tab->links[tab->link_count].text[text_len] = '\0';
                }
            } else {
                strcpy(tab->links[tab->link_count].text, "[link]");
            }

            tab->link_count++;
        }

        html = href_end + 1;
    }

    /* Find title */
    char *title_start = strstr(tab->page_data, "<title>");
    if (title_start) {
        char *title_end = strstr(title_start, "</title>");
        if (title_end) {
            size_t title_len = title_end - title_start - 7;
            if (title_len < sizeof(tab->title)) {
                strncpy(tab->title, title_start + 7, title_len);
                tab->title[title_len] = '\0';
            }
        }
    }
}

/*
 * Handle link click
 */
int browser_click_link(browser_t *browser, size_t link_index) {
    if (!browser) {
        return -1;
    }

    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab || link_index >= tab->link_count) {
        return -1;
    }

    link_t *link = &tab->links[link_index];

    /* Resolve relative URLs */
    char full_url[1024];
    browser_resolve_url(browser, tab->url, link->url, full_url,
                        sizeof(full_url));

    return browser_navigate(browser, full_url);
}

/*
 * Resolve relative URL
 */
void browser_resolve_url(browser_t *browser, const char *base,
                         const char *relative, char *result,
                         size_t result_size) {
    if (!base || !relative || !result) {
        return;
    }

    /* Handle absolute URLs */
    if (strncmp(relative, "http://", 7) == 0 ||
        strncmp(relative, "https://", 8) == 0 ||
        strncmp(relative, "file://", 7) == 0 ||
        strncmp(relative, "lumina://", 9) == 0) {
        strncpy(result, relative, result_size - 1);
        result[result_size - 1] = '\0';
        return;
    }

    /* Handle absolute paths */
    if (relative[0] == '/') {
        /* Get scheme and host from base */
        parsed_url_t parsed;
        browser_parse_url(browser, base, &parsed);
        snprintf(result, result_size, "%s://%s%s",
                 parsed.scheme, parsed.host, relative);
        return;
    }

    /* Handle relative paths */
    char path[512];
    strncpy(path, base, sizeof(path) - 1);

    /* Remove filename from path */
    char *last_slash = strrchr(path, '/');
    if (last_slash) {
        last_slash[1] = '\0';
    }

    /* Build result */
    snprintf(result, result_size, "%s%s", path, relative);
}

/*
 * URL encode
 */
char *browser_url_encode(const char *str) {
    if (!str) {
        return NULL;
    }

    char *result = kmalloc(strlen(str) * 3 + 1);
    if (!result) {
        return NULL;
    }

    char *p = result;
    while (*str) {
        if (isalnum(*str) || *str == '-' || *str == '_' ||
            *str == '.' || *str == '~') {
            *p++ = *str;
        } else if (*str == ' ') {
            *p++ = '+';
        } else {
            snprintf(p, 4, "%%%02X", (unsigned char)*str);
            p += 3;
        }
        str++;
    }
    *p = '\0';

    return result;
}

/*
 * URL decode
 */
char *browser_url_decode(const char *str) {
    if (!str) {
        return NULL;
    }

    char *result = kmalloc(strlen(str) + 1);
    if (!result) {
        return NULL;
    }

    char *p = result;
    while (*str) {
        if (*str == '%') {
            if (str[1] && str[2]) {
                unsigned int val;
                sscanf(str + 1, "%02x", &val);
                *p++ = (char)val;
                str += 3;
            } else {
                *p++ = *str++;
            }
        } else if (*str == '+') {
            *p++ = ' ';
            str++;
        } else {
            *p++ = *str++;
        }
    }
    *p = '\0';

    return result;
}

/*
 * Go back in history
 */
int browser_go_back(browser_t *browser) {
    if (!browser || browser->history_head == 0) {
        return -1;
    }

    browser->history_head--;
    history_entry_t *entry = &browser->history[browser->history_head];

    return browser_navigate(browser, entry->url);
}

/*
 * Go forward in history
 */
int browser_go_forward(browser_t *browser) {
    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab || !tab->can_go_forward) {
        return -1;
    }

    /* Implementation would go here */
    return 0;
}

/*
 * Refresh page
 */
int browser_refresh(browser_t *browser) {
    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab) {
        return -1;
    }

    return browser_load_page(browser, tab);
}

/*
 * Stop loading
 */
void browser_stop(browser_t *browser) {
    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab) {
        return;
    }

    tab->loading = false;
    browser_set_status(browser, "Load stopped");
}

/*
 * Add to history
 */
void browser_add_history(browser_t *browser, const char *url,
                         const char *title) {
    if (!browser || !url) {
        return;
    }

    history_entry_t *entry = &browser->history[browser->history_head];

    strncpy(entry->url, url, sizeof(entry->url) - 1);
    strncpy(entry->title, title ? title : url,
            sizeof(entry->title) - 1);

    browser->history_head = (browser->history_head + 1) % MAX_HISTORY;

    if (browser->history_count < MAX_HISTORY) {
        browser->history_count++;
    }
}

/*
 * Add bookmark
 */
int browser_add_bookmark(browser_t *browser, const char *url,
                         const char *title) {
    if (!browser || !url) {
        return -1;
    }

    if (browser->bookmark_count >= MAX_BOOKMARKS) {
        return -1;
    }

    bookmark_t *bookmark = &browser->bookmarks[browser->bookmark_count];
    strncpy(bookmark->url, url, sizeof(bookmark->url) - 1);
    strncpy(bookmark->title, title ? title : url,
            sizeof(bookmark->title) - 1);
    browser->bookmark_count++;

    return 0;
}

/*
 * Remove bookmark
 */
int browser_remove_bookmark(browser_t *browser, const char *url) {
    if (!browser || !url) {
        return -1;
    }

    for (size_t i = 0; i < browser->bookmark_count; i++) {
        if (strcmp(browser->bookmarks[i].url, url) == 0) {
            /* Remove by shifting */
            for (size_t j = i; j < browser->bookmark_count - 1; j++) {
                browser->bookmarks[j] = browser->bookmarks[j + 1];
            }
            browser->bookmark_count--;
            return 0;
        }
    }

    return -1;
}

/*
 * Load bookmarks from storage
 */
void browser_load_bookmarks(browser_t *browser) {
    /* Would read from ~/.config/lumina/bookmarks */
    /* For now, add some defaults */
    browser_add_bookmark(browser, "lumina://newtab", "New Tab");
    browser_add_bookmark(browser, "lumina://settings", "Settings");
}

/*
 * Save bookmarks to storage
 */
void browser_save_bookmarks(browser_t *browser) {
    /* Would write to ~/.config/lumina/bookmarks */
}

/*
 * Get active tab
 */
browser_tab_t *browser_get_active_tab(browser_t *browser) {
    if (!browser || browser->active_tab >= browser->tab_count) {
        return NULL;
    }
    return &browser->tabs[browser->active_tab];
}

/*
 * Set active tab
 */
int browser_set_active_tab(browser_t *browser, size_t index) {
    if (index >= browser->tab_count) {
        return -1;
    }
    browser->active_tab = index;
    return 0;
}

/*
 * Set focus
 */
void browser_set_focus(browser_t *browser, focus_element_t element) {
    if (browser) {
        browser->focused_element = element;
    }
}

/*
 * Set status message
 */
void browser_set_status(browser_t *browser, const char *msg) {
    if (browser) {
        browser->status_message = msg;
    }
}

/*
 * Handle key press
 */
void browser_on_key(browser_t *browser, int key, bool pressed) {
    if (!browser || !pressed) {
        return;
    }

    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab) {
        return;
    }

    switch (key) {
    case KEY_ENTER:
        if (browser->focused_element == FOCUS_URL_BAR) {
            browser_navigate(browser, browser->url_buffer);
        }
        break;

    case KEY_F5:
        browser_refresh(browser);
        break;

    case KEY_F6:
    case KEY_CTRL_L:
        browser_set_focus(browser, FOCUS_URL_BAR);
        break;

    case KEY_ESCAPE:
        browser_stop(browser);
        break;

    case KEY_BACKSPACE:
        if (browser->focused_element == FOCUS_URL_BAR) {
            size_t len = strlen(browser->url_buffer);
            if (len > 0) {
                browser->url_buffer[len - 1] = '\0';
            }
        }
        break;

    case KEY_TAB:
        /* Cycle focus */
        if (browser->focused_element == FOCUS_URL_BAR) {
            browser_set_focus(browser, FOCUS_PAGE);
        } else {
            browser_set_focus(browser, FOCUS_URL_BAR);
        }
        break;

    default:
        /* Add character to URL bar if focused */
        if (browser->focused_element == FOCUS_URL_BAR) {
            size_t len = strlen(browser->url_buffer);
            if (len < sizeof(browser->url_buffer) - 1) {
                browser->url_buffer[len] = key;
                browser->url_buffer[len + 1] = '\0';
            }
        }
        break;
    }
}

/*
 * Handle click
 */
void browser_on_click(browser_t *browser, int x, int y) {
    if (!browser) {
        return;
    }

    /* Check if click is in URL bar area */
    if (y < URL_BAR_HEIGHT) {
        browser_set_focus(browser, FOCUS_URL_BAR);
        return;
    }

    /* Check if click is on a link */
    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab) {
        return;
    }

    for (size_t i = 0; i < tab->link_count; i++) {
        if (x >= tab->links[i].x && x < tab->links[i].x + tab->links[i].width &&
            y >= tab->links[i].y && y < tab->links[i].y + tab->links[i].height) {
            browser_click_link(browser, i);
            return;
        }
    }

    browser_set_focus(browser, FOCUS_PAGE);
}

/*
 * Handle scroll
 */
void browser_on_scroll(browser_t *browser, int delta) {
    if (!browser) {
        return;
    }

    browser_tab_t *tab = browser_get_active_tab(browser);
    if (!tab) {
        return;
    }

    tab->scroll_offset += delta * 20;
    if (tab->scroll_offset < 0) {
        tab->scroll_offset = 0;
    }
}
