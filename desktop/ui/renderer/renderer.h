/*
 * LuminaOS Simple Renderer Header
 */

#ifndef __RENDERER_H
#define __RENDERER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "kernel/drivers/framebuffer.h"

/*
 * Font structure
 */
typedef struct {
    uint8_t *glyphs;
    int width;
    int height;
    int baseline;
} font_t;

/*
 * Clipping region
 */
typedef struct {
    int x, y;
    int width, height;
    bool enabled;
} clip_region_t;

/*
 * Renderer state
 */
typedef struct {
    framebuffer_info_t fb_info;
    uint32_t *back_buffer;
    size_t back_buffer_size;
    clip_region_t clip;
    int clip_stack[8];
    int clip_stack_depth;
} renderer_state_t;

/*
 * Renderer initialization
 */
int renderer_init(framebuffer_info_t *fb_info);
void renderer_shutdown(void);

/*
 * Frame operations
 */
void renderer_begin_frame(void);
void renderer_end_frame(void);

/*
 * Region rendering
 */
void renderer_render_region(damage_region_t *damage);
void renderer_render_window(window_t *win);
void renderer_render_cursor(void);

/*
 * Drawing primitives
 */
void renderer_fill_rect(int x, int y, int width, int height, uint32_t color);
void renderer_draw_rect(int x, int y, int width, int height, uint32_t color);
void renderer_draw_line(int x1, int y1, int x2, int y2, uint32_t color);
void renderer_draw_circle(int cx, int cy, int radius, uint32_t color);
void renderer_fill_circle(int cx, int cy, int radius, uint32_t color);

/*
 * Text rendering
 */
void renderer_draw_text(int x, int y, const char *text, uint32_t color,
                        font_t *font);
void renderer_draw_char(int x, int y, char c, uint32_t color, font_t *font);

/*
 * Bitmap operations
 */
void renderer_draw_bitmap(int x, int y, int width, int height,
                          uint32_t *bitmap);
void renderer_draw_alpha(int x, int y, int width, int height,
                         uint32_t *bitmap, uint8_t alpha);

/*
 * Copy operations
 */
void renderer_copy_region(int src_x, int src_y, int width, int height,
                          int dest_x, int dest_y);

/*
 * Pixel operations
 */
uint32_t renderer_get_pixel(int x, int y);
void renderer_set_pixel(int x, int y, uint32_t color);

/*
 * Clipping
 */
void renderer_set_clip(int x, int y, int width, int height);
void renderer_clear_clip(void);

/*
 * Double buffering
 */
int renderer_init_double_buffer(int width, int height);
void renderer_swap_buffers(void);
uint32_t *renderer_get_back_buffer(void);

/*
 * Gamma and brightness
 */
void renderer_set_gamma(float gamma);
void renderer_set_brightness(float brightness);

#endif /* __RENDERER_H */
