# Hardware — Waveshare ESP32-S3-Touch-AMOLED-1.75

This firmware also supports a second board (`esp32-s3-lcd185-spotpear` PlatformIO env) — see
the dedicated section near the end of this file. Everything below, up to that section, is
about the original AMOLED-175 board.

## Board
- **MCU**: ESP32-S3R8 (Xtensa LX7 dual-core @240 MHz), 512 KB SRAM, **8 MB PSRAM**, **16 MB flash**.
- **Wireless**: 2.4 GHz WiFi (b/g/n) + Bluetooth 5 (LE), onboard antenna (IPEX option).
- **Display**: 1.75" AMOLED, **466×466**, 16.7M colors, driver **CO5300** over **QSPI**. Brightness set via panel command (no PWM backlight line).
- **Touch**: **CST9217** capacitive, **I2C**. (Some units carry FT3168 — detect/abstract.)
- **IMU**: **QMI8658** 6-axis (accel + gyro), I2C.
- **RTC**: **PCF85063**, I2C (addr 0x51), kept alive by the PMIC.
- **PMIC**: **AXP2101**, I2C (addr 0x34), LiPo charge + rails.
- **Audio**: **ES8311** codec + onboard speaker (MX1.25 header); dual-mic array (ES7210 on the -C variant) with echo cancellation.
- **Storage**: microSD (TF) slot.
- **Buttons**: PWR + BOOT (programmable).
- **Expansion**: 8-pin header = 3×GPIO + 1×UART, plus reserved I2C/IO pads.
- **GPS** (only on the `-G` variant): LC76G + external ceramic antenna.

## Pin map
### Verified (from the board's ESPHome definition)
| Signal            | GPIO | Notes                         |
|-------------------|------|-------------------------------|
| LCD CS            | 12   | CO5300, QSPI                  |
| LCD RST           | 39   | CO5300                        |
| Touch INT         | 11   | CST9217                       |
| Touch RST         | 40   | CST9217                       |
| Touch transform   | —    | mirror_x = true, mirror_y = true |

### To confirm from the official Waveshare Arduino demo (do NOT guess)
| Signal              | GPIO | Where to find it                 |
|---------------------|------|----------------------------------|
| LCD QSPI SCLK       | ?    | demo `01_HelloWorld` (Arduino_GFX_DataBus) |
| LCD QSPI D0..D3     | ?    | demo `01_HelloWorld`             |
| I2C SDA (shared)    | ?    | any LVGL+sensor demo (`03`/`04`) |
| I2C SCL (shared)    | ?    | any LVGL+sensor demo             |
| Speaker / I2S (ES8311) | ? | demo `08_ES8311`                 |

Touch, IMU, RTC, PMIC share one I2C bus. Pull pins from the demos into `src/config.h`; the placeholders there are `-1`.

## I2C addresses (typical)
- CST9217 touch: 0x15 (verify)
- QMI8658 IMU: 0x6B (or 0x6A)
- PCF85063 RTC: 0x51
- AXP2101 PMIC: 0x34

## Reference
Waveshare wiki: https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75
ESPHome device page (pin source): https://devices.esphome.io/devices/waveshare-esp32-s3-touch-amoled-175/

---

# Hardware — Spotpear/clone ESP32-S3-LCD-1.85 (`esp32-s3-lcd185-spotpear` env)

Ported from a WORKING ESPHome build for this exact board
(`ESPHome-Spotpear-ESP32-S3-LCD-1.85-voice.yaml`, user-supplied) — pins and the display init
sequence below all come from that file, not guesswork.

## Board
- **MCU**: ESP32-S3, 16 MB flash, PSRAM (octal, 80 MHz).
- **Display**: 1.85" round TFT, **360×360**, QSPI, driver **ST77916** (Arduino_GFX has shipped
  a driver for this exact panel — including this exact init table — since v1.4.8). No PWM-less
  brightness command: backlight is plain **LEDC PWM on GPIO5**.
- **Touch**: **CST816** capacitive, single-touch, I2C.
- **Reset lines**: LCD reset and touch reset are **not** direct GPIOs — both sit behind a
  **PCA9554** I2C I/O expander (EXIO2 = LCD reset, EXIO0 = touch reset).
- **RTC**: **PCF85063**, I2C, same fixed address (0x51) as the AMOLED board.
- **Battery**: no PMIC — plain resistor-divider into an ADC pin (GPIO8), calibrated in the
  source yaml (`multiply: 3.09` + a `calibrate_linear` curve). Ported into `battery.cpp`.
- **Mic/speaker**: raw I2S in/out, no codec chip (unlike the AMOLED board's ES8311). Not wired
  up in this firmware yet — the radar doesn't use audio, and `audio_begin()`/`imu_begin()`
  already no-op gracefully when their expected chip (ES8311 / QMI8658 — neither present on this
  board) doesn't respond, so nothing needed to change there.

## Pin map (from the working yaml)
| Signal            | GPIO / expander pin | Notes                              |
|-------------------|----------------------|-------------------------------------|
| LCD CS            | 21                   | ST77916, QSPI                       |
| LCD SCLK          | 40                   | QSPI PCLK                           |
| LCD D0..D3        | 46, 45, 42, 41       | QSPI data lines                     |
| LCD RST           | PCA9554 EXIO2        | no direct GPIO                      |
| Backlight         | 5                    | LEDC PWM                            |
| Touch INT         | 4                    |                                      |
| Touch RST         | PCA9554 EXIO0        | no direct GPIO                      |
| I2C SDA / SCL     | 11 / 10              | shared bus: touch, RTC, I/O expander|
| Battery ADC       | 8                    | resistor divider, ×3.09             |
| Boot button       | 0                    |                                      |

## I2C addresses
- CST816 touch: 0x15 (typical default)
- PCF85063 RTC: 0x51
- **PCA9554 I/O expander: UNCONFIRMED.** The source yaml's `pca9554:` block doesn't override
  the address, so `I2C_ADDR_IO_EXPANDER` in `config.h` (currently 0x20) is a guess. If the
  display or touch reset don't come up, run an I2C scanner — plain PCA9554 parts live at
  0x20-0x27, PCA9554A parts (common on these clones) at 0x38-0x3F.

## Known-unverified on real hardware
- The PCA9554 address above.
- `TP_MIRROR_X`/`TP_MIRROR_Y` in `config.h` — the source yaml only logs raw touch coordinates
  for manual calibration (`on_touch: ESP_LOGI("cal", "x=%d y=%d ...")`); it never hardcoded a
  mirror setting. Both default to `false` here — flip whichever axis feels backwards once
  touch is live.
- `RGB565_BLACK`/orientation on first boot — the ST77916 driver's built-in init table is used
  as-is (`ips=true` to reproduce the yaml's `invert_colors: true`); this has not been flashed
  and observed on this specific clone yet.
