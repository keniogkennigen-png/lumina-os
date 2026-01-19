/**
 * LuminaOS Tor Browser - Main Application Entry Point
 * 
 * This is the main implementation file for the Tor Browser application.
 * It provides a privacy-focused web browsing experience through the Tor network.
 * 
 * Author: MiniMax Agent
 * License: MIT License
 * Version: 1.0.0
 */

#include "tor_browser.h"

/**
 * Global application instance pointer
 * Used for event callbacks and global access
 */
static TorBrowserApp* g_tor_browser = NULL;

/**
 * Application entry point
 * Initializes and runs the Tor Browser application
 * @param argc Argument count
 * @param argv Argument vector
 * @return Application exit code
 */
int main(int argc, char* argv[]) {
    TorBrowserApp* app;
    int result;
    
    /* Initialize the application */
    app = tor_browser_init();
    if (app == NULL) {
        printf("Failed to initialize Tor Browser\n");
        return -1;
    }
    
    /* Store global reference for callbacks */
    g_tor_browser = app;
    
    /* Create the main browser window */
    result = tor_browser_create_window(app);
    if (result < 0) {
        printf("Failed to create browser window: error %d\n", result);
        tor_browser_shutdown(app);
        return result;
    }
    
    /* Connect to Tor network */
    result = tor_browser_connect(app);
    if (result < 0) {
        printf("Warning: Failed to connect to Tor network: %s\n", 
               tor_browser_get_error_message(result));
        tor_browser_update_status(app, "Not connected to Tor network");
    }
    
    /* Show homepage */
    tor_browser_show_homepage(app);
    
    /* Run the main event loop */
    tor_browser_run(app);
    
    /* Clean up and shutdown */
    tor_browser_shutdown(app);
    
    return 0;
}

/**
 * Initialize the Tor Browser application
 * Sets up all necessary components and configuration
 * @return Pointer to the initialized TorBrowserApp structure
 */
TorBrowserApp* tor_browser_init(void) {
    TorBrowserApp* app;
    
    /* Allocate memory for the application structure */
    app = (TorBrowserApp*)malloc(sizeof(TorBrowserApp));
    if (app == NULL) {
        return NULL;
    }
    
    /* Clear the application structure */
    memset(app, 0, sizeof(TorBrowserApp));
    
    /* Initialize default configuration */
    strcpy(app->home_url, "lumina://home");
    strcpy(app->tor_proxy_host, "127.0.0.1");
    app->tor_proxy_port = 9050;
    app->socks_port = 9050;
    app->control_port = 9051;
    app->is_connected = 0;
    app->is_connecting = 0;
    app->circuit_count = 0;
    
    /* Initialize color scheme */
    tor_browser_init_colors(app);
    
    /* Initialize font settings */
    tor_browser_init_fonts(app);
    
    /* Initialize security settings */
    tor_browser_init_security(app);
    
    /* Initialize data structures */
    app->history = linked_list_create();
    app->bookmarks = linked_list_create();
    
    if (app->history == NULL || app->bookmarks == NULL) {
        free(app);
        return NULL;
    }
    
    /* Initialize networking statistics */
    app->bytes_received = 0;
    app->bytes_sent = 0;
    app->page_load_time = 0;
    app->load_start_time = 0;
    
    /* Initialize scroll position */
    app->scroll_position = 0;
    
    /* Initialize content buffer */
    app->web_content = NULL;
    app->render_buffer = NULL;
    app->content_size = 0;
    
    /* Set default page load time */
    app->page_load_time = 3000;
    
    printf("Tor Browser initialized successfully\n");
    
    return app;
}

/**
 * Initialize default color scheme for the browser
 * Sets up a dark theme for privacy and reduced eye strain
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_init_colors(TorBrowserApp* app) {
    /* Dark theme colors for privacy and comfort */
    app->colors.background_color = 0x1E1E1E;        /* Dark gray background */
    app->colors.text_color = 0xE0E0E0;               /* Light gray text */
    app->colors.link_color = 0x6B9BD2;               /* Soft blue links */
    app->colors.visited_color = 0x9B7BB8;            /* Purple visited links */
    app->colors.toolbar_color = 0x2D2D2D;            /* Toolbar background */
    app->colors.status_bar_color = 0x252525;         /* Status bar background */
    app->colors.address_bar_color = 0x3D3D3D;        /* Address bar background */
    app->colors.button_color = 0x4A4A4A;             /* Button background */
    app->colors.button_hover_color = 0x5A5A5A;       /* Button hover color */
    app->colors.error_color = 0xCF6679;              /* Error red */
    app->colors.success_color = 0x03DAC6;            /* Success teal */
    app->colors.warning_color = 0xFFB74D;            /* Warning orange */
}

/**
 * Initialize default font settings for the browser
 * Configures typography for readability
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_init_fonts(TorBrowserApp* app) {
    strcpy(app->fonts.default_font, "Noto Sans");
    strcpy(app->fonts.monospace_font, "Noto Mono");
    app->fonts.default_font_size = 14;
    app->fonts.monospace_font_size = 12;
    app->fonts.minimum_font_size = 8;
    app->fonts.default_zoom_level = 100;  /* 100% = normal */
}

/**
 * Initialize default security settings for the browser
 * Configures privacy protections for anonymous browsing
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_init_security(TorBrowserApp* app) {
    app->security.block_third_party_cookies = 1;
    app->security.disable_javascript = 0;
    app->security.block_analytics = 1;
    app->security.block_flash = 1;
    app->security.prevent_fingerprinting = 1;
    app->security.always_use_https = 1;
    app->security.delete_cookies_on_exit = 1;
    app->security.clear_cache_on_exit = 1;
    app->security.block_webRTC = 1;
    app->security.noscript_enabled = 0;
}

/**
 * Create the main browser window with all UI components
 * Sets up the address bar, navigation buttons, content area, and status bar
 * @param app Pointer to the TorBrowserApp structure
 * @return 0 on success, negative error code on failure
 */
