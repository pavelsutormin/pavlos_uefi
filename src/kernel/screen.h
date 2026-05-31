#ifndef PAVLOS_SCREEN_H
#define PAVLOS_SCREEN_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint8_t b;
    uint8_t r;
    uint8_t g;
    uint8_t x;
} fb_pixel;

#define HEX_TO_PIXEL(hex) ((fb_pixel){ \
    .b = (uint8_t)((hex) & 0xFF), \
    .r = (uint8_t)(((hex) >> 16) & 0xFF), \
    .g = (uint8_t)(((hex) >> 8) & 0xFF), \
    .x = 0x00 \
})

void setup_screen(uint64_t fb_base, uint32_t width, uint32_t height, uint32_t stride);

void fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, fb_pixel color);

void draw_cursor(fb_pixel color);

void draw_char(uint16_t c, uint32_t x, uint32_t y, fb_pixel color);

void draw_text(uint16_t *str, uint32_t x, uint32_t y, fb_pixel color);

void print_char(uint16_t c, fb_pixel color);

void print_text(uint16_t *str, fb_pixel color);

void print_prompt(uint16_t *str, uint32_t str_len, fb_pixel text_color, fb_pixel prompt_color_0, fb_pixel prompt_color_1);

void newline();

uint32_t get_x();

uint32_t get_y();

void set_pos(uint32_t x, uint32_t y);

#endif //PAVLOS_SCREEN_H