/*
 * LuminaOS Framebuffer Driver Header
 */

#ifndef __FRAMEBUFFER_H
#define __FRAMEBUFFER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * Framebuffer information structure
 */
typedef struct {
    uint64_t address;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint16_t bpp;
    uint8_t red_size;
    uint8_t red_shift;
    uint8_t green_size;
    uint8_t green_shift;
    uint8_t blue_size;
    uint8_t blue_shift;
    uint8_t reserved_size;
    uint8_t reserved_shift;
    uint32_t mode;
} framebuffer_info_t;

/*
 * Framebuffer operations
 */
int framebuffer_init(void);
void framebuffer_get_info(framebuffer_info_t *info);
void framebuffer_write_pixel(uint32_t x, uint32_t y, uint32_t color);
uint32_t framebuffer_read_pixel(uint32_t x, uint32_t y);
void framebuffer_clear(uint32_t color);
void framebuffer_fill_rect(uint32_t x, uint32_t y, uint32_t width,
                           uint32_t height, uint32_t color);
void framebuffer_copy(uint32_t *src, uint32_t dest_x, uint32_t dest_y,
                      uint32_t src_width, uint32_t src_height,
                      uint32_t src_pitch);
void framebuffer_blit(uint32_t *data, uint32_t x, uint32_t y,
                      uint32_t width, uint32_t height);

/*
 * Double buffering
 */
int framebuffer_init_double_buffer(void);
void framebuffer_swap_buffers(void);
uint32_t *framebuffer_get_back_buffer(void);

/*
 * VSync
 */
void framebuffer_wait_vsync(void);
bool framebuffer_is_vblank(void);

/*
 * Gamma correction
 */
void framebuffer_set_gamma(float gamma);
void framebuffer_get_gamma(float *gamma);
void framebuffer_set_brightness(float brightness);
float framebuffer_get_brightness(void);

#endif /* __FRAMEBUFFER_H */
