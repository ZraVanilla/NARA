idf_component_register(
    SRCS "main.c" "hardware.c" "gifdec.c" "face_display.c" "voice_api.c" "learn.c"
    INCLUDE_DIRS "."
    REQUIRES esp_wifi mqtt nvs_flash driver esp_event esp_netif cjson esp_http_server esp_http_client esp_lcd esp_driver_i2s esp_lcd_ili9341 spiffs
)

spiffs_create_partition_image(storage ../storage_data FLASH_IN_PROJECT)
