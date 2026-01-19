/*
 * LuminaOS Text Editor - "LuminaEdit"
 * A nano-like text editor with syntax highlighting
 * Based on kilo editor design principles
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "apps/text_editor/editor.h"
#include "kernel/drivers/vga.h"
#include "kernel/mm/memory.h"

/* Editor instance */
static editor_t *editor_instance = NULL;

/* Syntax highlighting definitions */
static syntax_highlight_t syntaxes[] = {
    {
        .filetype = "C/C++",
        .extensions = (char *[]){"c", "h", "cpp", "hpp", "cc", "cxx", NULL},
        .keywords = (char *[]){
            "int", "char", "float", "double", "void", "bool", "long", "short",
            "unsigned", "signed", "const", "static", "extern", "volatile",
            "if", "else", "for", "while", "do", "switch", "case", "default",
            "break", "continue", "return", "goto", "sizeof",
            "struct", "union", "enum", "typedef",
            "class", "public", "private", "protected", "virtual", "override",
            "new", "delete", "this", "nullptr", "NULL",
            "include", "define", "ifdef", "ifndef", "endif",
            NULL
        },
        .single_comment = "//",
        .multi_comment_start = "/*",
        .multi_comment_end = "*/",
        .string_char = '"',
        .highlight_color = COLOR_ACCENT_BLUE,
        .keyword_color = COLOR_ACCENT_PURPLE,
        .comment_color = COLOR_DARK_ON_SURFACE_SEC,
        .string_color = COLOR_ACCENT_GREEN
    },
    {
        .filetype = "Python",
        .extensions = (char *[]){"py", "pyw", "pyx", NULL},
        .keywords = (char *[]){
            "def", "class", "if", "elif", "else", "for", "while", "break",
            "continue", "return", "yield", "try", "except", "finally",
            "raise", "import", "from", "as", "with", "pass", "lambda",
            "and", "or", "not", "in", "is", "True", "False", "None",
            "global", "nonlocal", "assert", "del",
            NULL
        },
        .single_comment = "#",
        .multi_comment_start = NULL,
        .multi_comment_end = NULL,
        .string_char = '"',
        .highlight_color = COLOR_ACCENT_BLUE,
        .keyword_color = COLOR_ACCENT_MAGENTA,
        .comment_color = COLOR_DARK_ON_SURFACE_SEC,
        .string_color = COLOR_ACCENT_GREEN
    },
    {
        .filetype = "HTML/XML",
        .extensions = (char *[]){"html", "htm", "xml", "xhtml", NULL},
        .keywords = (char *[]){
            "html", "head", "body", "div", "span", "p", "a", "img", "ul", "ol",
            "li", "table", "tr", "td", "th", "form", "input", "button",
            "script", "style", "link", "meta", "title",
            NULL
        },
        .single_comment = "<!--",
        .multi_comment_start = "<!--",
        .multi_comment_end = "-->",
        .string_char = '"',
        .highlight_color = COLOR_ACCENT_ORANGE,
        .keyword_color = COLOR_ACCENT_PURPLE,
        .comment_color = COLOR_DARK_ON_SURFACE_SEC,
        .string_color = COLOR_ACCENT_CYAN
    },
    {
        .filetype = "Shell",
        .extensions = (char *[]){"sh", "bash", "zsh", NULL},
        .keywords = (char *[]){
            "if", "then", "else", "elif", "fi", "case", "esac",
            "for", "while", "until", "do", "done",
            "function", "return", "exit", "break", "continue",
            "local", "export", "source", "alias", "echo", "printf",
            "cd", "ls", "mkdir", "rm", "cp", "mv", "cat", "grep",
            NULL
        },
        .single_comment = "#",
        .multi_comment_start = NULL,
        .multi_comment_end = NULL,
        .string_char = '"',
        .highlight_color = COLOR_ACCENT_TEAL,
        .keyword_color = COLOR_ACCENT_GREEN,
        .comment_color = COLOR_DARK_ON_SURFACE_SEC,
        .string_color = COLOR_ACCENT_YELLOW
    }
};

/*
 * Initialize editor
 */
