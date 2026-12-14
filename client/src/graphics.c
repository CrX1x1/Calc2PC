#include <graphics.h>
#include <stdint.h>
#include <string.h>
#include <sys/lcd.h>
#include "font.h"

// lcd constants
#define LCD_W 320u
#define LCD_H 240u
#define LCD_PITCH_4B (LCD_W / 2u) // 160 bytes a row

#define LCD_INT_LNBU (1 << 2) // "next base address update" status bit

// control register values for the LCD controller
#define LCD_CTRL_4BPP 0x13925u
#define LCD_CTRL_NORMAL 0x0092Du

// Baked 8x14 4bpp glyph cell: 1px halo/margin around the 6x12 glyph
#define CELL_BYTES (CELL_W / 2)

// AA presets
#define AA_MARGIN   2
// medium preset
/*
#define AA_W_ORTH   6
#define AA_W_BRIDGE 4
#define AA_W_DIAG   3
#define AA_W_FAR    1
*/

// subtle preset
#define AA_W_ORTH   3
#define AA_W_BRIDGE 2
#define AA_W_DIAG   1
#define AA_W_FAR    0

// light preset
/*
#define AA_W_ORTH   4
#define AA_W_BRIDGE 3
#define AA_W_DIAG   2
#define AA_W_FAR    0
*/

static uint8_t *lcd4_show, *lcd4_pend, *lcd4_spare;
uint8_t *lcd4_draw;
static uint8_t font6x12_cells[FONT6X12_CHAR_COUNT][CELL_H][CELL_BYTES];
static uint8_t font6x12_baked = 0u;

static void aa_build_cell(char c, uint8_t cell[CELL_H][CELL_BYTES]) {
    unsigned uc = (unsigned char)c;
    unsigned idx = (uc < FONT6X12_FIRST_CHAR || uc > FONT6X12_LAST_CHAR)
                       ? (unsigned)('?' - FONT6X12_FIRST_CHAR)
                       : (uc - FONT6X12_FIRST_CHAR);

    uint8_t g[CELL_H + 2 * AA_MARGIN][CELL_W + 2 * AA_MARGIN];
    memset(g, 0, sizeof g);
    for (unsigned r = 0; r < FONT6X12_HEIGHT; r++) {
        uint8_t row = font6x12[idx][r];
        for (unsigned col = 0; col < FONT6X12_WIDTH; col++) {
            g[r + 1 + AA_MARGIN][col + 1 + AA_MARGIN] = (row & (0x80u >> col)) ? 1u : 0u;
        }
    }

    memset(cell, 0, CELL_H * CELL_BYTES);
    for (int cy = 0; cy < CELL_H; cy++) {
        for (int cx = 0; cx < CELL_W; cx++) {
            int sy = cy + AA_MARGIN, sx = cx + AA_MARGIN;
            uint8_t color = 0;
            if (g[sy][sx]) {
                color = 15;
            } else {
                int best = 999;
                unsigned diag = 0;
                for (int dy = -AA_MARGIN; dy <= AA_MARGIN; dy++) {
                    for (int dx = -AA_MARGIN; dx <= AA_MARGIN; dx++) {
                        if ((dx == 0 && dy == 0) || !g[sy + dy][sx + dx])
                            continue;
                        int dist = dx * dx + dy * dy;
                        if (dist < best) best = dist;
                        if (dist == 2) diag++;
                    }
                }
                if (best == 1)      color = AA_W_ORTH;
                else if (best == 2) color = (diag >= 2) ? AA_W_BRIDGE : AA_W_DIAG;
                else if (best == 4) color = AA_W_FAR;
            }
            cell[cy][cx >> 1] |= (cx & 1) ? (uint8_t)(color << 4) : color;
        }
    }
}

static void aa_init_cells(void) {
    if (font6x12_baked) {
        return;
    }
    for (unsigned i = 0; i < FONT6X12_CHAR_COUNT; i++) {
        aa_build_cell((char)(FONT6X12_FIRST_CHAR + i), font6x12_cells[i]);
    }
    font6x12_baked = 1u;
}

