#include "hardware.h"
#include "nara_config.h"

#include <string.h>
#include <math.h>
#include "esp_check.h"
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_ili9488.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/i2s_std.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "nara_hw";
static esp_lcd_panel_handle_t panel;
static esp_lcd_panel_io_handle_t lcd_io;
static i2s_chan_handle_t mic_rx;
static i2s_chan_handle_t speaker_tx;
static bool display_ready;
static volatile bool lvgl_owns_display;
static SemaphoreHandle_t lcd_lock;
static bool lcd_bus_owned;

static bool display_init_failed(const char *step, esp_err_t err) {
    ESP_LOGE(TAG, "%s gagal: %s", step, esp_err_to_name(err));
    display_ready = false;
    if (panel) { esp_lcd_panel_del(panel); panel = NULL; }
    if (lcd_io) { esp_lcd_panel_io_del(lcd_io); lcd_io = NULL; }
    if (lcd_bus_owned) { spi_bus_free(SPI3_HOST); lcd_bus_owned = false; }
    return false;
}

static void lcd_enter(void) { if (lcd_lock) xSemaphoreTake(lcd_lock, portMAX_DELAY); }
static void lcd_leave(void) { if (lcd_lock) xSemaphoreGive(lcd_lock); }

#define LCD_WIDTH  480
#define LCD_HEIGHT 320
#define LCD_MAX_SCALE 4
#define LCD_LVGL_BUFFER_LINES 20

#define COLOR_BLACK  color565(17, 17, 17)
#define COLOR_WHITE  color565(255, 255, 255)
#define COLOR_BLUE   color565(77, 124, 254)
#define COLOR_PINK   color565(255, 107, 157)
#define COLOR_MUTED  color565(120, 120, 120)

static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3);
}

// --- Legacy Display Functions (kept for compatibility) ---
static void display_fill(uint16_t color) {
    static uint16_t line[LCD_WIDTH];
    for (int x = 0; x < LCD_WIDTH; x++) line[x] = color;
    for (int y = 0; y < LCD_HEIGHT; y++) {
        esp_lcd_panel_draw_bitmap(panel, 0, y, LCD_WIDTH, y + 1, line);
    }
}

static void fill_rect(int x0, int y0, int x1, int y1, uint16_t color) {
    static uint16_t line[LCD_WIDTH];
    for (int x = 0; x < LCD_WIDTH; x++) line[x] = color;
    for (int y = y0; y < y1 && y < LCD_HEIGHT; y++) {
        esp_lcd_panel_draw_bitmap(panel, x0, y, x1, y + 1, line + x0);
    }
}

static void draw_rect(int x0, int y0, int x1, int y1, uint16_t color) {
    fill_rect(x0, y0, x1, y0 + 1, color);
    fill_rect(x0, y1 - 1, x1, y1, color);
    fill_rect(x0, y0, x0 + 1, y1, color);
    fill_rect(x1 - 1, y0, x1, y1, color);
}

static void fill_circle(int cx, int cy, int radius, uint16_t color) {
    for (int y = cy - radius; y <= cy + radius; y++) {
        if (y < 0 || y >= LCD_HEIGHT) continue;
        int dx = (int)(sqrtf((float)(radius * radius - (y - cy) * (y - cy))) + 0.5f);
        int x0 = cx - dx, x1 = cx + dx + 1;
        if (x0 < 0) x0 = 0;
        if (x1 > LCD_WIDTH) x1 = LCD_WIDTH;
        static uint16_t line[LCD_WIDTH];
        for (int x = 0; x < LCD_WIDTH; x++) line[x] = color;
        esp_lcd_panel_draw_bitmap(panel, x0, y, x1, y + 1, line + x0);
    }
}

