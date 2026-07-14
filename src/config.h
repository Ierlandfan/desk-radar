#pragma once
// Desk Radar — build & user configuration.

#define FW_VERSION "1.4.6"   // shown on the web config page + Stats screen; bump on release
// Edit pins below: replace every -1 with the value from the Waveshare factory demo
// (see docs/HARDWARE.md and docs/SETUP.md). Do NOT guess them.

// ---------- Home location (default: Dénia, Spain) ----------
// Overridable at runtime via the captive portal (stored in NVS).
#define HOME_LAT_DEFAULT   38.8409
#define HOME_LON_DEFAULT    0.1059

// ---------- Radar ----------
#define RANGE_KM_DEFAULT    30.0f          // display range (outer ring). Query is wider, see ADSB_QUERY_KM
#define ADSB_QUERY_KM       50.0f          // feed query radius (> display: off-range traffic shows as edge arrows)
static const float RANGE_STEPS_KM[] = {10.0f, 20.0f, 30.0f, 50.0f, 100.0f};
#define POLL_INTERVAL_MS    2000           // be gentle with the free API (>=1000)
#define POLL_INTERVAL_BATTERY_MS 5000      // slower polling when running on battery
#define MOTION_INTERP       1              // 1 = glyphs glide between polls; 0 = snap to new pos
#define AC_STALE_MS         15000          // drop aircraft not refreshed in this long

// ---------- Screen ----------
#if defined(BOARD_SPOTPEAR_LCD185)
// Spotpear/clone ESP32-S3-LCD-1.85: 360x360 QSPI TFT (ST77916).
#define SCREEN_W            360
#define SCREEN_H            360
#define SCREEN_CX           180
#define SCREEN_CY           180
#define RADAR_R_OUTER_PX    168            // outer ring radius in pixels (same ratio to half-width as the AMOLED board)
#define LV_COLOR_DEPTH_BITS 16
#define LCD_COL_OFFSET      0              // no gap on this panel (per the working ESPHome config)
#define LCD_ROW_OFFSET      0
#define LCD_QSPI_HZ         80000000       // matches the ESPHome `data_rate: 80MHz`
#define BRIGHTNESS_DEFAULT  200            // 0..255 LEDC PWM duty (no panel brightness command on this display)
#define TZ_STR              "CET-1CEST,M3.5.0,M10.5.0/3"  // POSIX TZ (Spain) for local time/date
#define BRIGHTNESS_IDLE     25
#define IDLE_DIM_MS         20000
#else
// Waveshare ESP32-S3-Touch-AMOLED-1.75 (default).
#define SCREEN_W            466
#define SCREEN_H            466
#define SCREEN_CX           233
#define SCREEN_CY           233
#define RADAR_R_OUTER_PX    218            // outer ring radius in pixels
#define LV_COLOR_DEPTH_BITS 16
#define LCD_COL_OFFSET      6              // CO5300 column (x) gap on this panel (esp_lcd set_gap 0x06)
#define LCD_ROW_OFFSET      0              // no row (y) gap
#define LCD_QSPI_HZ         80000000       // CO5300 QSPI clock (vendor uses 40 MHz; 80 = faster, verify no artifacts)
#define BRIGHTNESS_DEFAULT  200            // 0..255, panel brightness via cmd 0x51
#define TZ_STR              "CET-1CEST,M3.5.0,M10.5.0/3"  // POSIX TZ (Spain) for local time/date
#define BRIGHTNESS_IDLE     25             // dimmed after no touch for IDLE_DIM_MS
#define IDLE_DIM_MS         20000          // dim the screen after this long without a touch
#endif

// ---------- ADS-B API (free, non-commercial) ----------
#define ADSB_PRIMARY_HOST   "api.airplanes.live"   // GET /v2/point/{lat}/{lon}/{radius_nm}
#define ADSB_FALLBACK_HOST  "api.adsb.lol"          // same readsb format
#define ADSB_USER_AGENT     "deskradar/1.0 (ESP32-S3 hobby; +https://acothebraco.github.io/desk-radar)"
#define ADSB_HTTPS_INSECURE 1               // 1 = setInsecure() (hobby). 0 = use pinned root CA.
#define ADSB_MAX_AIRCRAFT   60              // hard cap parsed per poll (protect RAM in busy areas)

// ---------- Debug ----------
#define DEBUG_MEM           0               // 1 = print a [mem] heap/fps line every 5s on serial

