# Panduan Simulasi Konsol NARA ESP32-S3 di Wokwi

Dokumen ini memandu Anda untuk menjalankan simulasi lengkap konsol **NARA Handheld IoT ESP32-S3** secara virtual menggunakan **Wokwi Simulator** tanpa memerlukan board fisik.

---

## 🎮 Komponen yang Disimulasikan

1. **Microcontroller**: ESP32-S3 WROOM 16MB Flash (`board-esp32-s3-devkitc-1`)
2. **Display**: Layar TFT LCD SPI ILI9341 320x240 (`wokwi-ili9341`)
3. **Gamepad Digital**: Microchip MCP23017 16-bit I/O Expander (`mcp23017.chip.c`) dengan 13 Tombol Taktil:
   - **D-Pad**: `UP`, `DOWN`, `LEFT`, `RIGHT`
   - **Tombol Action**: `A` (OK/Hijau), `B` (Kembali/Merah), `X` (Voice AI/Biru), `Y` (Pengaturan/Kuning)
   - **Shoulder**: `L1`, `R1`
   - **Navigasi Sistem**: `SELECT`, `START`, `HOME`, `CAMERA` (Vision AI)
4. **Gamepad Analog**: ADS1115 ADC 16-bit (`wokwi-ads1115`) + Dual-axis Analog Joystick (`wokwi-analog-joystick`)
   - Channel A0: Sumbu X
   - Channel A1: Sumbu Y
   - Channel A2: Klik Joystick (Stick Button)

---

## 🚀 Cara Menjalankan Simulasi

### Opsi 1: Menjalankan di Wokwi Web (Rekomendasi - Tanpa Install Tambahan)

1. Buka browser dan kunjungi template ESP32-S3 di Wokwi:  
   👉 **[https://wokwi.com/projects/new/esp32-s3](https://wokwi.com/projects/new/esp32-s3)**
2. Buka tab **`diagram.json`** di Wokwi web:
   - Hapus isinya, lalu salin seluruh isi file [`diagram.json`](file:///home/zra/Desktop/NARA/nara-esp32/diagram.json).
3. Tambahkan Custom Chip MCP23017:
   - Di panel file Wokwi sebelah kiri, klik tombol **"+" (New File)**.
   - Buat file bernama `mcp23017.chip.json` dan salin isinya dari [`mcp23017.chip.json`](file:///home/zra/Desktop/NARA/nara-esp32/mcp23017.chip.json).
   - Buat file bernama `mcp23017.chip.c` dan salin isinya dari [`mcp23017.chip.c`](file:///home/zra/Desktop/NARA/nara-esp32/mcp23017.chip.c).
4. Muat Firmware Binary:
   - Klik di area editor Wokwi, tekan tombol **F1** (atau `Ctrl+Shift+P`).
   - Ketik dan pilih: **"Upload Firmware and Start Simulation..."**
   - Pilih file firmware yang sudah digabungkan:  
     📂 **[`nara-esp32/build/nara-esp32-merged.bin`](file:///home/zra/Desktop/NARA/nara-esp32/build/nara-esp32-merged.bin)**  
     *(Atau pilih file `build/nara-esp32.elf`)*
5. **Simulasi Aktif**:
   - Layar TFT ILI9341 akan menyala menampilkan UI LVGL NARA!
   - Gunakan tombol D-pad dan joystick analog di layar untuk bernavigasi.

---

### Opsi 2: Menjalankan di VS Code (Wokwi Extension)

1. Pasang ekstensi **Wokwi Simulator** di VS Code:
   ```bash
   code --install-extension wokwi.wokwi-vscode
   ```
2. Buka workspace di folder `nara-esp32`.
3. Buka file [`diagram.json`](file:///home/zra/Desktop/NARA/nara-esp32/diagram.json).
4. Tekan tombol **Play / Start Simulation** pada panel preview diagram.
5. Konfigurasi [`wokwi.toml`](file:///home/zra/Desktop/NARA/nara-esp32/wokwi.toml) akan otomatis menjalankan file ELF & Flash Image `nara-esp32-merged.bin`.

---

## 🔄 Memperbarui Firmware Gabungan (Rebuild Image)

Jika Anda melakukan kompilasi ulang kode ESP-IDF, jalankan skrip penggabung berikut untuk memperbarui binary flash:

```bash
python3 merge_firmware.py
```

Skrip ini otomatis menggabungkan `bootloader.bin`, `partition-table.bin`, `nara-esp32.bin`, dan `storage.bin` (SPIFFS assets) menjadi satu berkas `nara-esp32-merged.bin` siap simulasi.
