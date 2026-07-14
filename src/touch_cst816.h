#pragma once
// Minimal Arduino driver for the CST816 capacitive touch (I2C, single-touch). Device-only.
#include <stdint.h>

bool touch_begin();                       // I2C + expander reset; logs comms status
bool touch_read(uint16_t *x, uint16_t *y); // true if currently pressed (x,y in screen px)
