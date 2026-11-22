# Catatan Perubahan Konfigurasi NARA

Tanggal audit: 30 September 2026

## Perbaikan yang dilakukan

### Firmware ESP32

- Menghapus inisialisasi I2C legacy dari `main/hardware.c`.
- Menjadikan `main/gamepad.c` satu-satunya pemilik bus I2C0.
- Menyamakan gamepad ke SDA GPIO3 dan SCL GPIO38.
- Menghapus pembacaan input lama yang tidak mendukung seluruh tombol dan channel
  ADS1115.
- Menghapus pemanggilan I2C yang keliru dari jalur audio speaker.
- Status MQTT tidak lagi dipublish sebagai retained message. Token device tidak
  tertinggal di broker setelah device offline.
- Token device tetap dikirim pada event device untuk validasi server; broker
  production tetap harus memakai autentikasi.

### Server dan deployment

- Default broker disamakan ke HiveMQ.
- Image HiveMQ di-pin ke `hivemq/hivemq4:4.32.0`.
- `MQTT_WS_PORT` diset `0` karena port 8080 pada Compose adalah Control Center,
  bukan endpoint MQTT WebSocket yang dikonfigurasi.
- URL PostgreSQL disamakan dengan service Compose `postgres`.
- Default website lokal disamakan ke port `5500`.
- Validasi token device ditambahkan pada event MQTT status, response, sensor, dan
  voice.
- Mode production menolak device MQTT jika token map tidak dikonfigurasi.
- Sandbox Coding Lab diberi batas CPU, memory, ukuran file, dan jumlah proses.
- Konfigurasi Mosquitto lama dihapus karena deployment aktif memakai HiveMQ.

### Client dan dokumentasi

- Website, Flutter, Expo, VS Code, dan dokumentasinya disamakan ke endpoint
  publik aktif saat audit.
- WebSocket publik memakai `wss://`; endpoint lokal tetap memakai `ws://`.
- Referensi broker Mosquitto yang masih aktif di instruksi server diganti ke
  HiveMQ.

## Hal yang sengaja tidak dihapus

- Backup, materi, dan proyek TJC/TFT lama tetap dipertahankan karena masih
  diperlukan sebagai arsip atau referensi.
- Nilai secret tidak disalin ke file dokumentasi.
- Token device pada firmware tetap berupa placeholder dan harus diisi saat
  provisioning/flash. Nilai yang sama wajib dimasukkan ke `DEVICE_AUTH_TOKENS`
  pada `.env` server.

## Tindakan operasional sebelum deploy

1. Isi token device nyata pada konfigurasi firmware dan `.env` server tanpa
   commit nilainya.
2. Ganti URL ngrok pada semua client jika tunnel berubah.
3. Aktifkan autentikasi broker HiveMQ sebelum membuka broker di luar LAN.
4. Jangan mengaktifkan `CODING_LAB_EXECUTION_ENABLED` pada host produksi tanpa
   sandbox container/VM yang benar-benar terisolasi.
