#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NARA_MAX_WIFI_PROFILES 5

typedef struct {
    char ssid[33];
    char password[65];
} nara_wifi_profile_t;

/**
 * @brief Inisialisasi modul Wi-Fi Manager dan migrasi profil lama jika ada.
 */
void wifi_manager_init(void);

/**
 * @brief Memuat seluruh daftar profil Wi-Fi yang tersimpan di NVS.
 * @param out_profiles Buffer array untuk menyimpan profil
 * @param max_profiles Ukuran maksimum array
 * @return Jumlah profil yang berhasil dimuat
 */
int wifi_manager_load_profiles(nara_wifi_profile_t *out_profiles, int max_profiles);

/**
 * @brief Menyimpan atau memperbarui profil Wi-Fi ke NVS.
 * Profil terbaru akan diletakkan di indeks teratas (MRU).
 * @param ssid Nama SSID Wi-Fi
 * @param password Password Wi-Fi
 * @return true jika berhasil
 */
bool wifi_manager_save_profile(const char *ssid, const char *password);

/**
 * @brief Menghapus profil Wi-Fi dari NVS berdasarkan SSID.
 * @param ssid Nama SSID yang ingin dihapus
 * @return true jika berhasil dihapus
 */
bool wifi_manager_delete_profile(const char *ssid);

/**
 * @brief Menghapus seluruh profil Wi-Fi yang tersimpan.
 */
void wifi_manager_clear_all_profiles(void);

/**
 * @brief Memindai Wi-Fi sekitar dan memilih profil tersimpan yang sinyalnya paling kuat.
 * @param out_profile Output profil terbaik yang dipilih
 * @return true jika ada profil yang cocok dan siap dikoneksikan
 */
bool wifi_manager_select_best_profile(nara_wifi_profile_t *out_profile);

#ifdef __cplusplus
}
#endif
