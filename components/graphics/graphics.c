#include "graphics.h"
#include <string.h>
#include <stdlib.h>
typedef struct {
    uint32_t offset;
    uint8_t width;
} glyph_t;
typedef struct {
    uint8_t height;
    const uint8_t *data;
    const glyph_t *glyphs;
} font_t;
#include "fonts.h"
static uint8_t frame[GFX_W * GFX_H / 2];
static const uint32_t colors[] = {0x0d1016, 0x191f2a, 0x252d3a, 0xf0f2f7, 0x98a2b4,
                                  0xff852e, 0x30394a, 0x54c79c, 0xef6591, 0xa78aef,
                                  0x64adf0, 0xecc66b, 0x10151d, 0x392b21, 0xff3c3c};
void gfx_clear(uint8_t c) {
    memset(frame, (c << 4) | c, sizeof(frame));
}
void gfx_rect(int x, int y, int w, int h, uint8_t c) {
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > GFX_W)
        w = GFX_W - x;
    if (y + h > GFX_H)
        h = GFX_H - y;
    if (w <= 0 || h <= 0)
        return;
    for (int r = y; r < y + h; r++) {
        uint8_t *row = frame + r * (GFX_W / 2);
        int col = x, remaining = w;
        if (col & 1) {
            row[col / 2] = (row[col / 2] & 0xf0) | c;
            col++;
            remaining--;
        }
        memset(row + col / 2, (c << 4) | c, remaining / 2);
        col += (remaining / 2) * 2;
        if (remaining & 1)
            row[col / 2] = (row[col / 2] & 0x0f) | (c << 4);
    }
}
void gfx_round(int x, int y, int w, int h, int r, uint8_t c) {
    if (r < 1) {
        gfx_rect(x, y, w, h, c);
        return;
    }
    if (r > w / 2)
        r = w / 2;
    if (r > h / 2)
        r = h / 2;
    for (int row = 0; row < h; row++) {
        int inset = 0;
        int dy = row < r ? r - row - 1 : row >= h - r ? row - (h - r) : 0;
        if (dy)
            while (inset < r && (r - inset) * (r - inset) + dy * dy > r * r)
                inset++;
        gfx_rect(x + inset, y + row, w - 2 * inset, 1, c);
    }
}
void gfx_line(int x0, int y0, int x1, int y1, uint8_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1,
        err = dx + dy;
    for (;;) {
        gfx_rect(x0, y0, 1, 1, c);
        if (x0 == x1 && y0 == y1)
            break;
        int e = 2 * err;
        if (e >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}
static unsigned decode(const char **s) {
    unsigned c = (unsigned char)*(*s)++;
    if (c < 128)
        return c;
    if ((c & 0xe0) == 0xc0 && ((unsigned char)**s & 0xc0) == 0x80) {
        c = ((c & 31) << 6) | ((unsigned char)*(*s)++ & 63);
        return c;
    }
    while (((unsigned char)**s & 0xc0) == 0x80)
        (*s)++;
    return '?';
}
int gfx_text_width(const char *s, int f) {
    int w = 0;
    while (*s) {
        unsigned c = decode(&s);
        if (c < 32 || c > 255)
            c = '?';
        w += fonts[f]->glyphs[c - 32].width;
    }
    return w;
}
int gfx_font_height(int f) {
    return fonts[f]->height;
}
void gfx_text(int x, int y, const char *s, int f, uint8_t color, int max_width) {
    const font_t *font = fonts[f];
    int right = x + max_width;
    while (*s) {
        unsigned c = decode(&s);
        if (c < 32 || c > 255)
            c = '?';
        const glyph_t *g = &font->glyphs[c - 32];
        if (x + g->width > right)
            break;
        int stride = (g->width + 7) / 8;
        for (int row = 0; row < font->height; row++)
            for (int col = 0; col < g->width; col++)
                if (font->data[g->offset + row * stride + col / 8] & (128 >> (col % 8)))
                    gfx_rect(x + col, y + row, 1, 1, color);
        x += g->width;
    }
}
const uint8_t *gfx_pixels(void) {
    return frame;
}
uint32_t gfx_rgb888(uint8_t i) {
    return i < C_COUNT ? colors[i] : 0;
}
uint16_t gfx_rgb565(uint8_t i) {
    uint32_t c = gfx_rgb888(i);
    return ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 0x1f);
}
#include <math.h>
void gfx_disc(int cx, int cy, int radius, uint8_t c) {
    if (radius < 0)
        return;
    for (int y = -radius; y <= radius; y++) {
        int x = (int)sqrtf((float)(radius * radius - y * y));
        gfx_rect(cx - x, cy + y, 2 * x + 1, 1, c);
    }
}
void gfx_radial(int cx, int cy, int from, int to, float deg, int width, uint8_t c) {
    float rad = deg * 0.01745329252f;
    float sx = sinf(rad), sy = -cosf(rad);
    if (width < 2) {
        gfx_line(cx + lroundf(from * sx), cy + lroundf(from * sy), cx + lroundf(to * sx),
                 cy + lroundf(to * sy), c);
        return;
    }
    for (int r = from; r <= to; r++)
        gfx_disc(cx + lroundf(r * sx), cy + lroundf(r * sy), width / 2, c);
}
void gfx_ring(int cx, int cy, int radius, int width, float start, float sweep, uint8_t c) {
    if (sweep <= 0 || width <= 0)
        return;
    if (sweep > 360)
        sweep = 360;
    int steps = (int)ceilf(sweep * radius / 90.0f);
    for (int i = 0; i <= steps; i++) {
        float rad = (start + sweep * i / steps) * 0.01745329252f;
        gfx_disc(cx + lroundf(radius * sinf(rad)), cy - lroundf(radius * cosf(rad)), width / 2, c);
    }
}
