#include "camera_api.h"
#include "nara_config.h"

#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include "esp_camera.h"
#include "img_converters.h"

#define TAG "cam"

static bool camera_ready = false;
static bool preview_mode = false;
static framesize_t cam_framesize = FRAMESIZE_SVGA;  // 800x600

static const char B64C[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static size_t b64_enc(const uint8_t *in, size_t len, char *out) {
    size_t o = 0;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = ((uint32_t)in[i] << 16);
        if (i + 1 < len) v |= ((uint32_t)in[i + 1] << 8);
        if (i + 2 < len) v |= in[i + 2];
        out[o++] = B64C[(v >> 18) & 0x3f];
        out[o++] = B64C[(v >> 12) & 0x3f];
        out[o++] = (i + 1 < len) ? B64C[(v >> 6) & 0x3f] : '=';
        out[o++] = (i + 2 < len) ? B64C[v & 0x3f] : '=';
    }
    out[o] = '\0';
    return o;
}

bool camera_api_init(void) {
    if (camera_ready) return true;

    camera_config_t config = {
        .pin_pwdn = -1,
        .pin_reset = -1,
        .pin_xclk = NARA_CAMERA_XCLK,
        .pin_sccb_sda = NARA_CAMERA_SIOD,
        .pin_sccb_scl = NARA_CAMERA_SIOC,
        .pin_d7 = NARA_CAMERA_D7,
        .pin_d6 = NARA_CAMERA_D6,
        .pin_d5 = NARA_CAMERA_D5,
        .pin_d4 = NARA_CAMERA_D4,
        .pin_d3 = NARA_CAMERA_D3,
        .pin_d2 = NARA_CAMERA_D2,
        .pin_d1 = NARA_CAMERA_D1,
        .pin_d0 = NARA_CAMERA_D0,
        .pin_vsync = NARA_CAMERA_VSYNC,
        .pin_href = NARA_CAMERA_HREF,
        .pin_pclk = NARA_CAMERA_PCLK,
        .xclk_freq_hz = 20000000,
        .ledc_timer = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_JPEG,
        .frame_size = cam_framesize,
        .jpeg_quality = 12,
        .fb_count = 2,
        .fb_location = CAMERA_FB_IN_PSRAM,
        .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
    };

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_camera_init gagal: 0x%x", err);
        return false;
    }
    camera_ready = true;
    ESP_LOGI(TAG, "OV2640 siap (%d)", (int)cam_framesize);
    return true;
}

void camera_api_set_framesize(int level) {
    static const framesize_t levels[] = {
        FRAMESIZE_QQVGA,
        FRAMESIZE_HQVGA,
        FRAMESIZE_QVGA,
        FRAMESIZE_CIF,
        FRAMESIZE_VGA,
        FRAMESIZE_SVGA,
    };
    if (level < 0) level = 0;
    if (level > 5) level = 5;
    cam_framesize = levels[level];
    sensor_t *s = esp_camera_sensor_get();
    if (s) s->set_framesize(s, cam_framesize);
}

bool camera_api_start_preview(void) {
    if (preview_mode && camera_ready) return true;
    if (camera_ready) {
        esp_camera_deinit();
        camera_ready = false;
    }
    camera_config_t config = {
        .pin_pwdn = -1,
        .pin_reset = -1,
        .pin_xclk = NARA_CAMERA_XCLK,
        .pin_sccb_sda = NARA_CAMERA_SIOD,
        .pin_sccb_scl = NARA_CAMERA_SIOC,
        .pin_d7 = NARA_CAMERA_D7,
        .pin_d6 = NARA_CAMERA_D6,
        .pin_d5 = NARA_CAMERA_D5,
        .pin_d4 = NARA_CAMERA_D4,
        .pin_d3 = NARA_CAMERA_D3,
        .pin_d2 = NARA_CAMERA_D2,
        .pin_d1 = NARA_CAMERA_D1,
        .pin_d0 = NARA_CAMERA_D0,
        .pin_vsync = NARA_CAMERA_VSYNC,
        .pin_href = NARA_CAMERA_HREF,
        .pin_pclk = NARA_CAMERA_PCLK,
        .xclk_freq_hz = 20000000,
        .ledc_timer = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_RGB565,
        .frame_size = FRAMESIZE_QVGA, /* 320x240 fits TFT cleanly */
        .jpeg_quality = 12,
        .fb_count = 2,
        .fb_location = CAMERA_FB_IN_PSRAM,
        .grab_mode = CAMERA_GRAB_LATEST,
    };
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "preview init gagal: 0x%x", err);
        preview_mode = false;
        return false;
    }
    camera_ready = true;
    preview_mode = true;
    ESP_LOGI(TAG, "OV2640 live preview aktif (QVGA RGB565)");
    return true;
}

void camera_api_stop_preview(void) {
    if (!preview_mode) return;
    if (camera_ready) {
        esp_camera_deinit();
        camera_ready = false;
    }
    preview_mode = false;
}

bool camera_api_grab_preview(uint8_t *out_rgb565, size_t max_bytes,
                             uint16_t *out_w, uint16_t *out_h) {
    if (!out_rgb565 || !preview_mode || !camera_ready) return false;
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return false;
    bool ok = (fb->format == PIXFORMAT_RGB565 && fb->len <= max_bytes);
    if (ok) {
        memcpy(out_rgb565, fb->buf, fb->len);
        if (out_w) *out_w = (uint16_t)fb->width;
        if (out_h) *out_h = (uint16_t)fb->height;
    }
    esp_camera_fb_return(fb);
    return ok;
}

char *camera_api_capture_preview_b64(void) {
    if (!preview_mode || !camera_ready) return camera_api_capture_b64();
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return NULL;
    uint8_t *jpg_buf = NULL;
    size_t jpg_len = 0;
    bool ok = frame2jpg(fb, 80, &jpg_buf, &jpg_len);
    esp_camera_fb_return(fb);
    if (!ok || !jpg_buf || jpg_len == 0) {
        if (jpg_buf) free(jpg_buf);
        return NULL;
    }
    size_t b64len = ((jpg_len + 2) / 3) * 4 + 1;
    char *b64 = malloc(b64len);
    if (b64) b64_enc(jpg_buf, jpg_len, b64);
    free(jpg_buf);
    return b64;
}

bool camera_api_is_ready(void) { return camera_ready; }

uint8_t *camera_api_capture(size_t *out_len) {
    if (!out_len) return NULL;
    *out_len = 0;
    if (!camera_ready && !camera_api_init()) return NULL;
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        ESP_LOGE(TAG, "fb_get gagal");
        return NULL;
    }
    uint8_t *copy = malloc(fb->len ? fb->len : 1);
    if (!copy) {
        esp_camera_fb_return(fb);
        return NULL;
    }
    memcpy(copy, fb->buf, fb->len);
    size_t len = fb->len;
    esp_camera_fb_return(fb);
    *out_len = len;
    ESP_LOGI(TAG, "frame %d bytes", (int)len);
    return copy;
}

char *camera_api_capture_b64(void) {
    size_t len = 0;
    uint8_t *jpeg = camera_api_capture(&len);
    if (!jpeg || len == 0) {
        if (jpeg) free(jpeg);
        return NULL;
    }
    size_t b64len = ((len + 2) / 3) * 4 + 1;
    char *b64 = malloc(b64len);
    if (b64) b64_enc(jpeg, len, b64);
    free(jpeg);
    return b64;
}
