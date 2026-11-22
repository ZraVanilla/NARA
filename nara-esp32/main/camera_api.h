#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Init OV2640 camera (bread-compact-wifi-s3cam pinout from nara_config.h).
// Returns true on success. Safe to call once at boot.
bool camera_api_init(void);

// Capture one JPEG frame. Returns malloc'd buffer + length (caller frees),
// or NULL on failure. Resolution is controlled by camera_api_set_framesize.
uint8_t *camera_api_capture(size_t *out_len);

// Convenience: capture JPEG and base64-encode into a malloc'd string.
// Returns NULL on failure (caller frees).
char *camera_api_capture_b64(void);

// Set resolution before capture: 0=QQVGA ... 5=SVGA. Default 5 (800x600).
void camera_api_set_framesize(int level);

// Live TFT Viewfinder (RGB565 QVGA 320x240) + snap-to-JPEG for Vision AI.
bool camera_api_start_preview(void);
void camera_api_stop_preview(void);
bool camera_api_grab_preview(uint8_t *out_rgb565, size_t max_bytes,
                             uint16_t *out_w, uint16_t *out_h);
char *camera_api_capture_preview_b64(void);

bool camera_api_is_ready(void);

#ifdef __cplusplus
}
#endif
