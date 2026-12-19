#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// RGB565, sama seperti color565() di hardware.c (hitam 17,17,17 dll).
#define NARA_COLOR_BLACK  0x1082
#define NARA_COLOR_WHITE  0xFFFF
#define NARA_COLOR_BLUE   0x4BFF
#define NARA_COLOR_PINK   0xFB53
#define NARA_COLOR_MUTED  0x7BCF

bool nara_hardware_init(void);
void nara_display_status(const char *line1, const char *line2, const char *line3);
bool nara_audio_read(int32_t *samples, size_t sample_count, size_t *samples_read);
bool nara_audio_write(const int16_t *samples, size_t sample_count, size_t *samples_written);

/* Panel handle untuk display ILI9488 (diimplementasikan di hardware.c). */
void *nara_display_panel(void);
/* Panel IO handle untuk dioper ke esp_lvgl_port (LVGL) tanpa menyalin bus SPI. */
void *nara_display_io(void);
int nara_display_width(void);
int nara_display_height(void);
/* Serahkan ownership panel ke LVGL; render legacy ditolak setelah ini. */
void nara_display_set_lvgl_owner(bool owned);
void nara_display_fill(uint16_t color);
void nara_display_blit_rgb565(int x0, int y0, int x1, int y1, const uint16_t *data);
void nara_display_draw_text_center(int y, const char *text, int scale, uint16_t fg, uint16_t bg);
void nara_display_draw_text(int x, int y, const char *text, int scale, uint16_t fg, uint16_t bg);
void nara_hardware_set_brightness(int percent);
