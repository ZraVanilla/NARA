#include "lvgl_ui.h"

#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"
#include "hardware.h"

static const char *TAG = "nara_lvgl";

bool nara_lvgl_init(void) {
    esp_lcd_panel_io_handle_t io = (esp_lcd_panel_io_handle_t)nara_display_io();
    esp_lcd_panel_handle_t panel = (esp_lcd_panel_handle_t)nara_display_panel();
    if (!io || !panel) {
        ESP_LOGE(TAG, "display handle belum siap");
        return false;
    }

    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    if (lvgl_port_init(&lvgl_cfg) != ESP_OK) {
        ESP_LOGE(TAG, "lvgl_port_init failed");
        return false;
    }

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = nara_display_width() * 20,
        .double_buffer = true,
        .hres = nara_display_width(),
        .vres = nara_display_height(),
        .monochrome = false,
        // atanisoft/esp_lcd_ili9488 expects native RGB565 and converts to 18-bit RGB666 on SPI.
        .color_format = LV_COLOR_FORMAT_RGB565,
        .rotation = {
            // ILI9488 is native 320x480; LVGL canvas is 480x320 landscape.
            .swap_xy = true,
            .mirror_x = true,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = true,
            .buff_spiram = false,
            .swap_bytes = false,
        },
    };

    if (!lvgl_port_add_disp(&disp_cfg)) {
        ESP_LOGE(TAG, "lvgl_port_add_disp failed");
        return false;
    }

    ESP_LOGI(TAG, "LVGL ready: %dx%d", nara_display_width(), nara_display_height());
    return true;
}

void nara_lvgl_show_home(void) {
    // Deprecated: the reusable screens in ui.c own the LVGL display now.
}

void nara_lvgl_show_quiz(const char *unit, const char *question,
                         const char *opt_a, const char *opt_b, const char *opt_c) {
    (void)unit; (void)question; (void)opt_a; (void)opt_b; (void)opt_c;
}

void nara_lvgl_show_feedback(bool correct, const char *message) {
    (void)correct; (void)message;
}
