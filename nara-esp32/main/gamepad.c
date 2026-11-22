#include "gamepad.h"

#include <string.h>

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nara_config.h"

static const char *TAG = "gamepad";

#if !NARA_INPUT_ENABLE

bool gamepad_init(void) { return false; }
const gamepad_state_t *gamepad_get_state(void) { return NULL; }
__attribute__((weak)) void gamepad_on_event(gamepad_event_t event) { (void)event; }

#else

#define GAMEPAD_I2C_PORT I2C_NUM_0
#define GAMEPAD_I2C_HZ 100000
#define GAMEPAD_I2C_TIMEOUT_MS 50
#define GAMEPAD_POLL_MS 10
#define GAMEPAD_DEBOUNCE_SAMPLES 2

#define MCP_IODIRA 0x00
#define MCP_IODIRB 0x01
#define MCP_GPPUA  0x0C
#define MCP_GPPUB  0x0D
#define MCP_GPIOA  0x12

#define ADS_REG_CONVERSION 0x00
#define ADS_REG_CONFIG     0x01
#define ADS_OS_START       0x8000
#define ADS_MUX_AIN0       0x4000
#define ADS_MUX_AIN1       0x5000
#define ADS_MUX_AIN2       0x6000
#define ADS_MUX_AIN3       0x7000
#define ADS_PGA_4096       0x0200
#define ADS_MODE_SINGLE    0x0100
#define ADS_RATE_860       0x00E0
#define ADS_COMP_DISABLED  0x0003

#define GAMEPAD_BUTTON_COUNT 4
#define GAMEPAD_BUTTON_MASK  ((uint8_t)((1U << GAMEPAD_BUTTON_COUNT) - 1U))

enum {
    BTN_A = 0,      // GPA0: OK / konfirmasi
    BTN_B,          // GPA1: Back / batal
    BTN_X,          // GPA2: Shortcut Voice AI
    BTN_Y,          // GPA3: Kembali ke Home
};

static const gamepad_event_t s_button_events[GAMEPAD_BUTTON_COUNT] = {
    GAMEPAD_EVENT_A,
    GAMEPAD_EVENT_B,
    GAMEPAD_EVENT_X,
    GAMEPAD_EVENT_Y,
};

static gamepad_state_t s_state;
static bool s_initialized;
static int16_t s_centers[2];
static int8_t s_joy_dir_x;
static int8_t s_joy_dir_y;
static i2c_master_bus_handle_t s_i2c_bus;
static i2c_master_dev_handle_t s_mcp23017;
static i2c_master_dev_handle_t s_ads1115;

static esp_err_t write_device(i2c_master_dev_handle_t device,
                              const uint8_t *data, size_t size) {
    return i2c_master_transmit(device, data, size, GAMEPAD_I2C_TIMEOUT_MS);
}

static esp_err_t write_read_device(i2c_master_dev_handle_t device,
                                   const uint8_t *write_data,
                                   size_t write_size, uint8_t *read_data,
                                   size_t read_size) {
    return i2c_master_transmit_receive(device, write_data, write_size,
                                       read_data, read_size,
                                       GAMEPAD_I2C_TIMEOUT_MS);
}

static bool mcp_write_register(uint8_t reg, uint8_t value) {
    const uint8_t data[] = {reg, value};
    return write_device(s_mcp23017, data, sizeof(data)) == ESP_OK;
}

static bool mcp_read_buttons(uint8_t *buttons) {
    uint8_t reg = MCP_GPIOA;
    uint8_t raw = 0xFF;
    if (write_read_device(s_mcp23017, &reg, 1, &raw, 1) != ESP_OK) {
        return false;
    }

    *buttons = (uint8_t)(~raw) & GAMEPAD_BUTTON_MASK;
    return true;
}

static bool mcp_init(void) {
    if (!mcp_write_register(MCP_IODIRA, 0xFF) ||
        !mcp_write_register(MCP_IODIRB, 0xFF) ||
        !mcp_write_register(MCP_GPPUA, 0xFF) ||
        !mcp_write_register(MCP_GPPUB, 0xFF)) {
        ESP_LOGW(TAG, "MCP23017 tidak merespons di 0x%02X",
                 NARA_GAMEPAD_MCP23017_ADDR);
        return false;
    }

    uint8_t buttons;
    if (!mcp_read_buttons(&buttons)) return false;
    s_state.buttons = buttons;
    ESP_LOGI(TAG, "MCP23017 siap di 0x%02X (%d tombol: GPA0..GPA%d)",
             NARA_GAMEPAD_MCP23017_ADDR, GAMEPAD_BUTTON_COUNT,
             GAMEPAD_BUTTON_COUNT - 1);
    return true;
}

