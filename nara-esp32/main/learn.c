#include "learn.h"
#include "nara_config.h"
#include "nara_bootstrap.h"
#include "hardware.h"
#include "voice_api.h"
#include "nara_ui.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "cJSON.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "learn"
#define LEARN_API_PATH "/api/v1/devices/learn"
#define LVL_CODING "SMK-10"     /* level soal coding lab (sesuai soal di server) */
#define DEVICE_PARAM "device_id=" NARA_DEVICE_ID
#define LVL "SD"

static void build_learn_base(char *out, size_t cap) {
    const char *base = nara_runtime_api_url();
    size_t blen = strlen(base);
    while (blen > 0 && base[blen - 1] == '/') blen--;
    snprintf(out, cap, "%.*s%s", (int)blen, base, LEARN_API_PATH);
}

#define W 480
#define TEXTLINES 22        // baris teks per layar
#define LINEW 58            // lebar teks per baris (scale 1)

static int lmode = -1;      // 1=belajar, 2=latihan

/* ---------- HTTP helper ---------- */

typedef struct {
    char *buf;
    size_t len;
    size_t cap;
} resp_t;

static esp_err_t on_data(esp_http_client_event_t *evt) {
    resp_t *r = evt->user_data;
    if (evt->event_id != HTTP_EVENT_ON_DATA || evt->data_len <= 0) return ESP_OK;
    if (r->len + evt->data_len + 1 > r->cap) {
        size_t new_cap = (r->len + evt->data_len + 1) * 2;
        char *nb = realloc(r->buf, new_cap);
        if (!nb) return ESP_ERR_NO_MEM;
        r->buf = nb;
        r->cap = new_cap;
    }
    memcpy(r->buf + r->len, evt->data, evt->data_len);
    r->len += evt->data_len;
    r->buf[r->len] = '\0';
    return ESP_OK;
}