// ---------- Pin map ----------
#if defined(BOARD_SPOTPEAR_LCD185)
// Spotpear/clone ESP32-S3-LCD-1.85 — pins lifted straight from a WORKING ESPHome build for
// this exact board (ESPHome-Spotpear-ESP32-S3-LCD-1.85-voice.yaml). Do NOT re-derive these;
// if bring-up misbehaves, diff against that yaml first.
#define PIN_LCD_CS          21
#define PIN_LCD_SCLK        40             // QSPI PCLK
#define PIN_LCD_D0          46
#define PIN_LCD_D1          45
#define PIN_LCD_D2          42
#define PIN_LCD_D3          41
#define PIN_LCD_RST         -1             // no direct GPIO — reset lives on the PCA9554 (EXIO2), see display.cpp

#define PIN_BACKLIGHT       5              // LEDC PWM — this panel has no brightness command (unlike CO5300)

#define PIN_TP_INT          4
#define PIN_TP_RST          -1             // no direct GPIO — reset lives on the PCA9554 (EXIO0), see touch_cst816.cpp
#define TP_MIRROR_X         false          // UNCALIBRATED: the source yaml only logs raw touch coords for tuning
#define TP_MIRROR_Y         false          //   (`on_touch: ESP_LOGI("cal", "x=%d y=%d ...")`) — verify on real hardware.

#define PIN_I2C_SDA         11
#define PIN_I2C_SCL         10

#define PIN_BOOT_BUTTON     0              // BOOT button (held on boot = captive portal, later)

// PCA9554 8-bit I/O expander: holds LCD_RST (EXIO2) and TP_RST (EXIO0). No other reset lines used.
// UNCONFIRMED ADDRESS: the source yaml's `pca9554:` block doesn't override the address, so this
// is a guess at ESPHome's default. If display/touch reset don't come up, run an I2C scanner —
// PCA9554 parts live at 0x20-0x27, PCA9554A parts (more common on these clones) at 0x38-0x3F.
#define I2C_ADDR_IO_EXPANDER 0x20
#define EXIO_LCD_RST         2
#define EXIO_TP_RST          0

#define I2C_ADDR_TOUCH       0x15          // CST816 default address
#define I2C_ADDR_RTC         0x51          // PCF85063 — same fixed address as the AMOLED board

// Battery: plain resistor-divider + ADC (no PMIC on this board). Values are copied straight
// from the working yaml's `sensor: - platform: adc ... multiply: 3.09` + calibrate_linear curve.
#define PIN_BATTERY_ADC      8
#define BATTERY_ADC_MULTIPLY 3.09f

#if (PIN_LCD_SCLK < 0) || (PIN_I2C_SDA < 0)
#  error "config.h: QSPI/I2C pins are back to placeholders (-1). Restore the real values."
#endif

#else
// Waveshare ESP32-S3-Touch-AMOLED-1.75 (default).
// VERIFIED (ESPHome def, cross-checked against the Waveshare board definition in
// xiaozhi-esp32 and a working Arduino_GFX port for this exact panel):
#define PIN_LCD_CS          12
#define PIN_LCD_RST         39
#define PIN_TP_INT          11
#define PIN_TP_RST          40
#define TP_MIRROR_X         true
#define TP_MIRROR_Y         true

// CONFIRMED — CO5300 QSPI databus (LCD_CS=12, LCD_RST=39 above match too):
#define PIN_LCD_SCLK        38             // QSPI PCLK
#define PIN_LCD_D0          4
#define PIN_LCD_D1          5
#define PIN_LCD_D2          6
#define PIN_LCD_D3          7

// CONFIRMED — shared I2C bus (touch + IMU + RTC + PMIC + audio codec):
#define PIN_I2C_SDA         15
#define PIN_I2C_SCL         14

// CONFIRMED — ES8311 codec over I2S (M4 alert ping). MCLK/DIN/PA included for completeness:
#define PIN_I2S_MCLK        42
#define PIN_I2S_BCLK        9
#define PIN_I2S_LRCLK       45             // a.k.a. WS
#define PIN_I2S_DOUT        8              // ESP32 -> codec (speaker)
#define PIN_I2S_DIN         10             // codec -> ESP32 (mics)
#define PIN_AUDIO_PA        46             // speaker amp enable
#define PIN_BOOT_BUTTON     0              // BOOT button (held on boot = captive portal, later)

// I2C addresses:
#define I2C_ADDR_TOUCH      0x5A           // CST9217 (corrected from vendor driver; was 0x15)
#define I2C_ADDR_IMU        0x6B
#define I2C_ADDR_RTC        0x51
#define I2C_ADDR_PMIC       0x34

// Safety net: should never fire now that pins are filled in. Keeps future edits honest.
#if (PIN_LCD_SCLK < 0) || (PIN_I2C_SDA < 0)
#  error "config.h: QSPI/I2C pins are back to placeholders (-1). Restore the real values."
#endif
#endif
