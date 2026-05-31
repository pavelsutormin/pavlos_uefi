#ifndef PAVLOS_KB_H
#define PAVLOS_KB_H

#include <stdint.h>
#include <stddef.h>

static inline uint8_t inb(uint16_t port);

uint8_t read_ps2_scancode();

char decode_scancode(uint8_t scancode);

#endif //PAVLOS_KB_H