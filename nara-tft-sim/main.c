#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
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

static const sim_coding_item_t s_sim_coding_fallback[] = {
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
};

#define SIM_CODING_MAX 8
typedef struct {
    ui_coding_mode_t mode;
    char title[96];
    char tpl[4][64];
    int tpl_count;
    char blk[4][48];
    int blk_count;
    int slot_count;
    char expected[64];
    char explanation[160];
} sim_dyn_coding_t;

static sim_dyn_coding_t s_dyn_coding[SIM_CODING_MAX];
static int s_sim_coding_count = 0;
static int s_sim_coding_idx = 0;
static int s_sim_coding_score = 0;
static char s_sim_coding_user_out[SIM_CODING_MAX][64];

static void sim_load_coding_challenge(int idx) {
    if (s_sim_coding_count <= 0) return;
    if (idx < 0 || idx >= s_sim_coding_count) idx = 0;
    s_sim_coding_idx = idx;
    const sim_dyn_coding_t *c = &s_dyn_coding[idx];
    ui_coding_challenge_t ch;
    memset(&ch, 0, sizeof(ch));
    ch.mode = c->mode;
    ch.title = c->title;
    ch.template_count = c->tpl_count;
    for (int i = 0; i < c->tpl_count && i < 4; ++i) ch.template_lines[i] = c->tpl[i];
    ch.block_count = c->blk_count;
    for (int i = 0; i < c->blk_count && i < 4; ++i) ch.blocks[i] = c->blk[i];
    ch.slot_count = c->slot_count;
    ui_coding_set_challenge(&ch, idx + 1, s_sim_coding_count);
}

static void sim_load_kka_coding(const char *level) {
    const char *lvl = (level && level[0]) ? level : "SMA-10";
    char cmd[720];
    snprintf(cmd, sizeof(cmd),
             "python3 -c \"import urllib.request,urllib.parse,json; "
             "u='http://127.0.0.1:8000/api/media/kka/coding?level='+urllib.parse.quote('%s'); "
             "d=json.loads(urllib.request.urlopen(u,timeout=5).read()); "
             "[print(c['mode']+'\\t'+c['title']+'\\t'+str(c['slots'])+'\\t'+c['expected'].replace('\\n','\\\\n')+'\\t'+c['explanation']+'\\t'+'|'.join(c.get('template',[]))+'\\t'+'|'.join(c.get('blocks',[]))) "
             "for c in d.get('challenges',[])[:8]]\" 2>/dev/null",
             lvl);
    int loaded = 0;
    FILE *fp = popen(cmd, "r");
    if (fp) {
        char line[768];
        while (loaded < SIM_CODING_MAX && fgets(line, sizeof(line), fp)) {
            size_t ln = strlen(line);
            while (ln > 0 && (line[ln - 1] == '\n' || line[ln - 1] == '\r')) line[--ln] = '\0';
            char *cols[7] = {0};
            int ci = 0;
            char *p = line;
            while (ci < 7 && p) {
                cols[ci++] = p;
                char *tab = strchr(p, '\t');
                if (!tab) break;
                *tab = '\0';
                p = tab + 1;
            }
            if (ci >= 7) {
                sim_dyn_coding_t *dst = &s_dyn_coding[loaded++];
                memset(dst, 0, sizeof(*dst));
                dst->mode = (strcmp(cols[0], "fill") == 0) ? UI_CODING_MODE_FILL : UI_CODING_MODE_ARRANGE;
                snprintf(dst->title, sizeof(dst->title), "%s", cols[1]);
                dst->slot_count = atoi(cols[2]);
                /* Unescape \n in expected */
                size_t ei = 0;
                for (const char *ep = cols[3]; *ep && ei + 1 < sizeof(dst->expected); ++ep) {
                    if (ep[0] == '\\' && ep[1] == 'n') { dst->expected[ei++] = '\n'; ep++; }
                    else dst->expected[ei++] = *ep;
                }
                dst->expected[ei] = '\0';
                snprintf(dst->explanation, sizeof(dst->explanation), "%s", cols[4]);
                /* Split template by | */
                if (cols[5][0]) {
                    char *tp = cols[5];
                    while (tp && dst->tpl_count < 4) {
                        char *bar = strchr(tp, '|');
                        if (bar) *bar = '\0';
                        snprintf(dst->tpl[dst->tpl_count++], 64, "%s", tp);
                        tp = bar ? (bar + 1) : NULL;
                    }
                }
                /* Split blocks by | */
                if (cols[6][0]) {
                    char *bp = cols[6];
                    while (bp && dst->blk_count < 4) {
                        char *bar = strchr(bp, '|');
                        if (bar) *bar = '\0';
                        snprintf(dst->blk[dst->blk_count++], 48, "%s", bp);
                        bp = bar ? (bar + 1) : NULL;
                    }
                }
            }
        }
        pclose(fp);
    }
    if (loaded == 0) {
        for (int i = 0; i < 2; ++i) {
            sim_dyn_coding_t *dst = &s_dyn_coding[loaded++];
            memset(dst, 0, sizeof(*dst));
            dst->mode = s_sim_coding_fallback[i].ch.mode;
            snprintf(dst->title, sizeof(dst->title), "%s", s_sim_coding_fallback[i].ch.title);
            dst->tpl_count = s_sim_coding_fallback[i].ch.template_count;
            for (int k = 0; k < dst->tpl_count; ++k) snprintf(dst->tpl[k], 64, "%s", s_sim_coding_fallback[i].ch.template_lines[k]);
            dst->blk_count = s_sim_coding_fallback[i].ch.block_count;
            for (int k = 0; k < dst->blk_count; ++k) snprintf(dst->blk[k], 48, "%s", s_sim_coding_fallback[i].ch.blocks[k]);
            dst->slot_count = s_sim_coding_fallback[i].ch.slot_count;
            snprintf(dst->expected, sizeof(dst->expected), "%s", s_sim_coding_fallback[i].expected_output);
            snprintf(dst->explanation, sizeof(dst->explanation), "%s", s_sim_coding_fallback[i].explanation);
        }
    }
    s_sim_coding_count = loaded;
    memset(s_sim_coding_user_out, 0, sizeof(s_sim_coding_user_out));
    printf("[NARA KKA] %d tantangan Coding Lab resmi dimuat!\n", s_sim_coding_count);
}

static char s_sim_level[16] = "SMA-10";
static void sim_load_kka_questions(const char *level);
static void sim_speak_female(const char *text);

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
        printf("  -> Membuka Layar LATIHAN (Kuis Resmi KKA)\n");
        sim_load_kka_questions(s_sim_level);
        ui_show_screen(UI_SCREEN_LATIHAN);
    } else if (mode == UI_MODE_VOICE) {
        printf("  -> Membuka Layar VOICE AI (Tutor)\n");
        ui_show_screen(UI_SCREEN_VOICE);
    } else if (mode == UI_MODE_CODING) {
        printf("  -> Membuka Layar CODING LAB\n");
        s_sim_coding_score = 0;
        if (s_sim_coding_count <= 0) sim_load_kka_coding(s_sim_level);
        sim_load_coding_challenge(0);
        ui_show_screen(UI_SCREEN_CODING);
    } else if (mode == UI_MODE_PROFILE) {
        printf("  -> Membuka Layar PROFIL SISWA\n");
        ui_show_screen(UI_SCREEN_PROFILE);
    } else if (mode == UI_MODE_SETTING) {
        printf("  -> Membuka Layar PENGATURAN (Pairing)\n");
        ui_show_screen(UI_SCREEN_PAIRING);
    }
    return true;
}

