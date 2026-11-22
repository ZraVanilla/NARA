#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <termios.h>
#include <fcntl.h>
#include "lvgl.h"
#include "src/drivers/x11/lv_x11.h"
#include "ui.h"

/* Built-in demo coding challenges (mix of ARRANGE & FILL) for the simulator */
typedef struct {
    ui_coding_challenge_t ch;
    const char *expected_output;
    const char *explanation;
} sim_coding_item_t;

static const sim_coding_item_t s_sim_coding[] = {
    {
        .ch = {
            .mode = UI_CODING_MODE_ARRANGE,
            .title = "Susun kode agar mencetak angka 8",
            .template_lines = {NULL, NULL, NULL, NULL},
            .template_count = 0,
            .blocks = {"print(a + b)", "a = 5", "b = 3", "print(a - b)"},
            .block_count = 4,
            .slot_count = 3,
        },
        .expected_output = "8",
        .explanation = "Definisikan a dan b dulu, lalu cetak a + b.",
    },
    {
        .ch = {
            .mode = UI_CODING_MODE_FILL,
            .title = "Lengkapi loop mencetak 0, 1, 2",
            .template_lines = {"for i in ___(3):", "    ___(i)", NULL, NULL},
            .template_count = 2,
            .blocks = {"range", "print", "len", "while"},
            .block_count = 4,
            .slot_count = 2,
        },
        .expected_output = "0\n1\n2",
        .explanation = "range(3) menghasilkan 0, 1, 2 lalu print(i) mencetaknya.",
    },
    {
        .ch = {
            .mode = UI_CODING_MODE_ARRANGE,
            .title = "Susun percabangan cek nilai lulus",
            .template_lines = {NULL, NULL, NULL, NULL},
            .template_count = 0,
            .blocks = {"    print('Lulus')", "nilai = 85", "if nilai >= 75:", "    print('Ulang')"},
            .block_count = 4,
            .slot_count = 3,
        },
        .expected_output = "Lulus",
        .explanation = "Isi nilai = 85, cek if nilai >= 75:, lalu cetak 'Lulus'.",
    },
    {
        .ch = {
            .mode = UI_CODING_MODE_FILL,
            .title = "Hitung jumlah data sensor",
            .template_lines = {"data = [12, 18, 25, 30]", "n = ___(data)", "___(n)", NULL},
            .template_count = 3,
            .blocks = {"len", "print", "sum", "max"},
            .block_count = 4,
            .slot_count = 2,
        },
        .expected_output = "4",
        .explanation = "len(data) menghitung jumlah item, lalu print(n) menampilkannya.",
    },
};
static const int s_sim_coding_count = (int)(sizeof(s_sim_coding) / sizeof(s_sim_coding[0]));
static int s_sim_coding_idx = 0;
static int s_sim_coding_score = 0;

static void sim_load_coding_challenge(int idx) {
    if (idx < 0 || idx >= s_sim_coding_count) idx = 0;
    s_sim_coding_idx = idx;
    ui_coding_set_challenge(&s_sim_coding[idx].ch, idx + 1, s_sim_coding_count);
}

/* Weak callback overrides */
void on_splash_finished(void) {
    printf("\n[NARA TFT] Splash Selesai -> Masuk ke HOME Dashboard\n");
    ui_show_screen(UI_SCREEN_HOME);
}

bool on_mode_selected(int mode) {
    printf("[NARA TFT] Menu Terpilih: Mode %d\n", mode);
    if (mode == UI_MODE_BELAJAR) {
        printf("  -> Membuka Layar BELAJAR (Katalog)\n");
        ui_show_screen(UI_SCREEN_BELAJAR);
    } else if (mode == UI_MODE_LATIHAN) {
        printf("  -> Membuka Layar LATIHAN (Kuis)\n");
        ui_show_screen(UI_SCREEN_LATIHAN);
    } else if (mode == UI_MODE_VOICE) {
        printf("  -> Membuka Layar VOICE AI (Tutor)\n");
        ui_show_screen(UI_SCREEN_VOICE);
    } else if (mode == UI_MODE_CODING) {
        printf("  -> Membuka Layar CODING LAB\n");
        s_sim_coding_score = 0;
        sim_load_coding_challenge(0);
        ui_show_screen(UI_SCREEN_CODING);
    } else if (mode == UI_MODE_SETTING) {
        printf("  -> Membuka Layar PENGATURAN (Pairing)\n");
        ui_show_screen(UI_SCREEN_PAIRING);
    }
    return true;
}

