#include "ui.h"

#include <stdio.h>
#include <string.h>

#define UI_WIDTH            320
#define UI_HEIGHT           240
#define UI_MARGIN           10
#define UI_HEADER_HEIGHT    34
#define UI_CARD_RADIUS      16
#define UI_FOCUS_WIDTH      3
#define UI_FEEDBACK_MS      1000

#define C_BG        lv_color_hex(0xF6F7FB)
#define C_WHITE     lv_color_hex(0xFFFFFF)
#define C_BLUE      lv_color_hex(0x4D8DFF)
#define C_BLUE_SOFT lv_color_hex(0xEAF2FF)
#define C_PINK      lv_color_hex(0xFF4F9A)
#define C_PINK_SOFT lv_color_hex(0xFFF0F6)
#define C_PURPLE    lv_color_hex(0x8D70F8)
#define C_MINT      lv_color_hex(0x28B98B)
#define C_MINT_SOFT lv_color_hex(0xE8FAF4)
#define C_YELLOW    lv_color_hex(0xF6B93B)
#define C_TEXT      lv_color_hex(0x202333)
#define C_MUTED     lv_color_hex(0x737B91)
#define C_LINE      lv_color_hex(0xE3E7F1)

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
    lv_obj_t *cards[4];
    lv_obj_t *wifi_dot;
    uint8_t focus;
} home_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *title;
    lv_obj_t *summary;
    lv_obj_t *page;
    lv_obj_t *progress;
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
} latihan_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *score;
    lv_obj_t *buttons[2];
    uint8_t focus;
} result_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *mic;
    lv_obj_t *status;
    lv_obj_t *wave[7];
    lv_obj_t *speech;
    lv_obj_t *speech_text;
    ui_voice_state_t state;
} voice_ui_t;

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *code;
    lv_obj_t *wifi_dot;
    lv_obj_t *wifi_text;
    lv_obj_t *mqtt_dot;
    lv_obj_t *mqtt_text;
    lv_obj_t *action;
} pairing_ui_t;

static lv_obj_t *s_screens[UI_SCREEN_COUNT];
static int s_active_screen = UI_SCREEN_SPLASH;
static home_ui_t s_home;
static belajar_ui_t s_belajar;
static latihan_ui_t s_latihan;
static result_ui_t s_result;
static voice_ui_t s_voice;
static pairing_ui_t s_pairing;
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
static void update_latihan_focus(void);
static void update_result_focus(void);
static void create_splash(void);
static void create_home(void);
static void create_belajar(void);
static void create_latihan(void);
static void create_result(void);
static void create_voice(void);
static void create_pairing(void);
static void splash_done_cb(lv_timer_t *timer);
static void feedback_done_cb(lv_timer_t *timer);
static void wave_anim_exec(void *obj, int32_t value);
static void start_voice_animation(bool enabled);
static bool status_connected(const char *status);

void on_splash_finished(void) __attribute__((weak));
void on_mode_selected(int mode) __attribute__((weak));
void on_belajar_page(int delta) __attribute__((weak));
void on_latihan_answer(int option_index) __attribute__((weak));
void on_latihan_result_action(bool retry) __attribute__((weak));
void on_voice_action(void) __attribute__((weak));
void on_pairing_action(void) __attribute__((weak));

void on_splash_finished(void) { }
void on_mode_selected(int mode) { (void)mode; }
void on_belajar_page(int delta) { (void)delta; }
void on_latihan_answer(int option_index) { (void)option_index; }
void on_latihan_result_action(bool retry) { (void)retry; }
void on_voice_action(void) { }
void on_pairing_action(void) { }

/* Initialize reusable styles and create all screens once. */
void ui_init(void) {
    create_styles();
    create_splash();
    create_home();
    create_belajar();
    create_latihan();
    create_result();
    create_voice();
    create_pairing();

    ui_show_screen(UI_SCREEN_SPLASH);
    if (s_splash_timer) lv_timer_delete(s_splash_timer);
    s_splash_timer = lv_timer_create(splash_done_cb, 2000, NULL);
    lv_timer_set_repeat_count(s_splash_timer, 1);
}

