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