# NARA ESP32-S3 Wiring

Konfigurasi aktif ini menggunakan ILI9341/LVGL, OV2640, audio I2S, MCP23017,
dan ADS1115 secara bersamaan. Bus gamepad dipindahkan ke GPIO3/GPIO38 agar
tidak berbenturan dengan jalur kamera SCCB pada GPIO4/GPIO5.

## Peta GPIO

| GPIO | Fungsi |
|---:|---|
| 0 | BOOT, jangan dipakai peripheral |
| 1 | INMP441 WS |
| 2 | INMP441 SCK |
| 3 | Gamepad I2C SDA |
| 4 | OV2640 SIOD |
| 5 | OV2640 SIOC |
| 6 | OV2640 VSYNC |
| 7 | OV2640 HREF |
| 8 | OV2640 D2 |
| 9 | OV2640 D1 |
| 10 | OV2640 D3 |
| 11 | OV2640 D0 |
| 12 | OV2640 D4 |
| 13 | OV2640 PCLK |
| 14 | Tidak dipakai; hindari karena bukan konfigurasi aktif gamepad |
| 15 | OV2640 XCLK |
| 16 | OV2640 D7 |
| 17 | OV2640 D6 |
| 18 | OV2640 D5 |
| 19 | ILI9341 SCK |
| 20 | ILI9341 MOSI |
| 21 | ILI9341 RESET |
| 26-37 | Flash/PSRAM, jangan dipakai |
| 38 | Gamepad I2C SCL |
| 39 | MAX98357 DIN |
| 40 | MAX98357 BCLK |
| 41 | MAX98357 LRC |
| 42 | INMP441 SD |
| 43 | UART TX/programming |
| 44 | UART RX/programming |
| 45 | ILI9341 CS |
| 46 | Input-only/strapping, jangan dipakai |
| 47 | ILI9341 DC |
| 48 | Onboard LED/cadangan |

GPIO22-25 tidak tersedia pada ESP32-S3. GPIO26-37 dipertahankan untuk flash
dan PSRAM pada modul N16R8.

## ILI9341

| ILI9341 | Sambungan |
|---|---|
| VCC | Sesuai spesifikasi modul |
| GND | GND bersama |
| SCK/CLK | GPIO19 |
| MOSI/SDI | GPIO20 |
| CS | GPIO45 |
| DC/RS | GPIO47 |
| RESET | GPIO21 |
| LED/BL | Catu daya backlight, bukan GPIO38 |
| MISO/SDO | Tidak disambungkan |

Backlight harus memiliki pembatas arus sesuai modul. Jika modul tidak memiliki
rangkaian backlight, gunakan resistor atau driver transistor yang sesuai.

## OV2640

| OV2640 | ESP32-S3 |
|---|---:|
| SIOD | GPIO4 |
| SIOC | GPIO5 |
| VSYNC | GPIO6 |
| HREF | GPIO7 |
| D2 | GPIO8 |
| D1 | GPIO9 |
| D3 | GPIO10 |
| D0 | GPIO11 |
| D4 | GPIO12 |
| PCLK | GPIO13 |
| XCLK | GPIO15 |
| D7 | GPIO16 |
| D6 | GPIO17 |
| D5 | GPIO18 |

OV2640 memakai SCCB pada I2C1. Bus gamepad memakai I2C0, dan keduanya memakai
API I2C master baru ESP-IDF sehingga tidak mencampur driver legacy dan baru.

## Audio

### INMP441

| INMP441 | ESP32-S3 |
|---|---:|
| VDD | 3.3V |
| GND | GND |
| WS | GPIO1 |
| SCK | GPIO2 |
| SD | GPIO42 |
| L/R | GND untuk kanal kiri |

### MAX98357

| MAX98357 | ESP32-S3 |
|---|---:|
| VIN | 5V disarankan |
| GND | GND |
| BCLK | GPIO40 |
| LRC | GPIO41 |
| DIN | GPIO39 |
| SPK+/SPK- | Speaker langsung di antara kedua terminal |

## MCP23017

| MCP23017 | Sambungan |
|---|---|
| VDD | 3.3V |
| VSS | GND |
| SDA | GPIO3 |
| SCL | GPIO38 |
| RESET | 3.3V melalui resistor 10k ohm |
| A0/A1/A2 | GND, alamat `0x20` |
| INTA/INTB | Tidak disambungkan; firmware melakukan polling |

Pasang setiap tombol di antara pin MCP23017 dan GND. Firmware mengaktifkan
pull-up, sehingga kondisi ditekan adalah LOW.

| MCP23017 | Tombol |
|---|---|
| GPA0 | D-pad Up |
| GPA1 | D-pad Down |
| GPA2 | D-pad Left |
| GPA3 | D-pad Right |
| GPA4 | A/OK |
| GPA5 | B/Back |
| GPA6 | X/Voice shortcut |
| GPA7 | Y/Setting shortcut |
| GPB0 | L1/Left |
| GPB1 | R1/Right |
| GPB2 | Start/OK |
| GPB3 | Select/Back |
| GPB4 | Home |
| GPB5 | Camera/Voice Vision |
| GPB6 | Left stick press/OK |
| GPB7 | Right stick press/OK |

## ADS1115

| ADS1115 | Sambungan |
|---|---|
| VDD | 3.3V |
| GND | GND |
| SDA | GPIO3 |
| SCL | GPIO38 |
| ADDR | GND, alamat `0x48` |
| ALERT | Tidak disambungkan |
| A0 | Joystick X |
| A1 | Joystick Y |
| A2 | Joystick Click (Button) |
| A3 | Cadangan analog / tidak disambungkan |

Joystick diberi tegangan 3.3V. Pasang pull-up I2C 4.7k ohm dari SDA dan SCL ke 3.3V jika modul
MCP23017/ADS1115 belum menyediakannya.

## Catu Daya

Gunakan sumber 5V 2A minimum; 5V 3A lebih aman ketika Wi-Fi, backlight, kamera,
dan speaker aktif bersamaan. Semua perangkat wajib berbagi GND yang sama.