int editor_init(editor_t *ed, int argc, char **argv) {
    if (!ed) {
        return -1;
    }

    memset(ed, 0, sizeof(editor_t));

    /* Set default values */
    ed->filename = NULL;
    ed->rows = NULL;
    ed->num_rows = 0;
    ed->row_offset = 0;
    ed->col_offset = 0;
    ed->cursor_x = 0;
    ed->cursor_y = 0;
    ed->dirty = false;
    ed->modified = false;
    ed->readonly = false;
    ed->syntax = NULL;
    ed->status_message = NULL;
    ed->status_time = 0;
    ed->quit_times = EDITOR_QUIT_TIMES;
    ed->app = NULL;

    /* Parse arguments */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--readonly") == 0 || strcmp(argv[i], "-r") == 0) {
            ed->readonly = true;
        } else if (argv[i][0] != '-') {
            ed->filename = strdup(argv[i]);
        }
    }

    /* Load file if specified */
    if (ed->filename) {
        if (editor_load_file(ed, ed->filename) < 0) {
            editor_set_status(ed, "[New File]");
        }
    } else {
        editor_set_status(ed, "[New File] - Ctrl+Q to quit, Ctrl+S to save");
    }

    /* Detect syntax highlighting */
    editor_select_syntax(ed, ed->filename ? ed->filename : "");

    editor_instance = ed;
    return 0;
}

/*
 * Editor main function
 */
void editor_main(editor_t *ed, int argc, char **argv) {
    /* Editor loop - would be event-driven in actual implementation */
    editor_set_status(ed, "LuminaEdit - Press F1 for help");
}

/*
 * Cleanup editor
 */
void editor_cleanup(editor_t *ed) {
    if (!ed) {
        return;
    }

    /* Free all rows */
    for (size_t i = 0; i < ed->num_rows; i++) {
        if (ed->rows[i].data) {
            kfree(ed->rows[i].data);
        }
        if (ed->rows[i].render) {
            kfree(ed->rows[i].render);
        }
        if (ed->rows[i].highlight) {
            kfree(ed->rows[i].highlight);
        }
    }

    if (ed->rows) {
        kfree(ed->rows);
    }

    if (ed->filename) {
        free(ed->filename);
    }

    if (ed->status_message) {
        free(ed->status_message);
    }

    editor_instance = NULL;
}

/*
 * Load file into editor
 */
int editor_load_file(editor_t *ed, const char *filename) {
    if (!ed || !filename) {
        return -1;
    }

    vfs_file_t *file;
    int result = vfs_open(filename, VFS_O_RDONLY, &file);
    if (result < 0) {
        return -1;
    }

    /* Free existing content */
    for (size_t i = 0; i < ed->num_rows; i++) {
        if (ed->rows[i].data) kfree(ed->rows[i].data);
        if (ed->rows[i].render) kfree(ed->rows[i].render);
        if (ed->rows[i].highlight) kfree(ed->rows[i].highlight);
    }

    if (ed->rows) {
        kfree(ed->rows);
    }

    ed->num_rows = 0;
    ed->rows = NULL;

    /* Read file line by line */
    char line[1024];
    ssize_t bytes;

    while ((bytes = vfs_read(file, line, sizeof(line) - 1)) > 0) {
        line[bytes] = '\0';

        /* Handle different line endings */
        char *end = line + bytes;
        char *p = line;

        while (p < end) {
            char *newline = strchr(p, '\n');
            if (!newline) {
                newline = end;
            }

            size_t len = newline - p;

            /* Remove carriage return */
            if (len > 0 && p[len - 1] == '\r') {
                len--;
            }

            editor_insert_row(ed, ed->num_rows, p, len);
            ed->dirty = false;
            ed->modified = false;

            if (*newline == '\0') {
                break;
            }
            p = newline + 1;
        }
    }

    vfs_close(file);

    if (ed->filename) {
        free(ed->filename);
    }
    ed->filename = strdup(filename);

    editor_set_status(ed, "File loaded successfully");
    return 0;
}

/*
 * Save file from editor
 */
