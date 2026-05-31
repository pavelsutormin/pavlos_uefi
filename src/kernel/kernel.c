#include <stdint.h>
#include <stddef.h>

#include "screen.h"
#include "kb.h"

typedef struct {
    uint64_t FramebufferBase;
    uint64_t FramebufferSize;
    uint32_t Width;
    uint32_t Height;
    uint32_t Stride;
} KernelArgs;

fb_pixel bg = HEX_TO_PIXEL(0x1d2021);
fb_pixel text = HEX_TO_PIXEL(0xebdbb2);
fb_pixel cursor_color = HEX_TO_PIXEL(0xbdae93);

void kernel_main(KernelArgs* kernel_args) {
    setup_screen(kernel_args->FramebufferBase, kernel_args->Width, kernel_args->Height, kernel_args->Stride);
    uint32_t screen_w = kernel_args->Width;
    uint32_t screen_h = kernel_args->Height;

    fill_rect(0, 0, screen_w, screen_h, bg);

    uint16_t input_buffer[200];
    uint32_t input_index = 0;

    while (1) {
        print_prompt(u"/", 1, text, HEX_TO_PIXEL(0x303030), HEX_TO_PIXEL(0x3a3a3a));
        input_index = 0;
        input_buffer[0] = u'\0';
        while (1) {
            uint8_t c = decode_scancode(read_ps2_scancode());
            if (c == 0) continue;

            if (c == '\n') {
                input_buffer[input_index] = '\0';
                break;
            } else if (c == '\b') {
                if (input_index > 0) {
                    input_index--;
                    set_pos(get_x() - 1, get_y());
                }
            } else {
                if (input_index < 200 - 1) {
                    input_buffer[input_index] = (uint16_t)c;
                    input_index++;
                    print_char((uint16_t)c, text);
                }
            }
        }
        newline();
        exec_command();
        newline();
    }

    while (1) {
        __asm__ __volatile__("hlt");
    }
}
