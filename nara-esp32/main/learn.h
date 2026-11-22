#pragma once

#include <stdbool.h>

/* Dipanggil dari app_main saat boot. */
void nara_learn_init(void);

/* Handler tombol dari buttons_task (dipanggil di semua mode).
 * button: 0=MODE, 1=ACTION, 2=BACK. long = true bila ditekan > ~800ms.
 * Mengembalikan true bila event ditangani (mode belajar/latihan). */
bool nara_learn_button(int button, bool long_press);

/* Saat mode berubah ke belajar/latihan, mulai ulang state. */
void nara_learn_enter_mode(int mode);

/* API baru untuk UI LVGL (dipanggil dari weak callback ui.c di main.c). */
void nara_learn_ui_belajar(void);              /* masuk BELAJAR: muat katalog */
void nara_learn_ui_belajar_open(int material_index); /* buka materi terpilih */
void nara_learn_ui_belajar_page(int delta);    /* ganti halaman materi (±1) */
void nara_learn_ui_latihan(void);              /* masuk LATIHAN: muat soal */
void nara_learn_ui_latihan_answer(int option_index); /* kirim jawaban / lanjut soal */
void nara_learn_ui_latihan_retry(void);        /* ulangi latihan dari awal */
void nara_learn_ui_coding(void);               /* masuk CODING: muat tantangan coding */
void nara_learn_ui_coding_run(const char *code);     /* jalankan kode hasil susunan di server */
void nara_learn_ui_coding_next(void);                /* lanjut ke tantangan berikutnya / hasil */
void nara_learn_ui_coding_retry(void);         /* ulangi coding dari awal */
bool nara_learn_ui_result_review(bool coding, int delta); /* render pembahasan salah */
