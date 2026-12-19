#include "ui.h"
#include "lvgl_private.h"
#include "nara_logo_img.h"
#include "nara_logo_small.h"
#include "nara_logo_white.h"
#include "nara_splash_img.h"
#include "nara_splash_assets.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define UI_WIDTH            480
#define UI_HEIGHT           320
#define UI_MARGIN           14
#define UI_HEADER_HEIGHT    44
#define UI_CARD_RADIUS      22
#define UI_FOCUS_WIDTH      4
#define UI_FEEDBACK_MS      1000
#define UI_MAX_MATERIALS    20
#define UI_CATALOG_ROWS     4
#define READER_TEXT_WIDTH   250
#define READER_TEXT_HEIGHT  126
#define READER_LINE_SPACE   3
#define READER_FONT         (&lv_font_montserrat_14)

/* Apple iOS 18/26 Liquid Glass Palette (Light default + Dark/Titanium live switch) */
#define C_BG            lv_color_hex(0xF2F2F7)
#define C_BG_DARK       lv_color_hex(0xE5ECF8)
#define C_WHITE         lv_color_hex(0xFFFFFF)
#define C_CREAM_SOFT    lv_color_hex(0xF2F2F7)
#define C_CREAM_TRACK   lv_color_hex(0xE5E5EA)
#define C_BLUE          lv_color_hex(0x007AFF)
#define C_BLUE_DARK     lv_color_hex(0x0056CC)
#define C_BLUE_SOFT     lv_color_hex(0xE5F1FF)
#define C_PINK          lv_color_hex(0xFF2D55)
#define C_PINK_DARK     lv_color_hex(0xD7003A)
#define C_PINK_SOFT     lv_color_hex(0xFFE5EB)
#define C_PURPLE        lv_color_hex(0x5856D6)
#define C_PURPLE_DARK   lv_color_hex(0x3634A3)
#define C_MINT          lv_color_hex(0x34C759)
#define C_MINT_DARK     lv_color_hex(0x248A3D)
#define C_MINT_SOFT     lv_color_hex(0xE4F9E9)
#define C_YELLOW        lv_color_hex(0xFF9500)
#define C_YELLOW_DARK   lv_color_hex(0xC97000)
#define C_RED           lv_color_hex(0xFF3B30)
#define C_RED_DARK      lv_color_hex(0xC92A22)
#define C_TEXT          lv_color_hex(0x1C1C1E)
#define C_MUTED         lv_color_hex(0x6E6E73)
#define C_LINE          lv_color_hex(0xE5E5EA)
#define C_PURE_WHITE    lv_color_hex(0xFFFFFF)
#define C_ISLAND        lv_color_hex(0x000000)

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
    lv_obj_t *island;
    lv_obj_t *status_hit;
    lv_obj_t *quick_hint;
    lv_obj_t *island_detail;
    lv_obj_t *island_page_pill;
    lv_obj_t *island_page_lbl;
    lv_obj_t *island_actions;
    lv_obj_t *island_btns[3];
    lv_obj_t *island_btn_lbls[3];
    lv_obj_t *island_music_bar;
    lv_obj_t *island_eq[3];
    lv_timer_t *island_toast_timer;
    lv_obj_t *dock_tray;
    lv_obj_t *home_bar;
    lv_obj_t *home_bar_hit;
    lv_obj_t *search_pill;
    lv_obj_t *spot_overlay;
    lv_obj_t *spot_chips[4];
    lv_obj_t *spot_rows[4];
    lv_obj_t *spot_labels[4];
    lv_obj_t *spot_sub[4];
    lv_obj_t *spot_query_lbl;
    lv_obj_t *cc_overlay;
    lv_obj_t *cc_btns[8]; /* 0..3: 2x2 grid, 4: bright, 5: vol, 6: standby, 7: close */
    lv_obj_t *cc_bright_bar;
    lv_obj_t *cc_bright_lbl;
    lv_obj_t *cc_vol_bar;
    lv_obj_t *cc_vol_lbl;
    lv_obj_t *cc_theme_lbl;
    lv_obj_t *cc_pomo_btn;
    lv_obj_t *cc_pomo_lbl;
    lv_obj_t *dim_overlay;
    lv_obj_t *standby_overlay;
    lv_obj_t *standby_time;
    lv_obj_t *standby_sec;
    lv_obj_t *standby_date;
    lv_obj_t *standby_bat;
    lv_obj_t *flash_overlay;
    lv_obj_t *flash_card;
    lv_obj_t *flash_tag;
    lv_obj_t *flash_text;
    lv_obj_t *flash_counter;
    lv_obj_t *cards[6];   /* 0..3: 1x4 main row, 4..5: bottom 2 utility icons */
    lv_obj_t *hud_label;
    lv_obj_t *caption;
    lv_obj_t *wifi_dot;
    lv_obj_t *mqtt_dot;
    lv_obj_t *wifi_icon;
    lv_obj_t *battery_icon;
    lv_obj_t *battery_text;
    lv_timer_t *clock_timer;
    char class_level[16];
    uint8_t focus;
    uint8_t quick_focus;
    uint8_t island_focus;
    uint8_t island_page;   /* 0=Study Hub, 1=Study Beats, 2=Daily Rings */
    uint8_t music_track;   /* 0..2 */
    uint8_t music_prog;    /* 0..100 */
    uint8_t cc_focus;
    uint8_t brightness; /* 20..100 */
    uint8_t flash_idx;
    uint8_t spot_cat;
    uint8_t spot_focus;
    uint8_t spot_match_idx[10];
    uint8_t spot_match_count;
    uint16_t pomo_sec;
    bool pomo_running;
    bool music_playing;
    bool island_expanded;
    bool island_toasting;
    bool spot_open;
    bool cc_open;
    bool standby_open;
    bool flash_open;
    bool flash_flipped;
} home_ui_t;

typedef enum {
    BELAJAR_VIEW_CATALOG = 0,
    BELAJAR_VIEW_READER,
    BELAJAR_VIEW_VIDEO,
    BELAJAR_VIEW_LOADING,
    BELAJAR_VIEW_ERROR,
} belajar_view_t;

typedef enum {
    READER_READ,
    READER_ASK,
    READER_SAVE,
    READER_VIDEO,
    READER_IMAGE,
    READER_DONE,
    READER_ACTION_COUNT,
} reader_action_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *catalog;
    lv_obj_t *catalog_status;
    lv_obj_t *catalog_rows[UI_CATALOG_ROWS];
    lv_obj_t *catalog_titles[UI_CATALOG_ROWS];
    lv_obj_t *catalog_meta;
    lv_obj_t *reader;
    lv_obj_t *reader_page;
    lv_obj_t *action_menu;
    lv_obj_t *title;
    lv_obj_t *summary;
    lv_obj_t *illus_box;
    lv_obj_t *illus_img;
    lv_image_dsc_t illus_dsc;
    lv_obj_t *zoom_overlay;
    lv_obj_t *zoom_img;
    lv_obj_t *zoom_status;
    lv_image_dsc_t zoom_dsc;
    lv_obj_t *actions[READER_ACTION_COUNT];
    lv_obj_t *controls;
    lv_obj_t *done_lbl;
    lv_obj_t *page;
    lv_obj_t *source;
    lv_obj_t *progress;
    lv_obj_t *video_view;
    lv_obj_t *video_img;
    lv_obj_t *video_title;
    lv_obj_t *video_status;
    lv_obj_t *video_idx_lbl;
    lv_obj_t *video_play_lbl;
    lv_image_dsc_t video_dsc;
    char titles[UI_MAX_MATERIALS][72];
    bool completed[UI_MAX_MATERIALS];
    uint8_t count;
    uint8_t selected;
    uint8_t first;
    belajar_view_t view;
    int action_focus;
} belajar_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *counter;
    lv_obj_t *blitz_btn;
    lv_obj_t *blitz_lbl;
    lv_obj_t *question;
    lv_obj_t *options[4];
    lv_obj_t *option_labels[4];
    lv_obj_t *feedback;
    lv_obj_t *feedback_text;
    lv_timer_t *feedback_timer;
    uint8_t focus;
    uint8_t option_count;
    bool blitz_active;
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
    lv_obj_t *avatar;
    lv_obj_t *level_btn;
    lv_obj_t *rings_hit;
    lv_obj_t *level_lbl;
    lv_obj_t *rank_lbl;
    lv_obj_t *xp_bar;
    lv_obj_t *xp_lbl;
    lv_obj_t *streak_lbl;
    lv_obj_t *badges[4];
    uint8_t focus;      /* 0: avatar, 1: kelas, 2: rings, 3..6: badges */
    uint8_t avatar_col; /* 0..4 */
    uint8_t class_idx;  /* 0..4 */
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
static profile_ui_t s_profile;
static companion_ui_t s_companion;
static lv_timer_t *s_splash_timer;

static lv_style_t s_style_screen;
static lv_style_t s_style_card;
static lv_style_t s_style_surface;
static lv_style_t s_style_dock;
static lv_style_t s_style_text;
static lv_style_t s_style_muted;
static lv_style_t s_style_focus;
static lv_style_t s_style_header;
static bool s_styles_ready;
static uint8_t s_current_theme = 0;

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
static void create_profile(void);
static void create_companion_overlay(void);
static void create_wifi(void);
static void splash_done_cb(lv_timer_t *timer);
static void feedback_done_cb(lv_timer_t *timer);
static void wave_anim_exec(void *obj, int32_t value);
static void start_voice_animation(bool enabled);
static void belajar_update_actions(void);
static void belajar_move_action(int column_delta, int row_delta);
static void belajar_activate_action(reader_action_t action);
static void play_home_entrance_anim(void);
static void toggle_dynamic_island(void);
static void update_island_focus(void);
static void island_refresh_page(void);
static void island_show_toast(const char *msg, lv_color_t accent);
static void island_activate_action(uint8_t idx);
static void spotlight_open(bool open);
static void spotlight_refresh(void);
static void spotlight_activate_selected(void);
static void cc_open(bool open);
static void cc_refresh(void);
static void update_cc_focus(void);
static void cc_activate(int id);
static void update_profile_focus(void);
static void profile_activate(uint8_t idx);
static void standby_open(bool open);
static uint8_t s_user_fc_count = 0;

static void flashcard_open(bool open);
static void flashcard_refresh(void);

void on_splash_finished(void) __attribute__((weak));
bool on_mode_selected(int mode) __attribute__((weak));
void on_belajar_select(int material_index) __attribute__((weak));
void on_belajar_retry(void) __attribute__((weak));
void on_belajar_page(int delta) __attribute__((weak));
void on_belajar_speak(const char *page_text) __attribute__((weak));
void on_belajar_ask_ai(const char *chapter_title, const char *page_text) __attribute__((weak));
void on_belajar_illus_zoom(void) __attribute__((weak));
void on_belajar_complete(int material_index) __attribute__((weak));
void on_profile_level_changed(const char *new_level) __attribute__((weak));
void on_belajar_video_open(const char *chapter_title, int material_index) __attribute__((weak));
void on_belajar_video_nav(int delta) __attribute__((weak));
void on_belajar_video_pause_toggle(void) __attribute__((weak));
void on_belajar_video_seek(int delta_sec) __attribute__((weak));
void on_belajar_video_close(void) __attribute__((weak));
void on_latihan_answer(int option_index) __attribute__((weak));
void on_latihan_blitz_toggle(bool start) __attribute__((weak));
void on_coding_run(const char *code) __attribute__((weak));
void on_coding_next(void) __attribute__((weak));
bool on_result_action(bool coding, ui_result_action_t action) __attribute__((weak));
void on_result_review_page(bool coding, int delta) __attribute__((weak));
void on_voice_action(bool vision) __attribute__((weak));
void on_camera_preview_toggle(bool active) __attribute__((weak));
void on_setting_action(int action) __attribute__((weak));
void on_setting_volume_changed(int volume) __attribute__((weak));
void on_setting_brightness_changed(int brightness) __attribute__((weak));
void on_setting_test_speaker(void) __attribute__((weak));
void on_music_control(bool playing, int track_idx) __attribute__((weak));

void on_splash_finished(void) { }
bool on_mode_selected(int mode) { (void)mode; return true; }
void on_belajar_select(int material_index) { (void)material_index; }
void on_belajar_retry(void) { }
void on_belajar_page(int delta) { (void)delta; }
void on_belajar_speak(const char *page_text) { (void)page_text; }
void on_belajar_ask_ai(const char *chapter_title, const char *page_text) { (void)chapter_title; (void)page_text; }
void on_belajar_illus_zoom(void) {
    lv_label_set_text(s_belajar.zoom_status, "Pembesaran gambar belum tersedia di perangkat ini.");
}
void on_belajar_complete(int material_index) { (void)material_index; }
void on_profile_level_changed(const char *new_level) { (void)new_level; }
void on_belajar_video_open(const char *chapter_title, int material_index) {
    (void)chapter_title;
    (void)material_index;
    lv_label_set_text(s_belajar.video_status, "Video belum tersedia di perangkat ini. Tekan B untuk kembali.");
}
void on_belajar_video_nav(int delta) { (void)delta; }
void on_belajar_video_pause_toggle(void) { }
void on_belajar_video_seek(int delta_sec) { (void)delta_sec; }
void on_belajar_video_close(void) { }
void on_latihan_answer(int option_index) { (void)option_index; }
void on_latihan_blitz_toggle(bool start) { (void)start; }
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
void on_setting_brightness_changed(int brightness) { (void)brightness; }
void on_setting_test_speaker(void) { }
void on_music_control(bool playing, int track_idx) { (void)playing; (void)track_idx; }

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
        /* Authentic iOS App Open/Close: rise over Home on open, drop out to reveal Home on close */
        lv_screen_load_anim_t anim = LV_SCREEN_LOAD_ANIM_OVER_TOP;
        uint32_t dur = 260;
        if (screen_id == UI_SCREEN_HOME) {
            anim = LV_SCREEN_LOAD_ANIM_OUT_BOTTOM;
            dur = 240;
        }
        lv_screen_load_anim(s_screens[screen_id], anim, dur, 0, false);
    } else {
        lv_screen_load(s_screens[screen_id]);
    }
    lv_obj_invalidate(s_screens[screen_id]);
    s_active_screen = screen_id;
    if (screen_id == UI_SCREEN_SPLASH) {
        if (s_home.home_bar_hit) lv_obj_add_flag(s_home.home_bar_hit, LV_OBJ_FLAG_HIDDEN);
        nara_ui_play_splash_anim();
    } else if (screen_id == UI_SCREEN_HOME) {
        if (s_home.home_bar_hit) {
            lv_obj_clear_flag(s_home.home_bar_hit, LV_OBJ_FLAG_HIDDEN);
            lv_obj_move_foreground(s_home.home_bar_hit);
        }
        play_home_entrance_anim();
    } else {
        if (s_home.home_bar_hit) lv_obj_add_flag(s_home.home_bar_hit, LV_OBJ_FLAG_HIDDEN);
    }
    start_voice_animation(screen_id == UI_SCREEN_VOICE && s_voice.state == UI_VOICE_LISTENING);
}

int ui_get_active_screen(void) {
    return s_active_screen;
}

void ui_home_set_status(bool wifi_connected, bool mqtt_connected) {
    mqtt_connected = wifi_connected && mqtt_connected;
    lv_label_set_text(s_pairing.wifi_text, wifi_connected ? "Terhubung" : "Terputus");
    lv_label_set_text(s_pairing.mqtt_text, mqtt_connected ? "Terhubung" : "Terputus");
    lv_obj_set_style_bg_color(s_pairing.wifi_dot, wifi_connected ? C_MINT : C_RED, 0);
    lv_obj_set_style_bg_color(s_pairing.mqtt_dot, mqtt_connected ? C_MINT : C_RED, 0);
    lv_obj_set_style_bg_color(s_home.wifi_dot, wifi_connected ? C_MINT : C_RED, 0);
    lv_obj_set_style_bg_color(s_home.mqtt_dot, mqtt_connected ? C_MINT : C_RED, 0);
    if (s_home.wifi_icon) {
        if (wifi_connected) {
            lv_obj_remove_local_style_prop(s_home.wifi_icon, LV_STYLE_TEXT_COLOR, 0);
        } else {
            lv_obj_set_style_text_color(s_home.wifi_icon, C_RED, 0);
        }
    }
}

void ui_home_set_battery(int percent) {
    if (!s_home.battery_icon || !s_home.battery_text) return;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    lv_color_t col = C_MINT;
    if (percent <= 15) {
        col = C_RED;
    } else if (percent <= 35) {
        col = C_YELLOW;
    }
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", percent);
    lv_obj_set_style_bg_color(s_home.battery_icon, col, 0);
    lv_label_set_text(s_home.battery_text, buf);
}

static bool belajar_zoom_is_open(void) {
    return s_active_screen == UI_SCREEN_BELAJAR &&
           !lv_obj_has_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN);
}

/* Move vertically in the 2x2 home/question grids. */
void ui_handle_key_up(void) {
    if (belajar_zoom_is_open()) return;
    if (s_home.standby_open) { standby_open(false); return; }
    if (s_home.flash_open) return;
    if (s_active_screen == UI_SCREEN_PROFILE) {
        if (s_profile.focus >= 5U) s_profile.focus -= 2U;
        else if (s_profile.focus >= 3U) s_profile.focus = (s_profile.focus == 3U) ? 1U : 2U;
        else s_profile.focus = (s_profile.focus == 0U) ? 5U : 6U;
        update_profile_focus();
        return;
    }
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.cc_open) {
                if (s_home.cc_focus == 2U) s_home.cc_focus = 0U;
                else if (s_home.cc_focus == 3U) s_home.cc_focus = 1U;
                else if (s_home.cc_focus == 7U) s_home.cc_focus = 6U;
                else s_home.cc_focus = (s_home.cc_focus + 7U) % 8U;
                update_cc_focus();
                break;
            }
            if (s_home.spot_open) {
                if (s_home.spot_match_count > 0) {
                    s_home.spot_focus = (s_home.spot_focus + s_home.spot_match_count - 1U) % s_home.spot_match_count;
                    spotlight_refresh();
                }
                break;
            }
            if (s_home.island_expanded) {
                s_home.island_page = (s_home.island_page + 1U) % 3U;
                s_home.island_focus = 0;
                island_refresh_page();
                update_island_focus();
                break;
            }
            if (s_home.focus >= 4U) {
                s_home.focus = (s_home.focus == 4U) ? 1U : 2U;
                update_home_focus();
            } else {
                s_home.quick_focus = 1;
                update_home_focus();
            }
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                s_belajar.selected = (s_belajar.selected + s_belajar.count - 1U) % s_belajar.count;
                update_belajar_catalog();
            } else if (s_belajar.view == BELAJAR_VIEW_READER) {
                belajar_move_action(0, -1);
            } else if (s_belajar.view == BELAJAR_VIEW_VIDEO) {
                on_belajar_video_nav(-1);
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            if (s_latihan.focus == 4U) {
                s_latihan.focus = (s_latihan.option_count > 2) ? 2U : 0U;
            } else if (s_latihan.focus >= 2U) {
                s_latihan.focus -= 2U;
            } else {
                s_latihan.focus = 4U; /* Focus Blitz 60s pill in header */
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
        default:
            break;
    }
}

void ui_handle_key_down(void) {
    if (belajar_zoom_is_open()) return;
    if (s_home.standby_open) { standby_open(false); return; }
    if (s_home.flash_open) return;
    if (s_active_screen == UI_SCREEN_PROFILE) {
        if (s_profile.focus < 3U) s_profile.focus = (s_profile.focus <= 1U) ? 3U : 4U;
        else if (s_profile.focus <= 4U) s_profile.focus += 2U;
        else s_profile.focus = (s_profile.focus == 5U) ? 0U : 2U;
        update_profile_focus();
        return;
    }
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.cc_open) {
                if (s_home.cc_focus == 0U) s_home.cc_focus = 2U;
                else if (s_home.cc_focus == 1U) s_home.cc_focus = 3U;
                else if (s_home.cc_focus == 6U) s_home.cc_focus = 7U;
                else s_home.cc_focus = (s_home.cc_focus + 1U) % 8U;
                update_cc_focus();
                break;
            }
            if (s_home.spot_open) {
                if (s_home.spot_match_count > 0) {
                    s_home.spot_focus = (s_home.spot_focus + 1U) % s_home.spot_match_count;
                    spotlight_refresh();
                }
                break;
            }
            if (s_home.island_expanded) {
                toggle_dynamic_island();
                break;
            }
            if (s_home.quick_focus) {
                s_home.quick_focus = 0;
                update_home_focus();
                break;
            }
            if (s_home.focus < 4U) {
                s_home.focus = (s_home.focus < 2U) ? 4U : 5U;
                update_home_focus();
            } else {
                spotlight_open(true);
            }
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                s_belajar.selected = (s_belajar.selected + 1U) % s_belajar.count;
                update_belajar_catalog();
            } else if (s_belajar.view == BELAJAR_VIEW_READER) {
                if (s_belajar.action_focus < 0) {
                    s_belajar.action_focus = READER_READ;
                    belajar_update_actions();
                } else {
                    belajar_move_action(0, 1);
                }
            } else if (s_belajar.view == BELAJAR_VIEW_VIDEO) {
                on_belajar_video_nav(1);
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            if (s_latihan.focus == 4U) {
                s_latihan.focus = 0U;
            } else if (s_latihan.focus < 2U && s_latihan.focus + 2U < s_latihan.option_count) {
                s_latihan.focus += 2U;
            } else {
                s_latihan.focus = 4U;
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
        default:
            break;
    }
}

/* Move focus or content to the previous item. */
void ui_handle_key_left(void) {
    if (belajar_zoom_is_open()) return;
    if (s_home.standby_open) { standby_open(false); return; }
    if (s_home.flash_open) {
        uint8_t tot = (uint8_t)(8U + s_user_fc_count);
        s_home.flash_idx = (uint8_t)((s_home.flash_idx + tot - 1U) % tot);
        s_home.flash_flipped = false;
        flashcard_refresh();
        return;
    }
    if (s_active_screen == UI_SCREEN_PROFILE) {
        s_profile.focus = (s_profile.focus + 6U) % 7U;
        update_profile_focus();
        return;
    }
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.cc_open) {
                s_home.cc_focus = (s_home.cc_focus + 7U) % 8U;
                update_cc_focus();
                break;
            }
            if (s_home.spot_open) {
                s_home.spot_cat = (s_home.spot_cat + 3U) % 4U;
                s_home.spot_focus = 0;
                spotlight_refresh();
                break;
            }
            if (s_home.island_expanded) {
                s_home.island_focus = (s_home.island_focus + 2U) % 3U;
                update_island_focus();
                break;
            }
            if (s_home.quick_focus) s_home.quick_focus = 1;
            else if (s_home.focus < 4U) s_home.focus = (s_home.focus + 3U) % 4U;
            else s_home.focus = (s_home.focus == 4U) ? 5U : 4U;
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_READER) {
                if (s_belajar.action_focus < 0) on_belajar_page(-1);
                else belajar_move_action(-1, 0);
            } else if (s_belajar.view == BELAJAR_VIEW_VIDEO) on_belajar_video_seek(-10);
            else if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                uint8_t step = s_belajar.selected >= UI_CATALOG_ROWS ? UI_CATALOG_ROWS : s_belajar.selected;
                s_belajar.selected -= step;
                update_belajar_catalog();
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            if (s_latihan.focus == 4U) {
                s_latihan.focus = 0U;
            } else if (s_latihan.option_count > 0) {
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
        default:
            break;
    }
}

