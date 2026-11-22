#pragma once

#include <stdbool.h>

// Menginisialisasi LVGL di atas panel ILI9488 yang sudah di-setup oleh
// nara_hardware_init(). Tidak membuat bus SPI baru — memakai handle dari
// nara_display_io(). Panggil sekali setelah nara_hardware_init() berhasil.
// Return true jika berhasil, false jika gagal.
bool nara_lvgl_init(void);

// Merender UI utama NARA (home / daftar mode). Ini placeholder sementara;
// nanti diganti dengan hasil ekspor SquareLine Studio (LVGL).
void nara_lvgl_show_home(void);

// Merender layar quiz: judul unit + soal + 3 opsi A/B/C.
void nara_lvgl_show_quiz(const char *unit, const char *question,
                         const char *opt_a, const char *opt_b, const char *opt_c);

// Merender feedback jawaban (benar/salah) dengan pesan pendek.
void nara_lvgl_show_feedback(bool correct, const char *message);