static const uint8_t *glyph(char c) {
    static const uint8_t blank[5] = {0, 0, 0, 0, 0};
    static const uint8_t letters[][5] = {
        [0] = {0x7e, 0x09, 0x09, 0x7e, 0x00}, [1] = {0x7f, 0x49, 0x49, 0x36, 0x00},
        [2] = {0x3e, 0x41, 0x41, 0x22, 0x00}, [3] = {0x7f, 0x41, 0x41, 0x3e, 0x00},
        [4] = {0x7f, 0x49, 0x49, 0x41, 0x00}, [5] = {0x7f, 0x09, 0x09, 0x01, 0x00},
        [6] = {0x3e, 0x41, 0x49, 0x7a, 0x00}, [7] = {0x7f, 0x08, 0x08, 0x7f, 0x00},
        [8] = {0x41, 0x7f, 0x41, 0x00, 0x00}, [9] = {0x20, 0x40, 0x41, 0x3f, 0x00},
        [10] = {0x7f, 0x08, 0x14, 0x63, 0x00}, [11] = {0x7f, 0x40, 0x40, 0x40, 0x00},
        [12] = {0x7f, 0x06, 0x06, 0x7f, 0x00}, [13] = {0x7f, 0x06, 0x18, 0x7f, 0x00},
        [14] = {0x3e, 0x41, 0x41, 0x3e, 0x00}, [15] = {0x7f, 0x09, 0x09, 0x06, 0x00},
        [16] = {0x3e, 0x41, 0x61, 0x7e, 0x00}, [17] = {0x7f, 0x09, 0x19, 0x66, 0x00},
        [18] = {0x46, 0x49, 0x49, 0x31, 0x00}, [19] = {0x01, 0x7f, 0x01, 0x00, 0x00},
        [20] = {0x3f, 0x40, 0x40, 0x3f, 0x00}, [21] = {0x1f, 0x60, 0x60, 0x1f, 0x00},
        [22] = {0x7f, 0x30, 0x30, 0x7f, 0x00}, [23] = {0x63, 0x1c, 0x1c, 0x63, 0x00},
        [24] = {0x07, 0x78, 0x07, 0x00, 0x00}, [25] = {0x61, 0x59, 0x49, 0x47, 0x00},
    };
    static const uint8_t digits[][5] = {
        {0x3e, 0x45, 0x49, 0x3e, 0x00}, {0x42, 0x7f, 0x40, 0x00, 0x00},
        {0x62, 0x51, 0x49, 0x46, 0x00}, {0x22, 0x49, 0x49, 0x36, 0x00},
        {0x18, 0x14, 0x12, 0x7f, 0x00}, {0x2f, 0x49, 0x49, 0x31, 0x00},
        {0x3e, 0x49, 0x49, 0x32, 0x00}, {0x01, 0x71, 0x09, 0x07, 0x00},
        {0x36, 0x49, 0x49, 0x36, 0x00}, {0x26, 0x49, 0x49, 0x3e, 0x00}
    };
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= 'a' && c <= 'z') return letters[c - 'a'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c == '-') { static const uint8_t dash[5] = {0x08, 0x08, 0x08, 0x08, 0}; return dash; }
    if (c == ':') { static const uint8_t colon[5] = {0x24, 0, 0x24, 0, 0}; return colon; }
    if (c == '.') { static const uint8_t dot[5] = {0x40, 0, 0, 0, 0}; return dot; }
    if (c == '!') { static const uint8_t bang[5] = {0x02, 0x02, 0x02, 0x00, 0x02}; return bang; }
    if (c == '?') { static const uint8_t q[5] = {0x06, 0x09, 0x08, 0x02, 0x00}; return q; }
    if (c == '/') { static const uint8_t slash[5] = {0x40, 0x20, 0x10, 0x08, 0x04}; return slash; }
    if (c == '_') { static const uint8_t us[5] = {0x00, 0x00, 0x00, 0x00, 0x7f}; return us; }
    return blank;
}

static void draw_char(int x, int y, char c, int scale, uint16_t fg, uint16_t bg) {
    if (scale < 1) scale = 1;
    if (scale > LCD_MAX_SCALE) scale = LCD_MAX_SCALE;
    uint16_t pixels[LCD_MAX_SCALE * LCD_MAX_SCALE];
    const uint8_t *bits = glyph(c);
    for (int col = 0; col < 6; col++) {
        uint8_t pattern = col < 5 ? bits[col] : 0;
        for (int row = 0; row < 7; row++) {
            uint16_t color = (pattern & (1 << row)) ? fg : bg;
            for (int sy = 0; sy < scale; sy++)
                for (int sx = 0; sx < scale; sx++) pixels[sy * scale + sx] = color;
            esp_lcd_panel_draw_bitmap(panel, x + col * scale, y + row * scale,
                x + (col + 1) * scale, y + (row + 1) * scale, pixels);
        }
    }
}