void on_belajar_select(int material_index) {
    printf("[NARA TFT] Membuka Materi #%d\n", material_index);
    ui_belajar_set_content("BAB 2: Berpikir Komputasional",
                           "Dekomposisi adalah teknik memecah masalah besar menjadi bagian kecil yang mudah diselesaikan. "
                           "Pada konsol NARA, sensor dan tombol diprogram secara bertahap.", 1, 4);
}

void on_belajar_retry(void) {
    printf("[NARA TFT] Belajar: Coba lagi\n");
}

void on_belajar_page(int delta) {
    printf("[NARA TFT] Belajar: Ganti Halaman (delta=%d)\n", delta);
}

void on_latihan_answer(int option_index) {
    printf("[NARA TFT] Latihan: Jawaban dipilih index %d\n", option_index);
    ui_latihan_show_feedback(option_index == 0); // Opsi A benar
}

void on_coding_run(const char *code) {
    printf("[NARA TFT] Menjalankan kode Python:\n%s\n---\n", code ? code : "");
    FILE *tmp = fopen("/tmp/nara_sim_code.py", "w");
    if (!tmp) {
        ui_coding_show_loading(false);
        ui_coding_show_feedback(false, "Gagal membuat file sementara", "");
        return;
    }
    fputs(code ? code : "", tmp);
    fputc('\n', tmp);
    fclose(tmp);

    char out[256] = {0};
    FILE *pipe = popen("python3 /tmp/nara_sim_code.py 2>&1", "r");
    if (pipe) {
        size_t n = fread(out, 1, sizeof(out) - 1, pipe);
        out[n] = '\0';
        pclose(pipe);
    }
    /* Trim trailing whitespace/newline */
    size_t len = strlen(out);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r' || out[len - 1] == ' ')) {
        out[--len] = '\0';
    }

    const sim_coding_item_t *cur = &s_sim_coding[s_sim_coding_idx];
    bool passed = (strcmp(out, cur->expected_output) == 0);
    if (passed) s_sim_coding_score++;

    char detail[160];
    if (passed) {
        snprintf(detail, sizeof(detail), "%s", cur->explanation);
    } else {
        snprintf(detail, sizeof(detail), "Target: %s | %s",
                 cur->expected_output, cur->explanation);
    }
    printf("[NARA TFT] Output: '%s' (passed=%d)\n", out, passed);
    ui_coding_show_loading(false);
    ui_coding_show_feedback(passed, out[0] ? out : "(tidak ada output)", detail);
}

void on_coding_next(void) {
    if (s_sim_coding_idx + 1 >= s_sim_coding_count) {
        ui_coding_show_result(s_sim_coding_score, s_sim_coding_count);
    } else {
        sim_load_coding_challenge(s_sim_coding_idx + 1);
    }
}

bool on_result_action(bool coding, ui_result_action_t action) {
    printf("[NARA TFT] Result Action: %d -> Kembali Home\n", action);
    ui_show_screen(UI_SCREEN_HOME);
    return true;
}

void on_result_review_page(bool coding, int delta) {
    printf("[NARA TFT] Review Page delta: %d\n", delta);
}

static lv_timer_t *s_sim_cam_timer = NULL;
static uint16_t s_sim_cam_buf[320 * 200];
static int s_sim_cam_tick = 0;

static void sim_cam_timer_cb(lv_timer_t *timer) {
    (void)timer;
    if (!ui_voice_viewfinder_active()) return;
    s_sim_cam_tick += 4;
    int scan_y = s_sim_cam_tick % 200;
    for (int y = 0; y < 200; ++y) {
        for (int x = 0; x < 320; ++x) {
            /* Simulated warm desk + notebook paper + live scanline */
            uint16_t col;
            if (y == scan_y || y == (scan_y + 1) % 200) {
                col = 0x1E94; /* bright mint scanline */
            } else if (x > 60 && x < 260 && y > 35 && y < 165) {
                /* Simulated white notebook page with text lines */
                bool line = ((y - 50) % 18 == 0) && x > 80 && x < 240;
                col = line ? 0x39E7 : 0xF7BE;
            } else {
                /* Desk gradient background */
                uint8_t b = (uint8_t)(8 + (y / 14));
                col = (uint16_t)((4 << 11) | (12 << 5) | b);
            }
            s_sim_cam_buf[y * 320 + x] = col;
        }
    }
    ui_voice_update_camera_frame((const uint8_t *)s_sim_cam_buf, 320, 200);
}

void on_camera_preview_toggle(bool active) {
    printf("[NARA TFT] Live Camera Viewfinder: %s\n", active ? "ON" : "OFF");
    if (active) {
        if (!s_sim_cam_timer) s_sim_cam_timer = lv_timer_create(sim_cam_timer_cb, 80, NULL);
        sim_cam_timer_cb(NULL);
    } else if (s_sim_cam_timer) {
        lv_timer_delete(s_sim_cam_timer);
        s_sim_cam_timer = NULL;
    }
}

