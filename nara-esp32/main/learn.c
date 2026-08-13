#include "learn.h"
#include "nara_config.h"
#include "hardware.h"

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
#define API_BASE NARA_API_URL "/api/v1/devices/learn"
#define DEVICE_PARAM "device_id=" NARA_DEVICE_ID
#define LVL "SD"

#define W 320
#define TEXTLINES 17        // baris teks per layar
#define LINEW 38            // lebar teks per baris (scale 1)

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
        r->cap = (r->len + evt->data_len + 1) * 2;
        char *nb = realloc(r->buf, r->cap);
        if (!nb) return ESP_ERR_NO_MEM;
        r->buf = nb;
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

static int count_lines(const char *text) {
    int n = 0;
    const char *p = text;
    while (*p) {
        int k = 0;
        while (p[k] && p[k] != '\n' && k < LINEW) k++;
        n++;
        p += p[k] == '\n' ? k + 1 : k;
        if (p[0] == '\0' && k == 0) break;
    }
    return n;
}

static int count_lines(const char *text);
static void render_text_block_pages(const char *text, int lines, int y0);

/* ---------- BELAJAR ---------- */

typedef struct {
    char **titles;
    int *ids;
    int count;
    int sel;
    char *content;
    char *title;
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
    char url[256];
    snprintf(url, sizeof(url), "%s/materials?%s&education_level=%s", API_BASE, DEVICE_PARAM, LVL);
    char *json = http_request("GET", url, NULL);
    if (!json) {
        nara_display_fill(NARA_COLOR_WHITE);
        nara_display_draw_text_center(110, "GAGAL MENDAPATKAN", 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        nara_display_draw_text_center(124, "MATERI", 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        nara_display_draw_text_center(140, "CEK KONEKSI", 1, NARA_COLOR_MUTED, NARA_COLOR_WHITE);
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *items = root ? cJSON_GetObjectItem(root, "materials") : NULL;
    int n = items ? cJSON_GetArraySize(items) : 0;
    lc.titles = calloc(n ? n : 1, sizeof(char *));
    lc.ids = calloc(n ? n : 1, sizeof(int));
    lc.count = n;
    for (int i = 0; i < n; i++) {
        const cJSON *it = cJSON_GetArrayItem(items, i);
        const cJSON *t = cJSON_GetObjectItem(it, "title");
        const cJSON *id = cJSON_GetObjectItem(it, "id");
        lc.titles[i] = strdup(t && cJSON_IsString(t) ? t->valuestring : "");
        lc.ids[i] = id ? id->valueint : 0;
    }
    lc.sel = 0;
    if (n) learn_render_menu();
    cJSON_Delete(root);
    free(json);
}

static void learn_open_material(void) {
    if (lc.count == 0) return;
    char url[256];
    snprintf(url, sizeof(url), "%s/materials/%d?%s", API_BASE, lc.ids[lc.sel], DEVICE_PARAM);
    char *json = http_request("GET", url, NULL);
    if (!json) {
        nara_display_draw_text_center(110, "GAGAL MEMBUKA", 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *c = root ? cJSON_GetObjectItem(root, "content") : NULL;
    const cJSON *t = root ? cJSON_GetObjectItem(root, "title") : NULL;
    free(lc.content);
    free(lc.title);
    lc.content = strdup(c && cJSON_IsString(c) ? c->valuestring : "");
    lc.title = strdup(t && cJSON_IsString(t) ? t->valuestring : "");
    lc.page = 0;
    cJSON_Delete(root);
    free(json);
    render_text_block(lc.content, 0);
}

/* ---------- LATIHAN ---------- */

typedef struct {
    int *ids;
    char **texts;
    char **types;
    cJSON **options;   // JSON object per soal (atau NULL)
    int count;
    int idx;
    int sel_opt;
    int total_opts;
} quiz_ctx_t;

static quiz_ctx_t qc;
static char *qc_feedback;   // pesan hasil terakhir

static void quiz_clear(void) {
    for (int i = 0; i < qc.count; i++) {
        free(qc.texts[i]);
        free(qc.types[i]);
        if (qc.options[i]) cJSON_Delete(qc.options[i]);
    }
    free(qc.ids); free(qc.texts); free(qc.types); free(qc.options);
    qc.ids = NULL; qc.texts = NULL; qc.types = NULL; qc.options = NULL;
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
    int opt_count = 0;
    if (opts) {
        const cJSON *arr = cJSON_GetObjectItem(opts, "options");
        if (arr && cJSON_IsArray(arr)) opt_count = cJSON_GetArraySize(arr);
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
            const cJSON *o = cJSON_GetArrayItem(cJSON_GetObjectItem(opts, "options"), i);
            if (!o || !cJSON_IsString(o)) continue;
            char line[LINEW + 2];
            snprintf(line, sizeof(line), "%c) %s", 'A' + i, o->valuestring);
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
    char url[256];
    snprintf(url, sizeof(url), "%s/practice/questions?%s&education_level=%s&question_count=5",
             API_BASE, DEVICE_PARAM, LVL);
    char *json = http_request("GET", url, NULL);
    if (!json) {
        nara_display_fill(NARA_COLOR_WHITE);
        nara_display_draw_text_center(110, "GAGAL MENDAPATKAN", 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        nara_display_draw_text_center(124, "SOAL", 1, NARA_COLOR_BLACK, NARA_COLOR_WHITE);
        return;
    }
    cJSON *root = cJSON_Parse(json);
    const cJSON *items = root ? cJSON_GetObjectItem(root, "questions") : NULL;
    int n = items ? cJSON_GetArraySize(items) : 0;
    qc.ids = calloc(n ? n : 1, sizeof(int));
    qc.texts = calloc(n ? n : 1, sizeof(char *));
    qc.types = calloc(n ? n : 1, sizeof(char *));
    qc.options = calloc(n ? n : 1, sizeof(cJSON *));
    qc.count = n;
    for (int i = 0; i < n; i++) {
        const cJSON *it = cJSON_GetArrayItem(items, i);
        const cJSON *id = cJSON_GetObjectItem(it, "id");
        const cJSON *txt = cJSON_GetObjectItem(it, "question_text");
        const cJSON *typ = cJSON_GetObjectItem(it, "question_type");
        const cJSON *opt = cJSON_GetObjectItem(it, "options");
        qc.ids[i] = id ? id->valueint : 0;
        qc.texts[i] = strdup(txt && cJSON_IsString(txt) ? txt->valuestring : "");
        qc.types[i] = strdup(typ && cJSON_IsString(typ) ? typ->valuestring : "");
        qc.options[i] = opt && cJSON_IsObject(opt) ? cJSON_Duplicate(opt, 1) : NULL;
    }
    qc.idx = 0;
    qc.sel_opt = 0;
    qc_feedback = NULL;
    cJSON_Delete(root);
    free(json);
    if (n) quiz_render();
}

static void quiz_submit(void) {
    char answer[8] = "A";
    if (qc.options[qc.idx] && qc.total_opts > 0) {
        snprintf(answer, sizeof(answer), "%c", 'A' + qc.sel_opt);
    }
    char url[256], body[24];
    snprintf(url, sizeof(url), "%s/practice/questions/%d/check?%s", API_BASE, qc.ids[qc.idx], DEVICE_PARAM);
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
    const char *exp_text = exp && cJSON_IsString(exp) ? exp->valuestring : "";
    const char *mark = ok && ok->valueint ? "BENAR!" : "SALAH";
    size_t need = strlen(mark) + strlen(exp_text) + 16;
    free(qc_feedback);
    qc_feedback = malloc(need);
    snprintf(qc_feedback, need, "%s %s", mark, exp_text);
    cJSON_Delete(root);
    free(json);
    quiz_render();
}

/* ---------- public API ---------- */

void nara_learn_init(void) {
    memset(&lc, 0, sizeof(lc));
    memset(&qc, 0, sizeof(qc));
}

void nara_learn_enter_mode(int mode) {
    lmode = mode;
    if (mode == 1) {
        learn_load_list();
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