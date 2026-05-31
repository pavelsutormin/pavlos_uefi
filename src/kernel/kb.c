#include "kb.h"

#include <stdint.h>
#include <stddef.h>

// US QWERTY Scan Code Set 1 translation table (Indices 0x00 to 0x3A)
const char scancode_to_ascii_lowercase[] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, // 29 = Left Control
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 
    0, // 42 = Left Shift
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 
    0, // 54 = Right Shift
    '*',
    0, // 56 = Left Alt
    ' '  // 57 = Spacebar
};

const char scancode_to_ascii_uppercase[] = {
    0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, // Control
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 
    0, // Left Shift
    '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 
    0, // Right Shift
    '*',
    0, // Alt
    ' '  // Spacebar
};

static int shift_pressed = 0;

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

uint8_t read_ps2_scancode() {
    while ((inb(0x64) & 1) == 0) {
        __asm__ volatile ("pause"); 
    }
    return inb(0x60);
}

char decode_scancode(uint8_t scancode) {
    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;
        return 0;
    }
    if (scancode == 0xAA || scancode == 0xB6) {
        shift_pressed = 0;
        return 0; 
    }
    if (scancode & 0x80) {
        return 0;
    }
    if (scancode >= sizeof(scancode_to_ascii_lowercase)) {
        return 0;
    }
    if (shift_pressed) {
        return scancode_to_ascii_uppercase[scancode];
    } else {
        return scancode_to_ascii_lowercase[scancode];
    }
}