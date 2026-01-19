/*
 * LuminaOS VGA Text Mode Driver Header
 */

#ifndef __VGA_H
#define __VGA_H

#include <stdint.h>
#include <stdbool.h>

/*
 * VGA Colors
 */
enum vga_color {
    VGA_COLOR_BLACK = 0,
    VGA_COLOR_BLUE = 1,
    VGA_COLOR_GREEN = 2,
    VGA_COLOR_CYAN = 3,
    VGA_COLOR_RED = 4,
    VGA_COLOR_MAGENTA = 5,
    VGA_COLOR_BROWN = 6,
    VGA_COLOR_LIGHT_GREY = 7,
    VGA_COLOR_DARK_GREY = 8,
    VGA_COLOR_LIGHT_BLUE = 9,
    VGA_COLOR_LIGHT_GREEN = 10,
    VGA_COLOR_LIGHT_CYAN = 11,
    VGA_COLOR_LIGHT_RED = 12,
    VGA_COLOR_LIGHT_MAGENTA = 13,
    VGA_COLOR_LIGHT_BROWN = 14,
    VGA_COLOR_WHITE = 15
};

/*
 * VGA functions
 */
void vga_initialize(void);
void vga_clear_screen(uint8_t color);
void vga_set_color(enum vga_color fg, enum vga_color bg);
uint8_t vga_get_color(void);
uint8_t vga_make_color(enum vga_color fg, enum vga_color bg);

void vga_putchar_at(char c, uint8_t color, size_t x, size_t y);
void vga_putchar(char c);
void vga_write_string(const char *str);
void vga_write_unsigned(uint64_t value, unsigned int base);
void vga_write_int(int64_t value);
void vga_write_hex(uint64_t value);

void vga_update_cursor(void);
void vga_scroll(void);
void vga_get_cursor(size_t *x, size_t *y);
void vga_set_cursor(size_t x, size_t y);
void vga_enable_cursor(bool enable);

char vga_getchar_at(size_t x, size_t y);
uint8_t vga_get_color_at(size_t x, size_t y);

#endif /* __VGA_H */
