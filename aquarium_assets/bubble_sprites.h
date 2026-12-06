
#ifndef BUBBLE_SPRITES_H
#define BUBBLE_SPRITES_H

#include <Arduino.h>

// Use setBitmapMode(1) for transparent drawing with drawXBMP().

// Source: bubbles/little.bubble.png
static constexpr uint8_t bubble_small_width = 4;
static constexpr uint8_t bubble_small_height = 4;
static const uint8_t bubble_small_bits[] PROGMEM = {
    0x06, 0x09, 0x09, 0x06,
};

// Source: bubbles/medium.bubble.png
static constexpr uint8_t bubble_medium_width = 7;
static constexpr uint8_t bubble_medium_height = 7;
static const uint8_t bubble_medium_bits[] PROGMEM = {
    0x1C, 0x22, 0x49, 0x45, 0x41, 0x22, 0x1C,
};

// Source: bubbles/big.bubble.png
static constexpr uint8_t bubble_big_width = 10;
static constexpr uint8_t bubble_big_height = 10;
static const uint8_t bubble_big_bits[] PROGMEM = {
    0x78, 0x00,
    0x84, 0x00,
    0x12, 0x01,
    0x09, 0x02,
    0x05, 0x02,
    0x01, 0x02,
    0x01, 0x02,
    0x02, 0x01,
    0x84, 0x00,
    0x78, 0x00,
};

#endif