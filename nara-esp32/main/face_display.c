#include "face_display.h"
#include "gifdec.h"
#include "hardware.h"
#include "nara_config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include "esp_spiffs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "face"

/* GIF wajah 240x146, dipasang terpusat di layar 320x240 landscape. */
#define FACE_W 240
#define FACE_H 146
#define FACE_X ((320 - FACE_W) / 2)
#define FACE_Y 22
#define TEXT_Y (FACE_Y + FACE_H + 14)

#define COLOR_WHITE 0xFFFF
#define COLOR_BLACK 0x0000
#define COLOR_MUTED 0x8410

static TaskHandle_t face_task_handle;
static volatile int face_mode_request = -1;
static volatile bool face_enabled = false;
static char face_status[40] = "";

static const char *mode_gif(int mode) {
    static const char *names[] = {
        "vuive.gif",      // voice_with_ai
        "suynghi.gif",    // learning
        "ngau.gif",       // practice
        "ngongan.gif",    // coding_lab
    };
    if (mode < 0 || mode > 3) return "boiroi.gif";
    return names[mode];
}

static bool load_gif_for_mode(int mode, uint8_t **data, size_t *len) {
    char path[64];
    snprintf(path, sizeof(path), "/storage/%s", mode_gif(mode));
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(path, sizeof(path), "/storage/boiroi.gif");
        f = fopen(path, "rb");
        if (!f) return false;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0) { fclose(f); return false; }
    *data = malloc((size_t) size);
    if (!*data) { fclose(f); return false; }
    if (fread(*data, 1, (size_t) size, f) != (size_t) size) {
        free(*data); *data = NULL; fclose(f); return false;
    }
    fclose(f);
    *len = (size_t) size;
    ESP_LOGI(TAG, "loaded %s (%ld bytes)", path, size);
    return true;
}

static uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
}

static void render_gif_to_panel(gd_GIF *gif) {
    static uint16_t fb[FACE_W * FACE_H];
    uint8_t *canvas = gif->canvas;
    for (int y = 0; y < FACE_H; y++) {
        for (int x = 0; x < FACE_W; x++) {
            uint8_t r = canvas[(y * gif->width + x) * 4 + 2];
            uint8_t g = canvas[(y * gif->width + x) * 4 + 1];
            uint8_t b = canvas[(y * gif->width + x) * 4 + 0];
            fb[y * FACE_W + x] = rgb565(r, g, b);
        }
    }
    nara_display_blit_rgb565(FACE_X, FACE_Y, FACE_X + FACE_W, FACE_Y + FACE_H, fb);
}

static void draw_status_text(void) {
    nara_display_draw_text_center(TEXT_Y, face_status, 2, COLOR_MUTED, COLOR_WHITE);
}

static void face_task(void *arg) {
    ESP_LOGI(TAG, "face task start");
    for (;;) {
        if (!face_enabled) {
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }
        int mode = face_mode_request >= 0 ? face_mode_request : 0;
        uint8_t *data = NULL; size_t len = 0;
        if (!load_gif_for_mode(mode, &data, &len)) {
            ESP_LOGW(TAG, "no gif available");
            vTaskDelay(pdMS_TO_TICKS(2000));
            continue;
        }
        gd_GIF *gif = gd_open_gif_data(data, len);
        if (!gif) {
            free(data);
            ESP_LOGW(TAG, "failed to decode gif");
            vTaskDelay(pdMS_TO_TICKS(2000));
            continue;
        }
        ESP_LOGI(TAG, "gif %ux%u", gif->width, gif->height);
        int last_mode = mode;

        while (face_enabled && (face_mode_request == -1 || face_mode_request == last_mode)) {
            int ret = gd_get_frame(gif);
            if (ret < 0) break;
            if (ret == 0) { gd_rewind(gif); continue; }
            gd_render_frame(gif, gif->canvas);
            render_gif_to_panel(gif);
            uint32_t delay = gif->gce.delay ? (uint32_t) gif->gce.delay * 10 : 80;
            vTaskDelay(pdMS_TO_TICKS(delay));
        }
        gd_close_gif(gif);
        free(data);
        face_mode_request = -1;
    }
}

void nara_face_show(const char *status_text) {
    if (!face_task_handle) return;
    face_enabled = true;
    face_status[0] = '\0';
    if (status_text) strncpy(face_status, status_text, sizeof(face_status) - 1);
    nara_display_fill(COLOR_WHITE);
    draw_status_text();
}

void nara_face_hide(void) {
    face_enabled = false;
}

void nara_face_request_mode(int mode) {
    face_mode_request = mode;
}

void nara_face_start(void) {
    if (face_task_handle) return;
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/storage",
        .partition_label = "storage",
        .max_files = 5,
        .format_if_mount_failed = false,
    };
    if (esp_vfs_spiffs_register(&conf) != ESP_OK) {
        ESP_LOGW(TAG, "SPIFFS mount gagal; wajah nonaktif");
        return;
    }
    ESP_LOGI(TAG, "SPIFFS mounted di /storage");
    xTaskCreate(face_task, "face", 8192, NULL, 5, &face_task_handle);
}
