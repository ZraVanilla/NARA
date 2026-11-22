# NARA Hardware Log & Wiring Guide

This document serves as the technical reference for the NARA AI Learning Console hardware assembly.

## 1. Core Board
- **MCU**: ESP32-S3 WROOM N16R8 CAM
- **Board Type**: bread-compact-wifi-s3cam

## 2. Pinout Mapping

### A. Display (TFT SPI 4.0 Inch - ILI9488, 480x320)
| Signal | ESP32-S3 Pin | Note |
| :--- | :--- | :--- |
| SCLK | GPIO 19 | SPI3 SCLK |
| MOSI | GPIO 20 | SPI3 MOSI |
| CS | GPIO 45 | Chip Select |
| DC | GPIO 47 | Data/Command |
| RST | GPIO 21 | Reset |
| BL | Power/3.3V | Backlight (Constant ON) |

### B. Gamepad Input (I2C Bus)
| Signal | ESP32-S3 Pin | Note |
| :--- | :--- | :--- |
| SDA | GPIO 3 | Safe from Camera D3 (GPIO 14) |
| SCL | GPIO 38 | |

**I2C Devices:**
- **MCP23017** (Digital Expander): Address `0x20`
- **ADS1115** (Analog Reader): Address `0x48`

### C. Audio System (I2S)
| Signal | ESP32-S3 Pin | Note |
| :--- | :--- | :--- |
| MIC WS | GPIO 1 | INMP441 |
| MIC SCK | GPIO 2 | INMP441 |
| MIC SD | GPIO 42 | INMP441 |
| SPK BCLK | GPIO 40 | MAX98357 |
| SPK LRCLK | GPIO 41 | MAX98357 |
| SPK DOUT | GPIO 39 | MAX98357 |

### D. Camera (OV2640) - PROTECTED ZONE
- **Pins**: GPIO 4 through 18.
- **Warning**: DO NOT use these pins for any other purpose to avoid camera failure.

---

## 3. Button Mapping (MCP23017 — 4 Active Buttons: A/B/X/Y)

| Button | Pin MCP23017 | Function |
| :--- | :--- | :--- |
| **A** | GPA0 | OK / Konfirmasi (Stop rekam saat Voice AI) |
| **B** | GPA1 | Back / Batal |
| **X** | GPA2 | Shortcut Voice AI |
| **Y** | GPA3 | Kembali ke Home |

*(Pin `GPA4–GPA7` dan `GPB0–GPB7` tidak dipakai / cadangan, pull-up internal aktif.)*

## 4. Joystick Mapping (ADS1115 — Navigasi Arah)
- **Channel AIN0**: X-Axis (`LEFT` / `RIGHT`)
- **Channel AIN1**: Y-Axis (`UP` / `DOWN`)

---

## 5. Critical Assembly Notes
1. **Voltage**: All I2C and SPI devices must be powered by **3.3V**.
2. **I2C Pull-ups**: Ensure 4.7k $\Omega$ pull-up resistors are present on SDA (GPIO 3) and SCL (GPIO 38) if not provided by the modules.
3. **PSRAM Stability**: No GIF animations are used to ensure maximum stability for audio streaming and display rendering.