int editor_save_file(editor_t *ed, const char *filename) {
    if (!ed || (!filename && !ed->filename)) {
        return -1;
    }

    const char *fname = filename ? filename : ed->filename;
    if (!fname) {
        return -1;
    }

    /* Check if readonly */
    if (ed->readonly) {
        editor_set_status(ed, "File is read-only");
        return -1;
    }

    vfs_file_t *file;
    int result = vfs_open(fname, VFS_O_WRONLY | VFS_O_CREAT | VFS_O_TRUNC, &file);
    if (result < 0) {
        editor_set_status(ed, "Could not open file for writing");
        return -1;
    }

    /* Write all rows */
    for (size_t i = 0; i < ed->num_rows; i++) {
        erow_t *row = &ed->rows[i];
        size_t len = row->size;

        /* Remove trailing newline from data for writing */
        if (len > 0 && row->data[len - 1] == '\n') {
            len--;
        }

        if (vfs_write(file, row->data, len) != (ssize_t)len) {
            vfs_close(file);
            editor_set_status(ed, "Write error");
            return -1;
        }

        if (vfs_write(file, "\n", 1) != 1) {
            vfs_close(file);
            editor_set_status(ed, "Write error");
            return -1;
        }
    }

    vfs_close(file);

    if (filename) {
        if (ed->filename) {
            free(ed->filename);
        }
        ed->filename = strdup(filename);
    }

    ed->dirty = false;
    ed->modified = false;
    editor_set_status(ed, "File saved successfully");

    return 0;
}

/*
 * Insert a row at position
 */
void editor_insert_row(editor_t *ed, size_t at, const char *s, size_t len) {
    if (at > ed->num_rows) {
        return;
    }

    erow_t *new_rows = krealloc(ed->rows, sizeof(erow_t) * (ed->num_rows + 1));
    if (!new_rows) {
        return;
    }

    ed->rows = new_rows;

    /* Shift rows if inserting in middle */
    if (at < ed->num_rows) {
        memmove(&ed->rows[at + 1], &ed->rows[at],
                sizeof(erow_t) * (ed->num_rows - at));
    }

    /* Initialize new row */
    ed->rows[at].data = kmalloc(len + 1);
    if (!ed->rows[at].data) {
        return;
    }

    memcpy(ed->rows[at].data, s, len);
    ed->rows[at].data[len] = '\0';
    ed->rows[at].size = len;
    ed->rows[at].render = NULL;
    ed->rows[at].highlight = NULL;
    ed->rows[at].hl_open_comment = false;
    ed->rows[at].hl_open_comment = false;

    ed->num_rows++;
    ed->dirty = true;
    ed->modified = true;

    /* Update syntax highlighting for this and following rows */
    editor_update_row(ed, at);
}

/*
 * Delete a row
 */
void editor_delete_row(editor_t *ed, size_t at) {
    if (at >= ed->num_rows) {
        return;
    }

    if (ed->rows[at].data) {
        kfree(ed->rows[at].data);
    }
    if (ed->rows[at].render) {
        kfree(ed->rows[at].render);
    }
    if (ed->rows[at].highlight) {
        kfree(ed->rows[at].highlight);
    }

    memmove(&ed->rows[at], &ed->rows[at + 1],
            sizeof(erow_t) * (ed->num_rows - at - 1));

    ed->num_rows--;
    ed->dirty = true;
    ed->modified = true;

    /* Update syntax highlighting */
    editor_update_row(ed, at);
}

/*
 * Insert character at cursor
 */
void editor_insert_char(editor_t *ed, int c) {
    if (ed->cursor_y == ed->num_rows) {
        editor_insert_row(ed, ed->num_rows, "", 0);
    }

    erow_t *row = &ed->rows[ed->cursor_y];

    /* Insert in middle of line */
    if (ed->cursor_x < row->size) {
        row->data = krealloc(row->data, row->size + 2);
        memmove(&row->data[ed->cursor_x + 1], &row->data[ed->cursor_x],
                row->size - ed->cursor_x + 1);
        row->data[ed->cursor_x] = c;
        row->size++;
    } else {
        /* Append to end */
        row->data = krealloc(row->data, row->size + 2);
        row->data[row->size] = c;
        row->data[row->size + 1] = '\0';
        row->size++;
    }

    editor_update_row(ed, ed->cursor_y);
    ed->cursor_x++;
    ed->dirty = true;
    ed->modified = true;
}

/*
 * Delete character at cursor
 */
