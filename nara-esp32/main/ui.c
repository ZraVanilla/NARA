#include "ui.h"
#include "nara_logo_img.h"
#include "nara_logo_small.h"
#include "nara_logo_white.h"
#include "nara_splash_img.h"
#include "nara_splash_assets.h"

#include <stdio.h>
#include <string.h>

#define UI_WIDTH            480
#define UI_HEIGHT           320
#define UI_MARGIN           14
#define UI_HEADER_HEIGHT    44
#define UI_CARD_RADIUS      22
#define UI_FOCUS_WIDTH      4
#define UI_FEEDBACK_MS      1000
#define UI_MAX_MATERIALS    20
#define UI_CATALOG_ROWS     4

/* Cozy Tactile 3D Game UI Palette (warm cream + sky blue border + chunky 3D buttons) */
#define C_BG            lv_color_hex(0x285696)
#define C_BG_DARK       lv_color_hex(0x1D4073)
#define C_WHITE         lv_color_hex(0xFFF7E8)
#define C_CREAM_SOFT    lv_color_hex(0xF3E6CE)
#define C_CREAM_TRACK   lv_color_hex(0xE2D0B0)
#define C_BLUE          lv_color_hex(0x559BFF)
#define C_BLUE_DARK     lv_color_hex(0x3170D4)
#define C_BLUE_SOFT     lv_color_hex(0xDCEBFF)
#define C_PINK          lv_color_hex(0xFF7A45)
#define C_PINK_DARK     lv_color_hex(0xD45222)
#define C_PINK_SOFT     lv_color_hex(0xFFE7DC)
#define C_PURPLE        lv_color_hex(0x9775FA)
#define C_PURPLE_DARK   lv_color_hex(0x6D48D4)
#define C_MINT          lv_color_hex(0x1CD1A3)
#define C_MINT_DARK     lv_color_hex(0x109C78)
#define C_MINT_SOFT     lv_color_hex(0xD8F8EE)
#define C_YELLOW        lv_color_hex(0xFFC928)
#define C_YELLOW_DARK   lv_color_hex(0xD99B00)
#define C_RED           lv_color_hex(0xFF6363)
#define C_RED_DARK      lv_color_hex(0xCC3B3B)
#define C_TEXT          lv_color_hex(0x3E4E70)
#define C_MUTED         lv_color_hex(0x8D7B68)
#define C_LINE          lv_color_hex(0x559BFF)
#define C_PURE_WHITE    lv_color_hex(0xFFFFFF)

#if LV_FONT_MONTSERRAT_20
#define FONT_20 (&lv_font_montserrat_20)
#else
#define FONT_20 LV_FONT_DEFAULT
#endif

#if LV_FONT_MONTSERRAT_28
#define FONT_28 (&lv_font_montserrat_28)
#else
#define FONT_28 FONT_20
#endif

#if LV_FONT_MONTSERRAT_40
#define FONT_40 (&lv_font_montserrat_40)
#else
#define FONT_40 FONT_28
#endif

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *cards[7];   /* 0..3: 1x4 main row, 4..6: bottom 3 utility icons */
    lv_obj_t *hud_label;
    lv_obj_t *caption;
    lv_obj_t *wifi_dot;
    lv_obj_t *mqtt_dot;
    lv_obj_t *wifi_icon;
    lv_obj_t *battery_icon;
    lv_obj_t *battery_text;
    uint8_t focus;
} home_ui_t;

typedef enum {
    BELAJAR_VIEW_CATALOG = 0,
    BELAJAR_VIEW_READER,
    BELAJAR_VIEW_LOADING,
    BELAJAR_VIEW_ERROR,
} belajar_view_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *catalog;
    lv_obj_t *catalog_status;
    lv_obj_t *catalog_rows[UI_CATALOG_ROWS];
    lv_obj_t *catalog_titles[UI_CATALOG_ROWS];
    lv_obj_t *catalog_meta;
    lv_obj_t *reader;
    lv_obj_t *title;
    lv_obj_t *summary;
    lv_obj_t *page;
    lv_obj_t *progress;
    char titles[UI_MAX_MATERIALS][48];
    uint8_t count;
    uint8_t selected;
    uint8_t first;
    belajar_view_t view;
} belajar_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *counter;
    lv_obj_t *question;
    lv_obj_t *options[4];
    lv_obj_t *option_labels[4];
    lv_obj_t *feedback;
    lv_obj_t *feedback_text;
    lv_timer_t *feedback_timer;
    uint8_t focus;
    uint8_t option_count;
} latihan_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *counter;
    lv_obj_t *mode_badge;
    lv_obj_t *mode_badge_text;
    lv_obj_t *mission_bar;
    lv_obj_t *question;
    lv_obj_t *editor;
    lv_obj_t *slot_pips[4];
    lv_obj_t *line_rows[4];
    lv_obj_t *line_accents[4];
    lv_obj_t *line_nums[4];
    lv_obj_t *line_texts[4];
    lv_obj_t *options[4];
    lv_obj_t *option_tabs[4];
    lv_obj_t *option_labels[4];
    lv_obj_t *btn_undo;
    lv_obj_t *btn_undo_label;
    lv_obj_t *btn_run;
    lv_obj_t *btn_run_label;
    lv_obj_t *feedback;
    lv_obj_t *feedback_hdr;
    lv_obj_t *feedback_title;
    lv_obj_t *feedback_output;
    lv_obj_t *feedback_detail;
    lv_obj_t *feedback_hint;
    lv_obj_t *loading;
    lv_timer_t *feedback_timer;

    ui_coding_mode_t mode;
    char template_lines[4][64];
    uint8_t template_count;
    char blocks[4][48];
    uint8_t block_count;
    uint8_t slot_count;
    int8_t placed[4];
    uint8_t placed_count;
    uint8_t focus;
    bool feedback_passed;
    bool ready;
} coding_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *summary;
    lv_obj_t *review;
    lv_obj_t *score;
    lv_obj_t *percent;
    lv_obj_t *message;
    lv_obj_t *progress;
    lv_obj_t *buttons[3];
    lv_obj_t *review_counter;
    lv_obj_t *review_question;
    lv_obj_t *review_answer;
    lv_obj_t *review_explanation;
    uint8_t focus;
    bool coding;
    bool reviewing;
} result_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *mic;
    lv_obj_t *status;
    lv_obj_t *wave[7];
    lv_obj_t *mode_cards[3]; /* 0: SUARA, 1: FOTO SOAL, 2: KOMPONEN */
    lv_obj_t *chat_list;     /* WeChat-style scrollable bubble feed */
    lv_obj_t *viewfinder;    /* Live OV2640 RGB565 camera preview container */
    lv_obj_t *cam_img;
    lv_obj_t *vf_badge;
    lv_image_dsc_t cam_dsc;
    ui_voice_state_t state;
    uint8_t selected_mode;
    bool has_answer;
    bool viewfinder_open;
} voice_ui_t;

typedef struct {
    lv_obj_t *panel;
    lv_obj_t *title;
    lv_obj_t *body;
} companion_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *tabs[4];       /* 0: KONEKSI, 1: AUDIO, 2: TEMA, 3: HW TEST */
    lv_obj_t *panels[4];
    /* Tab 0: Koneksi & Pairing */
    lv_obj_t *code;
    lv_obj_t *wifi_dot;
    lv_obj_t *wifi_text;
    lv_obj_t *mqtt_dot;
    lv_obj_t *mqtt_text;
    lv_obj_t *conn_btns[2];  /* 0: SYNC, 1: RECONNECT */
    /* Tab 1: Audio & Suara AI */
    lv_obj_t *vol_bar;
    lv_obj_t *vol_label;
    lv_obj_t *audio_rows[3]; /* 0: Volume, 1: Suara AI, 2: Tes Audio */
    lv_obj_t *voice_val;
    lv_obj_t *audio_status;
    /* Tab 2: Tema Pixel */
    lv_obj_t *theme_btns[3]; /* 0: SKY PIXEL, 1: NIGHT RPG, 2: FOREST BIT */
    /* Tab 3: Hardware Lab & About */
    lv_obj_t *joy_dot;
    lv_obj_t *hw_key_lbl;
    lv_obj_t *hw_info_lbl;

    char device_id[32];
    char firmware[24];
    uint8_t active_tab;
    uint8_t sub_focus;
    bool in_panel;
    uint8_t volume;          /* 0..100 */
    uint8_t voice_idx;       /* 0..3 */
    uint8_t theme_idx;       /* 0..2 */
} pairing_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *phase_badge;
    lv_obj_t *phase_text;
    lv_obj_t *time_label;
    lv_obj_t *bar;
    lv_obj_t *status_label;
    lv_obj_t *btns[3];       /* 0: MULAI/PAUSE, 1: DURASI, 2: RESET */
    lv_obj_t *btn_start_lbl;
    lv_obj_t *btn_dur_lbl;
    lv_timer_t *timer;
    uint16_t total_sec;
    uint16_t remain_sec;
    uint8_t dur_idx;         /* 0=15m, 1=25m, 2=45m */
    uint8_t focus;
    bool running;
    bool is_break;
} focus_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *level_lbl;
    lv_obj_t *rank_lbl;
    lv_obj_t *xp_bar;
    lv_obj_t *xp_lbl;
    lv_obj_t *streak_lbl;
    lv_obj_t *badges[4];
} profile_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *badge;
    lv_obj_t *badge_text;
    lv_obj_t *title;
    lv_obj_t *subtitle;
    lv_obj_t *spinner;
    lv_obj_t *steps_card;
    lv_obj_t *step1;
    lv_obj_t *step2;
    lv_obj_t *step3;
    lv_obj_t *footer_hint;
} wifi_ui_t;

static lv_obj_t *s_screens[UI_SCREEN_COUNT];
static int s_active_screen = UI_SCREEN_SPLASH;
static wifi_ui_t s_wifi;
static home_ui_t s_home;
static belajar_ui_t s_belajar;
static latihan_ui_t s_latihan;
static coding_ui_t s_coding;
static result_ui_t s_result;
static voice_ui_t s_voice;
static pairing_ui_t s_pairing;
static focus_ui_t s_focus;
static profile_ui_t s_profile;
static companion_ui_t s_companion;
static lv_timer_t *s_splash_timer;

static lv_style_t s_style_screen;
static lv_style_t s_style_card;
static lv_style_t s_style_focus;
static lv_style_t s_style_header;
static bool s_styles_ready;

static void create_styles(void);
static lv_obj_t *screen_create(void);
static lv_obj_t *label_create(lv_obj_t *parent, const char *text,
                              const lv_font_t *font, lv_color_t color);
static lv_obj_t *header_create(lv_obj_t *parent, const char *title,
                               const char *right_text, bool show_back);
static lv_obj_t *card_create(lv_obj_t *parent, int x, int y, int width, int height);
static void set_focus(lv_obj_t *obj, bool focused);
static void update_home_focus(void);
static void update_belajar_catalog(void);
static void update_latihan_focus(void);
static void coding_render_editor(void);
static void coding_handle_ok(void);
static bool coding_undo(void);
static void update_coding_focus(void);
static void update_result_focus(void);
static void update_voice_focus(void);
static void update_setting_focus(void);
static void update_focus_screen(void);
static void apply_pixel_theme(uint8_t theme_idx);
static void setting_hw_ping(const char *key_name, int dx, int dy);
static void create_splash(void);
static void create_home(void);
static void create_belajar(void);
static void create_latihan(void);
static void create_coding(void);
static void create_result(void);
static void create_voice(void);
static void create_pairing(void);
static void create_focus(void);
static void create_profile(void);
static void create_companion_overlay(void);
static void create_wifi(void);
static void splash_done_cb(lv_timer_t *timer);
static void feedback_done_cb(lv_timer_t *timer);
static void wave_anim_exec(void *obj, int32_t value);
static void start_voice_animation(bool enabled);
static bool status_connected(const char *status);

void on_splash_finished(void) __attribute__((weak));
bool on_mode_selected(int mode) __attribute__((weak));
void on_belajar_select(int material_index) __attribute__((weak));
void on_belajar_retry(void) __attribute__((weak));
void on_belajar_page(int delta) __attribute__((weak));
void on_latihan_answer(int option_index) __attribute__((weak));
void on_coding_run(const char *code) __attribute__((weak));
void on_coding_next(void) __attribute__((weak));
bool on_result_action(bool coding, ui_result_action_t action) __attribute__((weak));
void on_result_review_page(bool coding, int delta) __attribute__((weak));
void on_voice_action(bool vision) __attribute__((weak));
void on_camera_preview_toggle(bool active) __attribute__((weak));
void on_setting_action(int action) __attribute__((weak));
void on_setting_volume_changed(int volume) __attribute__((weak));
void on_setting_test_speaker(void) __attribute__((weak));

void on_splash_finished(void) { }
bool on_mode_selected(int mode) { (void)mode; return true; }
void on_belajar_select(int material_index) { (void)material_index; }
void on_belajar_retry(void) { }
void on_belajar_page(int delta) { (void)delta; }
void on_latihan_answer(int option_index) { (void)option_index; }
void on_coding_run(const char *code) { (void)code; }
void on_coding_next(void) { }
bool on_result_action(bool coding, ui_result_action_t action) {
    (void)coding; (void)action; return true;
}
void on_result_review_page(bool coding, int delta) { (void)coding; (void)delta; }
void on_voice_action(bool vision) { (void)vision; }
void on_camera_preview_toggle(bool active) { (void)active; }
void on_setting_action(int action) { (void)action; }
void on_setting_volume_changed(int volume) { (void)volume; }
void on_setting_test_speaker(void) { }

/* Initialize reusable styles and create all screens once. */
void ui_init(void) {
    create_styles();
    create_splash();
    create_wifi();
    create_home();
    create_belajar();
    create_latihan();
    create_coding();
    create_result();
    create_voice();
    create_pairing();
    create_focus();
    create_profile();
    create_companion_overlay();

    ui_show_screen(UI_SCREEN_SPLASH);
    /* Mode Desain: Splash tetap tampil (tidak otomatis tertutup dalam 2 detik) */
    if (s_splash_timer) {
        lv_timer_delete(s_splash_timer);
        s_splash_timer = NULL;
    }
}

/* Show a pre-created screen and stop animations that are not visible. */
void ui_show_screen(int screen_id) {
    if (screen_id < 0 || screen_id >= UI_SCREEN_COUNT || !s_screens[screen_id]) return;

    if (s_active_screen != screen_id && s_active_screen >= 0) {
        /* Directional snappy transition (220ms): slide left into app, right back to Home */
        lv_screen_load_anim_t dir = (screen_id == UI_SCREEN_HOME)
                                  ? LV_SCREEN_LOAD_ANIM_MOVE_RIGHT
                                  : LV_SCREEN_LOAD_ANIM_MOVE_LEFT;
        lv_screen_load_anim(s_screens[screen_id], dir, 220, 0, false);
    } else {
        lv_screen_load(s_screens[screen_id]);
    }
    lv_obj_invalidate(s_screens[screen_id]);
    s_active_screen = screen_id;
    if (screen_id == UI_SCREEN_SPLASH) {
        nara_ui_play_splash_anim();
    }
    start_voice_animation(screen_id == UI_SCREEN_VOICE && s_voice.state == UI_VOICE_LISTENING);
}

int ui_get_active_screen(void) {
    return s_active_screen;
}

void ui_home_set_status(bool wifi_connected, bool mqtt_connected) {
    lv_obj_set_style_bg_color(s_home.wifi_dot, wifi_connected ? C_MINT : C_RED, 0);
    lv_obj_set_style_bg_color(s_home.mqtt_dot, mqtt_connected ? C_MINT : C_RED, 0);
    if (s_home.wifi_icon) {
        lv_obj_set_style_text_color(s_home.wifi_icon, wifi_connected ? C_BLUE_SOFT : C_MUTED, 0);
    }
}

void ui_home_set_battery(int percent) {
    if (!s_home.battery_icon || !s_home.battery_text) return;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    const char *sym = LV_SYMBOL_BATTERY_FULL;
    lv_color_t col = C_MINT;
    if (percent <= 15) {
        sym = LV_SYMBOL_BATTERY_EMPTY;
        col = C_RED;
    } else if (percent <= 40) {
        sym = LV_SYMBOL_BATTERY_1;
        col = C_PINK;
    } else if (percent <= 65) {
        sym = LV_SYMBOL_BATTERY_2;
        col = C_YELLOW;
    } else if (percent <= 85) {
        sym = LV_SYMBOL_BATTERY_3;
        col = C_MINT;
    }
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", percent);
    lv_label_set_text(s_home.battery_icon, sym);
    lv_obj_set_style_text_color(s_home.battery_icon, col, 0);
    lv_label_set_text(s_home.battery_text, buf);
}

/* Move vertically in the 2x2 home/question grids. */
void ui_handle_key_up(void) {
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.focus >= 4U) {
                s_home.focus = (uint8_t)(s_home.focus - 4U);
            } else {
                s_home.focus = (s_home.focus >= 3U) ? 6U : (uint8_t)(4U + s_home.focus);
            }
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                s_belajar.selected = (s_belajar.selected + s_belajar.count - 1U) % s_belajar.count;
                update_belajar_catalog();
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            if (s_latihan.option_count > 2) {
                s_latihan.focus = (s_latihan.focus + 2U) % s_latihan.option_count;
            }
            update_latihan_focus();
            break;
        case UI_SCREEN_CODING:
            if (!lv_obj_has_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN) ||
                !lv_obj_has_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN) ||
                !s_coding.ready) break;
            {
                uint8_t row = s_coding.focus / 2U;
                uint8_t col = s_coding.focus % 2U;
                row = (row + 2U) % 3U;
                uint8_t next = row * 2U + col;
                if (next < 4U && next >= s_coding.block_count) {
                    next = s_coding.block_count > 0 ? s_coding.block_count - 1U : 4U;
                }
                s_coding.focus = next;
            }
            update_coding_focus();
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            if (!s_result.reviewing) {
                s_result.focus = (s_result.focus + 2U) % 3U;
                update_result_focus();
            }
            break;
        case UI_SCREEN_VOICE:
            if (s_voice.state == UI_VOICE_IDLE || s_voice.state == UI_VOICE_ERROR) {
                s_voice.selected_mode = (s_voice.selected_mode + 1U) % 3U;
                update_voice_focus();
            }
            break;
        case UI_SCREEN_PAIRING:
            if (!s_pairing.in_panel) {
                s_pairing.active_tab = (s_pairing.active_tab + 3U) % 4U;
                s_pairing.sub_focus = 0;
                update_setting_focus();
            } else if (s_pairing.active_tab == 3U) {
                setting_hw_ping("UP", 0, -18);
            } else {
                uint8_t max_sub = (s_pairing.active_tab == 0U) ? 2U : 3U;
                s_pairing.sub_focus = (s_pairing.sub_focus + max_sub - 1U) % max_sub;
                update_setting_focus();
            }
            break;
        case UI_SCREEN_FOCUS:
            s_focus.focus = (s_focus.focus + 2U) % 3U;
            update_focus_screen();
            break;
        default:
            break;
    }
}

void ui_handle_key_down(void) {
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.focus < 4U) {
                s_home.focus = (s_home.focus >= 3U) ? 6U : (uint8_t)(4U + s_home.focus);
            } else {
                s_home.focus = (uint8_t)(s_home.focus - 4U);
            }
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                s_belajar.selected = (s_belajar.selected + 1U) % s_belajar.count;
                update_belajar_catalog();
            }
            break;
        case UI_SCREEN_LATIHAN:
            ui_handle_key_up();
            break;
        case UI_SCREEN_CODING:
            if (!lv_obj_has_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN) ||
                !lv_obj_has_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN) ||
                !s_coding.ready) break;
            {
                uint8_t row = s_coding.focus / 2U;
                uint8_t col = s_coding.focus % 2U;
                row = (row + 1U) % 3U;
                uint8_t next = row * 2U + col;
                if (next < 4U && next >= s_coding.block_count) {
                    next = 4U + col;
                }
                s_coding.focus = next;
            }
            update_coding_focus();
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            if (!s_result.reviewing) {
                s_result.focus = (s_result.focus + 1U) % 3U;
                update_result_focus();
            }
            break;
        case UI_SCREEN_VOICE:
            if (s_voice.state == UI_VOICE_IDLE || s_voice.state == UI_VOICE_ERROR) {
                s_voice.selected_mode = (s_voice.selected_mode + 1U) % 3U;
                update_voice_focus();
            }
            break;
        case UI_SCREEN_PAIRING:
            if (!s_pairing.in_panel) {
                s_pairing.active_tab = (s_pairing.active_tab + 1U) % 4U;
                s_pairing.sub_focus = 0;
                update_setting_focus();
            } else if (s_pairing.active_tab == 3U) {
                setting_hw_ping("DOWN", 0, 18);
            } else {
                uint8_t max_sub = (s_pairing.active_tab == 0U) ? 2U : 3U;
                s_pairing.sub_focus = (s_pairing.sub_focus + 1U) % max_sub;
                update_setting_focus();
            }
            break;
        case UI_SCREEN_FOCUS:
            s_focus.focus = (s_focus.focus + 1U) % 3U;
            update_focus_screen();
            break;
        default:
            break;
    }
}

