/*
 * LuminaOS UI Colors Header
 * Windows 11 Fluent Design color palette
 */

#ifndef __COLORS_H
#define __COLORS_H

#include <stdint.h>
#include <stdbool.h>

/*
 * Windows 11 Fluent Design Colors
 */

/* System Colors */
#define COLOR_SYSTEM_BASE             0xFF0078D4
#define COLOR_SYSTEM_DARK             0xFF0067B8
#define COLOR_SYSTEM_LIGHT            0xFF60CDFF

/* Light Theme Colors */
#define COLOR_LIGHT_BACKGROUND        0xFFFFFFFF
#define COLOR_LIGHT_SURFACE           0xFFF3F3F3
#define COLOR_LIGHT_SURFACE_ALT       0xFFE6E6E6
#define COLOR_LIGHT_ON_SURFACE        0xFF1C1C1C
#define COLOR_LIGHT_ON_SURFACE_SEC    0xFF606060
#define COLOR_LIGHT_ON_ACCENT         0xFFFFFFFF
#define COLOR_LIGHT_OUTLINE           0xFF8A8A8A
#define COLOR_LIGHT_OVERLAY           0x80000000

/* Dark Theme Colors */
#define COLOR_DARK_BACKGROUND         0xFF202020
#define COLOR_DARK_SURFACE            0xFF2C2C2C
#define COLOR_DARK_SURFACE_ALT        0xFF3C3C3C
#define COLOR_DARK_ON_SURFACE         0xFFE1E1E1
#define COLOR_DARK_ON_SURFACE_SEC     0xFFACACAC
#define COLOR_DARK_ON_ACCENT          0xFFFFFFFF
#define COLOR_DARK_OUTLINE            0xFF6A6A6A
#define COLOR_DARK_OVERLAY            0xB3000000

/* Accent Colors */
#define COLOR_ACCENT_BLUE             0xFF0078D4
#define COLOR_ACCENT_CYAN             0xFF0099BC
#define COLOR_ACCENT_TEAL             0xFF00827D
#define COLOR_ACCENT_GREEN            0xFF107C10
#define COLOR_ACCENT_LIME             0xFF8Cbd18
#define COLOR_ACCENT_YELLOW           0xFFFFB900
#define COLOR_ACCENT_ORANGE           0xFFFF8300
#define COLOR_ACCENT_RED              0xFFE3001F
#define COLOR_ACCENT_MAGENTA          0xFFB4009E
#define COLOR_ACCENT_PURPLE           0xFF5C2D91

/* Accent Light */
#define COLOR_ACCENT_BLUE_LIGHT       0xFF60CDFF
#define COLOR_ACCENT_CYAN_LIGHT       0xFF56D5F2
#define COLOR_ACCENT_TEAL_LIGHT       0xFF68E1D9
#define COLOR_ACCENT_GREEN_LIGHT      0xFF8CDD6A
#define COLOR_ACCENT_LIME_LIGHT       0xFFB7E35A
#define COLOR_ACCENT_YELLOW_LIGHT     0xFFFFE680
#define COLOR_ACCENT_ORANGE_LIGHT     0xFFFFC28A
#define COLOR_ACCENT_RED_LIGHT        0xFFFF8A80
#define COLOR_ACCENT_MAGENTA_LIGHT    0xFFF280C2
#define COLOR_ACCENT_PURPLE_LIGHT     0xFFBC8CF5

/* Accent Dark */
#define COLOR_ACCENT_BLUE_DARK        0xFF0067B8
#define COLOR_ACCENT_CYAN_DARK        0xFF00788A
#define COLOR_ACCENT_TEAL_DARK        0xFF006675
#define COLOR_ACCENT_GREEN_DARK       0xFF0B5E08
#define COLOR_ACCENT_LIME_DARK        0xFF5C7A14
#define COLOR_ACCENT_YELLOW_DARK      0xFFB8860B
#define COLOR_ACCENT_ORANGE_DARK      0xCC6D3D18
#define COLOR_ACCENT_RED_DARK         0xCCB91E2C
#define COLOR_ACCENT_MAGENTA_DARK     0xCC8E267D
#define COLOR_ACCENT_PURPLE_DARK      0xCC462D75

