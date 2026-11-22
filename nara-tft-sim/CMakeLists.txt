cmake_minimum_required(VERSION 3.16)
project(nara_tft_sim C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(LVGL_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../nara-esp32/managed_components/lvgl__lvgl")
set(NARA_MAIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../nara-esp32/main")

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${LVGL_ROOT_DIR}
    ${NARA_MAIN_DIR}
)

find_package(X11 REQUIRED)

file(GLOB_RECURSE LVGL_SOURCES "${LVGL_ROOT_DIR}/src/*.c")

add_executable(nara_tft_sim
    main.c
    nara_logo_img.c
    nara_logo_small.c
    nara_logo_white.c
    nara_splash_img.c
    nara_splash_bg.c
    nara_splash_logo.c
    ${NARA_MAIN_DIR}/ui.c
    ${LVGL_SOURCES}
)

target_compile_definitions(nara_tft_sim PRIVATE
    LV_CONF_INCLUDE_SIMPLE=1
    LV_LVGL_H_INCLUDE_SIMPLE=1
)

target_link_libraries(nara_tft_sim PRIVATE
    ${X11_LIBRARIES}
    pthread
    m
)