/* Show a pre-created screen and stop animations that are not visible. */
void ui_show_screen(int screen_id) {
    if (screen_id < 0 || screen_id >= UI_SCREEN_COUNT || !s_screens[screen_id]) return;

    // Root screens have no parent; lv_screen_load() is their visibility mechanism.
    lv_screen_load(s_screens[screen_id]);
    lv_obj_invalidate(s_screens[screen_id]);
    s_active_screen = screen_id;
    start_voice_animation(screen_id == UI_SCREEN_VOICE && s_voice.state == UI_VOICE_LISTENING);
}

int ui_get_active_screen(void) {
    return s_active_screen;
}

/* Move focus or content to the previous item. */
void ui_handle_key_left(void) {
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            s_home.focus = (s_home.focus + 3U) % 4U;
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            on_belajar_page(-1);
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            s_latihan.focus = (s_latihan.focus + 3U) % 4U;
            update_latihan_focus();
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            s_result.focus = (s_result.focus + 1U) % 2U;
            update_result_focus();
            break;
        case UI_SCREEN_VOICE:
        case UI_SCREEN_PAIRING:
            ui_show_screen(UI_SCREEN_HOME);
            break;
        default:
            break;
    }
}

/* Activate the focused item on the current screen. */
void ui_handle_key_ok(void) {
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            on_mode_selected(s_home.focus);
            if (s_home.focus == UI_MODE_BELAJAR) ui_show_screen(UI_SCREEN_BELAJAR);
            else if (s_home.focus == UI_MODE_LATIHAN) ui_show_screen(UI_SCREEN_LATIHAN);
            else if (s_home.focus == UI_MODE_VOICE) ui_show_screen(UI_SCREEN_VOICE);
            else ui_show_screen(UI_SCREEN_PAIRING);
            break;
        case UI_SCREEN_BELAJAR:
            ui_show_screen(UI_SCREEN_HOME);
            break;
        case UI_SCREEN_LATIHAN:
            if (lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) {
                on_latihan_answer(s_latihan.focus);
            }
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            on_latihan_result_action(s_result.focus == 0);
            if (s_result.focus == 0) ui_show_screen(UI_SCREEN_LATIHAN);
            else ui_show_screen(UI_SCREEN_HOME);
            break;
        case UI_SCREEN_VOICE:
            on_voice_action();
            break;
        case UI_SCREEN_PAIRING:
            on_pairing_action();
            break;
        default:
            break;
    }
}

/* Move focus or content to the next item. */
void ui_handle_key_right(void) {
    switch (s_active_screen) {
        case UI_SCREEN_HOME:
            s_home.focus = (s_home.focus + 1U) % 4U;
            update_home_focus();
            break;
        case UI_SCREEN_BELAJAR:
            on_belajar_page(1);
            break;
        case UI_SCREEN_LATIHAN:
            if (!lv_obj_has_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN)) break;
            s_latihan.focus = (s_latihan.focus + 1U) % 4U;
            update_latihan_focus();
            break;
        case UI_SCREEN_LATIHAN_RESULT:
            s_result.focus = (s_result.focus + 1U) % 2U;
            update_result_focus();
            break;
        default:
            break;
    }
}

/* Update the current learning page and progress indicator. */
void ui_belajar_set_content(const char *title, const char *summary,
                            int page, int total_pages) {
    char page_text[32];
    if (page < 1) page = 1;
    if (total_pages < 1) total_pages = 1;
    if (page > total_pages) page = total_pages;

    lv_label_set_text(s_belajar.title, title ? title : "Materi NARA");
    lv_label_set_text(s_belajar.summary, summary ? summary : "Konten materi belum tersedia.");
    snprintf(page_text, sizeof(page_text), "Halaman %d/%d", page, total_pages);
    lv_label_set_text(s_belajar.page, page_text);
    lv_bar_set_value(s_belajar.progress, (page * 100) / total_pages, LV_ANIM_ON);
}

