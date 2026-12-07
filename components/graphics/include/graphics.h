#pragma once
#include <stdint.h>
#include <stddef.h>
#define GFX_W 320
#define GFX_H 480
/* Semantic palette; 4-bit framebuffer uses 76,800 bytes. */
enum {
    C_BG,
    C_CARD,
    C_RAISED,
    C_WHITE,
    C_MUTED,
    C_ORANGE,
    C_LINE,
    C_GREEN,
    C_RED,
    C_PURPLE,
    C_BLUE,
    C_YELLOW,
    C_DARK,
    C_SELECT,
    C_ALERT,
    C_COUNT
};
enum { F_SMALL, F_BODY, F_TITLE, F_LARGE, F_TIMER };
void gfx_clear(uint8_t color);
void gfx_rect(int x, int y, int w, int h, uint8_t c);
void gfx_round(int x, int y, int w, int h, int radius, uint8_t c);
void gfx_line(int x0, int y0, int x1, int y1, uint8_t c);
void gfx_text(int x, int y, const char *text, int font, uint8_t color, int max_width);
int gfx_text_width(const char *text, int font);
int gfx_font_height(int font);
/* Packed pixels: even x in high nibble, odd x in low nibble. */
const uint8_t *gfx_pixels(void);
uint16_t gfx_rgb565(uint8_t index);
uint32_t gfx_rgb888(uint8_t index);
void gfx_disc(int cx, int cy, int radius, uint8_t color);
void gfx_ring(int cx, int cy, int radius, int width, float start_deg, float sweep_deg,
              uint8_t color);
void gfx_radial(int cx, int cy, int from, int to, float deg, int width, uint8_t color);
