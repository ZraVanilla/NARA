#include "nara_ui.h"

#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "hardware.h"
#include "lvgl_ui.h"
#include "ui.h"

static const char *TAG = "nara_ui";

static bool s_ui_active = false;

void nara_ui_start(void) {
    if (!nara_lvgl_init()) {
        ESP_LOGE(TAG, "nara_lvgl_init gagal, UI LVGL tidak aktif");
        return;
    }
    // From this point only LVGL may write to the shared ILI9488 panel.
    nara_display_set_lvgl_owner(true);
    if (!lvgl_port_lock(0)) {
        ESP_LOGE(TAG, "LVGL lock gagal saat membuat UI");
        nara_display_set_lvgl_owner(false);
        return;
    }
    ui_init();
    lvgl_port_unlock();
    s_ui_active = true;
    ESP_LOGI(TAG, "NARA UI aktif (8 screen LVGL 9.5)");
}

bool nara_ui_active(void) {
    return s_ui_active;
}

bool nara_ui_lock(void) {
    return s_ui_active && lvgl_port_lock(0);
}

void nara_ui_unlock(void) {
    lvgl_port_unlock();
}

void nara_ui_show_home(void) {
    if (!nara_ui_lock()) return;
    ui_show_screen(UI_SCREEN_HOME);
    nara_ui_unlock();
}

void nara_ui_set_pairing_code(const char *code) {
    if (!nara_ui_lock()) return;
    ui_pairing_set_code(code);
    nara_ui_unlock();
}

void nara_ui_set_pairing_status(const char *wifi, const char *mqtt) {
    if (!nara_ui_lock()) return;
    ui_pairing_set_status(wifi, mqtt);
    nara_ui_unlock();
}

void nara_ui_show_wifi_connecting(const char *ssid, const char *status_text) {
    if (!nara_ui_lock()) return;
    ui_wifi_set_connecting(ssid, status_text);
    ui_show_screen(UI_SCREEN_WIFI);
    nara_ui_unlock();
}

void nara_ui_show_wifi_provisioning(const char *ap_ssid, const char *ip_addr) {
    if (!nara_ui_lock()) return;
    ui_wifi_set_provisioning(ap_ssid, ip_addr);
    ui_show_screen(UI_SCREEN_WIFI);
    nara_ui_unlock();
}

void nara_ui_show_pairing(void) {
    if (!nara_ui_lock()) return;
    ui_show_screen(UI_SCREEN_PAIRING);
    nara_ui_unlock();
}