/* Move focus or content to the previous item. */
void ui_handle_key_left(void) {
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.focus < 4U) s_home.focus = (s_home.focus + 3U) % 4U;
            else s_home.focus = (uint8_t)(4U + ((s_home.focus - 4U + 2U) % 3U));
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_READER) on_belajar_page(-1);
            else if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                uint8_t step = s_belajar.selected >= UI_CATALOG_ROWS ? UI_CATALOG_ROWS : s_belajar.selected;
                s_belajar.selected -= step;
                update_belajar_catalog();
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            if (s_latihan.option_count > 0) {
                s_latihan.focus = (s_latihan.focus + s_latihan.option_count - 1U) %
                                  s_latihan.option_count;
            }
            update_latihan_focus();
            break;
        case UI_SCREEN_CODING:
            if (!lv_obj_has_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN) ||
                !lv_obj_has_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN) ||
                !s_coding.ready) break;
            {
                uint8_t next = s_coding.focus ^ 1U;
                if (next < 4U && next >= s_coding.block_count) {
                    next = s_coding.focus;
                }
                s_coding.focus = next;
            }
            update_coding_focus();
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            if (s_result.reviewing) on_result_review_page(s_result.coding, -1);
            else {
                s_result.focus = (s_result.focus + 2U) % 3U;
                update_result_focus();
            }
            break;
        case UI_SCREEN_VOICE:
            if (s_voice.state == UI_VOICE_IDLE || s_voice.state == UI_VOICE_ERROR) {
                s_voice.selected_mode = (s_voice.selected_mode + 1U) % 3U;
                update_voice_focus();
            }
            break;
        case UI_SCREEN_PAIRING:
            if (s_pairing.in_panel) {
                if (s_pairing.active_tab == 1U && s_pairing.sub_focus == 0U) {
                    if (s_pairing.volume >= 10U) s_pairing.volume -= 10U;
                    else s_pairing.volume = 0U;
                    on_setting_volume_changed(s_pairing.volume);
                    update_setting_focus();
                } else if (s_pairing.active_tab == 3U) {
                    setting_hw_ping("LEFT", -18, 0);
                } else {
                    s_pairing.in_panel = false;
                    update_setting_focus();
                }
            }
            break;
        case UI_SCREEN_FOCUS:
            s_focus.focus = (s_focus.focus + 2U) % 3U;
            update_focus_screen();
            break;
        default:
            break;
    }
}

/* Activate the focused item on the current screen. */
void ui_handle_key_ok(void) {
    if (s_companion.panel && !lv_obj_has_flag(s_companion.panel, LV_OBJ_FLAG_HIDDEN)) {
        ui_companion_hide_speak();
        return;
    }
    switch (s_active_screen) {
        case UI_SCREEN_SPLASH:
            nara_ui_splash_exit_slide();
            break;
        case UI_SCREEN_HOME:
            if (s_home.focus == UI_MODE_FOCUS) {
                ui_show_screen(UI_SCREEN_FOCUS);
                break;
            }
            if (s_home.focus == UI_MODE_PROFILE) {
                ui_show_screen(UI_SCREEN_PROFILE);
                break;
            }
            if (s_home.focus == UI_MODE_SETTING) {
                s_pairing.in_panel = false;
                update_setting_focus();
                ui_show_screen(UI_SCREEN_PAIRING);
                break;
            }
            if (!on_mode_selected(s_home.focus)) break;
            if (s_home.focus == UI_MODE_BELAJAR) ui_show_screen(UI_SCREEN_BELAJAR);
            else if (s_home.focus == UI_MODE_LATIHAN) ui_show_screen(UI_SCREEN_LATIHAN);
            else if (s_home.focus == UI_MODE_CODING) ui_show_screen(UI_SCREEN_CODING);
            else if (s_home.focus == UI_MODE_VOICE) ui_show_screen(UI_SCREEN_VOICE);
            else ui_show_screen(UI_SCREEN_PAIRING);
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                on_belajar_select(s_belajar.selected);
            } else if (s_belajar.view == BELAJAR_VIEW_ERROR) {
                on_belajar_retry();
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (s_latihan.option_count > 0 &&
                lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) {
                on_latihan_answer(s_latihan.focus);
            }
            break;
        case UI_SCREEN_CODING:
            coding_handle_ok();
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            if (s_result.reviewing) break;
            if (!on_result_action(s_result.coding, (ui_result_action_t)s_result.focus)) break;
            if (s_result.focus == UI_RESULT_RETRY)
                ui_show_screen(s_result.coding ? UI_SCREEN_CODING : UI_SCREEN_LATIHAN);
            else if (s_result.focus == UI_RESULT_HOME) ui_show_screen(UI_SCREEN_HOME);
            break;
        case UI_SCREEN_VOICE:
            if (s_voice.viewfinder_open) {
                /* Snap photo from live viewfinder & run Vision AI */
                ui_voice_set_viewfinder(false, NULL);
                on_camera_preview_toggle(false);
                on_voice_action(true);
            } else if (s_voice.state == UI_VOICE_IDLE || s_voice.state == UI_VOICE_ERROR) {
                if (s_voice.selected_mode > 0) {
                    const char *mlbl = (s_voice.selected_mode == 1) ? "FOTO SOAL" : "KOMPONEN";
                    ui_voice_set_viewfinder(true, mlbl);
                    on_camera_preview_toggle(true);
                } else {
                    on_voice_action(false);
                }
            }
            break;
        case UI_SCREEN_PAIRING:
            if (!s_pairing.in_panel) {
                s_pairing.in_panel = true;
                s_pairing.sub_focus = 0;
                update_setting_focus();
            } else if (s_pairing.active_tab == 0U) {
                on_setting_action(s_pairing.sub_focus);
            } else if (s_pairing.active_tab == 1U) {
                if (s_pairing.sub_focus == 0U) {
                    s_pairing.volume = (s_pairing.volume >= 100U) ? 20U : (uint8_t)(s_pairing.volume + 20U);
                    on_setting_volume_changed(s_pairing.volume);
                } else if (s_pairing.sub_focus == 1U) {
                    s_pairing.voice_idx = (s_pairing.voice_idx + 1U) % 4U;
                } else {
                    lv_label_set_text(s_pairing.audio_status, "Beep! Speaker aktif");
                    on_setting_test_speaker();
                }
                update_setting_focus();
            } else if (s_pairing.active_tab == 2U) {
                s_pairing.theme_idx = s_pairing.sub_focus;
                apply_pixel_theme(s_pairing.theme_idx);
                update_setting_focus();
            } else if (s_pairing.active_tab == 3U) {
                setting_hw_ping("OK (A)", 0, 0);
            }
            break;
        case UI_SCREEN_FOCUS:
            if (s_focus.focus == 0U) {
                s_focus.running = !s_focus.running;
            } else if (s_focus.focus == 1U) {
                static const uint16_t mins[3] = {15, 25, 45};
                s_focus.dur_idx = (s_focus.dur_idx + 1U) % 3U;
                s_focus.running = false;
                s_focus.is_break = false;
                s_focus.total_sec = (uint16_t)(mins[s_focus.dur_idx] * 60U);
                s_focus.remain_sec = s_focus.total_sec;
            } else {
                s_focus.running = false;
                s_focus.is_break = false;
                s_focus.remain_sec = s_focus.total_sec;
            }
            update_focus_screen();
            break;
        default:
            break;
    }
}

/* B/Back always returns one level to Home; Home itself remains stable. */
void ui_handle_key_back(void) {
    if (s_companion.panel && !lv_obj_has_flag(s_companion.panel, LV_OBJ_FLAG_HIDDEN)) {
        ui_companion_hide_speak();
        return;
    }
    if (s_active_screen == UI_SCREEN_BELAJAR && s_belajar.view == BELAJAR_VIEW_READER) {
        s_belajar.view = BELAJAR_VIEW_CATALOG;
        lv_obj_add_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_belajar.catalog, LV_OBJ_FLAG_HIDDEN);
        update_belajar_catalog();
        return;
    }
    if (s_active_screen == UI_SCREEN_LATIHAN_RESULT && s_result.reviewing) {
        s_result.reviewing = false;
        lv_obj_add_flag(s_result.review, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_result.summary, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (s_active_screen == UI_SCREEN_VOICE && s_voice.viewfinder_open) {
        ui_voice_set_viewfinder(false, NULL);
        on_camera_preview_toggle(false);
        return;
    }
    if (s_active_screen == UI_SCREEN_PAIRING && s_pairing.in_panel) {
        s_pairing.in_panel = false;
        update_setting_focus();
        return;
    }
    if (s_active_screen == UI_SCREEN_CODING) {
        if (!lv_obj_has_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_add_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN);
            if (s_coding.feedback_passed) {
                on_coding_next();
            }
            return;
        }
        if (s_coding.ready && coding_undo()) {
            return;
        }
    }
    if (s_active_screen != UI_SCREEN_SPLASH && s_active_screen != UI_SCREEN_HOME) {
        ui_show_screen(UI_SCREEN_HOME);
    }
}

/* Move focus or content to the next item. */
void ui_handle_key_right(void) {
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.focus < 4U) s_home.focus = (s_home.focus + 1U) % 4U;
            else s_home.focus = (uint8_t)(4U + ((s_home.focus - 4U + 1U) % 3U));
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_READER) on_belajar_page(1);
            else if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                int next = s_belajar.selected + UI_CATALOG_ROWS;
                s_belajar.selected = next < s_belajar.count ? next : s_belajar.count - 1;
                update_belajar_catalog();
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            if (s_latihan.option_count > 0) {
                s_latihan.focus = (s_latihan.focus + 1U) % s_latihan.option_count;
            }
            update_latihan_focus();
            break;
        case UI_SCREEN_CODING:
            if (!lv_obj_has_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN) ||
                !lv_obj_has_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN) ||
                !s_coding.ready) break;
            {
                uint8_t next = s_coding.focus ^ 1U;
                if (next < 4U && next >= s_coding.block_count) {
                    next = s_coding.focus;
                }
                s_coding.focus = next;
            }
            update_coding_focus();
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            if (s_result.reviewing) on_result_review_page(s_result.coding, 1);
            else {
                s_result.focus = (s_result.focus + 1U) % 3U;
                update_result_focus();
            }
            break;
        case UI_SCREEN_VOICE:
            if (s_voice.state == UI_VOICE_IDLE || s_voice.state == UI_VOICE_ERROR) {
                s_voice.selected_mode = (s_voice.selected_mode + 1U) % 3U;
                update_voice_focus();
            }
            break;
        case UI_SCREEN_PAIRING:
            if (!s_pairing.in_panel) {
                s_pairing.in_panel = true;
                s_pairing.sub_focus = 0;
                update_setting_focus();
            } else if (s_pairing.active_tab == 1U && s_pairing.sub_focus == 0U) {
                if (s_pairing.volume <= 90U) s_pairing.volume += 10U;
                else s_pairing.volume = 100U;
                on_setting_volume_changed(s_pairing.volume);
                update_setting_focus();
            } else if (s_pairing.active_tab == 3U) {
                setting_hw_ping("RIGHT", 18, 0);
            }
            break;
        case UI_SCREEN_FOCUS:
            s_focus.focus = (s_focus.focus + 1U) % 3U;
            update_focus_screen();
            break;
        default:
            break;
    }
}

/* Update the current learning page and progress indicator. */
void ui_belajar_set_catalog(const char *const titles[], int count) {
    if (count < 0) count = 0;
    if (count > UI_MAX_MATERIALS) count = UI_MAX_MATERIALS;
    s_belajar.count = (uint8_t)count;
    s_belajar.selected = 0;
    s_belajar.first = 0;
    s_belajar.view = count > 0 ? BELAJAR_VIEW_CATALOG : BELAJAR_VIEW_ERROR;
    for (int i = 0; i < count; ++i) {
        snprintf(s_belajar.titles[i], sizeof(s_belajar.titles[i]), "%.43s",
                 titles && titles[i] ? titles[i] : "Materi tanpa judul");
    }
    lv_obj_add_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_belajar.catalog, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_belajar.catalog_status,
                      count > 0 ? "SD | Pilih materi untuk mulai" : "Belum ada materi tersedia");
    if (count > 0) update_belajar_catalog();
}

void ui_belajar_show_loading(const char *message) {
    s_belajar.view = BELAJAR_VIEW_LOADING;
    lv_obj_add_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_belajar.catalog, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_belajar.catalog_status, message ? message : "Memuat materi...");
    lv_label_set_text(s_belajar.catalog_meta, "Mohon tunggu");
    for (int i = 0; i < UI_CATALOG_ROWS; ++i)
        lv_obj_add_flag(s_belajar.catalog_rows[i], LV_OBJ_FLAG_HIDDEN);
}

void ui_belajar_show_error(const char *message) {
    s_belajar.view = BELAJAR_VIEW_ERROR;
    lv_obj_add_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_belajar.catalog, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_belajar.catalog_status, message ? message : "Materi tidak tersedia.");
    lv_label_set_text(s_belajar.catalog_meta, "A: coba lagi  |  B: kembali");
    for (int i = 0; i < UI_CATALOG_ROWS; ++i)
        lv_obj_add_flag(s_belajar.catalog_rows[i], LV_OBJ_FLAG_HIDDEN);
}

void ui_belajar_set_content(const char *title, const char *summary,
                            int page, int total_pages) {
    char page_text[32];
    if (page < 1) page = 1;
    if (total_pages < 1) total_pages = 1;
    if (page > total_pages) page = total_pages;

    s_belajar.view = BELAJAR_VIEW_READER;
    lv_obj_add_flag(s_belajar.catalog, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);

    lv_label_set_text(s_belajar.title, title ? title : "Materi NARA");
    lv_label_set_text(s_belajar.summary, summary ? summary : "Konten materi belum tersedia.");
    snprintf(page_text, sizeof(page_text), "Halaman %d/%d", page, total_pages);
    lv_label_set_text(s_belajar.page, page_text);
    lv_bar_set_value(s_belajar.progress, (page * 100) / total_pages, LV_ANIM_ON);
}

void ui_latihan_show_loading(const char *message) {
    lv_label_set_text(s_latihan.counter, "Menyiapkan");
    lv_label_set_text(s_latihan.question, message ? message : "Memuat soal latihan...");
    s_latihan.option_count = 0;
    for (int i = 0; i < 4; ++i) {
        lv_obj_add_flag(s_latihan.options[i], LV_OBJ_FLAG_HIDDEN);
        set_focus(s_latihan.options[i], false);
    }
    lv_obj_add_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);
}

/* Update quiz question, choices, and counter. */
static void clip_text(char *dst, size_t dst_size, const char *src, size_t max) {
    if (!src || !*src) { dst[0] = '\0'; return; }
    size_t len = strlen(src);
    if (len <= max) { strcpy(dst, src); return; }
    memcpy(dst, src, max);
    memcpy(dst + max, "...", 4);
    (void)dst_size;
}

void ui_latihan_set_question(const char *question, const char *const options[4],
                             int question_index, int total_questions) {
    static const char *prefix[] = {"A", "B", "C", "D"};
    char counter[20];
    char option_text[64];
    char q_buf[80];
    char o_buf[24];

    snprintf(counter, sizeof(counter), "Soal %d/%d", question_index, total_questions);
    lv_label_set_text(s_latihan.counter, counter);

    clip_text(q_buf, sizeof(q_buf), question ? question : "Pertanyaan belum tersedia.", 56);
    lv_label_set_text(s_latihan.question, q_buf);
    s_latihan.option_count = 0;
    for (int i = 0; i < 4; ++i) {
        const bool available = options && options[i] && options[i][0];
        if (available) s_latihan.option_count++;
        if (available) lv_obj_remove_flag(s_latihan.options[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_latihan.options[i], LV_OBJ_FLAG_HIDDEN);
        clip_text(o_buf, sizeof(o_buf), available ? options[i] : "-", 18);
        snprintf(option_text, sizeof(option_text), "%s. %s", prefix[i], o_buf);
        lv_label_set_text(s_latihan.option_labels[i], option_text);
    }
    s_latihan.focus = 0;
    update_latihan_focus();
    lv_obj_add_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);
}

void ui_latihan_show_error(const char *message) {
    lv_label_set_text(s_latihan.counter, "Tidak tersedia");
    lv_label_set_text(s_latihan.question, message ? message : "Soal belum tersedia.");
    s_latihan.option_count = 0;
    s_latihan.focus = 0;
    for (int i = 0; i < 4; ++i) {
        lv_obj_add_flag(s_latihan.options[i], LV_OBJ_FLAG_HIDDEN);
        set_focus(s_latihan.options[i], false);
    }
    lv_obj_add_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);
}

/* Display an answer overlay for one second. */
void ui_latihan_show_feedback(bool correct) {
    lv_obj_set_style_bg_color(s_latihan.feedback, correct ? C_MINT_SOFT : C_PINK_SOFT, 0);
    lv_obj_set_style_border_color(s_latihan.feedback, correct ? C_MINT : C_PINK, 0);
    lv_obj_set_style_text_color(s_latihan.feedback_text, correct ? C_MINT : C_PINK, 0);
    lv_label_set_text(s_latihan.feedback_text, correct ? LV_SYMBOL_OK "  BENAR!" : LV_SYMBOL_CLOSE "  COBA LAGI");
    lv_obj_remove_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);

    if (s_latihan.feedback_timer) lv_timer_delete(s_latihan.feedback_timer);
    s_latihan.feedback_timer = lv_timer_create(feedback_done_cb, UI_FEEDBACK_MS, NULL);
    if (s_latihan.feedback_timer) lv_timer_set_repeat_count(s_latihan.feedback_timer, 1);
}

static void show_result(int score, int total, bool coding) {
    char value[24], percent_text[16], message[64];
    int percent = total > 0 ? score * 100 / total : 0;
    snprintf(value, sizeof(value), "%d benar dari %d", score, total);
    snprintf(percent_text, sizeof(percent_text), "%d%%", percent);
    if (percent >= 90) snprintf(message, sizeof(message), "Luar biasa! Kamu sudah menguasainya.");
    else if (percent >= 70) snprintf(message, sizeof(message), "Bagus! Sedikit lagi menuju sempurna.");
    else snprintf(message, sizeof(message), "Tetap semangat. Buka review lalu coba lagi.");
    lv_label_set_text(s_result.score, value);
    lv_label_set_text(s_result.percent, percent_text);
    lv_label_set_text(s_result.message, message);
    lv_bar_set_value(s_result.progress, percent, LV_ANIM_ON);
    s_result.focus = 0;
    s_result.coding = coding;
    s_result.reviewing = false;
    lv_obj_add_flag(s_result.review, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_result.summary, LV_OBJ_FLAG_HIDDEN);
    update_result_focus();
    ui_show_screen(UI_SCREEN_LATIHAN_RESULT);
}

/* Update the score and open the result screen. */
void ui_latihan_show_result(int score, int total) {
    show_result(score, total, false);
}

void ui_coding_show_result(int score, int total) {
    show_result(score, total, true);
}

void ui_result_set_review(const char *question, const char *answer,
                          const char *correct_answer, const char *explanation,
                          int index, int total) {
    char counter[32], answer_text[96];
    snprintf(counter, sizeof(counter), "PEMBAHASAN %d/%d", index, total);
    snprintf(answer_text, sizeof(answer_text), "Jawabanmu: %s\nBenar: %s",
             answer ? answer : "-", correct_answer ? correct_answer : "-");
    lv_label_set_text(s_result.review_counter, counter);
    lv_label_set_text(s_result.review_question, question ? question : "Pertanyaan tidak tersedia");
    lv_label_set_text(s_result.review_answer, answer_text);
    lv_label_set_text(s_result.review_explanation,
                      explanation ? explanation : "Belum ada penjelasan.");
    s_result.reviewing = true;
    lv_obj_add_flag(s_result.summary, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_result.review, LV_OBJ_FLAG_HIDDEN);
}

