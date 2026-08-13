# NARA ESP32-S3 Firmware

Firmware ESP-IDF minimal untuk board `bread-compact-wifi-s3cam` (ESP32-S3
WROOM N16R8 CAM). Saat pertama kali hidup, perangkat
membuat hotspot `NARA-WIFI` dan menampilkan alamat web provisioning di serial
monitor. Setelah HP/PC tersambung ke hotspot tersebut, buka:

```text
http://192.168.4.1
```

Pilih Wi-Fi dari daftar hasil scan, masukkan password, lalu tekan **Simpan dan
Hubungkan**. Kredensial disimpan di NVS dan ESP32-S3 restart otomatis. Jika
Wi-Fi gagal tersambung saat boot, perangkat kembali membuat hotspot ini.

Sebelum flash, edit `main/nara_config.h`:

- URI MQTT publik dan kredensial broker
- `NARA_DEVICE_ID`
- Pin GPIO sudah mengikuti konfigurasi board `bread-compact-wifi-s3cam`.

Pin yang dipakai:

- ILI9341/ST7789 SPI: SCLK 19, MOSI 20, CS 45, DC 47, RST 21, backlight 38
- INMP441: WS 1, SCK 2, SD 42
- MAX98357: BCLK 40, LRC 41, DIN 39
- OV2640 camera: GPIO 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18

GPIO19 dan GPIO20 memang dipakai board ini untuk jalur USB D-/D+. Karena itu
USB native/JTAG tidak tersedia untuk firmware NARA ketika LCD/camera aktif.
GPIO0 dan GPIO3 adalah pin sensitif saat reset; jangan menahan Button 2 atau
Button 3 ketika menyalakan perangkat. GPIO48 adalah LED bawaan pada referensi
Xiaozhi, tetapi digunakan sebagai Button 1 sesuai wiring NARA.

Build dan flash dari ESP-IDF PowerShell:

```text
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

Firmware ini mengaktifkan provisioning Wi-Fi, koneksi MQTT, status retained
pada `nara/device/{id}/status`, subscribe command, dan Button 1 untuk
mengganti empat mode. Driver dasar LCD dan I2S audio sudah diaktifkan.
Camera OV2640, audio streaming, dan alur rekam suara ke server masih menjadi
tahap berikutnya. Pinout board sudah dikonfirmasi dari konfigurasi referensi,
tetapi driver periferal tetap perlu diuji pada hardware nyata.