void editor_delete_char(editor_t *ed) {
    if (ed->cursor_y == ed->num_rows) {
        return;
    }

    if (ed->cursor_x == 0 && ed->cursor_y == 0) {
        return;
    }

    erow_t *row = &ed->rows[ed->cursor_y];

    if (ed->cursor_x > 0) {
        /* Delete character before cursor */
        memmove(&row->data[ed->cursor_x - 1], &row->data[ed->cursor_x],
                row->size - ed->cursor_x + 1);
        row->size--;
        ed->cursor_x--;
    } else {
        /* Delete at beginning of line - join with previous line */
        ed->cursor_x = ed->rows[ed->cursor_y - 1].size;
        char *new_data = kmalloc(ed->rows[ed->cursor_y - 1].size + row->size + 1);
        if (!new_data) {
            return;
        }

        memcpy(new_data, ed->rows[ed->cursor_y - 1].data,
               ed->rows[ed->cursor_y - 1].size);
        memcpy(new_data + ed->rows[ed->cursor_y - 1].size,
               row->data, row->size);
        new_data[ed->rows[ed->cursor_y - 1].size + row->size] = '\0';

        kfree(ed->rows[ed->cursor_y - 1].data);
        ed->rows[ed->cursor_y - 1].data = new_data;
        ed->rows[ed->cursor_y - 1].size += row->size;

        editor_delete_row(ed, ed->cursor_y);
        ed->cursor_y--;
    }

    editor_update_row(ed, ed->cursor_y);
    ed->dirty = true;
    ed->modified = true;
}

/*
 * Insert newline
 */
void editor_insert_newline(editor_t *ed) {
    if (ed->cursor_x == 0) {
        editor_insert_row(ed, ed->cursor_y, "", 0);
    } else {
        erow_t *row = &ed->rows[ed->cursor_y];
        char *remainder = kmalloc(row->size - ed->cursor_x + 1);
        if (!remainder) {
            return;
        }

        memcpy(remainder, &row->data[ed->cursor_x], row->size - ed->cursor_x);
        remainder[row->size - ed->cursor_x] = '\0';

        row->data[ed->cursor_x] = '\0';
        row->size = ed->cursor_x;

        editor_update_row(ed, ed->cursor_y);
        editor_insert_row(ed, ed->cursor_y + 1, remainder, strlen(remainder));
        kfree(remainder);
    }

    ed->cursor_y++;
    ed->cursor_x = 0;
}

/*
 * Update row (render and highlight)
 */
void editor_update_row(editor_t *ed, size_t idx) {
    if (idx >= ed->num_rows) {
        return;
    }

    erow_t *row = &ed->rows[idx];

    /* Free old render and highlight */
    if (row->render) {
        kfree(row->render);
    }
    if (row->highlight) {
        kfree(row->highlight);
    }

    /* Create render string (tabs to spaces) */
    row->render = kmalloc(row->size * 2 + 1); /* Allow for tab expansion */
    if (!row->render) {
        return;
    }

    size_t j = 0;
    for (size_t i = 0; i < row->size; i++) {
        if (row->data[i] == '\t') {
            row->render[j++] = ' ';
            while (j % EDITOR_TAB_STOP != 0) {
                row->render[j++] = ' ';
            }
        } else {
            row->render[j++] = row->data[i];
        }
    }
    row->render[j] = '\0';
    row->rsize = j;

    /* Allocate highlight array */
    row->highlight = kmalloc(j);
    if (!row->highlight) {
        return;
    }

    memset(row->highlight, HL_NORMAL, j);

    /* Apply syntax highlighting */
    if (ed->syntax) {
        editor_highlight_syntax(ed, row);
    }
}

/*
 * Select syntax highlighting based on filename
 */
void editor_select_syntax(editor_t *ed, const char *filename) {
    ed->syntax = NULL;

    if (!filename || filename[0] == '\0') {
        return;
    }

    /* Find extension */
    const char *ext = strrchr(filename, '.');
    if (!ext || ext == filename) {
        return;
    }
    ext++;

    /* Find matching syntax */
    for (size_t i = 0; i < (sizeof(syntaxes) / sizeof(syntaxes[0])); i++) {
        for (size_t j = 0; syntaxes[i].extensions[j]; j++) {
            if (strcmp(syntaxes[i].extensions[j], ext) == 0) {
                ed->syntax = &syntaxes[i];
                return;
            }
        }
    }
}

/*
 * Highlight syntax in a row
 */