static void draw_text(int x, int y, const char *text, int scale, uint16_t fg, uint16_t bg) {
    while (*text && x < LCD_WIDTH - 6 * scale) {
        draw_char(x, y, *text++, scale, fg, bg);
        x += 7 * scale;
    }
}

static void draw_text_center(int y, const char *text, int scale, uint16_t fg, uint16_t bg) {
    int width = (int)strlen(text) * 7 * scale;
    int x = (LCD_WIDTH - width) / 2;
    if (x < 0) x = 0;
    draw_text(x, y, text, scale, fg, bg);
}

void nara_hardware_set_brightness(int percent) {
    if (percent < 10) percent = 10;
    if (percent > 100) percent = 100;
#if NARA_LCD_BACKLIGHT >= 0
    gpio_set_level(NARA_LCD_BACKLIGHT, percent > 15 ? 1 : 0);
#endif
    ESP_LOGI(TAG, "Display brightness set to %d%%", percent);
}

void nara_display_status(const char *line1, const char *line2, const char *line3) {
    if (!display_ready || lvgl_owns_display) return;
    lcd_enter();
    display_fill(COLOR_WHITE);
    fill_rect(0, 0, LCD_WIDTH, 32, COLOR_BLUE);
    fill_rect(0, 32, LCD_WIDTH, 34, COLOR_BLACK);
    fill_circle(22, 16, 9, COLOR_PINK);
    fill_circle(22, 16, 5, COLOR_BLUE);
    draw_text(40, 9, "NARA", 2, COLOR_WHITE, COLOR_BLUE);
    draw_text(LCD_WIDTH - 8 - 7 * 1 * 6, 12, "v" NARA_FIRMWARE_VERSION, 1, COLOR_WHITE, COLOR_BLUE);
    draw_text_center(56, line1, 3, COLOR_BLACK, COLOR_WHITE);
    int cx0 = 28, cy0 = 100, cx1 = LCD_WIDTH - 28, cy1 = 160;
    fill_rect(cx0 + 5, cy0 + 5, cx1 + 5, cy1 + 5, COLOR_BLACK);
    fill_rect(cx0, cy0, cx1, cy1, COLOR_WHITE);
    draw_rect(cx0, cy0, cx1, cy1, COLOR_BLACK);
    fill_rect(cx0 + 4, cy0 + 4, cx1 - 4, cy0 + 4 + 6, COLOR_PINK);
    draw_text_center(cy0 + 22, line2, 3, COLOR_BLACK, COLOR_WHITE);
    draw_text_center(210, line3, 2, COLOR_MUTED, COLOR_WHITE);
    lcd_leave();
}

void *nara_display_panel(void) { return panel; }
void *nara_display_io(void) { return lcd_io; }
int nara_display_width(void) { return LCD_WIDTH; }
int nara_display_height(void) { return LCD_HEIGHT; }
void nara_display_set_lvgl_owner(bool owned) { lvgl_owns_display = owned; }
void nara_display_fill(uint16_t color) {
    if (!display_ready || lvgl_owns_display) return;
    lcd_enter();
    display_fill(color);
    lcd_leave();
}
void nara_display_blit_rgb565(int x0, int y0, int x1, int y1, const uint16_t *data) {
    if (!display_ready || lvgl_owns_display) return;
    if (x1 > LCD_WIDTH) x1 = LCD_WIDTH;
    if (y1 > LCD_HEIGHT) y1 = LCD_HEIGHT;
    lcd_enter();
    for (int y = y0; y < y1 && y < LCD_HEIGHT; y++) {
        esp_lcd_panel_draw_bitmap(panel, x0, y, x1, y + 1, data + (y - y0) * (x1 - x0));
    }
    lcd_leave();
}
void nara_display_draw_text_center(int y, const char *text, int scale, uint16_t fg, uint16_t bg) {
    if (!display_ready || lvgl_owns_display) return;
    lcd_enter();
    draw_text_center(y, text, scale, fg, bg);
    lcd_leave();
}

void nara_display_draw_text(int x, int y, const char *text, int scale, uint16_t fg, uint16_t bg) {
    if (!display_ready || lvgl_owns_display) return;
    lcd_enter();
    draw_text(x, y, text, scale, fg, bg);
    lcd_leave();
}

