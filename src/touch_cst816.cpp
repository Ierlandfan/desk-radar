// CST816 capacitive touch over I2C (Arduino), single-touch. Standard Hynitron register
// map: 0x02 = number of touch points, 0x03..0x06 = XH/XL/YH/YL for point 0. Reset is on
// the PCA9554 expander (EXIO_TP_RST), not a direct GPIO — see io_expander_pca9554.h.
#include "touch_cst816.h"
#include "io_expander_pca9554.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

#define CST816_REG_STATUS   0x02   // [0]=num points; XH/XL/YH/YL follow at 0x03..0x06
#define CST816_READ_LEN     5

static bool cst_read(uint8_t reg, uint8_t *data, uint8_t len) {
    Wire.beginTransmission((uint8_t)I2C_ADDR_TOUCH);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;   // repeated start
    if (Wire.requestFrom((uint8_t)I2C_ADDR_TOUCH, len) < len) return false;
    for (uint8_t i = 0; i < len; ++i) data[i] = Wire.read();
    return true;
}

bool touch_begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);   // idempotent (shared bus)
    ioexp_reset_pulse(EXIO_TP_RST);
    pinMode(PIN_TP_INT, INPUT);

    uint8_t d[CST816_READ_LEN] = {0};
    if (cst_read(CST816_REG_STATUS, d, CST816_READ_LEN)) {
        Serial.println("[touch] CST816 responding");
    } else {
        Serial.println("[touch] CST816 not responding yet (will keep polling)");
    }
    return true;
}

bool touch_read(uint16_t *ox, uint16_t *oy) {
    uint8_t d[CST816_READ_LEN];   // [0]=num points, [1]=XH, [2]=XL, [3]=YH, [4]=YL
    if (!cst_read(CST816_REG_STATUS, d, CST816_READ_LEN)) return false;

    const uint8_t points = d[0] & 0x0F;
    if (points == 0) return false;

    uint16_t x = ((uint16_t)(d[1] & 0x0F) << 8) | d[2];
    uint16_t y = ((uint16_t)(d[3] & 0x0F) << 8) | d[4];

    if (x > SCREEN_W - 1) x = SCREEN_W - 1;
    if (y > SCREEN_H - 1) y = SCREEN_H - 1;
    if (TP_MIRROR_X) x = (SCREEN_W - 1) - x;
    if (TP_MIRROR_Y) y = (SCREEN_H - 1) - y;

    *ox = x;
    *oy = y;
    return true;
}