void editor_highlight_syntax(editor_t *ed, erow_t *row) {
    if (!ed->syntax || !row || !row->render || !row->highlight) {
        return;
    }

    /* Reset to normal */
    memset(row->highlight, HL_NORMAL, row->rsize);

    /* Find strings and comments first (they can overlap with keywords) */
    bool in_string = false;
    bool in_comment = row->hl_open_comment;

    for (size_t i = 0; i < row->rsize; i++) {
        char c = row->render[i];
        char prev = i > 0 ? row->render[i - 1] : '\0';

        /* Handle strings */
        if (c == ed->syntax->string_char) {
            if (!in_comment && (i == 0 || prev != '\\')) {
                in_string = !in_string;
                row->highlight[i] = HL_STRING;
            }
        }

        if (in_string) {
            row->highlight[i] = HL_STRING;
            continue;
        }

        /* Handle multi-line comments */
        if (ed->syntax->multi_comment_start && ed->syntax->multi_comment_end) {
            if (!in_comment) {
                size_t start_len = strlen(ed->syntax->multi_comment_start);
                if (strncmp(&row->render[i], ed->syntax->multi_comment_start,
                            start_len) == 0) {
                    in_comment = true;
                    row->hl_open_comment = true;
                }
            }

            if (in_comment) {
                row->highlight[i] = HL_COMMENT;
                size_t end_len = strlen(ed->syntax->multi_comment_end);
                if (strncmp(&row->render[i], ed->syntax->multi_comment_end,
                            end_len) == 0) {
                    in_comment = false;
                    for (size_t k = 0; k < end_len; k++) {
                        if (i + k < row->rsize) {
                            row->highlight[i + k] = HL_COMMENT;
                        }
                    }
                    i += end_len - 1;
                }
            }
        }

        /* Handle single-line comments */
        if (ed->syntax->single_comment && !in_comment) {
            size_t comment_len = strlen(ed->syntax->single_comment);
            if (strncmp(&row->render[i], ed->syntax->single_comment,
                        comment_len) == 0) {
                for (; i < row->rsize; i++) {
                    row->highlight[i] = HL_COMMENT;
                }
                break;
            }
        }
    }

    /* Find keywords */
    if (!in_string && !in_comment) {
        for (size_t i = 0; i < row->rsize; i++) {
            if (row->highlight[i] != HL_NORMAL) {
                continue;
            }

            /* Check for keywords */
            for (size_t j = 0; ed->syntax->keywords[j]; j++) {
                const char *keyword = ed->syntax->keywords[j];
                size_t kw_len = strlen(keyword);

                if (i + kw_len <= row->rsize &&
                    strncmp(&row->render[i], keyword, kw_len) == 0) {
                    /* Check that it's a whole word */
                    bool word_start = (i == 0) ||
                        !isalnum(row->render[i - 1]) &&
                        row->render[i - 1] != '_';
                    bool word_end = (i + kw_len == row->rsize) ||
                        !isalnum(row->render[i + kw_len]) &&
                        row->render[i + kw_len] != '_';

                    if (word_start && word_end) {
                        for (size_t k = 0; k < kw_len; k++) {
                            row->highlight[i + k] = HL_KEYWORD;
                        }
                        i += kw_len - 1;
                    }
                }
            }
        }
    }

    /* Mark end of multi-line comment for next row */
    row->hl_open_comment = in_comment;
}

/*
 * Set status message
 */
void editor_set_status(editor_t *ed, const char *msg) {
    if (ed->status_message) {
        free(ed->status_message);
    }

    ed->status_message = msg ? strdup(msg) : NULL;
    ed->status_time = 0; /* Reset timer */
}

/*
 * Move cursor
 */
