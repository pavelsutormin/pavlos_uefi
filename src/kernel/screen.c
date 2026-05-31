#include "screen.h"

#include <stdint.h>
#include <stddef.h>

#include "font.h"

fb_pixel* fb = NULL;
uint32_t screen_w = 0;
uint32_t screen_h = 0;
uint32_t screen_s = 0;

uint32_t curr_x = 0;
uint32_t curr_y = 0;

void setup_screen(uint64_t fb_base, uint32_t width, uint32_t height, uint32_t stride) {
    fb = (fb_pixel*)fb_base;
    screen_w = width;
    screen_h = height;
    screen_s = stride;
}

void fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, fb_pixel color) {
    for (uint32_t cy = y; cy < y + h; cy++) {
        for (uint32_t cx = x; cx < x + w; cx++) {
            if (cx < screen_w && cy < screen_h) {
                fb[cy * screen_s + cx] = color; 
            }
        }
    }
}

void draw_cursor(fb_pixel color) {
    fill_rect(curr_x * FONT_WIDTH, curr_y * FONT_HEIGHT, FONT_WIDTH, FONT_HEIGHT, color);
}

void draw_char(uint16_t c, uint32_t x, uint32_t y, fb_pixel color) {
    if (c > FONT_LENGTH) return;
    for (uint32_t col = 0; col < FONT_WIDTH; col++) {
        for (uint32_t row = 0; row < FONT_HEIGHT; row++) {
            uint8_t alpha = font_data[c][row][col];
            if (alpha > 0) {
                uint32_t pixel_x = x + col;
                uint32_t pixel_y = y + row;
                if (pixel_x < screen_w && pixel_y < screen_h) {
                    uint64_t index = (pixel_y * screen_s) + pixel_x;
                    if (alpha == 255) {
                        fb[index] = color;
                    } else {
                        fb_pixel current_bg = fb[index];
                        fb[index].r = ((color.r * alpha) + (current_bg.r * (255 - alpha))) / 255;
                        fb[index].g = ((color.g * alpha) + (current_bg.g * (255 - alpha))) / 255;
                        fb[index].b = ((color.b * alpha) + (current_bg.b * (255 - alpha))) / 255;
                    }
                }
            }
        }
    }
}

void draw_text(uint16_t *str, uint32_t x, uint32_t y, fb_pixel color) {
    while (*str) {
        draw_char(*str, x, y, color);
        x += FONT_WIDTH;
        str++;
    }
}

void print_char(uint16_t c, fb_pixel color) {
    if (c == u'\t') {
        curr_x += 4;
        return;
    }
    draw_char(c, curr_x * FONT_WIDTH, curr_y * FONT_HEIGHT, color);
    curr_x++;
}

void print_text(uint16_t *str, fb_pixel color) {
    while (*str) {
        print_char(*str, color);
        str++;
    }
}

void print_prompt(uint16_t *str, uint32_t str_len, fb_pixel text_color, fb_pixel prompt_color_0, fb_pixel prompt_color_1) {
    fill_rect(curr_x * FONT_WIDTH, curr_y * FONT_HEIGHT, FONT_WIDTH * 8, FONT_HEIGHT, prompt_color_0);
    fill_rect((curr_x + FONT_WIDTH) * 8, curr_y * FONT_HEIGHT, FONT_WIDTH * (str_len + 3), FONT_HEIGHT, prompt_color_1);
    print_text(u" PavlOS ", text_color);
    print_char(258, prompt_color_0);
    print_char(' ', text_color);
    print_text(str, text_color);
    print_char(' ', text_color);
    print_char(258, prompt_color_1);
    print_char(' ', text_color);
}

void newline() {
    curr_x = 0;
    curr_y++;
}

uint32_t get_x() {
    return curr_x;
}

uint32_t get_y() {
    return curr_y;
}

void set_pos(uint32_t x, uint32_t y) {
    curr_x = x;
    curr_y = y;
}