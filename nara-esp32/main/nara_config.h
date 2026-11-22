#pragma once

// Change these values to match the wiring of your ESP32-S3 carrier board.
// Default mengarah ke server NARA di LAN (zra@zra: 192.168.1.7).
// Untuk akses internet publik (jika TLS cert bundle aktif): https://api.nara.my.id
#define NARA_WIFI_SSID       "CHANGE_ME"
#define NARA_WIFI_PASSWORD   "CHANGE_ME"
#define NARA_MQTT_URI        "mqtt://192.168.1.7:1883"
#define NARA_MQTT_USERNAME   ""
#define NARA_MQTT_PASSWORD   ""
#define NARA_DEVICE_ID       "NARA-001"
#define NARA_FIRMWARE_VERSION "0.1.0"

// REST API server NARA (voice round-trip, materials, practice, TTS).
#define NARA_API_URL         "http://192.168.1.7:8000"
#define NARA_DEVICE_TOKEN    "replace-with-device-token"

// Pinout for the bread-compact-wifi-s3cam board. The active display is the
// ILI9488 (4.0" 480x320) driven by LVGL; there is no TJC display in this configuration.
#define NARA_I2S_MIC_WS      1
#define NARA_I2S_MIC_SCK     2
#define NARA_I2S_MIC_SD      42
#define NARA_I2S_SPK_BCLK    40
#define NARA_I2S_SPK_LRCLK   41
#define NARA_I2S_SPK_DOUT    39
#define NARA_LCD_SCLK        19  // Also USB D- on ESP32-S3; occupied by this board design.
#define NARA_LCD_MOSI        20  // Also USB D+ on ESP32-S3; occupied by this board design.
#define NARA_LCD_CS          45
#define NARA_LCD_DC          47
#define NARA_LCD_RST         21
#define NARA_LCD_BACKLIGHT   -1  // Backlight wired to power; GPIO38 is gamepad I2C SCL.

// Camera pins used by bread-compact-wifi-s3cam / OV2640.
#define NARA_CAMERA_D0       11
#define NARA_CAMERA_D1       9
#define NARA_CAMERA_D2       8
#define NARA_CAMERA_D3       10
#define NARA_CAMERA_D4       12
#define NARA_CAMERA_D5       18
#define NARA_CAMERA_D6       17
#define NARA_CAMERA_D7       16
#define NARA_CAMERA_XCLK     15
#define NARA_CAMERA_PCLK     13
#define NARA_CAMERA_VSYNC    6
#define NARA_CAMERA_HREF     7
#define NARA_CAMERA_SIOC     5
#define NARA_CAMERA_SIOD     4

// ---- Gamepad input ----
// MCP23017 and ADS1115 share I2C0. Camera SCCB uses I2C1 on GPIO4/5.
#define NARA_INPUT_ENABLE        1
#define NARA_INPUT_I2C_SDA       3   // Changed from 14 to avoid camera collision (D3)
#define NARA_INPUT_I2C_SCL       38
#define NARA_GAMEPAD_MCP23017_ADDR 0x20
#define NARA_JOYSTICK_ADS1115_ADDR 0x48
#define NARA_JOYSTICK_DEADZONE   2500 // ADS1115 codes; center is calibrated at boot.
#define NARA_JOYSTICK_X_INVERT   0
#define NARA_JOYSTICK_Y_INVERT   0
