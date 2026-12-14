#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdint.h>

#define LCD_W 320u
#define LCD_H 240u
#define FB_SIZE (LCD_W * LCD_H / 2) // size of one 4bpp framebuffer

#define CELL_W 8u
#define CELL_H 14u
#define TEXT_COLS (LCD_W / CELL_W)
#define TEXT_ROWS (LCD_H / CELL_H)

extern uint8_t *lcd4_draw;

void lcd4_begin(void);
void lcd4_end(void);
void lcd4_swap(void);
uint8_t *lcd4_latest(void);

void lcd4_clear(uint8_t *buf, uint8_t color);
void lcd4_fill_rect(uint8_t *buf, int x, int y, int w, int h, uint8_t color);
void lcd4_draw_rect(uint8_t *buf, int x, int y, int w, int h, uint8_t color, uint8_t aa_shade);
void lcd4_xor_rect(uint8_t *buf, int x, int y, int w, int h);

void draw_glyph6x12_aa(uint8_t *buf, int x, int y, char c);
int lcd4_draw_text(uint8_t *buf, int x, int y, const char *text);

#endif // GRAPHICS_H