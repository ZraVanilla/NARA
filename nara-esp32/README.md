# NARA ESP32-S3 Firmware

Firmware ESP-IDF minimal untuk board `bread-compact-wifi-s3cam` (ESP32-S3
WROOM N16R8 CAM). Saat pertama kali hidup, perangkat
membuat hotspot `NARA` dan menampilkan alamat web provisioning di serial
monitor. Setelah HP/PC tersambung ke hotspot tersebut, buka:

```text
http://192.168.4.1
```

Pilih Wi-Fi dari daftar hasil scan, masukkan password, lalu tekan **Simpan dan
Hubungkan**. Kredensial disimpan di NVS dan ESP32-S3 restart otomatis. Jika
Wi-Fi gagal tersambung saat boot, perangkat kembali membuat hotspot ini.

Sebelum flash, edit `main/nara_config.h`:

- URI MQTT broker dan token device
- `NARA_DEVICE_ID`
- Pin GPIO sudah mengikuti konfigurasi board `bread-compact-wifi-s3cam`.

Pin yang dipakai:

- ILI9341 SPI: SCLK 19, MOSI 20, CS 45, DC 47, RST 21; backlight ke catu daya
- INMP441: WS 1, SCK 2, SD 42
- MAX98357: BCLK 40, LRC 41, DIN 39
- OV2640 camera: GPIO 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18
- MCP23017 + ADS1115: SDA 3, SCL 38

GPIO19 dan GPIO20 memang dipakai board ini untuk jalur USB D-/D+. Karena itu
USB native/JTAG tidak tersedia untuk firmware NARA ketika LCD/camera aktif.
GPIO0, GPIO45, dan GPIO46 sensitif saat reset. GPIO43/GPIO44 tetap
disediakan untuk UART programming, dan GPIO48 tetap menjadi LED bawaan.

Build dan flash dari ESP-IDF PowerShell:

```text
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

Firmware ini mengaktifkan provisioning Wi-Fi, koneksi MQTT, status retained
pada `nara/device/{id}/status`, subscribe command, UI LVGL pada ILI9341,
audio I2S, serta capture OV2640 untuk alur Voice/Vision.

Input handheld memakai MCP23017 untuk tombol taktil digital dan ADS1115 untuk 1 joystick
analog presisi (X, Y, Click). Keduanya berbagi I2C pada GPIO3/GPIO38. Tombol B dan Select kembali
ke Home, sedangkan tombol Home selalu membuka Home. Lihat `WIRING.md` untuk
peta GPIO lengkap dan wiring yang tidak bertabrakan.

## Alur LVGL

UI memakai delapan root screen yang dibuat sekali dan sub-state ringan agar
tetap aman pada ESP32-S3. Pool object LVGL dinaikkan menjadi 128 KB.

- Splash dua detik, lalu Home atau provisioning jika Wi-Fi belum tersedia.
- Home menampilkan Belajar, Latihan, Voice, Coding, serta status Wi-Fi/MQTT.
- Belajar memiliki katalog sampai 20 materi, loading/error, reader berhalaman,
  dan Back bertingkat dari reader ke katalog lalu Home.
- Latihan dan Coding memiliki loading, pilihan dinamis, feedback, skor persen,
  pesan adaptif, ulangi, review jawaban salah, dan kembali Home.
- Voice memiliki selector Voice/Vision. Voice hanya merekam audio; Vision
  merekam audio lalu mengambil JPEG OV2640 sebelum memanggil model multimodal.
- Setting menampilkan pairing, status koneksi, aksi sync/reconnect, dan About.
- X membuka Voice, tombol Camera membuka Vision, Y membuka Setting, dan Home
  selalu kembali ke dashboard saat tidak ada operasi jaringan yang aktif.