/* Activate the focused item on the current screen. */
void ui_handle_key_ok(void) {
    if (belajar_zoom_is_open()) {
        lv_obj_add_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (s_home.standby_open) { standby_open(false); return; }
    if (s_home.flash_open) {
        s_home.flash_flipped = !s_home.flash_flipped;
        flashcard_refresh();
        return;
    }
    if (s_active_screen == UI_SCREEN_PROFILE) {
        profile_activate(s_profile.focus);
        return;
    }
    if (s_companion.panel && !lv_obj_has_flag(s_companion.panel, LV_OBJ_FLAG_HIDDEN)) {
        ui_companion_hide_speak();
        return;
    }
    switch (s_active_screen) {
        case UI_SCREEN_SPLASH:
            nara_ui_splash_exit_slide();
            break;
        case UI_SCREEN_HOME:
            if (s_home.cc_open) {
                cc_activate((int)s_home.cc_focus);
                break;
            }
            if (s_home.spot_open) {
                spotlight_activate_selected();
                break;
            }
            if (s_home.island_expanded) {
                island_activate_action(s_home.island_focus);
                break;
            }
            if (s_home.quick_focus) {
                bool controls = s_home.quick_focus == 2;
                s_home.quick_focus = 0;
                update_home_focus();
                if (controls) cc_open(true);
                else toggle_dynamic_island();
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
            } else if (s_belajar.view == BELAJAR_VIEW_READER) {
                belajar_activate_action(s_belajar.action_focus < 0 ?
                                         READER_READ : (reader_action_t)s_belajar.action_focus);
            } else if (s_belajar.view == BELAJAR_VIEW_VIDEO) {
                on_belajar_video_pause_toggle();
            } else if (s_belajar.view == BELAJAR_VIEW_ERROR) {
                on_belajar_retry();
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) {
                if (s_latihan.focus == 4U) {
                    on_latihan_blitz_toggle(!s_latihan.blitz_active);
                    s_latihan.focus = 0U;
                    update_latihan_focus();
                } else if (s_latihan.option_count > 0) {
                    on_latihan_answer(s_latihan.focus);
                }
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
                    s_pairing.voice_idx = 0U; /* Tetap pakai voice cewek (GADIS) */
                    lv_label_set_text(s_pairing.audio_status, "Suara AI: GADIS (Cewek) Aktif");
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
        default:
            break;
    }
}

/* B/Back always returns one level to Home; Home itself remains stable. */
void ui_handle_key_back(void) {
    if (s_home.standby_open) { standby_open(false); return; }
    if (s_home.flash_open) { flashcard_open(false); return; }
    if (s_companion.panel && !lv_obj_has_flag(s_companion.panel, LV_OBJ_FLAG_HIDDEN)) {
        ui_companion_hide_speak();
        return;
    }
    if (s_active_screen == UI_SCREEN_HOME && s_home.cc_open) {
        cc_open(false);
        return;
    }
    if (s_active_screen == UI_SCREEN_HOME && s_home.spot_open) {
        spotlight_open(false);
        return;
    }
    if (s_active_screen == UI_SCREEN_HOME && s_home.island_expanded) {
        toggle_dynamic_island();
        return;
    }
    if (s_active_screen == UI_SCREEN_HOME && s_home.quick_focus) {
        s_home.quick_focus = 0;
        update_home_focus();
        return;
    }
    if (belajar_zoom_is_open()) {
        lv_obj_add_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (s_active_screen == UI_SCREEN_BELAJAR && s_belajar.view == BELAJAR_VIEW_VIDEO) {
        on_belajar_video_close();
        ui_belajar_video_close();
        return;
    }
    if (s_active_screen == UI_SCREEN_BELAJAR && s_belajar.view == BELAJAR_VIEW_READER) {
        if (s_belajar.action_focus >= 0) {
            s_belajar.action_focus = -1;
            belajar_update_actions();
            return;
        }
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
    if (belajar_zoom_is_open()) return;
    if (s_home.standby_open) { standby_open(false); return; }
    if (s_home.flash_open) {
        uint8_t tot = (uint8_t)(8U + s_user_fc_count);
        s_home.flash_idx = (uint8_t)((s_home.flash_idx + 1U) % tot);
        s_home.flash_flipped = false;
        flashcard_refresh();
        return;
    }
    if (s_active_screen == UI_SCREEN_PROFILE) {
        s_profile.focus = (s_profile.focus + 1U) % 7U;
        update_profile_focus();
        return;
    }
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            if (s_home.cc_open) {
                s_home.cc_focus = (s_home.cc_focus + 1U) % 8U;
                update_cc_focus();
                break;
            }
            if (s_home.spot_open) {
                s_home.spot_cat = (s_home.spot_cat + 1U) % 4U;
                s_home.spot_focus = 0;
                spotlight_refresh();
                break;
            }
            if (s_home.island_expanded) {
                s_home.island_focus = (s_home.island_focus + 1U) % 3U;
                update_island_focus();
                break;
            }
            if (s_home.quick_focus) s_home.quick_focus = 2;
            else if (s_home.focus < 4U) s_home.focus = (s_home.focus + 1U) % 4U;
            else s_home.focus = (s_home.focus == 4U) ? 5U : 4U;
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            if (s_belajar.view == BELAJAR_VIEW_READER) {
                if (s_belajar.action_focus < 0) on_belajar_page(1);
                else belajar_move_action(1, 0);
            } else if (s_belajar.view == BELAJAR_VIEW_VIDEO) on_belajar_video_seek(10);
            else if (s_belajar.view == BELAJAR_VIEW_CATALOG && s_belajar.count > 0) {
                int next = s_belajar.selected + UI_CATALOG_ROWS;
                s_belajar.selected = next < s_belajar.count ? next : s_belajar.count - 1;
                update_belajar_catalog();
            }
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            if (s_latihan.focus == 4U) {
                s_latihan.focus = 0U;
            } else if (s_latihan.option_count > 0) {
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
        snprintf(s_belajar.titles[i], sizeof(s_belajar.titles[i]), "%.68s",
                 titles && titles[i] ? titles[i] : "Materi tanpa judul");
        s_belajar.completed[i] = false;
    }
    lv_obj_add_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);
    if (s_belajar.video_view) lv_obj_add_flag(s_belajar.video_view, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_belajar.catalog, LV_OBJ_FLAG_HIDDEN);
    {
        char hdr[64];
        const char *lvl = s_home.class_level[0] ? s_home.class_level : "SMA-10";
        if (count > 0) snprintf(hdr, sizeof(hdr), "%s | KKA Kemendikdasmen", lvl);
        else snprintf(hdr, sizeof(hdr), "Belum ada modul KKA tersedia");
        lv_label_set_text(s_belajar.catalog_status, hdr);
    }
    if (count > 0) update_belajar_catalog();
}

void ui_belajar_set_level_label(const char *level_label) {
    if (!s_belajar.catalog_status) return;
    char hdr[64];
    snprintf(hdr, sizeof(hdr), "%s | KKA Kemendikdasmen",
             (level_label && level_label[0]) ? level_label : "SMA-10");
    lv_label_set_text(s_belajar.catalog_status, hdr);
}

void ui_belajar_mark_completed(int material_index, bool done) {
    if (material_index < 0 || material_index >= UI_MAX_MATERIALS) return;
    s_belajar.completed[material_index] = done;
    if (s_belajar.done_lbl && material_index == s_belajar.selected) {
        lv_label_set_text(s_belajar.done_lbl, done ? "Selesai" : "+25 XP");
    }
    if (s_belajar.view == BELAJAR_VIEW_CATALOG) {
        update_belajar_catalog();
    }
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

static bool str_icontains(const char *hay, const char *needle) {
    if (!hay || !needle || !needle[0]) return false;
    size_t nlen = strlen(needle);
    for (const char *p = hay; *p; ++p) {
        size_t i = 0;
        while (i < nlen && p[i]) {
            char a = p[i];
            char b = needle[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
            if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
            if (a != b) break;
            ++i;
        }
        if (i == nlen) return true;
    }
    return false;
}

/* Render a native LVGL textbook-style illustration matched to the KKA chapter & page */
static void belajar_render_illustration(const char *title, const char *summary) {
    if (!s_belajar.illus_box) return;
    lv_obj_clean(s_belajar.illus_box);
    s_belajar.illus_img = NULL;

    bool dark = (s_pairing.theme_idx == 1);
    const char *t = title ? title : "";
    const char *s = summary ? summary : "";

    /* Classify into 6 textbook illustration archetypes */
    int kind = 5; /* default: mini Python code editor */
    if (str_icontains(t, "etika") || str_icontains(t, "hak cipta") || str_icontains(t, "keamanan") ||
        str_icontains(t, "risiko") || str_icontains(s, "deepfake") || str_icontains(s, "privasi")) {
        kind = 4; /* Digital Shield: Etika & Keamanan */
    } else if (str_icontains(t, "prompt") || str_icontains(t, "design") || str_icontains(t, "kolaborasi") ||
               str_icontains(s, "prompt")) {
        kind = 3; /* Prompt Engineering Chat */
    } else if (str_icontains(t, "flowchart") || str_icontains(t, "algoritma") || str_icontains(t, "debug") ||
               str_icontains(t, "percabangan") || str_icontains(s, "flowchart")) {
        kind = 0; /* Flowchart Diagram */
    } else if (str_icontains(t, "komputasional") || str_icontains(s, "dekomposisi") || str_icontains(s, "abstraksi")) {
        kind = 2; /* Computational Thinking Decomposition */
    } else if (str_icontains(t, "ka") || str_icontains(t, "kecerdasan") || str_icontains(t, "pola") ||
               str_icontains(t, "klasifikasi") || str_icontains(s, "kecerdasan")) {
        kind = 1; /* Neural Network / AI Model */
    }

    const char *caption = "Contoh Kode";
    if (kind == 0) {
        /* Flowchart Diagram */
        lv_obj_set_style_bg_color(s_belajar.illus_box, dark ? lv_color_hex(0x162238) : lv_color_hex(0xEEF4FF), 0);
        lv_obj_set_style_border_color(s_belajar.illus_box, dark ? lv_color_hex(0x2D4B7A) : lv_color_hex(0xBFDBFE), 0);
        caption = "Flowchart";

        lv_obj_t *n1 = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(n1);
        lv_obj_set_size(n1, 64, 20);
        lv_obj_align(n1, LV_ALIGN_TOP_MID, 0, 8);
        lv_obj_set_style_bg_color(n1, C_MINT, 0);
        lv_obj_set_style_bg_opa(n1, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(n1, 10, 0);
        lv_obj_t *l1 = label_create(n1, "MULAI", &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(l1);

        lv_obj_t *ln1 = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(ln1);
        lv_obj_set_size(ln1, 2, 10);
        lv_obj_align(ln1, LV_ALIGN_TOP_MID, 0, 28);
        lv_obj_set_style_bg_color(ln1, C_BLUE, 0);
        lv_obj_set_style_bg_opa(ln1, LV_OPA_COVER, 0);

        lv_obj_t *n2 = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(n2);
        lv_obj_set_size(n2, 92, 22);
        lv_obj_align(n2, LV_ALIGN_TOP_MID, 0, 38);
        lv_obj_set_style_bg_color(n2, C_BLUE, 0);
        lv_obj_set_style_bg_opa(n2, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(n2, 6, 0);
        lv_obj_t *l2 = label_create(n2, "IF x > 0?", &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(l2);

        lv_obj_t *ya = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(ya);
        lv_obj_set_size(ya, 48, 20);
        lv_obj_set_pos(ya, 12, 70);
        lv_obj_set_style_bg_color(ya, lv_color_hex(0x34C759), 0);
        lv_obj_set_style_bg_opa(ya, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(ya, 6, 0);
        lv_obj_t *ly = label_create(ya, "YA", &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(ly);

        lv_obj_t *no = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(no);
        lv_obj_set_size(no, 52, 20);
        lv_obj_set_pos(no, 68, 70);
        lv_obj_set_style_bg_color(no, lv_color_hex(0xFF3B30), 0);
        lv_obj_set_style_bg_opa(no, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(no, 6, 0);
        lv_obj_t *ln = label_create(no, "TIDAK", &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(ln);
    } else if (kind == 1) {
        /* Neural Network / AI Model */
        lv_obj_set_style_bg_color(s_belajar.illus_box, dark ? lv_color_hex(0x211836) : lv_color_hex(0xF5F0FF), 0);
        lv_obj_set_style_border_color(s_belajar.illus_box, dark ? lv_color_hex(0x4C3485) : lv_color_hex(0xDDD6FE), 0);
        caption = "Model AI";

        /* Connecting horizontal bars */
        for (int r = 0; r < 3; ++r) {
            lv_obj_t *bar = lv_obj_create(s_belajar.illus_box);
            lv_obj_remove_style_all(bar);
            lv_obj_set_size(bar, 84, 2);
            lv_obj_set_pos(bar, 24, 22 + r * 26);
            lv_obj_set_style_bg_color(bar, dark ? lv_color_hex(0x5B4B8A) : lv_color_hex(0xC4B5FD), 0);
            lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        }
        /* Input (3 blue), Hidden (3 purple), Output (2 mint) nodes */
        for (int r = 0; r < 3; ++r) {
            lv_obj_t *a = lv_obj_create(s_belajar.illus_box);
            lv_obj_remove_style_all(a);
            lv_obj_set_size(a, 14, 14);
            lv_obj_set_pos(a, 16, 16 + r * 26);
            lv_obj_set_style_bg_color(a, C_BLUE, 0);
            lv_obj_set_style_bg_opa(a, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(a, LV_RADIUS_CIRCLE, 0);

            lv_obj_t *b = lv_obj_create(s_belajar.illus_box);
            lv_obj_remove_style_all(b);
            lv_obj_set_size(b, 16, 16);
            lv_obj_set_pos(b, 58, 15 + r * 26);
            lv_obj_set_style_bg_color(b, C_PURPLE, 0);
            lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
        }
        for (int r = 0; r < 2; ++r) {
            lv_obj_t *c = lv_obj_create(s_belajar.illus_box);
            lv_obj_remove_style_all(c);
            lv_obj_set_size(c, 16, 16);
            lv_obj_set_pos(c, 100, 28 + r * 26);
            lv_obj_set_style_bg_color(c, C_MINT, 0);
            lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
        }
    } else if (kind == 2) {
        /* Computational Thinking Decomposition */
        lv_obj_set_style_bg_color(s_belajar.illus_box, dark ? lv_color_hex(0x112922) : lv_color_hex(0xECFDF5), 0);
        lv_obj_set_style_border_color(s_belajar.illus_box, dark ? lv_color_hex(0x235B4A) : lv_color_hex(0xA7F3D0), 0);
        caption = "Dekomposisi";

        lv_obj_t *top = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(top);
        lv_obj_set_size(top, 96, 22);
        lv_obj_align(top, LV_ALIGN_TOP_MID, 0, 10);
        lv_obj_set_style_bg_color(top, C_BLUE, 0);
        lv_obj_set_style_bg_opa(top, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(top, 8, 0);
        lv_obj_t *lt = label_create(top, "MASALAH", &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(lt);

        static const char *subs[3] = {"Pola", "Inti", "Algo"};
        lv_color_t sc[3] = {C_PURPLE, lv_color_hex(0xFF9500), C_MINT};
        for (int i = 0; i < 3; ++i) {
            lv_obj_t *sb = lv_obj_create(s_belajar.illus_box);
            lv_obj_remove_style_all(sb);
            lv_obj_set_size(sb, 36, 40);
            lv_obj_set_pos(sb, 8 + i * 40, 48);
            lv_obj_set_style_bg_color(sb, sc[i], 0);
            lv_obj_set_style_bg_opa(sb, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(sb, 8, 0);
            lv_obj_t *ls = label_create(sb, subs[i], &lv_font_montserrat_12, C_PURE_WHITE);
            lv_obj_center(ls);
        }
    } else if (kind == 3) {
        /* Prompt Engineering & Design */
        lv_obj_set_style_bg_color(s_belajar.illus_box, dark ? lv_color_hex(0x2A2012) : lv_color_hex(0xFFFBEB), 0);
        lv_obj_set_style_border_color(s_belajar.illus_box, dark ? lv_color_hex(0x63481E) : lv_color_hex(0xFDE68A), 0);
        caption = "Prompt AI";

        lv_obj_t *b1 = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(b1);
        lv_obj_set_size(b1, 104, 28);
        lv_obj_set_pos(b1, 18, 12);
        lv_obj_set_style_bg_color(b1, C_BLUE, 0);
        lv_obj_set_style_bg_opa(b1, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(b1, 10, 0);
        lv_obj_t *lb1 = label_create(b1, "Prompt: Buat...", &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(lb1);

        lv_obj_t *b2 = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(b2);
        lv_obj_set_size(b2, 104, 38);
        lv_obj_set_pos(b2, 10, 50);
        lv_obj_set_style_bg_color(b2, C_PURPLE, 0);
        lv_obj_set_style_bg_opa(b2, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(b2, 10, 0);
        lv_obj_t *lb2 = label_create(b2, LV_SYMBOL_CHARGE " Hasil AI\nSiap pakai!", &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(lb2);
    } else if (kind == 4) {
        /* Digital Shield: Etika & Keamanan KA */
        lv_obj_set_style_bg_color(s_belajar.illus_box, dark ? lv_color_hex(0x132620) : lv_color_hex(0xF0FDF4), 0);
        lv_obj_set_style_border_color(s_belajar.illus_box, dark ? lv_color_hex(0x28634E) : lv_color_hex(0xBBF7D0), 0);
        caption = "Etika & Aman";

        lv_obj_t *sh = lv_obj_create(s_belajar.illus_box);
        lv_obj_remove_style_all(sh);
        lv_obj_set_size(sh, 54, 54);
        lv_obj_align(sh, LV_ALIGN_TOP_MID, 0, 12);
        lv_obj_set_style_bg_color(sh, C_MINT, 0);
        lv_obj_set_style_bg_opa(sh, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(sh, LV_RADIUS_CIRCLE, 0);
        lv_obj_t *lsh = label_create(sh, LV_SYMBOL_OK, FONT_20, C_PURE_WHITE);
        lv_obj_center(lsh);

        lv_obj_t *tg = label_create(s_belajar.illus_box, "Kritis & Etis", &lv_font_montserrat_12,
                                    dark ? lv_color_hex(0x6EE7B7) : lv_color_hex(0x047857));
        lv_obj_align(tg, LV_ALIGN_TOP_MID, 0, 72);
    } else {
        /* Mini Dark Code Editor Card */
        lv_obj_set_style_bg_color(s_belajar.illus_box, lv_color_hex(0x141824), 0);
        lv_obj_set_style_border_color(s_belajar.illus_box, lv_color_hex(0x2A3248), 0);
        caption = "Kode Python";

        lv_color_t dots[3] = {lv_color_hex(0xFF5F56), lv_color_hex(0xFFBD2E), lv_color_hex(0x27C93F)};
        for (int i = 0; i < 3; ++i) {
            lv_obj_t *d = lv_obj_create(s_belajar.illus_box);
            lv_obj_remove_style_all(d);
            lv_obj_set_size(d, 7, 7);
            lv_obj_set_pos(d, 10 + i * 11, 10);
            lv_obj_set_style_bg_color(d, dots[i], 0);
            lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
        }
        lv_obj_t *code_l = label_create(s_belajar.illus_box,
            "x = 10\nif x > 5:\n  print(x)", &lv_font_montserrat_12, lv_color_hex(0x4EE8BE));
        lv_obj_set_pos(code_l, 12, 28);
        lv_obj_set_style_text_line_space(code_l, 3, 0);
    }

    /* Bottom textbook caption pill */
    lv_obj_t *cap = lv_obj_create(s_belajar.illus_box);
    lv_obj_remove_style_all(cap);
    lv_obj_set_size(cap, 118, 20);
    lv_obj_align(cap, LV_ALIGN_BOTTOM_MID, 0, -6);
    lv_obj_set_style_bg_color(cap, kind == 5 ? lv_color_hex(0x22293D) : (dark ? lv_color_hex(0x2C2C34) : C_PURE_WHITE), 0);
    lv_obj_set_style_bg_opa(cap, LV_OPA_90, 0);
    lv_obj_set_style_radius(cap, 10, 0);
    lv_obj_t *cl = label_create(cap, caption, &lv_font_montserrat_12,
                                kind == 5 ? lv_color_hex(0x93C5FD) : (dark ? C_PURE_WHITE : C_TEXT));
    lv_obj_center(cl);
}

size_t ui_belajar_page_length(const char *text) {
    lv_text_attributes_t attrs;
    lv_text_attributes_init(&attrs);
    attrs.max_width = READER_TEXT_WIDTH;
    attrs.line_space = READER_LINE_SPACE;
    int lines = (READER_TEXT_HEIGHT + READER_LINE_SPACE) /
                (lv_font_get_line_height(READER_FONT) + READER_LINE_SPACE);
    size_t length = 0;
    for (int line = 0; line < lines && text[length]; ++line) {
        length += lv_text_get_next_line(text + length, LV_TEXT_LEN_MAX, READER_FONT, NULL, &attrs);
    }
    return length;
}

void ui_belajar_set_source(const char *source_label) {
    lv_label_set_text(s_belajar.source, source_label ? source_label : "");
}

void ui_belajar_set_content(const char *title, const char *summary, size_t length,
                            int page, int total_pages) {
    char page_text[32];
    if (page < 1) page = 1;
    if (total_pages < 1) total_pages = 1;
    if (page > total_pages) page = total_pages;

    if (s_belajar.view != BELAJAR_VIEW_READER) s_belajar.action_focus = -1;
    s_belajar.view = BELAJAR_VIEW_READER;
    lv_obj_add_flag(s_belajar.catalog, LV_OBJ_FLAG_HIDDEN);
    if (s_belajar.video_view) lv_obj_add_flag(s_belajar.video_view, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);

    lv_label_set_text(s_belajar.title, title ? title : "Materi KKA");
    while (summary && length > 0 && (summary[length - 1] == '\n' || summary[length - 1] == '\r')) length--;
    if (summary && (length > 0 || summary[0])) {
        lv_label_set_text_fmt(s_belajar.summary, "%.*s", (int)length, summary);
    } else {
        lv_label_set_text(s_belajar.summary, "Konten materi belum tersedia.");
    }
    belajar_render_illustration(title, lv_label_get_text(s_belajar.summary));
    snprintf(page_text, sizeof(page_text), "Halaman %d/%d", page, total_pages);
    lv_label_set_text(s_belajar.page, page_text);
    lv_bar_set_value(s_belajar.progress, (page * 100) / total_pages, LV_ANIM_ON);

    if (page == total_pages) {
        bool done = s_belajar.completed[s_belajar.selected];
        lv_label_set_text(s_belajar.done_lbl, done ? "Selesai" : "+25 XP");
        lv_obj_clear_flag(s_belajar.actions[READER_DONE], LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_belajar.actions[READER_DONE], LV_OBJ_FLAG_HIDDEN);
    }
    belajar_update_actions();
}

void ui_belajar_set_illustration_rgb565(const uint8_t *rgb565, uint16_t width, uint16_t height) {
    if (!s_belajar.illus_box || !rgb565 || width == 0 || height == 0) return;
    lv_obj_clean(s_belajar.illus_box);
    lv_obj_set_style_bg_color(s_belajar.illus_box, C_PURE_WHITE, 0);
    lv_obj_set_style_clip_corner(s_belajar.illus_box, true, 0);
    s_belajar.illus_img = lv_image_create(s_belajar.illus_box);
    lv_obj_center(s_belajar.illus_img);

    s_belajar.illus_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_belajar.illus_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    s_belajar.illus_dsc.header.flags = 0;
    s_belajar.illus_dsc.header.w = width;
    s_belajar.illus_dsc.header.h = height;
    s_belajar.illus_dsc.header.stride = (uint32_t)width * 2U;
    s_belajar.illus_dsc.data_size = (uint32_t)width * (uint32_t)height * 2U;
    s_belajar.illus_dsc.data = rgb565;
    lv_image_set_src(s_belajar.illus_img, &s_belajar.illus_dsc);
    lv_obj_invalidate(s_belajar.illus_img);

    /* Subtle zoom hint badge on bottom-right of thumbnail */
    lv_obj_t *zb = lv_obj_create(s_belajar.illus_box);
    lv_obj_remove_style_all(zb);
    lv_obj_set_size(zb, 24, 20);
    lv_obj_align(zb, LV_ALIGN_BOTTOM_RIGHT, -4, -4);
    lv_obj_set_style_bg_color(zb, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(zb, LV_OPA_60, 0);
    lv_obj_set_style_radius(zb, 6, 0);
    lv_obj_clear_flag(zb, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *zl = label_create(zb, LV_SYMBOL_EYE_OPEN, &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(zl);
}

void ui_belajar_zoom_show_rgb565(const uint8_t *rgb565, uint16_t width, uint16_t height) {
    if (!s_belajar.zoom_overlay || !s_belajar.zoom_img || !rgb565 || width == 0 || height == 0) return;
    s_belajar.zoom_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_belajar.zoom_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    s_belajar.zoom_dsc.header.flags = 0;
    s_belajar.zoom_dsc.header.w = width;
    s_belajar.zoom_dsc.header.h = height;
    s_belajar.zoom_dsc.header.stride = (uint32_t)width * 2U;
    s_belajar.zoom_dsc.data_size = (uint32_t)width * (uint32_t)height * 2U;
    s_belajar.zoom_dsc.data = rgb565;
    lv_image_set_src(s_belajar.zoom_img, &s_belajar.zoom_dsc);
    if (s_belajar.zoom_status) lv_obj_add_flag(s_belajar.zoom_status, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(s_belajar.zoom_img);
}

void ui_belajar_video_set_info(const char *chapter, const char *video_title,
                               const char *status_text, int index, int total) {
    if (!s_belajar.video_view) return;
    char head[128];
    if (chapter && chapter[0] && video_title && video_title[0]) {
        snprintf(head, sizeof(head), "%s  |  %s", chapter, video_title);
    } else {
        snprintf(head, sizeof(head), "%s", (video_title && video_title[0]) ? video_title : "Video Materi");
    }
    lv_label_set_text(s_belajar.video_title, head);
    if (status_text && status_text[0]) {
        lv_label_set_text(s_belajar.video_status, status_text);
        lv_obj_clear_flag(s_belajar.video_status, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_belajar.video_idx_lbl) {
        char idx_buf[32];
        snprintf(idx_buf, sizeof(idx_buf), "00:00  %d/%d",
                 index > 0 ? index : 1, total > 0 ? total : 1);
        lv_label_set_text(s_belajar.video_idx_lbl, idx_buf);
    }
    if (s_belajar.video_play_lbl) {
        lv_label_set_text(s_belajar.video_play_lbl, LV_SYMBOL_PAUSE);
    }
}

void ui_belajar_video_set_playback(bool paused, int pos_sec, int index, int total) {
    if (!s_belajar.video_view) return;
    if (pos_sec < 0) pos_sec = 0;
    if (s_belajar.video_play_lbl) {
        lv_label_set_text(s_belajar.video_play_lbl, paused ? LV_SYMBOL_PLAY : LV_SYMBOL_PAUSE);
    }
    if (s_belajar.video_idx_lbl) {
        char buf[48];
        int mm = pos_sec / 60;
        int ss = pos_sec % 60;
        snprintf(buf, sizeof(buf), "%02d:%02d  %d/%d",
                 mm, ss, index > 0 ? index : 1, total > 0 ? total : 1);
        lv_label_set_text(s_belajar.video_idx_lbl, buf);
    }
}

void ui_belajar_video_update_frame(const uint8_t *rgb565, uint16_t width, uint16_t height) {
    if (!s_belajar.video_img || !rgb565 || width == 0 || height == 0) return;
    s_belajar.video_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    s_belajar.video_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    s_belajar.video_dsc.header.flags = 0;
    s_belajar.video_dsc.header.w = width;
    s_belajar.video_dsc.header.h = height;
    s_belajar.video_dsc.header.stride = (uint32_t)width * 2U;
    s_belajar.video_dsc.data_size = (uint32_t)width * (uint32_t)height * 2U;
    s_belajar.video_dsc.data = rgb565;
    lv_image_set_src(s_belajar.video_img, &s_belajar.video_dsc);
    if (s_belajar.video_status) lv_obj_add_flag(s_belajar.video_status, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(s_belajar.video_img);
}

void ui_belajar_video_close(void) {
    if (!s_belajar.video_view) return;
    lv_obj_add_flag(s_belajar.video_view, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);
    s_belajar.view = BELAJAR_VIEW_READER;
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
    char option_text[128];
    char q_buf[220];
    char o_buf[112];

    snprintf(counter, sizeof(counter), "Soal %d/%d", question_index, total_questions);
    lv_label_set_text(s_latihan.counter, counter);

    clip_text(q_buf, sizeof(q_buf), question ? question : "Pertanyaan belum tersedia.", 200);
    lv_label_set_text(s_latihan.question, q_buf);
    s_latihan.option_count = 0;
    for (int i = 0; i < 4; ++i) {
        const bool available = options && options[i] && options[i][0];
        if (available) s_latihan.option_count++;
        if (available) lv_obj_remove_flag(s_latihan.options[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_latihan.options[i], LV_OBJ_FLAG_HIDDEN);
        clip_text(o_buf, sizeof(o_buf), available ? options[i] : "-", 96);
        snprintf(option_text, sizeof(option_text), "%s. %s", prefix[i], o_buf);
        lv_label_set_text(s_latihan.option_labels[i], option_text);
    }
    s_latihan.focus = 0;
    update_latihan_focus();
    lv_obj_add_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);
}

void ui_latihan_set_blitz_hud(bool active, int sec_left, int combo, int score, int highscore) {
    s_latihan.blitz_active = active;
    if (s_latihan.blitz_btn && s_latihan.blitz_lbl) {
        if (active) {
            lv_obj_set_style_bg_color(s_latihan.blitz_btn, lv_color_hex(0xFF3B30), 0);
            lv_label_set_text(s_latihan.blitz_lbl, LV_SYMBOL_STOP " Stop");
        } else {
            lv_obj_set_style_bg_color(s_latihan.blitz_btn, lv_color_hex(0xFF9500), 0);
            lv_label_set_text(s_latihan.blitz_lbl, LV_SYMBOL_CHARGE " Blitz 60s");
        }
    }
    if (active && s_latihan.counter) {
        char buf[40];
        if (combo >= 2) {
            snprintf(buf, sizeof(buf), "%ds | x%d | %d", sec_left, combo, score);
        } else {
            snprintf(buf, sizeof(buf), "%ds | Skor %d", sec_left, score);
        }
        lv_label_set_text(s_latihan.counter, buf);
        lv_obj_set_style_text_color(s_latihan.counter,
                                    sec_left <= 10 ? lv_color_hex(0xFF3B30) : lv_color_hex(0xFF9500), 0);
    } else if (!active && s_latihan.counter) {
        lv_obj_set_style_text_color(s_latihan.counter, C_BLUE_SOFT, 0);
        if (highscore > 0) {
            char hs[32];
            snprintf(hs, sizeof(hs), "Best: %d", highscore);
            lv_label_set_text(s_latihan.counter, hs);
        }
    }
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
    char counter[32], answer_text[220];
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

/* Append an iMessage-style chat bubble (right=user iOS Blue, left=NARA adaptive card). */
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
    if (is_user) {
        lv_obj_set_style_bg_color(bubble, C_BLUE, 0);
        lv_obj_set_style_bg_opa(bubble, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(bubble, 0, 0);
    } else {
        lv_obj_add_style(bubble, &s_style_surface, 0);
    }
    lv_obj_set_style_radius(bubble, 16, 0);
    lv_obj_set_style_pad_hor(bubble, 12, 0);
    lv_obj_set_style_pad_ver(bubble, 7, 0);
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

static void island_clock_update(void);

void ui_profile_set_stats(const char *level, int xp, int streak_days) {
    const char *lvl = (level && level[0]) ? level : s_user_level;
    snprintf(s_user_level, sizeof(s_user_level), "%s", lvl);
    snprintf(s_home.class_level, sizeof(s_home.class_level), "%.15s", lvl);
    island_clock_update();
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
        snprintf(s_home.class_level, sizeof(s_home.class_level), "%.15s", lvl);
        island_clock_update();
    }
}

void ui_island_toast(const char *msg) {
    if (msg && msg[0]) island_show_toast(msg, C_MINT);
}

void ui_profile_unlock_badge(int badge_idx, const char *toast_msg) {
    if (badge_idx < 0 || badge_idx >= 4) return;
    static const lv_color_t b_bg[4] = {
        LV_COLOR_MAKE(0xFF, 0x95, 0x00), /* First Code: Orange */
        LV_COLOR_MAKE(0x34, 0xC7, 0x59), /* Quiz Hero: Mint */
        LV_COLOR_MAKE(0x00, 0x7A, 0xFF), /* Voice Pro: Blue */
        LV_COLOR_MAKE(0xAF, 0x52, 0xDE), /* KKA Master / 7D: Purple */
    };
    lv_obj_t *b = s_profile.badges[badge_idx];
    if (b) {
        lv_obj_set_style_bg_color(b, b_bg[badge_idx], 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        uint32_t cnt = lv_obj_get_child_count(b);
        for (uint32_t i = 0; i < cnt; ++i) {
            lv_obj_t *ch = lv_obj_get_child(b, (int32_t)i);
            lv_obj_set_style_text_color(ch, C_PURE_WHITE, 0);
            if (i == 1) lv_label_set_text(ch, "Aktif");
        }
    }
    if (toast_msg && toast_msg[0]) {
        island_show_toast(toast_msg, b_bg[badge_idx]);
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

/* Define the Apple iOS 18/26 Liquid Glass design system (480x320, Dual Light/Dark). */
static void create_styles(void) {
    if (s_styles_ready) return;

    static const lv_style_prop_t focus_props[] = {
        LV_STYLE_OUTLINE_WIDTH, LV_STYLE_OUTLINE_OPA,
        LV_STYLE_TRANSFORM_WIDTH, LV_STYLE_TRANSFORM_HEIGHT,
        LV_STYLE_PROP_INV
    };
    static lv_style_transition_dsc_t focus_trans;
    lv_style_transition_dsc_init(&focus_trans, focus_props, lv_anim_path_ease_out, 140, 0, NULL);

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
    lv_style_set_border_width(&s_style_card, 1);
    lv_style_set_radius(&s_style_card, UI_CARD_RADIUS);
    lv_style_set_shadow_color(&s_style_card, lv_color_hex(0x0F172A));
    lv_style_set_shadow_opa(&s_style_card, LV_OPA_10);
    lv_style_set_shadow_width(&s_style_card, 14);
    lv_style_set_shadow_spread(&s_style_card, 0);
    lv_style_set_shadow_offset_y(&s_style_card, 4);
    lv_style_set_pad_all(&s_style_card, 12);

    lv_style_init(&s_style_surface);
    lv_style_set_bg_color(&s_style_surface, C_CREAM_SOFT);
    lv_style_set_bg_opa(&s_style_surface, LV_OPA_COVER);
    lv_style_set_border_color(&s_style_surface, C_LINE);
    lv_style_set_border_width(&s_style_surface, 1);
    lv_style_set_radius(&s_style_surface, 14);

    lv_style_init(&s_style_dock);
    lv_style_set_bg_color(&s_style_dock, C_WHITE);
    lv_style_set_bg_opa(&s_style_dock, LV_OPA_90);
    lv_style_set_border_color(&s_style_dock, C_PURE_WHITE);
    lv_style_set_border_opa(&s_style_dock, LV_OPA_80);
    lv_style_set_border_width(&s_style_dock, 1);
    lv_style_set_radius(&s_style_dock, 28);
    lv_style_set_shadow_color(&s_style_dock, lv_color_hex(0x0F172A));
    lv_style_set_shadow_opa(&s_style_dock, LV_OPA_10);
    lv_style_set_shadow_width(&s_style_dock, 16);
    lv_style_set_shadow_offset_y(&s_style_dock, 4);

    lv_style_init(&s_style_text);
    lv_style_set_text_color(&s_style_text, C_TEXT);

    lv_style_init(&s_style_muted);
    lv_style_set_text_color(&s_style_muted, C_MUTED);

    lv_style_init(&s_style_focus);
    lv_style_set_outline_color(&s_style_focus, C_BLUE);
    lv_style_set_outline_width(&s_style_focus, 2);
    lv_style_set_outline_pad(&s_style_focus, 2);
    lv_style_set_outline_opa(&s_style_focus, LV_OPA_COVER);
    lv_style_set_transform_width(&s_style_focus, 1);
    lv_style_set_transform_height(&s_style_focus, 1);
    lv_style_set_transition(&s_style_focus, &focus_trans);

    lv_style_init(&s_style_header);
    lv_style_set_bg_opa(&s_style_header, LV_OPA_TRANSP);
    lv_style_set_border_width(&s_style_header, 0);
    lv_style_set_pad_all(&s_style_header, 0);
    s_styles_ready = true;
}

/* Subtle iOS Liquid Glass top specular edge highlight. */
static void add_gloss_shine(lv_obj_t *btn, int width, int radius) {
    (void)btn; (void)width; (void)radius;
}

/* Style an object as a refined iOS gradient squircle/pill button. */
static void style_glossy_3d_btn(lv_obj_t *btn, lv_color_t top_col, lv_color_t bot_col,
                                lv_color_t shadow, int radius, int shine_w) {
    (void)shine_w;
    lv_obj_set_style_bg_color(btn, top_col, 0);
    lv_obj_set_style_bg_grad_color(btn, bot_col, 0);
    lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, C_PURE_WHITE, 0);
    lv_obj_set_style_border_opa(btn, LV_OPA_30, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, radius, 0);
    lv_obj_set_style_shadow_color(btn, shadow, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_20, 0);
    lv_obj_set_style_shadow_width(btn, 12, 0);
    lv_obj_set_style_shadow_spread(btn, 0, 0);
    lv_obj_set_style_shadow_offset_y(btn, 4, 0);
    lv_obj_set_style_pad_all(btn, 8, 0);
}

/* Style an object as a clean iOS flat pill/row button. */
static void style_chunky_btn(lv_obj_t *btn, lv_color_t bg, lv_color_t shadow, int radius) {
    if (lv_color_eq(bg, C_CREAM_SOFT)) {
        lv_obj_add_style(btn, &s_style_surface, 0);
        lv_obj_set_style_radius(btn, radius, 0);
        lv_obj_set_style_pad_all(btn, 8, 0);
        return;
    }
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_radius(btn, radius, 0);
    lv_obj_set_style_shadow_color(btn, shadow, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_20, 0);
    lv_obj_set_style_shadow_width(btn, 10, 0);
    lv_obj_set_style_shadow_spread(btn, 0, 0);
    lv_obj_set_style_shadow_offset_y(btn, 3, 0);
    lv_obj_set_style_pad_all(btn, 8, 0);
}

static void anim_w_cb(void *var, int32_t v) { lv_obj_set_width((lv_obj_t *)var, v); }
static void anim_h_cb(void *var, int32_t v) { lv_obj_set_height((lv_obj_t *)var, v); }
static void anim_y_direct_cb(void *var, int32_t v) { lv_obj_set_y((lv_obj_t *)var, v); }
static void anim_opa_direct_cb(void *var, int32_t v) { lv_obj_set_style_opa((lv_obj_t *)var, (lv_opa_t)v, 0); }

static const char *s_music_tracks[3] = {
    "Lo-Fi Study Beats",
    "Hujan Tenang (Ambient)",
    "Piano Fokus Klasik"
};

static void island_toast_done_cb(lv_timer_t *timer) {
    (void)timer;
    s_home.island_toast_timer = NULL;
    s_home.island_toasting = false;
    if (!s_home.island_expanded && s_home.island) {
        lv_anim_t aw;
        lv_anim_init(&aw);
        lv_anim_set_var(&aw, s_home.island);
        lv_anim_set_exec_cb(&aw, anim_w_cb);
        lv_anim_set_values(&aw, lv_obj_get_width(s_home.island), 186);
        lv_anim_set_duration(&aw, 260);
        lv_anim_set_path_cb(&aw, lv_anim_path_overshoot);
        lv_anim_start(&aw);
        island_clock_update();
    }
}

/* Live Activity Auto-Toast: briefly widens Dynamic Island with crisp status message! */
static void island_show_toast(const char *msg, lv_color_t accent) {
    if (!s_home.island || !s_home.hud_label || !msg) return;
    if (s_home.island_expanded) {
        if (s_home.island_detail) lv_label_set_text(s_home.island_detail, msg);
        return;
    }
    s_home.island_toasting = true;
    lv_label_set_text(s_home.hud_label, msg);
    lv_obj_set_style_text_color(s_home.hud_label, accent, 0);

    lv_anim_t aw;
    lv_anim_init(&aw);
    lv_anim_set_var(&aw, s_home.island);
    lv_anim_set_exec_cb(&aw, anim_w_cb);
    lv_anim_set_values(&aw, lv_obj_get_width(s_home.island), 276);
    lv_anim_set_duration(&aw, 260);
    lv_anim_set_path_cb(&aw, lv_anim_path_overshoot);
    lv_anim_start(&aw);

    if (s_home.island_toast_timer) lv_timer_delete(s_home.island_toast_timer);
    s_home.island_toast_timer = lv_timer_create(island_toast_done_cb, 2100, NULL);
    lv_timer_set_repeat_count(s_home.island_toast_timer, 1);
}

static void island_refresh_page(void) {
    if (!s_home.island_expanded) return;
    static const char *p_tags[3] = {"Hub  [↑]", "Musik [↑]", "Target [↑]"};
    if (s_home.island_page_lbl) {
        lv_label_set_text(s_home.island_page_lbl, p_tags[s_home.island_page % 3U]);
    }
    if (s_home.island_music_bar) {
        if (s_home.island_page == 1U) {
            lv_obj_clear_flag(s_home.island_music_bar, LV_OBJ_FLAG_HIDDEN);
            lv_bar_set_value(s_home.island_music_bar, s_home.music_prog, LV_ANIM_OFF);
        } else {
            lv_obj_add_flag(s_home.island_music_bar, LV_OBJ_FLAG_HIDDEN);
        }
    }

    if (s_home.island_page == 0U) {
        /* Page 0: Quick Study Hub + Misi Harian */
        if (s_home.island_detail) {
            lv_label_set_text(s_home.island_detail, "Misi: 2 Soal Coding (+50 XP)");
            lv_obj_set_style_text_color(s_home.island_detail, lv_color_hex(0x98989D), 0);
        }
        lv_label_set_text(s_home.island_btn_lbls[0], "Flashcard");
        lv_label_set_text(s_home.island_btn_lbls[1], "Tanya AI");
        lv_label_set_text(s_home.island_btn_lbls[2], s_home.pomo_running ? "Stop Fokus" : "Fokus 25m");
        lv_obj_set_style_bg_color(s_home.island_btns[0], lv_color_hex(0x2C2C2E), 0);
        lv_obj_set_style_bg_color(s_home.island_btns[1], C_PINK, 0);
        lv_obj_set_style_bg_color(s_home.island_btns[2], s_home.pomo_running ? C_YELLOW : C_BLUE, 0);
    } else if (s_home.island_page == 1U) {
        /* Page 1: Study Beats / Ambient Player */
        if (s_home.island_detail) {
            char mb[64];
            snprintf(mb, sizeof(mb), "%s  %s",
                     s_home.music_playing ? LV_SYMBOL_AUDIO : LV_SYMBOL_PAUSE,
                     s_music_tracks[s_home.music_track % 3U]);
            lv_label_set_text(s_home.island_detail, mb);
            lv_obj_set_style_text_color(s_home.island_detail, s_home.music_playing ? C_MINT : lv_color_hex(0x98989D), 0);
        }
        lv_label_set_text(s_home.island_btn_lbls[0], LV_SYMBOL_PREV " Prev");
        lv_label_set_text(s_home.island_btn_lbls[1], s_home.music_playing ? (LV_SYMBOL_PAUSE " Pause") : (LV_SYMBOL_PLAY " Putar"));
        lv_label_set_text(s_home.island_btn_lbls[2], "Next " LV_SYMBOL_NEXT);
        lv_obj_set_style_bg_color(s_home.island_btns[0], lv_color_hex(0x2C2C2E), 0);
        lv_obj_set_style_bg_color(s_home.island_btns[1], s_home.music_playing ? C_MINT : C_BLUE, 0);
        lv_obj_set_style_bg_color(s_home.island_btns[2], lv_color_hex(0x2C2C2E), 0);
    } else {
        /* Page 2: Daily Rings Summary */
        if (s_home.island_detail) {
            lv_label_set_text(s_home.island_detail, "Belajar 75%  •  Kuis 82%  •  Coding 65%");
            lv_obj_set_style_text_color(s_home.island_detail, lv_color_hex(0xE5E5EA), 0);
        }
        lv_label_set_text(s_home.island_btn_lbls[0], "Lanjut Belajar");
        lv_label_set_text(s_home.island_btn_lbls[1], "Buka Profil");
        lv_label_set_text(s_home.island_btn_lbls[2], "StandBy");
        lv_obj_set_style_bg_color(s_home.island_btns[0], C_BLUE, 0);
        lv_obj_set_style_bg_color(s_home.island_btns[1], lv_color_hex(0xAF52DE), 0);
        lv_obj_set_style_bg_color(s_home.island_btns[2], lv_color_hex(0x2C2C2E), 0);
    }
}

static void update_island_focus(void) {
    for (int i = 0; i < 3; ++i) {
        if (s_home.island_btns[i]) {
            set_focus(s_home.island_btns[i], s_home.island_expanded && (i == s_home.island_focus));
        }
    }
}

/* Interactive iPhone Dynamic Island spring expand/collapse (3 Live Activity Pages). */
static void toggle_dynamic_island(void) {
    if (!s_home.island) return;
    s_home.island_toasting = false;
    if (s_home.island_toast_timer) {
        lv_timer_delete(s_home.island_toast_timer);
        s_home.island_toast_timer = NULL;
    }
    s_home.island_expanded = !s_home.island_expanded;
    bool exp = s_home.island_expanded;

    lv_anim_t aw;
    lv_anim_init(&aw);
    lv_anim_set_var(&aw, s_home.island);
    lv_anim_set_exec_cb(&aw, anim_w_cb);
    lv_anim_set_values(&aw, lv_obj_get_width(s_home.island), exp ? 376 : 186);
    lv_anim_set_duration(&aw, 320);
    lv_anim_set_path_cb(&aw, lv_anim_path_overshoot);
    lv_anim_start(&aw);

    lv_anim_t ah;
    lv_anim_init(&ah);
    lv_anim_set_var(&ah, s_home.island);
    lv_anim_set_exec_cb(&ah, anim_h_cb);
    lv_anim_set_values(&ah, lv_obj_get_height(s_home.island), exp ? 116 : 28);
    lv_anim_set_duration(&ah, 300);
    lv_anim_set_path_cb(&ah, lv_anim_path_overshoot);
    lv_anim_start(&ah);

    lv_obj_set_style_radius(s_home.island, exp ? 26 : 14, 0);
    if (s_home.hud_label) {
        lv_obj_set_style_text_font(s_home.hud_label, exp ? FONT_20 : LV_FONT_DEFAULT, 0);
        lv_obj_align(s_home.hud_label, LV_ALIGN_TOP_MID, 0, exp ? 8 : 6);
    }
    if (s_home.island_page_pill) {
        if (exp) lv_obj_clear_flag(s_home.island_page_pill, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_home.island_page_pill, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_home.island_detail) {
        if (exp) lv_obj_clear_flag(s_home.island_detail, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_home.island_detail, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_home.island_actions) {
        if (exp) lv_obj_clear_flag(s_home.island_actions, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_home.island_actions, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_home.island_music_bar && !exp) {
        lv_obj_add_flag(s_home.island_music_bar, LV_OBJ_FLAG_HIDDEN);
    }
    if (exp) {
        for (int i = 0; i < 6; ++i) set_focus(s_home.cards[i], false);
        island_refresh_page();
        update_island_focus();
    } else {
        update_island_focus();
        update_home_focus();
    }
    island_clock_update();
    lv_obj_move_foreground(s_home.island);
}

static void island_clock_update(void) {
    if (!s_home.hud_label) return;
    static const char *days[7] = {"Min", "Sen", "Sel", "Rab", "Kam", "Jum", "Sab"};
    static const char *months[12] = {"Jan", "Feb", "Mar", "Apr", "Mei", "Jun",
                                     "Jul", "Agu", "Sep", "Okt", "Nov", "Des"};
    const char *lvl = s_home.class_level[0] ? s_home.class_level : "SMA-10";

    if (s_home.pomo_running) {
        if (s_home.pomo_sec > 0) s_home.pomo_sec--;
        if (s_home.pomo_sec == 0) {
            s_home.pomo_running = false;
            island_show_toast("Fokus 25m Selesai!", C_MINT);
            ui_companion_show_speak("SESI FOKUS SELESAI!", "Hebat! Kamu menyelesaikan 25 menit fokus belajar. Waktunya istirahat 5 menit.");
        }
    }

    if (s_home.music_playing) {
        s_home.music_prog = (uint8_t)((s_home.music_prog + 2U) % 100U);
        if (s_home.island_expanded && s_home.island_page == 1U && s_home.island_music_bar) {
            lv_bar_set_value(s_home.island_music_bar, s_home.music_prog, LV_ANIM_OFF);
        }
    }

    time_t now = time(NULL);
    struct tm tm_buf;
    struct tm *t = localtime_r(&now, &tm_buf);

    if (!s_home.island_toasting) {
        if (s_home.pomo_running) {
            char pbuf[24];
            snprintf(pbuf, sizeof(pbuf), "%02u:%02u", (unsigned)(s_home.pomo_sec / 60U), (unsigned)(s_home.pomo_sec % 60U));
            lv_label_set_text(s_home.hud_label, pbuf);
            lv_obj_set_style_text_color(s_home.hud_label, C_YELLOW, 0);
        } else {
            lv_obj_set_style_text_color(s_home.hud_label, C_PURE_WHITE, 0);
            if (t && t->tm_year >= 120) {
                char hm[16];
                if (s_home.island_expanded) {
                    snprintf(hm, sizeof(hm), "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec);
                } else {
                    snprintf(hm, sizeof(hm), "%02d:%02d", t->tm_hour, t->tm_min);
                }
                lv_label_set_text(s_home.hud_label, hm);
            } else {
                lv_label_set_text(s_home.hud_label, lvl);
            }
        }
    }

    if (s_home.standby_time && t && t->tm_year >= 120) {
        char st[16], ss[8], sd[48];
        snprintf(st, sizeof(st), "%02d:%02d", t->tm_hour, t->tm_min);
        lv_label_set_text(s_home.standby_time, st);
        if (s_home.standby_sec) {
            snprintf(ss, sizeof(ss), ":%02d", t->tm_sec);
            lv_label_set_text(s_home.standby_sec, ss);
        }
        if (s_home.standby_date) {
            snprintf(sd, sizeof(sd), "%s, %d %s",
                     days[t->tm_wday % 7], t->tm_mday, months[t->tm_mon % 12]);
            lv_label_set_text(s_home.standby_date, sd);
        }
    }
}

static void island_clock_timer_cb(lv_timer_t *timer) {
    (void)timer;
    island_clock_update();
}

static void island_click_cb(lv_event_t *e) {
    (void)e;
    toggle_dynamic_island();
}

static void island_page_click_cb(lv_event_t *e) {
    (void)e;
    s_home.island_page = (s_home.island_page + 1U) % 3U;
    s_home.island_focus = 0;
    island_refresh_page();
    update_island_focus();
}

static void island_activate_action(uint8_t idx) {
    if (s_home.island_page == 0U) {
        /* Page 0: Flashcard | Tanya AI | Fokus 25m */
        if (idx == 0U) {
            if (s_home.island_expanded) toggle_dynamic_island();
            flashcard_open(true);
        } else if (idx == 1U) {
            if (s_home.island_expanded) toggle_dynamic_island();
            if (on_mode_selected(UI_MODE_VOICE)) ui_show_screen(UI_SCREEN_VOICE);
        } else if (idx == 2U) {
            if (s_home.pomo_running) {
                s_home.pomo_running = false;
                s_home.pomo_sec = 0;
                if (s_home.island_expanded) toggle_dynamic_island();
                island_show_toast("Fokus Dihentikan", C_MUTED);
            } else {
                s_home.pomo_sec = 25U * 60U;
                s_home.pomo_running = true;
                if (s_home.island_expanded) toggle_dynamic_island();
                island_show_toast("Fokus 25m Aktif!", C_YELLOW);
            }
            cc_refresh();
        }
    } else if (s_home.island_page == 1U) {
        /* Page 1: Prev | Play/Pause | Next */
        if (idx == 0U) {
            s_home.music_track = (s_home.music_track + 2U) % 3U;
            s_home.music_prog = 0;
            s_home.music_playing = true;
        } else if (idx == 1U) {
            s_home.music_playing = !s_home.music_playing;
        } else if (idx == 2U) {
            s_home.music_track = (s_home.music_track + 1U) % 3U;
            s_home.music_prog = 0;
            s_home.music_playing = true;
        }
        on_music_control(s_home.music_playing, (int)s_home.music_track);
        island_refresh_page();
    } else {
        /* Page 2: Lanjut Belajar | Buka Profil | StandBy */
        if (s_home.island_expanded) toggle_dynamic_island();
        if (idx == 0U) {
            if (on_mode_selected(UI_MODE_BELAJAR)) ui_show_screen(UI_SCREEN_BELAJAR);
        } else if (idx == 1U) {
            ui_show_screen(UI_SCREEN_PROFILE);
        } else if (idx == 2U) {
            standby_open(true);
        }
    }
}

static void island_btn_click_cb(lv_event_t *e) {
    uint8_t idx = (uint8_t)(intptr_t)lv_event_get_user_data(e);
    s_home.island_focus = idx;
    update_island_focus();
    island_activate_action(idx);
}

/* iPhone unlock-style staggered spring entrance animation for Home Screen. */
static void play_home_entrance_anim(void) {
    if (!s_home.screen) return;

    /* Reset expanded island on re-entry */
    if (s_home.island_expanded) {
        s_home.island_expanded = false;
        if (s_home.hud_label) {
            lv_obj_set_style_text_font(s_home.hud_label, LV_FONT_DEFAULT, 0);
            lv_obj_align(s_home.hud_label, LV_ALIGN_TOP_MID, 0, 6);
        }
        if (s_home.island_detail) lv_obj_add_flag(s_home.island_detail, LV_OBJ_FLAG_HIDDEN);
        if (s_home.island_actions) lv_obj_add_flag(s_home.island_actions, LV_OBJ_FLAG_HIDDEN);
        update_island_focus();
        island_clock_update();
    }
    if (s_home.island) {
        lv_obj_set_height(s_home.island, 28);
        lv_obj_set_style_radius(s_home.island, 14, 0);
        lv_anim_t ai;
        lv_anim_init(&ai);
        lv_anim_set_var(&ai, s_home.island);
        lv_anim_set_exec_cb(&ai, anim_w_cb);
        lv_anim_set_values(&ai, 94, 186);
        lv_anim_set_duration(&ai, 360);
        lv_anim_set_path_cb(&ai, lv_anim_path_overshoot);
        lv_anim_start(&ai);
    }

    for (int i = 0; i < 4; ++i) {
        if (!s_home.cards[i]) continue;
        int target_y = (i == s_home.focus) ? 52 : 58;
        lv_anim_t ay;
        lv_anim_init(&ay);
        lv_anim_set_var(&ay, s_home.cards[i]);
        lv_anim_set_exec_cb(&ay, anim_y_direct_cb);
        lv_anim_set_values(&ay, target_y + 28, target_y);
        lv_anim_set_duration(&ay, 340);
        lv_anim_set_delay(&ay, i * 45);
        lv_anim_set_path_cb(&ay, lv_anim_path_overshoot);
        lv_anim_start(&ay);

        lv_anim_t ao;
        lv_anim_init(&ao);
        lv_anim_set_var(&ao, s_home.cards[i]);
        lv_anim_set_exec_cb(&ao, anim_opa_direct_cb);
        lv_anim_set_values(&ao, LV_OPA_TRANSP, LV_OPA_COVER);
        lv_anim_set_duration(&ao, 240);
        lv_anim_set_delay(&ao, i * 45);
        lv_anim_set_path_cb(&ao, lv_anim_path_ease_out);
        lv_anim_start(&ao);
    }

    if (s_home.dock_tray) {
        lv_anim_t ad;
        lv_anim_init(&ad);
        lv_anim_set_var(&ad, s_home.dock_tray);
        lv_anim_set_exec_cb(&ad, anim_y_direct_cb);
        lv_anim_set_values(&ad, 286, 242);
        lv_anim_set_duration(&ad, 340);
        lv_anim_set_delay(&ad, 140);
        lv_anim_set_path_cb(&ad, lv_anim_path_overshoot);
        lv_anim_start(&ad);
    }
}

/* Global iOS Swipe Gesture Handler (Edge-back, Swipe-up Home, Belajar page swipe). */
static void screen_gesture_cb(lv_event_t *e) {
    (void)e;
    lv_indev_t *indev = lv_indev_active();
    if (!indev) return;
    lv_dir_t dir = lv_indev_get_gesture_dir(indev);

    if (s_active_screen == UI_SCREEN_SPLASH) {
        if (dir == LV_DIR_TOP || dir == LV_DIR_LEFT) {
            nara_ui_splash_exit_slide();
        }
        return;
    }

    if (s_active_screen == UI_SCREEN_BELAJAR && s_belajar.zoom_overlay &&
        !lv_obj_has_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (s_active_screen == UI_SCREEN_BELAJAR && s_belajar.view == BELAJAR_VIEW_VIDEO) {
        on_belajar_video_close();
        ui_belajar_video_close();
        return;
    }
    if (s_active_screen == UI_SCREEN_BELAJAR && s_belajar.view == BELAJAR_VIEW_READER) {
        if (dir == LV_DIR_LEFT) {
            ui_handle_key_right();
            return;
        }
        if (dir == LV_DIR_RIGHT) {
            ui_handle_key_left();
            return;
        }
    }

    if (dir == LV_DIR_BOTTOM && s_active_screen == UI_SCREEN_HOME && !s_home.spot_open) {
        cc_open(true);
        return;
    }
    if (dir == LV_DIR_TOP && s_active_screen == UI_SCREEN_HOME && s_home.cc_open) {
        cc_open(false);
        return;
    }
    if (dir == LV_DIR_RIGHT && s_active_screen != UI_SCREEN_HOME) {
        ui_handle_key_back();
    } else if (dir == LV_DIR_TOP && s_active_screen != UI_SCREEN_HOME) {
        ui_show_screen(UI_SCREEN_HOME);
    }
}

static void back_btn_click_cb(lv_event_t *e) {
    (void)e;
    ui_handle_key_back();
}

static void home_card_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 6) return;
    s_home.focus = (uint8_t)idx;
    update_home_focus();
    ui_handle_key_ok();
}

static void belajar_row_click_cb(lv_event_t *e) {
    int row = (int)(intptr_t)lv_event_get_user_data(e);
    int idx = s_belajar.first + row;
    if (idx >= 0 && idx < s_belajar.count) {
        s_belajar.selected = (uint8_t)idx;
        update_belajar_catalog();
        ui_handle_key_ok();
    }
}

static void belajar_prev_click_cb(lv_event_t *e) { (void)e; on_belajar_page(-1); }
static void belajar_next_click_cb(lv_event_t *e) { (void)e; on_belajar_page(1); }
static void belajar_bookmark(void);

static void belajar_update_actions(void) {
    bool menu_open = s_belajar.action_focus >= 0;
    lv_obj_set_hidden(s_belajar.reader_page, menu_open);
    lv_obj_set_hidden(s_belajar.action_menu, !menu_open);
    for (int i = 0; i < READER_ACTION_COUNT; ++i) {
        set_focus(s_belajar.actions[i], s_belajar.action_focus == i);
    }
    lv_label_set_text(s_belajar.controls, "D-pad: pilih     A: jalankan     B: kembali");
}

static void belajar_move_action(int column_delta, int row_delta) {
    if (s_belajar.action_focus < 0) return;
    int column = s_belajar.action_focus % 3 + column_delta;
    int row = s_belajar.action_focus / 3 + row_delta;
    if (column < 0 || column >= 3 || row < 0 || row >= 2) return;
    int next = row * 3 + column;
    if (lv_obj_has_flag(s_belajar.actions[next], LV_OBJ_FLAG_HIDDEN)) {
        if (row_delta == 0) return;
        next--;
    }
    s_belajar.action_focus = next;
    belajar_update_actions();
}

static void belajar_open_actions_cb(lv_event_t *e) {
    (void)e;
    s_belajar.action_focus = READER_READ;
    belajar_update_actions();
}

static void belajar_activate_action(reader_action_t action) {
    const char *title = lv_label_get_text(s_belajar.title);
    const char *text = lv_label_get_text(s_belajar.summary);
    switch (action) {
        case READER_READ:
            if (text[0]) on_belajar_speak(text);
            break;
        case READER_ASK:
            on_belajar_ask_ai(title, text);
            break;
        case READER_SAVE:
            belajar_bookmark();
            break;
        case READER_VIDEO:
            s_belajar.view = BELAJAR_VIEW_VIDEO;
            lv_obj_add_flag(s_belajar.reader, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(s_belajar.video_view, LV_OBJ_FLAG_HIDDEN);
            lv_obj_move_foreground(s_belajar.video_view);
            lv_obj_clear_flag(s_belajar.video_status, LV_OBJ_FLAG_HIDDEN);
            lv_label_set_text(s_belajar.video_status, "Mencari video materi...");
            lv_label_set_text(s_belajar.video_title, title);
            on_belajar_video_open(title, s_belajar.selected);
            break;
        case READER_IMAGE:
            lv_obj_clear_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN);
            lv_obj_move_foreground(s_belajar.zoom_overlay);
            lv_label_set_text(s_belajar.zoom_status, "Memperbesar gambar...");
            lv_obj_clear_flag(s_belajar.zoom_status, LV_OBJ_FLAG_HIDDEN);
            on_belajar_illus_zoom();
            break;
        case READER_DONE:
            if (!s_belajar.completed[s_belajar.selected]) on_belajar_complete(s_belajar.selected);
            break;
        default:
            break;
    }
}

static void belajar_action_click_cb(lv_event_t *e) {
    belajar_activate_action((reader_action_t)(intptr_t)lv_event_get_user_data(e));
}

static void belajar_zoom_close_cb(lv_event_t *e) {
    (void)e;
    lv_obj_add_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN);
}

static void latihan_blitz_click_cb(lv_event_t *e) {
    (void)e;
    on_latihan_blitz_toggle(!s_latihan.blitz_active);
}
static void belajar_video_prev_cb(lv_event_t *e) { (void)e; on_belajar_video_nav(-1); }
static void belajar_video_next_cb(lv_event_t *e) { (void)e; on_belajar_video_nav(1); }
static void belajar_video_rew_cb(lv_event_t *e) { (void)e; on_belajar_video_seek(-10); }
static void belajar_video_fwd_cb(lv_event_t *e) { (void)e; on_belajar_video_seek(10); }
static void belajar_video_pause_cb(lv_event_t *e) { (void)e; on_belajar_video_pause_toggle(); }
static void belajar_video_close_cb(lv_event_t *e) { (void)e; on_belajar_video_close(); ui_belajar_video_close(); }

static void latihan_opt_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 4) return;
    s_latihan.focus = (uint8_t)idx;
    update_latihan_focus();
    ui_handle_key_ok();
}

static void result_btn_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 3) return;
    s_result.focus = (uint8_t)idx;
    update_result_focus();
    ui_handle_key_ok();
}

static void voice_mode_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 3) return;
    s_voice.selected_mode = (uint8_t)idx;
    update_voice_focus();
}

static void voice_action_click_cb(lv_event_t *e) {
    (void)e;
    ui_handle_key_ok();
}

static void setting_tab_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 4) return;
    s_pairing.active_tab = (uint8_t)idx;
    s_pairing.in_panel = false;
    s_pairing.sub_focus = 0;
    update_setting_focus();
}

static void setting_conn_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    s_pairing.active_tab = 0;
    s_pairing.in_panel = true;
    s_pairing.sub_focus = (uint8_t)idx;
    update_setting_focus();
    ui_handle_key_ok();
}

static void setting_audio_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    s_pairing.active_tab = 1;
    s_pairing.in_panel = true;
    s_pairing.sub_focus = (uint8_t)idx;
    if (idx == 0) {
        s_pairing.volume = (s_pairing.volume >= 100) ? 20 : (uint8_t)(s_pairing.volume + 20);
        on_setting_volume_changed(s_pairing.volume);
        update_setting_focus();
    } else {
        update_setting_focus();
        ui_handle_key_ok();
    }
}

static void setting_theme_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= 3) return;
    s_pairing.active_tab = 2;
    s_pairing.in_panel = true;
    s_pairing.sub_focus = (uint8_t)idx;
    s_pairing.theme_idx = (uint8_t)idx;
    apply_pixel_theme(s_pairing.theme_idx);
    update_setting_focus();
}

static void update_profile_focus(void) {
    if (s_profile.avatar) set_focus(s_profile.avatar, s_profile.focus == 0U);
    if (s_profile.level_btn) set_focus(s_profile.level_btn, s_profile.focus == 1U);
    if (s_profile.rings_hit) set_focus(s_profile.rings_hit, s_profile.focus == 2U);
    for (int i = 0; i < 4; ++i) {
        if (s_profile.badges[i]) set_focus(s_profile.badges[i], s_profile.focus == (uint8_t)(3 + i));
    }
}

static void profile_activate(uint8_t idx) {
    if (idx == 0U) {
        /* Cycle Avatar Gradient Color */
        const lv_color_t av_top[5] = {
            lv_color_hex(0x32ADE6), lv_color_hex(0xAF52DE), lv_color_hex(0xFF6482),
            lv_color_hex(0x30D158), lv_color_hex(0xFFD60A)
        };
        const lv_color_t av_bot[5] = {
            C_BLUE, C_PURPLE, C_PINK, C_MINT_DARK, C_YELLOW
        };
        s_profile.avatar_col = (uint8_t)((s_profile.avatar_col + 1U) % 5U);
        if (s_profile.avatar) {
            lv_obj_set_style_bg_color(s_profile.avatar, av_top[s_profile.avatar_col], 0);
            lv_obj_set_style_bg_grad_color(s_profile.avatar, av_bot[s_profile.avatar_col], 0);
        }
    } else if (idx == 1U) {
        /* Cycle Student Class Level (syncs to Dynamic Island & StandBy too!) */
        static const char *classes[5] = {"SD-6", "SMP-9", "SMA-10", "SMK-11", "SMK-12"};
        s_profile.class_idx = (uint8_t)((s_profile.class_idx + 1U) % 5U);
        const char *lvl = classes[s_profile.class_idx];
        snprintf(s_home.class_level, sizeof(s_home.class_level), "%.15s", lvl);
        if (s_profile.level_lbl) lv_label_set_text(s_profile.level_lbl, lvl);
        island_clock_update();
        on_profile_level_changed(lvl);
    } else if (idx == 2U) {
        ui_companion_show_speak(
            "TARGET HARIAN (ACTIVITY RINGS)",
            "Merah (Belajar): 75% (19/25 menit)\nHijau (Kuis): 82% (8/10 benar)\nBiru (Coding): 65% (2/3 soal)"
        );
    } else if (idx >= 3U && idx <= 6U) {
        static const char *titles[4] = {
            "LENCANA: FIRST CODE", "LENCANA: QUIZ HERO", "LENCANA: VOICE PRO", "LENCANA: 7D STREAK"
        };
        static const char *descs[4] = {
            "Tercapai! Kamu telah menyelesaikan tantangan Python pertamamu di Coding Lab NARA.",
            "Tercapai! Kamu berhasil meraih skor tinggi pada kuis Latihan NARA.",
            "Tercapai! Kamu aktif berdiskusi dan bertanya ke AI Tutor lewat Voice AI.",
            "Terkunci (4/7 hari). Belajar 3 hari berturut-turut lagi untuk membuka lencana ini!"
        };
        ui_companion_show_speak(titles[idx - 3U], descs[idx - 3U]);
    }
}

static void profile_item_click_cb(lv_event_t *e) {
    uint8_t idx = (uint8_t)(intptr_t)lv_event_get_user_data(e);
    s_profile.focus = idx;
    update_profile_focus();
    profile_activate(idx);
}

static void profile_badge_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx >= 0 && idx < 4) {
        s_profile.focus = (uint8_t)(3 + idx);
        update_profile_focus();
        profile_activate((uint8_t)(3 + idx));
    }
}

typedef struct {
    const char *title;
    const char *sub;
    uint8_t cat;   /* 1=Materi, 2=Kuis/Coding, 3=Alat */
    int target_mode;
    int material_idx; /* >=0 opens Belajar material directly */
} spotlight_item_t;

static const spotlight_item_t s_spot_items[] = {
    {"Flashcard Offline (8 Kartu)", "Offline  •  Tanpa Wi-Fi", 1, -2, -1},
    {"Pengenalan AI & Koding",      "Materi  •  Bab 1",        1, UI_MODE_BELAJAR, 0},
    {"Algoritma Dasar",             "Materi  •  Bab 2",        1, UI_MODE_BELAJAR, 1},
    {"Sensor IoT & Gamepad",        "Materi  •  Bab 3",        1, UI_MODE_BELAJAR, 2},
    {"Logika Percabangan",          "Materi  •  Bab 4",        1, UI_MODE_BELAJAR, 3},
    {"Latihan Kuis KKA",            "Kuis  •  3 Soal Cepat",   2, UI_MODE_LATIHAN, -1},
    {"Coding Lab Python",           "Coding  •  Susun & Isi",  2, UI_MODE_CODING,  -1},
    {"Voice AI & Kamera Soal",      "AI Tutor  •  Suara/Foto", 3, UI_MODE_VOICE,   -1},
    {"iOS StandBy (Jam Meja)",      "Mode  •  OLED Lock",      3, -3, -1},
    {"Profil & Activity Rings",     "Statistik  •  XP/Streak", 3, UI_MODE_PROFILE, -1},
};
static const int s_spot_item_count = (int)(sizeof(s_spot_items) / sizeof(s_spot_items[0]));

static void spotlight_refresh(void) {
    if (!s_home.spot_overlay) return;
    static const char *cat_names[4] = {"Semua", "Materi", "Kuis", "Alat"};
    for (int c = 0; c < 4; ++c) {
        if (!s_home.spot_chips[c]) continue;
        bool active = (c == s_home.spot_cat);
        if (active) {
            lv_obj_set_style_bg_color(s_home.spot_chips[c], C_BLUE, 0);
        } else {
            lv_obj_remove_local_style_prop(s_home.spot_chips[c], LV_STYLE_BG_COLOR, 0);
        }
        lv_obj_t *lbl = lv_obj_get_child(s_home.spot_chips[c], 0);
        if (lbl) {
            if (active) lv_obj_set_style_text_color(lbl, C_PURE_WHITE, 0);
            else lv_obj_remove_local_style_prop(lbl, LV_STYLE_TEXT_COLOR, 0);
        }
    }

    s_home.spot_match_count = 0;
    for (int i = 0; i < s_spot_item_count && s_home.spot_match_count < 10; ++i) {
        if (s_home.spot_cat == 0U || s_spot_items[i].cat == s_home.spot_cat) {
            s_home.spot_match_idx[s_home.spot_match_count++] = (uint8_t)i;
        }
    }
    if (s_home.spot_focus >= s_home.spot_match_count) s_home.spot_focus = 0;

    int first = 0;
    if (s_home.spot_focus >= 4) first = s_home.spot_focus - 3;

    for (int r = 0; r < 4; ++r) {
        int m = first + r;
        if (m < s_home.spot_match_count) {
            const spotlight_item_t *it = &s_spot_items[s_home.spot_match_idx[m]];
            lv_label_set_text(s_home.spot_labels[r], it->title);
            lv_label_set_text(s_home.spot_sub[r], it->sub);
            lv_obj_clear_flag(s_home.spot_rows[r], LV_OBJ_FLAG_HIDDEN);
            set_focus(s_home.spot_rows[r], m == s_home.spot_focus);
        } else {
            lv_obj_add_flag(s_home.spot_rows[r], LV_OBJ_FLAG_HIDDEN);
        }
    }

    if (s_home.spot_query_lbl) {
        char qb[64];
        snprintf(qb, sizeof(qb), LV_SYMBOL_EYE_OPEN "  Spotlight: %s (%u hasil)",
                 cat_names[s_home.spot_cat % 4U], (unsigned)s_home.spot_match_count);
        lv_label_set_text(s_home.spot_query_lbl, qb);
    }
}

static void spotlight_open(bool open) {
    if (!s_home.spot_overlay) return;
    if (open && s_home.island_expanded) toggle_dynamic_island();
    s_home.spot_open = open;
    if (open) {
        s_home.spot_focus = 0;
        spotlight_refresh();
        lv_obj_clear_flag(s_home.spot_overlay, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_home.spot_overlay);
        lv_anim_t ay;
        lv_anim_init(&ay);
        lv_anim_set_var(&ay, s_home.spot_overlay);
        lv_anim_set_exec_cb(&ay, anim_y_direct_cb);
        lv_anim_set_values(&ay, 42, 16);
        lv_anim_set_duration(&ay, 240);
        lv_anim_set_path_cb(&ay, lv_anim_path_overshoot);
        lv_anim_start(&ay);
    } else {
        lv_obj_add_flag(s_home.spot_overlay, LV_OBJ_FLAG_HIDDEN);
        update_home_focus();
    }
}

static void spotlight_activate_selected(void) {
    if (s_home.spot_match_count == 0 || s_home.spot_focus >= s_home.spot_match_count) return;
    const spotlight_item_t *it = &s_spot_items[s_home.spot_match_idx[s_home.spot_focus]];
    spotlight_open(false);
    if (it->target_mode == -2) {
        flashcard_open(true);
    } else if (it->target_mode == -3) {
        standby_open(true);
    } else if (it->target_mode == UI_MODE_PROFILE) {
        ui_show_screen(UI_SCREEN_PROFILE);
    } else if (it->target_mode == UI_MODE_SETTING) {
        s_pairing.in_panel = false;
        update_setting_focus();
        ui_show_screen(UI_SCREEN_PAIRING);
    } else if (it->target_mode == UI_MODE_BELAJAR && it->material_idx >= 0) {
        ui_show_screen(UI_SCREEN_BELAJAR);
        on_belajar_select(it->material_idx);
    } else {
        if (on_mode_selected(it->target_mode)) {
            if (it->target_mode == UI_MODE_LATIHAN) ui_show_screen(UI_SCREEN_LATIHAN);
            else if (it->target_mode == UI_MODE_VOICE) ui_show_screen(UI_SCREEN_VOICE);
            else if (it->target_mode == UI_MODE_CODING) ui_show_screen(UI_SCREEN_CODING);
        }
    }
}

static void search_pill_click_cb(lv_event_t *e) {
    (void)e;
    spotlight_open(!s_home.spot_open);
}

static void spot_chip_click_cb(lv_event_t *e) {
    s_home.spot_cat = (uint8_t)(intptr_t)lv_event_get_user_data(e);
    s_home.spot_focus = 0;
    spotlight_refresh();
}

static void spot_row_click_cb(lv_event_t *e) {
    int r = (int)(intptr_t)lv_event_get_user_data(e);
    int first = (s_home.spot_focus >= 4) ? (s_home.spot_focus - 3) : 0;
    int m = first + r;
    if (m >= 0 && m < s_home.spot_match_count) {
        s_home.spot_focus = (uint8_t)m;
        spotlight_activate_selected();
    }
}

static void cc_refresh(void) {
    static const char *t_short[3] = {"Light", "Dark", "Titanium"};
    if (s_home.cc_bright_bar) lv_bar_set_value(s_home.cc_bright_bar, s_home.brightness, LV_ANIM_ON);
    if (s_home.cc_bright_lbl) {
        char bb[12];
        snprintf(bb, sizeof(bb), "%u%%", (unsigned)s_home.brightness);
        lv_label_set_text(s_home.cc_bright_lbl, bb);
    }
    if (s_home.dim_overlay) {
        /* Smooth simulated PWM screen dimmer (100% -> 0 opa, 20% -> 140 opa) */
        int dim_opa = (100 - (int)s_home.brightness) * 175 / 100;
        if (dim_opa < 0) dim_opa = 0;
        if (dim_opa > 160) dim_opa = 160;
        lv_obj_set_style_bg_opa(s_home.dim_overlay, (lv_opa_t)dim_opa, 0);
    }
    on_setting_brightness_changed(s_home.brightness);
    if (s_home.cc_vol_bar) lv_bar_set_value(s_home.cc_vol_bar, s_pairing.volume, LV_ANIM_ON);
    if (s_home.cc_vol_lbl) {
        char vb[12];
        if (s_pairing.volume == 0) snprintf(vb, sizeof(vb), "Mute");
        else snprintf(vb, sizeof(vb), "%u%%", (unsigned)s_pairing.volume);
        lv_label_set_text(s_home.cc_vol_lbl, vb);
    }
    if (s_home.cc_theme_lbl) {
        lv_label_set_text(s_home.cc_theme_lbl, t_short[s_pairing.theme_idx % 3U]);
    }
    if (s_home.cc_pomo_btn && s_home.cc_pomo_lbl) {
        lv_obj_set_style_bg_color(s_home.cc_pomo_btn, s_home.pomo_running ? C_YELLOW : lv_color_hex(0x3A3A3C), 0);
        lv_label_set_text(s_home.cc_pomo_lbl, s_home.pomo_running ? "Aktif" : "Fokus");
    }
}

static void update_cc_focus(void) {
    for (int i = 0; i < 8; ++i) {
        if (s_home.cc_btns[i]) {
            set_focus(s_home.cc_btns[i], s_home.cc_open && (i == s_home.cc_focus));
        }
    }
}

static void standby_open(bool open) {
    if (!s_home.standby_overlay) return;
    if (open) {
        if (s_home.cc_open) cc_open(false);
        if (s_home.spot_open) spotlight_open(false);
        if (s_home.island_expanded) toggle_dynamic_island();
        island_clock_update();
        lv_obj_clear_flag(s_home.standby_overlay, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_home.standby_overlay);
        lv_anim_t ao;
        lv_anim_init(&ao);
        lv_anim_set_var(&ao, s_home.standby_overlay);
        lv_anim_set_exec_cb(&ao, anim_opa_direct_cb);
        lv_anim_set_values(&ao, LV_OPA_TRANSP, LV_OPA_COVER);
        lv_anim_set_duration(&ao, 240);
        lv_anim_start(&ao);
    } else {
        lv_obj_add_flag(s_home.standby_overlay, LV_OBJ_FLAG_HIDDEN);
        if (s_active_screen == UI_SCREEN_HOME) play_home_entrance_anim();
    }
    s_home.standby_open = open;
}

static void standby_click_cb(lv_event_t *e) {
    (void)e;
    standby_open(false);
}

typedef struct {
    const char *cat;
    const char *front;
    const char *back;
} flashcard_t;

static const flashcard_t s_flashcards[8] = {
    {"PYTHON", "Apa fungsi len(data) di Python?", "Menghitung jumlah item/karakter dalam list, string, atau dictionary. Contoh: len([1,2,3]) -> 3."},
    {"PYTHON", "Apa beda == dan = di Python?", "= dipakai untuk mengisi nilai variabel (x = 5), sedangkan == untuk membandingkan kesamaan (x == 5)."},
    {"HTML", "Tag apa untuk membuat tautan (link)?", "Tag <a href=\"url\">Teks</a> dipakai untuk membuat hyperlink ke halaman web lain."},
    {"HTML", "Fungsi tag <p> dan <h1>?", "<h1> untuk judul utama paling besar, sedangkan <p> untuk membuat paragraf teks."},
    {"IOT ESP32", "Apa kegunaan protokol MQTT?", "Protokol pesan ringan (publish/subscribe) agar perangkat IoT seperti NARA bisa berkomunikasi cepat dengan server."},
    {"IOT ESP32", "Apa itu PWM pada pin GPIO?", "Pulse Width Modulation: mengatur lebar pulsa sinyal digital untuk mengontrol kecerahan LED/layar atau kecepatan motor."},
    {"ALGORITMA", "Apa arti Dekomposisi?", "Memecah masalah besar dan rumit menjadi bagian-bagian kecil agar lebih mudah dianalisis dan dipecahkan."},
    {"AI DASAR", "Apa itu Machine Learning?", "Cabang AI di mana komputer belajar mengenali pola dari data latihan tanpa harus diprogram aturan eksplisit satu per satu."},
};

typedef struct {
    char cat[20];
    char front[80];
    char back[200];
} user_flashcard_t;

static user_flashcard_t s_user_fc[8];

static void belajar_bookmark(void) {
    const char *ttl = lv_label_get_text(s_belajar.title);
    const char *txt = lv_label_get_text(s_belajar.summary);
    if (!txt || !txt[0]) return;
    /* Avoid duplicate bookmark of identical text */
    for (uint8_t i = 0; i < s_user_fc_count; ++i) {
        if (strncmp(s_user_fc[i].back, txt, 60) == 0) {
            lv_label_set_text(s_belajar.controls, "Halaman ini sudah ada di flashcard.");
            return;
        }
    }
    uint8_t slot = (s_user_fc_count < 8U) ? s_user_fc_count++ : 7U;
    snprintf(s_user_fc[slot].cat, sizeof(s_user_fc[slot].cat), "BOOKMARK");
    snprintf(s_user_fc[slot].front, sizeof(s_user_fc[slot].front), "%s", (ttl && ttl[0]) ? ttl : "Catatan KKA");
    snprintf(s_user_fc[slot].back, sizeof(s_user_fc[slot].back), "%s", txt);
    lv_label_set_text(s_belajar.controls, "Halaman disimpan ke flashcard.");
}

static void flashcard_refresh(void) {
    if (!s_home.flash_overlay) return;
    uint8_t tot = (uint8_t)(8U + s_user_fc_count);
    uint8_t idx = (uint8_t)(s_home.flash_idx % tot);
    const char *cat, *front, *back;
    if (idx < 8U) {
        cat = s_flashcards[idx].cat;
        front = s_flashcards[idx].front;
        back = s_flashcards[idx].back;
    } else {
        uint8_t ui = (uint8_t)(idx - 8U);
        cat = s_user_fc[ui].cat;
        front = s_user_fc[ui].front;
        back = s_user_fc[ui].back;
    }
    char cbuf[40];
    snprintf(cbuf, sizeof(cbuf), "%s  -  Kartu %u/%u", cat, (unsigned)(idx + 1U), (unsigned)tot);
    if (s_home.flash_counter) lv_label_set_text(s_home.flash_counter, cbuf);
    if (s_home.flash_tag) {
        lv_label_set_text(s_home.flash_tag, s_home.flash_flipped ? "RINGKASAN / JAWABAN" : "TOPIK  (Tap / A: Balik)");
        lv_obj_set_style_text_color(s_home.flash_tag, s_home.flash_flipped ? C_MINT : C_BLUE, 0);
    }
    if (s_home.flash_text) {
        lv_label_set_text(s_home.flash_text, s_home.flash_flipped ? back : front);
        lv_obj_set_style_text_font(s_home.flash_text, s_home.flash_flipped ? &lv_font_montserrat_12 : FONT_20, 0);
    }
    if (s_home.flash_card) {
        lv_obj_set_style_border_color(s_home.flash_card, s_home.flash_flipped ? C_MINT : (idx >= 8U ? C_YELLOW : C_BLUE), 0);
        lv_obj_set_style_border_width(s_home.flash_card, 2, 0);
    }
}

static void flashcard_open(bool open) {
    if (!s_home.flash_overlay) return;
    s_home.flash_open = open;
    if (open) {
        s_home.flash_flipped = false;
        flashcard_refresh();
        lv_obj_clear_flag(s_home.flash_overlay, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_home.flash_overlay);
        lv_anim_t ay;
        lv_anim_init(&ay);
        lv_anim_set_var(&ay, s_home.flash_overlay);
        lv_anim_set_exec_cb(&ay, anim_y_direct_cb);
        lv_anim_set_values(&ay, 40, 0);
        lv_anim_set_duration(&ay, 240);
        lv_anim_set_path_cb(&ay, lv_anim_path_overshoot);
        lv_anim_start(&ay);
    } else {
        lv_obj_add_flag(s_home.flash_overlay, LV_OBJ_FLAG_HIDDEN);
    }
}

static void flash_flip_click_cb(lv_event_t *e) { (void)e; s_home.flash_flipped = !s_home.flash_flipped; flashcard_refresh(); }
static void flash_prev_click_cb(lv_event_t *e) { (void)e; s_home.flash_idx = (s_home.flash_idx + 7U) % 8U; s_home.flash_flipped = false; flashcard_refresh(); }
static void flash_next_click_cb(lv_event_t *e) { (void)e; s_home.flash_idx = (s_home.flash_idx + 1U) % 8U; s_home.flash_flipped = false; flashcard_refresh(); }
static void flash_close_click_cb(lv_event_t *e) { (void)e; flashcard_open(false); }
static void belajar_flash_click_cb(lv_event_t *e) { (void)e; flashcard_open(true); }

static void cc_open(bool open) {
    if (!s_home.cc_overlay) return;
    if (open && s_home.island_expanded) toggle_dynamic_island();
    if (open && s_home.spot_open) spotlight_open(false);
    s_home.cc_open = open;
    if (open) {
        s_home.cc_focus = 0;
        for (int i = 0; i < 6; ++i) set_focus(s_home.cards[i], false);
        cc_refresh();
        update_cc_focus();
        lv_obj_clear_flag(s_home.cc_overlay, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(s_home.cc_overlay);
        lv_anim_t ay;
        lv_anim_init(&ay);
        lv_anim_set_var(&ay, s_home.cc_overlay);
        lv_anim_set_exec_cb(&ay, anim_y_direct_cb);
        lv_anim_set_values(&ay, -180, 44);
        lv_anim_set_duration(&ay, 260);
        lv_anim_set_path_cb(&ay, lv_anim_path_overshoot);
        lv_anim_start(&ay);
    } else {
        update_cc_focus();
        lv_obj_add_flag(s_home.cc_overlay, LV_OBJ_FLAG_HIDDEN);
        update_home_focus();
    }
}

static void status_cluster_click_cb(lv_event_t *e) {
    (void)e;
    cc_open(!s_home.cc_open);
}

static void cc_activate(int id) {
    static const char *t_names[3] = {"Tema: iOS Light", "Tema: iOS Dark", "Tema: Titanium"};
    if (id == 0) {
        on_setting_action(0);
        island_show_toast("Wi-Fi Tersinkron!", C_MINT);
    } else if (id == 1) {
        on_setting_action(1);
        island_show_toast("MQTT Reconnected!", C_MINT);
    } else if (id == 2) {
        s_pairing.theme_idx = (uint8_t)((s_pairing.theme_idx + 1U) % 3U);
        apply_pixel_theme(s_pairing.theme_idx);
        update_setting_focus();
        island_show_toast(t_names[s_pairing.theme_idx], lv_color_hex(0xAF52DE));
    } else if (id == 3) {
        if (s_home.pomo_running) {
            s_home.pomo_running = false;
            s_home.pomo_sec = 0;
            island_show_toast("Fokus Dihentikan", C_MUTED);
        } else {
            s_home.pomo_sec = 25U * 60U;
            s_home.pomo_running = true;
            island_show_toast("Fokus 25m Aktif!", C_YELLOW);
        }
    } else if (id == 4) {
        s_home.brightness = (s_home.brightness >= 100U) ? 20U : (uint8_t)(s_home.brightness + 20U);
    } else if (id == 5) {
        s_pairing.volume = (s_pairing.volume >= 100U) ? 0U : (uint8_t)(s_pairing.volume + 20U);
        on_setting_volume_changed(s_pairing.volume);
        update_setting_focus();
    } else if (id == 6) {
        standby_open(true);
        return;
    } else if (id == 7) {
        cc_open(false);
        return;
    }
    cc_refresh();
}

static void cc_tile_click_cb(lv_event_t *e) {
    int id = (int)(intptr_t)lv_event_get_user_data(e);
    s_home.cc_focus = (uint8_t)id;
    update_cc_focus();
    cc_activate(id);
}

static void coding_opt_click_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    s_coding.focus = (uint8_t)idx;
    update_coding_focus();
    ui_handle_key_ok();
}

static void spot_close_click_cb(lv_event_t *e) {
    (void)e;
    spotlight_open(false);
}

static void home_bar_click_cb(lv_event_t *e) {
    (void)e;
    if (s_active_screen == UI_SCREEN_HOME) {
        spotlight_open(!s_home.spot_open);
    } else if (s_active_screen != UI_SCREEN_SPLASH) {
        ui_show_screen(UI_SCREEN_HOME);
    }
}

static void companion_click_cb(lv_event_t *e) {
    (void)e;
    ui_companion_hide_speak();
}

/* Create a full-screen non-scrollable LVGL screen with subtle iOS wallpaper ambiance. */
static lv_obj_t *screen_create(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &s_style_screen, 0);
    lv_obj_set_size(screen, UI_WIDTH, UI_HEIGHT);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(screen, screen_gesture_cb, LV_EVENT_GESTURE, NULL);

    /* Soft pastel iOS wallpaper orbs */
    lv_obj_t *orb1 = lv_obj_create(screen);
    lv_obj_remove_style_all(orb1);
    lv_obj_set_pos(orb1, -50, -60);
    lv_obj_set_size(orb1, 210, 210);
    lv_obj_set_style_radius(orb1, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(orb1, C_BLUE, 0);
    lv_obj_set_style_bg_opa(orb1, LV_OPA_10, 0);

    lv_obj_t *orb2 = lv_obj_create(screen);
    lv_obj_remove_style_all(orb2);
    lv_obj_set_pos(orb2, 340, 180);
    lv_obj_set_size(orb2, 210, 210);
    lv_obj_set_style_radius(orb2, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(orb2, C_PURPLE, 0);
    lv_obj_set_style_bg_opa(orb2, LV_OPA_10, 0);

    return screen;
}

static lv_obj_t *label_create(lv_obj_t *parent, const char *text,
                              const lv_font_t *font, lv_color_t color) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    if (lv_color_eq(color, C_TEXT)) {
        lv_obj_add_style(label, &s_style_text, 0);
    } else if (lv_color_eq(color, C_MUTED) || lv_color_eq(color, C_BLUE_SOFT)) {
        lv_obj_add_style(label, &s_style_muted, 0);
    } else {
        lv_obj_set_style_text_color(label, color, 0);
    }
    return label;
}

/* Create a clean Apple iOS Navigation Bar (back chevron + centered title + right status). */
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
        lv_obj_add_style(back_btn, &s_style_card, 0);
        lv_obj_set_size(back_btn, 88, 30);
        lv_obj_set_style_radius(back_btn, 15, 0);
        lv_obj_set_style_pad_all(back_btn, 0, 0);
        lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 0, -2);
        lv_obj_t *back_sym = label_create(back_btn, LV_SYMBOL_LEFT " Kembali", LV_FONT_DEFAULT, C_BLUE);
        lv_obj_center(back_sym);
        lv_obj_add_flag(back_btn, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(back_btn, back_btn_click_cb, LV_EVENT_CLICKED, NULL);
    }

    lv_obj_t *title_label = label_create(header, title, FONT_20, C_TEXT);
    lv_obj_align(title_label, LV_ALIGN_CENTER, 0, -2);

    if (right_text) {
        lv_obj_t *right = label_create(header, right_text, LV_FONT_DEFAULT, C_MUTED);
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
    static const char *captions[6] = {
        "Belajar  -  Baca materi & rangkuman KKA",
        "Latihan  -  Kerjakan kuis & lihat pembahasan",
        "Voice AI  -  Tanya tutor lewat suara & kamera",
        "Coding Lab  -  Susun & jalankan kode Python",
        "Profil Siswa  -  Level, XP & lencana belajar",
        "Pengaturan  -  Wi-Fi, suara AI, tema & hardware"
    };
    set_focus(s_home.island, s_home.quick_focus == 1);
    set_focus(s_home.status_hit, s_home.quick_focus == 2);
    lv_label_set_text(s_home.quick_hint, s_home.quick_focus == 1 ? "Hub   |   Kanan: kontrol   A: buka" :
                      s_home.quick_focus == 2 ? "Panel kontrol   |   Kiri: Hub   A: buka" : "Atas: menu cepat");
    for (int i = 0; i < 6; ++i) {
        set_focus(s_home.cards[i], !s_home.quick_focus && i == s_home.focus);
        if (i < 4 && s_home.cards[i]) {
            int target_y = (i == s_home.focus) ? 52 : 58;
            lv_anim_t a;
            lv_anim_init(&a);
            lv_anim_set_var(&a, s_home.cards[i]);
            lv_anim_set_exec_cb(&a, anim_y_direct_cb);
            lv_anim_set_values(&a, lv_obj_get_y(s_home.cards[i]), target_y);
            lv_anim_set_duration(&a, 180);
            lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
            lv_anim_start(&a);
        }
    }
    if (s_home.caption && s_home.focus < 6U) {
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
            char text[88];
            if (s_belajar.completed[index]) {
                snprintf(text, sizeof(text), LV_SYMBOL_OK " %02d  %s", index + 1, s_belajar.titles[index]);
            } else {
                snprintf(text, sizeof(text), "%02d  %s", index + 1, s_belajar.titles[index]);
            }
            lv_label_set_long_mode(s_belajar.catalog_titles[row],
                                   (index == s_belajar.selected) ? LV_LABEL_LONG_SCROLL_CIRCULAR : LV_LABEL_LONG_DOT);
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
    if (s_latihan.blitz_btn) set_focus(s_latihan.blitz_btn, s_latihan.focus == 4U);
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
    s_current_theme = theme_idx;
    lv_color_t bg_top, bg_bot, card_bg, card_bd, surf_bg, dock_bg, dock_bd, txt, muted, focus_col;
    if (theme_idx == 1U) {
        /* iOS Dark Pro (OLED) */
        bg_top    = lv_color_hex(0x000000);
        bg_bot    = lv_color_hex(0x0C0E14);
        card_bg   = lv_color_hex(0x1C1C1E);
        card_bd   = lv_color_hex(0x38383A);
        surf_bg   = lv_color_hex(0x2C2C2E);
        dock_bg   = lv_color_hex(0x1C1C1E);
        dock_bd   = lv_color_hex(0x38383A);
        txt       = lv_color_hex(0xF5F5F7);
        muted     = lv_color_hex(0x98989D);
        focus_col = lv_color_hex(0x0A84FF);
    } else if (theme_idx == 2U) {
        /* iOS Titanium Midnight */
        bg_top    = lv_color_hex(0x0A1120);
        bg_bot    = lv_color_hex(0x131E33);
        card_bg   = lv_color_hex(0x18243A);
        card_bd   = lv_color_hex(0x2C3E5E);
        surf_bg   = lv_color_hex(0x223352);
        dock_bg   = lv_color_hex(0x18243A);
        dock_bd   = lv_color_hex(0x2C3E5E);
        txt       = lv_color_hex(0xF5F7FA);
        muted     = lv_color_hex(0x94A3B8);
        focus_col = lv_color_hex(0x38BDF8);
    } else {
        /* iOS Light (Liquid Glass Default) */
        bg_top    = C_BG;
        bg_bot    = C_BG_DARK;
        card_bg   = C_WHITE;
        card_bd   = C_LINE;
        surf_bg   = C_CREAM_SOFT;
        dock_bg   = C_WHITE;
        dock_bd   = C_PURE_WHITE;
        txt       = C_TEXT;
        muted     = C_MUTED;
        focus_col = C_BLUE;
    }

    lv_style_set_bg_color(&s_style_screen, bg_top);
    lv_style_set_bg_grad_color(&s_style_screen, bg_bot);
    lv_style_set_bg_color(&s_style_card, card_bg);
    lv_style_set_border_color(&s_style_card, card_bd);
    lv_style_set_bg_color(&s_style_surface, surf_bg);
    lv_style_set_border_color(&s_style_surface, card_bd);
    lv_style_set_bg_color(&s_style_dock, dock_bg);
    lv_style_set_border_color(&s_style_dock, dock_bd);
    lv_style_set_text_color(&s_style_text, txt);
    lv_style_set_text_color(&s_style_muted, muted);
    lv_style_set_outline_color(&s_style_focus, focus_col);

    lv_obj_report_style_change(&s_style_screen);
    lv_obj_report_style_change(&s_style_card);
    lv_obj_report_style_change(&s_style_surface);
    lv_obj_report_style_change(&s_style_dock);
    lv_obj_report_style_change(&s_style_text);
    lv_obj_report_style_change(&s_style_muted);
    lv_obj_report_style_change(&s_style_focus);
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
    static const char *voices[1] = {"GADIS (Cewek)"};
    for (int i = 0; i < 4; ++i) {
        bool active = (i == s_pairing.active_tab);
        if (active) {
            lv_obj_set_style_bg_color(s_pairing.tabs[i], C_BLUE, 0);
        } else {
            lv_obj_remove_local_style_prop(s_pairing.tabs[i], LV_STYLE_BG_COLOR, 0);
        }
        lv_obj_t *tl = lv_obj_get_child(s_pairing.tabs[i], 0);
        if (tl) {
            if (active) lv_obj_set_style_text_color(tl, C_PURE_WHITE, 0);
            else lv_obj_remove_local_style_prop(tl, LV_STYLE_TEXT_COLOR, 0);
        }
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
        bool t_active = (i == s_pairing.theme_idx);
        if (t_active) {
            lv_obj_set_style_bg_color(s_pairing.theme_btns[i], C_MINT, 0);
        } else {
            lv_obj_remove_local_style_prop(s_pairing.theme_btns[i], LV_STYLE_BG_COLOR, 0);
        }
        lv_obj_t *t_lbl = lv_obj_get_child(s_pairing.theme_btns[i], 0);
        if (t_lbl) {
            if (t_active) lv_obj_set_style_text_color(t_lbl, C_PURE_WHITE, 0);
            else lv_obj_remove_local_style_prop(t_lbl, LV_STYLE_TEXT_COLOR, 0);
        }
    }

    lv_bar_set_value(s_pairing.vol_bar, s_pairing.volume, LV_ANIM_OFF);
    char vol_txt[16];
    snprintf(vol_txt, sizeof(vol_txt), "%u%%", (unsigned)s_pairing.volume);
    lv_label_set_text(s_pairing.vol_label, vol_txt);
    lv_label_set_text(s_pairing.voice_val, voices[0]);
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

    /* LV_SCREEN_LOAD_ANIM_MOVE_TOP: iPhone unlock glide up into Home (360ms) + spring entrance */
    lv_screen_load_anim(s_screens[UI_SCREEN_HOME], LV_SCREEN_LOAD_ANIM_MOVE_TOP, 360, 0, false);
    s_active_screen = UI_SCREEN_HOME;
    play_home_entrance_anim();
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
    lv_obj_add_style(s_wifi.steps_card, &s_style_surface, 0);
    lv_obj_set_pos(s_wifi.steps_card, 8, 94);
    lv_obj_set_size(s_wifi.steps_card, 404, 108);
    lv_obj_set_style_pad_all(s_wifi.steps_card, 10, 0);
    s_wifi.step1 = label_create(s_wifi.steps_card, "1. Sambungkan ke hotspot:  NARA", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_wifi.step1, 6, 4);
    s_wifi.step2 = label_create(s_wifi.steps_card, "2. Buka browser:  http://192.168.4.1", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_set_pos(s_wifi.step2, 6, 36);
    s_wifi.step3 = label_create(s_wifi.steps_card, "3. Pilih Wi-Fi rumah/sekolah lalu simpan", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_wifi.step3, 6, 68);
    lv_obj_add_flag(s_wifi.steps_card, LV_OBJ_FLAG_HIDDEN);

    s_wifi.footer_hint = label_create(screen, "Mohon tunggu sebentar...", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_align(s_wifi.footer_hint, LV_ALIGN_BOTTOM_MID, 0, -8);
}

static lv_obj_t *microphone_icon(lv_obj_t *parent) {
    lv_obj_t *icon = lv_obj_create(parent);
    lv_obj_remove_style_all(icon);
    lv_obj_set_size(icon, 24, 27);
    lv_obj_remove_flag(icon, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    static const lv_point_precise_t stand[] = {{3, 10}, {3, 14}, {6, 18}, {12, 20},
                                                {18, 18}, {21, 14}, {21, 10}};
    lv_obj_t *outline = lv_line_create(icon);
    lv_line_set_points(outline, stand, sizeof(stand) / sizeof(stand[0]));
    lv_obj_set_style_line_color(outline, C_PURE_WHITE, 0);
    lv_obj_set_style_line_width(outline, 2, 0);
    lv_obj_set_style_line_rounded(outline, true, 0);

    const int parts[][5] = {{7, 0, 10, 16, 5}, {11, 20, 2, 5, 1}, {7, 25, 10, 2, 1}};
    for (unsigned i = 0; i < sizeof(parts) / sizeof(parts[0]); ++i) {
        lv_obj_t *part = lv_obj_create(icon);
        lv_obj_remove_style_all(part);
        lv_obj_set_pos(part, parts[i][0], parts[i][1]);
        lv_obj_set_size(part, parts[i][2], parts[i][3]);
        lv_obj_set_style_radius(part, parts[i][4], 0);
        lv_obj_set_style_bg_color(part, C_PURE_WHITE, 0);
        lv_obj_set_style_bg_opa(part, LV_OPA_COVER, 0);
        lv_obj_remove_flag(part, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    }
    return icon;
}

/* Build the Apple iOS Home Screen (Dynamic Island + 4 Squircle App Cards + Floating Glass Dock). */
static void create_home(void) {
    static const char *icons[] = {LV_SYMBOL_LIST, LV_SYMBOL_EDIT, NULL, LV_SYMBOL_KEYBOARD};
    static const char *names[] = {"Belajar", "Latihan", "Voice AI", "Coding"};
    const lv_color_t top_bg[]  = {
        lv_color_hex(0x32ADE6), lv_color_hex(0xAF52DE),
        lv_color_hex(0xFF6482), lv_color_hex(0x30D158)
    };
    const lv_color_t bot_bg[]  = {
        lv_color_hex(0x007AFF), lv_color_hex(0x5856D6),
        lv_color_hex(0xFF2D55), lv_color_hex(0x00A86B)
    };
    const lv_color_t btn_sh[]  = {C_BLUE_DARK, C_PURPLE_DARK, C_PINK_DARK, C_MINT_DARK};

    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_HOME] = screen;
    s_home.screen = screen;

    /* Top Left: Clean iOS Brand Wordmark */
    lv_obj_t *brand = label_create(screen, "NARA", FONT_20, C_TEXT);
    lv_obj_set_pos(brand, 18, 12);

    /* Top Center: Living Dynamic Island Pill (breathing dot + live EQ + tap to expand Control Center!) */
    lv_obj_t *island = lv_obj_create(screen);
    lv_obj_remove_style_all(island);
    lv_obj_set_size(island, 186, 28);
    lv_obj_align(island, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_set_style_bg_color(island, C_ISLAND, 0);
    lv_obj_set_style_bg_opa(island, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(island, 14, 0);
    lv_obj_set_style_border_color(island, lv_color_hex(0x2C2C2E), 0);
    lv_obj_set_style_border_width(island, 1, 0);
    lv_obj_set_style_shadow_color(island, C_ISLAND, 0);
    lv_obj_set_style_shadow_opa(island, LV_OPA_30, 0);
    lv_obj_set_style_shadow_width(island, 14, 0);
    lv_obj_set_style_shadow_offset_y(island, 3, 0);
    lv_obj_remove_flag(island, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(island, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(island, island_click_cb, LV_EVENT_CLICKED, NULL);
    s_home.island = island;
    s_home.island_expanded = false;

    s_home.wifi_dot = lv_obj_create(island);
    lv_obj_remove_style_all(s_home.wifi_dot);
    lv_obj_set_size(s_home.wifi_dot, 7, 7);
    lv_obj_set_style_radius(s_home.wifi_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_home.wifi_dot, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_home.wifi_dot, LV_OPA_COVER, 0);
    lv_obj_align(s_home.wifi_dot, LV_ALIGN_TOP_LEFT, 14, 10);

    /* Gentle ambient breathing pulse on live Wi-Fi dot */
    lv_anim_t a_dot;
    lv_anim_init(&a_dot);
    lv_anim_set_var(&a_dot, s_home.wifi_dot);
    lv_anim_set_exec_cb(&a_dot, anim_opa_direct_cb);
    lv_anim_set_values(&a_dot, LV_OPA_40, LV_OPA_COVER);
    lv_anim_set_duration(&a_dot, 950);
    lv_anim_set_reverse_duration(&a_dot, 950);
    lv_anim_set_repeat_count(&a_dot, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a_dot);

    s_home.mqtt_dot = lv_obj_create(island);
    lv_obj_remove_style_all(s_home.mqtt_dot);
    lv_obj_set_size(s_home.mqtt_dot, 7, 7);
    lv_obj_set_style_radius(s_home.mqtt_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_home.mqtt_dot, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_home.mqtt_dot, LV_OPA_COVER, 0);
    lv_obj_align(s_home.mqtt_dot, LV_ALIGN_TOP_LEFT, 26, 10);

    s_home.hud_label = label_create(island, "SMA-10", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_align(s_home.hud_label, LV_ALIGN_TOP_MID, 0, 6);

    /* 3 mini animated live activity equalizer bars on right of Dynamic Island */
    const lv_color_t eq_col[3] = {lv_color_hex(0x32ADE6), lv_color_hex(0x30D158), lv_color_hex(0xAF52DE)};
    const int eq_dur[3] = {420, 560, 480};
    for (int i = 0; i < 3; ++i) {
        s_home.island_eq[i] = lv_obj_create(island);
        lv_obj_remove_style_all(s_home.island_eq[i]);
        lv_obj_set_size(s_home.island_eq[i], 3, 6 + (i % 2) * 5);
        lv_obj_set_style_radius(s_home.island_eq[i], 2, 0);
        lv_obj_set_style_bg_color(s_home.island_eq[i], eq_col[i], 0);
        lv_obj_set_style_bg_opa(s_home.island_eq[i], LV_OPA_COVER, 0);
        lv_obj_align(s_home.island_eq[i], LV_ALIGN_TOP_RIGHT, -22 + i * 5, 8);

        lv_anim_t a_eq;
        lv_anim_init(&a_eq);
        lv_anim_set_var(&a_eq, s_home.island_eq[i]);
        lv_anim_set_exec_cb(&a_eq, anim_h_cb);
        lv_anim_set_values(&a_eq, 4, 13 - (i % 2) * 2);
        lv_anim_set_duration(&a_eq, eq_dur[i]);
        lv_anim_set_reverse_duration(&a_eq, eq_dur[i]);
        lv_anim_set_delay(&a_eq, i * 110);
        lv_anim_set_repeat_count(&a_eq, LV_ANIM_REPEAT_INFINITE);
        lv_anim_start(&a_eq);
    }

    /* Expanded Live Activity: Page Switcher + Detail + Music Bar + 3 Action Pills */
    lv_obj_t *pg_pill = lv_obj_create(island);
    lv_obj_remove_style_all(pg_pill);
    lv_obj_set_size(pg_pill, 72, 20);
    lv_obj_align(pg_pill, LV_ALIGN_TOP_RIGHT, -36, 7);
    lv_obj_set_style_bg_color(pg_pill, lv_color_hex(0x2C2C2E), 0);
    lv_obj_set_style_bg_opa(pg_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(pg_pill, 10, 0);
    lv_obj_add_flag(pg_pill, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(pg_pill, island_page_click_cb, LV_EVENT_CLICKED, NULL);
    s_home.island_page_pill = pg_pill;
    s_home.island_page_lbl = label_create(pg_pill, "Hub  [↑]", &lv_font_montserrat_12, lv_color_hex(0xE5E5EA));
    lv_obj_center(s_home.island_page_lbl);
    lv_obj_add_flag(pg_pill, LV_OBJ_FLAG_HIDDEN);

    s_home.island_detail = label_create(island, "Misi: 2 Soal Coding (+50 XP)",
                                        LV_FONT_DEFAULT, lv_color_hex(0x98989D));
    lv_obj_align(s_home.island_detail, LV_ALIGN_TOP_MID, 0, 34);
    lv_obj_add_flag(s_home.island_detail, LV_OBJ_FLAG_HIDDEN);

    s_home.island_music_bar = lv_bar_create(island);
    lv_obj_set_size(s_home.island_music_bar, 320, 4);
    lv_obj_align(s_home.island_music_bar, LV_ALIGN_TOP_MID, 0, 56);
    lv_bar_set_range(s_home.island_music_bar, 0, 100);
    lv_bar_set_value(s_home.island_music_bar, 30, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_home.island_music_bar, lv_color_hex(0x3A3A3C), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_home.island_music_bar, C_MINT, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_home.island_music_bar, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(s_home.island_music_bar, 2, LV_PART_INDICATOR);
    lv_obj_add_flag(s_home.island_music_bar, LV_OBJ_FLAG_HIDDEN);

    s_home.island_actions = lv_obj_create(island);
    lv_obj_remove_style_all(s_home.island_actions);
    lv_obj_set_size(s_home.island_actions, 348, 44);
    lv_obj_align(s_home.island_actions, LV_ALIGN_BOTTOM_MID, 0, -6);
    lv_obj_remove_flag(s_home.island_actions, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_home.island_actions, LV_OBJ_FLAG_OVERFLOW_VISIBLE);

    const int ib_x[3] = {4, 118, 242};
    const int ib_w[3] = {106, 114, 102};
    static const char *ib_def[3] = {"Flashcard", "Tanya AI", "Fokus 25m"};
    for (int i = 0; i < 3; ++i) {
        lv_obj_t *btn = lv_obj_create(s_home.island_actions);
        lv_obj_remove_style_all(btn);
        lv_obj_set_pos(btn, ib_x[i], 6);
        lv_obj_set_size(btn, ib_w[i], 32);
        lv_obj_set_style_bg_color(btn, (i == 2) ? C_BLUE : lv_color_hex(0x2C2C2E), 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(btn, 16, 0);
        lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(btn, island_btn_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_home.island_btns[i] = btn;
        s_home.island_btn_lbls[i] = label_create(btn, ib_def[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(s_home.island_btn_lbls[i]);
    }

    lv_obj_add_flag(s_home.island_actions, LV_OBJ_FLAG_HIDDEN);
    s_home.island_focus = 0;
    s_home.island_page = 0;
    s_home.music_track = 0;
    s_home.music_prog = 30;
    s_home.music_playing = false;
    s_home.pomo_running = false;
    s_home.pomo_sec = 0;
    s_home.island_toasting = false;

    snprintf(s_home.class_level, sizeof(s_home.class_level), "SMA-10");
    island_clock_update();
    if (!s_home.clock_timer) {
        s_home.clock_timer = lv_timer_create(island_clock_timer_cb, 1000, NULL);
    }

    /* Top Right: Authentic iPhone Status Cluster (Tap to open iOS Control Center!) */
    lv_obj_t *status_hit = lv_obj_create(screen);
    s_home.status_hit = status_hit;
    lv_obj_remove_style_all(status_hit);
    lv_obj_set_size(status_hit, 86, 34);
    lv_obj_set_style_radius(status_hit, 12, 0);
    lv_obj_align(status_hit, LV_ALIGN_TOP_RIGHT, -8, 6);
    lv_obj_add_flag(status_hit, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(status_hit, status_cluster_click_cb, LV_EVENT_CLICKED, NULL);

    s_home.wifi_icon = label_create(status_hit, LV_SYMBOL_WIFI, LV_FONT_DEFAULT, C_TEXT);
    lv_obj_align(s_home.wifi_icon, LV_ALIGN_LEFT_MID, 6, 0);

    /* iOS Battery Pill body */
    s_home.battery_icon = lv_obj_create(status_hit);
    lv_obj_remove_style_all(s_home.battery_icon);
    lv_obj_set_size(s_home.battery_icon, 34, 17);
    lv_obj_align(s_home.battery_icon, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_set_style_bg_color(s_home.battery_icon, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_home.battery_icon, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_home.battery_icon, 5, 0);
    lv_obj_remove_flag(s_home.battery_icon, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(s_home.battery_icon, LV_OBJ_FLAG_CLICKABLE);

    /* Tiny iOS Battery terminal nub on right */
    lv_obj_t *bat_nub = lv_obj_create(status_hit);
    lv_obj_remove_style_all(bat_nub);
    lv_obj_set_size(bat_nub, 2, 7);
    lv_obj_align(bat_nub, LV_ALIGN_RIGHT_MID, -6, 0);
    lv_obj_set_style_bg_color(bat_nub, lv_color_hex(0x8E8E93), 0);
    lv_obj_set_style_bg_opa(bat_nub, LV_OPA_80, 0);
    lv_obj_set_style_radius(bat_nub, 1, 0);

    s_home.battery_text = label_create(s_home.battery_icon, "85", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(s_home.battery_text);

    /* Center: 4 Clean Elevated iOS App Squircle Cards */
    for (int i = 0; i < 4; ++i) {
        lv_obj_t *card = card_create(screen, 16 + i * 114, 58, 104, 134);
        lv_obj_set_style_radius(card, 24, 0);
        lv_obj_set_style_pad_all(card, 10, 0);
        lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(card, home_card_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_home.cards[i] = card;

        /* Authentic iOS Squircle App Icon with vertical gradient */
        lv_obj_t *icon_box = lv_obj_create(card);
        lv_obj_remove_style_all(icon_box);
        lv_obj_set_size(icon_box, 58, 58);
        style_glossy_3d_btn(icon_box, top_bg[i], bot_bg[i], btn_sh[i], 16, 0);
        lv_obj_set_style_pad_all(icon_box, 0, 0);
        lv_obj_align(icon_box, LV_ALIGN_TOP_MID, 0, 8);
        lv_obj_t *icon = icons[i] ? label_create(icon_box, icons[i], FONT_28, C_PURE_WHITE) :
                                  microphone_icon(icon_box);
        lv_obj_center(icon);

        lv_obj_t *name = label_create(card, names[i], LV_FONT_DEFAULT, C_TEXT);
        lv_obj_align(name, LV_ALIGN_BOTTOM_MID, 0, -10);

        /* Subtle colored iOS indicator bar under title */
        lv_obj_t *pill_ind = lv_obj_create(card);
        lv_obj_remove_style_all(pill_ind);
        lv_obj_set_size(pill_ind, 22, 3);
        lv_obj_set_style_radius(pill_ind, 2, 0);
        lv_obj_set_style_bg_color(pill_ind, bot_bg[i], 0);
        lv_obj_set_style_bg_opa(pill_ind, LV_OPA_70, 0);
        lv_obj_align(pill_ind, LV_ALIGN_BOTTOM_MID, 0, -2);
    }

    /* Contextual iOS Caption Line */
    s_home.search_pill = NULL;
    s_home.caption = label_create(screen, "Belajar  -  Baca materi & rangkuman KKA",
                                  LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_home.caption, LV_ALIGN_TOP_MID, 0, 202);
    s_home.quick_hint = label_create(screen, "", &lv_font_montserrat_12, C_MUTED);
    lv_obj_align(s_home.quick_hint, LV_ALIGN_TOP_MID, 0, 223);

    /* Bottom: Floating iOS Liquid Glass Dock Tray */
    lv_obj_t *dock_tray = lv_obj_create(screen);
    lv_obj_remove_style_all(dock_tray);
    lv_obj_add_style(dock_tray, &s_style_dock, 0);
    lv_obj_set_size(dock_tray, 284, 60);
    lv_obj_set_pos(dock_tray, 98, 242);
    lv_obj_set_style_radius(dock_tray, 30, 0);
    lv_obj_remove_flag(dock_tray, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(dock_tray, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    s_home.dock_tray = dock_tray;

    static const char *dock_icons[2] = {LV_SYMBOL_CHARGE, LV_SYMBOL_SETTINGS};
    static const char *dock_names[2] = {"Profil", "Pengaturan"};
    const lv_color_t d_top[2] = {lv_color_hex(0x30D158), lv_color_hex(0x8E8E93)};
    const lv_color_t d_bot[2] = {lv_color_hex(0x00A86B), lv_color_hex(0x636366)};
    for (int i = 0; i < 2; ++i) {
        lv_obj_t *dock = lv_obj_create(dock_tray);
        lv_obj_remove_style_all(dock);
        lv_obj_add_style(dock, &s_style_surface, 0);
        lv_obj_set_pos(dock, 12 + i * 136, 9);
        lv_obj_set_size(dock, 124, 40);
        lv_obj_set_style_radius(dock, 20, 0);
        lv_obj_remove_flag(dock, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(dock, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(dock, home_card_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)(4 + i));
        s_home.cards[4 + i] = dock;

        lv_obj_t *ic_badge = lv_obj_create(dock);
        lv_obj_remove_style_all(ic_badge);
        lv_obj_set_size(ic_badge, 28, 28);
        style_glossy_3d_btn(ic_badge, d_top[i], d_bot[i], d_bot[i], 9, 0);
        lv_obj_set_style_pad_all(ic_badge, 0, 0);
        lv_obj_align(ic_badge, LV_ALIGN_LEFT_MID, 7, 0);
        lv_obj_t *ic = label_create(ic_badge, dock_icons[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(ic);

        lv_obj_t *dl = label_create(dock, dock_names[i], &lv_font_montserrat_12, C_TEXT);
        lv_obj_align(dl, LV_ALIGN_LEFT_MID, 44, 0);
    }

    /* Global Interactive iPhone Home Indicator (clean centered bar: tap to go Home / Spotlight) */
    lv_obj_t *bar_hit = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(bar_hit);
    lv_obj_set_size(bar_hit, UI_WIDTH, 16);
    lv_obj_align(bar_hit, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(bar_hit, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(bar_hit, home_bar_click_cb, LV_EVENT_CLICKED, NULL);
    s_home.home_bar_hit = bar_hit;

    lv_obj_t *home_bar = lv_obj_create(bar_hit);
    lv_obj_remove_style_all(home_bar);
    lv_obj_set_size(home_bar, 110, 4);
    lv_obj_align(home_bar, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_set_style_radius(home_bar, 2, 0);
    lv_obj_set_style_bg_color(home_bar, lv_color_hex(0x8E8E93), 0);
    lv_obj_set_style_bg_opa(home_bar, LV_OPA_50, 0);
    lv_obj_clear_flag(home_bar, LV_OBJ_FLAG_CLICKABLE);
    s_home.home_bar = home_bar;
    lv_obj_add_flag(bar_hit, LV_OBJ_FLAG_HIDDEN);

    /* iOS Spotlight Search Overlay (pops smoothly over Home!) */
    s_home.spot_overlay = card_create(screen, 18, 16, 444, 286);
    lv_obj_set_style_radius(s_home.spot_overlay, 24, 0);
    lv_obj_set_style_pad_all(s_home.spot_overlay, 12, 0);
    lv_obj_add_flag(s_home.spot_overlay, LV_OBJ_FLAG_OVERFLOW_VISIBLE);

    lv_obj_t *spot_bar = lv_obj_create(s_home.spot_overlay);
    lv_obj_remove_style_all(spot_bar);
    lv_obj_add_style(spot_bar, &s_style_surface, 0);
    lv_obj_set_pos(spot_bar, 0, 0);
    lv_obj_set_size(spot_bar, 344, 34);
    lv_obj_set_style_radius(spot_bar, 17, 0);
    s_home.spot_query_lbl = label_create(spot_bar, LV_SYMBOL_EYE_OPEN "  Spotlight: Semua", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_align(s_home.spot_query_lbl, LV_ALIGN_LEFT_MID, 12, 0);

    lv_obj_t *spot_cancel = lv_obj_create(s_home.spot_overlay);
    lv_obj_remove_style_all(spot_cancel);
    lv_obj_set_pos(spot_cancel, 352, 0);
    lv_obj_set_size(spot_cancel, 68, 34);
    lv_obj_add_flag(spot_cancel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(spot_cancel, spot_close_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *sc_lbl = label_create(spot_cancel, "Batal", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_center(sc_lbl);

    static const char *chip_names[4] = {"Semua", "Materi", "Kuis", "Alat"};
    for (int c = 0; c < 4; ++c) {
        s_home.spot_chips[c] = lv_obj_create(s_home.spot_overlay);
        lv_obj_remove_style_all(s_home.spot_chips[c]);
        lv_obj_add_style(s_home.spot_chips[c], &s_style_surface, 0);
        lv_obj_set_pos(s_home.spot_chips[c], c * 106, 42);
        lv_obj_set_size(s_home.spot_chips[c], 98, 28);
        lv_obj_set_style_radius(s_home.spot_chips[c], 14, 0);
        lv_obj_add_flag(s_home.spot_chips[c], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_home.spot_chips[c], spot_chip_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)c);
        lv_obj_t *cl = label_create(s_home.spot_chips[c], chip_names[c], LV_FONT_DEFAULT, C_TEXT);
        lv_obj_center(cl);
    }

    for (int r = 0; r < 4; ++r) {
        s_home.spot_rows[r] = lv_obj_create(s_home.spot_overlay);
        lv_obj_remove_style_all(s_home.spot_rows[r]);
        lv_obj_add_style(s_home.spot_rows[r], &s_style_surface, 0);
        lv_obj_set_pos(s_home.spot_rows[r], 2, 80 + r * 46);
        lv_obj_set_size(s_home.spot_rows[r], 414, 38);
        lv_obj_set_style_radius(s_home.spot_rows[r], 12, 0);
        lv_obj_add_flag(s_home.spot_rows[r], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_home.spot_rows[r], spot_row_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)r);
        s_home.spot_labels[r] = label_create(s_home.spot_rows[r], "", LV_FONT_DEFAULT, C_TEXT);
        lv_obj_align(s_home.spot_labels[r], LV_ALIGN_LEFT_MID, 12, 0);
        s_home.spot_sub[r] = label_create(s_home.spot_rows[r], "", LV_FONT_DEFAULT, C_MUTED);
        lv_obj_align(s_home.spot_sub[r], LV_ALIGN_RIGHT_MID, -12, 0);
    }
    s_home.spot_cat = 0;
    s_home.spot_focus = 0;
    s_home.spot_open = false;
    lv_obj_add_flag(s_home.spot_overlay, LV_OBJ_FLAG_HIDDEN);

    /* iOS Control Center Panel (Dual Slider: Brightness + Volume + StandBy Lock!) */
    s_home.cc_overlay = lv_obj_create(screen);
    lv_obj_remove_style_all(s_home.cc_overlay);
    lv_obj_set_pos(s_home.cc_overlay, 92, 44);
    lv_obj_set_size(s_home.cc_overlay, 376, 198);
    lv_obj_set_style_bg_color(s_home.cc_overlay, lv_color_hex(0x141416), 0);
    lv_obj_set_style_bg_opa(s_home.cc_overlay, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_home.cc_overlay, 26, 0);
    lv_obj_set_style_border_color(s_home.cc_overlay, lv_color_hex(0x38383A), 0);
    lv_obj_set_style_border_width(s_home.cc_overlay, 1, 0);
    lv_obj_set_style_shadow_color(s_home.cc_overlay, C_ISLAND, 0);
    lv_obj_set_style_shadow_opa(s_home.cc_overlay, LV_OPA_50, 0);
    lv_obj_set_style_shadow_width(s_home.cc_overlay, 24, 0);
    lv_obj_set_style_shadow_offset_y(s_home.cc_overlay, 8, 0);
    lv_obj_set_style_pad_all(s_home.cc_overlay, 12, 0);
    lv_obj_remove_flag(s_home.cc_overlay, LV_OBJ_FLAG_SCROLLABLE);

    /* Left 2x2 Connectivity & Mode Tiles (Wi-Fi, MQTT, Tema, Fokus) */
    lv_obj_t *cc_grid = lv_obj_create(s_home.cc_overlay);
    lv_obj_remove_style_all(cc_grid);
    lv_obj_set_pos(cc_grid, 0, 0);
    lv_obj_set_size(cc_grid, 144, 174);
    lv_obj_set_style_bg_color(cc_grid, lv_color_hex(0x242426), 0);
    lv_obj_set_style_bg_opa(cc_grid, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(cc_grid, 20, 0);
    lv_obj_remove_flag(cc_grid, LV_OBJ_FLAG_SCROLLABLE);

    static const char *cc_syms[4] = {LV_SYMBOL_WIFI, LV_SYMBOL_REFRESH, LV_SYMBOL_EYE_OPEN, LV_SYMBOL_CHARGE};
    static const char *cc_txts[4] = {"Wi-Fi", "MQTT", "Light", "Fokus"};
    const lv_color_t cc_cols[4] = {C_BLUE, C_MINT, lv_color_hex(0xAF52DE), lv_color_hex(0x3A3A3C)};
    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        lv_obj_t *t = lv_obj_create(cc_grid);
        lv_obj_remove_style_all(t);
        lv_obj_set_pos(t, 12 + col * 64, 10 + row * 82);
        lv_obj_set_size(t, 54, 54);
        lv_obj_set_style_bg_color(t, cc_cols[i], 0);
        lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(t, LV_RADIUS_CIRCLE, 0);
        lv_obj_add_flag(t, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(t, cc_tile_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_home.cc_btns[i] = t;
        lv_obj_t *ic = label_create(t, cc_syms[i], FONT_20, C_PURE_WHITE);
        lv_obj_center(ic);
        lv_obj_t *tl = label_create(cc_grid, cc_txts[i], &lv_font_montserrat_12, lv_color_hex(0xE5E5EA));
        lv_obj_set_width(tl, 54);
        lv_obj_set_style_text_align(tl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(tl, 12 + col * 64, 68 + row * 82);
        if (i == 2) s_home.cc_theme_lbl = tl;
        if (i == 3) { s_home.cc_pomo_btn = t; s_home.cc_pomo_lbl = tl; }
    }

    /* Slider 1 (idx 4): Vertical iOS Brightness Pill Slider */
    lv_obj_t *br_box = lv_obj_create(s_home.cc_overlay);
    lv_obj_remove_style_all(br_box);
    lv_obj_set_pos(br_box, 154, 0);
    lv_obj_set_size(br_box, 58, 174);
    lv_obj_set_style_bg_color(br_box, lv_color_hex(0x2C2C2E), 0);
    lv_obj_set_style_bg_opa(br_box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(br_box, 20, 0);
    lv_obj_add_flag(br_box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(br_box, cc_tile_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)4);
    lv_obj_remove_flag(br_box, LV_OBJ_FLAG_SCROLLABLE);
    s_home.cc_btns[4] = br_box;

    s_home.cc_bright_bar = lv_bar_create(br_box);
    lv_obj_set_size(s_home.cc_bright_bar, 58, 174);
    lv_obj_center(s_home.cc_bright_bar);
    lv_bar_set_range(s_home.cc_bright_bar, 0, 100);
    lv_bar_set_value(s_home.cc_bright_bar, 100, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_home.cc_bright_bar, lv_color_hex(0x2C2C2E), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_home.cc_bright_bar, C_PURE_WHITE, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s_home.cc_bright_bar, LV_OPA_90, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_home.cc_bright_bar, 20, LV_PART_MAIN);
    lv_obj_set_style_radius(s_home.cc_bright_bar, 20, LV_PART_INDICATOR);
    lv_obj_clear_flag(s_home.cc_bright_bar, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *b_ic = label_create(br_box, LV_SYMBOL_IMAGE, FONT_20, lv_color_hex(0x1C1C1E));
    lv_obj_align(b_ic, LV_ALIGN_BOTTOM_MID, 0, -28);
    s_home.cc_bright_lbl = label_create(br_box, "100%", &lv_font_montserrat_12, lv_color_hex(0x1C1C1E));
    lv_obj_align(s_home.cc_bright_lbl, LV_ALIGN_BOTTOM_MID, 0, -10);

    /* Slider 2 (idx 5): Vertical iOS Volume Pill Slider */
    lv_obj_t *vol_box = lv_obj_create(s_home.cc_overlay);
    lv_obj_remove_style_all(vol_box);
    lv_obj_set_pos(vol_box, 222, 0);
    lv_obj_set_size(vol_box, 58, 174);
    lv_obj_set_style_bg_color(vol_box, lv_color_hex(0x2C2C2E), 0);
    lv_obj_set_style_bg_opa(vol_box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vol_box, 20, 0);
    lv_obj_add_flag(vol_box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(vol_box, cc_tile_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)5);
    lv_obj_remove_flag(vol_box, LV_OBJ_FLAG_SCROLLABLE);
    s_home.cc_btns[5] = vol_box;

    s_home.cc_vol_bar = lv_bar_create(vol_box);
    lv_obj_set_size(s_home.cc_vol_bar, 58, 174);
    lv_obj_center(s_home.cc_vol_bar);
    lv_bar_set_range(s_home.cc_vol_bar, 0, 100);
    lv_bar_set_value(s_home.cc_vol_bar, 80, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_home.cc_vol_bar, lv_color_hex(0x2C2C2E), LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_home.cc_vol_bar, C_PURE_WHITE, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(s_home.cc_vol_bar, LV_OPA_90, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_home.cc_vol_bar, 20, LV_PART_MAIN);
    lv_obj_set_style_radius(s_home.cc_vol_bar, 20, LV_PART_INDICATOR);
    lv_obj_clear_flag(s_home.cc_vol_bar, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *v_ic = label_create(vol_box, LV_SYMBOL_VOLUME_MAX, FONT_20, lv_color_hex(0x1C1C1E));
    lv_obj_align(v_ic, LV_ALIGN_BOTTOM_MID, 0, -28);
    s_home.cc_vol_lbl = label_create(vol_box, "80%", &lv_font_montserrat_12, lv_color_hex(0x1C1C1E));
    lv_obj_align(s_home.cc_vol_lbl, LV_ALIGN_BOTTOM_MID, 0, -10);

    /* Right Column: StandBy Lock Button (idx 6) + Close Tile (idx 7) */
    lv_obj_t *cc_lock = lv_obj_create(s_home.cc_overlay);
    lv_obj_remove_style_all(cc_lock);
    lv_obj_set_pos(cc_lock, 290, 0);
    lv_obj_set_size(cc_lock, 62, 108);
    lv_obj_set_style_bg_color(cc_lock, lv_color_hex(0x2C2C2E), 0);
    lv_obj_set_style_bg_opa(cc_lock, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(cc_lock, 20, 0);
    lv_obj_add_flag(cc_lock, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(cc_lock, cc_tile_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)6);
    s_home.cc_btns[6] = cc_lock;
    lv_obj_t *cs_ic = label_create(cc_lock, LV_SYMBOL_POWER, FONT_28, C_YELLOW);
    lv_obj_align(cs_ic, LV_ALIGN_CENTER, 0, -12);
    lv_obj_t *cs_lb = label_create(cc_lock, "StandBy", &lv_font_montserrat_12, lv_color_hex(0xE5E5EA));
    lv_obj_align(cs_lb, LV_ALIGN_BOTTOM_MID, 0, -14);

    lv_obj_t *cc_cl = lv_obj_create(s_home.cc_overlay);
    lv_obj_remove_style_all(cc_cl);
    lv_obj_set_pos(cc_cl, 290, 120);
    lv_obj_set_size(cc_cl, 62, 54);
    lv_obj_set_style_bg_color(cc_cl, C_RED, 0);
    lv_obj_set_style_bg_opa(cc_cl, LV_OPA_90, 0);
    lv_obj_set_style_radius(cc_cl, 18, 0);
    lv_obj_add_flag(cc_cl, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(cc_cl, cc_tile_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)7);
    s_home.cc_btns[7] = cc_cl;
    lv_obj_t *cl_ic = label_create(cc_cl, LV_SYMBOL_CLOSE, FONT_20, C_PURE_WHITE);
    lv_obj_center(cl_ic);

    s_home.cc_open = false;
    s_home.brightness = 100;
    lv_obj_add_flag(s_home.cc_overlay, LV_OBJ_FLAG_HIDDEN);

    /* Global Non-Clickable Screen Brightness Dimmer Overlay (Top Layer) */
    s_home.dim_overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_home.dim_overlay);
    lv_obj_set_size(s_home.dim_overlay, UI_WIDTH, UI_HEIGHT);
    lv_obj_set_style_bg_color(s_home.dim_overlay, C_ISLAND, 0);
    lv_obj_set_style_bg_opa(s_home.dim_overlay, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(s_home.dim_overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_home.dim_overlay, LV_OBJ_FLAG_SCROLLABLE);

    /* iOS StandBy / OLED Desk Lock Screen (2-Widget Landscape iPhone 16 Pro Style) */
    s_home.standby_overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_home.standby_overlay);
    lv_obj_set_size(s_home.standby_overlay, UI_WIDTH, UI_HEIGHT);
    lv_obj_set_style_bg_color(s_home.standby_overlay, C_ISLAND, 0);
    lv_obj_set_style_bg_opa(s_home.standby_overlay, LV_OPA_COVER, 0);
    lv_obj_add_flag(s_home.standby_overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_home.standby_overlay, standby_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_remove_flag(s_home.standby_overlay, LV_OBJ_FLAG_SCROLLABLE);

    /* Subtle ambient OLED glow behind widgets */
    lv_obj_t *sb_glow = lv_obj_create(s_home.standby_overlay);
    lv_obj_remove_style_all(sb_glow);
    lv_obj_set_size(sb_glow, 220, 220);
    lv_obj_align(sb_glow, LV_ALIGN_RIGHT_MID, -10, -10);
    lv_obj_set_style_radius(sb_glow, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(sb_glow, C_BLUE, 0);
    lv_obj_set_style_bg_opa(sb_glow, LV_OPA_10, 0);
    lv_obj_clear_flag(sb_glow, LV_OBJ_FLAG_CLICKABLE);

    /* Left StandBy Widget: Apple Calendar + Big Clock + Status */
    lv_obj_t *sb_left = lv_obj_create(s_home.standby_overlay);
    lv_obj_remove_style_all(sb_left);
    lv_obj_set_pos(sb_left, 16, 22);
    lv_obj_set_size(sb_left, 218, 250);
    lv_obj_set_style_bg_color(sb_left, lv_color_hex(0x111114), 0);
    lv_obj_set_style_bg_opa(sb_left, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(sb_left, lv_color_hex(0x28282E), 0);
    lv_obj_set_style_border_width(sb_left, 1, 0);
    lv_obj_set_style_radius(sb_left, 28, 0);
    lv_obj_set_style_pad_all(sb_left, 18, 0);
    lv_obj_clear_flag(sb_left, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(sb_left, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *sb_cal_pill = lv_obj_create(sb_left);
    lv_obj_remove_style_all(sb_cal_pill);
    lv_obj_set_size(sb_cal_pill, 114, 24);
    lv_obj_align(sb_cal_pill, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(sb_cal_pill, lv_color_hex(0x3A1618), 0);
    lv_obj_set_style_bg_opa(sb_cal_pill, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(sb_cal_pill, 12, 0);
    s_home.standby_date = label_create(sb_cal_pill, "Sel, 15 Des", &lv_font_montserrat_12, lv_color_hex(0xFF453A));
    lv_obj_center(s_home.standby_date);

    s_home.standby_time = label_create(sb_left, "17:56", FONT_40, lv_color_hex(0xFFF8EC));
    lv_obj_set_pos(s_home.standby_time, 0, 56);

    s_home.standby_sec = label_create(sb_left, ":00", FONT_20, C_YELLOW);
    lv_obj_set_pos(s_home.standby_sec, 114, 72);

    lv_obj_t *sb_streak = label_create(sb_left, LV_SYMBOL_CHARGE "  Streak 4 Hari  •  SMA-10", &lv_font_montserrat_12, lv_color_hex(0x98989D));
    lv_obj_align(sb_streak, LV_ALIGN_BOTTOM_LEFT, 0, -38);

    /* Bottom status pills inside Left Widget */
    lv_obj_t *sb_wifi = lv_obj_create(sb_left);
    lv_obj_remove_style_all(sb_wifi);
    lv_obj_set_size(sb_wifi, 92, 24);
    lv_obj_align(sb_wifi, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_color(sb_wifi, lv_color_hex(0x1C1C1E), 0);
    lv_obj_set_style_bg_opa(sb_wifi, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(sb_wifi, 12, 0);
    lv_obj_t *sbw_l = label_create(sb_wifi, LV_SYMBOL_WIFI " Online", &lv_font_montserrat_12, C_MINT);
    lv_obj_center(sbw_l);

    lv_obj_t *sb_bat = lv_obj_create(sb_left);
    lv_obj_remove_style_all(sb_bat);
    lv_obj_set_size(sb_bat, 64, 24);
    lv_obj_align(sb_bat, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_set_style_bg_color(sb_bat, lv_color_hex(0x193822), 0);
    lv_obj_set_style_bg_opa(sb_bat, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(sb_bat, 12, 0);
    s_home.standby_bat = label_create(sb_bat, "85%", &lv_font_montserrat_12, C_MINT);
    lv_obj_center(s_home.standby_bat);

    /* Right StandBy Widget: Apple Fitness Activity Rings + 3-Col Legend */
    lv_obj_t *sb_right = lv_obj_create(s_home.standby_overlay);
    lv_obj_remove_style_all(sb_right);
    lv_obj_set_pos(sb_right, 246, 22);
    lv_obj_set_size(sb_right, 218, 250);
    lv_obj_set_style_bg_color(sb_right, lv_color_hex(0x111114), 0);
    lv_obj_set_style_bg_opa(sb_right, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(sb_right, lv_color_hex(0x28282E), 0);
    lv_obj_set_style_border_width(sb_right, 1, 0);
    lv_obj_set_style_radius(sb_right, 28, 0);
    lv_obj_set_style_pad_all(sb_right, 14, 0);
    lv_obj_clear_flag(sb_right, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(sb_right, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *sb_rhdr = label_create(sb_right, "TARGET HARIAN", &lv_font_montserrat_12, lv_color_hex(0x8E8E93));
    lv_obj_align(sb_rhdr, LV_ALIGN_TOP_MID, 0, 0);

    const lv_color_t sb_ring_col[3] = {lv_color_hex(0xFF2D55), lv_color_hex(0x34C759), lv_color_hex(0x0A84FF)};
    const int sb_ring_sz[3]  = {122, 94, 66};
    const int sb_ring_val[3] = {75, 82, 65};
    for (int r = 0; r < 3; ++r) {
        lv_obj_t *arc = lv_arc_create(sb_right);
        lv_obj_set_size(arc, sb_ring_sz[r], sb_ring_sz[r]);
        lv_obj_align(arc, LV_ALIGN_CENTER, 0, -6);
        lv_arc_set_rotation(arc, 270);
        lv_arc_set_bg_angles(arc, 0, 360);
        lv_arc_set_value(arc, sb_ring_val[r]);
        lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
        lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_arc_width(arc, 10, LV_PART_MAIN);
        lv_obj_set_style_arc_width(arc, 10, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(arc, sb_ring_col[r], LV_PART_MAIN);
        lv_obj_set_style_arc_opa(arc, LV_OPA_20, LV_PART_MAIN);
        lv_obj_set_style_arc_color(arc, sb_ring_col[r], LV_PART_INDICATOR);
    }

    static const char *sb_leg_v[3] = {"75%", "82%", "65%"};
    static const char *sb_leg_n[3] = {"Belajar", "Kuis", "Coding"};
    for (int i = 0; i < 3; ++i) {
        lv_obj_t *lv = label_create(sb_right, sb_leg_v[i], LV_FONT_DEFAULT, sb_ring_col[i]);
        lv_obj_set_width(lv, 60);
        lv_obj_set_style_text_align(lv, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(lv, 4 + i * 62, 178);

        lv_obj_t *ln = label_create(sb_right, sb_leg_n[i], &lv_font_montserrat_12, lv_color_hex(0x8E8E93));
        lv_obj_set_width(ln, 60);
        lv_obj_set_style_text_align(ln, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(ln, 4 + i * 62, 198);
    }

    lv_obj_t *sb_hint = label_create(s_home.standby_overlay, "Tekan tombol apa saja / tap untuk membuka", &lv_font_montserrat_12, lv_color_hex(0x636366));
    lv_obj_align(sb_hint, LV_ALIGN_BOTTOM_MID, 0, -16);
    s_home.standby_open = false;
    lv_obj_add_flag(s_home.standby_overlay, LV_OBJ_FLAG_HIDDEN);

    /* Mode Offline Flashcard Overlay (Top Layer, 100% works without Wi-Fi!) */
    s_home.flash_overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_home.flash_overlay);
    lv_obj_add_style(s_home.flash_overlay, &s_style_screen, 0);
    lv_obj_set_size(s_home.flash_overlay, UI_WIDTH, UI_HEIGHT);
    lv_obj_remove_flag(s_home.flash_overlay, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *fc_back = lv_obj_create(s_home.flash_overlay);
    lv_obj_remove_style_all(fc_back);
    lv_obj_add_style(fc_back, &s_style_card, 0);
    lv_obj_set_pos(fc_back, 14, 10);
    lv_obj_set_size(fc_back, 76, 30);
    lv_obj_set_style_radius(fc_back, 15, 0);
    lv_obj_set_style_pad_all(fc_back, 0, 0);
    lv_obj_add_flag(fc_back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(fc_back, flash_close_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fcb_lbl = label_create(fc_back, LV_SYMBOL_LEFT " Tutup", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_center(fcb_lbl);

    lv_obj_t *fc_title = label_create(s_home.flash_overlay, "FLASHCARD OFFLINE", FONT_20, C_TEXT);
    lv_obj_align(fc_title, LV_ALIGN_TOP_MID, 14, 14);

    s_home.flash_counter = label_create(s_home.flash_overlay, "PYTHON  •  Kartu 1/8", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_home.flash_counter, LV_ALIGN_TOP_MID, 0, 48);

    s_home.flash_card = card_create(s_home.flash_overlay, 26, 72, 428, 174);
    lv_obj_set_style_radius(s_home.flash_card, 22, 0);
    lv_obj_add_flag(s_home.flash_card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_home.flash_card, flash_flip_click_cb, LV_EVENT_CLICKED, NULL);

    s_home.flash_tag = label_create(s_home.flash_card, "PERTANYAAN  (Tap / A: Balik)", &lv_font_montserrat_12, C_BLUE);
    lv_obj_align(s_home.flash_tag, LV_ALIGN_TOP_MID, 0, 4);

    s_home.flash_text = label_create(s_home.flash_card, "", FONT_20, C_TEXT);
    lv_label_set_long_mode(s_home.flash_text, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_home.flash_text, 386);
    lv_obj_set_style_text_align(s_home.flash_text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_home.flash_text, LV_ALIGN_CENTER, 0, 8);

    /* Flashcard Bottom Controls: Prev | Balik Kartu | Next */
    lv_obj_t *fc_prev = card_create(s_home.flash_overlay, 26, 260, 108, 38);
    lv_obj_set_style_radius(fc_prev, 19, 0);
    lv_obj_set_style_pad_all(fc_prev, 0, 0);
    lv_obj_add_flag(fc_prev, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(fc_prev, flash_prev_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fcp_l = label_create(fc_prev, LV_SYMBOL_LEFT " Prev", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_center(fcp_l);

    lv_obj_t *fc_flip = lv_obj_create(s_home.flash_overlay);
    lv_obj_remove_style_all(fc_flip);
    lv_obj_set_pos(fc_flip, 148, 260);
    lv_obj_set_size(fc_flip, 184, 38);
    style_chunky_btn(fc_flip, C_BLUE, C_BLUE_DARK, 19);
    lv_obj_add_flag(fc_flip, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(fc_flip, flash_flip_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fcf_l = label_create(fc_flip, LV_SYMBOL_REFRESH "  Balik Kartu", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(fcf_l);

    lv_obj_t *fc_next = card_create(s_home.flash_overlay, 346, 260, 108, 38);
    lv_obj_set_style_radius(fc_next, 19, 0);
    lv_obj_set_style_pad_all(fc_next, 0, 0);
    lv_obj_add_flag(fc_next, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(fc_next, flash_next_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fcn_l = label_create(fc_next, "Next " LV_SYMBOL_RIGHT, LV_FONT_DEFAULT, C_TEXT);
    lv_obj_center(fcn_l);

    s_home.flash_idx = 0;
    s_home.flash_flipped = false;
    s_home.flash_open = false;
    lv_obj_add_flag(s_home.flash_overlay, LV_OBJ_FLAG_HIDDEN);

    s_home.focus = 0;
    update_home_focus();
}

/* Build the paged learning screen (480x320). */
static void create_belajar(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_BELAJAR] = screen;
    s_belajar.screen = screen;
    header_create(screen, "BELAJAR", NULL, true);

    s_belajar.catalog = lv_obj_create(screen);
    lv_obj_remove_style_all(s_belajar.catalog);
    lv_obj_set_pos(s_belajar.catalog, 0, UI_HEADER_HEIGHT);
    lv_obj_set_size(s_belajar.catalog, UI_WIDTH, UI_HEIGHT - UI_HEADER_HEIGHT);
    lv_obj_remove_flag(s_belajar.catalog, LV_OBJ_FLAG_SCROLLABLE);
    s_belajar.catalog_status = label_create(s_belajar.catalog,
        "Memuat katalog materi...", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_set_pos(s_belajar.catalog_status, 14, 6);

    /* Quick Offline Flashcard Pill inside Belajar Catalog */
    lv_obj_t *fc_btn = lv_obj_create(s_belajar.catalog);
    lv_obj_remove_style_all(fc_btn);
    lv_obj_set_pos(fc_btn, 306, 2);
    lv_obj_set_size(fc_btn, 160, 24);
    lv_obj_set_style_bg_color(fc_btn, C_BLUE, 0);
    lv_obj_set_style_bg_opa(fc_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(fc_btn, 12, 0);
    lv_obj_add_flag(fc_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(fc_btn, belajar_flash_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fc_bl = label_create(fc_btn, LV_SYMBOL_CHARGE " Flashcard Offline", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(fc_bl);
    for (int i = 0; i < UI_CATALOG_ROWS; ++i) {
        s_belajar.catalog_rows[i] = card_create(s_belajar.catalog, 14, 30 + i * 54, 452, 46);
        lv_obj_add_flag(s_belajar.catalog_rows[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_belajar.catalog_rows[i], belajar_row_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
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

    s_belajar.reader_page = lv_obj_create(s_belajar.reader);
    lv_obj_remove_style_all(s_belajar.reader_page);
    lv_obj_set_size(s_belajar.reader_page, lv_pct(100), lv_pct(100));
    lv_obj_set_scrollable(s_belajar.reader_page, false);

    lv_obj_t *card = card_create(s_belajar.reader_page, 14, 8, 452, 205);
    lv_obj_set_style_pad_all(card, 15, 0);
    s_belajar.title = label_create(card, "KKA • Kurikulum Nasional", FONT_20, C_BLUE);
    lv_obj_set_size(s_belajar.title, 420, 44);
    lv_label_set_long_mode(s_belajar.title, LV_LABEL_LONG_DOT);
    lv_obj_align(s_belajar.title, LV_ALIGN_TOP_LEFT, 0, 0);

    s_belajar.summary = label_create(card, "", READER_FONT, C_TEXT);
    lv_label_set_long_mode(s_belajar.summary, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_belajar.summary, READER_TEXT_WIDTH, READER_TEXT_HEIGHT);
    lv_obj_align(s_belajar.summary, LV_ALIGN_TOP_LEFT, 0, 52);
    lv_obj_set_style_text_line_space(s_belajar.summary, READER_LINE_SPACE, 0);

    s_belajar.illus_box = lv_obj_create(card);
    lv_obj_remove_style_all(s_belajar.illus_box);
    lv_obj_set_size(s_belajar.illus_box, 164, 126);
    lv_obj_align(s_belajar.illus_box, LV_ALIGN_TOP_RIGHT, 0, 49);
    lv_obj_set_style_radius(s_belajar.illus_box, 12, 0);
    lv_obj_set_style_border_width(s_belajar.illus_box, 1, 0);
    lv_obj_remove_flag(s_belajar.illus_box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_belajar.illus_box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_belajar.illus_box, belajar_action_click_cb, LV_EVENT_CLICKED,
                        (void *)(intptr_t)READER_IMAGE);

    s_belajar.action_menu = card_create(s_belajar.reader, 14, 8, 452, 246);
    lv_obj_set_style_pad_all(s_belajar.action_menu, 16, 0);
    lv_obj_t *menu_title = label_create(s_belajar.action_menu, "Aksi materi", FONT_20, C_TEXT);
    lv_obj_align(menu_title, LV_ALIGN_TOP_LEFT, 0, 1);

    const char *action_labels[] = {"Bacakan", "Tanya AI", "Simpan", "Video", "Gambar", "+25 XP"};
    for (int i = 0; i < READER_ACTION_COUNT; ++i) {
        lv_obj_t *action = lv_obj_create(s_belajar.action_menu);
        lv_obj_remove_style_all(action);
        lv_obj_set_size(action, 128, 56);
        lv_obj_set_pos(action, (i % 3) * 145, 45 + (i / 3) * 72);
        lv_obj_set_style_bg_color(action, i == READER_DONE ? C_MINT_SOFT : C_BLUE_SOFT, 0);
        lv_obj_set_style_bg_opa(action, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(action, 14, 0);
        lv_obj_add_flag(action, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_remove_flag(action, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_event_cb(action, belajar_action_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *label = label_create(action, action_labels[i], LV_FONT_DEFAULT, C_BLUE_DARK);
        lv_obj_center(label);
        s_belajar.actions[i] = action;
        if (i == READER_DONE) s_belajar.done_lbl = label;
    }
    lv_obj_add_flag(s_belajar.actions[READER_DONE], LV_OBJ_FLAG_HIDDEN);
    s_belajar.action_focus = -1;

    s_belajar.progress = lv_bar_create(s_belajar.reader_page);
    lv_obj_set_size(s_belajar.progress, 132, 5);
    lv_obj_set_style_bg_color(s_belajar.progress, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_belajar.progress, C_BLUE, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_belajar.progress, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_belajar.progress, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    lv_obj_set_pos(s_belajar.progress, 151, 236);

    lv_obj_t *left = label_create(s_belajar.reader_page, LV_SYMBOL_LEFT, FONT_20, C_BLUE);
    lv_obj_set_pos(left, 28, 226);
    lv_obj_set_clickable(left, true);
    lv_obj_add_event_cb(left, belajar_prev_click_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *right = label_create(s_belajar.reader_page, LV_SYMBOL_RIGHT, FONT_20, C_BLUE);
    lv_obj_set_pos(right, 298, 226);
    lv_obj_set_clickable(right, true);
    lv_obj_add_event_cb(right, belajar_next_click_cb, LV_EVENT_CLICKED, NULL);
    s_belajar.page = label_create(s_belajar.reader_page, "Halaman 1/1", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_belajar.page, 49, 228);

    lv_obj_t *shortcut = label_create(s_belajar.reader_page, LV_SYMBOL_DOWN "  Aksi materi",
                                      &lv_font_montserrat_12, C_BLUE_DARK);
    lv_obj_align(shortcut, LV_ALIGN_TOP_RIGHT, -16, 229);
    lv_obj_set_clickable(shortcut, true);
    lv_obj_set_ext_click_area(shortcut, 7);
    lv_obj_add_event_cb(shortcut, belajar_open_actions_cb, LV_EVENT_CLICKED, NULL);

    s_belajar.source = label_create(s_belajar.reader_page, "", &lv_font_montserrat_12, C_MUTED);
    lv_label_set_long_mode(s_belajar.source, LV_LABEL_LONG_DOT);
    lv_obj_set_width(s_belajar.source, 450);
    lv_obj_set_style_text_align(s_belajar.source, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_belajar.source, LV_ALIGN_BOTTOM_MID, 0, -7);

    s_belajar.controls = label_create(s_belajar.action_menu, "", &lv_font_montserrat_12, C_MUTED);
    lv_obj_align(s_belajar.controls, LV_ALIGN_BOTTOM_MID, 0, -6);
    belajar_update_actions();

    /* Fullscreen iOS Theater Video Materi View (480x320 edge-to-edge, 464x260 16:9 viewport) */
    s_belajar.video_view = lv_obj_create(screen);
    lv_obj_remove_style_all(s_belajar.video_view);
    lv_obj_set_pos(s_belajar.video_view, 0, 0);
    lv_obj_set_size(s_belajar.video_view, UI_WIDTH, UI_HEIGHT);
    lv_obj_set_style_bg_color(s_belajar.video_view, lv_color_hex(0x060609), 0);
    lv_obj_set_style_bg_opa(s_belajar.video_view, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_belajar.video_view, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_belajar.video_view, LV_OBJ_FLAG_HIDDEN);

    s_belajar.video_title = label_create(s_belajar.video_view, "Video Materi", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_label_set_long_mode(s_belajar.video_title, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(s_belajar.video_title, 460, 16);
    lv_obj_set_style_text_align(s_belajar.video_title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_belajar.video_title, LV_ALIGN_TOP_MID, 0, 3);

    lv_obj_t *vframe = lv_obj_create(s_belajar.video_view);
    lv_obj_remove_style_all(vframe);
    lv_obj_set_size(vframe, 464, 260);
    lv_obj_align(vframe, LV_ALIGN_TOP_MID, 0, 22);
    lv_obj_set_style_bg_color(vframe, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(vframe, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vframe, 10, 0);
    lv_obj_set_style_clip_corner(vframe, true, 0);
    lv_obj_set_style_border_width(vframe, 1, 0);
    lv_obj_set_style_border_color(vframe, lv_color_hex(0x2C2C2E), 0);
    lv_obj_remove_flag(vframe, LV_OBJ_FLAG_SCROLLABLE);

    s_belajar.video_img = lv_image_create(vframe);
    lv_obj_center(s_belajar.video_img);

    s_belajar.video_status = label_create(vframe, "Memuat video materi...", LV_FONT_DEFAULT, lv_color_hex(0xAEAEB2));
    lv_obj_center(s_belajar.video_status);

    /* Bottom iOS Control Bar for Fullscreen Video Materi: |<  -10s  [Pause/Play]  +10s  >|  00:00 1/4  [Tutup] */
    lv_obj_t *vp_btn = lv_obj_create(s_belajar.video_view);
    lv_obj_remove_style_all(vp_btn);
    lv_obj_set_size(vp_btn, 36, 28);
    lv_obj_set_pos(vp_btn, 10, 287);
    lv_obj_set_style_bg_color(vp_btn, lv_color_hex(0x242428), 0);
    lv_obj_set_style_bg_opa(vp_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vp_btn, 14, 0);
    lv_obj_add_flag(vp_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(vp_btn, belajar_video_prev_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *vp_l = label_create(vp_btn, LV_SYMBOL_PREV, &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(vp_l);

    lv_obj_t *vr_btn = lv_obj_create(s_belajar.video_view);
    lv_obj_remove_style_all(vr_btn);
    lv_obj_set_size(vr_btn, 52, 28);
    lv_obj_set_pos(vr_btn, 52, 287);
    lv_obj_set_style_bg_color(vr_btn, lv_color_hex(0x242428), 0);
    lv_obj_set_style_bg_opa(vr_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vr_btn, 14, 0);
    lv_obj_add_flag(vr_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(vr_btn, belajar_video_rew_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *vr_l = label_create(vr_btn, "-10s", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(vr_l);

    lv_obj_t *vplay_btn = lv_obj_create(s_belajar.video_view);
    lv_obj_remove_style_all(vplay_btn);
    lv_obj_set_size(vplay_btn, 56, 28);
    lv_obj_set_pos(vplay_btn, 110, 287);
    lv_obj_set_style_bg_color(vplay_btn, C_BLUE, 0);
    lv_obj_set_style_bg_opa(vplay_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vplay_btn, 14, 0);
    lv_obj_add_flag(vplay_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(vplay_btn, belajar_video_pause_cb, LV_EVENT_CLICKED, NULL);
    s_belajar.video_play_lbl = label_create(vplay_btn, LV_SYMBOL_PAUSE, &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(s_belajar.video_play_lbl);

    lv_obj_t *vf_btn = lv_obj_create(s_belajar.video_view);
    lv_obj_remove_style_all(vf_btn);
    lv_obj_set_size(vf_btn, 52, 28);
    lv_obj_set_pos(vf_btn, 172, 287);
    lv_obj_set_style_bg_color(vf_btn, lv_color_hex(0x242428), 0);
    lv_obj_set_style_bg_opa(vf_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vf_btn, 14, 0);
    lv_obj_add_flag(vf_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(vf_btn, belajar_video_fwd_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *vf_l = label_create(vf_btn, "+10s", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(vf_l);

    lv_obj_t *vn_btn = lv_obj_create(s_belajar.video_view);
    lv_obj_remove_style_all(vn_btn);
    lv_obj_set_size(vn_btn, 36, 28);
    lv_obj_set_pos(vn_btn, 230, 287);
    lv_obj_set_style_bg_color(vn_btn, lv_color_hex(0x242428), 0);
    lv_obj_set_style_bg_opa(vn_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vn_btn, 14, 0);
    lv_obj_add_flag(vn_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(vn_btn, belajar_video_next_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *vn_l = label_create(vn_btn, LV_SYMBOL_NEXT, &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(vn_l);

    s_belajar.video_idx_lbl = label_create(s_belajar.video_view, "00:00  1/4", &lv_font_montserrat_12, lv_color_hex(0xAEAEB2));
    lv_obj_set_pos(s_belajar.video_idx_lbl, 276, 294);

    lv_obj_t *vc_btn = lv_obj_create(s_belajar.video_view);
    lv_obj_remove_style_all(vc_btn);
    lv_obj_set_size(vc_btn, 84, 28);
    lv_obj_set_pos(vc_btn, 386, 287);
    lv_obj_set_style_bg_color(vc_btn, lv_color_hex(0xFF3B30), 0);
    lv_obj_set_style_bg_opa(vc_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(vc_btn, 14, 0);
    lv_obj_add_flag(vc_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(vc_btn, belajar_video_close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *vc_l = label_create(vc_btn, LV_SYMBOL_CLOSE " Tutup", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(vc_l);

    /* Fullscreen Lightbox Zoom Overlay for KKA Book Illustrations (464x264 sharp!) */
    s_belajar.zoom_overlay = lv_obj_create(screen);
    lv_obj_remove_style_all(s_belajar.zoom_overlay);
    lv_obj_set_pos(s_belajar.zoom_overlay, 0, 0);
    lv_obj_set_size(s_belajar.zoom_overlay, UI_WIDTH, UI_HEIGHT);
    lv_obj_set_style_bg_color(s_belajar.zoom_overlay, lv_color_hex(0x0B0B10), 0);
    lv_obj_set_style_bg_opa(s_belajar.zoom_overlay, LV_OPA_90, 0);
    lv_obj_remove_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_belajar.zoom_overlay, belajar_zoom_close_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(s_belajar.zoom_overlay, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *zbox = lv_obj_create(s_belajar.zoom_overlay);
    lv_obj_remove_style_all(zbox);
    lv_obj_set_size(zbox, 464, 264);
    lv_obj_align(zbox, LV_ALIGN_TOP_MID, 0, 12);
    lv_obj_set_style_bg_color(zbox, C_PURE_WHITE, 0);
    lv_obj_set_style_bg_opa(zbox, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(zbox, 12, 0);
    lv_obj_set_style_clip_corner(zbox, true, 0);
    lv_obj_clear_flag(zbox, LV_OBJ_FLAG_CLICKABLE);

    s_belajar.zoom_img = lv_image_create(zbox);
    lv_obj_center(s_belajar.zoom_img);

    s_belajar.zoom_status = label_create(zbox, "Memperbesar gambar...", LV_FONT_DEFAULT, C_BLUE_SOFT);
    lv_obj_center(s_belajar.zoom_status);

    lv_obj_t *zclose = lv_obj_create(s_belajar.zoom_overlay);
    lv_obj_remove_style_all(zclose);
    lv_obj_set_size(zclose, 200, 26);
    lv_obj_align(zclose, LV_ALIGN_BOTTOM_MID, 0, -9);
    lv_obj_set_style_bg_color(zclose, lv_color_hex(0x2C2C30), 0);
    lv_obj_set_style_bg_opa(zclose, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(zclose, 13, 0);
    lv_obj_clear_flag(zclose, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *zcl = label_create(zclose, LV_SYMBOL_CLOSE "  Tap / B: Tutup Zoom", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(zcl);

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

    /* Arcade Blitz 60s Mode Toggle Pill in Latihan Header (neatly between < Back and centered LATIHAN) */
    s_latihan.blitz_btn = lv_obj_create(screen);
    lv_obj_remove_style_all(s_latihan.blitz_btn);
    lv_obj_set_size(s_latihan.blitz_btn, 76, 24);
    lv_obj_set_pos(s_latihan.blitz_btn, 110, 11);
    lv_obj_set_style_bg_color(s_latihan.blitz_btn, lv_color_hex(0xFF9500), 0);
    lv_obj_set_style_bg_opa(s_latihan.blitz_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_latihan.blitz_btn, 12, 0);
    lv_obj_add_flag(s_latihan.blitz_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_latihan.blitz_btn, latihan_blitz_click_cb, LV_EVENT_CLICKED, NULL);
    s_latihan.blitz_lbl = label_create(s_latihan.blitz_btn, LV_SYMBOL_CHARGE " Blitz 60s", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(s_latihan.blitz_lbl);

    s_latihan.counter = label_create(screen, "Soal 1/10", &lv_font_montserrat_12, C_BLUE_SOFT);
    lv_obj_align(s_latihan.counter, LV_ALIGN_TOP_RIGHT, -12, 16);

    lv_obj_t *q_box = card_create(screen, 14, 50, 452, 76);
    s_latihan.question = label_create(q_box, "Memuat soal KKA...", &lv_font_montserrat_12, C_TEXT);
    lv_label_set_long_mode(s_latihan.question, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_latihan.question, 426, 56);
    lv_obj_set_style_text_line_space(s_latihan.question, 2, 0);
    lv_obj_center(s_latihan.question);

    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        s_latihan.options[i] = card_create(screen, 14 + col * 233, 134 + row * 88, 219, 80);
        lv_obj_add_flag(s_latihan.options[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_latihan.options[i], latihan_opt_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        char option[48];
        snprintf(option, sizeof(option), "%s. %s", prefix[i], default_options[i]);
        s_latihan.option_labels[i] = label_create(s_latihan.options[i], option, &lv_font_montserrat_12, C_TEXT);
        lv_label_set_long_mode(s_latihan.option_labels[i], LV_LABEL_LONG_WRAP);
        lv_obj_set_size(s_latihan.option_labels[i], 194, 60);
        lv_obj_set_style_text_line_space(s_latihan.option_labels[i], 2, 0);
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

    /* Update Swift Playgrounds code-block cards (adaptive Light & Dark iOS style) */
    for (int i = 0; i < 4; ++i) {
        if (i < s_coding.block_count) {
            lv_obj_clear_flag(s_coding.options[i], LV_OBJ_FLAG_HIDDEN);
            bool used = (s_coding.mode == UI_CODING_MODE_ARRANGE) && coding_block_used(i);
            lv_color_t accent = coding_syntax_color(s_coding.blocks[i]);
            char label[64];
            if (used) {
                snprintf(label, sizeof(label), LV_SYMBOL_OK "  %s", s_coding.blocks[i]);
                lv_obj_set_style_opa(s_coding.options[i], LV_OPA_50, 0);
                lv_obj_set_style_bg_color(s_coding.option_tabs[i], C_MINT, 0);
            } else {
                snprintf(label, sizeof(label), "%s", s_coding.blocks[i]);
                lv_obj_set_style_opa(s_coding.options[i], LV_OPA_COVER, 0);
                lv_obj_set_style_bg_color(s_coding.option_tabs[i], accent, 0);
            }
            lv_label_set_text(s_coding.option_labels[i], label);
        } else {
            lv_obj_add_flag(s_coding.options[i], LV_OBJ_FLAG_HIDDEN);
        }
    }

    /* Update Undo button visual state (adaptive iOS pill) */
    bool can_undo = s_coding.placed_count > 0;
    lv_obj_set_style_opa(s_coding.btn_undo, can_undo ? LV_OPA_COVER : LV_OPA_50, 0);
    lv_obj_set_style_text_color(s_coding.btn_undo_label, can_undo ? C_RED : C_MUTED, 0);

    /* Update Run button visual state + live progress */
    bool ready_to_run = coding_is_complete();
    if (ready_to_run) {
        lv_obj_set_style_bg_color(s_coding.btn_run, C_MINT, 0);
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

    /* Sleek iOS mode badge pill (SUSUN / ISI) */
    s_coding.mode_badge = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.mode_badge);
    lv_obj_set_size(s_coding.mode_badge, 72, 24);
    lv_obj_align(s_coding.mode_badge, LV_ALIGN_TOP_RIGHT, -72, 11);
    lv_obj_set_style_bg_color(s_coding.mode_badge, C_PURPLE, 0);
    lv_obj_set_style_bg_opa(s_coding.mode_badge, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_coding.mode_badge, 12, 0);
    s_coding.mode_badge_text = label_create(s_coding.mode_badge, "SUSUN", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(s_coding.mode_badge_text);

    /* Adaptive iOS counter pill (1/5) */
    lv_obj_t *cnt_pill = lv_obj_create(screen);
    lv_obj_remove_style_all(cnt_pill);
    lv_obj_add_style(cnt_pill, &s_style_card, 0);
    lv_obj_set_size(cnt_pill, 50, 24);
    lv_obj_set_style_radius(cnt_pill, 12, 0);
    lv_obj_set_style_pad_all(cnt_pill, 0, 0);
    lv_obj_align(cnt_pill, LV_ALIGN_TOP_RIGHT, -14, 11);
    s_coding.counter = label_create(cnt_pill, "1/5", &lv_font_montserrat_12, C_TEXT);
    lv_obj_center(s_coding.counter);

    /* Clean Adaptive iOS Mission Banner */
    s_coding.mission_bar = card_create(screen, 14, 44, 452, 26);
    lv_obj_set_style_radius(s_coding.mission_bar, 12, 0);
    lv_obj_set_style_pad_all(s_coding.mission_bar, 0, 0);

    lv_obj_t *misi_tag = lv_obj_create(s_coding.mission_bar);
    lv_obj_remove_style_all(misi_tag);
    lv_obj_set_pos(misi_tag, 5, 4);
    lv_obj_set_size(misi_tag, 46, 17);
    lv_obj_set_style_bg_color(misi_tag, C_BLUE, 0);
    lv_obj_set_style_bg_opa(misi_tag, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(misi_tag, 8, 0);
    lv_obj_t *misi_lbl = label_create(misi_tag, "MISI", &lv_font_montserrat_12, C_PURE_WHITE);
    lv_obj_center(misi_lbl);

    s_coding.question = label_create(s_coding.mission_bar, "Susun kode agar mencetak angka 8",
                                     LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_coding.question, LV_LABEL_LONG_DOT);
    lv_obj_set_size(s_coding.question, 388, 18);
    lv_obj_set_pos(s_coding.question, 58, 3);

    /* Apple Xcode / Swift Playgrounds Dark Code Window */
    s_coding.editor = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.editor);
    lv_obj_set_pos(s_coding.editor, 14, 75);
    lv_obj_set_size(s_coding.editor, 452, 108);
    lv_obj_set_style_bg_color(s_coding.editor, lv_color_hex(0x1C1C1E), 0);
    lv_obj_set_style_bg_opa(s_coding.editor, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(s_coding.editor, lv_color_hex(0x38383A), 0);
    lv_obj_set_style_border_width(s_coding.editor, 1, 0);
    lv_obj_set_style_radius(s_coding.editor, 16, 0);
    lv_obj_set_style_clip_corner(s_coding.editor, true, 0);
    lv_obj_set_style_shadow_color(s_coding.editor, C_ISLAND, 0);
    lv_obj_set_style_shadow_opa(s_coding.editor, LV_OPA_20, 0);
    lv_obj_set_style_shadow_width(s_coding.editor, 12, 0);
    lv_obj_set_style_shadow_offset_y(s_coding.editor, 4, 0);
    lv_obj_clear_flag(s_coding.editor, LV_OBJ_FLAG_SCROLLABLE);

    /* macOS Window Titlebar */
    lv_obj_t *ed_bar = lv_obj_create(s_coding.editor);
    lv_obj_remove_style_all(ed_bar);
    lv_obj_set_pos(ed_bar, 0, 0);
    lv_obj_set_size(ed_bar, 450, 22);
    lv_obj_set_style_bg_color(ed_bar, lv_color_hex(0x2C2C2E), 0);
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

    /* 2x2 Sleek Swift Playgrounds Code-Block Pills (clickable + Joystick) */
    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        s_coding.options[i] = card_create(screen, 14 + col * 231, 189 + row * 37, 221, 31);
        lv_obj_set_style_radius(s_coding.options[i], 12, 0);
        lv_obj_set_style_pad_all(s_coding.options[i], 0, 0);
        lv_obj_add_flag(s_coding.options[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_coding.options[i], coding_opt_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

        s_coding.option_tabs[i] = lv_obj_create(s_coding.options[i]);
        lv_obj_remove_style_all(s_coding.option_tabs[i]);
        lv_obj_set_pos(s_coding.option_tabs[i], 6, 5);
        lv_obj_set_size(s_coding.option_tabs[i], 4, 19);
        lv_obj_set_style_radius(s_coding.option_tabs[i], 2, 0);
        lv_obj_set_style_bg_color(s_coding.option_tabs[i], C_BLUE, 0);
        lv_obj_set_style_bg_opa(s_coding.option_tabs[i], LV_OPA_COVER, 0);

        s_coding.option_labels[i] = label_create(s_coding.options[i], "", LV_FONT_DEFAULT, C_TEXT);
        lv_label_set_long_mode(s_coding.option_labels[i], LV_LABEL_LONG_DOT);
        lv_obj_set_size(s_coding.option_labels[i], 196, 18);
        lv_obj_set_pos(s_coding.option_labels[i], 16, 5);
    }

    /* Clean iOS Action Pills: HAPUS (focus 4) + JALANKAN KODE (focus 5), clear of Home Bar */
    s_coding.btn_undo = card_create(screen, 14, 266, 152, 34);
    lv_obj_set_style_radius(s_coding.btn_undo, 17, 0);
    lv_obj_set_style_pad_all(s_coding.btn_undo, 0, 0);
    lv_obj_add_flag(s_coding.btn_undo, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_coding.btn_undo, coding_opt_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)4);
    s_coding.btn_undo_label = label_create(s_coding.btn_undo,
                                           LV_SYMBOL_BACKSPACE "  HAPUS",
                                           LV_FONT_DEFAULT, C_RED);
    lv_obj_center(s_coding.btn_undo_label);

    s_coding.btn_run = lv_obj_create(screen);
    lv_obj_remove_style_all(s_coding.btn_run);
    lv_obj_set_pos(s_coding.btn_run, 178, 266);
    lv_obj_set_size(s_coding.btn_run, 288, 34);
    style_chunky_btn(s_coding.btn_run, C_MINT, C_MINT_DARK, 17);
    lv_obj_clear_flag(s_coding.btn_run, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_coding.btn_run, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_coding.btn_run, coding_opt_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)5);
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
    lv_obj_set_style_clip_corner(s_coding.feedback, true, 0);
    lv_obj_set_style_shadow_color(s_coding.feedback, lv_color_hex(0x080E1C), 0);
    lv_obj_set_style_shadow_opa(s_coding.feedback, LV_OPA_80, 0);
    lv_obj_set_style_shadow_width(s_coding.feedback, 16, 0);
    lv_obj_set_style_shadow_offset_y(s_coding.feedback, 6, 0);
    lv_obj_clear_flag(s_coding.feedback, LV_OBJ_FLAG_SCROLLABLE);

    s_coding.feedback_hdr = lv_obj_create(s_coding.feedback);
    lv_obj_remove_style_all(s_coding.feedback_hdr);
    lv_obj_set_pos(s_coding.feedback_hdr, 0, 0);
    lv_obj_set_size(s_coding.feedback_hdr, 414, 36);
    lv_obj_set_style_bg_color(s_coding.feedback_hdr, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_coding.feedback_hdr, LV_OPA_COVER, 0);
    s_coding.feedback_title = label_create(s_coding.feedback_hdr,
                                           LV_SYMBOL_OK "  LULUS! KODE BERHASIL",
                                           FONT_20, C_PURE_WHITE);
    lv_obj_center(s_coding.feedback_title);

    lv_obj_t *term_box = lv_obj_create(s_coding.feedback);
    lv_obj_remove_style_all(term_box);
    lv_obj_set_pos(term_box, 14, 44);
    lv_obj_set_size(term_box, 386, 66);
    lv_obj_set_style_bg_color(term_box, lv_color_hex(0x09101F), 0);
    lv_obj_set_style_bg_opa(term_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(term_box, lv_color_hex(0x283E6B), 0);
    lv_obj_set_style_border_width(term_box, 2, 0);
    lv_obj_set_style_radius(term_box, 10, 0);
    lv_obj_set_style_pad_all(term_box, 7, 0);

    s_coding.feedback_output = label_create(term_box, "$ python3 main.py\n8",
                                            &lv_font_montserrat_12, lv_color_hex(0x4EE8BE));
    lv_label_set_long_mode(s_coding.feedback_output, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_coding.feedback_output, 368);
    lv_obj_set_style_text_line_space(s_coding.feedback_output, 2, 0);

    s_coding.feedback_detail = label_create(s_coding.feedback, "",
                                            &lv_font_montserrat_12, lv_color_hex(0xE5E7EB));
    lv_label_set_long_mode(s_coding.feedback_detail, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_coding.feedback_detail, 386, 54);
    lv_obj_set_pos(s_coding.feedback_detail, 14, 116);
    lv_obj_set_style_text_line_space(s_coding.feedback_detail, 2, 0);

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
    lv_obj_t *done = label_create(panel, "MISI SELESAI!", FONT_20, lv_color_hex(0xAF52DE));
    lv_obj_align(done, LV_ALIGN_TOP_MID, 0, 2);
    s_result.percent = label_create(panel, "80%", FONT_40, C_BLUE);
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
        lv_obj_add_flag(s_result.buttons[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_result.buttons[i], result_btn_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *label = label_create(s_result.buttons[i], actions[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(label);
    }

    s_result.review = lv_obj_create(screen);
    lv_obj_remove_style_all(s_result.review);
    lv_obj_set_size(s_result.review, UI_WIDTH, UI_HEIGHT);
    lv_obj_remove_flag(s_result.review, LV_OBJ_FLAG_SCROLLABLE);
    s_result.review_counter = label_create(s_result.review, "PEMBAHASAN 1/1", FONT_20, C_TEXT);
    lv_obj_align(s_result.review_counter, LV_ALIGN_TOP_MID, 0, 12);
    lv_obj_t *review_card = card_create(s_result.review, 14, 44, 452, 232);
    s_result.review_question = label_create(review_card, "Pertanyaan", FONT_20, C_TEXT);
    lv_label_set_long_mode(s_result.review_question, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_result.review_question, 420, 56);
    lv_obj_align(s_result.review_question, LV_ALIGN_TOP_LEFT, 0, 0);
    s_result.review_answer = label_create(review_card, "Jawabanmu: -\nBenar: -", LV_FONT_DEFAULT, C_PINK);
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
        "SUARA",
        LV_SYMBOL_IMAGE " FOTO SOAL",
        LV_SYMBOL_SETTINGS " KOMPONEN"
    };
    const lv_color_t m_top[] = {lv_color_hex(0x32ADE6), lv_color_hex(0xAF52DE), lv_color_hex(0x30D158)};
    const lv_color_t m_bot[] = {lv_color_hex(0x007AFF), lv_color_hex(0x5856D6), lv_color_hex(0x00A86B)};
    const lv_color_t m_sh[]  = {C_BLUE_DARK, C_PURPLE_DARK, C_MINT_DARK};
    for (int i = 0; i < 3; ++i) {
        s_voice.mode_cards[i] = lv_obj_create(screen);
        lv_obj_remove_style_all(s_voice.mode_cards[i]);
        lv_obj_set_pos(s_voice.mode_cards[i], 14 + i * 155, 50);
        lv_obj_set_size(s_voice.mode_cards[i], 142, 40);
        lv_obj_remove_flag(s_voice.mode_cards[i], LV_OBJ_FLAG_SCROLLABLE);
        style_glossy_3d_btn(s_voice.mode_cards[i], m_top[i], m_bot[i], m_sh[i], 16, 0);
        lv_obj_add_flag(s_voice.mode_cards[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_voice.mode_cards[i], voice_mode_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *name = label_create(s_voice.mode_cards[i], mode_labels[i], LV_FONT_DEFAULT, C_PURE_WHITE);
        lv_obj_center(name);
        if (i == 0) {
            lv_obj_align(name, LV_ALIGN_CENTER, 9, 0);
            lv_obj_t *mic = microphone_icon(s_voice.mode_cards[i]);
            lv_obj_set_style_transform_scale(mic, 155, 0);
            lv_obj_set_style_transform_pivot_x(mic, 12, 0);
            lv_obj_set_style_transform_pivot_y(mic, 13, 0);
            lv_obj_align(mic, LV_ALIGN_CENTER, -26, 0);
        }
    }

    /* Center: iMessage-style scrollable chat bubble container */
    s_voice.chat_list = lv_obj_create(screen);
    lv_obj_remove_style_all(s_voice.chat_list);
    lv_obj_add_style(s_voice.chat_list, &s_style_card, 0);
    lv_obj_set_pos(s_voice.chat_list, 14, 98);
    lv_obj_set_size(s_voice.chat_list, 452, 172);
    lv_obj_set_style_radius(s_voice.chat_list, 18, 0);
    lv_obj_set_style_pad_all(s_voice.chat_list, 10, 0);
    lv_obj_set_style_pad_row(s_voice.chat_list, 8, 0);
    lv_obj_set_layout(s_voice.chat_list, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(s_voice.chat_list, LV_FLEX_FLOW_COLUMN);

    /* Bottom Dynamic Island / Siri status + waveform pill */
    lv_obj_t *status_bar = lv_obj_create(screen);
    lv_obj_remove_style_all(status_bar);
    lv_obj_set_pos(status_bar, 14, 278);
    lv_obj_set_size(status_bar, 452, 34);
    lv_obj_set_style_bg_color(status_bar, C_ISLAND, 0);
    lv_obj_set_style_bg_opa(status_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(status_bar, 17, 0);
    lv_obj_set_style_border_color(status_bar, lv_color_hex(0x2C2C2E), 0);
    lv_obj_set_style_border_width(status_bar, 1, 0);
    lv_obj_clear_flag(status_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(status_bar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(status_bar, voice_action_click_cb, LV_EVENT_CLICKED, NULL);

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

/* Multi-Tab Cozy 3D Settings Screen (KONEKSI | AUDIO | TEMA | HW TEST). */
static void create_pairing(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_PAIRING] = screen;
    s_pairing.screen = screen;
    s_pairing.volume = 80;
    s_pairing.voice_idx = 0;
    s_pairing.theme_idx = 0;
    header_create(screen, "PENGATURAN", NULL, true);

    /* Left 3D Sidebar (4 tabs) */
    lv_obj_t *sidebar = card_create(screen, 14, 52, 120, 246);
    lv_obj_set_style_pad_all(sidebar, 6, 0);
    lv_obj_add_flag(sidebar, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    static const char *tab_names[4] = {"Koneksi", "Audio AI", "Tema", "Uji Tombol"};
    for (int i = 0; i < 4; ++i) {
        s_pairing.tabs[i] = lv_obj_create(sidebar);
        lv_obj_remove_style_all(s_pairing.tabs[i]);
        lv_obj_set_pos(s_pairing.tabs[i], 2, 4 + i * 56);
        lv_obj_set_size(s_pairing.tabs[i], 96, 46);
        style_chunky_btn(s_pairing.tabs[i], C_CREAM_SOFT, C_BLUE_DARK, 14);
        lv_obj_set_style_shadow_offset_y(s_pairing.tabs[i], 3, 0);
        lv_obj_clear_flag(s_pairing.tabs[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(s_pairing.tabs[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_pairing.tabs[i], setting_tab_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *tl = label_create(s_pairing.tabs[i], tab_names[i], LV_FONT_DEFAULT, C_TEXT);
        lv_obj_center(tl);
    }

    /* Right 3D Content Frame */
    lv_obj_t *content = card_create(screen, 144, 52, 322, 246);
    lv_obj_set_style_pad_all(content, 10, 0);
    lv_obj_add_flag(content, LV_OBJ_FLAG_OVERFLOW_VISIBLE);

    for (int p = 0; p < 4; ++p) {
        s_pairing.panels[p] = lv_obj_create(content);
        lv_obj_remove_style_all(s_pairing.panels[p]);
        lv_obj_set_size(s_pairing.panels[p], 294, 218);
        lv_obj_clear_flag(s_pairing.panels[p], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(s_pairing.panels[p], LV_OBJ_FLAG_OVERFLOW_VISIBLE);
        if (p > 0) lv_obj_add_flag(s_pairing.panels[p], LV_OBJ_FLAG_HIDDEN);
    }

    /* ---- TAB 0: KONEKSI & PAIRING ---- */
    lv_obj_t *p0 = s_pairing.panels[0];
    lv_obj_t *pair_hdr = label_create(p0, "KODE PAIRING  •  NARA.MY.ID", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_align(pair_hdr, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *code_box = lv_obj_create(p0);
    lv_obj_remove_style_all(code_box);
    lv_obj_add_style(code_box, &s_style_surface, 0);
    lv_obj_set_pos(code_box, 12, 22);
    lv_obj_set_size(code_box, 270, 50);
    lv_obj_set_style_border_color(code_box, C_BLUE, 0);
    lv_obj_set_style_border_width(code_box, 1, 0);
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
        lv_obj_set_style_bg_color(dots[i], C_RED, 0);
        lv_obj_set_style_bg_opa(dots[i], LV_OPA_COVER, 0);
    }
    lv_obj_set_pos(s_pairing.wifi_dot, 14, 88);
    lv_obj_set_pos(s_pairing.mqtt_dot, 14, 118);
    lv_obj_t *wn = label_create(p0, "WiFi:", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_t *mn = label_create(p0, "MQTT:", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_set_pos(wn, 30, 84);
    lv_obj_set_pos(mn, 30, 114);

    s_pairing.wifi_text = label_create(p0, "Terputus", LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_pairing.wifi_text, LV_LABEL_LONG_DOT);
    lv_obj_set_width(s_pairing.wifi_text, 200);
    lv_obj_set_pos(s_pairing.wifi_text, 82, 84);

    s_pairing.mqtt_text = label_create(p0, "Terputus", LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_pairing.mqtt_text, LV_LABEL_LONG_DOT);
    lv_obj_set_width(s_pairing.mqtt_text, 200);
    lv_obj_set_pos(s_pairing.mqtt_text, 82, 114);

    static const char *cbtn_txt[2] = {"SYNC", "RECONNECT"};
    const lv_color_t cbtn_bg[2] = {C_BLUE, C_MINT};
    const lv_color_t cbtn_sh[2] = {C_BLUE_DARK, C_MINT_DARK};
    for (int i = 0; i < 2; ++i) {
        s_pairing.conn_btns[i] = lv_obj_create(p0);
        lv_obj_remove_style_all(s_pairing.conn_btns[i]);
        lv_obj_set_pos(s_pairing.conn_btns[i], 10 + i * 142, 140);
        lv_obj_set_size(s_pairing.conn_btns[i], 132, 34);
        style_chunky_btn(s_pairing.conn_btns[i], cbtn_bg[i], cbtn_sh[i], 14);
        lv_obj_clear_flag(s_pairing.conn_btns[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(s_pairing.conn_btns[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_pairing.conn_btns[i], setting_conn_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *l = label_create(s_pairing.conn_btns[i], cbtn_txt[i], &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(l);
    }

    /* Hardware OTA Update (action=2) & Reset Wi-Fi Captive Portal (action=3) */
    static const char *hw_act_txt[2] = {"UPDATE OTA", "GANTI WIFI"};
    const lv_color_t hw_act_bg[2] = {C_PURPLE, lv_color_hex(0xFF9500)};
    const lv_color_t hw_act_sh[2] = {lv_color_hex(0x7E22CE), lv_color_hex(0xC2410C)};
    for (int i = 0; i < 2; ++i) {
        lv_obj_t *hb = lv_obj_create(p0);
        lv_obj_remove_style_all(hb);
        lv_obj_set_pos(hb, 10 + i * 142, 180);
        lv_obj_set_size(hb, 132, 34);
        style_chunky_btn(hb, hw_act_bg[i], hw_act_sh[i], 14);
        lv_obj_clear_flag(hb, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(hb, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(hb, setting_conn_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)(2 + i));
        lv_obj_t *hl = label_create(hb, hw_act_txt[i], &lv_font_montserrat_12, C_PURE_WHITE);
        lv_obj_center(hl);
    }

    /* ---- TAB 1: AUDIO & SUARA AI ---- */
    lv_obj_t *p1 = s_pairing.panels[1];
    lv_obj_t *a_hdr = label_create(p1, "Speaker & Suara AI Tutor", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_set_pos(a_hdr, 8, 0);

    /* Row 0: Volume */
    s_pairing.audio_rows[0] = lv_obj_create(p1);
    lv_obj_remove_style_all(s_pairing.audio_rows[0]);
    lv_obj_set_pos(s_pairing.audio_rows[0], 8, 28);
    lv_obj_set_size(s_pairing.audio_rows[0], 278, 52);
    style_chunky_btn(s_pairing.audio_rows[0], C_CREAM_SOFT, C_BLUE_DARK, 14);
    lv_obj_set_style_shadow_offset_y(s_pairing.audio_rows[0], 3, 0);
    lv_obj_add_flag(s_pairing.audio_rows[0], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_pairing.audio_rows[0], setting_audio_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)0);
    lv_obj_t *vl = label_create(s_pairing.audio_rows[0], LV_SYMBOL_VOLUME_MAX "  Volume", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(vl, 6, -2);
    s_pairing.vol_label = label_create(s_pairing.audio_rows[0], "80%", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_align(s_pairing.vol_label, LV_ALIGN_TOP_RIGHT, -6, -2);
    s_pairing.vol_bar = lv_bar_create(s_pairing.audio_rows[0]);
    lv_obj_set_pos(s_pairing.vol_bar, 6, 22);
    lv_obj_set_size(s_pairing.vol_bar, 250, 11);
    lv_bar_set_range(s_pairing.vol_bar, 0, 100);
    lv_obj_set_style_bg_color(s_pairing.vol_bar, C_CREAM_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_pairing.vol_bar, C_MINT, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_pairing.vol_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_pairing.vol_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);

    /* Row 1: AI Voice (locked female voice: GADIS) */
    s_pairing.audio_rows[1] = lv_obj_create(p1);
    lv_obj_remove_style_all(s_pairing.audio_rows[1]);
    lv_obj_set_pos(s_pairing.audio_rows[1], 8, 90);
    lv_obj_set_size(s_pairing.audio_rows[1], 278, 44);
    style_chunky_btn(s_pairing.audio_rows[1], C_CREAM_SOFT, C_BLUE_DARK, 14);
    lv_obj_set_style_shadow_offset_y(s_pairing.audio_rows[1], 3, 0);
    lv_obj_add_flag(s_pairing.audio_rows[1], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_pairing.audio_rows[1], setting_audio_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)1);
    lv_obj_t *sn = label_create(s_pairing.audio_rows[1], "Suara AI:", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_align(sn, LV_ALIGN_LEFT_MID, 6, 0);
    s_pairing.voice_val = label_create(s_pairing.audio_rows[1], "GADIS (Cewek)", LV_FONT_DEFAULT, lv_color_hex(0xAF52DE));
    lv_obj_align(s_pairing.voice_val, LV_ALIGN_RIGHT_MID, -8, 0);

    /* Row 2: Test speaker */
    s_pairing.audio_rows[2] = lv_obj_create(p1);
    lv_obj_remove_style_all(s_pairing.audio_rows[2]);
    lv_obj_set_pos(s_pairing.audio_rows[2], 8, 144);
    lv_obj_set_size(s_pairing.audio_rows[2], 278, 42);
    style_chunky_btn(s_pairing.audio_rows[2], C_PINK, C_PINK_DARK, 18);
    lv_obj_add_flag(s_pairing.audio_rows[2], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_pairing.audio_rows[2], setting_audio_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)2);
    lv_obj_t *tb = label_create(s_pairing.audio_rows[2], LV_SYMBOL_VOLUME_MAX "  TES SPEAKER", LV_FONT_DEFAULT, C_PURE_WHITE);
    lv_obj_center(tb);

    s_pairing.audio_status = label_create(p1, "MAX98357 I2S Siap", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_pairing.audio_status, LV_ALIGN_BOTTOM_MID, 0, -2);

    /* ---- TAB 2: TEMA WARNA (Apple iOS Dual Theme) ---- */
    lv_obj_t *p2 = s_pairing.panels[2];
    lv_obj_t *t_hdr = label_create(p2, "Tampilan Sistem (iOS Theme)", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_set_pos(t_hdr, 8, 0);
    static const char *theme_names[3] = {"iOS Light (Default)", "iOS Dark (OLED)", "iOS Titanium (Midnight)"};
    for (int i = 0; i < 3; ++i) {
        s_pairing.theme_btns[i] = lv_obj_create(p2);
        lv_obj_remove_style_all(s_pairing.theme_btns[i]);
        lv_obj_set_pos(s_pairing.theme_btns[i], 10, 30 + i * 58);
        lv_obj_set_size(s_pairing.theme_btns[i], 274, 44);
        style_chunky_btn(s_pairing.theme_btns[i], C_CREAM_SOFT, C_BLUE_DARK, 16);
        lv_obj_set_style_shadow_offset_y(s_pairing.theme_btns[i], 3, 0);
        lv_obj_add_flag(s_pairing.theme_btns[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(s_pairing.theme_btns[i], setting_theme_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_t *tl = label_create(s_pairing.theme_btns[i], theme_names[i], LV_FONT_DEFAULT, C_TEXT);
        lv_obj_center(tl);
    }

    /* ---- TAB 3: HARDWARE TEST LAB & SYSTEM INFO ---- */
    lv_obj_t *p3 = s_pairing.panels[3];
    lv_obj_t *hw_hdr = label_create(p3, "Gamepad & Hardware Lab", LV_FONT_DEFAULT, C_BLUE);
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

/* Cozy 3D Student Profile & Achievement Badges Screen (PROFIL). */
static void create_profile(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_PROFILE] = screen;
    s_profile.screen = screen;

    header_create(screen, "PROFIL", "B: kembali", true);

    /* Top Student Card with Authentic Apple Watch Activity Rings! */
    lv_obj_t *hero = card_create(screen, 14, 52, 452, 114);

    lv_obj_t *avatar = lv_obj_create(hero);
    lv_obj_remove_style_all(avatar);
    lv_obj_set_pos(avatar, 2, 6);
    lv_obj_set_size(avatar, 74, 74);
    style_glossy_3d_btn(avatar, lv_color_hex(0x32ADE6), C_BLUE, C_BLUE_DARK, 20, 0);
    lv_obj_add_flag(avatar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(avatar, profile_item_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)0);
    s_profile.avatar = avatar;
    lv_obj_t *av_lbl = label_create(avatar, "LV.3", FONT_20, C_PURE_WHITE);
    lv_obj_center(av_lbl);

    s_profile.rank_lbl = label_create(hero, "CODE EXPLORER", FONT_20, C_TEXT);
    lv_obj_set_pos(s_profile.rank_lbl, 88, 2);

    /* Interactive Class Level Pill (click / A to change SD-6..SMK-12!) */
    s_profile.level_btn = lv_obj_create(hero);
    lv_obj_remove_style_all(s_profile.level_btn);
    lv_obj_add_style(s_profile.level_btn, &s_style_surface, 0);
    lv_obj_set_pos(s_profile.level_btn, 88, 26);
    lv_obj_set_size(s_profile.level_btn, 72, 22);
    lv_obj_set_style_radius(s_profile.level_btn, 11, 0);
    lv_obj_add_flag(s_profile.level_btn, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_profile.level_btn, profile_item_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)1);
    s_profile.level_lbl = label_create(s_profile.level_btn, "SMA-10", &lv_font_montserrat_12, lv_color_hex(0xAF52DE));
    lv_obj_center(s_profile.level_lbl);

    s_profile.streak_lbl = label_create(hero, "STREAK 4 HARI", &lv_font_montserrat_12, lv_color_hex(0xFF453A));
    lv_obj_set_pos(s_profile.streak_lbl, 168, 30);

    s_profile.xp_bar = lv_bar_create(hero);
    lv_obj_set_pos(s_profile.xp_bar, 88, 54);
    lv_obj_set_size(s_profile.xp_bar, 224, 12);
    lv_bar_set_range(s_profile.xp_bar, 0, 100);
    lv_bar_set_value(s_profile.xp_bar, 70, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(s_profile.xp_bar, lv_color_hex(0x3A3A3C), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_profile.xp_bar, LV_OPA_40, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_profile.xp_bar, C_YELLOW, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_profile.xp_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(s_profile.xp_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);

    s_profile.xp_lbl = label_create(hero, "140 / 200 XP", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_set_pos(s_profile.xp_lbl, 88, 70);

    /* Right side of Hero Card: Clickable 3 Concentric Apple Activity Rings */
    s_profile.rings_hit = lv_obj_create(hero);
    lv_obj_remove_style_all(s_profile.rings_hit);
    lv_obj_set_size(s_profile.rings_hit, 88, 88);
    lv_obj_align(s_profile.rings_hit, LV_ALIGN_RIGHT_MID, -4, 0);
    lv_obj_set_style_radius(s_profile.rings_hit, 20, 0);
    lv_obj_add_flag(s_profile.rings_hit, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_profile.rings_hit, profile_item_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)2);

    const lv_color_t ring_col[3] = {lv_color_hex(0xFF2D55), lv_color_hex(0x34C759), lv_color_hex(0x0A84FF)};
    const int ring_sz[3]  = {82, 62, 42};
    const int ring_val[3] = {75, 82, 65};
    for (int r = 0; r < 3; ++r) {
        lv_obj_t *arc = lv_arc_create(s_profile.rings_hit);
        lv_obj_set_size(arc, ring_sz[r], ring_sz[r]);
        lv_obj_center(arc);
        lv_arc_set_rotation(arc, 270);
        lv_arc_set_bg_angles(arc, 0, 360);
        lv_arc_set_value(arc, ring_val[r]);
        lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
        lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_arc_width(arc, 7, LV_PART_MAIN);
        lv_obj_set_style_arc_width(arc, 7, LV_PART_INDICATOR);
        lv_obj_set_style_arc_color(arc, ring_col[r], LV_PART_MAIN);
        lv_obj_set_style_arc_opa(arc, LV_OPA_20, LV_PART_MAIN);
        lv_obj_set_style_arc_color(arc, ring_col[r], LV_PART_INDICATOR);
    }

    /* Bottom 2x2 Achievement Badges (iOS interactive pills, Light & Dark contrast-safe) */
    lv_obj_t *bcard = card_create(screen, 14, 174, 452, 128);
    lv_obj_t *bhdr = label_create(bcard, "Lencana Pencapaian", LV_FONT_DEFAULT, C_BLUE);
    lv_obj_set_pos(bhdr, 2, -2);

    static const char *b_titles[4] = {"First Code", "Quiz Hero", "Voice Pro", "7D Streak"};
    static const char *b_subs[4]   = {"Aktif",      "Aktif",     "Aktif",     "Terkunci"};
    const lv_color_t b_bg[4]       = {C_YELLOW, C_MINT, C_BLUE, C_CREAM_SOFT};
    const lv_color_t b_sh[4]       = {C_YELLOW_DARK, C_MINT_DARK, C_BLUE_DARK, C_MUTED};

    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        lv_obj_t *b = lv_obj_create(bcard);
        lv_obj_remove_style_all(b);
        lv_obj_set_pos(b, 2 + col * 214, 20 + row * 44);
        lv_obj_set_size(b, 206, 36);
        style_chunky_btn(b, b_bg[i], b_sh[i], 14);
        lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(b, profile_badge_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        s_profile.badges[i] = b;

        lv_color_t fg = (i < 3) ? C_PURE_WHITE : C_MUTED;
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
    lv_obj_add_style(s_companion.panel, &s_style_card, 0);
    lv_obj_set_pos(s_companion.panel, 28, 62);
    lv_obj_set_size(s_companion.panel, 424, 196);
    lv_obj_set_style_border_color(s_companion.panel, C_BLUE, 0);
    lv_obj_set_style_border_width(s_companion.panel, 2, 0);
    lv_obj_set_style_radius(s_companion.panel, 22, 0);
    lv_obj_set_style_pad_all(s_companion.panel, 0, 0);
    lv_obj_set_style_shadow_color(s_companion.panel, lv_color_hex(0x000000), 0);
    lv_obj_set_style_shadow_opa(s_companion.panel, LV_OPA_30, 0);
    lv_obj_set_style_shadow_width(s_companion.panel, 24, 0);
    lv_obj_set_style_shadow_offset_y(s_companion.panel, 8, 0);
    lv_obj_remove_flag(s_companion.panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_companion.panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_companion.panel, companion_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *hdr = lv_obj_create(s_companion.panel);
    lv_obj_remove_style_all(hdr);
    lv_obj_set_pos(hdr, 0, 0);
    lv_obj_set_size(hdr, 420, 40);
    lv_obj_set_style_bg_color(hdr, C_BLUE, 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(hdr, 20, 0);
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