#define SIM_KKA_MAX_MODS 8
#define SIM_KKA_MAX_PAGES 5

typedef struct {
    int id;
    char title[80];
    char video_query[128];
    char source_label[112];
    char pages[SIM_KKA_MAX_PAGES][320];
    int page_count;
    bool done;
} sim_kka_mod_t;

static sim_kka_mod_t s_kka_mods[SIM_KKA_MAX_MODS];
static int s_kka_count = 0;
static int s_sim_xp = 140;
static int s_sim_belajar_mat = 0;
static int s_sim_belajar_page = 1;

static void sim_load_kka_materials(const char *level) {
    if (level && level[0] && level != s_sim_level) {
        snprintf(s_sim_level, sizeof(s_sim_level), "%s", level);
    }
    printf("[NARA KKA] Memuat modul resmi KKA (%s) dari nara-server...\n", s_sim_level);

    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
             "python3 -c \"import urllib.request,urllib.parse,json; "
             "u='http://127.0.0.1:8000/api/media/kka/materials?limit=8&level='+urllib.parse.quote('%s'); "
             "d=json.loads(urllib.request.urlopen(u,timeout=5).read()); "
             "[print('MOD',m['id'],m['title'],m['video_query'],m['source_label'],sep='\\t') or "
             "[print('PG',p,sep='\\t') for p in m['pages']] for m in d['materials']]\" 2>/dev/null",
             s_sim_level);

    int loaded = 0;
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        s_kka_count = 0;
        ui_belajar_show_error("Gagal terhubung ke server buku.");
        return;
    }
    char line[512];
    sim_kka_mod_t *module = NULL;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "MOD\t", 4) == 0) {
            module = NULL;
            if (loaded >= SIM_KKA_MAX_MODS) break;
            char *part = NULL;
            const char *id = strtok_r(line + 4, "\t", &part);
            const char *title = strtok_r(NULL, "\t", &part);
            const char *video = strtok_r(NULL, "\t", &part);
            const char *source = strtok_r(NULL, "\t", &part);
            if (!id || !title || !video || !source || atoi(id) <= 0) continue;
            module = &s_kka_mods[loaded++];
            memset(module, 0, sizeof(*module));
            module->id = atoi(id);
            snprintf(module->title, sizeof(module->title), "%s", title);
            snprintf(module->video_query, sizeof(module->video_query), "%s", video);
            snprintf(module->source_label, sizeof(module->source_label), "%s", source);
        } else if (module && strncmp(line, "PG\t", 3) == 0 &&
                   module->page_count < SIM_KKA_MAX_PAGES) {
            snprintf(module->pages[module->page_count++], sizeof(module->pages[0]), "%s", line + 3);
        }
    }
    int status = pclose(fp);
    s_kka_count = 0;
    if (status != 0 || loaded == 0) {
        ui_belajar_set_catalog(NULL, 0);
        ui_belajar_show_error(status != 0 ? "Gagal terhubung ke server buku." :
                                           "Belum ada rujukan buku untuk kelas ini.");
        return;
    }
    for (int i = 0; i < loaded; ++i) {
        if (s_kka_mods[i].page_count == 0) {
            ui_belajar_show_error("Isi rujukan buku tidak tersedia.");
            return;
        }
    }
    s_kka_count = loaded;
    const char *cat_titles[SIM_KKA_MAX_MODS];
    for (int i = 0; i < s_kka_count; ++i) cat_titles[i] = s_kka_mods[i].title;
    ui_belajar_set_catalog(cat_titles, s_kka_count);
    ui_belajar_set_level_label(s_sim_level);
    printf("[NARA KKA] %d materi berbasis buku (%s) dimuat.\n", s_kka_count, s_sim_level);
}

#define SIM_ILLUS_W 164
#define SIM_ILLUS_H 126
#define SIM_ILLUS_BYTES (SIM_ILLUS_W * SIM_ILLUS_H * 2)
#define SIM_ZOOM_W 464
#define SIM_ZOOM_H 264
#define SIM_ZOOM_BYTES (SIM_ZOOM_W * SIM_ZOOM_H * 2)

static pthread_mutex_t s_illus_mtx = PTHREAD_MUTEX_INITIALIZER;
static uint8_t s_illus_buf[SIM_ILLUS_BYTES];
static bool s_illus_dirty = false;
static uint8_t s_zoom_buf[SIM_ZOOM_BYTES];
static bool s_zoom_dirty = false;
static volatile int s_illus_gen = 0;

typedef struct {
    int gen;
    int material_id;
    int page;
} sim_illus_req_t;

static void *sim_illus_fetch_thread(void *arg) {
    sim_illus_req_t *req = (sim_illus_req_t *)arg;
    char cmd[320];
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 8 \"http://127.0.0.1:8000/api/media/kka/illustration?material_id=%d&page=%d&w=%d&h=%d&format=rgb565\"",
             req->material_id, req->page, SIM_ILLUS_W, SIM_ILLUS_H);
    uint8_t *tmp = (uint8_t *)malloc(SIM_ILLUS_BYTES);
    if (tmp) {
        FILE *fp = popen(cmd, "r");
        if (fp) {
            size_t got = 0;
            while (got < SIM_ILLUS_BYTES) {
                size_t n = fread(tmp + got, 1, SIM_ILLUS_BYTES - got, fp);
                if (n == 0) break;
                got += n;
            }
            pclose(fp);
            if (got == SIM_ILLUS_BYTES && req->gen == s_illus_gen) {
                pthread_mutex_lock(&s_illus_mtx);
                memcpy(s_illus_buf, tmp, SIM_ILLUS_BYTES);
                s_illus_dirty = true;
                pthread_mutex_unlock(&s_illus_mtx);
            }
        }
        free(tmp);
    }
    free(req);
    return NULL;
}

static void *sim_zoom_fetch_thread(void *arg) {
    sim_illus_req_t *req = (sim_illus_req_t *)arg;
    char cmd[320];
    snprintf(cmd, sizeof(cmd),
             "curl -s --max-time 8 \"http://127.0.0.1:8000/api/media/kka/illustration?material_id=%d&page=%d&w=%d&h=%d&format=rgb565\"",
             req->material_id, req->page, SIM_ZOOM_W, SIM_ZOOM_H);
    uint8_t *tmp = (uint8_t *)malloc(SIM_ZOOM_BYTES);
    if (tmp) {
        FILE *fp = popen(cmd, "r");
        if (fp) {
            size_t got = 0;
            while (got < SIM_ZOOM_BYTES) {
                size_t n = fread(tmp + got, 1, SIM_ZOOM_BYTES - got, fp);
                if (n == 0) break;
                got += n;
            }
            pclose(fp);
            if (got == SIM_ZOOM_BYTES) {
                pthread_mutex_lock(&s_illus_mtx);
                memcpy(s_zoom_buf, tmp, SIM_ZOOM_BYTES);
                s_zoom_dirty = true;
                pthread_mutex_unlock(&s_illus_mtx);
            }
        }
        free(tmp);
    }
    free(req);
    return NULL;
}

void on_belajar_illus_zoom(void) {
    sim_illus_req_t *req = (sim_illus_req_t *)calloc(1, sizeof(*req));
    if (!req) return;
    if (s_sim_belajar_mat < 0 || s_sim_belajar_mat >= s_kka_count) {
        free(req);
        return;
    }
    req->material_id = s_kka_mods[s_sim_belajar_mat].id;
    req->page = s_sim_belajar_page;
    pthread_t th;
    pthread_create(&th, NULL, sim_zoom_fetch_thread, req);
    pthread_detach(th);
}

