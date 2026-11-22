#include "wifi_manager.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include <string.h>

static const char *TAG = "wifi_mgr";

#define WIFI_STORE_MAGIC 0x4E415241 // "NARA"
#define NVS_NAMESPACE "nara"
#define NVS_KEY_PROFILES "wifi_list"

typedef struct {
    uint32_t magic;
    uint32_t count;
    nara_wifi_profile_t profiles[NARA_MAX_WIFI_PROFILES];
} wifi_store_t;

static bool read_store(wifi_store_t *store) {
    memset(store, 0, sizeof(wifi_store_t));
    nvs_handle_t nvs;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs) != ESP_OK) {
        return false;
    }

    size_t required_size = sizeof(wifi_store_t);
    esp_err_t err = nvs_get_blob(nvs, NVS_KEY_PROFILES, store, &required_size);
    nvs_close(nvs);

    if (err == ESP_OK && store->magic == WIFI_STORE_MAGIC && store->count <= NARA_MAX_WIFI_PROFILES) {
        return true;
    }
    return false;
}

static bool write_store(const wifi_store_t *store) {
    nvs_handle_t nvs;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs) != ESP_OK) {
        ESP_LOGE(TAG, "Gagal membuka NVS untuk menulis profil Wi-Fi");
        return false;
    }

    esp_err_t err = nvs_set_blob(nvs, NVS_KEY_PROFILES, store, sizeof(wifi_store_t));
    if (err == ESP_OK && store->count > 0) {
        // Simpan juga ke key legacy wifi_ssid & wifi_pass untuk kompatibilitas penuh
        nvs_set_str(nvs, "wifi_ssid", store->profiles[0].ssid);
        nvs_set_str(nvs, "wifi_pass", store->profiles[0].password);
    }
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    return err == ESP_OK;
}

void wifi_manager_init(void) {
    wifi_store_t store;
    if (read_store(&store)) {
        ESP_LOGI(TAG, "Wi-Fi Manager dimuat: %u profil tersimpan", (unsigned)store.count);
        for (uint32_t i = 0; i < store.count; i++) {
            ESP_LOGI(TAG, "  [%u] SSID: '%s'", (unsigned)i + 1, store.profiles[i].ssid);
        }
        return;
    }

    // Cek apakah ada konfigurasi legacy wifi_ssid
    nvs_handle_t nvs;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs) == ESP_OK) {
        char legacy_ssid[33] = {0};
        char legacy_pass[65] = {0};
        size_t s_len = sizeof(legacy_ssid);
        size_t p_len = sizeof(legacy_pass);
        esp_err_t s_err = nvs_get_str(nvs, "wifi_ssid", legacy_ssid, &s_len);
        esp_err_t p_err = nvs_get_str(nvs, "wifi_pass", legacy_pass, &p_len);
        nvs_close(nvs);

        if (s_err == ESP_OK && legacy_ssid[0] != '\0') {
            ESP_LOGI(TAG, "Migrasi profil Wi-Fi legacy: '%s' ke multi-profile", legacy_ssid);
            wifi_manager_save_profile(legacy_ssid, p_err == ESP_OK ? legacy_pass : "");
            return;
        }
    }

    ESP_LOGI(TAG, "Belum ada profil Wi-Fi yang tersimpan di NVS");
}

int wifi_manager_load_profiles(nara_wifi_profile_t *out_profiles, int max_profiles) {
    if (!out_profiles || max_profiles <= 0) return 0;

    wifi_store_t store;
    if (!read_store(&store)) {
        return 0;
    }

    int to_copy = (store.count < (uint32_t)max_profiles) ? (int)store.count : max_profiles;
    for (int i = 0; i < to_copy; i++) {
        out_profiles[i] = store.profiles[i];
    }
    return to_copy;
}

