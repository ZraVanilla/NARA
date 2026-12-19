idf_component_register(
    SRCS "main.c" "hardware.c" "voice_api.c" "learn.c" "lvgl_ui.c" "camera_api.c" "ui.c" "nara_ui.c" "gamepad.c" "nara_splash_logo.c" "nara_splash_bg.c" "nara_logo_small.c" "dns_server.c" "wifi_manager.c" "device_state.cc" "nara_bootstrap.cc" "ota_updater.c"
    INCLUDE_DIRS "."
    REQUIRES esp_wifi mqtt nvs_flash esp_event esp_netif cjson esp_http_server esp_http_client esp_https_ota app_update esp_lcd esp_driver_gpio esp_driver_spi esp_driver_i2c esp_driver_i2s esp_lcd_ili9488 esp_lvgl_port lwip
)

target_compile_options(${COMPONENT_LIB} PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>
)