static void sim_fetch_book_illustration(int material_id, int page) {
    sim_illus_req_t *req = (sim_illus_req_t *)calloc(1, sizeof(*req));
    if (!req) return;
    req->gen = ++s_illus_gen;
    req->material_id = material_id;
    req->page = page;
    pthread_t th;
    pthread_create(&th, NULL, sim_illus_fetch_thread, req);
    pthread_detach(th);
}

static void sim_render_belajar_page(void) {
    if (s_kka_count <= 0) return;
    int m = (s_sim_belajar_mat >= 0 && s_sim_belajar_mat < s_kka_count) ? s_sim_belajar_mat : 0;
    const sim_kka_mod_t *module = &s_kka_mods[m];
    const char *page_text = "";
    size_t page_length = 0;
    int source_page = 1;
    int total = 0;
    for (int i = 0; i < module->page_count; i++) {
        const char *next = module->pages[i];
        do {
            size_t length = ui_belajar_page_length(next);
            if (++total <= s_sim_belajar_page) {
                page_text = next;
                page_length = length;
                source_page = i + 1;
            }
            next += length;
        } while (*next);
    }
    if (total == 0) total = 1;
    if (s_sim_belajar_page > total) s_sim_belajar_page = total;
    ui_belajar_set_source(module->source_label);
    ui_belajar_set_content(module->title, page_text, page_length, s_sim_belajar_page, total);
    sim_fetch_book_illustration(module->id, source_page);
}

void on_belajar_select(int material_index) {
    printf("[NARA KKA] Membuka Modul #%d\n", material_index);
    s_sim_belajar_mat = material_index;
    s_sim_belajar_page = 1;
    sim_render_belajar_page();
}

void on_belajar_retry(void) {
    printf("[NARA KKA] Muat ulang modul KKA...\n");
    sim_load_kka_materials(s_sim_level);
}

void on_belajar_page(int delta) {
    printf("[NARA KKA] Ganti Halaman (delta=%d)\n", delta);
    s_sim_belajar_page += delta;
    if (s_sim_belajar_page < 1) s_sim_belajar_page = 1;
    sim_render_belajar_page();
}

void on_belajar_speak(const char *page_text) {
    if (!page_text || !page_text[0]) return;
    printf("[NARA KKA] Bacakan materi (suara cewek): %s\n", page_text);
    ui_companion_show_speak("BACAKAN MATERI KKA", page_text);
    sim_speak_female(page_text);
}

void on_belajar_ask_ai(const char *chapter_title, const char *page_text) {
    if (!page_text || !page_text[0]) return;
    printf("[NARA KKA] Tanya AI tentang: %s\n", chapter_title ? chapter_title : "");
    char cmd[1024];
    /* Pass via env vars to avoid shell quoting issues */
    setenv("NARA_KKA_T", chapter_title ? chapter_title : "Materi KKA", 1);
    setenv("NARA_KKA_X", page_text, 1);
    snprintf(cmd, sizeof(cmd),
             "python3 -c \"import os,urllib.request,urllib.parse,json; "
             "u='http://127.0.0.1:8000/api/media/kka/explain?title='+urllib.parse.quote(os.environ['NARA_KKA_T'])+'&text='+urllib.parse.quote(os.environ['NARA_KKA_X']); "
             "d=json.loads(urllib.request.urlopen(u,timeout=4).read()); print(d.get('explanation',''))\" 2>/dev/null");
    char ans[320] = {0};
    FILE *fp = popen(cmd, "r");
    if (fp) {
        size_t n = fread(ans, 1, sizeof(ans) - 1, fp);
        ans[n] = '\0';
        pclose(fp);
    }
    if (!ans[0]) {
        snprintf(ans, sizeof(ans), "Intinya: pelajari konsep %s langkah demi langkah, lalu coba langsung di Coding Lab!",
                 chapter_title ? chapter_title : "KKA");
    }
    ui_companion_show_speak("PENJELASAN AI TUTOR KKA", ans);
    sim_speak_female(ans);
}

void on_belajar_complete(int material_index) {
    if (material_index < 0 || material_index >= s_kka_count) return;
    if (!s_kka_mods[material_index].done) {
        s_kka_mods[material_index].done = true;
        s_sim_xp += 25;
        ui_belajar_mark_completed(material_index, true);
        ui_profile_set_stats(s_sim_level, s_sim_xp, 4);
        ui_profile_unlock_badge(3, "Lencana Terbuka! +25 XP");
        ui_companion_show_speak("MODUL KKA SELESAI! +25 XP",
                                "Keren! Progres KKA kamu tercatat dan XP Profil bertambah +25 XP. Siap lanjut ke Video KKA atau Coding Lab!");
        sim_speak_female("Keren! Modul KKA selesai dan kamu dapat tambahan dua puluh lima XP.");
    } else {
        ui_companion_show_speak("SUDAH SELESAI",
                                "Modul KKA ini sudah selesai kamu pelajari. Pilih modul KKA berikutnya atau uji di Latihan!");
    }
}

void on_profile_level_changed(const char *new_level) {
    if (!new_level || !new_level[0]) return;
    printf("[NARA KKA] Jenjang Profil berubah -> %s (sinkron modul KKA resmi!)\n", new_level);
    sim_load_kka_materials(new_level);
}

#define SIM_QUIZ_MAX 10

typedef struct {
    char q[210];
    char opts[4][104];
    int correct;
    char explanation[168];
} sim_quiz_item_t;

static sim_quiz_item_t s_sim_quiz[SIM_QUIZ_MAX];
static int s_sim_quiz_user_ans[SIM_QUIZ_MAX];
static int s_sim_quiz_count = 0;
static int s_sim_quiz_idx = 0;
static int s_sim_quiz_score = 0;
static int s_sim_review_idx = 0;

/* Arcade Blitz 60s State */
static bool s_blitz_active = false;
static int s_blitz_sec = 60;
static int s_blitz_combo = 0;
static int s_blitz_score = 0;
static int s_blitz_best = 0;
static int s_blitz_answered = 0;
static int s_blitz_correct = 0;
static lv_timer_t *s_blitz_timer = NULL;

static void sim_blitz_stop(bool show_result) {
    s_blitz_active = false;
    if (s_blitz_timer) {
        lv_timer_delete(s_blitz_timer);
        s_blitz_timer = NULL;
    }
    if (s_blitz_score > s_blitz_best) s_blitz_best = s_blitz_score;
    ui_latihan_set_blitz_hud(false, 0, 0, s_blitz_score, s_blitz_best);
    if (show_result) {
        int bonus_xp = s_blitz_score / 2;
        if (bonus_xp > 0) {
            s_sim_xp += bonus_xp;
            ui_profile_set_stats(s_sim_level, s_sim_xp, 4);
        }
        char msg[128];
        snprintf(msg, sizeof(msg), "Waktu habis! Skor Blitz: %d (Rekor: %d) | +%d XP",
                 s_blitz_score, s_blitz_best, bonus_xp);
        ui_island_toast(msg);
        sim_speak_female("Waktu tantangan enam puluh detik selesai! Kerja bagus!");
        ui_latihan_show_result(s_blitz_correct, s_blitz_answered > 0 ? s_blitz_answered : 1);
    }
}

static void sim_blitz_tick_cb(lv_timer_t *t) {
    (void)t;
    if (!s_blitz_active || ui_get_active_screen() != UI_SCREEN_LATIHAN) {
        sim_blitz_stop(false);
        return;
    }
    s_blitz_sec--;
    if (s_blitz_sec <= 0) {
        sim_blitz_stop(true);
        return;
    }
    ui_latihan_set_blitz_hud(true, s_blitz_sec, s_blitz_combo, s_blitz_score, s_blitz_best);
}