/* Window Colors */
#define COLOR_WINDOW_BORDER           0xFFE5E5E5
#define COLOR_WINDOW_BORDER_DARK      0xFF404040
#define COLOR_TITLE_BAR               0xFFF3F3F3
#define COLOR_TITLE_BAR_DARK          0xFF2C2C2C
#define COLOR_TITLE_BAR_ACTIVE        0xFF0078D4
#define COLOR_TITLE_BAR_INACTIVE      0xFF888888
#define COLOR_CAPTION_TEXT            0xFF1C1C1C
#define COLOR_CAPTION_TEXT_DARK       0xFFE1E1E1
#define COLOR_CAPTION_TEXT_INACTIVE   0xFF888888
#define COLOR_MIN_BUTTON              0xFF1C1C1C
#define COLOR_MAX_BUTTON              0xFF1C1C1C
#define COLOR_CLOSE_BUTTON            0xFFE81123
#define COLOR_CLOSE_BUTTON_HOVER      0xFFF1707A
#define COLOR_CLOSE_BUTTON_PRESSED    0xFFD13438

/* Taskbar Colors */
#define COLOR_TASKBAR_BACKGROUND      0x80FFFFFF
#define COLOR_TASKBAR_BACKGROUND_DARK 0x80202020
#define COLOR_TASKBAR_ITEM            0x00000000
#define COLOR_TASKBAR_ITEM_DARK       0xFFFFFFFF
#define COLOR_TASKBAR_ITEM_HOVER      0x20FFFFFF
#define COLOR_TASKBAR_ITEM_DARK_HOVER 0x20FFFFFF
#define COLOR_TASKBAR_ITEM_ACTIVE     0x1AFFFFFF
#define COLOR_TASKBAR_ITEM_DARK_ACTIVE 0x1A000000
#define COLOR_INDICATOR               0xFF0078D4
#define COLOR_INDICATOR_DARK          0xFF60CDFF

/* Start Menu Colors */
#define COLOR_START_BG                0xFFF3F3F3
#define COLOR_START_BG_DARK           0xFF2C2C2C
#define COLOR_START_SEARCH_BG         0xFFE6E6E6
#define COLOR_START_SEARCH_BG_DARK    0xFF3C3C3C
#define COLOR_START_ITEM_HOVER        0x1A000000
#define COLOR_START_ITEM_DARK_HOVER   0x1AFFFFFF
#define COLOR_START_ITEM_SELECTED     0x33000000
#define COLOR_START_ITEM_DARK_SELECTED 0x33FFFFFF

/* Scrollbar Colors */
#define COLOR_SCROLL_TRACK            0xFFF3F3F3
#define COLOR_SCROLL_TRACK_DARK       0xFF3C3C3C
#define COLOR_SCROLL_THUMB            0xFFC4C4C4
#define COLOR_SCROLL_THUMB_DARK       0xFF6A6A6A
#define COLOR_SCROLL_THUMB_HOVER      0xFFA0A0A0
#define COLOR_SCROLL_THUMB_DARK_HOVER 0xFF888888
#define COLOR_SCROLL_THUMB_PRESSED    0xFF808080
#define COLOR_SCROLL_THUMB_DARK_PRESSED 0xFF6A6A6A
#define COLOR_SCROLL_ARROW            0xFF606060
#define COLOR_SCROLL_ARROW_DARK       0xFFACACAC

/* Button Colors */
#define COLOR_BUTTON_PRIMARY          0xFF0078D4
#define COLOR_BUTTON_PRIMARY_HOVER    0xFF0067B8
#define COLOR_BUTTON_PRIMARY_PRESSED  0xFF005A9E
#define COLOR_BUTTON_SECONDARY        0xFFE6E6E6
#define COLOR_BUTTON_SECONDARY_HOVER  0xFFD1D1D1
#define COLOR_BUTTON_SECONDARY_PRESSED 0xFFBDBDBD
#define COLOR_BUTTON_TEXT             0xFF1C1C1C
#define COLOR_BUTTON_TEXT_DARK        0xFFE1E1E1
#define COLOR_BUTTON_TEXT_PRIMARY     0xFFFFFFFF

/* Input Colors */
#define COLOR_INPUT_BG                0xFFFFFFFF
#define COLOR_INPUT_BG_DARK          0xFF2C2C2C
#define COLOR_INPUT_BORDER            0xFF8A8A8A
#define COLOR_INPUT_BORDER_FOCUSED    0xFF0078D4
#define COLOR_INPUT_TEXT              0xFF1C1C1C
#define COLOR_INPUT_TEXT_DARK         0xFFE1E1E1
#define COLOR_INPUT_PLACEHOLDER       0xFF8A8A8A
#define COLOR_INPUT_PLACEHOLDER_DARK  0xFF6A6A6A