void on_voice_action(bool vision) {
    int vmode = ui_voice_get_mode();
    printf("[NARA TFT] Voice AI action (vision=%d, mode=%d)\n", vision, vmode);
    if (vision && vmode == 1) {
        ui_voice_set_answer("[Foto Soal] Berapa hasil 2x + 4 = 10?",
                            "Langkah 1: kurangi kedua sisi dengan 4 jadi 2x = 6. "
                            "Langkah 2: bagi 2, maka x = 3!");
    } else if (vision && vmode == 2) {
        ui_voice_set_answer("[Foto Komponen] Ini modul apa ya?",
                            "Itu sensor ultrasonik HC-SR04 untuk mengukur jarak. "
                            "Hubungkan VCC ke 5V, GND ke ground, serta Trig & Echo ke GPIO.");
    } else {
        ui_voice_set_answer("Apa fungsi loop for di Python?",
                            "Loop for dipakai untuk mengulang perintah pada setiap elemen data atau rentang angka dengan rapi.");
    }
}

void on_setting_action(int action) {
    printf("[NARA TFT] Setting Action: %d\n", action);
}

static void handle_key_code(uint32_t key) {
    if (key == 'q' || key == 'Q') {
        printf("\n[NARA TFT] Keluar dari simulator.\n");
        exit(0);
    }
    if (key == LV_KEY_UP || key == 'w' || key == 'W') {
        ui_handle_key_up();
    } else if (key == LV_KEY_DOWN || key == 's' || key == 'S') {
        ui_handle_key_down();
    } else if (key == LV_KEY_LEFT || key == 'a' || key == 'A') {
        ui_handle_key_left();
    } else if (key == LV_KEY_RIGHT || key == 'd' || key == 'D') {
        ui_handle_key_right();
    } else if (key == LV_KEY_ENTER || key == '\n' || key == '\r' || key == ' ') {
        if (ui_get_active_screen() == UI_SCREEN_SPLASH) {
            nara_ui_splash_exit_slide();
        } else {
            ui_handle_key_ok();
        }
    } else if (key == LV_KEY_ESC || key == LV_KEY_BACKSPACE || key == 'b' || key == 'B') {
        ui_handle_key_back();
    } else if (key == '0' || key == 'r' || key == 'R') {
        ui_show_screen(UI_SCREEN_SPLASH);
        nara_ui_play_splash_anim();
    } else if (key == '1') {
        ui_show_screen(UI_SCREEN_HOME);
    } else if (key == '2') {
        ui_show_screen(UI_SCREEN_BELAJAR);
    } else if (key == '3') {
        ui_show_screen(UI_SCREEN_LATIHAN);
    } else if (key == '4') {
        ui_show_screen(UI_SCREEN_VOICE);
    } else if (key == '5') {
        ui_show_screen(UI_SCREEN_CODING);
    } else if (key == '6') {
        ui_show_screen(UI_SCREEN_PAIRING);
    } else if (key == '7') {
        ui_latihan_show_result(8, 10);
        ui_show_screen(UI_SCREEN_LATIHAN_RESULT);
    } else if (key == '8') {
        ui_show_screen(UI_SCREEN_FOCUS);
    } else if (key == '9') {
        ui_show_screen(UI_SCREEN_PROFILE);
    } else if (key == 'f' || key == 'F') {
        ui_show_screen(UI_SCREEN_FOCUS);
    } else if (key == 'p' || key == 'P') {
        ui_show_screen(UI_SCREEN_PROFILE);
    } else if (key == 't' || key == 'T') {
        static bool speak_open = false;
        speak_open = !speak_open;
        if (speak_open) {
            ui_companion_show_speak(
                "NARA BERBICARA",
                "Ups, kode kamu di Penjumlahan Dua Angka masih ada SyntaxError. "
                "Coba periksa tanda kurung atau titik dua lalu jalankan lagi ya!"
            );
        } else {
            ui_companion_hide_speak();
        }
    }
}

static void on_x11_key_event(lv_event_t *e) {
    uint32_t key = lv_event_get_key(e);
    handle_key_code(key);
}

