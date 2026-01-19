/**
 * @file pdf_reader.h
 * @brief PDF Reader Application Header File
 *
 * This file defines the public interface for the native PDF document reader,
 * providing document loading, page rendering, navigation, and search functionality.
 *
 * @author MiniMax Agent
 * @date 2025
 */

#ifndef PDF_READER_H
#define PDF_READER_H

#include <stdbool.h>
#include <stdint.h>
#include "apps/app_framework.h"

/**
 * @brief PDF Render Quality
 */
typedef enum {
    PDF_QUALITY_LOW,      /**< Low quality (fast) */
    PDF_QUALITY_MEDIUM,   /**< Medium quality */
    PDF_QUALITY_HIGH,     /**< High quality (best) */
    PDF_QUALITY_COUNT     /**< Quality count */
} pdf_quality_t;

/**
 * @brief PDF Page Mode
 */
typedef enum {
    PDF_PAGE_MODE_SINGLE,     /**< Single page display */
    PDF_PAGE_MODE_CONTINUOUS, /**< Continuous scroll */
    PDF_PAGE_MODE_TWO_PAGE,   /**< Two page display */
    PDF_PAGE_MODE_BOOK,       /**< Book mode */
    PDF_PAGE_MODE_COUNT       /**< Mode count */
} pdf_page_mode_t;

/**
 * @brief PDF Document Information Structure
 */
typedef struct {
    char title[256];          /**< Title */
    char author[128];         /**< Author */
    char subject[256];        /**< Subject */
    char keywords[512];       /**< Keywords */
    char creator[128];        /**< Creator */
    char producer[128];       /**< Producer */
    uint32_t page_count;      /**< Page count */
    uint64_t file_size;       /**< File size */
    uint32_t width;           /**< Page width */
    uint32_t height;          /**< Page height */
    bool encrypted;           /**< Encrypted flag */
    bool has_annotations;     /**< Annotations flag */
    bool has_bookmarks;       /**< Bookmarks flag */
} pdf_info_t;

/**
 * @brief PDF Bookmark Structure
 */
typedef struct pdf_bookmark {
    char title[256];              /**< Bookmark title */
    uint32_t page_num;            /**< Page number */
    float position_x;             /**< X position */
    float position_y;             /**< Y position */
    struct pdf_bookmark* children;/**< Child bookmarks */
    struct pdf_bookmark* next;    /**< Next bookmark */
} pdf_bookmark_t;

/**
 * @brief PDF Annotation Structure
 */
typedef struct {
    uint32_t page_num;            /**< Page number */
    float position_x;             /**< X position */
    float position_y;             /**< Y position */
    float width;                  /**< Width */
    float height;                 /**< Height */
    char* content;                /**< Content */
    char* author;                 /**< Author */
    uint32_t color;               /**< Color */
    uint64_t timestamp;           /**< Timestamp */
    bool is_highlight;            /**< Highlight flag */
} pdf_annotation_t;

/**
 * @brief PDF Reader Configuration Structure
 */
typedef struct {
    pdf_quality_t render_quality;     /**< Render quality */
    pdf_page_mode_t page_mode;        /**< Page mode */
    float default_zoom;               /**< Default zoom */
    bool show_toolbar;                /**< Show toolbar */
    bool show_statusbar;              /**< Show status bar */
    bool show_thumbnails;             /**< Show thumbnails */
    bool smooth_scrolling;            /**< Smooth scrolling */
    bool enable_text_selection;       /**< Enable text selection */
    bool enable_annotations;          /**< Enable annotations */
    bool dark_mode;                   /**< Dark mode */
    char default_font[128];           /**< Default font */
    uint32_t text_selection_color;    /**< Text selection color */
} pdf_config_t;

/**
 * @brief PDF Reader Application Structure
 */
typedef struct pdf_reader_app {
    void* internal;               /**< Internal data */
    app_window_t* window;         /**< Main window */
    app_widget_t* toolbar;        /**< Toolbar */
    app_widget_t* viewport;       /**< Viewport */
    app_widget_t* thumbnail_panel;/**< Thumbnail panel */
    app_widget_t* status_bar;     /**< Status bar */
    app_widget_t* search_panel;   /**< Search panel */
    app_widget_t* bookmark_panel; /**< Bookmark panel */
    pdf_info_t* info;             /**< Document info */
    pdf_bookmark_t* bookmarks;    /**< Bookmark list */
    pdf_annotation_t* annotations;/**< Annotation list */
    pdf_config_t config;          /**< Configuration */
    char current_file[512];       /**< Current file */
} pdf_reader_app_t;