static bool ads_read_channel(uint16_t mux, int16_t *value) {
    const uint16_t config = ADS_OS_START | mux | ADS_PGA_4096 |
                            ADS_MODE_SINGLE | ADS_RATE_860 |
                            ADS_COMP_DISABLED;
    const uint8_t write_config[] = {
        ADS_REG_CONFIG,
        (uint8_t)(config >> 8),
        (uint8_t)(config & 0xFF),
    };
    if (write_device(s_ads1115, write_config,
                     sizeof(write_config)) != ESP_OK) {
        return false;
    }

    bool ready = false;
    for (int attempt = 0; attempt < 8; ++attempt) {
        esp_rom_delay_us(500);
        uint8_t config_reg = ADS_REG_CONFIG;
        uint8_t config_raw[2];
        if (write_read_device(s_ads1115, &config_reg, 1,
                              config_raw, sizeof(config_raw)) != ESP_OK) {
            return false;
        }
        if ((((uint16_t)config_raw[0] << 8) | config_raw[1]) & ADS_OS_START) {
            ready = true;
            break;
        }
    }
    if (!ready) {
        ESP_LOGW(TAG, "timeout konversi ADS1115");
        return false;
    }

    uint8_t reg = ADS_REG_CONVERSION;
    uint8_t raw[2];
    if (write_read_device(s_ads1115, &reg, 1,
                          raw, sizeof(raw)) != ESP_OK) {
        return false;
    }
    *value = (int16_t)(((uint16_t)raw[0] << 8) | raw[1]);
    return true;
}

static bool ads_init(void) {
    int16_t sample;
    if (!ads_read_channel(ADS_MUX_AIN0, &sample)) {
        ESP_LOGW(TAG, "ADS1115 tidak merespons di 0x%02X",
                 NARA_JOYSTICK_ADS1115_ADDR);
        return false;
    }
    ESP_LOGI(TAG, "ADS1115 siap di 0x%02X", NARA_JOYSTICK_ADS1115_ADDR);
    return true;
}

static void dispatch_button_edges(uint8_t pressed) {
    for (int bit = 0; bit < GAMEPAD_BUTTON_COUNT; ++bit) {
        if (pressed & (1U << bit)) gamepad_on_event(s_button_events[bit]);
    }
}

static int8_t axis_direction(int16_t value) {
    if (value > NARA_JOYSTICK_DEADZONE) return 1;
    if (value < -NARA_JOYSTICK_DEADZONE) return -1;
    return 0;
}

static void update_joysticks(void) {
    static const uint16_t muxes[2] = {
        ADS_MUX_AIN0, ADS_MUX_AIN1,
    };
    int16_t samples[2];
    for (int i = 0; i < 2; ++i) {
        if (!ads_read_channel(muxes[i], &samples[i])) return;
    }

    int32_t joy_x = (int32_t)samples[0] - s_centers[0];
    int32_t joy_y = (int32_t)samples[1] - s_centers[1];
#if NARA_JOYSTICK_X_INVERT
    joy_x = -joy_x;
#endif
#if NARA_JOYSTICK_Y_INVERT
    joy_y = -joy_y;
#endif
    s_state.joy_x = (int16_t)joy_x;
    s_state.joy_y = (int16_t)joy_y;

    const int8_t dir_x = axis_direction(s_state.joy_x);
    const int8_t dir_y = axis_direction(s_state.joy_y);
    if (dir_x != s_joy_dir_x) {
        if (dir_x > 0) gamepad_on_event(GAMEPAD_EVENT_RIGHT);
        else if (dir_x < 0) gamepad_on_event(GAMEPAD_EVENT_LEFT);
        s_joy_dir_x = dir_x;
    }
    if (dir_y != s_joy_dir_y) {
        if (dir_y > 0) gamepad_on_event(GAMEPAD_EVENT_DOWN);
        else if (dir_y < 0) gamepad_on_event(GAMEPAD_EVENT_UP);
        s_joy_dir_y = dir_y;
    }
}

static void calibrate_joysticks(void) {
    static const uint16_t muxes[2] = {
        ADS_MUX_AIN0, ADS_MUX_AIN1,
    };
    int32_t totals[2] = {0};
    int valid_samples = 0;
    for (int sample = 0; sample < 12; ++sample) {
        bool valid = true;
        int16_t values[2];
        for (int axis = 0; axis < 2; ++axis) {
            if (!ads_read_channel(muxes[axis], &values[axis])) {
                valid = false;
                break;
            }
        }
        if (valid) {
            for (int axis = 0; axis < 2; ++axis) totals[axis] += values[axis];
            ++valid_samples;
        }
    }
    if (valid_samples == 0) return;
    for (int axis = 0; axis < 2; ++axis) {
        s_centers[axis] = (int16_t)(totals[axis] / valid_samples);
    }
    ESP_LOGI(TAG, "pusat joystick=(%d,%d)", s_centers[0], s_centers[1]);
}