static char *http_request(const char *method, const char *url, const char *json_body) {
    resp_t r = {0};
    r.cap = 8192;
    r.buf = malloc(r.cap);
    if (!r.buf) return NULL;
    r.buf[0] = '\0';

    esp_http_client_config_t cfg = {
        .url = url,
        .method = strcmp(method, "POST") == 0 ? HTTP_METHOD_POST : HTTP_METHOD_GET,
        .event_handler = on_data,
        .user_data = &r,
        .timeout_ms = 30000,
        .buffer_size = 4096,
        .buffer_size_tx = 2048,
        .skip_cert_common_name_check = false,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (!c) { free(r.buf); return NULL; }
    if (json_body) {
        esp_http_client_set_header(c, "Content-Type", "application/json");
        esp_http_client_set_post_field(c, json_body, (int)strlen(json_body));
    }
    esp_http_client_set_header(c, "X-NARA-Device-Token", nara_runtime_device_token());
    esp_err_t err = esp_http_client_perform(c);
    int status = esp_http_client_get_status_code(c);
    esp_http_client_cleanup(c);
    if (err != ESP_OK || status < 200 || status >= 300) {
        ESP_LOGE(TAG, "%s %s -> %d err=%d", method, url, status, err);
        free(r.buf);
        return NULL;
    }
    return r.buf;
}

/* ---------- render teks multi-baris ---------- */

static void render_text_block(const char *text, int start_line) {
    nara_display_fill(NARA_COLOR_WHITE);
    nara_display_draw_text_center(4, "NARA", 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
    char line[LINEW + 1];
    int line_no = 0;
    const char *p = text;
    while (*p) {
        if (line_no >= start_line + TEXTLINES) break;
        // ambil sampai maks LINEW karakter atau newline
        int n = 0;
        while (p[n] && p[n] != '\n' && n < LINEW) n++;
        if (n == 0) { line[0] = ' '; line[1] = '\0'; }
        else { memcpy(line, p, n); line[n] = '\0'; }
        if (line_no >= start_line) {
            int y = 20 + (line_no - start_line) * 13;
            nara_display_draw_text(2, y, line, 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        }
        if (p[n] == '\n') { p += n + 1; }
        else { p += n; }
        line_no++;
        if (n == 0 && p[n] == '\0') break;
    }
    // footer halaman
    int total = line_no;
    char foot[32];
    snprintf(foot, sizeof(foot), "PG %d/%d", start_line / TEXTLINES + 1,
             (total + TEXTLINES - 1) / TEXTLINES);
    nara_display_draw_text(W - 7 * (int)strlen(foot) - 4, 226, foot, 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
}

static int count_wrapped_lines(const char *text, int width) {
    if (!text) return 0;
    int n = 0;
    const char *p = text;
    while (*p) {
        int k = 0;
        while (p[k] && p[k] != '\n' && k < width) k++;
        n++;
        p += p[k] == '\n' ? k + 1 : k;
        if (p[0] == '\0' && k == 0) break;
    }
    return n;
}

static int count_lines(const char *text) {
    return count_wrapped_lines(text, LINEW);
}

static void render_text_block_pages(const char *text, int lines, int y0);

/* UI LVGL: render konten belajar / soal latihan ke screen baru */
static void learn_render_content_ui(void);
static void quiz_render_ui(void);
static bool quiz_check_ui(int option_index, bool *correct);

static void learn_show_error(const char *message) {
    if (nara_ui_active()) {
        if (nara_ui_lock()) {
            ui_belajar_show_error(message);
            nara_ui_unlock();
        }
        return;
    }
    nara_display_fill(NARA_COLOR_WHITE);
    nara_display_draw_text_center(110, "MATERI TIDAK TERSEDIA", 1,
                                  NARA_COLOR_BLACK, NARA_COLOR_WHITE);
}

static void quiz_show_error(const char *message) {
    if (nara_ui_active()) {
        if (nara_ui_lock()) {
            ui_latihan_show_error(message);
            nara_ui_unlock();
        }
        return;
    }
    nara_display_fill(NARA_COLOR_WHITE);
    nara_display_draw_text_center(110, "SOAL TIDAK TERSEDIA", 1,
                                  NARA_COLOR_BLACK, NARA_COLOR_WHITE);
}

/* ---------- BELAJAR ---------- */

typedef struct {
    char **titles;
    int *ids;
    int count;
    int sel;
    char *content;
    char *title;
    char source_label[112];
    int page;
} learn_ctx_t;

static learn_ctx_t lc;

static void learn_render_menu(void) {
    nara_display_fill(NARA_COLOR_WHITE);
    nara_display_draw_text_center(4, "MATERI - BELAJAR", 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
    nara_display_draw_text_center(14, "SD Fase C", 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
    for (int i = 0; i < lc.count && i < 12; i++) {
        int y = 30 + i * 16;
        char prefix[4];
        if (i == lc.sel) {
            snprintf(prefix, sizeof(prefix), "> ");
            nara_display_draw_text(4, y, prefix, 1, NARA_COLOR_PINK, NARA_COLOR_WHITE);
            nara_display_draw_text(16, y, lc.titles[i], 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        } else {
            nara_display_draw_text(16, y, lc.titles[i], 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
        }
    }
    nara_display_draw_text(4, 226, "A=PILIH B=MASUK", 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
}

static void learn_clear_list(void) {
    for (int i = 0; i < lc.count; i++) free(lc.titles[i]);
    free(lc.titles);
    free(lc.ids);
    lc.titles = NULL;
    lc.ids = NULL;
    lc.count = 0;
}

static void learn_load_list(void) {
    learn_clear_list();
    free(lc.content);
    free(lc.title);
    lc.content = NULL;
    lc.title = NULL;
    lc.page = 0;
    lc.source_label[0] = '\0';
    char api_base[192], url[256];
    build_learn_base(api_base, sizeof(api_base));
    snprintf(url, sizeof(url), "%s/book-materials?%s", api_base, DEVICE_PARAM);
    char *json = http_request("GET", url, NULL);
    if (!json) {
        learn_show_error("Gagal mengambil materi. Periksa koneksi.");
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *items = root ? cJSON_GetObjectItem(root, "materials") : NULL;
    const cJSON *level = root ? cJSON_GetObjectItem(root, "education_level") : NULL;
    int n = items ? cJSON_GetArraySize(items) : 0;
    lc.titles = calloc(n ? n : 1, sizeof(char *));
    lc.ids = calloc(n ? n : 1, sizeof(int));
    if (!lc.titles || !lc.ids) {
        ESP_LOGE(TAG, "alokasi daftar materi gagal");
        free(lc.titles);
        free(lc.ids);
        lc.titles = NULL;
        lc.ids = NULL;
        cJSON_Delete(root);
        free(json);
        learn_show_error("Memori perangkat tidak cukup.");
        return;
    }
    lc.count = n;
    for (int i = 0; i < n; i++) {
        const cJSON *it = cJSON_GetArrayItem(items, i);
        const cJSON *t = cJSON_GetObjectItem(it, "title");
        const cJSON *id = cJSON_GetObjectItem(it, "id");
        lc.titles[i] = strdup(t && cJSON_IsString(t) ? t->valuestring : "");
        lc.ids[i] = id ? id->valueint : 0;
        if (!lc.titles[i]) {
            ESP_LOGE(TAG, "alokasi judul materi gagal");
            learn_clear_list();
            cJSON_Delete(root);
            free(json);
            learn_show_error("Memori perangkat tidak cukup.");
            return;
        }
    }
    lc.sel = 0;
    if (n && nara_ui_active()) {
        if (nara_ui_lock()) {
            ui_belajar_set_catalog((const char *const *)lc.titles, lc.count);
            if (cJSON_IsString(level)) ui_belajar_set_level_label(level->valuestring);
            nara_ui_unlock();
        }
    } else if (n) {
        learn_render_menu();
    } else {
        learn_show_error("Belum ada rujukan buku untuk kelas ini.");
    }
    cJSON_Delete(root);
    free(json);
}

static void learn_open_material(void) {
    if (lc.count == 0) return;
    char api_base[192], url[256];
    build_learn_base(api_base, sizeof(api_base));
    snprintf(url, sizeof(url), "%s/book-materials/%d?%s", api_base, lc.ids[lc.sel], DEVICE_PARAM);
    char *json = http_request("GET", url, NULL);
    if (!json) {
        learn_show_error("Gagal membuka materi. Periksa koneksi.");
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *c = root ? cJSON_GetObjectItem(root, "content") : NULL;
    const cJSON *t = root ? cJSON_GetObjectItem(root, "title") : NULL;
    const cJSON *source = root ? cJSON_GetObjectItem(root, "source_label") : NULL;
    if (!cJSON_IsString(c) || !cJSON_IsString(t) ||
        !cJSON_IsString(source) || !source->valuestring[0]) {
        cJSON_Delete(root);
        free(json);
        learn_show_error("Respons materi tidak valid.");
        return;
    }
    char *new_content = strdup(c->valuestring);
    char *new_title = strdup(t->valuestring);
    if (!new_content || !new_title) {
        ESP_LOGE(TAG, "alokasi isi materi gagal");
        free(new_content);
        free(new_title);
        cJSON_Delete(root);
        free(json);
        learn_show_error("Memori perangkat tidak cukup.");
        return;
    }
    free(lc.content);
    free(lc.title);
    lc.content = new_content;
    lc.title = new_title;
    snprintf(lc.source_label, sizeof(lc.source_label), "%s", source->valuestring);
    lc.page = 0;
    cJSON_Delete(root);
    free(json);
    learn_render_content_ui();
}

/* ---------- LATIHAN ---------- */

typedef struct {
    int *ids;
    char **texts;
    char **types;
    cJSON **options;   // JSON object per soal (atau NULL)
    char **user_answers;
    char **correct_answers;
    char **explanations;
    bool *correct;
    int count;
    int idx;
    int sel_opt;
    int total_opts;
    int score;         // jawaban benar (untuk UI result)
    int review_idx;
    bool waiting_next; // UI: feedback sudah tampil, OK berikutnya = soal berikutnya
} quiz_ctx_t;

static quiz_ctx_t qc;
static char *qc_feedback;   // pesan hasil terakhir

static bool quiz_item_supported(const cJSON *item) {
    const cJSON *type = item ? cJSON_GetObjectItem(item, "question_type") : NULL;
    const cJSON *id = item ? cJSON_GetObjectItem(item, "id") : NULL;
    const cJSON *text = item ? cJSON_GetObjectItem(item, "question_text") : NULL;
    if (!cJSON_IsString(type) || !cJSON_IsNumber(id) ||
        !cJSON_IsString(text) || !text->valuestring[0]) return false;
    if (strcmp(type->valuestring, "true_false") == 0) return true;
    if (strcmp(type->valuestring, "multiple_choice") != 0) return false;

    static const char *keys[] = {"A", "B", "C", "D"};
    const cJSON *options = cJSON_GetObjectItem(item, "options");
    if (!cJSON_IsObject(options)) return false;
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        const cJSON *option = cJSON_GetObjectItemCaseSensitive(options, keys[i]);
        if (!cJSON_IsString(option) || !option->valuestring[0]) break;
        count++;
    }
    return count >= 2;
}

static void quiz_clear(void) {
    for (int i = 0; i < qc.count; i++) {
        free(qc.texts[i]);
        free(qc.types[i]);
        free(qc.user_answers ? qc.user_answers[i] : NULL);
        free(qc.correct_answers ? qc.correct_answers[i] : NULL);
        free(qc.explanations ? qc.explanations[i] : NULL);
        if (qc.options[i]) cJSON_Delete(qc.options[i]);
    }
    free(qc.ids); free(qc.texts); free(qc.types); free(qc.options);
    free(qc.user_answers); free(qc.correct_answers); free(qc.explanations); free(qc.correct);
    qc.ids = NULL; qc.texts = NULL; qc.types = NULL; qc.options = NULL;
    qc.user_answers = NULL; qc.correct_answers = NULL; qc.explanations = NULL; qc.correct = NULL;
    qc.count = 0;
    free(qc_feedback);
    qc_feedback = NULL;
}

static void quiz_render(void) {
    if (qc.count == 0) return;
    nara_display_fill(NARA_COLOR_WHITE);
    char head[40];
    snprintf(head, sizeof(head), "SOAL %d/%d", qc.idx + 1, qc.count);
    nara_display_draw_text_center(4, head, 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);

    const cJSON *opts = qc.options[qc.idx];
    const char *qtype = qc.types[qc.idx] ? qc.types[qc.idx] : "";
    int opt_count = 0;
    if (opts && cJSON_IsObject(opts)) {
        static const char *keys[] = {"A", "B", "C", "D"};
        for (int i = 0; i < 4; ++i) {
            const cJSON *option = cJSON_GetObjectItemCaseSensitive(opts, keys[i]);
            if (!cJSON_IsString(option) || !option->valuestring[0]) break;
            opt_count++;
        }
    } else if (strcmp(qtype, "true_false") == 0) {
        opt_count = 2;  // Benar / Salah
    }
    qc.total_opts = opt_count;

    if (qc_feedback) {
        // tampilkan feedback: benar/salah + penjelasan
        nara_display_draw_text(2, 18, qc_feedback, 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        nara_display_draw_text(4, 226, "A=NEXT", 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
        return;
    }

    // soal
    int lines = count_lines(qc.texts[qc.idx]);
    if (lines > 5) lines = 5;
    render_text_block_pages(qc.texts[qc.idx], lines, 18);

    // pilihan jawaban
    if (opt_count > 0) {
        int y = 18 + lines * 13 + 8;
        for (int i = 0; i < opt_count && i < 5; i++) {
            char line[LINEW + 2];
            if (strcmp(qtype, "true_false") == 0) {
                snprintf(line, sizeof(line), "%c) %s", 'A' + i, i == 0 ? "Benar" : "Salah");
            } else {
                char key[2] = {(char)('A' + i), '\0'};
                const cJSON *o = cJSON_GetObjectItemCaseSensitive(opts, key);
                if (!o || !cJSON_IsString(o)) continue;
                snprintf(line, sizeof(line), "%c) %s", 'A' + i, o->valuestring);
            }
            int selected = (i == qc.sel_opt);
            nara_display_draw_text(4, y, line, 1, selected ? NARA_COLOR_PINK : NARA_COLOR_MUTED, NARA_COLOR_WHITE);
            y += 13;
        }
        nara_display_draw_text(4, 226, "A=GANTI B=KIRIM", 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
    } else {
        nara_display_draw_text(4, 226, "B=KIRIM JAWABAN", 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
    }
}

// render subset baris soal (untuk area atas layar)
static void render_text_block_pages(const char *text, int lines, int y0) {
    char line[LINEW + 1];
    const char *p = text;
    int l = 0;
    while (*p && l < lines) {
        int n = 0;
        while (p[n] && p[n] != '\n' && n < LINEW) n++;
        if (n == 0) { line[0] = ' '; line[1] = '\0'; }
        else { memcpy(line, p, n); line[n] = '\0'; }
        nara_display_draw_text(2, y0 + l * 13, line, 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        p += p[n] == '\n' ? n + 1 : n;
        l++;
        if (n == 0 && p[0] == '\0') break;
    }
}

static void quiz_load(void) {
    quiz_clear();
    char api_base[192], url[256];
    build_learn_base(api_base, sizeof(api_base));
    snprintf(url, sizeof(url), "%s/practice/questions?%s&question_count=5",
             api_base, DEVICE_PARAM);
    char *json = http_request("GET", url, NULL);
    if (!json) {
        quiz_show_error("Gagal mengambil soal. Periksa koneksi.");
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *items = root ? cJSON_GetObjectItem(root, "questions") : NULL;
    int source_count = cJSON_IsArray(items) ? cJSON_GetArraySize(items) : 0;
    int n = 0;
    for (int i = 0; i < source_count; ++i) {
        if (quiz_item_supported(cJSON_GetArrayItem(items, i))) n++;
    }
    if (n == 0) {
        cJSON_Delete(root);
        free(json);
        quiz_show_error("Tidak ada soal pilihan yang dapat dimainkan.");
        return;
    }
    qc.ids = calloc(n ? n : 1, sizeof(int));
    qc.texts = calloc(n ? n : 1, sizeof(char *));
    qc.types = calloc(n ? n : 1, sizeof(char *));
    qc.options = calloc(n ? n : 1, sizeof(cJSON *));
    qc.user_answers = calloc(n ? n : 1, sizeof(char *));
    qc.correct_answers = calloc(n ? n : 1, sizeof(char *));
    qc.explanations = calloc(n ? n : 1, sizeof(char *));
    qc.correct = calloc(n ? n : 1, sizeof(bool));
    if (!qc.ids || !qc.texts || !qc.types || !qc.options || !qc.user_answers ||
        !qc.correct_answers || !qc.explanations || !qc.correct) {
        ESP_LOGE(TAG, "alokasi soal latihan gagal");
        free(qc.ids); free(qc.texts); free(qc.types); free(qc.options);
        free(qc.user_answers); free(qc.correct_answers); free(qc.explanations); free(qc.correct);
        qc.ids = NULL; qc.texts = NULL; qc.types = NULL; qc.options = NULL;
        qc.user_answers = NULL; qc.correct_answers = NULL; qc.explanations = NULL; qc.correct = NULL;
        cJSON_Delete(root);
        free(json);
        quiz_show_error("Memori perangkat tidak cukup.");
        return;
    }
    qc.count = n;
    int i = 0;
    for (int source = 0; source < source_count; source++) {
        const cJSON *it = cJSON_GetArrayItem(items, source);
        if (!quiz_item_supported(it)) continue;
        const cJSON *id = cJSON_GetObjectItem(it, "id");
        const cJSON *txt = cJSON_GetObjectItem(it, "question_text");
        const cJSON *typ = cJSON_GetObjectItem(it, "question_type");
        const cJSON *opt = cJSON_GetObjectItem(it, "options");
        qc.ids[i] = id ? id->valueint : 0;
        qc.texts[i] = strdup(txt && cJSON_IsString(txt) ? txt->valuestring : "");
        qc.types[i] = strdup(typ && cJSON_IsString(typ) ? typ->valuestring : "");
        qc.options[i] = opt && cJSON_IsObject(opt) ? cJSON_Duplicate(opt, 1) : NULL;
        const bool needs_options = qc.types[i] && strcmp(qc.types[i], "multiple_choice") == 0;
        if (!qc.texts[i] || !qc.types[i] || (needs_options && !qc.options[i])) {
            ESP_LOGE(TAG, "alokasi data soal latihan gagal");
            quiz_clear();
            cJSON_Delete(root);
            free(json);
            quiz_show_error("Memori perangkat tidak cukup.");
            return;
        }
        i++;
    }
    qc.idx = 0;
    qc.sel_opt = 0;
    qc.score = 0;
    qc.review_idx = -1;
    qc.waiting_next = false;
    qc_feedback = NULL;
    cJSON_Delete(root);
    free(json);
    if (n) quiz_render_ui();
}

static void quiz_submit(void) {
    char answer[8] = "A";
    const char *qtype = qc.types[qc.idx] ? qc.types[qc.idx] : "";
    if (strcmp(qtype, "true_false") == 0) {
        snprintf(answer, sizeof(answer), "%s", qc.sel_opt == 0 ? "true" : "false");
    } else if (qc.total_opts > 0) {
        snprintf(answer, sizeof(answer), "%c", 'A' + qc.sel_opt);
    }
    char api_base[192], url[256], body[24];
    build_learn_base(api_base, sizeof(api_base));
    snprintf(url, sizeof(url), "%s/practice/questions/%d/check?%s", api_base, qc.ids[qc.idx], DEVICE_PARAM);
    snprintf(body, sizeof(body), "{\"answer\":\"%s\"}", answer);
    char *json = http_request("POST", url, body);
    if (!json) {
        free(qc_feedback);
        qc_feedback = strdup("GAGAL KIRIM");
        quiz_render();
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *ok = root ? cJSON_GetObjectItem(root, "is_correct") : NULL;
    const cJSON *exp = root ? cJSON_GetObjectItem(root, "explanation") : NULL;
    const cJSON *tts = root ? cJSON_GetObjectItem(root, "tts_url") : NULL;
    const bool correct = ok && cJSON_IsBool(ok) && cJSON_IsTrue(ok);
    const char *exp_text = exp && cJSON_IsString(exp) ? exp->valuestring : "";
    const char *tts_url = tts && cJSON_IsString(tts) ? tts->valuestring : "";
    const char *mark = correct ? "BENAR!" : "SALAH";
    size_t need = strlen(mark) + strlen(exp_text) + 16;
    free(qc_feedback);
    qc_feedback = malloc(need);
    if (!qc_feedback) {
        cJSON_Delete(root);
        free(json);
        return;
    }
    snprintf(qc_feedback, need, "%s %s", mark, exp_text);
    // Jawaban salah → putar audio jawaban benar (HTTP + WAV/PCM, tanpa decoder)
    if (!correct && tts_url[0]) {
        voice_api_speak_url(tts_url);
    }
    cJSON_Delete(root);
    free(json);
    quiz_render();
}

/* ---------- UI LVGL: render & alur baru (screen ui.c) ---------- */

static void learn_render_content_ui(void) {
    if (!nara_ui_active() || !nara_ui_lock()) return;

    const char *next = lc.content ? lc.content : "";
    const char *page_text = next;
    size_t page_length = 0;
    int total = 0;
    do {
        size_t length = ui_belajar_page_length(next);
        if (total <= lc.page) {
            page_text = next;
            page_length = length;
        }
        next += length;
        total++;
    } while (*next);

    if (lc.page >= total) lc.page = total - 1;
    ui_belajar_set_source(lc.source_label);
    ui_belajar_set_content(lc.title, page_text, page_length, lc.page + 1, total);
    nara_ui_unlock();
}

static void quiz_render_ui(void) {
    if (!nara_ui_active() || qc.count == 0) return;
    const char *opts[4] = {NULL, NULL, NULL, NULL};
    const char *qtype = qc.types[qc.idx] ? qc.types[qc.idx] : "";
    if (strcmp(qtype, "true_false") == 0) {
        opts[0] = "Benar";
        opts[1] = "Salah";
    } else {
        const cJSON *o = qc.options[qc.idx];
        if (o) {
            static const char *keys[] = {"A", "B", "C", "D"};
            for (int i = 0; i < 4; i++) {
                const cJSON *it = cJSON_GetObjectItemCaseSensitive(o, keys[i]);
                if (it && cJSON_IsString(it)) opts[i] = it->valuestring;
            }
        }
    }
    qc.total_opts = 0;
    for (int i = 0; i < 4; i++) if (opts[i]) qc.total_opts++;
    qc.sel_opt = 0;

    if (nara_ui_lock()) {
        ui_latihan_set_question(qc.texts[qc.idx], opts,
                                qc.idx + 1, qc.count);
        nara_ui_unlock();
    }
}

static bool quiz_check_ui(int option_index, bool *correct) {
    if (qc.count == 0 || option_index < 0 || option_index >= qc.total_opts) return false;
    qc.sel_opt = option_index;
    char answer[8];
    const char *qtype = qc.types[qc.idx] ? qc.types[qc.idx] : "";
    if (strcmp(qtype, "true_false") == 0) {
        snprintf(answer, sizeof(answer), "%s", option_index == 0 ? "true" : "false");
    } else {
        snprintf(answer, sizeof(answer), "%c", 'A' + option_index);
    }
    char api_base[192], url[256], body[24];
    build_learn_base(api_base, sizeof(api_base));
    snprintf(url, sizeof(url), "%s/practice/questions/%d/check?%s", api_base, qc.ids[qc.idx], DEVICE_PARAM);
    snprintf(body, sizeof(body), "{\"answer\":\"%s\"}", answer);
    char *json = http_request("POST", url, body);
    if (!json) return false;
    cJSON *root = cJSON_Parse(json);
    const cJSON *ok = root ? cJSON_GetObjectItem(root, "is_correct") : NULL;
    const cJSON *correct_value = root ? cJSON_GetObjectItem(root, "correct_answer") : NULL;
    const cJSON *explanation = root ? cJSON_GetObjectItem(root, "explanation") : NULL;
    const cJSON *tts = root ? cJSON_GetObjectItem(root, "tts_url") : NULL;
    if (!cJSON_IsBool(ok)) {
        cJSON_Delete(root);
        free(json);
        return false;
    }
    *correct = cJSON_IsTrue(ok);
    free(qc.user_answers[qc.idx]);
    free(qc.correct_answers[qc.idx]);
    free(qc.explanations[qc.idx]);
    qc.user_answers[qc.idx] = strdup(answer);
    qc.correct_answers[qc.idx] = strdup(cJSON_IsString(correct_value) ? correct_value->valuestring : "-");
    qc.explanations[qc.idx] = strdup(cJSON_IsString(explanation) ? explanation->valuestring : "Belum ada penjelasan.");
    qc.correct[qc.idx] = *correct;
    if (*correct) qc.score++;
    if (!*correct && tts && cJSON_IsString(tts) && tts->valuestring[0]) {
        voice_api_speak_url(tts->valuestring);
    }
    cJSON_Delete(root);
    free(json);
    return true;
}

/* ---------- public API ---------- */

void nara_learn_init(void) {
    memset(&lc, 0, sizeof(lc));
    memset(&qc, 0, sizeof(qc));
}

/* API baru untuk UI LVGL (main.c memanggil ini dari weak callback ui.c) */

void nara_learn_ui_belajar(void) {
    lmode = 1;
    if (nara_ui_active() && nara_ui_lock()) {
        ui_belajar_show_loading("Memuat katalog materi...");
        nara_ui_unlock();
    }
    learn_load_list();
}

void nara_learn_ui_belajar_open(int material_index) {
    if (material_index < 0 || material_index >= lc.count) return;
    lc.sel = material_index;
    if (nara_ui_active() && nara_ui_lock()) {
        ui_belajar_show_loading("Membuka materi...");
        nara_ui_unlock();
    }
    learn_open_material();
}

void nara_learn_ui_belajar_page(int delta) {
    if (lc.count == 0 || !lc.content) return;
    lc.page += delta;
    if (lc.page < 0) lc.page = 0;
    learn_render_content_ui();
}

void nara_learn_ui_latihan(void) {
    lmode = 2;
    if (nara_ui_active() && nara_ui_lock()) {
        ui_latihan_show_loading("Memuat paket soal...");
        nara_ui_unlock();
    }
    quiz_load();
}

void nara_learn_ui_latihan_answer(int option_index) {
    if (qc.count == 0) return;
    if (qc.waiting_next) {
        qc.waiting_next = false;
        if (qc.idx + 1 >= qc.count) {
            if (nara_ui_lock()) {
                ui_latihan_show_result(qc.score, qc.count);
                nara_ui_unlock();
            }
        } else {
            qc.idx++;
            qc.sel_opt = 0;
            quiz_render_ui();
        }
        return;
    }
    bool correct = false;
    if (!quiz_check_ui(option_index, &correct)) {
        if (nara_ui_lock()) {
            ui_latihan_show_feedback(false);
            nara_ui_unlock();
        }
        return;
    }
    qc.waiting_next = true;
    if (nara_ui_lock()) {
        ui_latihan_show_feedback(correct);
        nara_ui_unlock();
    }
}

void nara_learn_ui_latihan_retry(void) {
    quiz_load();
}

/* ---------- CODING LAB (interactive arrange & fill code editor) ---------- */

typedef struct {
    int *ids;
    ui_coding_mode_t *modes;
    char **questions;   /* misi singkat */
    cJSON **templates;  /* array string baris template (untuk FILL) */
    cJSON **blocks;     /* array string 4 blok/token */
    int *slots;         /* jumlah slot yg harus diisi */
    char **user_answers;
    char **correct_answers;
    char **explanations;
    bool *correct;
    int count;
    int idx;
    int score;
    int review_idx;
    bool waiting_next;
} coding_ctx_t;

static coding_ctx_t cc;

static void coding_show_error(const char *message) {
    if (!nara_ui_active()) return;
    if (nara_ui_lock()) {
        ui_coding_show_error(message);
        nara_ui_unlock();
    }
}

static void coding_clear(void) {
    if (!cc.ids) return;
    for (int i = 0; i < cc.count; i++) {
        free(cc.questions[i]);
        free(cc.user_answers ? cc.user_answers[i] : NULL);
        free(cc.correct_answers ? cc.correct_answers[i] : NULL);
        free(cc.explanations ? cc.explanations[i] : NULL);
        if (cc.templates && cc.templates[i]) cJSON_Delete(cc.templates[i]);
        if (cc.blocks && cc.blocks[i]) cJSON_Delete(cc.blocks[i]);
    }
    free(cc.ids); free(cc.modes); free(cc.questions);
    free(cc.templates); free(cc.blocks); free(cc.slots);
    free(cc.user_answers); free(cc.correct_answers); free(cc.explanations); free(cc.correct);
    memset(&cc, 0, sizeof(cc));
}

static void coding_render(void) {
    if (!nara_ui_active() || cc.count == 0) return;
    ui_coding_challenge_t ch;
    memset(&ch, 0, sizeof(ch));
    ch.mode = cc.modes[cc.idx];
    ch.title = cc.questions[cc.idx];
    ch.slot_count = cc.slots[cc.idx];

    const cJSON *tpl = cc.templates[cc.idx];
    if (tpl && cJSON_IsArray(tpl)) {
        int n = cJSON_GetArraySize(tpl);
        for (int i = 0; i < n && i < 4; i++) {
            const cJSON *it = cJSON_GetArrayItem(tpl, i);
            if (it && cJSON_IsString(it)) {
                ch.template_lines[ch.template_count++] = it->valuestring;
            }
        }
    }

    const cJSON *blk = cc.blocks[cc.idx];
    if (blk && cJSON_IsArray(blk)) {
        int n = cJSON_GetArraySize(blk);
        for (int i = 0; i < n && i < 4; i++) {
            const cJSON *it = cJSON_GetArrayItem(blk, i);
            if (it && cJSON_IsString(it)) {
                ch.blocks[ch.block_count++] = it->valuestring;
            }
        }
    }

    if (nara_ui_lock()) {
        ui_coding_set_challenge(&ch, cc.idx + 1, cc.count);
        nara_ui_unlock();
    }
}

static void coding_load(void) {
    coding_clear();
    char api_base[192], url[256];
    build_learn_base(api_base, sizeof(api_base));
    snprintf(url, sizeof(url), "%s/coding-questions?%s&limit=5",
             api_base, DEVICE_PARAM);
    char *json = http_request("GET", url, NULL);
    if (!json) {
        coding_show_error("Gagal mengambil soal. Periksa koneksi.");
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *items = root ? cJSON_GetObjectItem(root, "questions") : NULL;
    int n = cJSON_IsArray(items) ? cJSON_GetArraySize(items) : 0;
    if (n == 0) {
        cJSON_Delete(root);
        free(json);
        coding_show_error("Belum ada tantangan coding untuk level ini.");
        return;
    }
    cc.ids = calloc(n, sizeof(int));
    cc.modes = calloc(n, sizeof(ui_coding_mode_t));
    cc.questions = calloc(n, sizeof(char *));
    cc.templates = calloc(n, sizeof(cJSON *));
    cc.blocks = calloc(n, sizeof(cJSON *));
    cc.slots = calloc(n, sizeof(int));
    cc.user_answers = calloc(n, sizeof(char *));
    cc.correct_answers = calloc(n, sizeof(char *));
    cc.explanations = calloc(n, sizeof(char *));
    cc.correct = calloc(n, sizeof(bool));
    if (!cc.ids || !cc.modes || !cc.questions || !cc.templates || !cc.blocks || !cc.slots ||
        !cc.user_answers || !cc.correct_answers || !cc.explanations || !cc.correct) {
        ESP_LOGE(TAG, "alokasi tantangan coding gagal");
        coding_clear();
        cJSON_Delete(root);
        free(json);
        coding_show_error("Memori perangkat tidak cukup.");
        return;
    }
    cc.count = n;
    for (int i = 0; i < n; i++) {
        const cJSON *it = cJSON_GetArrayItem(items, i);
        const cJSON *id = cJSON_GetObjectItem(it, "id");
        const cJSON *mode = cJSON_GetObjectItem(it, "mode");
        const cJSON *qt = cJSON_GetObjectItem(it, "question_text");
        const cJSON *tpl = cJSON_GetObjectItem(it, "template_lines");
        const cJSON *blk = cJSON_GetObjectItem(it, "blocks");
        const cJSON *sl = cJSON_GetObjectItem(it, "slots");
        if (!blk) blk = cJSON_GetObjectItem(it, "options");
        if (id && cJSON_IsNumber(id)) cc.ids[i] = id->valueint;
        cc.modes[i] = (mode && cJSON_IsString(mode) && strcmp(mode->valuestring, "fill") == 0)
                    ? UI_CODING_MODE_FILL : UI_CODING_MODE_ARRANGE;
        if (qt && cJSON_IsString(qt)) cc.questions[i] = strdup(qt->valuestring);
        if (tpl && cJSON_IsArray(tpl)) cc.templates[i] = cJSON_Duplicate(tpl, 1);
        if (blk && cJSON_IsArray(blk)) cc.blocks[i] = cJSON_Duplicate(blk, 1);
        int bcount = cc.blocks[i] ? cJSON_GetArraySize(cc.blocks[i]) : 0;
        cc.slots[i] = (sl && cJSON_IsNumber(sl) && sl->valueint > 0) ? sl->valueint : bcount;
        if (cc.slots[i] > 4) cc.slots[i] = 4;
        if (!cc.questions[i]) cc.questions[i] = strdup("");
        if (!cc.questions[i][0] || bcount < 2 || !cJSON_IsNumber(id)) {
            ESP_LOGE(TAG, "data tantangan coding tidak valid");
            coding_clear();
            cJSON_Delete(root);
            free(json);
            coding_show_error("Data tantangan coding tidak valid.");
            return;
        }
    }
    cJSON_Delete(root);
    free(json);
    cc.review_idx = -1;
    coding_render();
}

static bool coding_run_code(const char *code) {
    if (cc.count == 0 || !code || !code[0]) return false;
    char api_base[192], url[256];
    build_learn_base(api_base, sizeof(api_base));
    snprintf(url, sizeof(url), "%s/coding-questions/%d/check?%s",
             api_base, cc.ids[cc.idx], DEVICE_PARAM);

    cJSON *req = cJSON_CreateObject();
    if (!req) return false;
    cJSON_AddStringToObject(req, "answer", code);
    char *body = cJSON_PrintUnformatted(req);
    cJSON_Delete(req);
    if (!body) return false;

    if (nara_ui_lock()) { ui_coding_show_loading(true); nara_ui_unlock(); }
    char *json = http_request("POST", url, body);
    free(body);
    if (!json) {
        if (nara_ui_lock()) {
            ui_coding_show_loading(false);
            ui_coding_show_feedback(false, "Koneksi gagal", "Server tidak merespon.");
            nara_ui_unlock();
        }
        return false;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *ok = root ? cJSON_GetObjectItem(root, "is_correct") : NULL;
    const cJSON *out = root ? cJSON_GetObjectItem(root, "output") : NULL;
    const cJSON *expl = root ? cJSON_GetObjectItem(root, "explanation") : NULL;
    const cJSON *correct_value = root ? cJSON_GetObjectItem(root, "correct_answer") : NULL;
    if (!cJSON_IsBool(ok)) {
        if (nara_ui_lock()) {
            ui_coding_show_loading(false);
            ui_coding_show_feedback(false, "Respons invalid", "Respons server tidak valid.");
            nara_ui_unlock();
        }
        cJSON_Delete(root);
        free(json);
        return false;
    }
    bool correct = cJSON_IsTrue(ok);
    free(cc.user_answers[cc.idx]);
    free(cc.correct_answers[cc.idx]);
    free(cc.explanations[cc.idx]);
    cc.user_answers[cc.idx] = strdup(code);
    cc.correct_answers[cc.idx] = strdup(cJSON_IsString(correct_value) ? correct_value->valuestring : "-");
    cc.explanations[cc.idx] = strdup(cJSON_IsString(expl) ? expl->valuestring : "Belum ada penjelasan.");
    if (correct && !cc.correct[cc.idx]) cc.score++;
    cc.correct[cc.idx] = correct;

    const char *out_text = (out && cJSON_IsString(out) && out->valuestring[0])
                         ? out->valuestring : "(tidak ada output)";
    const char *detail_text = (expl && cJSON_IsString(expl))
                            ? expl->valuestring : (correct ? "Kode berjalan sempurna!" : "Coba periksa lagi urutan/sintaksnya.");
    if (nara_ui_lock()) {
        ui_coding_show_loading(false);
        ui_coding_show_feedback(correct, out_text, detail_text);
        nara_ui_unlock();
    }
    cJSON_Delete(root);
    free(json);
    return true;
}

/* public API (dipanggil main.c) */
void nara_learn_ui_coding(void) {
    lmode = 3;
    if (nara_ui_active() && nara_ui_lock()) {
        ui_coding_show_loading(true);
        nara_ui_unlock();
    }
    coding_load();
}

void nara_learn_ui_coding_run(const char *code) {
    if (cc.count == 0) return;
    if (coding_run_code(code)) cc.waiting_next = true;
}

void nara_learn_ui_coding_next(void) {
    if (cc.count == 0) return;
    cc.waiting_next = false;
    if (cc.idx + 1 >= cc.count) {
        if (nara_ui_lock()) {
            ui_coding_show_result(cc.score, cc.count);
            nara_ui_unlock();
        }
    } else {
        cc.idx++;
        coding_render();
    }
}

void nara_learn_ui_coding_retry(void) {
    coding_load();
}

bool nara_learn_ui_result_review(bool coding, int delta) {
    int count = coding ? cc.count : qc.count;
    bool *correct = coding ? cc.correct : qc.correct;
    if (count <= 0 || !correct) return false;

    int *current = coding ? &cc.review_idx : &qc.review_idx;
    int wrong_total = 0;
    for (int i = 0; i < count; ++i) if (!correct[i]) wrong_total++;
    if (wrong_total == 0) {
        if (nara_ui_lock()) {
            ui_result_set_review("Semua jawaban benar!", "-", "-",
                                 "Tidak ada soal yang perlu dibahas. Pertahankan hasilmu!",
                                 1, 1);
            nara_ui_unlock();
        }
        return true;
    }

    int index = *current;
    if (index < 0) index = delta < 0 ? count : -1;
    for (int step = 0; step < count; ++step) {
        index = (index + (delta < 0 ? count - 1 : 1)) % count;
        if (!correct[index]) break;
    }
    *current = index;

    int ordinal = 0;
    for (int i = 0; i <= index; ++i) if (!correct[i]) ordinal++;
    const char *question = coding ? cc.questions[index] : qc.texts[index];
    const char *answer = coding ? cc.user_answers[index] : qc.user_answers[index];
    const char *right = coding ? cc.correct_answers[index] : qc.correct_answers[index];
    const char *explanation = coding ? cc.explanations[index] : qc.explanations[index];
    if (nara_ui_lock()) {
        ui_result_set_review(question, answer, right, explanation, ordinal, wrong_total);
        nara_ui_unlock();
    }
    return true;
}

void nara_learn_enter_mode(int mode) {
    lmode = mode;
    if (mode == 1) {
        learn_load_list();
        learn_render_menu();
    } else if (mode == 2) {
        quiz_load();
    }
}

bool nara_learn_button(int button, bool long_press) {
    if (lmode == 1) {  // BELAJAR
        if (button == 1) {  // ACTION
            if (lc.count > 0) {
                lc.sel = (lc.sel + 1) % lc.count;
                learn_render_menu();
            }
        } else if (button == 2) {  // BACK: buka materi terpilih
            learn_open_material();
        }
        return true;
    }
    if (lmode == 2) {  // LATIHAN
        if (qc.count == 0) return true;
        if (qc_feedback) {
            if (button == 1) {  // next soal
                free(qc_feedback);
                qc_feedback = NULL;
                if (qc.idx + 1 >= qc.count) qc.idx = 0; else qc.idx++;
                qc.sel_opt = 0;
                quiz_render();
            }
        } else {
            if (button == 1) {  // ganti pilihan
                if (qc.total_opts > 0) qc.sel_opt = (qc.sel_opt + 1) % qc.total_opts;
                quiz_render();
            } else if (button == 2) {  // kirim
                quiz_submit();
            }
        }
        return true;
    }
    return false;
}