/* Switch voice text and waveform animation state. */
void ui_voice_set_state(ui_voice_state_t state) {
    s_voice.state = state;
    bool busy = state != UI_VOICE_IDLE && state != UI_VOICE_ERROR;
    for (int i = 0; i < 7; ++i) {
        if (busy) lv_obj_clear_flag(s_voice.wave[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_voice.wave[i], LV_OBJ_FLAG_HIDDEN);
    }

    if (state == UI_VOICE_LISTENING) {
        lv_label_set_text(s_voice.status, "Mendengarkan suaramu...");
    } else if (state == UI_VOICE_CAPTURING) {
        lv_label_set_text(s_voice.status, "Mengambil foto kamera...");
    } else if (state == UI_VOICE_ANSWERING) {
        lv_label_set_text(s_voice.status, "NARA sedang berpikir...");
    } else if (state == UI_VOICE_PLAYING) {
        lv_label_set_text(s_voice.status, "NARA menjawab...");
    } else if (state == UI_VOICE_ERROR) {
        lv_label_set_text(s_voice.status, "Gagal. Pilih mode lalu tekan A untuk coba lagi.");
    } else {
        lv_label_set_text(s_voice.status, "Pilih mode di atas, lalu tekan [A]");
    }
    start_voice_animation(s_active_screen == UI_SCREEN_VOICE && state == UI_VOICE_LISTENING);
    if (!busy) update_voice_focus();
}

void ui_voice_select_mode(bool vision) {
    s_voice.selected_mode = vision ? 1 : 0;
    update_voice_focus();
}

bool ui_voice_vision_selected(void) {
    return s_voice.selected_mode > 0;
}

int ui_voice_get_mode(void) {
    return (int)s_voice.selected_mode;
}

/* Append a WeChat-style chat bubble (right=user mint, left=NARA cream). */
void ui_voice_add_bubble(bool is_user, const char *text) {
    if (!s_voice.chat_list || !text || !text[0]) return;

    while (lv_obj_get_child_count(s_voice.chat_list) >= 8U) {
        lv_obj_t *oldest = lv_obj_get_child(s_voice.chat_list, 0);
        if (oldest) lv_obj_delete(oldest);
        else break;
    }

    lv_obj_t *row = lv_obj_create(s_voice.chat_list);
    lv_obj_remove_style_all(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_layout(row, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row,
                          is_user ? LV_FLEX_ALIGN_END : LV_FLEX_ALIGN_START,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *bubble = lv_obj_create(row);
    lv_obj_remove_style_all(bubble);
    lv_obj_set_width(bubble, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(bubble, 316, 0);
    lv_obj_set_height(bubble, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(bubble, is_user ? C_MINT : C_WHITE, 0);
    lv_obj_set_style_bg_opa(bubble, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bubble, is_user ? C_MINT_DARK : C_BLUE, 0);
    lv_obj_set_style_border_width(bubble, 2, 0);
    lv_obj_set_style_radius(bubble, 14, 0);
    lv_obj_set_style_pad_hor(bubble, 10, 0);
    lv_obj_set_style_pad_ver(bubble, 6, 0);
    lv_obj_clear_flag(bubble, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *lbl = label_create(bubble, text, LV_FONT_DEFAULT,
                                 is_user ? C_PURE_WHITE : C_TEXT);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_max_width(lbl, 292, 0);

    s_voice.has_answer = true;
    lv_obj_update_layout(s_voice.chat_list);
    lv_obj_scroll_to_y(s_voice.chat_list, LV_COORD_MAX, LV_ANIM_ON);
}

void ui_voice_clear_chat(void) {
    if (!s_voice.chat_list) return;
    lv_obj_clean(s_voice.chat_list);
    s_voice.has_answer = false;
}

void ui_voice_set_viewfinder(bool visible, const char *mode_label) {
    if (!s_voice.viewfinder) return;
    s_voice.viewfinder_open = visible;
    if (visible) {
        if (s_voice.vf_badge && mode_label && mode_label[0]) {
            lv_label_set_text(s_voice.vf_badge, mode_label);
        }
        lv_obj_clear_flag(s_voice.viewfinder, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_voice.viewfinder);
    } else {
        lv_obj_add_flag(s_voice.viewfinder, LV_OBJ_FLAG_HIDDEN);
    }
}

bool ui_voice_viewfinder_active(void) {
    return s_voice.viewfinder_open;
}

void ui_voice_update_camera_frame(const uint8_t *rgb565, uint16_t width, uint16_t height) {
    if (!s_voice.cam_img || !rgb565 || width == 0 || height == 0) return;
    s_voice.cam_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_voice.cam_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    s_voice.cam_dsc.header.flags = 0;
    s_voice.cam_dsc.header.w = width;
    s_voice.cam_dsc.header.h = height;
    s_voice.cam_dsc.header.stride = (uint32_t)width * 2U;
    s_voice.cam_dsc.data_size = (uint32_t)width * (uint32_t)height * 2U;
    s_voice.cam_dsc.data = rgb565;
    lv_image_set_src(s_voice.cam_img, &s_voice.cam_dsc);
    lv_obj_invalidate(s_voice.cam_img);
}

void ui_companion_show_speak(const char *title, const char *text) {
    if (!s_companion.panel) return;
    lv_label_set_text(s_companion.title,
                      (title && title[0]) ? title : (LV_SYMBOL_VOLUME_MAX "  NARA BERBICARA"));
    lv_label_set_text(s_companion.body, (text && text[0]) ? text : "Mendengarkan respon NARA...");
    lv_obj_clear_flag(s_companion.panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_companion.panel);
}

void ui_companion_hide_speak(void) {
    if (!s_companion.panel) return;
    lv_obj_add_flag(s_companion.panel, LV_OBJ_FLAG_HIDDEN);
}

/* Show the latest user question and AI answer as WeChat chat bubbles. */
void ui_voice_set_answer(const char *question, const char *answer) {
    if (question && question[0]) ui_voice_add_bubble(true, question);
    if (answer && answer[0]) ui_voice_add_bubble(false, answer);
    ui_voice_set_state(UI_VOICE_IDLE);
}

void ui_voice_show_error(const char *message) {
    ui_voice_add_bubble(false, message ? message : "Terjadi gangguan.");
    ui_voice_set_state(UI_VOICE_ERROR);
}

/* Format and display a six-character pairing code as XXX XXX. */
void ui_pairing_set_code(const char *code) {
    char clean[7] = {0};
    char formatted[8] = "--- ---";
    size_t out = 0;

    if (code) {
        for (size_t i = 0; code[i] && out < 6; ++i) {
            if (code[i] != ' ' && code[i] != '-') clean[out++] = code[i];
        }
    }
    if (out == 6) snprintf(formatted, sizeof(formatted), "%.3s %.3s", clean, clean + 3);
    else if (out > 0) snprintf(formatted, sizeof(formatted), "%s", clean);
    lv_label_set_text(s_pairing.code, formatted);
}

/* Update Wi-Fi and MQTT status text and colors. */
void ui_pairing_set_status(const char *wifi, const char *mqtt) {
    const bool wifi_ok = status_connected(wifi);
    const bool mqtt_ok = status_connected(mqtt);
    lv_label_set_text(s_pairing.wifi_text, wifi ? wifi : "Tidak diketahui");
    lv_label_set_text(s_pairing.mqtt_text, mqtt ? mqtt : "Tidak diketahui");
    lv_obj_set_style_bg_color(s_pairing.wifi_dot, wifi_ok ? C_MINT : C_PINK, 0);
    lv_obj_set_style_bg_color(s_pairing.mqtt_dot, mqtt_ok ? C_MINT : C_PINK, 0);
}

void ui_setting_set_device_info(const char *device_id, const char *firmware) {
    snprintf(s_pairing.device_id, sizeof(s_pairing.device_id), "%s", device_id ? device_id : "");
    snprintf(s_pairing.firmware, sizeof(s_pairing.firmware), "%s", firmware ? firmware : "");
    if (s_pairing.hw_info_lbl) {
        char info[96];
        snprintf(info, sizeof(info), "ID: %s\nFW: %s  |  LVGL 9",
                 s_pairing.device_id[0] ? s_pairing.device_id : "NARA-001",
                 s_pairing.firmware[0] ? s_pairing.firmware : "0.1.0");
        lv_label_set_text(s_pairing.hw_info_lbl, info);
    }
}

static char s_user_level[24] = "UMUM";

void ui_profile_set_stats(const char *level, int xp, int streak_days) {
    const char *lvl = (level && level[0]) ? level : s_user_level;
    snprintf(s_user_level, sizeof(s_user_level), "%s", lvl);
    if (s_home.hud_label) {
        lv_label_set_text(s_home.hud_label, lvl);
    }
    if (s_profile.level_lbl) lv_label_set_text(s_profile.level_lbl, lvl);
    if (s_profile.xp_lbl) {
        char xbuf[32];
        snprintf(xbuf, sizeof(xbuf), "%d / 200 XP", xp);
        lv_label_set_text(s_profile.xp_lbl, xbuf);
    }
    if (s_profile.xp_bar) {
        int pct = xp > 200 ? 100 : (xp < 0 ? 0 : (xp * 100) / 200);
        lv_bar_set_value(s_profile.xp_bar, pct, LV_ANIM_OFF);
    }
    if (s_profile.streak_lbl) {
        char sbuf[24];
        snprintf(sbuf, sizeof(sbuf), "STREAK %d HARI", streak_days > 0 ? streak_days : 1);
        lv_label_set_text(s_profile.streak_lbl, sbuf);
    }
}

void ui_profile_set_user(const char *name, const char *level, int xp, int streak_days) {
    const char *lvl = (level && level[0]) ? level : "UMUM";
    snprintf(s_user_level, sizeof(s_user_level), "%s", lvl);
    ui_profile_set_stats(lvl, xp, streak_days);
    if (name && name[0]) {
        if (s_profile.rank_lbl) {
            lv_label_set_text(s_profile.rank_lbl, name);
        }
        if (s_home.hud_label) {
            char hud[64];
            snprintf(hud, sizeof(hud), "%.20s | %.14s", name, lvl);
            lv_label_set_text(s_home.hud_label, hud);
        }
    }
}

void ui_wifi_set_connecting(const char *ssid, const char *status_text) {
    char sub[96];
    lv_label_set_text(s_wifi.badge_text, "MENGHUBUNGKAN WI-FI");
    lv_obj_set_style_bg_color(s_wifi.badge, C_BLUE_SOFT, 0);
    lv_obj_set_style_text_color(s_wifi.badge_text, C_BLUE, 0);
    lv_label_set_text(s_wifi.title, (ssid && ssid[0]) ? ssid : "Mencari Jaringan...");
    snprintf(sub, sizeof(sub), "%s",
             (status_text && status_text[0]) ? status_text : "Menghubungkan ke Wi-Fi & server NARA...");
    lv_label_set_text(s_wifi.subtitle, sub);
    lv_obj_clear_flag(s_wifi.spinner, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_wifi.steps_card, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_wifi.footer_hint, "Mohon tunggu sebentar...");
}

void ui_wifi_set_provisioning(const char *ap_ssid, const char *ip_addr) {
    char s1[96], s2[96];
    const char *ap = (ap_ssid && ap_ssid[0]) ? ap_ssid : "NARA-WIFI";
    const char *ip = (ip_addr && ip_addr[0]) ? ip_addr : "192.168.4.1";
    lv_label_set_text(s_wifi.badge_text, "SETUP WI-FI KONSOL");
    lv_obj_set_style_bg_color(s_wifi.badge, C_PINK_SOFT, 0);
    lv_obj_set_style_text_color(s_wifi.badge_text, C_PINK, 0);
    lv_label_set_text(s_wifi.title, "Hubungkan Konsol ke Wi-Fi");
    lv_label_set_text(s_wifi.subtitle, "Ikuti 3 langkah mudah dari HP atau laptop:");
    snprintf(s1, sizeof(s1), "1. Sambungkan ke hotspot:  %s", ap);
    snprintf(s2, sizeof(s2), "2. Buka browser:  http://%s", ip);
    lv_label_set_text(s_wifi.step1, s1);
    lv_label_set_text(s_wifi.step2, s2);
    lv_label_set_text(s_wifi.step3, "3. Pilih Wi-Fi rumah/sekolah lalu simpan");
    lv_obj_add_flag(s_wifi.spinner, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_wifi.steps_card, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(s_wifi.footer_hint, "Konsol akan otomatis lanjut setelah tersambung");
}

/* Define the Cozy Tactile 3D Game UI design system (480x320). */
static void create_styles(void) {
    if (s_styles_ready) return;

    lv_style_init(&s_style_screen);
    lv_style_set_bg_color(&s_style_screen, C_BG);
    lv_style_set_bg_grad_color(&s_style_screen, C_BG_DARK);
    lv_style_set_bg_grad_dir(&s_style_screen, LV_GRAD_DIR_VER);
    lv_style_set_bg_opa(&s_style_screen, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_screen, 0);
    lv_style_set_pad_all(&s_style_screen, 0);

    lv_style_init(&s_style_card);
    lv_style_set_bg_color(&s_style_card, C_WHITE);
    lv_style_set_bg_opa(&s_style_card, LV_OPA_COVER);
    lv_style_set_border_color(&s_style_card, C_LINE);
    lv_style_set_border_width(&s_style_card, 4);
    lv_style_set_radius(&s_style_card, UI_CARD_RADIUS);
    lv_style_set_shadow_color(&s_style_card, C_BLUE_DARK);
    lv_style_set_shadow_opa(&s_style_card, LV_OPA_COVER);
    lv_style_set_shadow_width(&s_style_card, 0);
    lv_style_set_shadow_spread(&s_style_card, 0);
    lv_style_set_shadow_offset_y(&s_style_card, 5);
    lv_style_set_pad_all(&s_style_card, 12);

    lv_style_init(&s_style_focus);
    lv_style_set_outline_color(&s_style_focus, C_YELLOW);
    lv_style_set_outline_width(&s_style_focus, UI_FOCUS_WIDTH);
    lv_style_set_outline_pad(&s_style_focus, 3);
    lv_style_set_outline_opa(&s_style_focus, LV_OPA_COVER);
    lv_style_set_transform_width(&s_style_focus, 2);
    lv_style_set_transform_height(&s_style_focus, 2);

    lv_style_init(&s_style_header);
    lv_style_set_bg_opa(&s_style_header, LV_OPA_TRANSP);
    lv_style_set_border_width(&s_style_header, 0);
    lv_style_set_pad_all(&s_style_header, 0);
    s_styles_ready = true;
}

/* Add a subtle glossy specular highlight bar across the top of a 3D button. */
static void add_gloss_shine(lv_obj_t *btn, int width, int radius) {
    lv_obj_t *shine = lv_obj_create(btn);
    lv_obj_remove_style_all(shine);
    lv_obj_set_size(shine, width, 10);
    lv_obj_align(shine, LV_ALIGN_TOP_MID, 0, -4);
    lv_obj_set_style_bg_color(shine, C_PURE_WHITE, 0);
    lv_obj_set_style_bg_opa(shine, LV_OPA_20, 0);
    lv_obj_set_style_radius(shine, radius, 0);
    lv_obj_clear_flag(shine, LV_OBJ_FLAG_CLICKABLE);
}

/* Style an object as a glossy 2-tone chunky 3D button. */
static void style_glossy_3d_btn(lv_obj_t *btn, lv_color_t top_col, lv_color_t bot_col,
                                lv_color_t shadow, int radius, int shine_w) {
    lv_obj_set_style_bg_color(btn, top_col, 0);
    lv_obj_set_style_bg_grad_color(btn, bot_col, 0);
    lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, C_PURE_WHITE, 0);
    lv_obj_set_style_border_opa(btn, LV_OPA_70, 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_radius(btn, radius, 0);
    lv_obj_set_style_shadow_color(btn, shadow, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_shadow_spread(btn, 0, 0);
    lv_obj_set_style_shadow_offset_y(btn, 5, 0);
    lv_obj_set_style_pad_all(btn, 8, 0);
    if (shine_w > 0) add_gloss_shine(btn, shine_w, radius);
}

/* Style an object as a chunky 3D pill button. */
static void style_chunky_btn(lv_obj_t *btn, lv_color_t bg, lv_color_t shadow, int radius) {
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, C_WHITE, 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_radius(btn, radius, 0);
    lv_obj_set_style_shadow_color(btn, shadow, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_shadow_spread(btn, 0, 0);
    lv_obj_set_style_shadow_offset_y(btn, 5, 0);
    lv_obj_set_style_pad_all(btn, 8, 0);
}

/* Create a full-screen non-scrollable LVGL screen with subtle ambient depth orbs. */
static lv_obj_t *screen_create(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &s_style_screen, 0);
    lv_obj_set_size(screen, UI_WIDTH, UI_HEIGHT);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    /* Subtle ambient bokeh orbs for atmospheric depth */
    lv_obj_t *orb1 = lv_obj_create(screen);
    lv_obj_remove_style_all(orb1);
    lv_obj_set_pos(orb1, -40, -50);
    lv_obj_set_size(orb1, 180, 180);
    lv_obj_set_style_radius(orb1, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(orb1, C_BLUE, 0);
    lv_obj_set_style_bg_opa(orb1, LV_OPA_20, 0);

    lv_obj_t *orb2 = lv_obj_create(screen);
    lv_obj_remove_style_all(orb2);
    lv_obj_set_pos(orb2, 350, 190);
    lv_obj_set_size(orb2, 190, 190);
    lv_obj_set_style_radius(orb2, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(orb2, C_MINT, 0);
    lv_obj_set_style_bg_opa(orb2, LV_OPA_10, 0);

    return screen;
}

static lv_obj_t *label_create(lv_obj_t *parent, const char *text,
                              const lv_font_t *font, lv_color_t color) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

/* Create a playful floating 3D header pill + round coral back badge. */
static lv_obj_t *header_create(lv_obj_t *parent, const char *title,
                               const char *right_text, bool show_back) {
    lv_obj_t *header = lv_obj_create(parent);
    lv_obj_add_style(header, &s_style_header, 0);
    lv_obj_set_pos(header, UI_MARGIN, 4);
    lv_obj_set_size(header, UI_WIDTH - UI_MARGIN * 2, UI_HEADER_HEIGHT);
    lv_obj_remove_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    if (show_back) {
        lv_obj_t *back_btn = lv_obj_create(header);
        lv_obj_remove_style_all(back_btn);
        lv_obj_set_size(back_btn, 32, 32);
        lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 0, -2);
        lv_obj_set_style_bg_color(back_btn, C_RED, 0);
        lv_obj_set_style_bg_opa(back_btn, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(back_btn, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_border_color(back_btn, C_WHITE, 0);
        lv_obj_set_style_border_width(back_btn, 2, 0);
        lv_obj_set_style_shadow_color(back_btn, C_RED_DARK, 0);
        lv_obj_set_style_shadow_opa(back_btn, LV_OPA_COVER, 0);
        lv_obj_set_style_shadow_offset_y(back_btn, 3, 0);
        lv_obj_t *back_sym = label_create(back_btn, LV_SYMBOL_LEFT, LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(back_sym);
    }

    if (strcmp(title, "NARA") == 0) {
        lv_obj_t *pill = lv_obj_create(header);
        lv_obj_remove_style_all(pill);
        lv_obj_set_size(pill, 102, 34);
        lv_obj_align(pill, LV_ALIGN_LEFT_MID, show_back ? 40 : 0, -2);
        lv_obj_set_style_bg_color(pill, C_WHITE, 0);
        lv_obj_set_style_bg_opa(pill, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(pill, C_BLUE, 0);
        lv_obj_set_style_border_width(pill, 3, 0);
        lv_obj_set_style_radius(pill, 17, 0);
        lv_obj_set_style_shadow_color(pill, C_BLUE_DARK, 0);
        lv_obj_set_style_shadow_opa(pill, LV_OPA_COVER, 0);
        lv_obj_set_style_shadow_offset_y(pill, 3, 0);
        lv_obj_t *logo_txt = label_create(pill, "NARA", FONT_20, C_TEXT);
        lv_obj_center(logo_txt);
    } else {
        lv_obj_t *pill = lv_obj_create(header);
        lv_obj_remove_style_all(pill);
        lv_obj_set_size(pill, 176, 34);
        lv_obj_align(pill, LV_ALIGN_CENTER, 0, -2);
        lv_obj_set_style_bg_color(pill, C_WHITE, 0);
        lv_obj_set_style_bg_opa(pill, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(pill, C_BLUE, 0);
        lv_obj_set_style_border_width(pill, 3, 0);
        lv_obj_set_style_radius(pill, 17, 0);
        lv_obj_set_style_shadow_color(pill, C_BLUE_DARK, 0);
        lv_obj_set_style_shadow_opa(pill, LV_OPA_COVER, 0);
        lv_obj_set_style_shadow_offset_y(pill, 3, 0);
        lv_obj_t *title_label = label_create(pill, title, FONT_20, C_TEXT);
        lv_obj_center(title_label);
    }

    if (right_text) {
        lv_obj_t *right = label_create(header, right_text, LV_FONT_DEFAULT, C_BLUE_SOFT);
        lv_obj_align(right, LV_ALIGN_RIGHT_MID, 0, -2);
    }
    return header;
}

static lv_obj_t *card_create(lv_obj_t *parent, int x, int y, int width, int height) {
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_add_style(card, &s_style_card, 0);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, width, height);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

static void set_focus(lv_obj_t *obj, bool focused) {
    if (focused) lv_obj_add_style(obj, &s_style_focus, 0);
    else lv_obj_remove_style(obj, &s_style_focus, 0);
}

static void update_home_focus(void) {
    static const char *captions[7] = {
        "Belajar  -  Baca materi & rangkuman KKA",
        "Latihan  -  Kerjakan kuis & lihat pembahasan",
        "Voice AI  -  Tanya tutor lewat suara & kamera",
        "Coding Lab  -  Susun & jalankan kode Python",
        "Mode Fokus  -  Timer belajar Pomodoro",
        "Profil Siswa  -  Level, XP & lencana belajar",
        "Pengaturan  -  Wi-Fi, suara AI, tema & hardware"
    };
    for (int i = 0; i < 7; ++i) set_focus(s_home.cards[i], i == s_home.focus);
    if (s_home.caption && s_home.focus < 7U) {
        lv_label_set_text(s_home.caption, captions[s_home.focus]);
    }
}

static void update_belajar_catalog(void) {
    if (s_belajar.count == 0) return;
    if (s_belajar.selected < s_belajar.first) s_belajar.first = s_belajar.selected;
    if (s_belajar.selected >= s_belajar.first + UI_CATALOG_ROWS)
        s_belajar.first = s_belajar.selected - UI_CATALOG_ROWS + 1;

    for (int row = 0; row < UI_CATALOG_ROWS; ++row) {
        int index = s_belajar.first + row;
        bool visible = index < s_belajar.count;
        if (visible) {
            char text[64];
            snprintf(text, sizeof(text), "%02d  %s", index + 1, s_belajar.titles[index]);
            lv_label_set_text(s_belajar.catalog_titles[row], text);
            lv_obj_clear_flag(s_belajar.catalog_rows[row], LV_OBJ_FLAG_HIDDEN);
            set_focus(s_belajar.catalog_rows[row], index == s_belajar.selected);
        } else {
            lv_obj_add_flag(s_belajar.catalog_rows[row], LV_OBJ_FLAG_HIDDEN);
        }
    }
    char meta[40];
    snprintf(meta, sizeof(meta), "Materi %d/%d  |  A: buka", s_belajar.selected + 1,
             s_belajar.count);
    lv_label_set_text(s_belajar.catalog_meta, meta);
}

static void update_latihan_focus(void) {
    for (int i = 0; i < 4; ++i) set_focus(s_latihan.options[i], i == s_latihan.focus);
}

static void update_coding_focus(void) {
    for (int i = 0; i < 4; ++i) set_focus(s_coding.options[i], i == s_coding.focus);
    set_focus(s_coding.btn_undo, s_coding.focus == 4U);
    set_focus(s_coding.btn_run, s_coding.focus == 5U);
}

static void update_result_focus(void) {
    for (int i = 0; i < 3; ++i) set_focus(s_result.buttons[i], i == s_result.focus);
}

static void update_voice_focus(void) {
    for (int i = 0; i < 3; ++i) set_focus(s_voice.mode_cards[i], i == s_voice.selected_mode);
}

static void apply_pixel_theme(uint8_t theme_idx) {
    lv_color_t top = C_BG;
    lv_color_t bot = C_BG_DARK;
    if (theme_idx == 1U) {
        /* NIGHT RPG */
        top = lv_color_hex(0x22294A);
        bot = lv_color_hex(0x13172E);
    } else if (theme_idx == 2U) {
        /* FOREST BIT */
        top = lv_color_hex(0x459A6E);
        bot = lv_color_hex(0x2A6648);
    }
    lv_style_set_bg_color(&s_style_screen, top);
    lv_style_set_bg_grad_color(&s_style_screen, bot);
    for (int i = 0; i < UI_SCREEN_COUNT; ++i) {
        if (s_screens[i]) lv_obj_report_style_change(&s_style_screen);
    }
}

static void setting_hw_ping(const char *key_name, int dx, int dy) {
    if (s_pairing.joy_dot) {
        lv_obj_align(s_pairing.joy_dot, LV_ALIGN_CENTER, dx, dy);
    }
    if (s_pairing.hw_key_lbl) {
        char msg[48];
        snprintf(msg, sizeof(msg), "KEY: %s  OK!", key_name ? key_name : "-");
        lv_label_set_text(s_pairing.hw_key_lbl, msg);
    }
}

static void update_setting_focus(void) {
    static const char *voices[4] = {"GADIS", "ARDI", "KORE", "PUCK"};
    for (int i = 0; i < 4; ++i) {
        bool active = (i == s_pairing.active_tab);
        lv_obj_set_style_bg_color(s_pairing.tabs[i],
                                  active ? C_YELLOW : C_CREAM_SOFT, 0);
        set_focus(s_pairing.tabs[i], !s_pairing.in_panel && active);
        if (active) lv_obj_clear_flag(s_pairing.panels[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_pairing.panels[i], LV_OBJ_FLAG_HIDDEN);
    }

    for (int i = 0; i < 2; ++i) {
        set_focus(s_pairing.conn_btns[i],
                  s_pairing.in_panel && s_pairing.active_tab == 0U && i == s_pairing.sub_focus);
    }
    for (int i = 0; i < 3; ++i) {
        set_focus(s_pairing.audio_rows[i],
                  s_pairing.in_panel && s_pairing.active_tab == 1U && i == s_pairing.sub_focus);
        set_focus(s_pairing.theme_btns[i],
                  s_pairing.in_panel && s_pairing.active_tab == 2U && i == s_pairing.sub_focus);
        lv_obj_set_style_bg_color(s_pairing.theme_btns[i],
                                  i == s_pairing.theme_idx ? C_MINT : C_CREAM_SOFT, 0);
    }

    lv_bar_set_value(s_pairing.vol_bar, s_pairing.volume, LV_ANIM_OFF);
    char vol_txt[16];
    snprintf(vol_txt, sizeof(vol_txt), "%u%%", (unsigned)s_pairing.volume);
    lv_label_set_text(s_pairing.vol_label, vol_txt);
    lv_label_set_text(s_pairing.voice_val, voices[s_pairing.voice_idx % 4U]);
}

static void update_focus_screen(void) {
    static const char *dur_txt[3] = {"15M", "25M", "45M"};
    char tbuf[16];
    snprintf(tbuf, sizeof(tbuf), "%02u:%02u",
             (unsigned)(s_focus.remain_sec / 60U), (unsigned)(s_focus.remain_sec % 60U));
    lv_label_set_text(s_focus.time_label, tbuf);
    int pct = s_focus.total_sec > 0
            ? (int)(((uint32_t)(s_focus.total_sec - s_focus.remain_sec) * 100U) / s_focus.total_sec)
            : 0;
    lv_bar_set_value(s_focus.bar, pct, LV_ANIM_OFF);

    lv_label_set_text(s_focus.phase_text, s_focus.is_break ? "ISTIRAHAT" : "MODE BELAJAR");
    lv_obj_set_style_bg_color(s_focus.phase_badge, s_focus.is_break ? C_MINT : C_PINK, 0);
    lv_label_set_text(s_focus.btn_start_lbl, s_focus.running ? "PAUSE" : "MULAI");
    lv_obj_set_style_bg_color(s_focus.btns[0], s_focus.running ? C_YELLOW : C_PINK, 0);
    lv_label_set_text(s_focus.btn_dur_lbl, dur_txt[s_focus.dur_idx % 3U]);
    lv_label_set_text(s_focus.status_label,
                      s_focus.running ? "TETAP FOKUS! +25 XP SAAT SELESAI"
                                      : "TEKAN MULAI UNTUK FOKUS BELAJAR");
    for (int i = 0; i < 3; ++i) set_focus(s_focus.btns[i], i == s_focus.focus);
}

static lv_obj_t *s_splash_logo_obj = NULL;
static lv_obj_t *s_splash_sub_obj = NULL;
static lv_timer_t *s_splash_auto_timer = NULL;

static void anim_opa_cb(void *var, int32_t v) {
    lv_obj_set_style_opa((lv_obj_t *)var, (lv_opa_t)v, 0);
}

static void anim_scale_cb(void *var, int32_t v) {
    lv_image_set_scale((lv_obj_t *)var, (uint32_t)v);
}

static void anim_y_cb(void *var, int32_t v) {
    lv_obj_set_y((lv_obj_t *)var, (int32_t)v);
}

static void splash_auto_exit_cb(lv_timer_t *timer);

/* Transisi KELUAR: Layar Splash swipe / ngeslide ke samping (kiri ke kanan) secara ultra-smooth */
void nara_ui_splash_exit_slide(void) {
    if (s_splash_auto_timer) {
        lv_timer_delete(s_splash_auto_timer);
        s_splash_auto_timer = NULL;
    }
    if (s_active_screen != UI_SCREEN_SPLASH) return;

    /* LV_SCREEN_LOAD_ANIM_MOVE_RIGHT: Layar splash meluncur keluar ke kanan, Home masuk dari kiri (550ms) */
    lv_screen_load_anim(s_screens[UI_SCREEN_HOME], LV_SCREEN_LOAD_ANIM_MOVE_RIGHT, 550, 0, false);
    s_active_screen = UI_SCREEN_HOME;
    on_splash_finished();
}

static void splash_auto_exit_cb(lv_timer_t *timer) {
    (void)timer;
    s_splash_auto_timer = NULL;
    nara_ui_splash_exit_slide();
}

/* Animasi MASUK: Logo mekar di tengah (fade-in + spring zoom-in) lalu subtitle meluncur naik */
void nara_ui_play_splash_anim(void) {
    if (!s_splash_logo_obj || !s_splash_sub_obj) return;

    /* Batalkan animasi sebelumnya bila sedang berjalan */
    lv_anim_delete(s_splash_logo_obj, anim_opa_cb);
    lv_anim_delete(s_splash_logo_obj, anim_scale_cb);
    lv_anim_delete(s_splash_sub_obj, anim_opa_cb);
    lv_anim_delete(s_splash_sub_obj, anim_y_cb);

    if (s_splash_auto_timer) {
        lv_timer_delete(s_splash_auto_timer);
        s_splash_auto_timer = NULL;
    }

    /* 1. Status Awal: Logo di titik tengah, mengecil dan transparan */
    lv_obj_set_style_opa(s_splash_logo_obj, LV_OPA_TRANSP, 0);
    lv_image_set_scale(s_splash_logo_obj, 150); // mulai dari skala 60%
    lv_obj_align(s_splash_logo_obj, LV_ALIGN_CENTER, 0, -18);

    /* 2. Status Awal: Subtitle di bawah agak rendah dan transparan */
    lv_obj_set_style_opa(s_splash_sub_obj, LV_OPA_TRANSP, 0);
    lv_obj_align(s_splash_sub_obj, LV_ALIGN_CENTER, 0, 48);

    /* 3. Animasi Logo Opacity: Fade in mulus (0 -> 255 dalam 800ms) */
    lv_anim_t a_logo_opa;
    lv_anim_init(&a_logo_opa);
    lv_anim_set_var(&a_logo_opa, s_splash_logo_obj);
    lv_anim_set_values(&a_logo_opa, LV_OPA_TRANSP, LV_OPA_COVER);
    lv_anim_set_duration(&a_logo_opa, 800);
    lv_anim_set_exec_cb(&a_logo_opa, anim_opa_cb);
    lv_anim_set_path_cb(&a_logo_opa, lv_anim_path_ease_out);
    lv_anim_start(&a_logo_opa);

    /* 4. Animasi Logo Zoom-In Spring Overshoot (150 -> 256 dalam 950ms) */
    lv_anim_t a_logo_scale;
    lv_anim_init(&a_logo_scale);
    lv_anim_set_var(&a_logo_scale, s_splash_logo_obj);
    lv_anim_set_values(&a_logo_scale, 150, 256);
    lv_anim_set_duration(&a_logo_scale, 950);
    lv_anim_set_exec_cb(&a_logo_scale, anim_scale_cb);
    lv_anim_set_path_cb(&a_logo_scale, lv_anim_path_overshoot);
    lv_anim_start(&a_logo_scale);

    /* 5. Animasi Subtitle Opacity: Fade in dengan delay 350ms (durasi 700ms) */
    lv_anim_t a_sub_opa;
    lv_anim_init(&a_sub_opa);
    lv_anim_set_var(&a_sub_opa, s_splash_sub_obj);
    lv_anim_set_values(&a_sub_opa, LV_OPA_TRANSP, LV_OPA_90);
    lv_anim_set_delay(&a_sub_opa, 350);
    lv_anim_set_duration(&a_sub_opa, 700);
    lv_anim_set_exec_cb(&a_sub_opa, anim_opa_cb);
    lv_anim_set_path_cb(&a_sub_opa, lv_anim_path_ease_out);
    lv_anim_start(&a_sub_opa);

    /* 6. Animasi Subtitle Slide Up: Naik perlahan (48 -> 36, delay 350ms) */
    lv_anim_t a_sub_y;
    lv_anim_init(&a_sub_y);
    lv_anim_set_var(&a_sub_y, s_splash_sub_obj);
    lv_anim_set_values(&a_sub_y, 48, 36);
    lv_anim_set_delay(&a_sub_y, 350);
    lv_anim_set_duration(&a_sub_y, 700);
    lv_anim_set_exec_cb(&a_sub_y, anim_y_cb);
    lv_anim_set_path_cb(&a_sub_y, lv_anim_path_ease_out);
    lv_anim_start(&a_sub_y);

    /* 7. Auto-trigger slide keluar ke samping setelah 2.4 detik */
    s_splash_auto_timer = lv_timer_create(splash_auto_exit_cb, 2400, NULL);
    lv_timer_set_repeat_count(s_splash_auto_timer, 1);
}

static void splash_click_event_cb(lv_event_t *e) {
    (void)e;
    /* Klik layar langsung mentrigger slide keluar ke samping */
    nara_ui_splash_exit_slide();
}

/* Build the premium Deep Navy Intro Splash screen (persis website NARA) */
static void create_splash(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_SPLASH] = screen;

    /* Background hitam pekat dasar */
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x020612), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    /* 1. Background radial gradient midnight blue bersih 480x320 */
    lv_obj_t *bg = lv_image_create(screen);
    lv_image_set_src(bg, &nara_splash_bg);
    lv_obj_align(bg, LV_ALIGN_CENTER, 0, 0);

    /* 2. Logo NARA Putih Murni Bersih (tanpa outline / glow border) */
    s_splash_logo_obj = lv_image_create(screen);
    lv_image_set_src(s_splash_logo_obj, &nara_splash_logo);
    lv_image_set_pivot(s_splash_logo_obj, 85, 24);
    lv_obj_align(s_splash_logo_obj, LV_ALIGN_CENTER, 0, -18);

    /* 3. Subtitle Monospace khas NARA */
    s_splash_sub_obj = label_create(screen, "NALAR   *   ALGORITMA   *   REKAYASA   *   AI", LV_FONT_DEFAULT, lv_color_hex(0xE2E8F0));
    lv_obj_set_style_text_letter_space(s_splash_sub_obj, 2, 0);
    lv_obj_align(s_splash_sub_obj, LV_ALIGN_CENTER, 0, 36);

    /* Klik mouse pada screen mengulang animasi */
    lv_obj_add_event_cb(screen, splash_click_event_cb, LV_EVENT_CLICKED, NULL);

    /* Jalankan animasi masuk logo */
    nara_ui_play_splash_anim();
}

/* Build the dedicated Wi-Fi Connecting & Provisioning Setup screen (480x320). */
static void create_wifi(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_WIFI] = screen;
    s_wifi.screen = screen;

    header_create(screen, "WI-FI", LV_SYMBOL_WIFI "  KONEKSI", false);

    lv_obj_t *panel = card_create(screen, 14, 54, 452, 232);

    s_wifi.badge = lv_obj_create(panel);
    lv_obj_remove_style_all(s_wifi.badge);
    lv_obj_set_size(s_wifi.badge, 210, 26);
    lv_obj_set_style_radius(s_wifi.badge, 13, 0);
    lv_obj_set_style_bg_color(s_wifi.badge, C_BLUE_SOFT, 0);
    lv_obj_set_style_bg_opa(s_wifi.badge, LV_OPA_COVER, 0);
    lv_obj_align(s_wifi.badge, LV_ALIGN_TOP_MID, 0, 2);
    s_wifi.badge_text = label_create(s_wifi.badge, "MENGHUBUNGKAN WI-FI", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_center(s_wifi.badge_text);

    s_wifi.title = label_create(panel, "Mencari Jaringan...", FONT_20, C_TEXT);
    lv_obj_align(s_wifi.title, LV_ALIGN_TOP_MID, 0, 38);

    s_wifi.subtitle = label_create(panel, "Menghubungkan ke Wi-Fi & server NARA...", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_wifi.subtitle, LV_ALIGN_TOP_MID, 0, 66);

    s_wifi.spinner = lv_spinner_create(panel);
    lv_obj_set_size(s_wifi.spinner, 58, 58);
    lv_obj_set_style_arc_color(s_wifi.spinner, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_arc_color(s_wifi.spinner, C_YELLOW, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(s_wifi.spinner, 7, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_wifi.spinner, 7, LV_PART_INDICATOR);
    lv_obj_align(s_wifi.spinner, LV_ALIGN_TOP_MID, 0, 108);

    s_wifi.steps_card = lv_obj_create(panel);
    lv_obj_remove_style_all(s_wifi.steps_card);
    lv_obj_set_pos(s_wifi.steps_card, 8, 94);
    lv_obj_set_size(s_wifi.steps_card, 404, 108);
    lv_obj_set_style_bg_color(s_wifi.steps_card, C_CREAM_SOFT, 0);
    lv_obj_set_style_bg_opa(s_wifi.steps_card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_wifi.steps_card, 14, 0);
    lv_obj_set_style_pad_all(s_wifi.steps_card, 10, 0);
    s_wifi.step1 = label_create(s_wifi.steps_card, "1. Sambungkan ke hotspot:  NARA", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_wifi.step1, 6, 4);
    s_wifi.step2 = label_create(s_wifi.steps_card, "2. Buka browser:  http://192.168.4.1", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_set_pos(s_wifi.step2, 6, 36);
    s_wifi.step3 = label_create(s_wifi.steps_card, "3. Pilih Wi-Fi rumah/sekolah lalu simpan", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_wifi.step3, 6, 68);
    lv_obj_add_flag(s_wifi.steps_card, LV_OBJ_FLAG_HIDDEN);

    s_wifi.footer_hint = label_create(screen, "Mohon tunggu sebentar...", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_align(s_wifi.footer_hint, LV_ALIGN_BOTTOM_MID, 0, -8);
}

/* Build the Clean Nintendo Switch-Style 3D Home Screen (480x320, spacious & calm). */
static void create_home(void) {
    static const char *icons[] = {LV_SYMBOL_LIST, LV_SYMBOL_EDIT, LV_SYMBOL_AUDIO, LV_SYMBOL_KEYBOARD};
    static const char *names[] = {"BELAJAR", "LATIHAN", "VOICE AI", "CODING"};
    const lv_color_t top_bg[]  = {
        lv_color_hex(0x63ABFF), lv_color_hex(0xA78BFA),
        lv_color_hex(0xFF8C5A), lv_color_hex(0x2EE0B2)
    };
    const lv_color_t bot_bg[]  = {
        lv_color_hex(0x3B7FF2), lv_color_hex(0x7B57E8),
        lv_color_hex(0xF05E32), lv_color_hex(0x11B58A)
    };
    const lv_color_t btn_sh[]  = {C_BLUE_DARK, C_PURPLE_DARK, C_PINK_DARK, C_MINT_DARK};

    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_HOME] = screen;
    s_home.screen = screen;

    /* Minimal Top Bar: NARA wordmark on left, clean status on right */
    lv_obj_t *brand = label_create(screen, "NARA", FONT_20, C_PURE_WHITE);
    lv_obj_set_pos(brand, 18, 12);

    s_home.hud_label = label_create(screen, "SMA-10", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_set_pos(s_home.hud_label, 88, 16);

    s_home.wifi_dot = lv_obj_create(screen);
    lv_obj_remove_style_all(s_home.wifi_dot);
    lv_obj_set_size(s_home.wifi_dot, 7, 7);
    lv_obj_set_style_radius(s_home.wifi_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_home.wifi_dot, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_home.wifi_dot, LV_OPA_COVER, 0);
    lv_obj_align(s_home.wifi_dot, LV_ALIGN_TOP_RIGHT, -112, 20);

    s_home.mqtt_dot = lv_obj_create(screen);
    lv_obj_remove_style_all(s_home.mqtt_dot);
    lv_obj_set_size(s_home.mqtt_dot, 7, 7);
    lv_obj_set_style_radius(s_home.mqtt_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_home.mqtt_dot, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_home.mqtt_dot, LV_OPA_COVER, 0);
    lv_obj_align(s_home.mqtt_dot, LV_ALIGN_TOP_RIGHT, -101, 20);

    s_home.wifi_icon = label_create(screen, LV_SYMBOL_WIFI, LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_align(s_home.wifi_icon, LV_ALIGN_TOP_RIGHT, -78, 16);

    s_home.battery_icon = label_create(screen, LV_SYMBOL_BATTERY_3, LV_FONT_DEFAULT, C_MINT);
    lv_obj_align(s_home.battery_icon, LV_ALIGN_TOP_RIGHT, -48, 16);

    s_home.battery_text = label_create(screen, "85%", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_align(s_home.battery_text, LV_ALIGN_TOP_RIGHT, -16, 16);

    /* Center: 4 Clean Spacious 3D Tiles in 1 Horizontal Row (Nintendo Switch style) */
    for (int i = 0; i < 4; ++i) {
        lv_obj_t *card = lv_obj_create(screen);
        lv_obj_remove_style_all(card);
        lv_obj_set_pos(card, 16 + i * 114, 62);
        lv_obj_set_size(card, 104, 132);
        lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
        style_glossy_3d_btn(card, top_bg[i], bot_bg[i], btn_sh[i], 20, 82);
        s_home.cards[i] = card;

        lv_obj_t *icon_box = lv_obj_create(card);
        lv_obj_remove_style_all(icon_box);
        lv_obj_set_size(icon_box, 52, 52);
        lv_obj_set_style_radius(icon_box, 16, 0);
        lv_obj_set_style_bg_color(icon_box, C_PURE_WHITE, 0);
        lv_obj_set_style_bg_opa(icon_box, LV_OPA_20, 0);
        lv_obj_align(icon_box, LV_ALIGN_TOP_MID, 0, 14);
        lv_obj_t *icon = label_create(icon_box, icons[i], FONT_28, C_PURE_WHITE);
        lv_obj_center(icon);

        lv_obj_t *name = label_create(card, names[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_align(name, LV_ALIGN_BOTTOM_MID, 0, -10);
    }

    /* Single Clean Contextual Caption Line for the Focused Item */
    s_home.caption = label_create(screen, "Belajar  -  Baca materi & rangkuman KKA",
                                  LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_align(s_home.caption, LV_ALIGN_TOP_MID, 0, 212);

    /* Bottom: 3 Minimal Centered Utility Pills (Fokus, Profil, Setting) */
    static const char *dock_icons[3] = {LV_SYMBOL_LOOP, LV_SYMBOL_CHARGE, LV_SYMBOL_SETTINGS};
    static const char *dock_names[3] = {"Fokus", "Profil", "Setting"};
    const lv_color_t d_bg[3]  = {lv_color_hex(0x1E3D70), lv_color_hex(0x1E3D70), lv_color_hex(0x1E3D70)};
    const lv_color_t d_sh[3]  = {lv_color_hex(0x102447), lv_color_hex(0x102447), lv_color_hex(0x102447)};
    const lv_color_t d_ic[3]  = {C_YELLOW, C_MINT, C_BLUE_SOFT};
    for (int i = 0; i < 3; ++i) {
        lv_obj_t *dock = lv_obj_create(screen);
        lv_obj_remove_style_all(dock);
        lv_obj_set_pos(dock, 72 + i * 116, 248);
        lv_obj_set_size(dock, 104, 46);
        lv_obj_remove_flag(dock, LV_OBJ_FLAG_SCROLLABLE);
        style_chunky_btn(dock, d_bg[i], d_sh[i], 23);
        lv_obj_set_style_border_color(dock, C_BLUE, 0);
        lv_obj_set_style_border_opa(dock, LV_OPA_50, 0);
        lv_obj_set_style_shadow_offset_y(dock, 3, 0);
        s_home.cards[4 + i] = dock;

        lv_obj_t *ic = label_create(dock, dock_icons[i], LV_FONT_DEFAULT, d_ic[i]);
        lv_obj_align(ic, LV_ALIGN_LEFT_MID, 8, 0);
        lv_obj_t *dl = label_create(dock, dock_names[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_align(dl, LV_ALIGN_RIGHT_MID, -8, 0);
    }

    s_home.focus = 0;
    update_home_focus();
}

/* Build the paged learning screen (480x320). */
static void create_belajar(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_BELAJAR] = screen;
    s_belajar.screen = screen;
    header_create(screen, "BELAJAR", "B: kembali", true);

    s_belajar.catalog = lv_obj_create(screen);
    lv_obj_remove_style_all(s_belajar.catalog);
    lv_obj_set_pos(s_belajar.catalog, 0, UI_HEADER_HEIGHT);
    lv_obj_set_size(s_belajar.catalog, UI_WIDTH, UI_HEIGHT - UI_HEADER_HEIGHT);
    lv_obj_remove_flag(s_belajar.catalog, LV_OBJ_FLAG_SCROLLABLE);
    s_belajar.catalog_status = label_create(s_belajar.catalog,
        "Memuat katalog materi...", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_set_pos(s_belajar.catalog_status, 14, 6);
    for (int i = 0; i < UI_CATALOG_ROWS; ++i) {
        s_belajar.catalog_rows[i] = card_create(s_belajar.catalog, 14, 30 + i * 54, 452, 46);
        s_belajar.catalog_titles[i] = label_create(s_belajar.catalog_rows[i],
            "--", LV_FONT_DEFAULT, C_TEXT);
        lv_label_set_long_mode(s_belajar.catalog_titles[i], LV_LABEL_LONG_DOT);
        lv_obj_set_width(s_belajar.catalog_titles[i], 416);
        lv_obj_center(s_belajar.catalog_titles[i]);
        lv_obj_add_flag(s_belajar.catalog_rows[i], LV_OBJ_FLAG_HIDDEN);
    }
    s_belajar.catalog_meta = label_create(s_belajar.catalog, "Mohon tunggu",
                                           LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_align(s_belajar.catalog_meta, LV_ALIGN_BOTTOM_MID, 0, -8);

    s_belajar.reader = lv_obj_create(screen);
    lv_obj_remove_style_all(s_belajar.reader);
    lv_obj_set_pos(s_belajar.reader, 0, UI_HEADER_HEIGHT);
    lv_obj_set_size(s_belajar.reader, UI_WIDTH, UI_HEIGHT - UI_HEADER_HEIGHT);
    lv_obj_remove_flag(s_belajar.reader, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *card = card_create(s_belajar.reader, 14, 8, 452, 212);
    s_belajar.title = label_create(card, "STRUKTUR HTML", FONT_20, C_BLUE);
    lv_obj_set_width(s_belajar.title, 424);
    lv_obj_set_height(s_belajar.title, 30);
    lv_label_set_long_mode(s_belajar.title, LV_LABEL_LONG_DOT);
    lv_obj_align(s_belajar.title, LV_ALIGN_TOP_LEFT, 0, 0);

    s_belajar.summary = label_create(card,
        "HTML digunakan untuk membuat struktur dasar sebuah halaman web.",
        LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_belajar.summary, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_belajar.summary, 424, 134);
    lv_obj_align(s_belajar.summary, LV_ALIGN_TOP_LEFT, 0, 34);

    lv_obj_t *code = label_create(card, "<html>  <body>", LV_FONT_DEFAULT, C_PURPLE);
    lv_obj_align(code, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    s_belajar.progress = lv_bar_create(s_belajar.reader);
    lv_obj_set_size(s_belajar.progress, 340, 14);
    lv_obj_set_style_bg_color(s_belajar.progress, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_belajar.progress, C_YELLOW, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_belajar.progress, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_belajar.progress, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_set_pos(s_belajar.progress, 70, 236);
    lv_bar_set_value(s_belajar.progress, 40, LV_ANIM_OFF);

    lv_obj_t *left = label_create(s_belajar.reader, LV_SYMBOL_LEFT, FONT_20, C_YELLOW);
    lv_obj_set_pos(left, 16, 232);
    lv_obj_t *right = label_create(s_belajar.reader, LV_SYMBOL_RIGHT, FONT_20, C_YELLOW);
    lv_obj_set_pos(right, 446, 232);
    s_belajar.page = label_create(s_belajar.reader, "Halaman 1/1", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_align(s_belajar.page, LV_ALIGN_BOTTOM_MID, 0, -6);
    s_belajar.view = BELAJAR_VIEW_LOADING;
}

/* Build the four-option quiz screen and feedback overlay (480x320). */
static void create_latihan(void) {
    static const char *default_options[] = {"<div>", "<p>", "<h1>", "<br>"};
    static const char *prefix[] = {"A", "B", "C", "D"};
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_LATIHAN] = screen;
    s_latihan.screen = screen;

    header_create(screen, "LATIHAN", NULL, true);
    s_latihan.counter = label_create(screen, "Soal 1/10", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_align(s_latihan.counter, LV_ALIGN_TOP_RIGHT, -14, 16);

    lv_obj_t *q_box = card_create(screen, 14, 52, 452, 70);
    s_latihan.question = label_create(q_box, "Tag HTML untuk membuat paragraf adalah?", LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_latihan.question, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_latihan.question, 420, 44);
    lv_obj_center(s_latihan.question);

    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        s_latihan.options[i] = card_create(screen, 14 + col * 233, 134 + row * 90, 219, 78);
        char option[48];
        snprintf(option, sizeof(option), "%s. %s", prefix[i], default_options[i]);
        s_latihan.option_labels[i] = label_create(s_latihan.options[i], option, LV_FONT_DEFAULT, C_TEXT);
        lv_label_set_long_mode(s_latihan.option_labels[i], LV_LABEL_LONG_WRAP);
        lv_obj_set_size(s_latihan.option_labels[i], 190, 52);
        lv_obj_center(s_latihan.option_labels[i]);
    }
    s_latihan.focus = 0;
    s_latihan.option_count = 4;
    update_latihan_focus();

    s_latihan.feedback = card_create(screen, 100, 106, 280, 108);
    lv_obj_set_style_border_width(s_latihan.feedback, 2, 0);
    s_latihan.feedback_text = label_create(s_latihan.feedback, LV_SYMBOL_OK "  BENAR!", FONT_20, C_MINT);
    lv_obj_center(s_latihan.feedback_text);
    lv_obj_add_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);
}

static bool coding_block_used(int block_idx) {
    for (int i = 0; i < s_coding.placed_count && i < 4; ++i) {
        if (s_coding.placed[i] == block_idx) return true;
    }
    return false;
}

static bool coding_is_complete(void) {
    return s_coding.slot_count > 0 && s_coding.placed_count >= s_coding.slot_count;
}

static void coding_build_code(char *out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = '\0';
    size_t pos = 0;

    if (s_coding.mode == UI_CODING_MODE_ARRANGE) {
        for (int i = 0; i < s_coding.placed_count && i < s_coding.slot_count; ++i) {
            int bi = s_coding.placed[i];
            if (bi < 0 || bi >= s_coding.block_count) continue;
            if (i > 0 && pos + 1 < cap) out[pos++] = '\n';
            int n = snprintf(out + pos, cap - pos, "%s", s_coding.blocks[bi]);
            if (n > 0) pos += (size_t)n < (cap - pos) ? (size_t)n : (cap - pos - 1);
        }
        out[pos] = '\0';
        return;
    }

    int blank_idx = 0;
    for (int i = 0; i < s_coding.template_count && i < 4; ++i) {
        if (i > 0 && pos + 1 < cap) out[pos++] = '\n';
        const char *p = s_coding.template_lines[i];
        while (*p && pos + 1 < cap) {
            if (strncmp(p, "___", 3) == 0) {
                const char *tok = "___";
                if (blank_idx < 4 && s_coding.placed[blank_idx] >= 0 &&
                    s_coding.placed[blank_idx] < s_coding.block_count) {
                    tok = s_coding.blocks[s_coding.placed[blank_idx]];
                }
                blank_idx++;
                int n = snprintf(out + pos, cap - pos, "%s", tok);
                if (n > 0) pos += (size_t)n < (cap - pos) ? (size_t)n : (cap - pos - 1);
                p += 3;
            } else {
                out[pos++] = *p++;
            }
        }
    }
    out[pos] = '\0';
}

/* Pick a signature syntax-accent color for a Python line or token. */
static lv_color_t coding_syntax_color(const char *code) {
    if (!code) return lv_color_hex(0x7CC4FF);
    while (*code == ' ' || *code == '\t') code++;
    if (strncmp(code, "if", 2) == 0 || strncmp(code, "else", 4) == 0 ||
        strncmp(code, "for", 3) == 0 || strncmp(code, "while", 5) == 0 ||
        strncmp(code, "def", 3) == 0 || strncmp(code, "return", 6) == 0) {
        return lv_color_hex(0xC0A6FF); /* Control / function keyword: soft violet */
    }
    if (strstr(code, "print") != NULL || strcmp(code, "range") == 0 ||
        strcmp(code, "len") == 0 || strcmp(code, "sum") == 0 || strcmp(code, "max") == 0) {
        return lv_color_hex(0x4EE8BE); /* Built-in / output: bright mint */
    }
    if (strchr(code, '=') != NULL) {
        return lv_color_hex(0x7BC8FF); /* Variable / assignment: sky cyan */
    }
    return lv_color_hex(0xFFD65A);     /* Value / literal token: warm gold */
}

static void coding_render_editor(void) {
    static const char *nums[] = {"01", "02", "03", "04"};

    /* Update header slot progress pips */
    for (int p = 0; p < 4; ++p) {
        if (p < s_coding.slot_count) {
            lv_obj_clear_flag(s_coding.slot_pips[p], LV_OBJ_FLAG_HIDDEN);
            bool filled = p < s_coding.placed_count;
            lv_obj_set_style_bg_color(s_coding.slot_pips[p],
                                      filled ? C_MINT : lv_color_hex(0x324773), 0);
        } else {
            lv_obj_add_flag(s_coding.slot_pips[p], LV_OBJ_FLAG_HIDDEN);
        }
    }

    if (s_coding.mode == UI_CODING_MODE_ARRANGE) {
        for (int i = 0; i < 4; ++i) {
            if (i < s_coding.slot_count) {
                lv_obj_clear_flag(s_coding.line_rows[i], LV_OBJ_FLAG_HIDDEN);
                lv_label_set_text(s_coding.line_nums[i], nums[i]);
                if (i < s_coding.placed_count && s_coding.placed[i] >= 0 &&
                    s_coding.placed[i] < s_coding.block_count) {
                    const char *line = s_coding.blocks[s_coding.placed[i]];
                    lv_label_set_text(s_coding.line_texts[i], line);
                    lv_obj_set_style_text_color(s_coding.line_texts[i],
                                                coding_syntax_color(line), 0);
                    lv_obj_set_style_text_color(s_coding.line_nums[i],
                                                lv_color_hex(0x6D89BF), 0);
                    lv_obj_set_style_bg_opa(s_coding.line_rows[i], LV_OPA_TRANSP, 0);
                    lv_obj_set_style_bg_color(s_coding.line_accents[i], C_MINT, 0);
                    lv_obj_set_style_bg_opa(s_coding.line_accents[i], LV_OPA_70, 0);
                } else if (i == s_coding.placed_count) {
                    lv_label_set_text(s_coding.line_texts[i], ">  [ Pilih blok kode di bawah ]");
                    lv_obj_set_style_text_color(s_coding.line_texts[i], C_YELLOW, 0);
                    lv_obj_set_style_text_color(s_coding.line_nums[i], C_YELLOW, 0);
                    lv_obj_set_style_bg_color(s_coding.line_rows[i],
                                              lv_color_hex(0x1B2D54), 0);
                    lv_obj_set_style_bg_opa(s_coding.line_rows[i], LV_OPA_COVER, 0);
                    lv_obj_set_style_bg_color(s_coding.line_accents[i], C_YELLOW, 0);
                    lv_obj_set_style_bg_opa(s_coding.line_accents[i], LV_OPA_COVER, 0);
                } else {
                    lv_label_set_text(s_coding.line_texts[i], "...");
                    lv_obj_set_style_text_color(s_coding.line_texts[i],
                                                lv_color_hex(0x415682), 0);
                    lv_obj_set_style_text_color(s_coding.line_nums[i],
                                                lv_color_hex(0x415682), 0);
                    lv_obj_set_style_bg_opa(s_coding.line_rows[i], LV_OPA_TRANSP, 0);
                    lv_obj_set_style_bg_opa(s_coding.line_accents[i], LV_OPA_TRANSP, 0);
                }
            } else {
                lv_obj_add_flag(s_coding.line_rows[i], LV_OBJ_FLAG_HIDDEN);
            }
        }
    } else {
        int active_blank = s_coding.placed_count;
        int blank_idx = 0;
        for (int i = 0; i < 4; ++i) {
            if (i < s_coding.template_count) {
                char rendered[96];
                size_t pos = 0;
                bool has_active = false;
                const char *p = s_coding.template_lines[i];
                while (*p && pos + 1 < sizeof(rendered)) {
                    if (strncmp(p, "___", 3) == 0) {
                        if (blank_idx == active_blank) has_active = true;
                        const char *tok = NULL;
                        if (blank_idx < 4 && s_coding.placed[blank_idx] >= 0 &&
                            s_coding.placed[blank_idx] < s_coding.block_count) {
                            tok = s_coding.blocks[s_coding.placed[blank_idx]];
                        }
                        int n = tok
                              ? snprintf(rendered + pos, sizeof(rendered) - pos, "[%s]", tok)
                              : snprintf(rendered + pos, sizeof(rendered) - pos, "[ ___ ]");
                        if (n > 0) {
                            pos += (size_t)n < (sizeof(rendered) - pos)
                                 ? (size_t)n : (sizeof(rendered) - pos - 1);
                        }
                        blank_idx++;
                        p += 3;
                    } else {
                        rendered[pos++] = *p++;
                    }
                }
                rendered[pos] = '\0';
                lv_obj_clear_flag(s_coding.line_rows[i], LV_OBJ_FLAG_HIDDEN);
                lv_label_set_text(s_coding.line_nums[i], nums[i]);
                lv_label_set_text(s_coding.line_texts[i], rendered);
                if (has_active) {
                    lv_obj_set_style_text_color(s_coding.line_texts[i], C_YELLOW, 0);
                    lv_obj_set_style_text_color(s_coding.line_nums[i], C_YELLOW, 0);
                    lv_obj_set_style_bg_color(s_coding.line_rows[i],
                                              lv_color_hex(0x1B2D54), 0);
                    lv_obj_set_style_bg_opa(s_coding.line_rows[i], LV_OPA_COVER, 0);
                    lv_obj_set_style_bg_color(s_coding.line_accents[i], C_YELLOW, 0);
                    lv_obj_set_style_bg_opa(s_coding.line_accents[i], LV_OPA_COVER, 0);
                } else {
                    lv_obj_set_style_text_color(s_coding.line_texts[i],
                                                coding_syntax_color(s_coding.template_lines[i]), 0);
                    lv_obj_set_style_text_color(s_coding.line_nums[i],
                                                lv_color_hex(0x6D89BF), 0);
                    lv_obj_set_style_bg_opa(s_coding.line_rows[i], LV_OPA_TRANSP, 0);
                    lv_obj_set_style_bg_opa(s_coding.line_accents[i], LV_OPA_TRANSP, 0);
                }
            } else {
                lv_obj_add_flag(s_coding.line_rows[i], LV_OBJ_FLAG_HIDDEN);
            }
        }
    }

    /* Update 3D tactile code-block cartridges */
    for (int i = 0; i < 4; ++i) {
        if (i < s_coding.block_count) {
            lv_obj_clear_flag(s_coding.options[i], LV_OBJ_FLAG_HIDDEN);
            bool used = (s_coding.mode == UI_CODING_MODE_ARRANGE) && coding_block_used(i);
            lv_color_t accent = coding_syntax_color(s_coding.blocks[i]);
            char label[64];
            if (used) {
                snprintf(label, sizeof(label), LV_SYMBOL_OK "  %s", s_coding.blocks[i]);
                lv_obj_set_style_bg_color(s_coding.options[i], lv_color_hex(0x131F38), 0);
                lv_obj_set_style_border_color(s_coding.options[i], lv_color_hex(0x24365C), 0);
                lv_obj_set_style_shadow_offset_y(s_coding.options[i], 0, 0);
                lv_obj_set_style_bg_color(s_coding.option_tabs[i], C_MINT_DARK, 0);
                lv_obj_set_style_text_color(s_coding.option_labels[i], lv_color_hex(0x5E77A6), 0);
            } else {
                snprintf(label, sizeof(label), "%s", s_coding.blocks[i]);
                lv_obj_set_style_bg_color(s_coding.options[i], lv_color_hex(0x1E335E), 0);
                lv_obj_set_style_border_color(s_coding.options[i], lv_color_hex(0x4E74BF), 0);
                lv_obj_set_style_shadow_offset_y(s_coding.options[i], 3, 0);
                lv_obj_set_style_bg_color(s_coding.option_tabs[i], accent, 0);
                lv_obj_set_style_text_color(s_coding.option_labels[i], C_PURE_WHITE, 0);
            }
            lv_label_set_text(s_coding.option_labels[i], label);
        } else {
            lv_obj_add_flag(s_coding.options[i], LV_OBJ_FLAG_HIDDEN);
        }
    }

    /* Update Undo button visual state */
    bool can_undo = s_coding.placed_count > 0;
    lv_obj_set_style_bg_color(s_coding.btn_undo, can_undo ? C_WHITE : lv_color_hex(0x2B4475), 0);
    lv_obj_set_style_border_color(s_coding.btn_undo, can_undo ? C_PINK : lv_color_hex(0x3D5B94), 0);
    lv_obj_set_style_shadow_color(s_coding.btn_undo, can_undo ? C_PINK_DARK : lv_color_hex(0x1A2D54), 0);
    lv_obj_set_style_text_color(s_coding.btn_undo_label, can_undo ? C_PINK_DARK : lv_color_hex(0x7D96C4), 0);

    /* Update Run button visual state + live progress */
    bool ready_to_run = coding_is_complete();
    if (ready_to_run) {
        lv_obj_set_style_bg_color(s_coding.btn_run, C_MINT, 0);
        lv_obj_set_style_border_color(s_coding.btn_run, C_WHITE, 0);
        lv_obj_set_style_shadow_color(s_coding.btn_run, C_MINT_DARK, 0);
        lv_obj_set_style_text_color(s_coding.btn_run_label, C_PURE_WHITE, 0);
        lv_label_set_text(s_coding.btn_run_label, LV_SYMBOL_PLAY "  JALANKAN KODE");
    } else {
        char run_txt[36];
        snprintf(run_txt, sizeof(run_txt), LV_SYMBOL_PLAY "  ISI SLOT (%u/%u)",
                 (unsigned)s_coding.placed_count, (unsigned)s_coding.slot_count);
        lv_obj_set_style_bg_color(s_coding.btn_run, lv_color_hex(0x304D85), 0);
        lv_obj_set_style_border_color(s_coding.btn_run, lv_color_hex(0x5276BD), 0);
        lv_obj_set_style_shadow_color(s_coding.btn_run, lv_color_hex(0x1A2D54), 0);
        lv_obj_set_style_text_color(s_coding.btn_run_label, C_BLUE_SOFT, 0);
        lv_label_set_text(s_coding.btn_run_label, run_txt);
    }
}

static bool coding_undo(void) {
    if (s_coding.placed_count == 0) return false;
    s_coding.placed_count--;
    s_coding.placed[s_coding.placed_count] = -1;
    coding_render_editor();
    return true;
}

static void coding_handle_ok(void) {
    if (!lv_obj_has_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN)) return;
    if (!lv_obj_has_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN);
        on_coding_next();
        return;
    }
    if (!s_coding.ready) return;

    if (s_coding.focus < 4U) {
        int bi = (int)s_coding.focus;
        if (bi >= s_coding.block_count) return;
        if (s_coding.mode == UI_CODING_MODE_ARRANGE && coding_block_used(bi)) return;
        if (s_coding.placed_count < s_coding.slot_count && s_coding.placed_count < 4U) {
            s_coding.placed[s_coding.placed_count++] = (int8_t)bi;
            coding_render_editor();
            if (coding_is_complete()) {
                s_coding.focus = 5U;
                update_coding_focus();
            }
        }
    } else if (s_coding.focus == 4U) {
        coding_undo();
    } else if (s_coding.focus == 5U) {
        if (!coding_is_complete()) {
            ui_coding_show_feedback(false, "Slot kode belum lengkap!",
                                    "Pilih blok di tray sampai semua baris terisi, lalu tekan JALANKAN.");
            return;
        }
        static char assembled[512];
        coding_build_code(assembled, sizeof(assembled));
        ui_coding_show_loading(true);
        on_coding_run(assembled);
    }
}

/* Build the signature NARA Code Deck mini-IDE screen (480x320). */
static void create_coding(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_CODING] = screen;
    s_coding.screen = screen;

    header_create(screen, "CODING", NULL, true);

    /* Chunky 3D mode badge pill (SUSUN / ISI) */
    s_coding.mode_badge = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.mode_badge);
    lv_obj_set_size(s_coding.mode_badge, 76, 24);
    lv_obj_align(s_coding.mode_badge, LV_ALIGN_TOP_RIGHT, -74, 10);
    lv_obj_set_style_bg_color(s_coding.mode_badge, C_PURPLE, 0);
    lv_obj_set_style_bg_opa(s_coding.mode_badge, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_coding.mode_badge, C_WHITE, 0);
    lv_obj_set_style_border_width(s_coding.mode_badge, 2, 0);
    lv_obj_set_style_radius(s_coding.mode_badge, 12, 0);
    lv_obj_set_style_shadow_color(s_coding.mode_badge, C_PURPLE_DARK, 0);
    lv_obj_set_style_shadow_opa(s_coding.mode_badge, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_offset_y(s_coding.mode_badge, 3, 0);
    s_coding.mode_badge_text = label_create(s_coding.mode_badge, "SUSUN", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(s_coding.mode_badge_text);

    /* Warm cream counter pill (1/5) */
    lv_obj_t *cnt_pill = lv_obj_create(screen);
    lv_obj_remove_style_all(cnt_pill);
    lv_obj_set_size(cnt_pill, 52, 24);
    lv_obj_align(cnt_pill, LV_ALIGN_TOP_RIGHT, -14, 10);
    lv_obj_set_style_bg_color(cnt_pill, C_WHITE, 0);
    lv_obj_set_style_bg_opa(cnt_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(cnt_pill, C_BLUE, 0);
    lv_obj_set_style_border_width(cnt_pill, 2, 0);
    lv_obj_set_style_radius(cnt_pill, 12, 0);
    lv_obj_set_style_shadow_color(cnt_pill, C_BLUE_DARK, 0);
    lv_obj_set_style_shadow_opa(cnt_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_offset_y(cnt_pill, 3, 0);
    s_coding.counter = label_create(cnt_pill, "1/5", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_center(s_coding.counter);

    /* Tactile cream mission banner with orange MISI pill */
    s_coding.mission_bar = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.mission_bar);
    lv_obj_set_pos(s_coding.mission_bar, 14, 44);
    lv_obj_set_size(s_coding.mission_bar, 452, 25);
    lv_obj_set_style_bg_color(s_coding.mission_bar, C_WHITE, 0);
    lv_obj_set_style_bg_opa(s_coding.mission_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_coding.mission_bar, C_BLUE, 0);
    lv_obj_set_style_border_width(s_coding.mission_bar, 2, 0);
    lv_obj_set_style_radius(s_coding.mission_bar, 10, 0);
    lv_obj_set_style_shadow_color(s_coding.mission_bar, C_BLUE_DARK, 0);
    lv_obj_set_style_shadow_opa(s_coding.mission_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_offset_y(s_coding.mission_bar, 2, 0);
    lv_obj_clear_flag(s_coding.mission_bar, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *misi_tag = lv_obj_create(s_coding.mission_bar);
    lv_obj_remove_style_all(misi_tag);
    lv_obj_set_pos(misi_tag, 4, 3);
    lv_obj_set_size(misi_tag, 46, 15);
    lv_obj_set_style_bg_color(misi_tag, C_PINK, 0);
    lv_obj_set_style_bg_opa(misi_tag, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(misi_tag, 6, 0);
    lv_obj_t *misi_lbl = label_create(misi_tag, "MISI", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(misi_lbl);

    s_coding.question = label_create(s_coding.mission_bar, "Susun kode agar mencetak angka 8",
                                     LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_coding.question, LV_LABEL_LONG_DOT);
    lv_obj_set_size(s_coding.question, 388, 18);
    lv_obj_set_pos(s_coding.question, 56, 2);

    /* Recessed OLED Code Monitor Bezel */
    s_coding.editor = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.editor);
    lv_obj_set_pos(s_coding.editor, 14, 73);
    lv_obj_set_size(s_coding.editor, 452, 114);
    lv_obj_set_style_bg_color(s_coding.editor, lv_color_hex(0x0D1526), 0);
    lv_obj_set_style_bg_opa(s_coding.editor, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_coding.editor, lv_color_hex(0x559BFF), 0);
    lv_obj_set_style_border_width(s_coding.editor, 3, 0);
    lv_obj_set_style_radius(s_coding.editor, 14, 0);
    lv_obj_set_style_shadow_color(s_coding.editor, lv_color_hex(0x102242), 0);
    lv_obj_set_style_shadow_opa(s_coding.editor, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_offset_y(s_coding.editor, 3, 0);
    lv_obj_clear_flag(s_coding.editor, LV_OBJ_FLAG_SCROLLABLE);

    /* IDE top title bar (LED dots + active main.py tab + slot progress pips) */
    lv_obj_t *ed_bar = lv_obj_create(s_coding.editor);
    lv_obj_remove_style_all(ed_bar);
    lv_obj_set_pos(ed_bar, 0, 0);
    lv_obj_set_size(ed_bar, 446, 22);
    lv_obj_set_style_bg_color(ed_bar, lv_color_hex(0x182542), 0);
    lv_obj_set_style_bg_opa(ed_bar, LV_OPA_COVER, 0);

    static const uint32_t dot_colors[3] = {0xFF5F56, 0xFFBD2E, 0x27C93F};
    for (int d = 0; d < 3; ++d) {
        lv_obj_t *dot = lv_obj_create(ed_bar);
        lv_obj_remove_style_all(dot);
        lv_obj_set_size(dot, 7, 7);
        lv_obj_set_pos(dot, 10 + d * 12, 8);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dot, lv_color_hex(dot_colors[d]), 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    }

    /* Active file tab pill with mint top highlight */
    lv_obj_t *file_tab = lv_obj_create(ed_bar);
    lv_obj_remove_style_all(file_tab);
    lv_obj_set_pos(file_tab, 50, 2);
    lv_obj_set_size(file_tab, 82, 20);
    lv_obj_set_style_bg_color(file_tab, lv_color_hex(0x0D1526), 0);
    lv_obj_set_style_bg_opa(file_tab, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(file_tab, 6, 0);
    lv_obj_t *tab_top = lv_obj_create(file_tab);
    lv_obj_remove_style_all(tab_top);
    lv_obj_set_pos(tab_top, 6, 0);
    lv_obj_set_size(tab_top, 70, 2);
    lv_obj_set_style_bg_color(tab_top, C_MINT, 0);
    lv_obj_set_style_bg_opa(tab_top, LV_OPA_COVER, 0);
    lv_obj_t *ed_file = label_create(file_tab, "main.py", LV_FONT_DEFAULT, lv_color_hex(0xCFE2FF));
    lv_obj_align(ed_file, LV_ALIGN_CENTER, 0, 1);

    /* Slot progress pips in top-right of IDE bar */
    for (int p = 0; p < 4; ++p) {
        s_coding.slot_pips[p] = lv_obj_create(ed_bar);
        lv_obj_remove_style_all(s_coding.slot_pips[p]);
        lv_obj_set_size(s_coding.slot_pips[p], 10, 6);
        lv_obj_set_pos(s_coding.slot_pips[p], 332 + p * 14, 8);
        lv_obj_set_style_radius(s_coding.slot_pips[p], 3, 0);
        lv_obj_set_style_bg_color(s_coding.slot_pips[p], lv_color_hex(0x324773), 0);
        lv_obj_set_style_bg_opa(s_coding.slot_pips[p], LV_OPA_COVER, 0);
    }

    lv_obj_t *ed_lang = label_create(ed_bar, "PY3", LV_FONT_DEFAULT, C_MINT);
    lv_obj_align(ed_lang, LV_ALIGN_RIGHT_MID, -10, 0);

    /* Dedicated dark line-number gutter + vertical divider */
    lv_obj_t *gutter = lv_obj_create(s_coding.editor);
    lv_obj_remove_style_all(gutter);
    lv_obj_set_pos(gutter, 0, 22);
    lv_obj_set_size(gutter, 34, 88);
    lv_obj_set_style_bg_color(gutter, lv_color_hex(0x111C33), 0);
    lv_obj_set_style_bg_opa(gutter, LV_OPA_COVER, 0);

    lv_obj_t *gutter_div = lv_obj_create(s_coding.editor);
    lv_obj_remove_style_all(gutter_div);
    lv_obj_set_pos(gutter_div, 34, 22);
    lv_obj_set_size(gutter_div, 1, 88);
    lv_obj_set_style_bg_color(gutter_div, lv_color_hex(0x253963), 0);
    lv_obj_set_style_bg_opa(gutter_div, LV_OPA_COVER, 0);

    /* 4 code lines inside editor with glowing left cursor accent */
    for (int i = 0; i < 4; ++i) {
        s_coding.line_rows[i] = lv_obj_create(s_coding.editor);
        lv_obj_remove_style_all(s_coding.line_rows[i]);
        lv_obj_set_pos(s_coding.line_rows[i], 2, 24 + i * 21);
        lv_obj_set_size(s_coding.line_rows[i], 442, 20);
        lv_obj_set_style_radius(s_coding.line_rows[i], 5, 0);
        lv_obj_clear_flag(s_coding.line_rows[i], LV_OBJ_FLAG_SCROLLABLE);

        s_coding.line_accents[i] = lv_obj_create(s_coding.line_rows[i]);
        lv_obj_remove_style_all(s_coding.line_accents[i]);
        lv_obj_set_pos(s_coding.line_accents[i], 0, 2);
        lv_obj_set_size(s_coding.line_accents[i], 3, 16);
        lv_obj_set_style_radius(s_coding.line_accents[i], 2, 0);
        lv_obj_set_style_bg_opa(s_coding.line_accents[i], LV_OPA_TRANSP, 0);

        s_coding.line_nums[i] = label_create(s_coding.line_rows[i], "01",
                                             LV_FONT_DEFAULT, lv_color_hex(0x5C73A8));
        lv_obj_set_pos(s_coding.line_nums[i], 8, 2);

        s_coding.line_texts[i] = label_create(s_coding.line_rows[i], "",
                                              LV_FONT_DEFAULT, lv_color_hex(0xE8F4FF));
        lv_label_set_long_mode(s_coding.line_texts[i], LV_LABEL_LONG_DOT);
        lv_obj_set_size(s_coding.line_texts[i], 396, 18);
        lv_obj_set_pos(s_coding.line_texts[i], 40, 2);
    }

    /* 2x2 Tactile 3D Code-Block Cartridges with syntax color tab */
    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        s_coding.options[i] = lv_obj_create(screen);
        lv_obj_remove_style_all(s_coding.options[i]);
        lv_obj_set_pos(s_coding.options[i], 14 + col * 231, 193 + row * 38);
        lv_obj_set_size(s_coding.options[i], 221, 33);
        lv_obj_set_style_radius(s_coding.options[i], 10, 0);
        lv_obj_set_style_bg_color(s_coding.options[i], lv_color_hex(0x1E335E), 0);
        lv_obj_set_style_bg_opa(s_coding.options[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(s_coding.options[i], lv_color_hex(0x4E74BF), 0);
        lv_obj_set_style_border_width(s_coding.options[i], 2, 0);
        lv_obj_set_style_shadow_color(s_coding.options[i], lv_color_hex(0x0E1B36), 0);
        lv_obj_set_style_shadow_opa(s_coding.options[i], LV_OPA_COVER, 0);
        lv_obj_set_style_shadow_offset_y(s_coding.options[i], 3, 0);
        lv_obj_clear_flag(s_coding.options[i], LV_OBJ_FLAG_SCROLLABLE);

        s_coding.option_tabs[i] = lv_obj_create(s_coding.options[i]);
        lv_obj_remove_style_all(s_coding.option_tabs[i]);
        lv_obj_set_pos(s_coding.option_tabs[i], 4, 4);
        lv_obj_set_size(s_coding.option_tabs[i], 5, 21);
        lv_obj_set_style_radius(s_coding.option_tabs[i], 3, 0);
        lv_obj_set_style_bg_color(s_coding.option_tabs[i], C_MINT, 0);
        lv_obj_set_style_bg_opa(s_coding.option_tabs[i], LV_OPA_COVER, 0);

        s_coding.option_labels[i] = label_create(s_coding.options[i], "", LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_label_set_long_mode(s_coding.option_labels[i], LV_LABEL_LONG_DOT);
        lv_obj_set_size(s_coding.option_labels[i], 196, 18);
        lv_obj_set_pos(s_coding.option_labels[i], 15, 6);
    }

    /* Chunky 3D Action Deck: UNDO (focus 4) + RUN (focus 5) */
    s_coding.btn_undo = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.btn_undo);
    lv_obj_set_pos(s_coding.btn_undo, 14, 273);
    lv_obj_set_size(s_coding.btn_undo, 156, 35);
    style_chunky_btn(s_coding.btn_undo, C_WHITE, C_PINK_DARK, 12);
    lv_obj_set_style_border_color(s_coding.btn_undo, C_PINK, 0);
    lv_obj_set_style_shadow_offset_y(s_coding.btn_undo, 4, 0);
    lv_obj_clear_flag(s_coding.btn_undo, LV_OBJ_FLAG_SCROLLABLE);
    s_coding.btn_undo_label = label_create(s_coding.btn_undo,
                                           LV_SYMBOL_BACKSPACE "  HAPUS",
                                           LV_FONT_DEFAULT, C_PINK_DARK);
    lv_obj_center(s_coding.btn_undo_label);

    s_coding.btn_run = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.btn_run);
    lv_obj_set_pos(s_coding.btn_run, 182, 273);
    lv_obj_set_size(s_coding.btn_run, 284, 35);
    style_chunky_btn(s_coding.btn_run, C_MINT, C_MINT_DARK, 12);
    lv_obj_set_style_shadow_offset_y(s_coding.btn_run, 4, 0);
    lv_obj_clear_flag(s_coding.btn_run, LV_OBJ_FLAG_SCROLLABLE);
    s_coding.btn_run_label = label_create(s_coding.btn_run,
                                          LV_SYMBOL_PLAY "  JALANKAN KODE",
                                          LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(s_coding.btn_run_label);

    /* Floating Console Output Modal */
    s_coding.feedback = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.feedback);
    lv_obj_set_pos(s_coding.feedback, 30, 52);
    lv_obj_set_size(s_coding.feedback, 420, 214);
    lv_obj_set_style_bg_color(s_coding.feedback, lv_color_hex(0x0E172B), 0);
    lv_obj_set_style_bg_opa(s_coding.feedback, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_coding.feedback, C_MINT, 0);
    lv_obj_set_style_border_width(s_coding.feedback, 3, 0);
    lv_obj_set_style_radius(s_coding.feedback, 16, 0);
    lv_obj_set_style_shadow_color(s_coding.feedback, lv_color_hex(0x080E1C), 0);
    lv_obj_set_style_shadow_opa(s_coding.feedback, LV_OPA_80, 0);
    lv_obj_set_style_shadow_width(s_coding.feedback, 16, 0);
    lv_obj_set_style_shadow_offset_y(s_coding.feedback, 6, 0);
    lv_obj_clear_flag(s_coding.feedback, LV_OBJ_FLAG_SCROLLABLE);

    s_coding.feedback_hdr = lv_obj_create(s_coding.feedback);
    lv_obj_remove_style_all(s_coding.feedback_hdr);
    lv_obj_set_pos(s_coding.feedback_hdr, 0, 0);
    lv_obj_set_size(s_coding.feedback_hdr, 414, 38);
    lv_obj_set_style_bg_color(s_coding.feedback_hdr, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_coding.feedback_hdr, LV_OPA_COVER, 0);
    s_coding.feedback_title = label_create(s_coding.feedback_hdr,
                                           LV_SYMBOL_OK "  LULUS! KODE BERHASIL",
                                           FONT_20, C_PURE_WHITE);
    lv_obj_center(s_coding.feedback_title);

    lv_obj_t *term_box = lv_obj_create(s_coding.feedback);
    lv_obj_remove_style_all(term_box);
    lv_obj_set_pos(term_box, 14, 48);
    lv_obj_set_size(term_box, 386, 76);
    lv_obj_set_style_bg_color(term_box, lv_color_hex(0x09101F), 0);
    lv_obj_set_style_bg_opa(term_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(term_box, lv_color_hex(0x283E6B), 0);
    lv_obj_set_style_border_width(term_box, 2, 0);
    lv_obj_set_style_radius(term_box, 10, 0);
    lv_obj_set_style_pad_all(term_box, 8, 0);

    s_coding.feedback_output = label_create(term_box, "$ python3 main.py\n8",
                                            LV_FONT_DEFAULT, lv_color_hex(0x4EE8BE));
    lv_label_set_long_mode(s_coding.feedback_output, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_coding.feedback_output, 366);

    s_coding.feedback_detail = label_create(s_coding.feedback, "",
                                            LV_FONT_DEFAULT, C_WHITE);
    lv_label_set_long_mode(s_coding.feedback_detail, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_coding.feedback_detail, 386, 38);
    lv_obj_set_pos(s_coding.feedback_detail, 14, 130);

    lv_obj_t *hint_pill = lv_obj_create(s_coding.feedback);
    lv_obj_remove_style_all(hint_pill);
    lv_obj_set_size(hint_pill, 386, 26);
    lv_obj_align(hint_pill, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_color(hint_pill, lv_color_hex(0x1A2A4A), 0);
    lv_obj_set_style_bg_opa(hint_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(hint_pill, 13, 0);
    s_coding.feedback_hint = label_create(hint_pill,
                                          "[A] Lanjut   |   [B] Perbaiki kode",
                                          LV_FONT_DEFAULT, C_YELLOW);
    lv_obj_center(s_coding.feedback_hint);
    lv_obj_add_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN);

    /* Loading overlay */
    s_coding.loading = card_create(screen, 100, 118, 280, 80);
    lv_obj_t *spin = lv_spinner_create(s_coding.loading);
    lv_obj_set_size(spin, 28, 28);
    lv_obj_align(spin, LV_ALIGN_LEFT_MID, 16, 0);
    lv_obj_set_style_arc_color(spin, C_BLUE_SOFT, LV_PART_MAIN);
    lv_obj_set_style_arc_color(spin, C_BLUE, LV_PART_INDICATOR);
    lv_obj_t *lbl = label_create(s_coding.loading, "Menjalankan...", FONT_20, C_TEXT);
    lv_obj_align(lbl, LV_ALIGN_RIGHT_MID, -16, 0);
    lv_obj_add_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN);

    /* Default sample challenge so simulator/preview looks alive immediately */
    ui_coding_challenge_t sample = {
        .mode = UI_CODING_MODE_ARRANGE,
        .title = "Susun kode agar mencetak angka 8",
        .template_lines = {NULL, NULL, NULL, NULL},
        .template_count = 0,
        .blocks = {"print(a + b)", "a = 5", "b = 3", "print(a - b)"},
        .block_count = 4,
        .slot_count = 3,
    };
    ui_coding_set_challenge(&sample, 1, 5);
}

/* Load an interactive coding challenge (arrange blocks or fill blanks). */
void ui_coding_set_challenge(const ui_coding_challenge_t *ch,
                             int question_index, int total_questions) {
    if (!ch) return;
    char counter[20];
    snprintf(counter, sizeof(counter), "%d/%d", question_index, total_questions);
    lv_label_set_text(s_coding.counter, counter);

    s_coding.mode = ch->mode;
    bool is_arrange = (ch->mode == UI_CODING_MODE_ARRANGE);
    lv_label_set_text(s_coding.mode_badge_text, is_arrange ? "SUSUN" : "ISI");
    lv_obj_set_style_bg_color(s_coding.mode_badge, is_arrange ? C_PURPLE : C_BLUE, 0);
    lv_obj_set_style_shadow_color(s_coding.mode_badge, is_arrange ? C_PURPLE_DARK : C_BLUE_DARK, 0);

    lv_label_set_text(s_coding.question,
                      ch->title && ch->title[0] ? ch->title : "Selesaikan kode berikut:");

    s_coding.template_count = 0;
    for (int i = 0; i < ch->template_count && i < 4; ++i) {
        if (ch->template_lines[i]) {
            snprintf(s_coding.template_lines[s_coding.template_count],
                     sizeof(s_coding.template_lines[0]), "%s", ch->template_lines[i]);
            s_coding.template_count++;
        }
    }

    s_coding.block_count = 0;
    for (int i = 0; i < ch->block_count && i < 4; ++i) {
        if (ch->blocks[i] && ch->blocks[i][0]) {
            snprintf(s_coding.blocks[s_coding.block_count],
                     sizeof(s_coding.blocks[0]), "%s", ch->blocks[i]);
            s_coding.block_count++;
        }
    }

    s_coding.slot_count = (uint8_t)(ch->slot_count > 0 ? ch->slot_count : s_coding.block_count);
    if (s_coding.slot_count > 4U) s_coding.slot_count = 4U;
    s_coding.placed_count = 0;
    for (int i = 0; i < 4; ++i) s_coding.placed[i] = -1;

    s_coding.ready = s_coding.block_count > 0;
    s_coding.focus = 0;
    lv_obj_clear_flag(s_coding.btn_undo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_coding.btn_run, LV_OBJ_FLAG_HIDDEN);
    coding_render_editor();
    update_coding_focus();
    lv_obj_add_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN);
}

void ui_coding_show_error(const char *message) {
    s_coding.ready = false;
    s_coding.block_count = 0;
    s_coding.slot_count = 0;
    s_coding.placed_count = 0;
    lv_label_set_text(s_coding.counter, "-/-");
    lv_label_set_text(s_coding.question, message ? message : "Tantangan coding belum tersedia.");
    for (int i = 0; i < 4; ++i) {
        lv_obj_add_flag(s_coding.slot_pips[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_coding.line_rows[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_coding.options[i], LV_OBJ_FLAG_HIDDEN);
        set_focus(s_coding.options[i], false);
    }
    lv_obj_add_flag(s_coding.btn_undo, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_coding.btn_run, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN);
}

/* Show or hide the busy indicator while running code on server. */
void ui_coding_show_loading(bool loading) {
    if (loading) {
        lv_obj_clear_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN);
    }
}

/* Show the floating console output and pass/fail result. */
void ui_coding_show_feedback(bool correct, const char *output_text,
                             const char *detail_text) {
    s_coding.feedback_passed = correct;
    lv_color_t accent = correct ? C_MINT : C_RED;
    lv_obj_set_style_border_color(s_coding.feedback, accent, 0);
    lv_obj_set_style_bg_color(s_coding.feedback_hdr, accent, 0);
    lv_label_set_text(s_coding.feedback_title,
                      correct ? (LV_SYMBOL_OK "  LULUS! KODE BERHASIL")
                              : (LV_SYMBOL_CLOSE "  BELUM TEPAT"));

    char term[200];
    snprintf(term, sizeof(term), "$ python3 main.py\n%s",
             (output_text && output_text[0]) ? output_text : "(tidak ada output)");
    lv_label_set_text(s_coding.feedback_output, term);
    lv_obj_set_style_text_color(s_coding.feedback_output,
                                correct ? lv_color_hex(0x4EE8BE) : lv_color_hex(0xFF9E80), 0);

    lv_label_set_text(s_coding.feedback_detail,
                      (detail_text && detail_text[0]) ? detail_text : "");
    lv_label_set_text(s_coding.feedback_hint,
                      correct ? "[A] Lanjut ke tantangan berikutnya"
                              : "[A] Lanjut   |   [B] Perbaiki kode");

    lv_obj_clear_flag(s_coding.feedback, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_coding.loading, LV_OBJ_FLAG_HIDDEN);
}

/* Build the final score and three-action result screen (480x320, Cozy Game UI). */
static void create_result(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_LATIHAN_RESULT] = screen;
    s_result.screen = screen;

    s_result.summary = lv_obj_create(screen);
    lv_obj_remove_style_all(s_result.summary);
    lv_obj_set_size(s_result.summary, UI_WIDTH, UI_HEIGHT);
    lv_obj_remove_flag(s_result.summary, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *panel = card_create(s_result.summary, 14, 16, 452, 214);
    lv_obj_t *done = label_create(panel, "MISI SELESAI!", FONT_20, C_PURPLE_DARK);
    lv_obj_align(done, LV_ALIGN_TOP_MID, 0, 2);
    s_result.percent = label_create(panel, "80%", FONT_40, C_BLUE_DARK);
    lv_obj_align(s_result.percent, LV_ALIGN_TOP_MID, 0, 32);
    s_result.score = label_create(panel, "8 benar dari 10", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_result.score, LV_ALIGN_TOP_MID, 0, 84);
    s_result.progress = lv_bar_create(panel);
    lv_obj_set_size(s_result.progress, 320, 14);
    lv_obj_set_style_bg_color(s_result.progress, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_result.progress, C_YELLOW, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_result.progress, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_result.progress, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_align(s_result.progress, LV_ALIGN_TOP_MID, 0, 110);
    s_result.message = label_create(panel, "Hebat! Terus belajar.", LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_result.message, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_result.message, 400, 42);
    lv_obj_set_style_text_align(s_result.message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_result.message, LV_ALIGN_BOTTOM_MID, 0, -2);

    static const char *actions[] = {LV_SYMBOL_REFRESH " ULANGI", "REVIEW", LV_SYMBOL_HOME " HOME"};
    const lv_color_t act_bg[] = {C_PINK, C_BLUE, C_MINT};
    const lv_color_t act_sh[] = {C_PINK_DARK, C_BLUE_DARK, C_MINT_DARK};
    for (int i = 0; i < 3; ++i) {
        s_result.buttons[i] = lv_obj_create(s_result.summary);
        lv_obj_remove_style_all(s_result.buttons[i]);
        lv_obj_set_pos(s_result.buttons[i], 14 + i * 155, 244);
        lv_obj_set_size(s_result.buttons[i], 142, 54);
        lv_obj_remove_flag(s_result.buttons[i], LV_OBJ_FLAG_SCROLLABLE);
        style_chunky_btn(s_result.buttons[i], act_bg[i], act_sh[i], 27);
        lv_obj_t *label = label_create(s_result.buttons[i], actions[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(label);
    }

    s_result.review = lv_obj_create(screen);
    lv_obj_remove_style_all(s_result.review);
    lv_obj_set_size(s_result.review, UI_WIDTH, UI_HEIGHT);
    lv_obj_remove_flag(s_result.review, LV_OBJ_FLAG_SCROLLABLE);
    s_result.review_counter = label_create(s_result.review, "PEMBAHASAN 1/1", FONT_20, C_PURE_WHITE);
    lv_obj_align(s_result.review_counter, LV_ALIGN_TOP_MID, 0, 12);
    lv_obj_t *review_card = card_create(s_result.review, 14, 44, 452, 232);
    s_result.review_question = label_create(review_card, "Pertanyaan", FONT_20, C_TEXT);
    lv_label_set_long_mode(s_result.review_question, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_result.review_question, 420, 56);
    lv_obj_align(s_result.review_question, LV_ALIGN_TOP_LEFT, 0, 0);
    s_result.review_answer = label_create(review_card, "Jawabanmu: -\nBenar: -", LV_FONT_DEFAULT, C_PINK_DARK);
    lv_obj_set_pos(s_result.review_answer, 0, 64);
    s_result.review_explanation = label_create(review_card, "Penjelasan", LV_FONT_DEFAULT, C_MUTED);
    lv_label_set_long_mode(s_result.review_explanation, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_result.review_explanation, 420, 92);
    lv_obj_set_pos(s_result.review_explanation, 0, 110);
    lv_obj_t *review_hint = label_create(s_result.review,
        "L/R: soal   |   B: ringkasan", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_align(review_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_add_flag(s_result.review, LV_OBJ_FLAG_HIDDEN);
    s_result.focus = 0;
    update_result_focus();
}

/* Build WeChat-style Voice AI Chat + Live Camera Viewfinder Screen (480x320). */
static void create_voice(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_VOICE] = screen;
    s_voice.screen = screen;
    s_voice.state = UI_VOICE_IDLE;
    s_voice.selected_mode = 0;
    s_voice.viewfinder_open = false;
    header_create(screen, "VOICE AI", "B: kembali", true);

    /* Top 3 compact glossy 3D mode pills: SUARA | FOTO SOAL | KOMPONEN */
    static const char *mode_labels[] = {
        LV_SYMBOL_AUDIO " SUARA",
        LV_SYMBOL_IMAGE " FOTO SOAL",
        LV_SYMBOL_SETTINGS " KOMPONEN"
    };
    const lv_color_t m_top[] = {lv_color_hex(0x63ABFF), lv_color_hex(0xA78BFA), lv_color_hex(0x2EE0B2)};
    const lv_color_t m_bot[] = {lv_color_hex(0x3B7FF2), lv_color_hex(0x7B57E8), lv_color_hex(0x11B58A)};
    const lv_color_t m_sh[]  = {C_BLUE_DARK, C_PURPLE_DARK, C_MINT_DARK};
    for (int i = 0; i < 3; ++i) {
        s_voice.mode_cards[i] = lv_obj_create(screen);
        lv_obj_remove_style_all(s_voice.mode_cards[i]);
        lv_obj_set_pos(s_voice.mode_cards[i], 14 + i * 155, 50);
        lv_obj_set_size(s_voice.mode_cards[i], 142, 42);
        lv_obj_remove_flag(s_voice.mode_cards[i], LV_OBJ_FLAG_SCROLLABLE);
        style_glossy_3d_btn(s_voice.mode_cards[i], m_top[i], m_bot[i], m_sh[i], 14, 110);
        lv_obj_set_style_shadow_offset_y(s_voice.mode_cards[i], 3, 0);
        lv_obj_t *name = label_create(s_voice.mode_cards[i], mode_labels[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(name);
    }

    /* Center: WeChat-style scrollable chat bubble container */
    s_voice.chat_list = lv_obj_create(screen);
    lv_obj_remove_style_all(s_voice.chat_list);
    lv_obj_set_pos(s_voice.chat_list, 14, 102);
    lv_obj_set_size(s_voice.chat_list, 452, 168);
    lv_obj_set_style_bg_color(s_voice.chat_list, lv_color_hex(0x132B52), 0);
    lv_obj_set_style_bg_opa(s_voice.chat_list, LV_OPA_80, 0);
    lv_obj_set_style_border_color(s_voice.chat_list, C_BLUE, 0);
    lv_obj_set_style_border_opa(s_voice.chat_list, LV_OPA_50, 0);
    lv_obj_set_style_border_width(s_voice.chat_list, 2, 0);
    lv_obj_set_style_radius(s_voice.chat_list, 16, 0);
    lv_obj_set_style_pad_all(s_voice.chat_list, 10, 0);
    lv_obj_set_style_pad_row(s_voice.chat_list, 8, 0);
    lv_obj_set_layout(s_voice.chat_list, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(s_voice.chat_list, LV_FLEX_FLOW_COLUMN);

    /* Bottom status + waveform pill */
    lv_obj_t *status_bar = lv_obj_create(screen);
    lv_obj_remove_style_all(status_bar);
    lv_obj_set_pos(status_bar, 14, 278);
    lv_obj_set_size(status_bar, 452, 34);
    lv_obj_set_style_bg_color(status_bar, lv_color_hex(0x102447), 0);
    lv_obj_set_style_bg_opa(status_bar, LV_OPA_90, 0);
    lv_obj_set_style_radius(status_bar, 17, 0);
    lv_obj_set_style_border_color(status_bar, C_BLUE, 0);
    lv_obj_set_style_border_opa(status_bar, LV_OPA_40, 0);
    lv_obj_set_style_border_width(status_bar, 2, 0);
    lv_obj_clear_flag(status_bar, LV_OBJ_FLAG_SCROLLABLE);

    static const int heights[] = {10, 18, 14, 22, 16, 20, 12};
    for (int i = 0; i < 7; ++i) {
        s_voice.wave[i] = lv_obj_create(status_bar);
        lv_obj_remove_style_all(s_voice.wave[i]);
        lv_obj_set_size(s_voice.wave[i], 5, heights[i]);
        lv_obj_set_style_radius(s_voice.wave[i], 3, 0);
        lv_obj_set_style_bg_color(s_voice.wave[i], i % 2 ? C_YELLOW : C_MINT, 0);
        lv_obj_set_style_bg_opa(s_voice.wave[i], LV_OPA_COVER, 0);
        lv_obj_align(s_voice.wave[i], LV_ALIGN_LEFT_MID, 14 + i * 9, 0);
        lv_obj_add_flag(s_voice.wave[i], LV_OBJ_FLAG_HIDDEN);
    }

    s_voice.status = label_create(status_bar, "Pilih mode di atas, lalu tekan [A]",
                                  LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(s_voice.status);

    /* Live Camera Viewfinder Overlay (OV2640 RGB565 preview) */
    s_voice.viewfinder = lv_obj_create(screen);
    lv_obj_remove_style_all(s_voice.viewfinder);
    lv_obj_set_pos(s_voice.viewfinder, 14, 48);
    lv_obj_set_size(s_voice.viewfinder, 452, 264);
    lv_obj_set_style_bg_color(s_voice.viewfinder, lv_color_hex(0x0B1324), 0);
    lv_obj_set_style_bg_opa(s_voice.viewfinder, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_voice.viewfinder, C_MINT, 0);
    lv_obj_set_style_border_width(s_voice.viewfinder, 3, 0);
    lv_obj_set_style_radius(s_voice.viewfinder, 16, 0);
    lv_obj_clear_flag(s_voice.viewfinder, LV_OBJ_FLAG_SCROLLABLE);

    /* Camera image frame (320x200 viewport) */
    lv_obj_t *frame_box = lv_obj_create(s_voice.viewfinder);
    lv_obj_remove_style_all(frame_box);
    lv_obj_set_pos(frame_box, 63, 12);
    lv_obj_set_size(frame_box, 320, 200);
    lv_obj_set_style_bg_color(frame_box, lv_color_hex(0x16223C), 0);
    lv_obj_set_style_bg_opa(frame_box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(frame_box, 10, 0);
    lv_obj_set_style_clip_corner(frame_box, true, 0);
    lv_obj_clear_flag(frame_box, LV_OBJ_FLAG_SCROLLABLE);

    s_voice.cam_img = lv_image_create(frame_box);
    lv_obj_center(s_voice.cam_img);

    /* Viewfinder corner brackets (mint reticle) */
    const int bx[4] = {10, 290, 10, 290};
    const int by[4] = {10, 10, 170, 170};
    for (int c = 0; c < 4; ++c) {
        lv_obj_t *br = lv_obj_create(frame_box);
        lv_obj_remove_style_all(br);
        lv_obj_set_pos(br, bx[c], by[c]);
        lv_obj_set_size(br, 20, 20);
        lv_obj_set_style_border_color(br, C_MINT, 0);
        lv_obj_set_style_border_width(br, 3, 0);
        lv_obj_set_style_border_side(br,
            (c == 0) ? (LV_BORDER_SIDE_TOP | LV_BORDER_SIDE_LEFT) :
            (c == 1) ? (LV_BORDER_SIDE_TOP | LV_BORDER_SIDE_RIGHT) :
            (c == 2) ? (LV_BORDER_SIDE_BOTTOM | LV_BORDER_SIDE_LEFT) :
                       (LV_BORDER_SIDE_BOTTOM | LV_BORDER_SIDE_RIGHT), 0);
    }

    /* Live CAM badge top-left of viewport */
    lv_obj_t *rec_pill = lv_obj_create(frame_box);
    lv_obj_remove_style_all(rec_pill);
    lv_obj_set_pos(rec_pill, 12, 12);
    lv_obj_set_size(rec_pill, 104, 22);
    lv_obj_set_style_bg_color(rec_pill, lv_color_hex(0x0B1324), 0);
    lv_obj_set_style_bg_opa(rec_pill, LV_OPA_80, 0);
    lv_obj_set_style_radius(rec_pill, 11, 0);
    s_voice.vf_badge = label_create(rec_pill, "FOTO SOAL", LV_FONT_DEFAULT, C_MINT);
    lv_obj_center(s_voice.vf_badge);

    /* Bottom viewfinder controls */
    lv_obj_t *vf_hint = label_create(s_voice.viewfinder,
                                     "[A] JEPRET & TANYA    |    [B] BATAL",
                                     LV_FONT_DEFAULT, C_YELLOW);
    lv_obj_align(vf_hint, LV_ALIGN_BOTTOM_MID, 0, -14);
    lv_obj_add_flag(s_voice.viewfinder, LV_OBJ_FLAG_HIDDEN);

    /* Welcome bubble so WeChat feed looks alive immediately */
    ui_voice_add_bubble(false, "Halo! Pilih SUARA untuk ngobrol, atau FOTO SOAL / KOMPONEN untuk pakai kamera.");
    update_voice_focus();
}

/* Build the pairing code and connection status screen (480x320, Cozy Game UI). */
static void focus_tick_cb(lv_timer_t *timer) {
    (void)timer;
    if (!s_focus.running) return;
    if (s_focus.remain_sec > 0) {
        s_focus.remain_sec--;
    } else {
        s_focus.is_break = !s_focus.is_break;
        s_focus.total_sec = s_focus.is_break ? 300U : 1500U;
        s_focus.remain_sec = s_focus.total_sec;
        s_focus.running = false;
    }
    if (s_active_screen == UI_SCREEN_FOCUS) {
        update_focus_screen();
    }
}

/* Multi-Tab Cozy 3D Settings Screen (KONEKSI | AUDIO | TEMA | HW TEST). */
static void create_pairing(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_PAIRING] = screen;
    s_pairing.screen = screen;
    s_pairing.volume = 80;
    s_pairing.voice_idx = 0;
    s_pairing.theme_idx = 0;
    header_create(screen, "SETTING", "B: kembali", true);

    /* Left 3D Sidebar (4 tabs) */
    lv_obj_t *sidebar = card_create(screen, 14, 52, 120, 246);
    lv_obj_set_style_pad_all(sidebar, 6, 0);
    static const char *tab_names[4] = {"Koneksi", "Audio AI", "Tema", "HW Test"};
    for (int i = 0; i < 4; ++i) {
        s_pairing.tabs[i] = lv_obj_create(sidebar);
        lv_obj_remove_style_all(s_pairing.tabs[i]);
        lv_obj_set_pos(s_pairing.tabs[i], 2, 4 + i * 56);
        lv_obj_set_size(s_pairing.tabs[i], 96, 46);
        style_chunky_btn(s_pairing.tabs[i], C_CREAM_SOFT, C_BLUE_DARK, 14);
        lv_obj_set_style_shadow_offset_y(s_pairing.tabs[i], 3, 0);
        lv_obj_clear_flag(s_pairing.tabs[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_t *tl = label_create(s_pairing.tabs[i], tab_names[i], LV_FONT_DEFAULT, C_TEXT);
        lv_obj_center(tl);
    }

    /* Right 3D Content Frame */
    lv_obj_t *content = card_create(screen, 144, 52, 322, 246);
    lv_obj_set_style_pad_all(content, 10, 0);

    for (int p = 0; p < 4; ++p) {
        s_pairing.panels[p] = lv_obj_create(content);
        lv_obj_remove_style_all(s_pairing.panels[p]);
        lv_obj_set_size(s_pairing.panels[p], 294, 218);
        lv_obj_clear_flag(s_pairing.panels[p], LV_OBJ_FLAG_SCROLLABLE);
        if (p > 0) lv_obj_add_flag(s_pairing.panels[p], LV_OBJ_FLAG_HIDDEN);
    }

    /* ---- TAB 0: KONEKSI & PAIRING ---- */
    lv_obj_t *p0 = s_pairing.panels[0];
    lv_obj_t *pair_hdr = label_create(p0, "KODE PAIR  -  NARA.MY.ID", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_align(pair_hdr, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *code_box = lv_obj_create(p0);
    lv_obj_remove_style_all(code_box);
    lv_obj_set_pos(code_box, 12, 22);
    lv_obj_set_size(code_box, 270, 50);
    lv_obj_set_style_bg_color(code_box, C_CREAM_SOFT, 0);
    lv_obj_set_style_bg_opa(code_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(code_box, C_BLUE, 0);
    lv_obj_set_style_border_width(code_box, 2, 0);
    lv_obj_set_style_radius(code_box, 14, 0);
    s_pairing.code = label_create(code_box, "482 731", FONT_28, C_TEXT);
    lv_obj_center(s_pairing.code);

    s_pairing.wifi_dot = lv_obj_create(p0);
    s_pairing.mqtt_dot = lv_obj_create(p0);
    lv_obj_t *dots[] = {s_pairing.wifi_dot, s_pairing.mqtt_dot};
    for (int i = 0; i < 2; ++i) {
        lv_obj_remove_style_all(dots[i]);
        lv_obj_set_size(dots[i], 10, 10);
        lv_obj_set_style_radius(dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dots[i], C_MINT, 0);
        lv_obj_set_style_bg_opa(dots[i], LV_OPA_COVER, 0);
    }
    lv_obj_set_pos(s_pairing.wifi_dot, 14, 88);
    lv_obj_set_pos(s_pairing.mqtt_dot, 14, 118);
    lv_obj_t *wn = label_create(p0, "WiFi:", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_t *mn = label_create(p0, "MQTT:", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_set_pos(wn, 30, 84);
    lv_obj_set_pos(mn, 30, 114);

    s_pairing.wifi_text = label_create(p0, "Connected", LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_pairing.wifi_text, LV_LABEL_LONG_DOT);
    lv_obj_set_width(s_pairing.wifi_text, 200);
    lv_obj_set_pos(s_pairing.wifi_text, 82, 84);

    s_pairing.mqtt_text = label_create(p0, "Connected", LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_pairing.mqtt_text, LV_LABEL_LONG_DOT);
    lv_obj_set_width(s_pairing.mqtt_text, 200);
    lv_obj_set_pos(s_pairing.mqtt_text, 82, 114);

    static const char *cbtn_txt[2] = {"SYNC", "RECONNECT"};
    const lv_color_t cbtn_bg[2] = {C_BLUE, C_MINT};
    const lv_color_t cbtn_sh[2] = {C_BLUE_DARK, C_MINT_DARK};
    for (int i = 0; i < 2; ++i) {
        s_pairing.conn_btns[i] = lv_obj_create(p0);
        lv_obj_remove_style_all(s_pairing.conn_btns[i]);
        lv_obj_set_pos(s_pairing.conn_btns[i], 10 + i * 142, 158);
        lv_obj_set_size(s_pairing.conn_btns[i], 132, 46);
        style_chunky_btn(s_pairing.conn_btns[i], cbtn_bg[i], cbtn_sh[i], 18);
        lv_obj_clear_flag(s_pairing.conn_btns[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_t *l = label_create(s_pairing.conn_btns[i], cbtn_txt[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(l);
    }

    /* ---- TAB 1: AUDIO & SUARA AI ---- */
    lv_obj_t *p1 = s_pairing.panels[1];
    lv_obj_t *a_hdr = label_create(p1, "Speaker & Suara AI Tutor", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_set_pos(a_hdr, 8, 0);

    /* Row 0: Volume */
    s_pairing.audio_rows[0] = lv_obj_create(p1);
    lv_obj_remove_style_all(s_pairing.audio_rows[0]);
    lv_obj_set_pos(s_pairing.audio_rows[0], 6, 24);
    lv_obj_set_size(s_pairing.audio_rows[0], 280, 56);
    style_chunky_btn(s_pairing.audio_rows[0], C_CREAM_SOFT, C_BLUE_DARK, 14);
    lv_obj_set_style_shadow_offset_y(s_pairing.audio_rows[0], 3, 0);
    lv_obj_t *vl = label_create(s_pairing.audio_rows[0], "Volume (< / >)", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(vl, 6, 0);
    s_pairing.vol_label = label_create(s_pairing.audio_rows[0], "80%", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_align(s_pairing.vol_label, LV_ALIGN_TOP_RIGHT, -6, 0);
    s_pairing.vol_bar = lv_bar_create(s_pairing.audio_rows[0]);
    lv_obj_set_pos(s_pairing.vol_bar, 6, 24);
    lv_obj_set_size(s_pairing.vol_bar, 252, 12);
    lv_bar_set_range(s_pairing.vol_bar, 0, 100);
    lv_obj_set_style_bg_color(s_pairing.vol_bar, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_pairing.vol_bar, C_MINT, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_pairing.vol_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_pairing.vol_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);

    /* Row 1: AI Voice selector */
    s_pairing.audio_rows[1] = lv_obj_create(p1);
    lv_obj_remove_style_all(s_pairing.audio_rows[1]);
    lv_obj_set_pos(s_pairing.audio_rows[1], 6, 90);
    lv_obj_set_size(s_pairing.audio_rows[1], 280, 46);
    style_chunky_btn(s_pairing.audio_rows[1], C_CREAM_SOFT, C_BLUE_DARK, 14);
    lv_obj_set_style_shadow_offset_y(s_pairing.audio_rows[1], 3, 0);
    lv_obj_t *sn = label_create(s_pairing.audio_rows[1], "Suara AI:", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_align(sn, LV_ALIGN_LEFT_MID, 6, 0);
    s_pairing.voice_val = label_create(s_pairing.audio_rows[1], "GADIS", FONT_20, C_PURPLE_DARK);
    lv_obj_align(s_pairing.voice_val, LV_ALIGN_RIGHT_MID, -8, 0);

    /* Row 2: Test speaker */
    s_pairing.audio_rows[2] = lv_obj_create(p1);
    lv_obj_remove_style_all(s_pairing.audio_rows[2]);
    lv_obj_set_pos(s_pairing.audio_rows[2], 6, 148);
    lv_obj_set_size(s_pairing.audio_rows[2], 280, 44);
    style_chunky_btn(s_pairing.audio_rows[2], C_PINK, C_PINK_DARK, 18);
    lv_obj_t *tb = label_create(s_pairing.audio_rows[2], LV_SYMBOL_VOLUME_MAX "  TES SPEAKER", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(tb);

    s_pairing.audio_status = label_create(p1, "MAX98357 I2S Siap", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_pairing.audio_status, LV_ALIGN_BOTTOM_MID, 0, -2);

    /* ---- TAB 2: TEMA WARNA ---- */
    lv_obj_t *p2 = s_pairing.panels[2];
    lv_obj_t *t_hdr = label_create(p2, "Pilih Tema Latar Konsol", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_set_pos(t_hdr, 8, 0);
    static const char *theme_names[3] = {"Cozy Blue (Default)", "Midnight Dev (Gelap)", "Matcha Mint (Segar)"};
    for (int i = 0; i < 3; ++i) {
        s_pairing.theme_btns[i] = lv_obj_create(p2);
        lv_obj_remove_style_all(s_pairing.theme_btns[i]);
        lv_obj_set_pos(s_pairing.theme_btns[i], 6, 26 + i * 58);
        lv_obj_set_size(s_pairing.theme_btns[i], 280, 46);
        style_chunky_btn(s_pairing.theme_btns[i], C_CREAM_SOFT, C_BLUE_DARK, 16);
        lv_obj_set_style_shadow_offset_y(s_pairing.theme_btns[i], 3, 0);
        lv_obj_t *tl = label_create(s_pairing.theme_btns[i], theme_names[i], LV_FONT_DEFAULT, C_TEXT);
        lv_obj_center(tl);
    }

    /* ---- TAB 3: HARDWARE TEST LAB & SYSTEM INFO ---- */
    lv_obj_t *p3 = s_pairing.panels[3];
    lv_obj_t *hw_hdr = label_create(p3, "Gamepad & Hardware Lab", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_set_pos(hw_hdr, 8, 0);

    lv_obj_t *radar = lv_obj_create(p3);
    lv_obj_remove_style_all(radar);
    lv_obj_set_pos(radar, 10, 24);
    lv_obj_set_size(radar, 96, 96);
    lv_obj_set_style_bg_color(radar, lv_color_hex(0x131C31), 0);
    lv_obj_set_style_bg_opa(radar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(radar, C_BLUE, 0);
    lv_obj_set_style_border_width(radar, 3, 0);
    lv_obj_set_style_radius(radar, 16, 0);
    lv_obj_t *ch_h = lv_obj_create(radar);
    lv_obj_remove_style_all(ch_h);
    lv_obj_set_size(ch_h, 82, 2);
    lv_obj_set_style_bg_color(ch_h, lv_color_hex(0x2B4475), 0);
    lv_obj_set_style_bg_opa(ch_h, LV_OPA_COVER, 0);
    lv_obj_center(ch_h);
    lv_obj_t *ch_v = lv_obj_create(radar);
    lv_obj_remove_style_all(ch_v);
    lv_obj_set_size(ch_v, 2, 82);
    lv_obj_set_style_bg_color(ch_v, lv_color_hex(0x2B4475), 0);
    lv_obj_set_style_bg_opa(ch_v, LV_OPA_COVER, 0);
    lv_obj_center(ch_v);

    s_pairing.joy_dot = lv_obj_create(radar);
    lv_obj_remove_style_all(s_pairing.joy_dot);
    lv_obj_set_size(s_pairing.joy_dot, 16, 16);
    lv_obj_set_style_radius(s_pairing.joy_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_pairing.joy_dot, C_YELLOW, 0);
    lv_obj_set_style_bg_opa(s_pairing.joy_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_pairing.joy_dot, C_PURE_WHITE, 0);
    lv_obj_set_style_border_width(s_pairing.joy_dot, 2, 0);
    lv_obj_center(s_pairing.joy_dot);

    s_pairing.hw_key_lbl = label_create(p3, "Tekan D-Pad / A", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_pairing.hw_key_lbl, 118, 30);
    lv_obj_t *hw_sub = label_create(p3, "ADS1115 + MCP23017\nI2C SDA:3 SCL:38\nILI9488 480x320", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_set_pos(hw_sub, 118, 54);

    s_pairing.hw_info_lbl = label_create(p3, "ID: NARA-001\nFW: 0.1.0  |  LVGL 9", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_pairing.hw_info_lbl, 10, 134);

    lv_obj_t *hw_hint = label_create(p3, "B: Kembali ke sidebar", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(hw_hint, LV_ALIGN_BOTTOM_MID, 0, -2);

    s_pairing.active_tab = 0;
    s_pairing.sub_focus = 0;
    s_pairing.in_panel = false;
    update_setting_focus();
}

/* Cozy 3D Pomodoro Focus Timer Screen (MODE FOKUS). */
static void create_focus(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_FOCUS] = screen;
    s_focus.screen = screen;
    s_focus.dur_idx = 1;
    s_focus.total_sec = 25 * 60;
    s_focus.remain_sec = s_focus.total_sec;
    s_focus.focus = 0;
    s_focus.running = false;
    s_focus.is_break = false;

    header_create(screen, "MODE FOKUS", "B: kembali", true);

    lv_obj_t *card = card_create(screen, 14, 52, 452, 180);

    s_focus.phase_badge = lv_obj_create(card);
    lv_obj_remove_style_all(s_focus.phase_badge);
    lv_obj_set_size(s_focus.phase_badge, 152, 26);
    lv_obj_align(s_focus.phase_badge, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(s_focus.phase_badge, C_PINK, 0);
    lv_obj_set_style_bg_opa(s_focus.phase_badge, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_focus.phase_badge, 13, 0);
    s_focus.phase_text = label_create(s_focus.phase_badge, "MODE BELAJAR", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(s_focus.phase_text);

    s_focus.time_label = label_create(card, "25:00", FONT_40, C_BLUE_DARK);
    lv_obj_align(s_focus.time_label, LV_ALIGN_TOP_MID, 0, 34);

    s_focus.bar = lv_bar_create(card);
    lv_obj_set_size(s_focus.bar, 360, 16);
    lv_bar_set_range(s_focus.bar, 0, 100);
    lv_obj_set_style_bg_color(s_focus.bar, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_focus.bar, C_MINT, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_focus.bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_focus.bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_align(s_focus.bar, LV_ALIGN_TOP_MID, 0, 96);

    s_focus.status_label = label_create(card, "Tekan MULAI untuk fokus belajar", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_focus.status_label, LV_ALIGN_BOTTOM_MID, 0, -2);

    const lv_color_t f_bg[3] = {C_PINK, C_YELLOW, C_BLUE};
    const lv_color_t f_sh[3] = {C_PINK_DARK, C_YELLOW_DARK, C_BLUE_DARK};
    for (int i = 0; i < 3; ++i) {
        s_focus.btns[i] = lv_obj_create(screen);
        lv_obj_remove_style_all(s_focus.btns[i]);
        lv_obj_set_pos(s_focus.btns[i], 14 + i * 155, 246);
        lv_obj_set_size(s_focus.btns[i], 142, 50);
        style_chunky_btn(s_focus.btns[i], f_bg[i], f_sh[i], 22);
        lv_obj_clear_flag(s_focus.btns[i], LV_OBJ_FLAG_SCROLLABLE);
    }
    s_focus.btn_start_lbl = label_create(s_focus.btns[0], "MULAI", FONT_20, C_PURE_WHITE);
    lv_obj_center(s_focus.btn_start_lbl);
    s_focus.btn_dur_lbl = label_create(s_focus.btns[1], "25M", FONT_20, C_TEXT);
    lv_obj_center(s_focus.btn_dur_lbl);
    lv_obj_t *rst = label_create(s_focus.btns[2], "RESET", FONT_20, C_PURE_WHITE);
    lv_obj_center(rst);

    s_focus.timer = lv_timer_create(focus_tick_cb, 1000, NULL);
    update_focus_screen();
}

/* Cozy 3D Student Profile & Achievement Badges Screen (PROFIL). */
static void create_profile(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_PROFILE] = screen;
    s_profile.screen = screen;

    header_create(screen, "PROFIL", "B: kembali", true);

    /* Top Student Card */
    lv_obj_t *hero = card_create(screen, 14, 52, 452, 112);

    lv_obj_t *avatar = lv_obj_create(hero);
    lv_obj_remove_style_all(avatar);
    lv_obj_set_pos(avatar, 4, 4);
    lv_obj_set_size(avatar, 76, 76);
    style_chunky_btn(avatar, C_BLUE, C_BLUE_DARK, 20);
    lv_obj_t *av_lbl = label_create(avatar, "LV.3", FONT_20, C_PURE_WHITE);
    lv_obj_center(av_lbl);

    s_profile.rank_lbl = label_create(hero, "CODE EXPLORER", FONT_20, C_TEXT);
    lv_obj_set_pos(s_profile.rank_lbl, 94, 2);

    s_profile.level_lbl = label_create(hero, "SMA-10", LV_FONT_DEFAULT, C_PURPLE_DARK);
    lv_obj_set_pos(s_profile.level_lbl, 94, 28);

    s_profile.streak_lbl = label_create(hero, "STREAK 3 HARI", LV_FONT_DEFAULT, C_PINK_DARK);
    lv_obj_align(s_profile.streak_lbl, LV_ALIGN_TOP_RIGHT, -6, 28);

    s_profile.xp_bar = lv_bar_create(hero);
    lv_obj_set_pos(s_profile.xp_bar, 94, 52);
    lv_obj_set_size(s_profile.xp_bar, 326, 14);
    lv_bar_set_range(s_profile.xp_bar, 0, 100);
    lv_bar_set_value(s_profile.xp_bar, 60, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_profile.xp_bar, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_profile.xp_bar, C_YELLOW, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_profile.xp_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_profile.xp_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);

    s_profile.xp_lbl = label_create(hero, "120 / 200 XP", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_set_pos(s_profile.xp_lbl, 94, 70);

    /* Bottom 2x2 Achievement Badges */
    lv_obj_t *bcard = card_create(screen, 14, 174, 452, 128);
    lv_obj_t *bhdr = label_create(bcard, "Lencana Pencapaian", LV_FONT_DEFAULT, C_BLUE_DARK);
    lv_obj_set_pos(bhdr, 2, -2);

    static const char *b_titles[4] = {"First Code", "Quiz Hero", "Voice Pro", "7D Streak"};
    static const char *b_subs[4]   = {"Aktif",      "Aktif",     "Aktif",     "Terkunci"};
    const lv_color_t b_bg[4]       = {C_YELLOW, C_MINT, C_BLUE, C_CREAM_TRACK};
    const lv_color_t b_sh[4]       = {C_YELLOW_DARK, C_MINT_DARK, C_BLUE_DARK, C_MUTED};

    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        lv_obj_t *b = lv_obj_create(bcard);
        lv_obj_remove_style_all(b);
        lv_obj_set_pos(b, 2 + col * 214, 20 + row * 44);
        lv_obj_set_size(b, 206, 36);
        style_chunky_btn(b, b_bg[i], b_sh[i], 14);
        lv_obj_set_style_shadow_offset_y(b, 3, 0);
        lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
        s_profile.badges[i] = b;

        lv_color_t fg = (i == 1 || i == 2) ? C_PURE_WHITE : C_TEXT;
        lv_obj_t *t = label_create(b, b_titles[i], LV_FONT_DEFAULT, fg);
        lv_obj_align(t, LV_ALIGN_LEFT_MID, 6, 0);
        lv_obj_t *s = label_create(b, b_subs[i], LV_FONT_DEFAULT, fg);
        lv_obj_align(s, LV_ALIGN_RIGHT_MID, -6, 0);
    }
}

/* Global Live Companion Speak Overlay (pops over ANY screen when website triggers MQTT speak). */
static void create_companion_overlay(void) {
    lv_obj_t *layer = lv_layer_top();
    s_companion.panel = lv_obj_create(layer);
    lv_obj_remove_style_all(s_companion.panel);
    lv_obj_set_pos(s_companion.panel, 28, 62);
    lv_obj_set_size(s_companion.panel, 424, 196);
    lv_obj_set_style_bg_color(s_companion.panel, C_WHITE, 0);
    lv_obj_set_style_bg_opa(s_companion.panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_companion.panel, C_MINT, 0);
    lv_obj_set_style_border_width(s_companion.panel, 4, 0);
    lv_obj_set_style_radius(s_companion.panel, 20, 0);
    lv_obj_set_style_shadow_color(s_companion.panel, lv_color_hex(0x0A162B), 0);
    lv_obj_set_style_shadow_opa(s_companion.panel, LV_OPA_80, 0);
    lv_obj_set_style_shadow_width(s_companion.panel, 20, 0);
    lv_obj_set_style_shadow_offset_y(s_companion.panel, 8, 0);
    lv_obj_remove_flag(s_companion.panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *hdr = lv_obj_create(s_companion.panel);
    lv_obj_remove_style_all(hdr);
    lv_obj_set_pos(hdr, 0, 0);
    lv_obj_set_size(hdr, 416, 40);
    lv_obj_set_style_bg_color(hdr, C_MINT, 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    s_companion.title = label_create(hdr, LV_SYMBOL_VOLUME_MAX "  NARA BERBICARA",
                                     FONT_20, C_PURE_WHITE);
    lv_obj_center(s_companion.title);

    s_companion.body = label_create(s_companion.panel, "Mendengarkan respon NARA...",
                                    LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_companion.body, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_companion.body, 384, 108);
    lv_obj_set_pos(s_companion.body, 18, 52);

    lv_obj_t *hint = label_create(s_companion.panel, "Tekan A atau B untuk menutup",
                                  LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_add_flag(s_companion.panel, LV_OBJ_FLAG_HIDDEN);
}

static void splash_done_cb(lv_timer_t *timer) {
    (void)timer;
    s_splash_timer = NULL;
    ui_show_screen(UI_SCREEN_HOME);
    on_splash_finished();
}

static void feedback_done_cb(lv_timer_t *timer) {
    (void)timer;
    s_latihan.feedback_timer = NULL;
    lv_obj_add_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);
}

static void wave_anim_exec(void *obj, int32_t value) {
    lv_obj_set_height((lv_obj_t *)obj, value);
}

/* Start or stop inexpensive repeating waveform animations. */
static void start_voice_animation(bool enabled) {
    static const int base[] = {14, 28, 20, 40, 24, 32, 16};
    for (int i = 0; i < 7; ++i) {
        lv_anim_delete(s_voice.wave[i], wave_anim_exec);
        if (!enabled) {
            lv_obj_set_height(s_voice.wave[i], base[i]);
            continue;
        }
        lv_anim_t anim;
        lv_anim_init(&anim);
        lv_anim_set_var(&anim, s_voice.wave[i]);
        lv_anim_set_exec_cb(&anim, wave_anim_exec);
        lv_anim_set_values(&anim, 10, 42 - (i % 3) * 4);
        lv_anim_set_duration(&anim, 360 + i * 45);
        lv_anim_set_reverse_duration(&anim, 360 + i * 45);
        lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&anim);
    }
}

static bool status_connected(const char *status) {
    if (!status) return false;
    return strstr(status, "onnect") || strstr(status, "ONLINE") ||
           strstr(status, "online") || strstr(status, "Aktif") ||
           strstr(status, "aktif");
}