static inline void aa_blit_cell(uint8_t *fb, int x, int y, const uint8_t cell[CELL_H][CELL_BYTES]) {
    if (x < 0 || y < 0 || (unsigned)x + CELL_W > LCD_W || (unsigned)y + CELL_H > LCD_H || (x & 1) != 0) {
        return;
    }
    uint8_t *dst = fb + (unsigned)y * LCD_PITCH_4B + ((unsigned)x >> 1);
    for (int r = 0; r < CELL_H; r++) {
        memcpy(dst, cell[r], CELL_BYTES);
        dst += LCD_PITCH_4B;
    }
}

void draw_glyph6x12_aa(uint8_t *buf, int x0, int y0, char c) {
    aa_init_cells();
    unsigned uc = (unsigned char)c;
    unsigned idx = (uc < FONT6X12_FIRST_CHAR || uc > FONT6X12_LAST_CHAR)
                       ? (unsigned)('?' - FONT6X12_FIRST_CHAR)
                       : (uc - FONT6X12_FIRST_CHAR);
    aa_blit_cell(buf, x0, y0, font6x12_cells[idx]);
}

void lcd4_fill_rect(uint8_t *buf, int x, int y, int w, int h, uint8_t color) {
    if (w <= 0 || h <= 0){
        return;
    }
    if (color > 15u) {
        color = 15u;
    }

    int x0 = x;
    int x1 = x + w - 1;
    int y0 = y;
    int y1 = y + h - 1;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= (int)LCD_W) x1 = (int)LCD_W - 1;
    if (y1 >= (int)LCD_H) y1 = (int)LCD_H - 1;
    if (x0 > x1 || y0 > y1) {
        return;
    }

    uint8_t val = (uint8_t)((color << 4) | color);

    for (int py = y0; py <= y1; py++) {
        // scanline
        uint8_t *row = buf + (unsigned)py * LCD_PITCH_4B;
        int cx = x0;

        // leading odd pixel
        if ((cx & 1) != 0) {
            uint8_t *p = row + ((unsigned)cx >> 1);
            *p = (uint8_t)((*p & 0xF0u) | color << 4);
            cx++;
        }

        // full bytes
        int remaining = x1 - cx + 1;
        if (remaining >= 2) {
            unsigned bytes = (unsigned)remaining >> 1;
            memset(row + ((unsigned)cx >> 1), val, bytes);
            cx += (int)(bytes << 1);
        }

        // trailing even pixel
        if (cx <= x1) {
            uint8_t *p = row + ((unsigned)cx >> 1);
            *p = (uint8_t)((*p & 0x0Fu) | (color));
        }
    }
}

static inline void lcd4_max_px4(uint8_t *buf, int x, int y, uint8_t color) {
    if ((unsigned)x >= LCD_W || (unsigned)y >= LCD_H) {
        return;
    }
    if (color > 15u) {
        color = 15u;
    }
    uint8_t *p = buf + (unsigned)y * LCD_PITCH_4B + ((unsigned)x >> 1);
    if ((x & 1) == 0) {
        uint8_t c = *p & 0x0Fu;
        if (color > c) {
            *p = (uint8_t)((*p & 0xF0u) | color);
        }
    } else {
        uint8_t c = (*p >> 4) & 0x0Fu;
        if (color > c) {
            *p = (uint8_t)((*p & 0x0Fu) | (color << 4));
        }
    }   
}

