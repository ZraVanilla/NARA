#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_SCREEN_SPLASH = 0,
    UI_SCREEN_HOME,
    UI_SCREEN_BELAJAR,
    UI_SCREEN_LATIHAN,
    UI_SCREEN_LATIHAN_RESULT,
    UI_SCREEN_VOICE,
    UI_SCREEN_PAIRING,
    UI_SCREEN_COUNT
} ui_screen_id_t;

typedef enum {
    UI_MODE_BELAJAR = 0,
    UI_MODE_LATIHAN,
    UI_MODE_VOICE,
    UI_MODE_SETTING
} ui_mode_id_t;

typedef enum {
    UI_VOICE_IDLE = 0,
    UI_VOICE_LISTENING,
    UI_VOICE_ANSWERING
} ui_voice_state_t;

/* Create every screen once and display the splash screen. */
void ui_init(void);

/* Show one previously created screen without reallocating it. */
void ui_show_screen(int screen_id);
int ui_get_active_screen(void);

/* Entry points for the three physical buttons. */
void ui_handle_key_left(void);
void ui_handle_key_ok(void);
void ui_handle_key_right(void);

/* Update dynamic screen content. Call while holding the LVGL port lock. */
void ui_belajar_set_content(const char *title, const char *summary,
                            int page, int total_pages);
void ui_latihan_set_question(const char *question, const char *const options[4],
                             int question_index, int total_questions);
void ui_latihan_show_feedback(bool correct);
void ui_latihan_show_result(int score, int total);
void ui_voice_set_state(ui_voice_state_t state);
void ui_voice_set_answer(const char *question, const char *answer);
void ui_pairing_set_code(const char *code);
void ui_pairing_set_status(const char *wifi, const char *mqtt);

/* Override these weak callbacks in main.c. */
void on_splash_finished(void);
void on_mode_selected(int mode);
void on_belajar_page(int delta);
void on_latihan_answer(int option_index);
void on_latihan_result_action(bool retry);
void on_voice_action(void);
void on_pairing_action(void);

#ifdef __cplusplus
}
#endif
