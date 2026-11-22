#pragma once

#include <stdbool.h>

/* NARA UI bridge: menghidupkan LVGL pada panel ILI9488 dan membuat screen
 * dari ui.c. Panggil setelah nara_hardware_init() berhasil. */
void nara_ui_start(void);

/* true jika LVGL UI sudah aktif (layar tidak boleh ditimpa nara_display_*). */
bool nara_ui_active(void);

/* Helper lock/unlock agar pemanggil tidak perlu include esp_lvgl_port. */
bool nara_ui_lock(void);
void nara_ui_unlock(void);

/* Kembali ke Home dari mana pun. */
void nara_ui_show_home(void);

/* Pairing: tampilkan kode dan status koneksi di screen SETTING. */
void nara_ui_set_pairing_code(const char *code);
void nara_ui_set_pairing_status(const char *wifi, const char *mqtt);

/* Wi-Fi setup & connecting screen (480x320). */
void nara_ui_show_wifi_connecting(const char *ssid, const char *status_text);
void nara_ui_show_wifi_provisioning(const char *ap_ssid, const char *ip_addr);
void nara_ui_show_pairing(void);
