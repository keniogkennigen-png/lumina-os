/*
 * LuminaOS VGA Text Mode Driver
 * Standard VGA text mode support
 */

#include <stdint.h>
#include <stddef.h>
#include "kernel/drivers/vga.h"

/* VGA I/O ports */
#define VGA_CTRL_PORT  0x3D4
#define VGA_DATA_PORT  0x3D5

/* VGA registers */
#define VGA_CURSOR_HIGH  0x0E
#define VGA_CURSOR_LOW   0x0F

/* VGA memory */
#define VGA_MEMORY       0xB8000
#define VGA_WIDTH        80
#define VGA_HEIGHT       25
#define VGA_SIZE         (VGA_WIDTH * VGA_HEIGHT)

/* Current cursor position */
static size_t cursor_x = 0;
static size_t cursor_y = 0;
static uint8_t current_color = VGA_COLOR_LIGHT_GREY | (VGA_COLOR_BLACK << 4);

/* VGA buffer */
static volatile uint16_t *vga_buffer = (volatile uint16_t *)VGA_MEMORY;

/*
 * Initialize VGA text mode
 */
void vga_initialize(void) {
    /* Clear the screen */
    vga_clear_screen(VGA_COLOR_BLACK);
}

/*
 * Clear the screen with the specified color
 */
void vga_clear_screen(uint8_t color) {
    uint8_t attribute = color | (color << 4);

    for (size_t i = 0; i < VGA_SIZE; i++) {
        vga_buffer[i] = (attribute << 8) | ' ';
    }

    cursor_x = 0;
    cursor_y = 0;
    vga_update_cursor();
}

/*
 * Set the current foreground and background colors
 */
void vga_set_color(enum vga_color fg, enum vga_color bg) {
    current_color = (uint8_t)((bg << 4) | fg);
}

/*
 * Get the current color
 */
uint8_t vga_get_color(void) {
    return current_color;
}

/*
 * Make a VGA color attribute from foreground and background
 */
uint8_t vga_make_color(enum vga_color fg, enum vga_color bg) {
    return (uint8_t)((bg << 4) | fg);
}

/*
 * Write a character with the specified color
 */
void vga_putchar_at(char c, uint8_t color, size_t x, size_t y) {
    if (x >= VGA_WIDTH || y >= VGA_HEIGHT) {
        return;
    }

    size_t index = y * VGA_WIDTH + x;
    vga_buffer[index] = (uint16_t)(color << 8) | (unsigned char)c;
}

/*
 * Write a character with the current color
 */
void vga_putchar(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
        if (cursor_y >= VGA_HEIGHT) {
            vga_scroll();
        }
        return;
    }

    if (c == '\r') {
        cursor_x = 0;
        return;
    }

    if (c == '\t') {
        cursor_x = (cursor_x + 7) & ~7;
        if (cursor_x >= VGA_WIDTH) {
            cursor_x = 0;
            cursor_y++;
            if (cursor_y >= VGA_HEIGHT) {
                vga_scroll();
            }
        }
        return;
    }

    vga_putchar_at(c, current_color, cursor_x, cursor_y);
    cursor_x++;

    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
        if (cursor_y >= VGA_HEIGHT) {
            vga_scroll();
        }
    }

    vga_update_cursor();
}

/*
 * Write a null-terminated string
 */
void vga_write_string(const char *str) {
    while (*str) {
        vga_putchar(*str);
        str++;
    }
}

/*
 * Write an unsigned integer in the specified base
 */
void vga_write_unsigned(uint64_t value, unsigned int base) {
    char buffer[32];
    int i = 0;

    if (value == 0) {
        vga_putchar('0');
        return;
    }

    while (value > 0) {
        unsigned int digit = value % base;
        buffer[i++] = (digit < 10) ? ('0' + digit) : ('A' + digit - 10);
        value /= base;
    }

    while (i > 0) {
        vga_putchar(buffer[--i]);
    }
}

/*
 * Write a signed integer
 */
void vga_write_int(int64_t value) {
    if (value < 0) {
        vga_putchar('-');
        vga_write_unsigned((uint64_t)(-value), 10);
    } else {
        vga_write_unsigned((uint64_t)value, 10);
    }
}

/*
 * Write a hexadecimal number
 */
void vga_write_hex(uint64_t value) {
    vga_write_string("0x");
    vga_write_unsigned(value, 16);
}

/*
 * Update the hardware cursor position
 */
void vga_update_cursor(void) {
    uint16_t pos = (uint16_t)(cursor_y * VGA_WIDTH + cursor_x);

    outb(VGA_CTRL_PORT, VGA_CURSOR_HIGH);
    outb(VGA_DATA_PORT, (uint8_t)((pos >> 8) & 0xFF));

    outb(VGA_CTRL_PORT, VGA_CURSOR_LOW);
    outb(VGA_DATA_PORT, (uint8_t)(pos & 0xFF));
}

/*
 * Scroll the screen up by one line
 */
void vga_scroll(void) {
    /* Move all lines up by one */
    for (size_t y = 0; y < VGA_HEIGHT - 1; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = vga_buffer[(y + 1) * VGA_WIDTH + x];
        }
    }

    /* Clear the last line */
    uint8_t color = current_color;
    for (size_t x = 0; x < VGA_WIDTH; x++) {
        vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = (color << 8) | ' ';
    }

    cursor_y = VGA_HEIGHT - 1;
    vga_update_cursor();
}

/*
 * Get current cursor position
 */
void vga_get_cursor(size_t *x, size_t *y) {
    *x = cursor_x;
    *y = cursor_y;
}

/*
 * Set cursor position
 */
void vga_set_cursor(size_t x, size_t y) {
    if (x < VGA_WIDTH && y < VGA_HEIGHT) {
        cursor_x = x;
        cursor_y = y;
        vga_update_cursor();
    }
}

/*
 * Enable/disable cursor
 */
void vga_enable_cursor(bool enable) {
    if (enable) {
        outb(VGA_CTRL_PORT, 0x0A);
        outb(VGA_DATA_PORT, 0x0F);
        outb(VGA_CTRL_PORT, 0x0B);
        outb(VGA_DATA_PORT, 0x0E);
    } else {
        outb(VGA_CTRL_PORT, 0x0A);
        outb(VGA_DATA_PORT, 0x20);
    }
}

/*
 * Read a character from the screen (for debugging)
 */
char vga_getchar_at(size_t x, size_t y) {
    if (x >= VGA_WIDTH || y >= VGA_HEIGHT) {
        return 0;
    }

    return (char)(vga_buffer[y * VGA_WIDTH + x] & 0xFF);
}

/*
 * Get color attribute at position
 */
uint8_t vga_get_color_at(size_t x, size_t y) {
    if (x >= VGA_WIDTH || y >= VGA_HEIGHT) {
        return 0;
    }

    return (uint8_t)(vga_buffer[y * VGA_WIDTH + x] >> 8);
}
