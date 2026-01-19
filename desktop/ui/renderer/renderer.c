/*
 * LuminaOS Simple Renderer
 * Basic 2D rendering for UI components
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "renderer.h"

/*
 * Initialize renderer
 */
int renderer_init(framebuffer_info_t *fb_info) {
    if (!fb_info) {
        return -1;
    }

    return 0;
}

/*
 * Shutdown renderer
 */
void renderer_shutdown(void) {
    /* Cleanup renderer state */
}

/*
 * Begin new frame
 */
void renderer_begin_frame(void) {
    /* Clear back buffer */
}

/*
 * End frame and swap buffers
 */
void renderer_end_frame(void) {
    /* Swap front and back buffers */
}

/*
 * Render a damage region
 */
void renderer_render_region(damage_region_t *damage) {
    if (!damage) {
        return;
    }

    /* Render the damaged region */
}

/*
 * Render a window
 */
void renderer_render_window(window_t *win) {
    if (!win || !win->visible) {
        return;
    }

    /* Render window to framebuffer */
}

/*
 * Render cursor
 */
void renderer_render_cursor(void) {
    /* Render mouse cursor */
}

/*
 * Draw filled rectangle
 */
void renderer_fill_rect(int x, int y, int width, int height, uint32_t color) {
    if (x < 0 || y < 0 || width <= 0 || height <= 0) {
        return;
    }

    /* Clamp to screen bounds */
    /* Draw pixels */
}

/*
 * Draw outline rectangle
 */
void renderer_draw_rect(int x, int y, int width, int height, uint32_t color) {
    /* Draw top and bottom lines */
    renderer_fill_rect(x, y, width, 1, color);
    renderer_fill_rect(x, y + height - 1, width, 1, color);

    /* Draw left and right lines */
    renderer_fill_rect(x, y, 1, height, color);
    renderer_fill_rect(x + width - 1, y, 1, height, color);
}

/*
 * Draw line
 */
void renderer_draw_line(int x1, int y1, int x2, int y2, uint32_t color) {
    /* Bresenham's line algorithm */
    int dx = x2 > x1 ? x2 - x1 : x1 - x2;
    int dy = y2 > y1 ? y2 - y1 : y1 - y2;
    int sx = x1 < x2 ? 1 : -1;
    int sy = y1 < y2 ? 1 : -1;
    int err = (dx > dy ? dx : -dy) / 2;

    while (1) {
        renderer_fill_rect(x1, y1, 1, 1, color);

        if (x1 == x2 && y1 == y2) {
            break;
        }

        int e2 = err;
        if (e2 > -dx) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dy) {
            err += dx;
            y1 += sy;
        }
    }
}

/*
 * Draw circle (outline)
 */
void renderer_draw_circle(int cx, int cy, int radius, uint32_t color) {
    int x = radius;
    int y = 0;
    int err = 0;

    while (x >= y) {
        renderer_fill_rect(cx + x, cy + y, 1, 1, color);
        renderer_fill_rect(cx + y, cy + x, 1, 1, color);
        renderer_fill_rect(cx - x, cy + y, 1, 1, color);
        renderer_fill_rect(cx - y, cy + x, 1, 1, color);
        renderer_fill_rect(cx - x, cy - y, 1, 1, color);
        renderer_fill_rect(cx - y, cy - x, 1, 1, color);
        renderer_fill_rect(cx + x, cy - y, 1, 1, color);
        renderer_fill_rect(cx + y, cy - x, 1, 1, color);

        y++;
        if (err <= 0) {
            err += 2 * y + 1;
        }
        if (err > 0) {
            x--;
            err -= 2 * x + 1;
        }
    }
}

/*
 * Draw filled circle
 */
void renderer_fill_circle(int cx, int cy, int radius, uint32_t color) {
    for (int y = -radius; y <= radius; y++) {
        int width = (int)sqrt(radius * radius - y * y);
        renderer_fill_rect(cx - width, cy + y, width * 2 + 1, 1, color);
    }
}

/*
 * Draw text
 */
void renderer_draw_text(int x, int y, const char *text, uint32_t color,
                        font_t *font) {
    if (!text || !font) {
        return;
    }

    /* Simple font rendering */
    while (*text) {
        renderer_draw_char(x, y, *text, color, font);
        x += font->width;
        text++;
    }
}

/*
 * Draw single character
 */
void renderer_draw_char(int x, int y, char c, uint32_t color, font_t *font) {
    if (!font || c < 32 || c >= 127) {
        return;
    }

    /* Render character bitmap */
    const uint8_t *glyph = font->glyphs[c - 32];
    int pitch = (font->width + 7) / 8;

    for (int py = 0; py < font->height; py++) {
        for (int px = 0; px < font->width; px++) {
            uint8_t byte = glyph[py * pitch + px / 8];
            uint8_t bit = (byte >> (7 - (px % 8))) & 1;
            if (bit) {
                renderer_fill_rect(x + px, y + py, 1, 1, color);
            }
        }
    }
}

/*
 * Draw bitmap
 */
void renderer_draw_bitmap(int x, int y, int width, int height,
                          uint32_t *bitmap) {
    if (!bitmap) {
        return;
    }

    for (int py = 0; py < height; py++) {
        for (int px = 0; px < width; px++) {
            uint32_t color = bitmap[py * width + px];
            if ((color & 0xFF000000) != 0) {  /* Alpha test */
                renderer_fill_rect(x + px, y + py, 1, 1, color);
            }
        }
    }
}

/*
 * Draw with alpha blending
 */
void renderer_draw_alpha(int x, int y, int width, int height,
                         uint32_t *bitmap, uint8_t alpha) {
    if (!bitmap) {
        return;
    }

    for (int py = 0; py < height; py++) {
        for (int px = 0; px < width; px++) {
            uint32_t src = bitmap[py * width + px];
            uint8_t r = (src >> 16) & 0xFF;
            uint8_t g = (src >> 8) & 0xFF;
            uint8_t b = src & 0xFF;

            /* Apply alpha */
            r = (r * alpha) / 255;
            g = (g * alpha) / 255;
            b = (b * alpha) / 255;

            renderer_fill_rect(x + px, y + py, 1, 1,
                              (0xFF << 24) | (r << 16) | (g << 8) | b);
        }
    }
}

/*
 * Copy region
 */
void renderer_copy_region(int src_x, int src_y, int width, int height,
                          int dest_x, int dest_y) {
    /* Copy pixels from source to destination */
}

/*
 * Set clipping region
 */
void renderer_set_clip(int x, int y, int width, int height) {
    /* Set clipping rectangle */
}

/*
 * Clear clipping region
 */
void renderer_clear_clip(void) {
    /* Remove clipping */
}

/*
 * Get pixel at position
 */
uint32_t renderer_get_pixel(int x, int y) {
    if (x < 0 || y < 0) {
        return 0;
    }

    /* Read from framebuffer */
    return 0;
}
