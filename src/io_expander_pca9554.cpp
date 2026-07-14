#include "io_expander_pca9554.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

#define PCA9554_REG_OUTPUT 0x01
#define PCA9554_REG_CONFIG 0x03   // per-bit: 1 = input, 0 = output (power-on default: all input)

static uint8_t s_outputShadow = 0xFF;   // pins read back high once switched to output
static bool    s_ok = false;

static bool wr(uint8_t reg, uint8_t val) {
    Wire.beginTransmission((uint8_t)I2C_ADDR_IO_EXPANDER);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission() == 0;
}

// One-shot full-bus scan so a wrong I2C_ADDR_IO_EXPANDER guess (or touch/RTC address) shows
// up in the serial log on the very first boot, instead of needing a separate scanner sketch.
static void scanBus() {
    Serial.println("[i2c] scanning bus...");
    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        Wire.beginTransmission(addr);
        if (Wire.endTransmission() == 0) Serial.printf("[i2c]   found device at 0x%02X\n", addr);
    }
    Serial.println("[i2c] scan done");
}

bool ioexp_begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);   // idempotent — shared bus
    scanBus();

    const uint8_t outputs = (uint8_t)((1 << EXIO_LCD_RST) | (1 << EXIO_TP_RST));
    s_outputShadow = 0xFF;   // both reset lines start deasserted (high)
    // Write OUTPUT before CONFIG so switching a pin to output can't glitch low first.
    s_ok = wr(PCA9554_REG_OUTPUT, s_outputShadow) && wr(PCA9554_REG_CONFIG, (uint8_t)~outputs);
    Serial.printf("[ioexp] PCA9554 %s at 0x%02X\n", s_ok ? "ready" : "NOT FOUND", I2C_ADDR_IO_EXPANDER);
    return s_ok;
}

void ioexp_reset_pulse(uint8_t exio) {
    if (!s_ok) return;
    const uint8_t mask = (uint8_t)(1 << exio);
    s_outputShadow &= (uint8_t)~mask;
    wr(PCA9554_REG_OUTPUT, s_outputShadow);
    delay(10);
    s_outputShadow |= mask;
    wr(PCA9554_REG_OUTPUT, s_outputShadow);
    delay(50);
}