/* Update quiz question, choices, and counter. */
void ui_latihan_set_question(const char *question, const char *const options[4],
                             int question_index, int total_questions) {
    static const char *prefix[] = {"A", "B", "C", "D"};
    char counter[20];
    char option_text[64];

    snprintf(counter, sizeof(counter), "Soal %d/%d", question_index, total_questions);
    lv_label_set_text(s_latihan.counter, counter);
    lv_label_set_text(s_latihan.question, question ? question : "Pertanyaan belum tersedia.");
    for (int i = 0; i < 4; ++i) {
        snprintf(option_text, sizeof(option_text), "%s. %s", prefix[i],
                 options && options[i] ? options[i] : "-");
        lv_label_set_text(s_latihan.option_labels[i], option_text);
    }
    s_latihan.focus = 0;
    update_latihan_focus();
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
    lv_timer_set_repeat_count(s_latihan.feedback_timer, 1);
}

/* Update the score and open the result screen. */
void ui_latihan_show_result(int score, int total) {
    char value[24];
    snprintf(value, sizeof(value), "%d / %d", score, total);
    lv_label_set_text(s_result.score, value);
    s_result.focus = 0;
    update_result_focus();
    ui_show_screen(UI_SCREEN_LATIHAN_RESULT);
}

/* Switch voice text and waveform animation state. */
void ui_voice_set_state(ui_voice_state_t state) {
    s_voice.state = state;
    if (state == UI_VOICE_LISTENING) {
        lv_label_set_text(s_voice.status, "Mendengarkan...");
        lv_obj_set_style_bg_color(s_voice.mic, C_PINK, 0);
    } else if (state == UI_VOICE_ANSWERING) {
        lv_label_set_text(s_voice.status, "AI menjawab...");
        lv_obj_set_style_bg_color(s_voice.mic, C_PURPLE, 0);
    } else {
        lv_label_set_text(s_voice.status, "Tekan OK untuk bicara");
        lv_obj_set_style_bg_color(s_voice.mic, C_BLUE, 0);
    }
    start_voice_animation(s_active_screen == UI_SCREEN_VOICE && state == UI_VOICE_LISTENING);
}