/* ============================================================================
 * Core API Functions
 * ============================================================================ */

/**
 * @brief Create PDF Reader
 * @return pdf_reader_app_t* Reader pointer
 */
pdf_reader_app_t* pdf_reader_create(void);

/**
 * @brief Destroy PDF Reader
 * @param app Reader pointer
 */
void pdf_reader_destroy(pdf_reader_app_t* app);

/**
 * @brief Initialize PDF Reader
 * @param app Reader pointer
 * @return int Initialization result (0 for success)
 */
int pdf_reader_init(pdf_reader_app_t* app);

/**
 * @brief Run PDF Reader
 * @param app Reader pointer
 */
void pdf_reader_run(pdf_reader_app_t* app);

/**
 * @brief Show PDF Reader
 * @param app Reader pointer
 */
void pdf_reader_show(pdf_reader_app_t* app);

/**
 * @brief Hide PDF Reader
 * @param app Reader pointer
 */
void pdf_reader_hide(pdf_reader_app_t* app);

/* ============================================================================
 * File Operations API
 * ============================================================================ */

/**
 * @brief Open PDF File
 * @param app Reader pointer
 * @param filepath File path
 * @return bool Open result
 */
bool pdf_reader_open(pdf_reader_app_t* app, const char* filepath);

/**
 * @brief Open File Dialog
 * @param app Reader pointer
 * @return bool Open result
 */
bool pdf_reader_open_dialog(pdf_reader_app_t* app);

/**
 * @brief Close Current Document
 * @param app Reader pointer
 */
void pdf_reader_close(pdf_reader_app_t* app);

/**
 * @brief Save Document
 * @param app Reader pointer
 * @return bool Save result
 */
bool pdf_reader_save(pdf_reader_app_t* app);

/**
 * @brief Save As
 * @param app Reader pointer
 * @param filepath Target path
 * @return bool Save result
 */
bool pdf_reader_save_as(pdf_reader_app_t* app, const char* filepath);

/**
 * @brief Print Document
 * @param app Reader pointer
 * @return bool Print result
 */
bool pdf_reader_print(pdf_reader_app_t* app);

/**
 * @brief Get Recently Opened Files
 * @param app Reader pointer
 * @param count Output count
 * @return char** File path array
 */
char** pdf_reader_get_recent_files(pdf_reader_app_t* app, size_t* count);

/**
 * @brief Clear Recent Files
 * @param app Reader pointer
 */
void pdf_reader_clear_recent(pdf_reader_app_t* app);

/* ============================================================================
 * Page Navigation API
 * ============================================================================ */

/**
 * @brief Go to Specified Page
 * @param app Reader pointer
 * @param page_num Page number (0-based)
 */
void pdf_reader_goto_page(pdf_reader_app_t* app, uint32_t page_num);

/**
 * @brief Go to First Page
 * @param app Reader pointer
 */
void pdf_reader_goto_first(pdf_reader_app_t* app);

/**
 * @brief Go to Last Page
 * @param app Reader pointer
 */
void pdf_reader_goto_last(pdf_reader_app_t* app);

/**
 * @brief Go to Previous Page
 * @param app Reader pointer
 */
void pdf_reader_prev_page(pdf_reader_app_t* app);

/**
 * @brief Go to Next Page
 * @param app Reader pointer
 */
void pdf_reader_next_page(pdf_reader_app_t* app);

/**
 * @brief Get Current Page Number
 * @param app Reader pointer
 * @return uint32_t Current page number
 */
uint32_t pdf_reader_get_current_page(pdf_reader_app_t* app);

/**
 * @brief Get Total Page Count
 * @param app Reader pointer
 * @return uint32_t Total page count
 */
uint32_t pdf_reader_get_page_count(pdf_reader_app_t* app);

/* ============================================================================
 * Zoom Control API
 * ============================================================================ */

/**
 * @brief Set Zoom Level
 * @param app Reader pointer
 * @param zoom Zoom level (percentage)
 */
void pdf_reader_set_zoom(pdf_reader_app_t* app, float zoom);

/**
 * @brief Zoom In
 * @param app Reader pointer
 */
void pdf_reader_zoom_in(pdf_reader_app_t* app);

/**
 * @brief Zoom Out
 * @param app Reader pointer
 */
void pdf_reader_zoom_out(pdf_reader_app_t* app);

/**
 * @brief Fit to Width
 * @param app Reader pointer
 */
void pdf_reader_fit_width(pdf_reader_app_t* app);

/**
 * @brief Fit to Page
 * @param app Reader pointer
 */
void pdf_reader_fit_page(pdf_reader_app_t* app);

