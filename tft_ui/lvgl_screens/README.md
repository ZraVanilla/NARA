# NARA TFT UI - LVGL 9.5

Paket ini adalah implementasi objek UI untuk TFT ILI9488 480x320 landscape. Desain mengikuti `tft.md`: tidak ada sidebar, tidak ada touchscreen, tidak ada scroll layar, dan fokus tombol fisik selalu memakai border pink tebal.

## Struktur Screen

### Splash

```text
+--------------------------------------+
|                                      |
|              [ </> ]                 |
|                NARA                  |
|       Belajar AI untuk Semua         |
|                (o)                   |
+--------------------------------------+
```

### Home

```text
+--------------------------------------+
| NARA                         * WiFi   |
| [ BELAJAR   ] [ LATIHAN   ]          |
| [ buku/icon ] [ quiz/icon ]          |
| [ VOICE     ] [ SETTING   ]          |
| [ mic/icon  ] [ gear/icon ]          |
+--------------------------------------+
```

### Belajar

```text
+--------------------------------------+
| < BELAJAR                  OK:kembali|
| +----------------------------------+ |
| | JUDUL MATERI                     | |
| | Ringkasan materi yang di-wrap    | |
| | <html> <body>                    | |
| +----------------------------------+ |
| <    [==== progress ====]  2/5   >  |
+--------------------------------------+
```

### Latihan

```text
+--------------------------------------+
| < LATIHAN                    Soal 1/10|
| Pertanyaan dibungkus maksimal 2 baris|
| [ A. opsi ]       [ B. opsi ]        |
| [ C. opsi ]       [ D. opsi ]        |
| Fokus: border pink 3px                |
+--------------------------------------+
```

### Hasil Latihan

```text
+--------------------------------------+
|                 *                    |
|              SELESAI!                |
|              Skor kamu               |
|                8 / 10                |
|      [ ULANGI ]   [ SELESAI ]        |
+--------------------------------------+
```

### Voice

```text
+--------------------------------------+
| < VOICE                  KIRI:kembali|
|                ( MIC )               |
|          Tekan OK untuk bicara       |
|             | || ||| |               |
|       OK bicara | KIRI kembali       |
+--------------------------------------+
```

Saat jawaban tersedia, area waveform diganti kartu percakapan ringkas.

### Pairing

```text
+--------------------------------------+
| < SETTING                KIRI:kembali|
| +----------------------------------+ |
| |           PAIR DEVICE            | |
| |            482 731               | |
| | * WiFi Connected * MQTT Connected| |
| +----------------------------------+ |
|          [ REFRESH PAIRING ]         |
+--------------------------------------+
```

## Font

- Body, metadata, opsi, dan status: `LV_FONT_DEFAULT` / Montserrat 14.
- Header dan status penting: `lv_font_montserrat_20` bila aktif.
- Judul hasil dan ikon besar: `lv_font_montserrat_28` bila aktif.
- Logo, skor, dan kode pairing: `lv_font_montserrat_40` bila aktif.
- Source otomatis fallback ke font yang lebih kecil jika font 20/28/40 belum diaktifkan.

Untuk hasil visual optimal, tambahkan ke `sdkconfig.defaults` firmware:

```text
CONFIG_LV_FONT_MONTSERRAT_14=y
CONFIG_LV_FONT_MONTSERRAT_20=y
CONFIG_LV_FONT_MONTSERRAT_28=y
CONFIG_LV_FONT_MONTSERRAT_40=y
```

## Integrasi Firmware

Firmware NARA saat ini sudah memakai LVGL 9.5.0 melalui `esp_lvgl_port` 2.9.0. `ui.c` hanya membuat objek LVGL dan tidak menginisialisasi panel atau port.

1. Salin `ui.c` dan `ui.h` ke `nara-esp32/main` atau tambahkan folder ini sebagai component ESP-IDF.
2. Tambahkan `ui.c` ke `SRCS` di `main/CMakeLists.txt`.
3. Panggil `ui_init()` setelah `nara_lvgl_init()` berhasil.
4. Panggil semua API UI saat memegang lock `esp_lvgl_port`.
5. Hubungkan debounce tombol KIRI/OK/KANAN ke tiga fungsi `ui_handle_key_*`.
6. Override callback weak di `main.c` untuk mengambil materi, memeriksa jawaban, dan memulai audio.

Contoh minimal:

```c
#include "esp_lvgl_port.h"
#include "ui.h"

static void create_nara_ui(void)
{
    if (lvgl_port_lock(0)) {
        ui_init();
        lvgl_port_unlock();
    }
}

void on_mode_selected(int mode)
{
    // Muat data mode secara asynchronous; jangan block task LVGL.
}

void on_latihan_answer(int option_index)
{
    bool correct = option_index == expected_answer;
    ui_latihan_show_feedback(correct);
}
```

## Catatan NARA Aktual

- `nara-esp32/main/lvgl_ui.c` saat ini membersihkan `lv_screen_active()` setiap render. Jangan memakai pola tersebut bersama paket ini karena semua screen sengaja dibuat sekali.
- Pilih salah satu: ganti API placeholder lama dengan paket ini, atau jadikan paket ini backend baru untuk wrapper `nara_lvgl_*`.
- Driver ILI9341 dan `lvgl_port_add_disp()` tetap berada di `nara_lvgl_init()` existing.
- Pin firmware existing bernama `NARA_BUTTON_MODE`, `NARA_BUTTON_ACTION`, dan `NARA_BUTTON_BACK`. Mapping yang disarankan: BACK -> KIRI, ACTION -> OK, MODE -> KANAN. Verifikasi GPIO fisik sebelum flash karena GPIO0 dan GPIO3 sensitif saat boot.
- Callback UI harus cepat. Operasi HTTP, MQTT, audio, dan kamera dijalankan di task lain, lalu hasilnya dikirim kembali melalui setter UI di dalam lock.
- Teks panjang pada Belajar di-wrap dalam area tetap. Aplikasi sebaiknya membagi materi menjadi halaman pendek karena `tft.md` melarang scroll layar.