/* Show the latest user question and AI answer in the speech card. */
void ui_voice_set_answer(const char *question, const char *answer) {
    char text[256];
    snprintf(text, sizeof(text), "Kamu: %s\nNARA: %s",
             question ? question : "-", answer ? answer : "-");
    lv_label_set_text(s_voice.speech_text, text);
    lv_obj_remove_flag(s_voice.speech, LV_OBJ_FLAG_HIDDEN);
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

/* Define the small reusable NARA design system. */
static void create_styles(void) {
    if (s_styles_ready) return;

    lv_style_init(&s_style_screen);
    lv_style_set_bg_color(&s_style_screen, C_BG);
    lv_style_set_bg_opa(&s_style_screen, LV_OPA_COVER);
    lv_style_set_border_width(&s_style_screen, 0);
    lv_style_set_pad_all(&s_style_screen, 0);

    lv_style_init(&s_style_card);
    lv_style_set_bg_color(&s_style_card, C_WHITE);
    lv_style_set_bg_opa(&s_style_card, LV_OPA_COVER);
    lv_style_set_border_color(&s_style_card, C_LINE);
    lv_style_set_border_width(&s_style_card, 1);
    lv_style_set_radius(&s_style_card, UI_CARD_RADIUS);
    lv_style_set_shadow_color(&s_style_card, lv_color_hex(0x485171));
    lv_style_set_shadow_opa(&s_style_card, LV_OPA_10);
    lv_style_set_shadow_width(&s_style_card, 8);
    lv_style_set_shadow_offset_y(&s_style_card, 3);
    lv_style_set_pad_all(&s_style_card, 10);

    lv_style_init(&s_style_focus);
    lv_style_set_border_color(&s_style_focus, C_PINK);
    lv_style_set_border_width(&s_style_focus, UI_FOCUS_WIDTH);
    lv_style_set_shadow_color(&s_style_focus, C_PINK);
    lv_style_set_shadow_opa(&s_style_focus, LV_OPA_20);
    lv_style_set_shadow_width(&s_style_focus, 10);
    lv_style_set_transform_width(&s_style_focus, 2);
    lv_style_set_transform_height(&s_style_focus, 2);

    lv_style_init(&s_style_header);
    lv_style_set_bg_opa(&s_style_header, LV_OPA_TRANSP);
    lv_style_set_border_width(&s_style_header, 0);
    lv_style_set_pad_all(&s_style_header, 0);
    s_styles_ready = true;
}

/* Create a full-screen non-scrollable LVGL screen. */
static lv_obj_t *screen_create(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_add_style(screen, &s_style_screen, 0);
    lv_obj_set_size(screen, UI_WIDTH, UI_HEIGHT);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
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

/* Create a compact header no taller than 34 pixels. */
static lv_obj_t *header_create(lv_obj_t *parent, const char *title,
                               const char *right_text, bool show_back) {
    lv_obj_t *header = lv_obj_create(parent);
    lv_obj_add_style(header, &s_style_header, 0);
    lv_obj_set_pos(header, UI_MARGIN, 0);
    lv_obj_set_size(header, UI_WIDTH - UI_MARGIN * 2, UI_HEADER_HEIGHT);
    lv_obj_remove_flag(header, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title_label = label_create(header, title, FONT_20, C_TEXT);
    lv_obj_align(title_label, LV_ALIGN_LEFT_MID, show_back ? 22 : 0, 0);
    if (show_back) {
        lv_obj_t *back = label_create(header, LV_SYMBOL_LEFT, FONT_20, C_PINK);
        lv_obj_align(back, LV_ALIGN_LEFT_MID, 0, 0);
    }
    if (right_text) {
        lv_obj_t *right = label_create(header, right_text, LV_FONT_DEFAULT, C_MUTED);
        lv_obj_align(right, LV_ALIGN_RIGHT_MID, 0, 0);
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
    for (int i = 0; i < 4; ++i) set_focus(s_home.cards[i], i == s_home.focus);
}

static void update_latihan_focus(void) {
    for (int i = 0; i < 4; ++i) set_focus(s_latihan.options[i], i == s_latihan.focus);
}

static void update_result_focus(void) {
    for (int i = 0; i < 2; ++i) set_focus(s_result.buttons[i], i == s_result.focus);
}

/* Build the animated splash screen. */
static void create_splash(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_SPLASH] = screen;

    lv_obj_t *mark = card_create(screen, 126, 38, 68, 68);
    lv_obj_set_style_bg_color(mark, C_BLUE, 0);
    lv_obj_set_style_border_width(mark, 0, 0);
    lv_obj_set_style_radius(mark, 22, 0);
    lv_obj_t *mark_text = label_create(mark, "</>", FONT_20, C_WHITE);
    lv_obj_center(mark_text);

    lv_obj_t *name = label_create(screen, "NARA", FONT_40, C_TEXT);
    lv_obj_align(name, LV_ALIGN_TOP_MID, 0, 116);
    lv_obj_t *tagline = label_create(screen, "Belajar AI untuk Semua", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(tagline, LV_ALIGN_TOP_MID, 0, 156);

    lv_obj_t *spinner = lv_spinner_create(screen);
    lv_obj_set_size(spinner, 26, 26);
    lv_obj_set_style_arc_color(spinner, C_BLUE_SOFT, LV_PART_MAIN);
    lv_obj_set_style_arc_color(spinner, C_PINK, LV_PART_INDICATOR);
    lv_obj_align(spinner, LV_ALIGN_TOP_MID, 0, 190);
}

/* Build the 2x2 mode selector. */
static void create_home(void) {
    static const char *icons[] = {LV_SYMBOL_LIST, LV_SYMBOL_EDIT, LV_SYMBOL_AUDIO, LV_SYMBOL_SETTINGS};
    static const char *names[] = {"BELAJAR", "LATIHAN", "VOICE", "SETTING"};
    static const uint32_t colors[] = {0x4D8DFF, 0x8D70F8, 0xFF4F9A, 0x28B98B};
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_HOME] = screen;
    s_home.screen = screen;

    header_create(screen, "NARA", NULL, false);
    s_home.wifi_dot = lv_obj_create(screen);
    lv_obj_remove_style_all(s_home.wifi_dot);
    lv_obj_set_size(s_home.wifi_dot, 8, 8);
    lv_obj_set_style_radius(s_home.wifi_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_home.wifi_dot, C_MINT, 0);
    lv_obj_set_style_bg_opa(s_home.wifi_dot, LV_OPA_COVER, 0);
    lv_obj_set_pos(s_home.wifi_dot, 257, 13);
    lv_obj_t *wifi = label_create(screen, LV_SYMBOL_WIFI, LV_FONT_DEFAULT, C_MUTED);
    lv_obj_set_pos(wifi, 273, 8);

    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        lv_obj_t *card = card_create(screen, 10 + col * 155, 42 + row * 94, 145, 84);
        s_home.cards[i] = card;

        lv_obj_t *icon_box = lv_obj_create(card);
        lv_obj_remove_style_all(icon_box);
        lv_obj_set_size(icon_box, 40, 40);
        lv_obj_set_style_radius(icon_box, 13, 0);
        lv_obj_set_style_bg_color(icon_box, lv_color_hex(colors[i]), 0);
        lv_obj_set_style_bg_opa(icon_box, LV_OPA_COVER, 0);
        lv_obj_align(icon_box, LV_ALIGN_LEFT_MID, 1, 0);
        lv_obj_t *icon = label_create(icon_box, icons[i], FONT_20, C_WHITE);
        lv_obj_center(icon);

        lv_obj_t *name = label_create(card, names[i], LV_FONT_DEFAULT, C_TEXT);
        lv_obj_set_style_text_font(name, LV_FONT_DEFAULT, 0);
        lv_obj_align(name, LV_ALIGN_LEFT_MID, 52, -5);
        lv_obj_t *hint = label_create(card, "Pilih mode", LV_FONT_DEFAULT, C_MUTED);
        lv_obj_set_style_text_font(hint, LV_FONT_DEFAULT, 0);
        lv_obj_align(hint, LV_ALIGN_LEFT_MID, 52, 14);
    }
    s_home.focus = 0;
    update_home_focus();
}

/* Build the paged learning screen. */
static void create_belajar(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_BELAJAR] = screen;
    s_belajar.screen = screen;
    header_create(screen, "BELAJAR", "OK: kembali", true);

    lv_obj_t *card = card_create(screen, 10, 40, 300, 154);
    s_belajar.title = label_create(card, "STRUKTUR HTML", FONT_20, C_BLUE);
    lv_obj_set_width(s_belajar.title, 276);
    lv_obj_align(s_belajar.title, LV_ALIGN_TOP_LEFT, 0, 0);

    s_belajar.summary = label_create(card,
        "HTML digunakan untuk membuat struktur dasar sebuah halaman web.",
        LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_belajar.summary, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_belajar.summary, 276, 82);
    lv_obj_align(s_belajar.summary, LV_ALIGN_TOP_LEFT, 0, 33);

    lv_obj_t *code = label_create(card, "<html>  <body>", LV_FONT_DEFAULT, C_PURPLE);
    lv_obj_align(code, LV_ALIGN_BOTTOM_LEFT, 0, 1);

    s_belajar.progress = lv_bar_create(screen);
    lv_obj_set_size(s_belajar.progress, 190, 8);
    lv_obj_set_style_bg_color(s_belajar.progress, C_BLUE_SOFT, LV_PART_MAIN);
    lv_obj_set_style_bg_color(s_belajar.progress, C_BLUE, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_belajar.progress, 4, LV_PART_MAIN);
    lv_obj_set_style_radius(s_belajar.progress, 4, LV_PART_INDICATOR);
    lv_obj_set_pos(s_belajar.progress, 65, 205);
    lv_bar_set_value(s_belajar.progress, 40, LV_ANIM_OFF);

    lv_obj_t *left = label_create(screen, LV_SYMBOL_LEFT, FONT_20, C_PINK);
    lv_obj_set_pos(left, 11, 199);
    lv_obj_t *right = label_create(screen, LV_SYMBOL_RIGHT, FONT_20, C_PINK);
    lv_obj_set_pos(right, 292, 199);
    s_belajar.page = label_create(screen, "Halaman 2/5", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_belajar.page, LV_ALIGN_BOTTOM_MID, 0, -9);
}

/* Build the four-option quiz screen and feedback overlay. */
static void create_latihan(void) {
    static const char *default_options[] = {"<div>", "<p>", "<h1>", "<br>"};
    static const char *prefix[] = {"A", "B", "C", "D"};
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_LATIHAN] = screen;
    s_latihan.screen = screen;

    header_create(screen, "LATIHAN", NULL, true);
    s_latihan.counter = label_create(screen, "Soal 1/10", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(s_latihan.counter, LV_ALIGN_TOP_RIGHT, -10, 9);

    s_latihan.question = label_create(screen, "Tag HTML untuk membuat paragraf adalah?", FONT_20, C_TEXT);
    lv_label_set_long_mode(s_latihan.question, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_latihan.question, 296, 47);
    lv_obj_set_pos(s_latihan.question, 12, 39);

    for (int i = 0; i < 4; ++i) {
        int col = i % 2;
        int row = i / 2;
        s_latihan.options[i] = card_create(screen, 10 + col * 155, 92 + row * 66, 145, 56);
        char option[48];
        snprintf(option, sizeof(option), "%s. %s", prefix[i], default_options[i]);
        s_latihan.option_labels[i] = label_create(s_latihan.options[i], option, LV_FONT_DEFAULT, C_TEXT);
        lv_obj_center(s_latihan.option_labels[i]);
    }
    s_latihan.focus = 0;
    update_latihan_focus();

    s_latihan.feedback = card_create(screen, 66, 80, 188, 80);
    lv_obj_set_style_border_width(s_latihan.feedback, 2, 0);
    s_latihan.feedback_text = label_create(s_latihan.feedback, LV_SYMBOL_OK "  BENAR!", FONT_20, C_MINT);
    lv_obj_center(s_latihan.feedback_text);
    lv_obj_add_flag(s_latihan.feedback, LV_OBJ_FLAG_HIDDEN);
}

/* Build the final score and two-action result screen. */
static void create_result(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_LATIHAN_RESULT] = screen;
    s_result.screen = screen;

    lv_obj_t *star = label_create(screen, LV_SYMBOL_OK, FONT_28, C_YELLOW);
    lv_obj_align(star, LV_ALIGN_TOP_MID, 0, 22);
    lv_obj_t *done = label_create(screen, "SELESAI!", FONT_28, C_TEXT);
    lv_obj_align(done, LV_ALIGN_TOP_MID, 0, 56);
    lv_obj_t *caption = label_create(screen, "Skor kamu", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(caption, LV_ALIGN_TOP_MID, 0, 89);
    s_result.score = label_create(screen, "8 / 10", FONT_40, C_BLUE);
    lv_obj_align(s_result.score, LV_ALIGN_TOP_MID, 0, 110);
    lv_obj_t *message = label_create(screen, "Hebat! Terus belajar.", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 156);

    s_result.buttons[0] = card_create(screen, 30, 187, 122, 43);
    s_result.buttons[1] = card_create(screen, 168, 187, 122, 43);
    lv_obj_t *retry = label_create(s_result.buttons[0], LV_SYMBOL_REFRESH "  ULANGI", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_t *finish = label_create(s_result.buttons[1], LV_SYMBOL_HOME "  SELESAI", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_center(retry);
    lv_obj_center(finish);
    s_result.focus = 0;
    update_result_focus();
}

/* Build the microphone, waveform, and optional answer card. */
static void create_voice(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_VOICE] = screen;
    s_voice.screen = screen;
    s_voice.state = UI_VOICE_IDLE;
    header_create(screen, "VOICE", "KIRI: kembali", true);

    s_voice.mic = lv_obj_create(screen);
    lv_obj_remove_style_all(s_voice.mic);
    lv_obj_set_size(s_voice.mic, 72, 72);
    lv_obj_set_style_radius(s_voice.mic, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(s_voice.mic, C_BLUE, 0);
    lv_obj_set_style_bg_opa(s_voice.mic, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_color(s_voice.mic, C_BLUE, 0);
    lv_obj_set_style_shadow_opa(s_voice.mic, LV_OPA_20, 0);
    lv_obj_set_style_shadow_width(s_voice.mic, 16, 0);
    lv_obj_align(s_voice.mic, LV_ALIGN_TOP_MID, 0, 43);
    lv_obj_t *mic_icon = label_create(s_voice.mic, LV_SYMBOL_AUDIO, FONT_28, C_WHITE);
    lv_obj_center(mic_icon);

    s_voice.status = label_create(screen, "Tekan OK untuk bicara", FONT_20, C_TEXT);
    lv_obj_align(s_voice.status, LV_ALIGN_TOP_MID, 0, 122);

    static const int heights[] = {10, 20, 14, 28, 16, 23, 11};
    for (int i = 0; i < 7; ++i) {
        s_voice.wave[i] = lv_obj_create(screen);
        lv_obj_remove_style_all(s_voice.wave[i]);
        lv_obj_set_size(s_voice.wave[i], 7, heights[i]);
        lv_obj_set_style_radius(s_voice.wave[i], 4, 0);
        lv_obj_set_style_bg_color(s_voice.wave[i], i % 2 ? C_PINK : C_PURPLE, 0);
        lv_obj_set_style_bg_opa(s_voice.wave[i], LV_OPA_COVER, 0);
        lv_obj_align(s_voice.wave[i], LV_ALIGN_TOP_MID, (i - 3) * 15, 158 + (28 - heights[i]) / 2);
    }

    lv_obj_t *hint = label_create(screen, "OK bicara   |   KIRI kembali", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -10);

    s_voice.speech = card_create(screen, 10, 112, 300, 91);
    s_voice.speech_text = label_create(s_voice.speech, "Kamu: -\nNARA: -", LV_FONT_DEFAULT, C_TEXT);
    lv_label_set_long_mode(s_voice.speech_text, LV_LABEL_LONG_WRAP);
    lv_obj_set_size(s_voice.speech_text, 276, 68);
    lv_obj_center(s_voice.speech_text);
    lv_obj_add_flag(s_voice.speech, LV_OBJ_FLAG_HIDDEN);
}

/* Build the pairing code and connection status screen. */
static void create_pairing(void) {
    lv_obj_t *screen = screen_create();
    s_screens[UI_SCREEN_PAIRING] = screen;
    s_pairing.screen = screen;
    header_create(screen, "SETTING", "KIRI: kembali", true);

    lv_obj_t *card = card_create(screen, 10, 40, 300, 139);
    lv_obj_t *label = label_create(card, "PAIR DEVICE", LV_FONT_DEFAULT, C_PURPLE);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 0);
    s_pairing.code = label_create(card, "482 731", FONT_40, C_TEXT);
    lv_obj_align(s_pairing.code, LV_ALIGN_TOP_MID, 0, 27);

    s_pairing.wifi_dot = lv_obj_create(card);
    s_pairing.mqtt_dot = lv_obj_create(card);
    lv_obj_t *dots[] = {s_pairing.wifi_dot, s_pairing.mqtt_dot};
    for (int i = 0; i < 2; ++i) {
        lv_obj_remove_style_all(dots[i]);
        lv_obj_set_size(dots[i], 8, 8);
        lv_obj_set_style_radius(dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(dots[i], C_MINT, 0);
        lv_obj_set_style_bg_opa(dots[i], LV_OPA_COVER, 0);
    }
    lv_obj_set_pos(s_pairing.wifi_dot, 28, 93);
    lv_obj_set_pos(s_pairing.mqtt_dot, 160, 93);
    lv_obj_t *wifi_name = label_create(card, "WiFi", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_t *mqtt_name = label_create(card, "MQTT", LV_FONT_DEFAULT, C_MUTED);
    lv_obj_set_pos(wifi_name, 42, 88);
    lv_obj_set_pos(mqtt_name, 174, 88);
    s_pairing.wifi_text = label_create(card, "Connected", LV_FONT_DEFAULT, C_TEXT);
    s_pairing.mqtt_text = label_create(card, "Connected", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_set_pos(s_pairing.wifi_text, 42, 106);
    lv_obj_set_pos(s_pairing.mqtt_text, 174, 106);

    s_pairing.action = card_create(screen, 58, 190, 204, 42);
    lv_obj_t *action = label_create(s_pairing.action, LV_SYMBOL_REFRESH "  REFRESH PAIRING", LV_FONT_DEFAULT, C_TEXT);
    lv_obj_center(action);
    set_focus(s_pairing.action, true);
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
    static const int base[] = {10, 20, 14, 28, 16, 23, 11};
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
        lv_anim_set_values(&anim, 8, 30 - (i % 3) * 3);
        lv_anim_set_duration(&anim, 360 + i * 45);
        lv_anim_set_playback_duration(&anim, 360 + i * 45);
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
