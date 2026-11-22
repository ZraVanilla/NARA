#include "ota_updater.h"

#include <string.h>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "nara_ota";

static void ota_task(void *param) {
    char *url = (char *)param;
    ESP_LOGI(TAG, "Memulai OTA firmware update dari: %s", url);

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
        vTaskDelay(pdMS_TO_TICKS(1000));
        esp_restart();
    } else {
        ESP_LOGE(TAG, "OTA gagal: %s", esp_err_to_name(ret));
    }
    vTaskDelete(NULL);
}

bool nara_ota_start_from_url(const char *url) {
    if (!url || url[0] == '\0') {
        ESP_LOGW(TAG, "URL OTA kosong");
        return false;
    }
    char *url_copy = strdup(url);
    if (!url_copy) return false;

    BaseType_t ok = xTaskCreate(ota_task, "nara_ota", 8192, url_copy, 5, NULL);
    if (ok != pdPASS) {
        free(url_copy);
        return false;
    }
    return true;
}
