#pragma once
// PCA9554 8-bit I2C GPIO expander. On the Spotpear/clone ESP32-S3-LCD-1.85 board it
// holds the LCD and touch reset lines (neither has a direct ESP32 GPIO) — see
// EXIO_LCD_RST / EXIO_TP_RST in config.h.
#include <stdint.h>
#include <stdbool.h>

bool ioexp_begin();                      // I2C + configure EXIO_LCD_RST/EXIO_TP_RST as outputs
void ioexp_reset_pulse(uint8_t exio);    // drive `exio` low 10ms, high 50ms (panel/touch reset)
