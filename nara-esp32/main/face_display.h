#pragma once

#include <stdbool.h>

/* Inisialisasi task render wajah (GIF). Memuat GIF sesuai mode dari SPIFFS. */
void nara_face_start(void);

/* Tampilkan wajah GIF aktif; status_text ditampilkan di bawah wajah. */
void nara_face_show(const char *status_text);

/* Sembunyikan wajah (fallback ke layar status biasa). */
void nara_face_hide(void);

/* Paksa reload GIF untuk mode saat ini (dipanggil saat mode berubah). */
void nara_face_request_mode(int mode);
