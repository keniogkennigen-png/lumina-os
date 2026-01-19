/*
 * LuminaOS Text Editor Header - "LuminaEdit"
 * A nano-like text editor with syntax highlighting
 */

#ifndef __EDITOR_H
#define __EDITOR_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * Editor configuration
 */
#define EDITOR_TAB_STOP           4
#define EDITOR_QUIT_TIMES         3
#define EDITOR_SCROLL_THRESHOLD   3
#define EDITOR_MAX_LINE_LENGTH    8192
#define EDITOR_MAX_OPEN_FILES     16

/*
 * Editor key definitions
 */
#define EDITOR_KEY_UP             1000
#define EDITOR_KEY_DOWN           1001
#define EDITOR_KEY_LEFT           1002
#define EDITOR_KEY_RIGHT          1003
#define EDITOR_KEY_HOME           1004
#define EDITOR_KEY_END            1005
#define EDITOR_KEY_PAGEUP         1006
#define EDITOR_KEY_PAGEDOWN       1007
#define EDITOR_KEY_BACKSPACE      1008
#define EDITOR_KEY_DEL            1009
#define EDITOR_KEY_ESC            1010
#define EDITOR_KEY_ENTER          1011
#define EDITOR_KEY_TAB            1012
#define EDITOR_KEY_F1             1101
#define EDITOR_KEY_F2             1102
#define EDITOR_KEY_F3             1103
#define EDITOR_KEY_F4             1104
#define EDITOR_KEY_F5             1105
#define EDITOR_KEY_F6             1106
#define EDITOR_KEY_F7             1107
#define EDITOR_KEY_F8             1108
#define EDITOR_KEY_F9             1109
#define EDITOR_KEY_F10            1110
#define EDITOR_KEY_F11            1111
#define EDITOR_KEY_F12            1112

/*
 * Control key helper
 */
#define CTRL_KEY(c)               ((c) & 0x1f)

/*
 * Highlight types
 */
typedef enum {
    HL_NORMAL = 0,
    HL_COMMENT,
    HL_MLCOMMENT,
    HL_KEYWORD,
    HL_STRING,
    HL_NUMBER,
    HL_MATCH
} highlight_type_t;

/*
 * Syntax highlighting definition
 */
typedef struct {
    const char *filetype;
    char **extensions;
    char **keywords;
    const char *single_comment;
    const char *multi_comment_start;
    const char *multi_comment_end;
    char string_char;
    uint32_t highlight_color;
    uint32_t keyword_color;
    uint32_t comment_color;
    uint32_t string_color;
} syntax_highlight_t;

/*
 * Editor row structure
 */
typedef struct {
    char *data;       /* Original text */
    char *render;     /* Rendered text (tabs expanded) */
    size_t size;      /* Original size */
    size_t rsize;     /* Rendered size */
    uint8_t *highlight; /* Syntax highlighting */
    bool hl_open_comment; /* Multi-line comment continues */
} erow_t;

/*
 * Editor configuration
 */
typedef struct {
    int screen_rows;
    int screen_cols;
    int row_offset;
    int col_offset;
    int cursor_x;
    int cursor_y;
    bool insert_mode;
    bool show_line_numbers;
    bool show_whitespace;
    bool word_wrap;
    int tab_width;
    bool auto_indent;
    bool syntax_highlight;
    bool auto_save;
    int auto_save_interval;
    char *font_name;
    int font_size;
    uint32_t bg_color;
    uint32_t fg_color;
    uint32_t cursor_color;
    uint32_t line_number_color;
    uint32_t status_bar_color;
} editor_config_t;

/*
 * Editor state
 */
typedef struct {
    /* File information */
    char *filename;
    bool dirty;
    bool modified;
    bool readonly;

    /* Content */
    erow_t *rows;
    size_t num_rows;

    /* View state */
    int row_offset;
    int col_offset;
    int cursor_x;
    int cursor_y;

    /* Configuration */
    editor_config_t config;

    /* Syntax highlighting */
    syntax_highlight_t *syntax;

    /* Status */
    char *status_message;
    uint64_t status_time;

    /* Control */
    int quit_times;

    /* Application reference */
    void *app;
} editor_t;