/* Acrylic/Mica Material Colors */
#define COLOR_ACRYLIC_LIGHT_0         0x00FFFFFF
#define COLOR_ACRYLIC_LIGHT_1         0x01FFFFFF
#define COLOR_ACRYLIC_LIGHT_2         0x02FFFFFF
#define COLOR_ACRYLIC_LIGHT_3         0x03FFFFFF
#define COLOR_ACRYLIC_LIGHT_4         0x04FFFFFF
#define COLOR_ACRYLIC_LIGHT_5         0x05FFFFFF
#define COLOR_ACRYLIC_LIGHT_6         0x06FFFFFF
#define COLOR_ACRYLIC_LIGHT_7         0x07FFFFFF
#define COLOR_ACRYLIC_LIGHT_8         0x08FFFFFF
#define COLOR_ACRYLIC_LIGHT_9         0x09FFFFFF
#define COLOR_ACRYLIC_LIGHT_10        0x0AFFFFFF

#define COLOR_ACRYLIC_DARK_0          0x00202020
#define COLOR_ACRYLIC_DARK_1          0x01202020
#define COLOR_ACRYLIC_DARK_2          0x02202020
#define COLOR_ACRYLIC_DARK_3          0x03202020
#define COLOR_ACRYLIC_DARK_4          0x04202020
#define COLOR_ACRYLIC_DARK_5          0x05202020
#define COLOR_ACRYLIC_DARK_6          0x06202020
#define COLOR_ACRYLIC_DARK_7          0x07202020
#define COLOR_ACRYLIC_DARK_8          0x08202020
#define COLOR_ACRYLIC_DARK_9          0x09202020
#define COLOR_ACRYLIC_DARK_10         0x0A202020

/* Shadow Colors */
#define COLOR_SHADOW_1                0x1A000000
#define COLOR_SHADOW_2                0x33000000
#define COLOR_SHADOW_3                0x4D000000
#define COLOR_SHADOW_4                0x66000000
#define COLOR_SHADOW_5                0x80000000

#define COLOR_SHADOW_DARK_1           0x1A000000
#define COLOR_SHADOW_DARK_2           0x33000000
#define COLOR_SHADOW_DARK_3           0x4D000000
#define COLOR_SHADOW_DARK_4           0x66000000
#define COLOR_SHADOW_DARK_5           0x80000000

/* Transparency levels */
#define ALPHA_0                       0x00
#define ALPHA_5                       0x0D
#define ALPHA_10                      0x1A
#define ALPHA_20                      0x33
#define ALPHA_30                      0x4D
#define ALPHA_40                      0x66
#define ALPHA_50                      0x80
#define ALPHA_60                      0x99
#define ALPHA_70                      0xB3
#define ALPHA_80                      0xCC
#define ALPHA_90                      0xE6
#define ALPHA_100                     0xFF

/*
 * Color manipulation functions
 */
uint32_t color_blend(uint32_t foreground, uint32_t background, uint8_t alpha);
uint32_t color_darken(uint32_t color, float amount);
uint32_t color_lighten(uint32_t color, float amount);
uint32_t color_saturate(uint32_t color, float amount);
uint32_t color_grayscale(uint32_t color);
uint32_t color_invert(uint32_t color);
uint8_t color_get_red(uint32_t color);
uint8_t color_get_green(uint32_t color);
uint8_t color_get_blue(uint32_t color);
uint8_t color_get_alpha(uint32_t color);
uint32_t color_make(uint8_t r, uint8_t g, uint8_t b);
uint32_t color_make_a(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
uint32_t color_hex_to_argb(const char *hex);

/*
 * Theme management
 */
typedef enum {
    THEME_LIGHT = 0,
    THEME_DARK = 1,
    THEME_SYSTEM = 2
} theme_mode_t;

typedef struct {
    theme_mode_t mode;
    uint32_t background;
    uint32_t surface;
    uint32_t surface_alt;
    uint32_t on_surface;
    uint32_t on_surface_secondary;
    uint32_t accent;
    uint32_t outline;
    uint32_t overlay;
    bool high_contrast;
    float contrast_ratio;
} ui_theme_t;

void ui_set_theme_mode(theme_mode_t mode);
theme_mode_t ui_get_theme_mode(void);
ui_theme_t *ui_get_current_theme(void);
void ui_set_accent_color(uint32_t color);
uint32_t ui_get_accent_color(void);

#endif /* __COLORS_H */
