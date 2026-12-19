#include "ota_updater.h"
#include "nara_ui.h"
#include "ui.h"

#include <stdatomic.h>
#include <string.h>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "nara_ota";
static atomic_bool s_ota_in_progress = false;

static void ota_show_ui_status(const char *title, const char *message) {
    if (nara_ui_active() && nara_ui_lock()) {
        ui_companion_show_speak(title, message);
        nara_ui_unlock();
    }
}

static void ota_hide_ui_status(void) {
    if (nara_ui_active() && nara_ui_lock()) {
        ui_companion_hide_speak();
        nara_ui_unlock();
    }
}

static void ota_task(void *param) {
    char *url = (char *)param;
    ESP_LOGI(TAG, "Memulai OTA firmware update dari: %s", url);
    ota_show_ui_status("UPDATE FIRMWARE", "Mengunduh pembaruan firmware NARA... Jangan matikan perangkat.");

    esp_http_client_config_t http_cfg = {
        .url = url,
        .timeout_ms = 15000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .keep_alive_enable = true,
    };
    esp_https_ota_config_t ota_cfg = {
        .http_config = &http_cfg,
    };

    esp_err_t ret = esp_https_ota(&ota_cfg);
    free(url);

    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "OTA berhasil! Restarting ke firmware baru...");
        ota_show_ui_status("UPDATE BERHASIL", "Firmware baru terpasang. Memulai ulang perangkat...");
        vTaskDelay(pdMS_TO_TICKS(1500));
        atomic_store(&s_ota_in_progress, false);
        esp_restart();
    } else {
        ESP_LOGE(TAG, "OTA gagal: %s", esp_err_to_name(ret));
        ota_show_ui_status("UPDATE GAGAL", "Gagal mengunduh firmware. Periksa koneksi server.");
        vTaskDelay(pdMS_TO_TICKS(3000));
        ota_hide_ui_status();
        atomic_store(&s_ota_in_progress, false);
    }
    vTaskDelete(NULL);
}

bool nara_ota_start_from_url(const char *url) {
    if (!url || url[0] == '\0') {
        ESP_LOGW(TAG, "URL OTA kosong");
        return false;
    }
    bool expected = false;
    if (!atomic_compare_exchange_strong(&s_ota_in_progress, &expected, true)) {
        ESP_LOGW(TAG, "OTA sedang berjalan, abaikan permintaan ganda");
        return false;
    }
    char *url_copy = strdup(url);
    if (!url_copy) {
        atomic_store(&s_ota_in_progress, false);
        return false;
    }

    BaseType_t ok = xTaskCreate(ota_task, "nara_ota", 8192, url_copy, 5, NULL);
    if (ok != pdPASS) {
        free(url_copy);
        atomic_store(&s_ota_in_progress, false);
        return false;
    }
    return true;
}
