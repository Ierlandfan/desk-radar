#include "battery.h"
#include "config.h"
#include <Arduino.h>

#if defined(BOARD_SPOTPEAR_LCD185)
// Plain resistor-divider + ADC (no PMIC on this board). Curve copied straight from the
// working ESPHome yaml (`platform: adc, multiply: 3.09` + calibrate_linear datapoints).
static bool s_ok = false;

bool battery_begin() {
    analogSetPinAttenuation(PIN_BATTERY_ADC, ADC_11db);
    s_ok = true;   // no PMIC to probe — assume the divider is populated
    Serial.println("[batt] ADC battery readout (no PMIC on this board)");
    return s_ok;
}

static float readVoltage() {
    // ESP32-S3 12-bit ADC, ~3.1V full-scale @ 11dB atten, then the board's divider ratio.
    return (analogRead(PIN_BATTERY_ADC) / 4095.0f) * 3.1f * BATTERY_ADC_MULTIPLY;
}

bool battery_present() { return s_ok; }

int battery_percent() {
    if (!s_ok) return -1;
    struct Pt { float v; float pct; };
    static const Pt pts[] = {{0.00f, 0}, {3.30f, 1}, {3.39f, 10}, {3.75f, 50}, {4.11f, 90}, {4.20f, 100}};
    const float v = readVoltage();
    if (v <= pts[0].v) return 0;
    for (int i = 1; i < 6; ++i) {
        if (v <= pts[i].v) {
            const float t = (v - pts[i - 1].v) / (pts[i].v - pts[i - 1].v);
            return (int)(pts[i - 1].pct + t * (pts[i].pct - pts[i - 1].pct));
        }
    }
    return 100;
}

bool battery_charging() { return false; }   // no charge-status line on this board
void battery_enable_codec_rail() { /* no PMIC/codec on this board — nothing to enable */ }

#else
// AXP2101 battery readout via XPowersLib. Shares the I2C bus with touch/IMU; only
// read it from the LVGL loop (core 1), not the network task.
#include <Wire.h>
#define XPOWERS_CHIP_AXP2101
#include "XPowersLib.h"

static XPowersPMU PMU;
static bool s_ok = false;

bool battery_begin() {
    s_ok = PMU.begin(Wire, AXP2101_SLAVE_ADDRESS, PIN_I2C_SDA, PIN_I2C_SCL);
    if (s_ok) {
        PMU.enableBattDetection();
        PMU.enableBattVoltageMeasure();
        Serial.println("[batt] AXP2101 ready");
    } else {
        Serial.println("[batt] AXP2101 not found");
    }
    return s_ok;
}

bool battery_present()  { return s_ok && PMU.isBatteryConnect(); }
int  battery_percent()  { return s_ok ? PMU.getBatteryPercent() : -1; }
bool battery_charging() { return s_ok && PMU.isCharging(); }

void battery_enable_codec_rail() {
    if (!s_ok) return;
    PMU.setALDO1Voltage(3300);   // ES8311 analog supply (the reference board enables this)
    PMU.enableALDO1();
    Serial.println("[batt] ALDO1 (codec AVDD) enabled @3.3V");
}
#endif