bool wifi_manager_save_profile(const char *ssid, const char *password) {
    if (!ssid || ssid[0] == '\0') return false;

    wifi_store_t store;
    if (!read_store(&store)) {
        store.magic = WIFI_STORE_MAGIC;
        store.count = 0;
    }

    // Cek apakah SSID sudah ada sebelumnya
    int existing_idx = -1;
    for (uint32_t i = 0; i < store.count; i++) {
        if (strcmp(store.profiles[i].ssid, ssid) == 0) {
            existing_idx = (int)i;
            break;
        }
    }

    nara_wifi_profile_t new_profile;
    memset(&new_profile, 0, sizeof(new_profile));
    strlcpy(new_profile.ssid, ssid, sizeof(new_profile.ssid));
    if (password) {
        strlcpy(new_profile.password, password, sizeof(new_profile.password));
    }

    if (existing_idx >= 0) {
        // Geser ke depan (MRU)
        for (int i = existing_idx; i > 0; i--) {
            store.profiles[i] = store.profiles[i - 1];
        }
        store.profiles[0] = new_profile;
    } else {
        // Geser semua elemen ke kanan
        int max_items = NARA_MAX_WIFI_PROFILES;
        int current = (int)store.count;
        if (current >= max_items) {
            current = max_items - 1; // buang yang paling lama
        }
        for (int i = current; i > 0; i--) {
            store.profiles[i] = store.profiles[i - 1];
        }
        store.profiles[0] = new_profile;
        if (store.count < NARA_MAX_WIFI_PROFILES) {
            store.count++;
        }
    }

    store.magic = WIFI_STORE_MAGIC;
    ESP_LOGI(TAG, "Menyimpan profil Wi-Fi '%s' (total profil: %u)", ssid, (unsigned)store.count);
    return write_store(&store);
}

bool wifi_manager_delete_profile(const char *ssid) {
    if (!ssid || ssid[0] == '\0') return false;

    wifi_store_t store;
    if (!read_store(&store) || store.count == 0) {
        return false;
    }

    int found_idx = -1;
    for (uint32_t i = 0; i < store.count; i++) {
        if (strcmp(store.profiles[i].ssid, ssid) == 0) {
            found_idx = (int)i;
            break;
        }
    }

    if (found_idx < 0) return false;

    for (uint32_t i = (uint32_t)found_idx; i < store.count - 1; i++) {
        store.profiles[i] = store.profiles[i + 1];
    }
    memset(&store.profiles[store.count - 1], 0, sizeof(nara_wifi_profile_t));
    store.count--;

    ESP_LOGI(TAG, "Profil Wi-Fi '%s' dihapus (sisa: %u)", ssid, (unsigned)store.count);
    return write_store(&store);
}

void wifi_manager_clear_all_profiles(void) {
    wifi_store_t store;
    memset(&store, 0, sizeof(store));
    store.magic = WIFI_STORE_MAGIC;
    store.count = 0;
    write_store(&store);
    ESP_LOGI(TAG, "Semua profil Wi-Fi telah dibersihkan");
}

bool wifi_manager_select_best_profile(nara_wifi_profile_t *out_profile) {
    if (!out_profile) return false;

    wifi_store_t store;
    if (!read_store(&store) || store.count == 0) {
        return false;
    }

    // Jika hanya ada 1 profil, langsung pilih itu
    if (store.count == 1) {
        *out_profile = store.profiles[0];
        ESP_LOGI(TAG, "Hanya 1 profil tersimpan: '%s'", out_profile->ssid);
        return true;
    }

    // Jika ada lebih dari 1 profil, lakukan Wi-Fi scan untuk mencari yang sinyalnya paling kuat
    ESP_LOGI(TAG, "Memindai jaringan untuk memilih dari %u profil tersimpan...", (unsigned)store.count);
    uint16_t ap_count = 0;
    wifi_scan_config_t scan_cfg = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = false
    };

    esp_err_t err = esp_wifi_scan_start(&scan_cfg, true);
    if (err == ESP_OK) {
        esp_wifi_scan_get_ap_num(&ap_count);
    }

    if (ap_count > 0) {
        wifi_ap_record_t *ap_records = calloc(ap_count, sizeof(wifi_ap_record_t));
        if (ap_records) {
            esp_wifi_scan_get_ap_records(&ap_count, ap_records);

            int best_profile_idx = -1;
            int best_rssi = -120;

            for (uint16_t a = 0; a < ap_count; a++) {
                if (ap_records[a].ssid[0] == '\0') continue;

                for (uint32_t p = 0; p < store.count; p++) {
                    if (strcmp((char *)ap_records[a].ssid, store.profiles[p].ssid) == 0) {
                        if (ap_records[a].rssi > best_rssi) {
                            best_rssi = ap_records[a].rssi;
                            best_profile_idx = (int)p;
                        }
                    }
                }
            }

            free(ap_records);

            if (best_profile_idx >= 0) {
                *out_profile = store.profiles[best_profile_idx];
                ESP_LOGI(TAG, "Profil terbaik ditemukan di udara: '%s' (RSSI: %d dBm)",
                         out_profile->ssid, best_rssi);
                return true;
            }
        }
    }

    // Fallback: gunakan profil yang paling terakhir dipakai (indeks 0)
    *out_profile = store.profiles[0];
    ESP_LOGW(TAG, "Tidak ada profil tersimpan yang terdeteksi di udara. Mencoba profil terakhir: '%s'",
             out_profile->ssid);
    return true;
}