void lcd4_draw_rect(uint8_t *buf, int x, int y, int w, int h, uint8_t color, uint8_t aa_shade) {
    if (w <= 0 || h <= 0) {
        return;
    }

    if (aa_shade > 0u) {
        int ox0 = x - 1, oy0 = y - 1, ox1 = x + w, oy1 = y + h;
        for (int px = ox0; px <= ox1; px++) {
            lcd4_max_px4(buf, px, oy0, aa_shade);
            lcd4_max_px4(buf, px, oy1, aa_shade);
        }
        for (int py = oy0 + 1; py <= oy1; py++) {
            lcd4_max_px4(buf, ox0, py, aa_shade);
            lcd4_max_px4(buf, ox1, py, aa_shade);
        }
    }

    lcd4_fill_rect(buf, x, y, w, 1, color);
    if (h > 1) {
        lcd4_fill_rect(buf, x, y + h - 1, w, 1, color);
    }
    if (h > 2) {
        lcd4_fill_rect(buf, x, y + 1, 1, h - 2, color);
        if (w > 1) {
            lcd4_fill_rect(buf, x + w - 1, y + 1, 1, h - 2, color);
        }
    }
}

void lcd4_begin(void) {
    memset(lcd_Ram, 0, LCD_SIZE); // the whole VRAM, not just the buffer.
    for (int i = 0; i < 16; i++) {
        unsigned g = (unsigned)(i * 31 / 15);
        lcd_Palette[i] = (uint16_t)(g | (g << 5) | (g << 10));
    }
    aa_init_cells();

    lcd4_draw = (uint8_t *)lcd_Ram;
    lcd4_show = (uint8_t *)lcd_Ram + FB_SIZE;
    lcd4_spare = (uint8_t *)lcd_Ram + (2u * FB_SIZE);
    lcd4_pend = NULL;

    lcd_UpBase = (uint32_t)lcd4_show;
    lcd_Control = LCD_CTRL_4BPP;
}

uint8_t *lcd4_latest(void) {
    return lcd4_pend ? lcd4_pend : lcd4_show;
}

void lcd4_swap(void) {
    uint8_t *t = lcd4_draw;

    if (lcd4_pend && (lcd_IntStatus & LCD_INT_LNBU)) {
        lcd4_spare = lcd4_show;
        lcd4_show = lcd4_pend;
        lcd4_pend = NULL;
    }
    if (lcd4_pend) {
        lcd4_draw = lcd4_pend;
    } else {
        lcd4_draw = lcd4_spare;
        lcd4_spare = NULL;
    }

    lcd4_pend = t;
    lcd_IntAcknowledge = LCD_INT_LNBU; // clear first
    lcd_UpBase = (uint32_t)t; // latched by start of next frame
}

void lcd4_end(void) {
    memset(lcd_Ram, 0, LCD_SIZE);
    lcd_UpBase = (uint32_t)lcd_Ram;
    lcd_Control = LCD_CTRL_NORMAL;
}

void lcd4_clear(uint8_t *buf, uint8_t color) {
    if (color > 15u) {
        color = 15u;
    }
    uint8_t val = (uint8_t)((color << 4) | color);
    memset(buf, val, FB_SIZE);
}

int lcd4_draw_text(uint8_t *buf, int x, int y, const char *text) {
    aa_init_cells();
    for (; *text; text++) {
        if (x + CELL_W > (int)LCD_W) {
            break;
        }
        draw_glyph6x12_aa(buf, x, y, *text);
        x += CELL_W;
    }
    return x;
}

void lcd4_xor_rect(uint8_t *buf, int x, int y, int w, int h) {
    if (w <= 0 || h <= 0) {
        return;
    }
    if (!buf) {
        return;
    }

    int x0 = x;
    int x1 = x + w - 1;
    int y0 = y;
    int y1 = y + h - 1;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= (int)LCD_W) x1 = (int)LCD_W - 1;
    if (y1 >= (int)LCD_H) y1 = (int)LCD_H - 1;
    if (x0 > x1 || y0 > y1) {
        return;
    }

    for (int py = y0; py <= y1; py++) {
        uint8_t *row = buf + (unsigned)py * LCD_PITCH_4B;
        for (int px = x0; px <= x1; px++) {
            uint8_t *p = row + ((unsigned)px >> 1);
            if ((px & 1) == 0) {
                *p ^= 0x0Fu;
            } else {
                *p ^= 0xF0u;
            }
        }
    }
}