void on_latihan_blitz_toggle(bool start) {
    if (!start) {
        sim_blitz_stop(false);
        sim_load_kka_questions(s_sim_level);
        return;
    }
    sim_load_kka_questions(s_sim_level);
    s_blitz_active = true;
    s_blitz_sec = 60;
    s_blitz_combo = 0;
    s_blitz_score = 0;
    s_blitz_answered = 0;
    s_blitz_correct = 0;
    if (s_blitz_timer) lv_timer_delete(s_blitz_timer);
    s_blitz_timer = lv_timer_create(sim_blitz_tick_cb, 1000, NULL);
    ui_latihan_set_blitz_hud(true, s_blitz_sec, 0, 0, s_blitz_best);
    ui_island_toast("Blitz 60 Detik Dimulai!");
}

static void sim_render_quiz_current(void) {
    if (s_sim_quiz_count <= 0) return;
    const sim_quiz_item_t *cur = &s_sim_quiz[s_sim_quiz_idx];
    const char *opt_ptrs[4] = {cur->opts[0], cur->opts[1], cur->opts[2], cur->opts[3]};
    ui_latihan_set_question(cur->q, opt_ptrs, s_sim_quiz_idx + 1, s_sim_quiz_count);
}

static void sim_load_kka_questions(const char *level) {
    const char *lvl = (level && level[0]) ? level : s_sim_level;
    char cmd[640];
    snprintf(cmd, sizeof(cmd),
             "python3 -c \"import urllib.request,urllib.parse,json; "
             "u='http://127.0.0.1:8000/api/media/kka/questions?limit=10&level='+urllib.parse.quote('%s'); "
             "d=json.loads(urllib.request.urlopen(u,timeout=5).read()); "
             "[print(str(q['correct_idx'])+'\\t'+q['question']+'\\t'+'\\t'.join(q['options'][:4])+'\\t'+q.get('explanation','')) "
             "for q in d.get('questions',[])[:10]]\" 2>/dev/null",
             lvl);

    int loaded = 0;
    FILE *fp = popen(cmd, "r");
    if (fp) {
        char line[512];
        while (loaded < SIM_QUIZ_MAX && fgets(line, sizeof(line), fp)) {
            size_t ln = strlen(line);
            while (ln > 0 && (line[ln - 1] == '\n' || line[ln - 1] == '\r')) line[--ln] = '\0';
            char *cols[7] = {0};
            int ci = 0;
            char *p = line;
            while (ci < 7 && p) {
                cols[ci++] = p;
                char *tab = strchr(p, '\t');
                if (!tab) break;
                *tab = '\0';
                p = tab + 1;
            }
            if (ci >= 6) {
                sim_quiz_item_t *it = &s_sim_quiz[loaded++];
                it->correct = atoi(cols[0]);
                if (it->correct < 0 || it->correct > 3) it->correct = 0;
                snprintf(it->q, sizeof(it->q), "%s", cols[1]);
                for (int k = 0; k < 4; ++k) snprintf(it->opts[k], sizeof(it->opts[k]), "%s", cols[2 + k]);
                snprintf(it->explanation, sizeof(it->explanation), "%s", (ci >= 7 && cols[6]) ? cols[6] : "");
            }
        }
        pclose(fp);
    }

    if (loaded == 0) {
        loaded = 1;
        snprintf(s_sim_quiz[0].q, sizeof(s_sim_quiz[0].q), "Apa kepanjangan dari KKA dalam Kurikulum Nasional?");
        snprintf(s_sim_quiz[0].opts[0], sizeof(s_sim_quiz[0].opts[0]), "A. Koding dan Kecerdasan Artifisial");
        snprintf(s_sim_quiz[0].opts[1], sizeof(s_sim_quiz[0].opts[1]), "B. Komputer Kreatif Abad-21");
        snprintf(s_sim_quiz[0].opts[2], sizeof(s_sim_quiz[0].opts[2]), "C. Kelas Karsa Akademik");
        snprintf(s_sim_quiz[0].opts[3], sizeof(s_sim_quiz[0].opts[3]), "D. Komunikasi Kerja Aktif");
        s_sim_quiz[0].correct = 0;
        snprintf(s_sim_quiz[0].explanation, sizeof(s_sim_quiz[0].explanation), "KKA adalah Koding dan Kecerdasan Artifisial.");
    }

    s_sim_quiz_count = loaded;
    s_sim_quiz_idx = 0;
    s_sim_quiz_score = 0;
    for (int i = 0; i < SIM_QUIZ_MAX; ++i) s_sim_quiz_user_ans[i] = -1;
    sim_render_quiz_current();
    printf("[NARA KKA] %d soal resmi KKA (%s) dimuat untuk Latihan!\n", s_sim_quiz_count, lvl);
}

static void sim_quiz_next_cb(lv_timer_t *t) {
    lv_timer_delete(t);
    if (s_blitz_active) {
        s_sim_quiz_idx++;
        if (s_sim_quiz_idx >= s_sim_quiz_count) {
            /* Seamlessly loop/reload fresh KKA questions during 60s Blitz! */
            sim_load_kka_questions(s_sim_level);
            ui_latihan_set_blitz_hud(true, s_blitz_sec, s_blitz_combo, s_blitz_score, s_blitz_best);
        } else {
            sim_render_quiz_current();
            ui_latihan_set_blitz_hud(true, s_blitz_sec, s_blitz_combo, s_blitz_score, s_blitz_best);
        }
        return;
    }
    s_sim_quiz_idx++;
    if (s_sim_quiz_idx >= s_sim_quiz_count) {
        s_sim_xp += s_sim_quiz_score * 10;
        ui_profile_set_stats(s_sim_level, s_sim_xp, 4);
        if (s_sim_quiz_count > 0 && (s_sim_quiz_score * 100 / s_sim_quiz_count) >= 80) {
            ui_profile_unlock_badge(1, "Quiz Hero Terbuka!");
        }
        ui_latihan_show_result(s_sim_quiz_score, s_sim_quiz_count);
    } else {
        sim_render_quiz_current();
    }
}