/**
 * @brief Get Current Zoom
 * @param app Reader pointer
 * @return float Current zoom level
 */
float pdf_reader_get_zoom(pdf_reader_app_t* app);

/* ============================================================================
 * Page Mode API
 * ============================================================================ */

/**
 * @brief Set Page Mode
 * @param app Reader pointer
 * @param mode Page mode
 */
void pdf_reader_set_page_mode(pdf_reader_app_t* app, pdf_page_mode_t mode);

/**
 * @brief Get Current Page Mode
 * @param app Reader pointer
 * @return pdf_page_mode_t Current mode
 */
pdf_page_mode_t pdf_reader_get_page_mode(pdf_reader_app_t* app);

/**
 * @brief Rotate Page
 * @param app Reader pointer
 * @param degrees Rotation angle (multiple of 90)
 */
void pdf_reader_rotate_page(pdf_reader_app_t* app, int degrees);

/* ============================================================================
 * Document Information API
 * ============================================================================ */

/**
 * @brief Get Document Information
 * @param app Reader pointer
 * @return pdf_info_t* Document info pointer
 */
pdf_info_t* pdf_reader_get_info(pdf_reader_app_t* app);

/**
 * @brief Get Document Path
 * @param app Reader pointer
 * @return const char* File path
 */
const char* pdf_reader_get_file_path(pdf_reader_app_t* app);

/**
 * @brief Get File Name
 * @param app Reader pointer
 * @return const char* File name
 */
const char* pdf_reader_get_file_name(pdf_reader_app_t* app);

/* ============================================================================
 * Bookmark API
 * ============================================================================ */

/**
 * @brief Add Bookmark
 * @param app Reader pointer
 * @param title Bookmark title
 * @param page_num Page number
 * @return int Bookmark ID
 */
int pdf_reader_add_bookmark(pdf_reader_app_t* app, const char* title, uint32_t page_num);

/**
 * @brief Remove Bookmark
 * @param app Reader pointer
 * @param bookmark_id Bookmark ID
 */
void pdf_reader_remove_bookmark(pdf_reader_app_t* app, int bookmark_id);

/**
 * @brief Go to Bookmark
 * @param app Reader pointer
 * @param bookmark_id Bookmark ID
 */
void pdf_reader_goto_bookmark(pdf_reader_app_t* app, int bookmark_id);

/**
 * @brief Get Bookmark List
 * @param app Reader pointer
 * @return pdf_bookmark_t* Bookmark root node
 */
pdf_bookmark_t* pdf_reader_get_bookmarks(pdf_reader_app_t* app);

/**
 * @brief Export Bookmarks
 * @param app Reader pointer
 * @param filepath Target path
 * @return bool Export result
 */
bool pdf_reader_export_bookmarks(pdf_reader_app_t* app, const char* filepath);

/**
 * @brief Import Bookmarks
 * @param app Reader pointer
 * @param filepath Source path
 * @return bool Import result
 */
bool pdf_reader_import_bookmarks(pdf_reader_app_t* app, const char* filepath);

/* ============================================================================
 * Annotation API
 * ============================================================================ */

/**
 * @brief Add Highlight Annotation
 * @param app Reader pointer
 * @param page_num Page number
 * @param x X coordinate
 * @param y Y coordinate
 * @param width Width
 * @param height Height
 * @param color Color
 * @return int Annotation ID
 */
int pdf_reader_add_highlight(pdf_reader_app_t* app, uint32_t page_num,
                              float x, float y, float width, float height, uint32_t color);

/**
 * @brief Add Text Annotation
 * @param app Reader pointer
 * @param page_num Page number
 * @param x X coordinate
 * @param y Y coordinate
 * @param content Content
 * @return int Annotation ID
 */
int pdf_reader_add_text_annotation(pdf_reader_app_t* app, uint32_t page_num,
                                    float x, float y, const char* content);

/**
 * @brief Remove Annotation
 * @param app Reader pointer
 * @param annotation_id Annotation ID
 */
void pdf_reader_remove_annotation(pdf_reader_app_t* app, int annotation_id);

/**
 * @brief Get Page Annotations
 * @param app Reader pointer
 * @param page_num Page number
 * @return pdf_annotation_t* Annotation list
 */
pdf_annotation_t* pdf_reader_get_page_annotations(pdf_reader_app_t* app, uint32_t page_num);

/**
 * @brief Show/Hide Annotations
 * @param app Reader pointer
 * @param visible Visibility
 */
void pdf_reader_show_annotations(pdf_reader_app_t* app, bool visible);

