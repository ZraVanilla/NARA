#pragma once

// Change these values to match the wiring of your ESP32-S3 carrier board.
// Broker: HiveMQ di Docker laptop, diekspos via ngrok TCP tunnel
// (tcp://0.tcp.ap.ngrok.io:14555 -> localhost:1883). HiveMQ4 default
// anonymous (tanpa auth). URL ngrok berubah tiap restart ngrok.
#define NARA_WIFI_SSID       "CHANGE_ME"
#define NARA_WIFI_PASSWORD   "CHANGE_ME"
#define NARA_MQTT_URI        "mqtt://0.tcp.ap.ngrok.io:14555"
#define NARA_MQTT_USERNAME   ""
#define NARA_MQTT_PASSWORD   ""
#define NARA_DEVICE_ID       "NARA-000001"
#define NARA_FIRMWARE_VERSION "0.1.0"

// REST API server NARA (voice round-trip). URL ngrok berubah tiap restart
// ngrok -> sinkronkan dengan PUBLIC_API_URL di .env server.
#define NARA_API_URL         "https://baa4-113-212-123-106.ngrok-free.app"

// Pinout for the bread-compact-wifi-s3cam board. This matches the board
// definition in the local Xiaozhi reference project.
#define NARA_BUTTON_MODE     48  // GPIO48 is the onboard LED in Xiaozhi; unused as LED here.
#define NARA_BUTTON_ACTION   0   // BOOT/strapping pin: do not hold during reset unless flashing.
#define NARA_BUTTON_BACK     3   // Strapping-sensitive pin; keep HIGH during reset.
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
#define NARA_LCD_BACKLIGHT   38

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