void on_latihan_answer(int option_index) {
    if (s_sim_quiz_count <= 0) return;
    printf("[NARA KKA] Latihan: Jawaban dipilih index %d (kunci=%d)\n",
           option_index, s_sim_quiz[s_sim_quiz_idx].correct);
    if (s_sim_quiz_idx >= 0 && s_sim_quiz_idx < SIM_QUIZ_MAX) {
        s_sim_quiz_user_ans[s_sim_quiz_idx] = option_index;
    }
    bool ok = (option_index == s_sim_quiz[s_sim_quiz_idx].correct);
    if (s_blitz_active) {
        s_blitz_answered++;
        if (ok) {
            s_blitz_correct++;
            s_blitz_combo++;
            int mult = s_blitz_combo >= 4 ? 4 : s_blitz_combo;
            s_blitz_score += 10 * mult;
            if (s_blitz_combo == 3) ui_island_toast("COMBO x3! Terus gas!");
        } else {
            s_blitz_combo = 0;
        }
        ui_latihan_set_blitz_hud(true, s_blitz_sec, s_blitz_combo, s_blitz_score, s_blitz_best);
        ui_latihan_show_feedback(ok);
        lv_timer_t *t = lv_timer_create(sim_quiz_next_cb, 380, NULL);
        lv_timer_set_repeat_count(t, 1);
        return;
    }
    if (ok) s_sim_quiz_score++;
    ui_latihan_show_feedback(ok);
    lv_timer_t *t = lv_timer_create(sim_quiz_next_cb, 1050, NULL);
    lv_timer_set_repeat_count(t, 1);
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

    char out[512] = {0};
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

    const sim_dyn_coding_t *cur = &s_dyn_coding[s_sim_coding_idx];
    bool passed = (strcmp(out, cur->expected) == 0);
    if (passed) {
        s_sim_coding_score++;
        s_sim_xp += 15;
        ui_profile_set_stats(s_sim_level, s_sim_xp, 4);
        ui_profile_unlock_badge(0, "First Code Aktif! +15 XP");
    }

    /* Clean up verbose Python traceback so error message is immediately readable */
    char clean_out[200];
    if (strstr(out, "Traceback") != NULL || strstr(out, "File \"/tmp/nara_sim_code.py\"") != NULL) {
        const char *last_nl = strrchr(out, '\n');
        const char *err_line = last_nl ? (last_nl + 1) : out;
        int err_lineno = 0;
        const char *lp = strstr(out, ", line ");
        if (lp) err_lineno = atoi(lp + 7);
        if (err_lineno > 0) {
            snprintf(clean_out, sizeof(clean_out), "Error baris %d:\n%s", err_lineno, err_line);
        } else {
            snprintf(clean_out, sizeof(clean_out), "Error:\n%s", err_line);
        }
    } else {
        snprintf(clean_out, sizeof(clean_out), "%s", out[0] ? out : "(tidak ada output)");
    }

    /* Flatten multiline expected (e.g. "0\n1\n2" -> "0, 1, 2") for compact display */
    char exp_flat[64];
    size_t ei = 0;
    for (const char *p = cur->expected; *p && ei + 2 < sizeof(exp_flat); ++p) {
        if (*p == '\n') {
            exp_flat[ei++] = ',';
            exp_flat[ei++] = ' ';
        } else {
            exp_flat[ei++] = *p;
        }
    }
    exp_flat[ei] = '\0';

    char detail[200];
    if (passed) {
        snprintf(detail, sizeof(detail), "Mantap! %s", cur->explanation);
    } else {
        snprintf(detail, sizeof(detail), "Target: %s\nTips: %s",
                 exp_flat, cur->explanation);
    }
    printf("[NARA TFT] Output: '%s' (passed=%d)\n", clean_out, passed);
    if (s_sim_coding_idx >= 0 && s_sim_coding_idx < SIM_CODING_MAX) {
        snprintf(s_sim_coding_user_out[s_sim_coding_idx],
                 sizeof(s_sim_coding_user_out[s_sim_coding_idx]), "%s", clean_out);
    }
    ui_coding_show_loading(false);
    ui_coding_show_feedback(passed, clean_out, detail);
}

void on_coding_next(void) {
    if (s_sim_coding_idx + 1 >= s_sim_coding_count) {
        ui_coding_show_result(s_sim_coding_score, s_sim_coding_count);
    } else {
        sim_load_coding_challenge(s_sim_coding_idx + 1);
    }
}

static void sim_show_review_page(bool coding) {
    static const char *letters[4] = {"A", "B", "C", "D"};
    if (coding) {
        if (s_sim_coding_count <= 0) return;
        if (s_sim_review_idx < 0) s_sim_review_idx = s_sim_coding_count - 1;
        if (s_sim_review_idx >= s_sim_coding_count) s_sim_review_idx = 0;
        const sim_dyn_coding_t *c = &s_dyn_coding[s_sim_review_idx];
        const char *uout = s_sim_coding_user_out[s_sim_review_idx][0]
                           ? s_sim_coding_user_out[s_sim_review_idx] : "(belum dijawab)";
        ui_result_set_review(c->title, uout, c->expected, c->explanation,
                             s_sim_review_idx + 1, s_sim_coding_count);
    } else {
        if (s_sim_quiz_count <= 0) return;
        if (s_sim_review_idx < 0) s_sim_review_idx = s_sim_quiz_count - 1;
        if (s_sim_review_idx >= s_sim_quiz_count) s_sim_review_idx = 0;
        const sim_quiz_item_t *q = &s_sim_quiz[s_sim_review_idx];
        int ua = s_sim_quiz_user_ans[s_sim_review_idx];
        char ubuf[120], cbuf[120];
        if (ua >= 0 && ua < 4) {
            snprintf(ubuf, sizeof(ubuf), "%s. %s", letters[ua], q->opts[ua]);
        } else {
            snprintf(ubuf, sizeof(ubuf), "(belum dijawab)");
        }
        snprintf(cbuf, sizeof(cbuf), "%s. %s", letters[q->correct], q->opts[q->correct]);
        ui_result_set_review(q->q, ubuf, cbuf, q->explanation,
                             s_sim_review_idx + 1, s_sim_quiz_count);
    }
}

bool on_result_action(bool coding, ui_result_action_t action) {
    printf("[NARA KKA] Result Action: %d (coding=%d)\n", action, coding);
    if (action == UI_RESULT_RETRY) {
        if (coding) {
            s_sim_coding_score = 0;
            sim_load_coding_challenge(0);
            ui_show_screen(UI_SCREEN_CODING);
        } else {
            sim_load_kka_questions(s_sim_level);
            ui_show_screen(UI_SCREEN_LATIHAN);
        }
        return true;
    }
    if (action == UI_RESULT_REVIEW) {
        s_sim_review_idx = 0;
        sim_show_review_page(coding);
        return true;
    }
    ui_show_screen(UI_SCREEN_HOME);
    return true;
}