/* Thread pembaca tombol keyboard dari terminal stdin */
static void *terminal_input_thread(void *arg) {
    (void)arg;
    if (!isatty(STDIN_FILENO)) {
        while (1) sleep(1);
        return NULL;
    }
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    while (1) {
        int c = getchar();
        if (c == EOF) {
            usleep(100000);
            continue;
        }
        if (c == 27) { // Escape sequence
            int c2 = getchar();
            if (c2 == '[') {
                int c3 = getchar();
                if (c3 == 'A') handle_key_code(LV_KEY_UP);
                else if (c3 == 'B') handle_key_code(LV_KEY_DOWN);
                else if (c3 == 'D') handle_key_code(LV_KEY_LEFT);
                else if (c3 == 'C') handle_key_code(LV_KEY_RIGHT);
            } else {
                handle_key_code(LV_KEY_ESC);
            }
        } else {
            handle_key_code((uint32_t)c);
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return NULL;
}

int main(int argc, char **argv) {
    printf("===============================================================\n");
    printf(" 🎮 NARA TFT NATIVE LVGL 9 SIMULATOR — REAL PIXEL DISPLAY\n");
    printf("===============================================================\n");

    lv_init();

    int win_w = 480; // Layar 4.0 Inch ILI9488
    int win_h = 320;
    const char *title = "NARA 4.0\" TFT (ILI9488 480x320) - Real LVGL Engine";

    printf("[SIMULATOR] Membuka window X11 berukuran %dx%d (%s)...\n", win_w, win_h, title);
    lv_display_t *disp = lv_x11_window_create(title, win_w, win_h);
    if (!disp) {
        fprintf(stderr, "Error: Gagal membuka window X11. Pastikan DISPLAY=:0 aktif.\n");
        return 1;
    }

    lv_x11_inputs_create(disp, NULL);

    /* Sambungkan keyboard jendela X11 langsung ke event handler tombol konsol */
    lv_group_t *key_group = lv_group_create();
    lv_obj_t *key_sink = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(key_sink);
    lv_obj_set_size(key_sink, 0, 0);
    lv_obj_clear_flag(key_sink, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(key_sink, on_x11_key_event, LV_EVENT_KEY, NULL);
    lv_group_add_obj(key_group, key_sink);
    lv_group_focus_obj(key_sink);

    lv_indev_t *indev = NULL;
    while ((indev = lv_indev_get_next(indev)) != NULL) {
        if (lv_indev_get_type(indev) == LV_INDEV_TYPE_KEYPAD) {
            lv_indev_set_group(indev, key_group);
        }
    }

    printf("[SIMULATOR] Memuat engine antarmuka NARA ui_init()...\n");
    ui_init();

    /* Isi data awal */
    ui_home_set_status(true, true);
    ui_pairing_set_code("842 195");
    ui_pairing_set_status("WiFi: Terhubung (NARA-LAB)", "MQTT: Online (HiveMQ)");
    ui_setting_set_device_info("NARA-001", "0.2.0-pixel");
    ui_profile_set_stats("SMA-10", 140, 4);

    const char *titles[] = {
        "1. Pengenalan AI & Koding",
        "2. Algoritma Dasar",
        "3. Sensor IoT & Gamepad",
        "4. Logika Percabangan",
    };
    ui_belajar_set_catalog(titles, 4);

    const char *opts[] = {
        "A. ADS1115 (ADC 16-bit)",
        "B. MCP23017 (I/O Expander)",
        "C. MAX98357 (I2S DAC)",
        "D. INMP441 (Microphone)"
    };
    ui_latihan_set_question("Komponen apakah yang membaca arah sumbu Joystick analog?", opts, 1, 10);

    /* Jalankan thread input keyboard */
    pthread_t th;
    pthread_create(&th, NULL, terminal_input_thread, NULL);

    printf("\n");
    printf("┌─────────────────────────────────────────────────────────────┐\n");
    printf("│ 🎯 KONTROL TOMBOL KONSOL (Bisa diklik mouse / pakai keyboard):│\n");
    printf("│  • Panah / W A S D : Geser fokus menu (Kiri, Kanan, Atas,   │\n");
    printf("│                      Bawah)                                 │\n");
    printf("│  • Enter / Spasi   : Tombol A (OK / Buka Menu)              │\n");
    printf("│  • Backspace / Esc : Tombol B (Kembali ke Home)             │\n");
    printf("│  • Angka 1 s/d 6   : Lompat langsung ke layar tertentu      │\n");
    printf("│  • Huruf 'Q'       : Keluar dari simulator                  │\n");
    printf("│  • KLIK MOUSE      : Klik langsung pada layar LCD virtual!  │\n");
    printf("└─────────────────────────────────────────────────────────────┘\n\n");

    while (1) {
        uint32_t sleep_ms = lv_timer_handler();
        if (sleep_ms < 5) sleep_ms = 5;
        usleep(sleep_ms * 1000);
    }

    return 0;
}