/*
 * Function declarations
 */
int editor_init(editor_t *ed, int argc, char **argv);
void editor_main(editor_t *ed, int argc, char **argv);
void editor_cleanup(editor_t *ed);

int editor_load_file(editor_t *ed, const char *filename);
int editor_save_file(editor_t *ed, const char *filename);

void editor_insert_row(editor_t *ed, size_t at, const char *s, size_t len);
void editor_delete_row(editor_t *ed, size_t at);

void editor_insert_char(editor_t *ed, int c);
void editor_delete_char(editor_t *ed);
void editor_insert_newline(editor_t *ed);

void editor_update_row(editor_t *ed, size_t idx);
void editor_select_syntax(editor_t *ed, const char *filename);
void editor_highlight_syntax(editor_t *ed, erow_t *row);

void editor_set_status(editor_t *ed, const char *msg);
void editor_move_cursor(editor_t *ed, int key);
void editor_scroll(editor_t *ed);
void editor_process_keypress(editor_t *ed, int c);

/*
 * Paint function for UI integration
 */
void editor_paint(editor_t *ed, painter_t *painter, int x, int y,
                  int width, int height);

/*
 * Event handlers
 */
void editor_on_key(editor_t *ed, int key, bool pressed);
void editor_on_mouse(editor_t *ed, int x, int y, int button, bool pressed);
void editor_on_resize(editor_t *ed, int width, int height);

/*
 * Find functionality
 */
typedef struct {
    char *query;
    bool case_sensitive;
    bool whole_word;
    bool wrap_around;
    bool backward;
    bool highlight_all;
} find_config_t;

int editor_find(editor_t *ed, find_config_t *config);
void editor_find_next(editor_t *ed);
void editor_find_prev(editor_t *ed);

/*
 * Undo/Redo functionality
 */
#define EDITOR_UNDO_LIMIT         256

typedef enum {
    UNDO_INSERT = 0,
    UNDO_DELETE,
    UNDO_REPLACE
} undo_type_t;

typedef struct undo_entry {
    undo_type_t type;
    size_t row;
    size_t col;
    size_t length;
    char *text;
    struct undo_entry *next;
} undo_entry_t;

void editor_undo(editor_t *ed);
void editor_redo(editor_t *ed);
bool editor_can_undo(editor_t *ed);
bool editor_can_redo(editor_t *ed);

/*
 * Clipboard functionality
 */
void editor_copy(editor_t *ed);
void editor_cut(editor_t *ed);
void editor_paste(editor_t *ed);
bool editor_has_selection(editor_t *ed);
void editor_clear_selection(editor_t *ed);

/*
 * Indentation
 */
void editor_indent(editor_t *ed);
void editor_unindent(editor_t *ed);
void editor_toggle_comment(editor_t *ed);

/*
 * Go to line
 */
void editor_goto_line(editor_t *ed, size_t line);

/*
 * File encoding
 */
typedef enum {
    ENCODING_UTF8 = 0,
    ENCODING_UTF16LE,
    ENCODING_UTF16BE,
    ENCODING_LATIN1,
    ENCODING_ASCII
} file_encoding_t;

void editor_set_encoding(editor_t *ed, file_encoding_t encoding);
file_encoding_t editor_get_encoding(editor_t *ed);

/*
 * Line ending
 */
typedef enum {
    LINEENDING_LF = 0,     /* Unix/Linux */
    LINEENDING_CRLF,       /* Windows */
    LINEENDING_CR          /* Old Mac */
} line_ending_t;

void editor_set_line_ending(editor_t *ed, line_ending_t ending);
line_ending_t editor_get_line_ending(editor_t *ed);

/*
 * External declarations
 */
extern editor_t *editor_instance;

#endif /* __EDITOR_H */