void on_result_review_page(bool coding, int delta) {
    printf("[NARA KKA] Review Page delta: %d (coding=%d)\n", delta, coding);
    s_sim_review_idx += delta;
    sim_show_review_page(coding);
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

static int s_voice_q_idx = 0;
static pthread_mutex_t s_voice_mtx = PTHREAD_MUTEX_INITIALIZER;
static bool s_voice_dirty = false;
static char s_voice_q_buf[128];
static char s_voice_a_buf[240];

static void *sim_voice_ask_thread(void *arg) {
    char *q = (char *)arg;
    setenv("NARA_VQ", q, 1);
    setenv("NARA_VL", s_sim_level, 1);
    char ans[240] = {0};
    FILE *fp = popen(
        "python3 -c \"import os,urllib.request,urllib.parse,json; "
        "u='http://127.0.0.1:8000/api/media/voice/ask?q='+urllib.parse.quote(os.environ['NARA_VQ'])+'&level='+urllib.parse.quote(os.environ['NARA_VL']); "
        "d=json.loads(urllib.request.urlopen(u,timeout=12).read()); print(d.get('answer',''))\" 2>/dev/null",
        "r");
    if (fp) {
        size_t n = fread(ans, 1, sizeof(ans) - 1, fp);
        ans[n] = '\0';
        pclose(fp);
    }
    size_t al = strlen(ans);
    while (al > 0 && (ans[al - 1] == '\n' || ans[al - 1] == '\r')) ans[--al] = '\0';
    if (!ans[0]) {
        snprintf(ans, sizeof(ans), "NARA siap membantu belajar KKA %s! Coba tanyakan konsep Python, algoritma, atau etika AI.", s_sim_level);
    }
    pthread_mutex_lock(&s_voice_mtx);
    snprintf(s_voice_q_buf, sizeof(s_voice_q_buf), "%s", q);
    snprintf(s_voice_a_buf, sizeof(s_voice_a_buf), "%s", ans);
    s_voice_dirty = true;
    pthread_mutex_unlock(&s_voice_mtx);
    sim_speak_female(ans);
    free(q);
    return NULL;
}

void on_voice_action(bool vision) {
    int vmode = ui_voice_get_mode();
    printf("[NARA VOICE] Voice AI action (vision=%d, mode=%d)\n", vision, vmode);
    if (vision && vmode == 1) {
        const char *ans = "Langkah 1: kurangi kedua sisi dengan 4 jadi 2x = 6. Langkah 2: bagi 2, maka x = 3!";
        ui_voice_set_answer("[Foto Soal] Berapa hasil 2x + 4 = 10?", ans);
        sim_speak_female(ans);
        ui_profile_unlock_badge(2, "Voice Pro Aktif!");
    } else if (vision && vmode == 2) {
        const char *ans = "Itu sensor ultrasonik HC-SR04 untuk mengukur jarak. Hubungkan VCC ke 5V, GND ke ground, serta Trig dan Echo ke GPIO.";
        ui_voice_set_answer("[Foto Komponen] Ini modul apa ya?", ans);
        sim_speak_female(ans);
        ui_profile_unlock_badge(2, "Voice Pro Aktif!");
    } else {
        static const char *kka_prompts[5] = {
            "Jelaskan apa itu Koding dan Kecerdasan Artifisial?",
            "Apa perbedaan algoritma dan flowchart?",
            "Bagaimana cara membuat prompt AI yang efektif?",
            "Apa 4 pilar berpikir komputasional?",
            "Kenapa etika dan hak cipta penting saat memakai AI?"
        };
        const char *q = kka_prompts[s_voice_q_idx++ % 5];
        ui_voice_set_state(UI_VOICE_ANSWERING);
        pthread_t th;
        pthread_create(&th, NULL, sim_voice_ask_thread, strdup(q));
        pthread_detach(th);
    }
}

void on_setting_action(int action) {
    printf("[NARA TFT] Setting Action: %d\n", action);
    if (action == 0) {
        ui_companion_show_speak("SINKRONISASI BERHASIL", "Data materi KKA, XP, dan pengaturan NARA berhasil disinkronkan ke server.");
    } else if (action == 1) {
        ui_home_set_status(true, true);
        ui_companion_show_speak("RECONNECT OK", "Koneksi Wi-Fi dan MQTT NARA berhasil disambungkan ulang!");
    } else if (action == 2) {
        ui_island_toast("Cek Firmware OTA...");
        ui_companion_show_speak("UPDATE FIRMWARE OTA", "Di perangkat ESP32-S3, tombol ini menjalankan nara_ota_start_from_url() untuk update firmware via Wi-Fi tanpa kabel USB.");
    } else if (action == 3) {
        ui_island_toast("Mode Captive Portal Wi-Fi");
        ui_wifi_set_provisioning("NARA-SETUP-AP", "192.168.4.1");
        ui_show_screen(UI_SCREEN_WIFI);
    }
}

void on_setting_brightness_changed(int brightness) {
    printf("[NARA TFT] Kecerahan layar -> %d%%\n", brightness);
}

static pid_t s_music_pid = -1;
static pid_t s_tts_pid = -1;
static int s_sim_volume = 80;

static void sim_tts_stop(void) {
    if (s_tts_pid > 0) {
        kill(s_tts_pid, SIGTERM);
        waitpid(s_tts_pid, NULL, WNOHANG);
        s_tts_pid = -1;
    }
}

static void sim_speak_female(const char *text) {
    if (!text || !text[0]) return;
    sim_tts_stop();
    pid_t pid = fork();
    if (pid == 0) {
        char vol_arg[32];
        snprintf(vol_arg, sizeof(vol_arg), "--volume=%d", s_sim_volume);
        setenv("NARA_TTS_TEXT", text, 1);
        /* Fetch female TTS MP3 via python3 -> /tmp/nara_tts.mp3, then play cleanly with mpv */
        execlp("sh", "sh", "-c",
               "python3 -c \"import os,urllib.request,urllib.parse; "
               "u='http://127.0.0.1:8000/api/media/tts?text='+urllib.parse.quote(os.environ['NARA_TTS_TEXT'][:360]); "
               "open('/tmp/nara_tts.mp3','wb').write(urllib.request.urlopen(u,timeout=10).read())\" 2>/dev/null "
               "&& mpv --no-video --really-quiet --volume=\"$1\" /tmp/nara_tts.mp3",
               "sh", vol_arg + 9, (char *)NULL);
        _exit(127);
    } else if (pid > 0) {
        s_tts_pid = pid;
    }
}

static void sim_music_stop(void) {
    if (s_music_pid > 0) {
        kill(s_music_pid, SIGTERM);
        waitpid(s_music_pid, NULL, WNOHANG);
        s_music_pid = -1;
    }
}

void on_setting_volume_changed(int volume) {
    s_sim_volume = volume;
    printf("[NARA TFT] Volume diubah -> %d%%\n", volume);
}

void on_music_control(bool playing, int track_idx) {
    static const char *proxy_urls[3] = {
        "http://127.0.0.1:8000/api/media/music/stream?format=mp3&url=http%3A%2F%2Fusa9.fastcast4u.com%2Fproxy%2Fjamz%3Fmp%3D%2F1",
        "http://127.0.0.1:8000/api/media/music/stream?format=mp3&url=https%3A%2F%2Flfhh.radioca.st%2Fstream",
        "http://127.0.0.1:8000/api/media/music/stream?format=mp3&url=https%3A%2F%2Fstream.srg-ssr.ch%2Fm%2Frsc_de%2Fmp3_128"
    };
    sim_music_stop();
    if (!playing) {
        printf("[NARA TFT] Musik dijeda.\n");
        return;
    }
    int t = (track_idx >= 0 && track_idx < 3) ? track_idx : 0;
    printf("[NARA TFT] Memutar stream live via nara-server (track %d, vol %d%%)...\n", t, s_sim_volume);
    pid_t pid = fork();
    if (pid == 0) {
        char vol_arg[32];
        snprintf(vol_arg, sizeof(vol_arg), "--volume=%d", s_sim_volume);
        execlp("mpv", "mpv", "--no-video", "--really-quiet", vol_arg, proxy_urls[t], (char *)NULL);
        _exit(127);
    } else if (pid > 0) {
        s_music_pid = pid;
    }
}

void on_setting_test_speaker(void) {
    printf("[NARA TFT] Tes Speaker MAX98357 (suara cewek)!\n");
    const char *msg = "Halo! Aku NARA, asisten tutor belajarmu. Speaker suara cewek berfungsi dengan jernih!";
    ui_companion_show_speak("TES SPEAKER (SUARA CEWEK)", msg);
    sim_speak_female(msg);
}

/* ============================================================================
 * Contextual YouTube Video Materi Player (streams via nara-server MJPEG + Audio)
 * ============================================================================ */
#define SIM_VID_W 464
#define SIM_VID_H 260
#define SIM_VID_BYTES (SIM_VID_W * SIM_VID_H * 2)
#define SIM_VID_MAX 4

typedef struct {
    char id[20];
    char title[96];
} sim_yt_item_t;

static pthread_mutex_t s_vid_mtx = PTHREAD_MUTEX_INITIALIZER;
static uint8_t s_vid_buf[2][SIM_VID_BYTES];
static int s_vid_front = 0;
static bool s_vid_frame_dirty = false;
static bool s_vid_info_dirty = false;
static bool s_vid_pb_dirty = false;
static bool s_vid_paused = false;
static int s_vid_start_sec = 0;
static int s_vid_pos_sec = 0;
static char s_vid_chap[64] = "";
static char s_vid_title[96] = "";
static char s_vid_status[64] = "";
static int s_vid_cur = 0;
static int s_vid_total = 0;
static sim_yt_item_t s_vid_list[SIM_VID_MAX];

static volatile int s_vid_gen = 0;
static pid_t s_vid_ff_pid = -1;
static pid_t s_vid_audio_pid = -1;

static void sim_video_kill_procs(void) {
    if (s_vid_ff_pid > 0) {
        kill(s_vid_ff_pid, SIGCONT);
        kill(s_vid_ff_pid, SIGTERM);
        waitpid(s_vid_ff_pid, NULL, WNOHANG);
        s_vid_ff_pid = -1;
    }
    if (s_vid_audio_pid > 0) {
        kill(s_vid_audio_pid, SIGCONT);
        kill(s_vid_audio_pid, SIGTERM);
        waitpid(s_vid_audio_pid, NULL, WNOHANG);
        s_vid_audio_pid = -1;
    }
    s_vid_paused = false;
}

static void sim_video_stop(void) {
    s_vid_gen++;
    sim_video_kill_procs();
}

static void sim_video_set_ui_state(const char *chap, const char *title, const char *status, int idx, int total) {
    pthread_mutex_lock(&s_vid_mtx);
    snprintf(s_vid_chap, sizeof(s_vid_chap), "%s", chap ? chap : "");
    snprintf(s_vid_title, sizeof(s_vid_title), "%s", title ? title : "");
    snprintf(s_vid_status, sizeof(s_vid_status), "%s", status ? status : "");
    s_vid_cur = idx;
    s_vid_total = total;
    s_vid_info_dirty = true;
    pthread_mutex_unlock(&s_vid_mtx);
}

static void *sim_video_stream_thread(void *arg) {
    int my_gen = (int)(intptr_t)arg;
    char vid_id[20], vtitle[96], chap[64];
    int idx, total, start_sec;

    pthread_mutex_lock(&s_vid_mtx);
    idx = s_vid_cur;
    total = s_vid_total;
    start_sec = s_vid_start_sec;
    s_vid_pos_sec = start_sec;
    s_vid_paused = false;
    snprintf(chap, sizeof(chap), "%s", s_vid_chap);
    snprintf(vid_id, sizeof(vid_id), "%s", s_vid_list[idx].id);
    snprintf(vtitle, sizeof(vtitle), "%s", s_vid_list[idx].title);
    pthread_mutex_unlock(&s_vid_mtx);

    if (my_gen != s_vid_gen || !vid_id[0]) return NULL;

    char buf_msg[48];
    if (start_sec > 0) {
        snprintf(buf_msg, sizeof(buf_msg), "Melompat ke %02d:%02d...", start_sec / 60, start_sec % 60);
    } else {
        snprintf(buf_msg, sizeof(buf_msg), "Buffering video & audio...");
    }
    sim_video_set_ui_state(chap, vtitle, buf_msg, idx, total);

    char av_url[288];
    snprintf(av_url, sizeof(av_url),
             "http://127.0.0.1:8000/api/media/youtube/av?v=%s&w=%d&h=%d&fps=20&start=%d",
             vid_id, SIM_VID_W, SIM_VID_H, start_sec);

    printf("[NARA VIDEO] Memutar A/V sinkron '%s' (%s, start=%ds)\n", vtitle, vid_id, start_sec);

    /* Single FFmpeg process: demux locked A/V stream -> RGB565LE video to pipe:1 + synced audio to PulseAudio */
    int pfd[2];
    if (pipe(pfd) != 0) return NULL;
    pid_t fpid = fork();
    if (fpid == 0) {
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[1]);
        int devnull = open("/dev/null", O_WRONLY);
        if (devnull >= 0) { dup2(devnull, STDERR_FILENO); close(devnull); }
        char vol_filter[32];
        snprintf(vol_filter, sizeof(vol_filter), "volume=%.2f", (double)s_sim_volume / 100.0);
        execlp("ffmpeg", "ffmpeg", "-hide_banner", "-loglevel", "error",
               "-re",
               "-thread_queue_size", "512",
               "-probesize", "65536", "-analyzeduration", "200000",
               "-i", av_url,
               "-map", "0:v", "-pix_fmt", "rgb565le", "-f", "rawvideo", "pipe:1",
               "-map", "0:a", "-af", vol_filter, "-f", "pulse", "-buffer_duration", "200", "NARA Video Materi",
               (char *)NULL);
        _exit(127);
    }
    close(pfd[1]);
    if (fpid <= 0) { close(pfd[0]); return NULL; }
    s_vid_ff_pid = fpid;

    int frame_cnt = 0;
    while (my_gen == s_vid_gen) {
        int back = 1 - s_vid_front;
        size_t got = 0;
        while (got < SIM_VID_BYTES && my_gen == s_vid_gen) {
            ssize_t n = read(pfd[0], s_vid_buf[back] + got, SIM_VID_BYTES - got);
            if (n <= 0) { got = 0; break; }
            got += (size_t)n;
        }
        if (got < SIM_VID_BYTES || my_gen != s_vid_gen) break;
        frame_cnt++;
        if (frame_cnt == 1) printf("[NARA VIDEO] Frame #1 diterima & tampil di layar!\n");
        int new_sec = start_sec + (frame_cnt / 20);
        pthread_mutex_lock(&s_vid_mtx);
        s_vid_front = back;
        s_vid_frame_dirty = true;
        if (new_sec != s_vid_pos_sec || frame_cnt == 1) {
            s_vid_pos_sec = new_sec;
            s_vid_pb_dirty = true;
        }
        pthread_mutex_unlock(&s_vid_mtx);
    }

    close(pfd[0]);
    if (my_gen == s_vid_gen) {
        sim_video_kill_procs();
    }
    return NULL;
}