/* ============================================================================
 * Search API
 * ============================================================================ */

/**
 * @brief Search Text
 * @param app Reader pointer
 * @param query Search keyword
 * @param case_sensitive Case sensitive flag
 * @param whole_word Whole word flag
 * @return int Match count
 */
int pdf_reader_search(pdf_reader_app_t* app, const char* query,
                      bool case_sensitive, bool whole_word);

/**
 * @brief Go to Next Search Result
 * @param app Reader pointer
 */
void pdf_reader_search_next(pdf_reader_app_t* app);

/**
 * @brief Go to Previous Search Result
 * @param app Reader pointer
 */
void pdf_reader_search_prev(pdf_reader_app_t* app);

/**
 * @brief Clear Search Results
 * @param app Reader pointer
 */
void pdf_reader_clear_search(pdf_reader_app_t* app);

/**
 * @brief Get Search Result Count
 * @param app Reader pointer
 * @return int Result count
 */
int pdf_reader_get_search_count(pdf_reader_app_t* app);

/* ============================================================================
 * Text Selection API
 * ============================================================================ */

/**
 * @brief Select Text
 * @param app Reader pointer
 * @param page_num Page number
 * @param start_x Start X
 * @param start_y Start Y
 * @param end_x End X
 * @param end_y End Y
 * @return char* Selected text
 */
char* pdf_reader_select_text(pdf_reader_app_t* app, uint32_t page_num,
                             float start_x, float start_y, float end_x, float end_y);

/**
 * @brief Copy Selected Text
 * @param app Reader pointer
 * @return bool Copy result
 */
bool pdf_reader_copy_selection(pdf_reader_app_t* app);

/**
 * @brief Clear Selection
 * @param app Reader pointer
 */
void pdf_reader_clear_selection(pdf_reader_app_t* app);

/**
 * @brief Select All
 * @param app Reader pointer
 */
void pdf_reader_select_all(pdf_reader_app_t* app);

/* ============================================================================
 * Configuration API
 * ============================================================================ */

/**
 * @brief Load Configuration
 * @param app Reader pointer
 * @param filepath Settings file path
 * @return bool Load result
 */
bool pdf_reader_load_config(pdf_reader_app_t* app, const char* filepath);

/**
 * @brief Save Configuration
 * @param app Reader pointer
 * @param filepath Settings file path
 * @return bool Save result
 */
bool pdf_reader_save_config(pdf_reader_app_t* app, const char* filepath);

/**
 * @brief Get Default Configuration
 * @return pdf_config_t Default configuration
 */
pdf_config_t pdf_reader_get_default_config(void);

/**
 * @brief Set Configuration
 * @param app Reader pointer
 * @param config Configuration pointer
 */
void pdf_reader_set_config(pdf_reader_app_t* app, pdf_config_t* config);

/**
 * @brief Reset to Default Configuration
 * @param app Reader pointer
 */
void pdf_reader_reset_config(pdf_reader_app_t* app);

/* ============================================================================
 * Rendering API
 * ============================================================================ */

/**
 * @brief Render Page to Buffer
 * @param app Reader pointer
 * @param page_num Page number
 * @param buffer Output buffer
 * @param buffer_width Buffer width
 * @param buffer_height Buffer height
 * @param zoom Zoom level
 * @return bool Render result
 */
bool pdf_reader_render_page(pdf_reader_app_t* app, uint32_t page_num,
                            uint8_t* buffer, int buffer_width, int buffer_height,
                            float zoom);

/**
 * @brief Render Thumbnail
 * @param app Reader pointer
 * @param page_num Page number
 * @param buffer Output buffer
 * @param width Width
 * @param height Height
 * @return bool Render result
 */
bool pdf_reader_render_thumbnail(pdf_reader_app_t* app, uint32_t page_num,
                                  uint8_t* buffer, int width, int height);

/**
 * @brief Set Render Quality
 * @param app Reader pointer
 * @param quality Quality level
 */
void pdf_reader_set_render_quality(pdf_reader_app_t* app, pdf_quality_t quality);

/**
 * @brief Re-render Current Page
 * @param app Reader pointer
 */
void pdf_reader_rerender(pdf_reader_app_t* app);

/* ============================================================================
 * Quick Open API
 * ============================================================================ */

/**
 * @brief Quick Open PDF File
 * @param filepath File path
 */
void pdf_reader_quick_open(const char* filepath);

/**
 * @brief Open from Command Line
 * @param argc Argument count
 * @param argv Argument array
 * @return int Exit code
 */
int pdf_reader_from_commandline(int argc, char** argv);

#endif /* PDF_READER_H */