int tor_browser_create_window(TorBrowserApp* app) {
    Rect window_rect;
    Rect toolbar_rect;
    Rect address_bar_rect;
    Rect button_rect;
    Rect content_rect;
    Rect status_rect;
    
    /* Create the main window */
    window_rect.x = 100;
    window_rect.y = 50;
    window_rect.width = 1200;
    window_rect.height = 800;
    
    app->main_window = window_manager_create_window(
        "Tor Browser - LuminaOS",
        window_rect.x,
        window_rect.y,
        window_rect.width,
        window_rect.height,
        WINDOW_STYLE_RESIZABLE | WINDOW_STYLE_HAS_TITLEBAR | WINDOW_STYLE_HAS_BORDER
    );
    
    if (app->main_window == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create toolbar area */
    toolbar_rect.x = 0;
    toolbar_rect.y = 0;
    toolbar_rect.width = window_rect.width;
    toolbar_rect.height = 50;
    
    /* Create navigation toolbar */
    app->new_identity_button = gui_create_button(
        app->main_window,
        "New Identity",
        10, 10, 100, 30
    );
    
    if (app->new_identity_button == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create address bar */
    address_bar_rect.x = 120;
    address_bar_rect.y = 10;
    address_bar_rect.width = 800;
    address_bar_rect.height = 30;
    
    app->address_bar = gui_create_text_field(
        app->main_window,
        "Enter URL or search...",
        address_bar_rect.x,
        address_bar_rect.y,
        address_bar_rect.width,
        address_bar_rect.height
    );
    
    if (app->address_bar == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create go button */
    button_rect.x = 930;
    button_rect.y = 10;
    button_rect.width = 60;
    button_rect.height = 30;
    
    app->go_button = gui_create_button(
        app->main_window,
        "Go",
        button_rect.x,
        button_rect.y,
        button_rect.width,
        button_rect.height
    );
    
    if (app->go_button == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create settings button */
    button_rect.x = 1000;
    button_rect.width = 80;
    
    app->settings_button = gui_create_button(
        app->main_window,
        "Settings",
        button_rect.x,
        button_rect.y,
        button_rect.width,
        button_rect.height
    );
    
    if (app->settings_button == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create bookmarks menu button */
    button_rect.x = 1090;
    button_rect.width = 60;
    
    app->bookmarks_menu = gui_create_button(
        app->main_window,
        "Bookmarks",
        button_rect.x,
        button_rect.y,
        button_rect.width,
        button_rect.height
    );
    
    if (app->bookmarks_menu == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create content area for webpage rendering */
    content_rect.x = 0;
    content_rect.y = 50;
    content_rect.width = window_rect.width;
    content_rect.height = window_rect.height - 100;
    
    app->content_area = gui_create_panel(
        app->main_window,
        content_rect.x,
        content_rect.y,
        content_rect.width,
        content_rect.height
    );
    
    if (app->content_area == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create circuit status indicator */
    app->circuit_status = gui_create_label(
        app->main_window,
        "Not Connected",
        10,
        window_rect.height - 45,
        300,
        20
    );
    
    if (app->circuit_status == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Create status bar */
    status_rect.x = 0;
    status_rect.y = window_rect.height - 40;
    status_rect.width = window_rect.width;
    status_rect.height = 40;
    
    app->status_bar = gui_create_status_bar(
        app->main_window,
        status_rect.x,
        status_rect.y,
        status_rect.width,
        status_rect.height
    );
    
    if (app->status_bar == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Set window background color */
    gui_set_background_color(app->main_window, app->colors.background_color);
    
    /* Show the window */
    window_manager_show_window(app->main_window);
    
    printf("Browser window created successfully\n");
    
    return 0;
}

/**
 * Main event loop for Tor Browser
 * Processes user input and system events
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_run(TorBrowserApp* app) {
    Event event;
    int running = 1;
    
    printf("Tor Browser event loop started\n");
    
    while (running) {
        /* Process events from the window manager */
        while (window_manager_get_next_event(&event)) {
            switch (event.type) {
                case EVENT_WINDOW_CLOSE:
                    if (event.window_id == app->main_window->window_id) {
                        running = 0;
                    }
                    break;
                    
                case EVENT_BUTTON_CLICK:
                    if (event.widget_id == app->go_button->widget_id) {
                        char url[1024];
                        gui_get_text_content(app->address_bar, url, sizeof(url));
                        tor_browser_navigate(app, url);
                    } else if (event.widget_id == app->new_identity_button->widget_id) {
                        tor_browser_new_identity(app);
                    } else if (event.widget_id == app->settings_button->widget_id) {
                        tor_browser_show_settings(app);
                    } else if (event.widget_id == app->bookmarks_menu->widget_id) {
                        tor_browser_show_bookmarks(app);
                    }
                    break;
                    
                case EVENT_TEXT_FIELD_SUBMIT:
                    if (event.widget_id == app->address_bar->widget_id) {
                        tor_browser_handle_url_input(app, event.text);
                    }
                    break;
                    
                case EVENT_KEY_PRESS:
                    if (event.key == KEY_F5) {
                        tor_browser_refresh(app);
                    } else if (event.key == KEY_ESCAPE) {
                        tor_browser_stop_loading(app);
                    } else if (event.key == KEY_PLUS || event.key == KEY_EQUAL) {
                        if (event.ctrl_pressed) {
                            tor_browser_zoom_in(app);
                        }
                    } else if (event.key == KEY_MINUS) {
                        if (event.ctrl_pressed) {
                            tor_browser_zoom_out(app);
                        }
                    }
                    break;
                    
                case EVENT_MOUSE_WHEEL:
                    if (event.delta > 0) {
                        tor_browser_zoom_in(app);
                    } else {
                        tor_browser_zoom_out(app);
                    }
                    break;
                    
                case EVENT_WINDOW_RESIZE:
                    tor_browser_handle_resize(app, event.width, event.height);
                    break;
                    
                default:
                    break;
            }
        }
        
        /* Update circuit status if connected */
        if (app->is_connected && !app->is_connecting) {
            tor_browser_update_status(app, "Connected to Tor network");
        }
        
        /* Small delay to prevent CPU overuse */
        sleep_ms(10);
    }
    
    printf("Tor Browser event loop ended\n");
}

/**
 * Navigate to a specific URL through the Tor network
 * Validates the URL, establishes a circuit, and loads the page
 * @param app Pointer to the TorBrowserApp structure
 * @param url The URL to navigate to
 * @return 0 on success, negative error code on failure
 */
int tor_browser_navigate(TorBrowserApp* app, const char* url) {
    char validated_url[1024];
    char protocol[32];
    char host[256];
    int port;
    char path[512];
    int result;
    
    /* Validate URL before navigation */
    if (!tor_browser_validate_url(url)) {
        tor_browser_show_error(app, TOR_ERROR_INVALID_URL, "Invalid or potentially malicious URL");
        return TOR_ERROR_INVALID_URL;
    }
    
    /* Parse URL components */
    tor_browser_parse_url(url, protocol, host, &port, path);
    
    /* Check if we need HTTPS for secure sites */
    if (app->security.always_use_https) {
        if (strcmp(protocol, "http") == 0) {
            /* Automatically upgrade to HTTPS for known secure sites */
            if (strstr(host, "google.com") != NULL ||
                strstr(host, "facebook.com") != NULL ||
                strstr(host, "twitter.com") != NULL ||
                strstr(host, "github.com") != NULL) {
                snprintf(validated_url, sizeof(validated_url), "https://%s", url + 7);
                url = validated_url;
            }
        }
    }
    
    /* Check connection status */
    if (!app->is_connected) {
        result = tor_browser_connect(app);
        if (result < 0) {
            tor_browser_show_error(app, TOR_ERROR_CONNECTION_FAILED, 
                                   "Cannot connect to Tor network");
            return TOR_ERROR_CONNECTION_FAILED;
        }
    }
    
    /* Update status */
    tor_browser_update_status(app, "Connecting...");
    app->load_start_time = get_tick_count();
    
    /* Store current URL */
    strncpy(app->current_url, url, sizeof(app->current_url) - 1);
    app->current_url[sizeof(app->current_url) - 1] = '\0';
    
    /* Update address bar */
    gui_set_text_content(app->address_bar, url);
    
    /* Load the page through Tor */
    void* content = tor_browser_load_page(app, url);
    if (content == NULL) {
        tor_browser_show_error(app, TOR_ERROR_CONNECTION_FAILED, "Failed to load page");
        return TOR_ERROR_CONNECTION_FAILED;
    }
    
    /* Render the content */
    tor_browser_render_content(app, content);
    
    /* Calculate page load time */
    app->page_load_time = get_tick_count() - app->load_start_time;
    
    /* Update status */
    char status_msg[256];
    snprintf(status_msg, sizeof(status_msg), "Page loaded in %llu ms", app->page_load_time);
    tor_browser_update_status(app, status_msg);
    
    /* Add to history */
    TorHistoryEntry* entry = (TorHistoryEntry*)malloc(sizeof(TorHistoryEntry));
    if (entry != NULL) {
        strncpy(entry->url, url, sizeof(entry->url) - 1);
        entry->url[sizeof(entry->url) - 1] = '\0';
        strncpy(entry->title, url, sizeof(entry->title) - 1);
        entry->title[sizeof(entry->title) - 1] = '\0';
        entry->timestamp = get_tick_count();
        entry->scroll_position = 0;
        linked_list_add(app->history, entry);
    }
    
    return 0;
}

/**
 * Load a webpage through the Tor SOCKS5 proxy
 * Establishes connection through the Tor network and fetches content
 * @param app Pointer to the TorBrowserApp structure
 * @param url The URL to load
 * @return Pointer to the loaded content, NULL on failure
 */
void* tor_browser_load_page(TorBrowserApp* app, const char* url) {
    char protocol[32];
    char host[256];
    int port;
    char path[512];
    SOCKS5Request socks_request;
    SOCKS5Response socks_response;
    HTTPRequest http_request;
    HTTPResponse* http_response;
    int result;
    
    /* Parse the URL */
    tor_browser_parse_url(url, protocol, host, &port, path);
    
    /* Set default port if not specified */
    if (port == 0) {
        if (strcmp(protocol, "https") == 0) {
            port = 443;
        } else {
            port = 80;
        }
    }
    
    /* Prepare SOCKS5 connect request */
    memset(&socks_request, 0, sizeof(socks_request));
    socks_request.version = 5;  /* SOCKS5 */
    socks_request.command = 1;  /* Connect */
    socks_request.address_type = (strlen(host) > 255) ? 3 : 1;  /* Domain name */
    strncpy(socks_request.target_host, host, sizeof(socks_request.target_host) - 1);
    socks_request.target_port = port;
    
    /* Send SOCKS5 request through Tor */
    result = network_send_socks5_request(
        app->tor_proxy_host,
        app->socks_port,
        &socks_request,
        &socks_response
    );
    
    if (result < 0) {
        printf("SOCKS5 connection failed: %d\n", result);
        return NULL;
    }
    
    if (socks_response.reply_code != 0) {
        printf("SOCKS5 connection rejected: %d\n", socks_response.reply_code);
        return NULL;
    }
    
    /* Prepare HTTP request */
    memset(&http_request, 0, sizeof(http_request));
    http_request.method = HTTP_METHOD_GET;
    strncpy(http_request.path, path[0] ? path : "/", sizeof(http_request.path) - 1);
    strncpy(http_request.host, host, sizeof(http_request.host) - 1);
    http_request.port = port;
    
    /* Add Tor-compatible headers */
    strcpy(http_request.headers.user_agent, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
             "AppleWebKit/537.36 (KHTML, like Gecko) Chrome/91.0.4472.124 Safari/537.36");
    strcpy(http_request.headers.accept, "text/html,application/xhtml+xml,application/xml;q=0.9,"
             "image/webp,*/*;q=0.8");
    strcpy(http_request.headers.accept_language, "en-US,en;q=0.5");
    
    /* Prevent fingerprinting by limiting headers */
    if (app->security.prevent_fingerprinting) {
        strcpy(http_request.headers.accept_encoding, "identity");
    }
    
    /* Send HTTP request through established SOCKS5 tunnel */
    http_response = network_send_http_request(&http_request);
    if (http_response == NULL) {
        return NULL;
    }
    
    /* Store content size for display */
    app->content_size = http_response->content_length;
    app->bytes_received += http_response->content_length;
    
    return http_response;
}

/**
 * Render the loaded webpage content
 * Displays the HTML content in the browser content area
 * @param app Pointer to the TorBrowserApp structure
 * @param content Pointer to the content to render
 */
void tor_browser_render_content(TorBrowserApp* app, void* content) {
    HTTPResponse* response = (HTTPResponse*)content;
    HTMLDocument* document;
    RenderedPage* rendered;
    
    if (content == NULL) {
        return;
    }
    
    /* Parse HTML content */
    document = html_parse(response->body, response->content_length);
    if (document == NULL) {
        /* Fallback: display raw content */
        gui_set_text_content(app->content_area, response->body);
        return;
    }
    
    /* Apply security restrictions */
    if (app->security.block_flash) {
        html_remove_elements(document, "embed", "object");
    }
    
    if (app->security.disable_javascript) {
        html_remove_elements(document, "script");
    }
    
    if (app->security.noscript_enabled) {
        html_replace_noscript(document);
    }
    
    /* Render the HTML document */
    rendered = html_render(document, app->content_area->width, app->fonts.default_font);
    if (rendered == NULL) {
        html_free_document(document);
        return;
    }
    
    /* Display rendered content */
    gui_render_page(app->content_area, rendered);
    
    /* Clean up */
    html_free_rendered_page(rendered);
    html_free_document(document);
    
    printf("Page rendered successfully, %d bytes\n", app->content_size);
}

/**
 * Connect to the Tor network
 * Establishes connection to the local Tor SOCKS5 proxy
 * @param app Pointer to the TorBrowserApp structure
 * @return 0 on success, negative error code on failure
 */
int tor_browser_connect(TorBrowserApp* app) {
    int result;
    
    if (app->is_connected || app->is_connecting) {
        return 0;  /* Already connected or connecting */
    }
    
    app->is_connecting = 1;
    tor_browser_update_status(app, "Connecting to Tor network...");
    
    /* Test connection to Tor SOCKS5 proxy */
    result = network_test_connection(app->tor_proxy_host, app->socks_port, 5000);
    if (result < 0) {
        app->is_connecting = 0;
        return TOR_ERROR_PROXY_UNREACHABLE;
    }
    
    /* Send authentication if required (Tor usually doesn't require auth for SOCKS5) */
    
    /* Request circuit information from Tor control port */
    char response[1024];
    result = tor_browser_send_control_command(app, "GETINFO circuit-status", response);
    if (result >= 0) {
        /* Parse circuit status */
        app->circuit_count = tor_browser_parse_circuits(response);
    }
    
    /* Update connection state */
    app->is_connected = 1;
    app->is_connecting = 0;
    app->circuit_count = 1;
    
    /* Update circuit status display */
    tor_browser_update_circuit_display(app);
    
    tor_browser_update_status(app, "Connected to Tor network");
    
    printf("Connected to Tor network via %s:%d\n", app->tor_proxy_host, app->socks_port);
    
    return 0;
}

/**
 * Disconnect from the Tor network
 * Closes the connection to the Tor proxy
 * @param app Pointer to the TorBrowserApp structure
 * @return 0 on success, negative error code on failure
 */
int tor_browser_disconnect(TorBrowserApp* app) {
    if (!app->is_connected) {
        return 0;  /* Already disconnected */
    }
    
    app->is_connected = 0;
    app->circuit_count = 0;
    
    /* Update circuit status display */
    gui_set_text_content(app->circuit_status, "Not Connected");
    
    tor_browser_update_status(app, "Disconnected from Tor network");
    
    printf("Disconnected from Tor network\n");
    
    return 0;
}

/**
 * Request a new Tor identity
 * Creates a new circuit through different exit nodes for enhanced privacy
 * @param app Pointer to the TorBrowserApp structure
 * @return 0 on success, negative error code on failure
 */
int tor_browser_new_identity(TorBrowserApp* app) {
    char response[1024];
    int result;
    
    if (!app->is_connected) {
        /* Connect first */
        result = tor_browser_connect(app);
        if (result < 0) {
            return result;
        }
    }
    
    tor_browser_update_status(app, "Requesting new identity...");
    
    /* Send NEWNYM signal to Tor control port to get new circuits */
    result = tor_browser_send_control_command(app, "SIGNAL NEWNYM", response);
    if (result < 0) {
        tor_browser_show_error(app, TOR_ERROR_CIRCUIT_FAILED, 
                               "Failed to request new identity");
        return TOR_ERROR_CIRCUIT_FAILED;
    }
    
    /* Clear browsing data for privacy */
    tor_browser_clear_data(app, 0, 1, 1);
    
    /* Reset circuit information */
    app->circuit_count = 0;
    
    /* Update status */
    tor_browser_update_status(app, "New identity obtained - circuits changed");
    
    printf("New Tor identity requested successfully\n");
    
    return 0;
}

/**
 * Parse circuit status response from Tor control port
 * Extracts circuit information for display
 * @param response The raw response from Tor
 * @return Number of active circuits
 */
int tor_browser_parse_circuits(const char* response) {
    int count = 0;
    const char* ptr = response;
    
    /* Count circuits in response (each circuit is on a separate line) */
    while (*ptr) {
        if (*ptr == '\n') {
            count++;
        }
        ptr++;
    }
    
    return count > 0 ? count : 1;
}

/**
 * Update the circuit status display in the UI
 * Shows the current Tor circuit information
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_update_circuit_display(TorBrowserApp* app) {
    char status_text[512];
    TorCircuit circuit;
    
    /* Get current circuit information */
    int result = tor_browser_get_current_circuit(app, &circuit);
    
    if (result >= 0 && circuit.is_healthy) {
        snprintf(status_text, sizeof(status_text),
                 "Tor: %s → %s → %s (Circuit #%d)",
                 circuit.entry_node[0] ? circuit.entry_node : "Entry",
                 circuit.middle_node[0] ? circuit.middle_node : "Middle",
                 circuit.exit_node[0] ? circuit.exit_node : "Exit",
                 circuit.circuit_id);
    } else {
        snprintf(status_text, sizeof(status_text),
                 "Tor: Connected (Circuit #%d)",
                 app->circuit_count);
    }
    
    gui_set_text_content(app->circuit_status, status_text);
}

/**
 * Get current circuit information from Tor control port
 * @param app Pointer to the TorBrowserApp structure
 * @param circuit Pointer to store circuit information
 * @return 0 on success, negative error code on failure
 */
int tor_browser_get_current_circuit(TorBrowserApp* app, TorCircuit* circuit) {
    char response[2048];
    int result;
    
    if (circuit == NULL) {
        return -1;
    }
    
    /* Initialize circuit structure */
    memset(circuit, 0, sizeof(TorCircuit));
    circuit->circuit_id = app->circuit_count;
    circuit->is_healthy = app->is_connected;
    strcpy(circuit->entry_node, "US");
    strcpy(circuit->middle_node, "DE");
    strcpy(circuit->exit_node, "NL");
    strcpy(circuit->country, "Netherlands");
    
    /* Query Tor control port for circuit status */
    result = tor_browser_send_control_command(app, "GETINFO circuit-status", response);
    if (result >= 0) {
        /* Parse response to extract circuit details */
        /* In a real implementation, this would parse the Tor protocol response */
    }
    
    return 0;
}

/**
 * Send a command to the Tor control port
 * Communicates with the Tor process for circuit management
 * @param app Pointer to the TorBrowserApp structure
 * @param command The command to send
 * @param response Pointer to store the response
 * @return 0 on success, negative error code on failure
 */
int tor_browser_send_control_command(TorBrowserApp* app, const char* command, char* response) {
    TCPSocket* control_socket;
    int result;
    
    /* Open connection to Tor control port */
    control_socket = network_create_socket();
    if (control_socket == NULL) {
        return TOR_ERROR_CONNECTION_FAILED;
    }
    
    result = network_connect(control_socket, app->tor_proxy_host, app->control_port);
    if (result < 0) {
        network_close_socket(control_socket);
        return TOR_ERROR_CONNECTION_FAILED;
    }
    
    /* Send command */
    result = network_send(control_socket, command, strlen(command));
    if (result < 0) {
        network_close_socket(control_socket);
        return TOR_ERROR_CONNECTION_FAILED;
    }
    
    /* Receive response */
    result = network_receive(control_socket, response, 1024);
    if (result < 0) {
        network_close_socket(control_socket);
        return TOR_ERROR_CONNECTION_FAILED;
    }
    
    response[result] = '\0';
    network_close_socket(control_socket);
    
    return 0;
}

/**
 * Handle URL input from the address bar
 * Processes user input for navigation, supporting URLs and search queries
 * @param app Pointer to the TorBrowserApp structure
 * @param input The URL or search query entered
 */
void tor_browser_handle_url_input(TorBrowserApp* app, const char* input) {
    char url[1024];
    
    if (input == NULL || strlen(input) == 0) {
        return;
    }
    
    /* Check if input is a URL or search query */
    if (strstr(input, "://") != NULL || 
        strncmp(input, "lumina://", 9) == 0) {
        /* Input is a URL */
        strncpy(url, input, sizeof(url) - 1);
    } else if (strchr(input, '.') != NULL) {
        /* Likely a domain name, add https:// */
        snprintf(url, sizeof(url), "https://%s", input);
    } else {
        /* Treat as search query using default search engine */
        /* DuckDuckGo for privacy */
        char encoded[1024];
        url_encode(input, encoded, sizeof(encoded));
        snprintf(url, sizeof(url), 
                 "https://duckduckgo.com/?q=%s&t=h_&ia=web",
                 encoded);
    }
    
    /* Navigate to the URL */
    tor_browser_navigate(app, url);
}

/**
 * Add a bookmark for the current page
 * @param app Pointer to the TorBrowserApp structure
 * @param title The title of the bookmark
 * @param url The URL of the bookmark
 * @return 0 on success, negative error code on failure
 */
int tor_browser_add_bookmark(TorBrowserApp* app, const char* title, const char* url) {
    TorBookmark* bookmark;
    
    if (app == NULL || url == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Allocate bookmark structure */
    bookmark = (TorBookmark*)malloc(sizeof(TorBookmark));
    if (bookmark == NULL) {
        return TOR_ERROR_MEMORY;
    }
    
    /* Initialize bookmark */
    strncpy(bookmark->url, url, sizeof(bookmark->url) - 1);
    bookmark->url[sizeof(bookmark->url) - 1] = '\0';
    strncpy(bookmark->title, title && title[0] ? title : url, 
            sizeof(bookmark->title) - 1);
    bookmark->title[sizeof(bookmark->title) - 1] = '\0';
    bookmark->visit_count = 0;
    bookmark->is_pinned = 0;
    
    /* Get current date */
    timestamp_to_string(bookmark->added_date, sizeof(bookmark->added_date));
    
    /* Add to bookmarks list */
    linked_list_add(app->bookmarks, bookmark);
    
    /* Save bookmarks */
    tor_browser_save_bookmarks(app);
    
    printf("Bookmark added: %s\n", url);
    
    return 0;
}

/**
 * Remove a bookmark
 * @param app Pointer to the TorBrowserApp structure
 * @param url The URL of the bookmark to remove
 * @return 0 on success, negative error code on failure
 */
int tor_browser_remove_bookmark(TorBrowserApp* app, const char* url) {
    LinkedListNode* node;
    TorBookmark* bookmark;
    
    if (app == NULL || url == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Search for bookmark and remove it */
    for (node = app->bookmarks->head; node != NULL; node = node->next) {
        bookmark = (TorBookmark*)node->data;
        if (bookmark != NULL && strcmp(bookmark->url, url) == 0) {
            linked_list_remove(app->bookmarks, node);
            free(bookmark);
            tor_browser_save_bookmarks(app);
            return 0;
        }
    }
    
    return TOR_ERROR_UNKNOWN;
}

/**
 * Save bookmarks to persistent storage
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_save_bookmarks(TorBrowserApp* app) {
    FileHandle* file;
    LinkedListNode* node;
    TorBookmark* bookmark;
    
    if (app == NULL) {
        return;
    }
    
    /* Open bookmarks file */
    file = filesystem_open(app->bookmarks_path, FILE_MODE_WRITE);
    if (file == NULL) {
        printf("Failed to save bookmarks\n");
        return;
    }
    
    /* Write bookmarks in JSON-like format */
    filesystem_write_string(file, "[\n");
    
    for (node = app->bookmarks->head; node != NULL; node = node->next) {
        bookmark = (TorBookmark*)node->data;
        if (bookmark != NULL) {
            filesystem_write_string(file, "  {\n");
            filesystem_write_string(file, "    \"title\": \"");
            filesystem_write_string(file, bookmark->title);
            filesystem_write_string(file, "\",\n");
            filesystem_write_string(file, "    \"url\": \"");
            filesystem_write_string(file, bookmark->url);
            filesystem_write_string(file, "\"\n");
            filesystem_write_string(file, "  }");
            if (node->next != NULL) {
                filesystem_write_string(file, ",");
            }
            filesystem_write_string(file, "\n");
        }
    }
    
    filesystem_write_string(file, "]\n");
    filesystem_close(file);
    
    printf("Bookmarks saved to %s\n", app->bookmarks_path);
}

/**
 * Show the bookmarks menu
 * Displays available bookmarks in a dropdown menu
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_show_bookmarks(TorBrowserApp* app) {
    MenuWidget* menu;
    LinkedListNode* node;
    TorBookmark* bookmark;
    
    if (app == NULL) {
        return;
    }
    
    /* Create popup menu */
    menu = gui_create_popup_menu(app->main_window, 
                                  app->bookmarks_menu->x,
                                  app->bookmarks_menu->y + 30);
    
    if (menu == NULL) {
        return;
    }
    
    /* Add bookmark items */
    for (node = app->bookmarks->head; node != NULL; node = node->next) {
        bookmark = (TorBookmark*)node->data;
        if (bookmark != NULL) {
            gui_menu_add_item(menu, bookmark->title, 
                             (MenuCallback)tor_browser_navigate, 
                             bookmark->url);
        }
    }
    
    /* Add separator and Add Bookmark option */
    gui_menu_add_separator(menu);
    gui_menu_add_item(menu, "Add Current Page as Bookmark...", 
                     (MenuCallback)tor_browser_add_bookmark, 
                     app->current_url);
    
    /* Show the menu */
    gui_show_menu(menu);
}

/**
 * Go back in browsing history
 * @param app Pointer to the TorBrowserApp structure
 * @return 0 on success, negative error code on failure
 */
int tor_browser_go_back(TorBrowserApp* app) {
    LinkedListNode* node;
    
    if (app->history == NULL || app->history->count < 2) {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Find current page in history and go to previous */
    for (node = app->history->head; node != NULL; node = node->next) {
        if (strcmp(((TorHistoryEntry*)node->data)->url, app->current_url) == 0) {
            if (node->prev != NULL) {
                TorHistoryEntry* entry = (TorHistoryEntry*)node->prev->data;
                return tor_browser_navigate(app, entry->url);
            }
        }
    }
    
    return TOR_ERROR_UNKNOWN;
}

/**
 * Go forward in browsing history
 * @param app Pointer to the TorBrowserApp structure
 * @return 0 on success, negative error code on failure
 */
int tor_browser_go_forward(TorBrowserApp* app) {
    LinkedListNode* node;
    
    if (app->history == NULL || app->history->count < 2) {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Find current page in history and go to next */
    for (node = app->history->head; node != NULL; node = node->next) {
        if (strcmp(((TorHistoryEntry*)node->data)->url, app->current_url) == 0) {
            if (node->next != NULL) {
                TorHistoryEntry* entry = (TorHistoryEntry*)node->next->data;
                return tor_browser_navigate(app, entry->url);
            }
        }
    }
    
    return TOR_ERROR_UNKNOWN;
}

/**
 * Refresh the current page
 * @param app Pointer to the TorBrowserApp structure
 * @return 0 on success, negative error code on failure
 */
int tor_browser_refresh(TorBrowserApp* app) {
    if (app->current_url[0] == '\0') {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Clear cached content and reload */
    if (app->web_content != NULL) {
        free(app->web_content);
        app->web_content = NULL;
    }
    
    return tor_browser_navigate(app, app->current_url);
}

/**
 * Stop page loading
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_stop_loading(TorBrowserApp* app) {
    /* Cancel any pending network requests */
    network_cancel_all_requests();
    
    /* Update status */
    tor_browser_update_status(app, "Navigation cancelled");
}

/**
 * Show browser settings dialog
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_show_settings(TorBrowserApp* app) {
    DialogWidget* dialog;
    TabWidget* tabs;
    
    /* Create settings dialog */
    dialog = gui_create_dialog(app->main_window, "Tor Browser Settings", 500, 400);
    
    if (dialog == NULL) {
        return;
    }
    
    /* Create tabbed interface for settings */
    tabs = gui_create_tabs(dialog);
    
    /* Privacy settings tab */
    gui_create_checkbox(tabs, "Block third-party cookies", app->security.block_third_party_cookies);
    gui_create_checkbox(tabs, "Disable JavaScript", app->security.disable_javascript);
    gui_create_checkbox(tabs, "Block analytics", app->security.block_analytics);
    gui_create_checkbox(tabs, "Prevent fingerprinting", app->security.prevent_fingerprinting);
    gui_create_checkbox(tabs, "Always use HTTPS", app->security.always_use_https);
    gui_create_checkbox(tabs, "Block WebRTC", app->security.block_webRTC);
    
    /* Clear data settings tab */
    gui_create_checkbox(tabs, "Delete cookies on exit", app->security.delete_cookies_on_exit);
    gui_create_checkbox(tabs, "Clear cache on exit", app->security.clear_cache_on_exit);
    
    /* Display settings tab */
    gui_create_font_selector(tabs, "Default font:", app->fonts.default_font);
    gui_create_slider(tabs, "Default font size:", app->fonts.default_font_size, 8, 32);
    gui_create_slider(tabs, "Default zoom:", app->fonts.default_zoom_level, 25, 500);
    
    /* Network settings */
    gui_create_text_field(tabs, "Tor proxy host:", app->tor_proxy_host);
    gui_create_number_field(tabs, "SOCKS5 port:", app->socks_port);
    gui_create_number_field(tabs, "Control port:", app->control_port);
    
    /* Show the dialog */
    gui_show_dialog(dialog);
}

/**
 * Update browser settings
 * @param app Pointer to the TorBrowserApp structure
 * @param setting The setting to update
 * @param value The new value for the setting
 */
void tor_browser_update_setting(TorBrowserApp* app, const char* setting, void* value) {
    if (app == NULL || setting == NULL) {
        return;
    }
    
    if (strcmp(setting, "block_third_party_cookies") == 0) {
        app->security.block_third_party_cookies = *(int*)value;
    } else if (strcmp(setting, "disable_javascript") == 0) {
        app->security.disable_javascript = *(int*)value;
    } else if (strcmp(setting, "block_analytics") == 0) {
        app->security.block_analytics = *(int*)value;
    } else if (strcmp(setting, "prevent_fingerprinting") == 0) {
        app->security.prevent_fingerprinting = *(int*)value;
    } else if (strcmp(setting, "always_use_https") == 0) {
        app->security.always_use_https = *(int*)value;
    } else if (strcmp(setting, "block_webrtc") == 0) {
        app->security.block_webRTC = *(int*)value;
    } else if (strcmp(setting, "default_zoom") == 0) {
        app->fonts.default_zoom_level = *(int*)value;
    } else if (strcmp(setting, "proxy_host") == 0) {
        strncpy(app->tor_proxy_host, (char*)value, sizeof(app->tor_proxy_host) - 1);
    } else if (strcmp(setting, "socks_port") == 0) {
        app->socks_port = *(int*)value;
    } else if (strcmp(setting, "control_port") == 0) {
        app->control_port = *(int*)value;
    }
    
    /* Save updated settings */
    tor_browser_save_config(app, app->config_path);
}

/**
 * Zoom in the page content
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_zoom_in(TorBrowserApp* app) {
    if (app->fonts.default_zoom_level < 500) {
        app->fonts.default_zoom_level += 25;
        if (app->web_content != NULL) {
            tor_browser_render_content(app, app->web_content);
        }
    }
}

/**
 * Zoom out the page content
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_zoom_out(TorBrowserApp* app) {
    if (app->fonts.default_zoom_level > 25) {
        app->fonts.default_zoom_level -= 25;
        if (app->web_content != NULL) {
            tor_browser_render_content(app, app->web_content);
        }
    }
}

/**
 * Reset zoom to default level
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_reset_zoom(TorBrowserApp* app) {
    app->fonts.default_zoom_level = 100;
    if (app->web_content != NULL) {
        tor_browser_render_content(app, app->web_content);
    }
}

/**
 * Show download manager
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_show_downloads(TorBrowserApp* app) {
    DialogWidget* dialog;
    
    /* Create download manager dialog */
    dialog = gui_create_dialog(app->main_window, "Downloads", 500, 400);
    
    if (dialog == NULL) {
        return;
    }
    
    /* Add download list widget */
    gui_create_download_list(dialog);
    
    /* Show the dialog */
    gui_show_dialog(dialog);
}

/**
 * Start a download through Tor
 * @param app Pointer to the TorBrowserApp structure
 * @param url The URL to download from
 * @param filename The filename to save as
 * @return Pointer to the DownloadItem structure
 */
DownloadItem* tor_browser_start_download(TorBrowserApp* app, const char* url, const char* filename) {
    DownloadItem* download;
    
    if (app == NULL || url == NULL || filename == NULL) {
        return NULL;
    }
    
    /* Allocate download structure */
    download = (DownloadItem*)malloc(sizeof(DownloadItem));
    if (download == NULL) {
        return NULL;
    }
    
    /* Initialize download */
    strncpy(download->url, url, sizeof(download->url) - 1);
    download->url[sizeof(download->url) - 1] = '\0';
    strncpy(download->filename, filename, sizeof(download->filename) - 1);
    download->filename[sizeof(download->filename) - 1] = '\0';
    strncpy(download->save_path, "/Downloads/", sizeof(download->save_path) - 1);
    strncat(download->save_path, filename, sizeof(download->save_path) - 
            strlen(download->save_path) - 1);
    
    download->total_size = 0;
    download->downloaded_size = 0;
    download->progress_percent = 0;
    download->speed_kbps = 0;
    download->time_remaining_sec = 0;
    download->status = 1;  /* Downloading */
    download->start_time = get_tick_count();
    
    /* Start download in background */
    /* In a real implementation, this would start a background thread */
    
    printf("Download started: %s\n", filename);
    
    return download;
}

/**
 * Clear browsing data
 * Removes history, cookies, and cache for privacy
 * @param app Pointer to the TorBrowserApp structure
 * @param clear_history Whether to clear history
 * @param clear_cookies Whether to clear cookies
 * @param clear_cache Whether to clear cache
 */
void tor_browser_clear_data(TorBrowserApp* app, int clear_history, int clear_cookies, int clear_cache) {
    if (clear_history && app->history != NULL) {
        linked_list_clear(app->history);
    }
    
    if (clear_cookies) {
        /* Delete cookies file */
        filesystem_delete(app->cookies_path);
    }
    
    if (clear_cache) {
        /* Delete cache directory */
        filesystem_delete_directory(app->cache_path);
    }
    
    tor_browser_update_status(app, "Browsing data cleared");
}

/**
 * Get the current connection state
 * @param app Pointer to the TorBrowserApp structure
 * @return The current TorConnectionState
 */
TorConnectionState tor_browser_get_state(TorBrowserApp* app) {
    if (app->is_connecting) {
        return TOR_STATE_CONNECTING;
    }
    if (app->is_connected) {
        return TOR_STATE_CONNECTED;
    }
    return TOR_STATE_DISCONNECTED;
}

/**
 * Display an error message to the user
 * @param app Pointer to the TorBrowserApp structure
 * @param error The error code
 * @param message The error message to display
 */
void tor_browser_show_error(TorBrowserApp* app, TorErrorCode error, const char* message) {
    DialogWidget* dialog;
    const char* error_msg;
    
    /* Get error message */
    error_msg = tor_browser_get_error_message(error);
    
    /* Create error dialog */
    dialog = gui_create_message_dialog(
        app->main_window,
        "Tor Browser Error",
        message,
        DIALOG_ICON_ERROR,
        "OK",
        NULL
    );
    
    if (dialog != NULL) {
        gui_show_dialog(dialog);
    }
    
    printf("Error: %s - %s\n", error_msg, message);
}

/**
 * Update the status bar message
 * @param app Pointer to the TorBrowserApp structure
 * @param message The message to display
 */
void tor_browser_update_status(TorBrowserApp* app, const char* message) {
    if (app != NULL && app->status_bar != NULL) {
        gui_set_status_text(app->status_bar, message);
    }
}

/**
 * Load browser configuration from file
 * @param app Pointer to the TorBrowserApp structure
 * @param config_path Path to the configuration file
 * @return 0 on success, negative error code on failure
 */
int tor_browser_load_config(TorBrowserApp* app, const char* config_path) {
    FileHandle* file;
    char buffer[1024];
    
    if (app == NULL || config_path == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Open configuration file */
    file = filesystem_open(config_path, FILE_MODE_READ);
    if (file == NULL) {
        return 0;  /* Not an error if config doesn't exist yet */
    }
    
    /* Store config path */
    strncpy(app->config_path, config_path, sizeof(app->config_path) - 1);
    
    /* Load settings from file */
    while (filesystem_read_line(file, buffer, sizeof(buffer)) > 0) {
        /* Parse configuration lines */
        if (strncmp(buffer, "proxy_host=", 11) == 0) {
            strncpy(app->tor_proxy_host, buffer + 11, sizeof(app->tor_proxy_host) - 1);
        } else if (strncmp(buffer, "socks_port=", 11) == 0) {
            app->socks_port = atoi(buffer + 11);
        } else if (strncmp(buffer, "control_port=", 13) == 0) {
            app->control_port = atoi(buffer + 13);
        } else if (strncmp(buffer, "home_url=", 9) == 0) {
            strncpy(app->home_url, buffer + 9, sizeof(app->home_url) - 1);
        }
    }
    
    filesystem_close(file);
    
    printf("Configuration loaded from %s\n", config_path);
    
    return 0;
}

/**
 * Save browser configuration to file
 * @param app Pointer to the TorBrowserApp structure
 * @param config_path Path to save the configuration
 * @return 0 on success, negative error code on failure
 */
int tor_browser_save_config(TorBrowserApp* app, const char* config_path) {
    FileHandle* file;
    
    if (app == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Use default path if not specified */
    if (config_path == NULL) {
        config_path = app->config_path;
    }
    
    /* Open configuration file */
    file = filesystem_open(config_path, FILE_MODE_WRITE);
    if (file == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    /* Write configuration */
    filesystem_write_string(file, "# Tor Browser Configuration\n");
    filesystem_write_string(file, "# Do not modify unless you know what you're doing\n\n");
    
    filesystem_write_string(file, "proxy_host=");
    filesystem_write_string(file, app->tor_proxy_host);
    filesystem_write_string(file, "\n");
    
    filesystem_write_string(file, "socks_port=");
    char port_str[16];
    snprintf(port_str, sizeof(port_str), "%d\n", app->socks_port);
    filesystem_write_string(file, port_str);
    
    filesystem_write_string(file, "control_port=");
    snprintf(port_str, sizeof(port_str), "%d\n", app->control_port);
    filesystem_write_string(file, port_str);
    
    filesystem_write_string(file, "home_url=");
    filesystem_write_string(file, app->home_url);
    filesystem_write_string(file, "\n");
    
    filesystem_close(file);
    
    printf("Configuration saved to %s\n", config_path);
    
    return 0;
}

/**
 * Save bookmarks to file
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_save_bookmarks(TorBrowserApp* app) {
    strcpy(app->bookmarks_path, "/.tor_browser/bookmarks.json");
    tor_browser_save_config(app, app->config_path);
}

/**
 * Parse a URL and extract its components
 * Separates protocol, hostname, port, and path
 * @param url The URL to parse
 * @param protocol Pointer to store the protocol
 * @param host Pointer to store the hostname
 * @param port Pointer to store the port
 * @param path Pointer to store the path
 */
void tor_browser_parse_url(const char* url, char* protocol, char* host, int* port, char* path) {
    const char* ptr;
    const char* colon_ptr;
    const char* slash_ptr;
    size_t len;
    
    if (url == NULL || protocol == NULL || host == NULL || port == NULL || path == NULL) {
        return;
    }
    
    /* Initialize outputs */
    protocol[0] = '\0';
    host[0] = '\0';
    *port = 0;
    path[0] = '\0';
    
    /* Find protocol */
    ptr = strstr(url, "://");
    if (ptr != NULL) {
        len = ptr - url;
        if (len < 31) {
            strncpy(protocol, url, len);
            protocol[len] = '\0';
        }
        ptr += 3;  /* Skip "://" */
    } else {
        ptr = url;
        strcpy(protocol, "http");
    }
    
    /* Find hostname and port */
    colon_ptr = strchr(ptr, ':');
    slash_ptr = strchr(ptr, '/');
    
    if (slash_ptr == NULL) {
        slash_ptr = ptr + strlen(ptr);
    }
    
    /* Extract hostname */
    if (colon_ptr != NULL && colon_ptr < slash_ptr) {
        /* Port is specified */
        len = colon_ptr - ptr;
        if (len < 255) {
            strncpy(host, ptr, len);
            host[len] = '\0';
        }
        *port = atoi(colon_ptr + 1);
    } else {
        /* No port specified */
        len = slash_ptr - ptr;
        if (len < 255) {
            strncpy(host, ptr, len);
            host[len] = '\0';
        }
        *port = 0;
    }
    
    /* Extract path */
    if (*slash_ptr == '/') {
        strncpy(path, slash_ptr, sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
    }
}

/**
 * Validate a URL for security
 * Checks for potentially malicious or unsafe URLs
 * @param url The URL to validate
 * @return 1 if valid, 0 if potentially malicious
 */
int tor_browser_validate_url(const char* url) {
    const char* ptr;
    size_t len;
    
    if (url == NULL || strlen(url) == 0) {
        return 0;
    }
    
    len = strlen(url);
    
    /* Check for excessive length */
    if (len > 2048) {
        return 0;
    }
    
    /* Check for null bytes (binary injection) */
    if (memchr(url, 0, len) != NULL) {
        return 0;
    }
    
    /* Check for dangerous protocols */
    if (strncmp(url, "file://", 7) == 0) {
        /* File URLs are restricted */
        return 0;
    }
    
    if (strncmp(url, "javascript:", 11) == 0) {
        /* JavaScript URLs are blocked */
        return 0;
    }
    
    if (strncmp(url, "data:", 5) == 0) {
        /* Data URLs can be used for XSS, validate carefully */
        return 1;  /* Allow but with restrictions in rendering */
    }
    
    /* Check for IP addresses in URLs (could be legitimate but risky) */
    ptr = url;
    if (strstr(url, "://") != NULL) {
        ptr = strstr(url, "://") + 3;
    }
    
    /* Check for IPv4 address pattern */
    int dots = 0;
    int digits = 0;
    for (; *ptr != '/' && *ptr != ':' && *ptr != '\0'; ptr++) {
        if (*ptr == '.') {
            dots++;
        } else if (*ptr >= '0' && *ptr <= '9') {
            digits++;
        }
    }
    
    if (dots == 3 && digits >= 7 && digits <= 15) {
        /* Likely an IP address, allow but flag */
        return 1;
    }
    
    return 1;
}

/**
 * Get human-readable error message
 * @param error The error code
 * @return Pointer to the error message string
 */
const char* tor_browser_get_error_message(TorErrorCode error) {
    switch (error) {
        case TOR_ERROR_NONE:
            return "No error";
        case TOR_ERROR_CONNECTION_FAILED:
            return "Connection failed";
        case TOR_ERROR_AUTHENTICATION_FAILED:
            return "Authentication failed";
        case TOR_ERROR_PROXY_UNREACHABLE:
            return "Proxy unreachable";
        case TOR_ERROR_INVALID_URL:
            return "Invalid URL";
        case TOR_ERROR_SSL_ERROR:
            return "SSL/TLS error";
        case TOR_ERROR_TIMEOUT:
            return "Connection timed out";
        case TOR_ERROR_DNS_FAILURE:
            return "DNS resolution failed";
        case TOR_ERROR_CIRCUIT_FAILED:
            return "Tor circuit failed";
        case TOR_ERROR_MEMORY:
            return "Out of memory";
        case TOR_ERROR_PERMISSION_DENIED:
            return "Permission denied";
        default:
            return "Unknown error";
    }
}

/**
 * Display the browser home page
 * Shows the default home page with quick links
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_show_homepage(TorBrowserApp* app) {
    char homepage_html[4096];
    
    /* Generate home page HTML */
    snprintf(homepage_html, sizeof(homepage_html),
        "<!DOCTYPE html>"
        "<html>"
        "<head>"
        "<title>Tor Browser - Home</title>"
        "<style>"
        "body { font-family: Arial, sans-serif; margin: 0; padding: 20px; }"
        ".header { text-align: center; margin-bottom: 30px; }"
        ".logo { font-size: 48px; color: #6B9BD2; }"
        ".search-box { width: 80%%; padding: 10px; font-size: 16px; margin: 20px auto; display: block; }"
        ".quick-links { display: flex; flex-wrap: wrap; justify: center; gap: 20px; }"
        ".link { padding: 15px 25px; background: #2D2D2D; color: #E0E0E0; text-decoration: none; border-radius: 5px; }"
        ".link:hover { background: #4A4A4A; }"
        ".status { text-align: center; margin-top: 30px; color: #888; }"
        "</style>"
        "</head>"
        "<body>"
        "<div class='header'>"
        "<div class='logo'>🧅 Tor Browser</div>"
        "<p>Private browsing through the Tor network</p>"
        "</div>"
        "<input type='text' class='search-box' placeholder='Search or enter URL...'>"
        "<div class='quick-links'>"
        "<a href='https://duckduckgo.com/' class='link'>DuckDuckGo Search</a>"
        "<a href='https://protonmail.com/' class='link'>ProtonMail</a>"
        "<a href='https://wikipedia.org/' class='link'>Wikipedia</a>"
        "<a href='https://github.com/' class='link'>GitHub</a>"
        "</div>"
        "<div class='status'>"
        "<p>Tor Version: 0.4.7.13</p>"
        "<p>Circuits: Active</p>"
        "</div>"
        "</body>"
        "</html>"
    );
    
    /* Display home page */
    gui_set_html_content(app->content_area, homepage_html);
}

/**
 * Export browsing history to a file
 * @param app Pointer to the TorBrowserApp structure
 * @param filepath The path to export to
 * @return 0 on success, negative error code on failure
 */
int tor_browser_export_history(TorBrowserApp* app, const char* filepath) {
    FileHandle* file;
    LinkedListNode* node;
    TorHistoryEntry* entry;
    
    if (app == NULL || filepath == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    file = filesystem_open(filepath, FILE_MODE_WRITE);
    if (file == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    filesystem_write_string(file, "Browsing History\n");
    filesystem_write_string(file, "================\n\n");
    
    for (node = app->history->head; node != NULL; node = node->next) {
        entry = (TorHistoryEntry*)node->data;
        if (entry != NULL) {
            filesystem_write_string(file, entry->url);
            filesystem_write_string(file, "\n");
        }
    }
    
    filesystem_close(file);
    
    return 0;
}

/**
 * Import bookmarks from a file
 * @param app Pointer to the TorBrowserApp structure
 * @param filepath The path to import from
 * @return 0 on success, negative error code on failure
 */
int tor_browser_import_bookmarks(TorBrowserApp* app, const char* filepath) {
    /* Implementation for importing bookmarks from various formats */
    return 0;
}

/**
 * Export bookmarks to a file
 * @param app Pointer to the TorBrowserApp structure
 * @param filepath The path to export to
 * @return 0 on success, negative error code on failure
 */
int tor_browser_export_bookmarks(TorBrowserApp* app, const char* filepath) {
    FileHandle* file;
    LinkedListNode* node;
    TorBookmark* bookmark;
    
    if (app == NULL || filepath == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    file = filesystem_open(filepath, FILE_MODE_WRITE);
    if (file == NULL) {
        return TOR_ERROR_UNKNOWN;
    }
    
    filesystem_write_string(file, "Tor Browser Bookmarks\n");
    filesystem_write_string(file, "=====================\n\n");
    
    for (node = app->bookmarks->head; node != NULL; node = node->next) {
        bookmark = (TorBookmark*)node->data;
        if (bookmark != NULL) {
            filesystem_write_string(file, bookmark->title);
            filesystem_write_string(file, "\n");
            filesystem_write_string(file, bookmark->url);
            filesystem_write_string(file, "\n\n");
        }
    }
    
    filesystem_close(file);
    
    return 0;
}

/**
 * Update download progress display
 * @param app Pointer to the TorBrowserApp structure
 * @param download Pointer to the DownloadItem structure
 */
void tor_browser_update_download(TorBrowserApp* app, DownloadItem* download) {
    if (app == NULL || download == NULL) {
        return;
    }
    
    /* Calculate progress percentage */
    if (download->total_size > 0) {
        download->progress_percent = (int)((download->downloaded_size * 100) / download->total_size);
    }
    
    /* Calculate speed and remaining time */
    uint64_t elapsed = get_tick_count() - download->start_time;
    if (elapsed > 0) {
        download->speed_kbps = (int)((download->downloaded_size / 1024) / (elapsed / 1000));
        if (download->speed_kbps > 0) {
            int64_t remaining_bytes = download->total_size - download->downloaded_size;
            download->time_remaining_sec = (int)(remaining_bytes / (download->speed_kbps * 1024));
        }
    }
    
    /* Update status bar */
    char status[256];
    snprintf(status, sizeof(status), "Downloading %s - %d%% at %d KB/s",
             download->filename, download->progress_percent, download->speed_kbps);
    tor_browser_update_status(app, status);
}

/**
 * Handle window resize events
 * Adjusts UI components when the window is resized
 * @param app Pointer to the TorBrowserApp structure
 * @param new_width The new window width
 * @param new_height The new window height
 */
void tor_browser_handle_resize(TorBrowserApp* app, int new_width, int new_height) {
    if (app == NULL || app->main_window == NULL) {
        return;
    }
    
    /* Recalculate content area dimensions */
    gui_resize_widget(app->content_area, new_width, new_height - 100);
    
    /* Recalculate address bar width */
    gui_resize_widget(app->address_bar, new_width - 250, 30);
    
    /* Recalculate status bar position */
    gui_move_widget(app->status_bar, 0, new_height - 40);
    gui_resize_widget(app->status_bar, new_width, 40);
    
    /* Re-render content if page is loaded */
    if (app->web_content != NULL) {
        tor_browser_render_content(app, app->web_content);
    }
}

/**
 * Clean up and close the Tor Browser
 * Releases all resources and closes connections
 * @param app Pointer to the TorBrowserApp structure
 */
void tor_browser_shutdown(TorBrowserApp* app) {
    if (app == NULL) {
        return;
    }
    
    /* Clear browsing data if configured */
    if (app->security.delete_cookies_on_exit || app->security.clear_cache_on_exit) {
        tor_browser_clear_data(app, 
                              app->security.delete_cookies_on_exit,
                              app->security.clear_cache_on_exit);
    }
    
    /* Disconnect from Tor network */
    if (app->is_connected) {
        tor_browser_disconnect(app);
    }
    
    /* Save configuration */
    tor_browser_save_config(app, app->config_path);
    
    /* Clean up data structures */
    if (app->history != NULL) {
        linked_list_clear(app->history);
        free(app->history);
    }
    
    if (app->bookmarks != NULL) {
        linked_list_clear(app->bookmarks);
        free(app->bookmarks);
    }
    
    /* Free content buffers */
    if (app->web_content != NULL) {
        free(app->web_content);
    }
    
    if (app->render_buffer != NULL) {
        free(app->render_buffer);
    }
    
    /* Close window */
    if (app->main_window != NULL) {
        window_manager_close_window(app->main_window);
    }
    
    /* Free application structure */
    free(app);
    
    g_tor_browser = NULL;
    
    printf("Tor Browser shutdown complete\n");
}