static void sim_video_launch_current(void) {
    sim_video_kill_procs();
    int gen = ++s_vid_gen;
    pthread_t th;
    pthread_create(&th, NULL, sim_video_stream_thread, (void *)(intptr_t)gen);
    pthread_detach(th);
}

typedef struct {
    int gen;
    int mat_idx;
    char chap[64];
} sim_vid_search_req_t;

static void *sim_video_search_thread(void *arg) {
    sim_vid_search_req_t *req = (sim_vid_search_req_t *)arg;
    const char *q = (req->mat_idx >= 0 && req->mat_idx < s_kka_count && s_kka_mods[req->mat_idx].video_query[0])
                    ? s_kka_mods[req->mat_idx].video_query
                    : "Koding Kecerdasan Artifisial Python Pemula";

    char cmd[512];
    snprintf(cmd, sizeof(cmd),
             "python3 -c \"import urllib.request,urllib.parse,json; "
             "u='http://127.0.0.1:8000/api/media/youtube/search?limit=4&q='+urllib.parse.quote('%s'); "
             "d=json.loads(urllib.request.urlopen(u,timeout=8).read()); "
             "[print(v.get('video_id',''),'\\t',v.get('title','')[:80]) for v in d.get('videos',[]) if v.get('video_id')]\" 2>/dev/null",
             q);

    sim_yt_item_t found[SIM_VID_MAX];
    int count = 0;
    FILE *fp = popen(cmd, "r");
    if (fp) {
        char line[160];
        while (count < SIM_VID_MAX && fgets(line, sizeof(line), fp)) {
            char *tab = strchr(line, '\t');
            if (!tab) continue;
            *tab = '\0';
            char *id = line;
            char *ttl = tab + 1;
            /* trim spaces/newlines */
            while (*id == ' ') id++;
            size_t idl = strlen(id);
            while (idl > 0 && (id[idl - 1] == ' ' || id[idl - 1] == '\r' || id[idl - 1] == '\n')) id[--idl] = '\0';
            while (*ttl == ' ') ttl++;
            size_t tl = strlen(ttl);
            while (tl > 0 && (ttl[tl - 1] == '\r' || ttl[tl - 1] == '\n')) ttl[--tl] = '\0';
            if (idl >= 6 && idl < 18) {
                snprintf(found[count].id, sizeof(found[count].id), "%s", id);
                snprintf(found[count].title, sizeof(found[count].title), "%s", ttl[0] ? ttl : "Video Materi Koding");
                count++;
            }
        }
        pclose(fp);
    }

    if (count == 0) {
        /* Fallback coding tutorial video if offline/search slow */
        snprintf(found[0].id, sizeof(found[0].id), "poZtdyC24P4");
        snprintf(found[0].title, sizeof(found[0].title), "Belajar Python Dasar untuk Pemula");
        count = 1;
    }

    if (req->gen == s_vid_gen) {
        pthread_mutex_lock(&s_vid_mtx);
        for (int i = 0; i < count; ++i) s_vid_list[i] = found[i];
        s_vid_total = count;
        s_vid_cur = 0;
        snprintf(s_vid_chap, sizeof(s_vid_chap), "%s", req->chap);
        pthread_mutex_unlock(&s_vid_mtx);
        sim_video_launch_current();
    }
    free(req);
    return NULL;
}

