#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_SCREEN_SPLASH = 0,
    UI_SCREEN_WIFI,
    UI_SCREEN_HOME,
    UI_SCREEN_BELAJAR,
    UI_SCREEN_LATIHAN,
    UI_SCREEN_LATIHAN_RESULT,
    UI_SCREEN_CODING,
    UI_SCREEN_VOICE,
    UI_SCREEN_PAIRING,
    UI_SCREEN_PROFILE,
    UI_SCREEN_COUNT
} ui_screen_id_t;

typedef enum {
    UI_MODE_BELAJAR = 0,
    UI_MODE_LATIHAN,
    UI_MODE_VOICE,
    UI_MODE_CODING,
    UI_MODE_PROFILE,
    UI_MODE_SETTING
} ui_mode_id_t;

typedef enum {
    UI_VOICE_IDLE = 0,
    UI_VOICE_LISTENING,
    UI_VOICE_CAPTURING,
    UI_VOICE_ANSWERING,
    UI_VOICE_PLAYING,
    UI_VOICE_ERROR
} ui_voice_state_t;

typedef enum {
    UI_RESULT_RETRY = 0,
    UI_RESULT_REVIEW,
    UI_RESULT_HOME
} ui_result_action_t;

/* Create every screen once and display the splash screen. */
void ui_init(void);
void nara_ui_play_splash_anim(void);
void nara_ui_splash_exit_slide(void);

/* Show one previously created screen without reallocating it. */
void ui_show_screen(int screen_id);
int ui_get_active_screen(void);
void ui_home_set_status(bool wifi_connected, bool mqtt_connected);
void ui_home_set_battery(int percent);

/* Entry points for the physical gamepad. */
void ui_handle_key_up(void);
void ui_handle_key_down(void);
void ui_handle_key_left(void);
void ui_handle_key_ok(void);
void ui_handle_key_right(void);
void ui_handle_key_back(void);

/* Update dynamic screen content. Call while holding the LVGL port lock. */
/* Byte length of one rendered page, with breaks at UTF-8 character boundaries. */
size_t ui_belajar_page_length(const char *text);
void ui_belajar_set_source(const char *source_label);
void ui_belajar_set_content(const char *title, const char *summary, size_t length,
                             int page, int total_pages);
void ui_belajar_set_illustration_rgb565(const uint8_t *rgb565, uint16_t width, uint16_t height);
void ui_belajar_zoom_show_rgb565(const uint8_t *rgb565, uint16_t width, uint16_t height);
void ui_belajar_set_catalog(const char *const titles[], int count);
void ui_belajar_set_level_label(const char *level_label);
void ui_belajar_mark_completed(int material_index, bool done);
void ui_belajar_show_loading(const char *message);
void ui_belajar_show_error(const char *message);
void ui_belajar_video_set_info(const char *chapter, const char *video_title,
                               const char *status_text, int index, int total);
void ui_belajar_video_set_playback(bool paused, int pos_sec, int index, int total);
void ui_belajar_video_update_frame(const uint8_t *rgb565, uint16_t width, uint16_t height);
void ui_belajar_video_close(void);
void ui_latihan_set_question(const char *question, const char *const options[4],
                              int question_index, int total_questions);
void ui_latihan_set_blitz_hud(bool active, int sec_left, int combo, int score, int highscore);
void ui_latihan_show_loading(const char *message);
void ui_latihan_show_error(const char *message);
void ui_latihan_show_feedback(bool correct);
void ui_latihan_show_result(int score, int total);
void ui_voice_set_state(ui_voice_state_t state);
void ui_voice_select_mode(bool vision);
bool ui_voice_vision_selected(void);
int ui_voice_get_mode(void); /* 0=voice, 1=foto soal, 2=kenali komponen */
void ui_voice_set_answer(const char *question, const char *answer);
void ui_voice_add_bubble(bool is_user, const char *text);
void ui_voice_clear_chat(void);
void ui_voice_set_viewfinder(bool visible, const char *mode_label);
bool ui_voice_viewfinder_active(void);
void ui_voice_update_camera_frame(const uint8_t *rgb565, uint16_t width, uint16_t height);
void ui_voice_show_error(const char *message);
void ui_companion_show_speak(const char *title, const char *text);
void ui_companion_hide_speak(void);
void ui_pairing_set_code(const char *code);
void ui_setting_set_device_info(const char *device_id, const char *firmware);
void ui_profile_set_stats(const char *level, int xp, int streak_days);
void ui_profile_set_user(const char *name, const char *level, int xp, int streak_days);
void ui_profile_unlock_badge(int badge_idx, const char *toast_msg);
void ui_island_toast(const char *msg);
void ui_wifi_set_connecting(const char *ssid, const char *status_text);
void ui_wifi_set_provisioning(const char *ap_ssid, const char *ip_addr);

/* Coding Lab (interactive block-arrange & fill-in-the-blank code editor). */
typedef enum {
    UI_CODING_MODE_ARRANGE = 0,
    UI_CODING_MODE_FILL = 1,
} ui_coding_mode_t;

typedef struct {
    ui_coding_mode_t mode;
    const char *title;
    const char *template_lines[4];
    int template_count;
    const char *blocks[4];
    int block_count;
    int slot_count;
} ui_coding_challenge_t;

void ui_coding_set_challenge(const ui_coding_challenge_t *challenge,
                             int question_index, int total_questions);
void ui_coding_show_error(const char *message);
void ui_coding_show_feedback(bool correct, const char *output_text,
                             const char *detail_text);
void ui_coding_show_loading(bool loading);
void ui_coding_show_result(int score, int total);
void ui_result_set_review(const char *question, const char *answer,
                          const char *correct_answer, const char *explanation,
                          int index, int total);

/* Override these weak callbacks in main.c. */
void on_splash_finished(void);
bool on_mode_selected(int mode);
void on_belajar_select(int material_index);
void on_belajar_retry(void);
void on_belajar_page(int delta);
void on_belajar_speak(const char *page_text);
void on_belajar_ask_ai(const char *chapter_title, const char *page_text);
void on_belajar_illus_zoom(void);
void on_belajar_complete(int material_index);
void on_profile_level_changed(const char *new_level);
void on_belajar_video_open(const char *chapter_title, int material_index);
void on_belajar_video_nav(int delta);
void on_belajar_video_pause_toggle(void);
void on_belajar_video_seek(int delta_sec);
void on_belajar_video_close(void);
void on_latihan_answer(int option_index);
void on_latihan_blitz_toggle(bool start);
void on_coding_run(const char *code);
void on_coding_next(void);
bool on_result_action(bool coding, ui_result_action_t action);
void on_result_review_page(bool coding, int delta);
void on_voice_action(bool vision);
void on_camera_preview_toggle(bool active);
void on_setting_action(int action);
void on_setting_volume_changed(int volume);
void on_setting_brightness_changed(int brightness);
void on_setting_test_speaker(void);
void on_music_control(bool playing, int track_idx);

#ifdef __cplusplus
}
#endif
