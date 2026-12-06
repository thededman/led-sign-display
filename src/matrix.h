// MAX7219 driver for a row of 8x8 modules
#pragma once
#include <stdint.h>

void matrixPins(uint8_t din, uint8_t clk, uint8_t cs);  // overrides config.h; call before matrixBegin
void matrixBegin(uint8_t orientation, uint8_t brightness);
void matrixOrientation(uint8_t orientation);  // 0-15, see matrix.cpp
void matrixBrightness(uint8_t level);         // 0-15

// Sends one frame: WIDTH columns, left to right, bit 0 = top row
void matrixShow(const uint8_t *fb);
// Turns every LED off and puts the chips to sleep (they keep the last frame lit otherwise, even
// with the controller switched off); the next frame wakes them
void matrixOff();