void on_belajar_video_open(const char *chapter_title, int material_index) {
    sim_music_stop();
    sim_video_stop();
    sim_vid_search_req_t *req = (sim_vid_search_req_t *)calloc(1, sizeof(*req));
    if (!req) return;
    req->gen = s_vid_gen;
    req->mat_idx = (material_index >= 0 && material_index < 4) ? material_index : s_sim_belajar_mat;
    snprintf(req->chap, sizeof(req->chap), "%s", (chapter_title && chapter_title[0]) ? chapter_title : "Materi Koding");
    sim_video_set_ui_state(req->chap, "Mencari video sesuai bab...", "Mencari video materi...", 0, 1);
    pthread_t th;
    pthread_create(&th, NULL, sim_video_search_thread, req);
    pthread_detach(th);
}

void on_belajar_video_nav(int delta) {
    pthread_mutex_lock(&s_vid_mtx);
    if (s_vid_total <= 1) { pthread_mutex_unlock(&s_vid_mtx); return; }
    s_vid_cur = (s_vid_cur + delta + s_vid_total) % s_vid_total;
    s_vid_start_sec = 0;
    s_vid_pos_sec = 0;
    pthread_mutex_unlock(&s_vid_mtx);
    sim_video_launch_current();
}

void on_belajar_video_pause_toggle(void) {
    if (s_vid_ff_pid <= 0) return;
    pthread_mutex_lock(&s_vid_mtx);
    s_vid_paused = !s_vid_paused;
    bool p = s_vid_paused;
    s_vid_pb_dirty = true;
    pthread_mutex_unlock(&s_vid_mtx);
    kill(s_vid_ff_pid, p ? SIGSTOP : SIGCONT);
    printf("[NARA VIDEO] %s di %02d:%02d\n", p ? "Dijeda (Pause)" : "Dilanjutkan (Play)",
           s_vid_pos_sec / 60, s_vid_pos_sec % 60);
}

void on_belajar_video_seek(int delta_sec) {
    pthread_mutex_lock(&s_vid_mtx);
    if (s_vid_total <= 0) { pthread_mutex_unlock(&s_vid_mtx); return; }
    int target = s_vid_pos_sec + delta_sec;
    if (target < 0) target = 0;
    s_vid_start_sec = target;
    s_vid_pos_sec = target;
    s_vid_paused = false;
    s_vid_pb_dirty = true;
    pthread_mutex_unlock(&s_vid_mtx);
    printf("[NARA VIDEO] Seek %+ds -> %02d:%02d\n", delta_sec, target / 60, target % 60);
    sim_video_launch_current();
}

void on_belajar_video_close(void) {
    printf("[NARA VIDEO] Menutup pemutar video materi.\n");
    s_vid_start_sec = 0;
    s_vid_pos_sec = 0;
    sim_video_stop();
}

static void handle_key_code(uint32_t key) {
    if (key == 'q' || key == 'Q') {
        sim_music_stop();
        sim_video_stop();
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
    } else if (key == '8' || key == 'p' || key == 'P') {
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

    /* Isi data awal + muat modul resmi KKA (Kemendikdasmen) dari nara-server */
    ui_home_set_status(true, true);
    ui_pairing_set_code("842 195");
    ui_setting_set_device_info("NARA-001", "0.2.0-pixel");
    ui_profile_set_stats(s_sim_level, s_sim_xp, 4);

    sim_load_kka_materials(s_sim_level);
    sim_load_kka_questions(s_sim_level);
    sim_load_kka_coding(s_sim_level);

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
        if (s_vid_info_dirty) {
            char chap[64], ttl[96], st[64];
            int idx, tot;
            pthread_mutex_lock(&s_vid_mtx);
            snprintf(chap, sizeof(chap), "%s", s_vid_chap);
            snprintf(ttl, sizeof(ttl), "%s", s_vid_title);
            snprintf(st, sizeof(st), "%s", s_vid_status);
            idx = s_vid_cur;
            tot = s_vid_total;
            s_vid_info_dirty = false;
            pthread_mutex_unlock(&s_vid_mtx);
            ui_belajar_video_set_info(chap, ttl, st, idx + 1, tot);
        }
        if (s_vid_pb_dirty) {
            bool paused;
            int pos, idx, tot;
            pthread_mutex_lock(&s_vid_mtx);
            paused = s_vid_paused;
            pos = s_vid_pos_sec;
            idx = s_vid_cur;
            tot = s_vid_total;
            s_vid_pb_dirty = false;
            pthread_mutex_unlock(&s_vid_mtx);
            ui_belajar_video_set_playback(paused, pos, idx + 1, tot);
        }
        if (s_voice_dirty) {
            char vq[128], va[240];
            pthread_mutex_lock(&s_voice_mtx);
            snprintf(vq, sizeof(vq), "%s", s_voice_q_buf);
            snprintf(va, sizeof(va), "%s", s_voice_a_buf);
            s_voice_dirty = false;
            pthread_mutex_unlock(&s_voice_mtx);
            ui_voice_set_answer(vq, va);
            ui_profile_unlock_badge(2, "Voice Pro Aktif!");
        }
        if (s_illus_dirty) {
            pthread_mutex_lock(&s_illus_mtx);
            s_illus_dirty = false;
            pthread_mutex_unlock(&s_illus_mtx);
            ui_belajar_set_illustration_rgb565(s_illus_buf, SIM_ILLUS_W, SIM_ILLUS_H);
        }
        if (s_zoom_dirty) {
            pthread_mutex_lock(&s_illus_mtx);
            s_zoom_dirty = false;
            pthread_mutex_unlock(&s_illus_mtx);
            ui_belajar_zoom_show_rgb565(s_zoom_buf, SIM_ZOOM_W, SIM_ZOOM_H);
        }
        if (s_vid_frame_dirty) {
            pthread_mutex_lock(&s_vid_mtx);
            int front = s_vid_front;
            s_vid_frame_dirty = false;
            pthread_mutex_unlock(&s_vid_mtx);
            ui_belajar_video_update_frame(s_vid_buf[front], SIM_VID_W, SIM_VID_H);
        }
        uint32_t sleep_ms = lv_timer_handler();
        if (sleep_ms < 4) sleep_ms = 4;
        if (sleep_ms > 16) sleep_ms = 16;
        usleep(sleep_ms * 1000);
    }

    return 0;
}