static void gamepad_task(void *arg) {
    (void)arg;
    uint8_t stable_buttons = s_state.buttons;
    uint8_t candidate_buttons = stable_buttons;
    uint8_t stable_samples = 0;

    if (s_state.ads1115_ready) calibrate_joysticks();

    while (true) {
        if (s_state.mcp23017_ready) {
            uint8_t buttons;
            if (mcp_read_buttons(&buttons)) {
                if (buttons != candidate_buttons) {
                    candidate_buttons = buttons;
                    stable_samples = 0;
                } else if (candidate_buttons != stable_buttons &&
                           ++stable_samples >= GAMEPAD_DEBOUNCE_SAMPLES) {
                    const uint8_t pressed = candidate_buttons & ~stable_buttons;
                    stable_buttons = candidate_buttons;
                    s_state.buttons = stable_buttons;
                    stable_samples = 0;
                    dispatch_button_edges(pressed);
                }
            }
        }
        if (s_state.ads1115_ready) update_joysticks();
        vTaskDelay(pdMS_TO_TICKS(GAMEPAD_POLL_MS));
    }
}

bool gamepad_init(void) {
    if (s_initialized) return s_state.mcp23017_ready || s_state.ads1115_ready;
    s_initialized = true;
    memset(&s_state, 0, sizeof(s_state));

    const i2c_master_bus_config_t bus_config = {
        .i2c_port = GAMEPAD_I2C_PORT,
        .sda_io_num = NARA_INPUT_I2C_SDA,
        .scl_io_num = NARA_INPUT_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    esp_err_t err = i2c_new_master_bus(&bus_config, &s_i2c_bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C gamepad gagal: %s", esp_err_to_name(err));
        return false;
    }

    // Scan seluruh alamat I2C (0x08..0x77) agar mudah mendiagnosis modul MCP23017/ADS1115.
    uint8_t detected_ads_addr = NARA_JOYSTICK_ADS1115_ADDR;
    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        if (i2c_master_probe(s_i2c_bus, addr, 30) == ESP_OK) {
            ESP_LOGI(TAG, "I2C device terdeteksi di 0x%02X", addr);
            if (addr >= 0x48 && addr <= 0x4B) {
                detected_ads_addr = addr;
            }
        }
    }

    const i2c_device_config_t mcp_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = NARA_GAMEPAD_MCP23017_ADDR,
        .scl_speed_hz = GAMEPAD_I2C_HZ,
    };
    err = i2c_master_bus_add_device(s_i2c_bus, &mcp_config, &s_mcp23017);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "MCP23017 gagal didaftarkan: %s", esp_err_to_name(err));
        i2c_del_master_bus(s_i2c_bus);
        s_i2c_bus = NULL;
        return false;
    }

    const i2c_device_config_t ads_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = detected_ads_addr,
        .scl_speed_hz = GAMEPAD_I2C_HZ,
    };
    err = i2c_master_bus_add_device(s_i2c_bus, &ads_config, &s_ads1115);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ADS1115 gagal didaftarkan: %s", esp_err_to_name(err));
        i2c_master_bus_rm_device(s_mcp23017);
        s_mcp23017 = NULL;
        i2c_del_master_bus(s_i2c_bus);
        s_i2c_bus = NULL;
        return false;
    }

    s_state.mcp23017_ready = mcp_init();
    s_state.ads1115_ready = ads_init();
    if (!s_state.mcp23017_ready && !s_state.ads1115_ready) {
        ESP_LOGE(TAG, "MCP23017 dan ADS1115 tidak ditemukan");
        i2c_master_bus_rm_device(s_ads1115);
        i2c_master_bus_rm_device(s_mcp23017);
        s_ads1115 = NULL;
        s_mcp23017 = NULL;
        i2c_del_master_bus(s_i2c_bus);
        s_i2c_bus = NULL;
        return false;
    }

    if (xTaskCreate(gamepad_task, "gamepad", 4096, NULL, 6, NULL) != pdPASS) {
        ESP_LOGE(TAG, "task gamepad gagal dibuat");
        i2c_master_bus_rm_device(s_ads1115);
        i2c_master_bus_rm_device(s_mcp23017);
        s_ads1115 = NULL;
        s_mcp23017 = NULL;
        i2c_del_master_bus(s_i2c_bus);
        s_i2c_bus = NULL;
        return false;
    }
    ESP_LOGI(TAG, "gamepad aktif: SDA=%d SCL=%d", NARA_INPUT_I2C_SDA,
             NARA_INPUT_I2C_SCL);
    return true;
}

const gamepad_state_t *gamepad_get_state(void) {
    return &s_state;
}

__attribute__((weak))
void gamepad_on_event(gamepad_event_t event) {
    (void)event;
}

#endif