bool nara_hardware_init(void) {
    // The gamepad driver owns the shared I2C bus. Initialize display/audio here.
    lcd_lock = xSemaphoreCreateMutex();
    spi_bus_config_t spi = {
        .sclk_io_num = NARA_LCD_SCLK, .mosi_io_num = NARA_LCD_MOSI,
        .miso_io_num = -1, .quadwp_io_num = -1, .quadhd_io_num = -1,
        .max_transfer_sz = LCD_WIDTH * LCD_LVGL_BUFFER_LINES * 3,
    };
    esp_err_t err = spi_bus_initialize(SPI3_HOST, &spi, SPI_DMA_CH_AUTO);
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return display_init_failed("spi_bus_initialize", err);
    lcd_bus_owned = err == ESP_OK;
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .dc_gpio_num = NARA_LCD_DC, .cs_gpio_num = NARA_LCD_CS,
        .pclk_hz = 20 * 1000 * 1000, .lcd_cmd_bits = 8, .lcd_param_bits = 8,
        .spi_mode = 0, .trans_queue_depth = 4,
    };
    err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI3_HOST, &io_cfg, &lcd_io);
    if (err != ESP_OK) return display_init_failed("esp_lcd_new_panel_io_spi", err);
    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = NARA_LCD_RST, .bits_per_pixel = 18,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
    };
    err = esp_lcd_new_panel_ili9488(lcd_io, &panel_cfg, LCD_WIDTH * LCD_LVGL_BUFFER_LINES, &panel);
    if (err != ESP_OK) return display_init_failed("esp_lcd_new_panel_ili9488", err);
    esp_lcd_panel_reset(panel);
    esp_lcd_panel_init(panel);
    esp_lcd_panel_swap_xy(panel, true);
    esp_lcd_panel_mirror(panel, true, false);
    esp_lcd_panel_disp_on_off(panel, true);
#if NARA_LCD_BACKLIGHT >= 0
    gpio_set_direction(NARA_LCD_BACKLIGHT, GPIO_MODE_OUTPUT);
    gpio_set_level(NARA_LCD_BACKLIGHT, 1);
#endif
    display_ready = true;
    // Kosongkan layar ke gelap pekat agar langsung masuk ke animasi splash LVGL tanpa layar legacy "NARA BOOT".
    display_fill(0x0000);

    // 3. Init Audio
    i2s_chan_config_t rx_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    rx_cfg.dma_desc_num = 6; rx_cfg.dma_frame_num = 256;
    if (i2s_new_channel(&rx_cfg, NULL, &mic_rx) != ESP_OK) return false;
    i2s_std_config_t mic_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {.mclk = I2S_GPIO_UNUSED, .bclk = NARA_I2S_MIC_SCK, .ws = NARA_I2S_MIC_WS, .dout = I2S_GPIO_UNUSED, .din = NARA_I2S_MIC_SD},
    };
    if (i2s_channel_init_std_mode(mic_rx, &mic_cfg) != ESP_OK || i2s_channel_enable(mic_rx) != ESP_OK) return false;
    i2s_chan_config_t tx_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    tx_cfg.dma_desc_num = 6; tx_cfg.dma_frame_num = 256;
    if (i2s_new_channel(&tx_cfg, &speaker_tx, NULL) != ESP_OK) return false;
    i2s_std_config_t speaker_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {.mclk = I2S_GPIO_UNUSED, .bclk = NARA_I2S_SPK_BCLK, .ws = NARA_I2S_SPK_LRCLK, .dout = NARA_I2S_SPK_DOUT, .din = I2S_GPIO_UNUSED},
    };
    if (i2s_channel_init_std_mode(speaker_tx, &speaker_cfg) != ESP_OK || i2s_channel_enable(speaker_tx) != ESP_OK) return false;

    ESP_LOGI(TAG, "Hardware (LCD, I2C, Audio) initialized");
    return true;
}

bool nara_audio_read(int32_t *samples, size_t count, size_t *read) {
    if (!mic_rx) return false;
    size_t bytes = 0;
    esp_err_t err = i2s_channel_read(mic_rx, samples, count * sizeof(int32_t), &bytes, 1000);
    if (read) *read = bytes / sizeof(int32_t);
    return err == ESP_OK;
}

bool nara_audio_write(const int16_t *samples, size_t count, size_t *written) {
    if (!speaker_tx) return false;
    size_t bytes = 0;
    esp_err_t err = i2s_channel_write(speaker_tx, samples, count * sizeof(int16_t), &bytes, 1000);
    if (written) *written = bytes / sizeof(int16_t);
    return err == ESP_OK;
}