void editor_move_cursor(editor_t *ed, int key) {
    erow_t *row = ed->cursor_y < ed->num_rows ? &ed->rows[ed->cursor_y] : NULL;

    switch (key) {
    case EDITOR_KEY_LEFT:
        if (ed->cursor_x > 0) {
            ed->cursor_x--;
        } else if (ed->cursor_y > 0) {
            ed->cursor_y--;
            ed->cursor_x = ed->rows[ed->cursor_y].size;
        }
        break;

    case EDITOR_KEY_RIGHT:
        if (row && ed->cursor_x < row->size) {
            ed->cursor_x++;
        } else if (row && ed->cursor_x == row->size &&
                   ed->cursor_y < ed->num_rows - 1) {
            ed->cursor_y++;
            ed->cursor_x = 0;
        }
        break;

    case EDITOR_KEY_UP:
        if (ed->cursor_y > 0) {
            ed->cursor_y--;
            if (ed->cursor_x > ed->rows[ed->cursor_y].size) {
                ed->cursor_x = ed->rows[ed->cursor_y].size;
            }
        }
        break;

    case EDITOR_KEY_DOWN:
        if (ed->cursor_y < ed->num_rows - 1) {
            ed->cursor_y++;
            if (ed->cursor_x > ed->rows[ed->cursor_y].size) {
                ed->cursor_x = ed->rows[ed->cursor_y].size;
            }
        }
        break;

    case EDITOR_KEY_HOME:
        ed->cursor_x = 0;
        break;

    case EDITOR_KEY_END:
        if (row) {
            ed->cursor_x = row->size;
        }
        break;

    case EDITOR_KEY_PAGEUP:
        ed->cursor_y = ed->row_offset;
        break;

    case EDITOR_KEY_PAGEDOWN:
        ed->cursor_y = ed->row_offset + EDITOR_SCROLL_THRESHOLD - 1;
        if (ed->cursor_y > ed->num_rows - 1) {
            ed->cursor_y = ed->num_rows - 1;
        }
        break;
    }

    /* Scroll to keep cursor visible */
    editor_scroll(ed);
}

/*
 * Scroll to keep cursor visible
 */
void editor_scroll(editor_t *ed) {
    /* Scroll vertically */
    if (ed->cursor_y < ed->row_offset) {
        ed->row_offset = ed->cursor_y;
    }
    if (ed->cursor_y >= ed->row_offset + EDITOR_SCROLL_THRESHOLD) {
        ed->row_offset = ed->cursor_y - EDITOR_SCROLL_THRESHOLD + 1;
    }

    /* Scroll horizontally */
    if (ed->cursor_x < ed->col_offset) {
        ed->col_offset = ed->cursor_x;
    }
    if (ed->cursor_x >= ed->col_offset + ed->screen_cols) {
        ed->col_offset = ed->cursor_x - ed->screen_cols + 1;
    }
}

/*
 * Process key press
 */
void editor_process_keypress(editor_t *ed, int c) {
    static int quit_times = EDITOR_QUIT_TIMES;

    if (c == '\r') { /* Enter */
        editor_insert_newline(ed);
        return;
    }

    switch (c) {
    case EDITOR_KEY_BACKSPACE:
    case CTRL_KEY('h'):
        editor_delete_char(ed);
        break;

    case EDITOR_KEY_DEL:
        editor_move_cursor(ed, EDITOR_KEY_RIGHT);
        editor_delete_char(ed);
        break;

    case CTRL_KEY('q'):
        if (ed->dirty && !ed->readonly) {
            if (quit_times == 0) {
                /* Unsaved changes, quit anyway */
                if (ed->app) {
                    app_terminate(ed->app);
                }
            }
            editor_set_status(ed, "WARNING!!! File has unsaved changes. "
                              "Press Ctrl-Q again to quit");
            quit_times--;
        } else {
            if (ed->app) {
                app_terminate(ed->app);
            }
        }
        break;

    case CTRL_KEY('s'):
        editor_save_file(ed, NULL);
        break;

    case CTRL_KEY('f'):
        /* Find - would open find dialog */
        break;

    case CTRL_KEY('g'):
        /* Go to line - would open goto dialog */
        break;

    case EDITOR_KEY_UP:
    case EDITOR_KEY_DOWN:
    case EDITOR_KEY_LEFT:
    case EDITOR_KEY_RIGHT:
    case EDITOR_KEY_HOME:
    case EDITOR_KEY_END:
    case EDITOR_KEY_PAGEUP:
    case EDITOR_KEY_PAGEDOWN:
        editor_move_cursor(ed, c);
        break;

    case CTRL_KEY('l'):
        /* Clear screen */
        break;

    case EDITOR_KEY_ESC:
        /* Clear selection, etc. */
        break;

    default:
        editor_insert_char(ed, c);
        break;
    }

    quit_times = EDITOR_QUIT_TIMES;
}
