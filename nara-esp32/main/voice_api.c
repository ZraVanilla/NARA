#include "voice_api.h"
#include "hardware.h"
#include "nara_config.h"
#include "nara_bootstrap.h"

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "cJSON.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define TAG "voice"
#define VOICE_PATH "/api/v1/devices/voice"
#define VISION_PATH "/api/v1/devices/vision"
#define SPEAK_PATH "/api/v1/devices/learn/speak"
#define SAMPLE_RATE 16000

static void build_api_url(char *out, size_t cap, const char *path) {
    const char *base = nara_runtime_api_url();
    size_t blen = strlen(base);
    while (blen > 0 && base[blen - 1] == '/') blen--;
    snprintf(out, cap, "%.*s%s", (int)blen, base, path);
}

static SemaphoreHandle_t playback_mutex;
static volatile int s_speaker_volume = 80; /* 0..100% */
static volatile bool s_last_had_speech = false;

bool voice_api_last_had_speech(void) {
    return s_last_had_speech;
}

void voice_api_play_chime(bool listen_start) {
    const int n = SAMPLE_RATE / 7; /* ~142 ms dual-tone chime */
    int16_t *buf = malloc((size_t)n * sizeof(int16_t));
    if (!buf) return;
    const float f1 = listen_start ? 660.0f : 740.0f;
    const float f2 = listen_start ? 880.0f : 587.0f;
    const int half = n / 2;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / (float)SAMPLE_RATE;
        float freq = (i < half) ? f1 : f2;
        float env = (i < 160) ? ((float)i / 160.0f) : ((n - i < 320) ? ((float)(n - i) / 320.0f) : 1.0f);
        buf[i] = (int16_t)(sinf(2.0f * 3.14159265f * freq * t) * 11000.0f * env);
    }
    voice_api_play_pcm(buf, (size_t)n * sizeof(int16_t));
    free(buf);
}

void voice_api_set_volume(int percent) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    s_speaker_volume = percent;
    ESP_LOGI(TAG, "Volume speaker diatur ke %d%%", percent);
}

int voice_api_get_volume(void) {
    return s_speaker_volume;
}

void voice_api_play_beep(void) {
    const int n = SAMPLE_RATE / 6; /* ~166 ms chime */
    int16_t *buf = malloc((size_t)n * sizeof(int16_t));
    if (!buf) return;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / (float)SAMPLE_RATE;
        float env = (i < 200) ? ((float)i / 200.0f) : ((n - i < 400) ? ((float)(n - i) / 400.0f) : 1.0f);
        buf[i] = (int16_t)(sinf(2.0f * 3.14159265f * 880.0f * t) * 14000.0f * env);
    }
    voice_api_play_pcm(buf, (size_t)n * sizeof(int16_t));
    free(buf);
}

bool voice_api_init(void) {
    if (playback_mutex) return true;
    playback_mutex = xSemaphoreCreateMutex();
    if (!playback_mutex) ESP_LOGE(TAG, "mutex playback gagal dibuat");
    return playback_mutex != NULL;
}

/* ---------- base64 ---------- */

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static size_t b64_encode(const uint8_t *in, size_t len, char *out) {
    size_t o = 0;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = ((uint32_t)in[i] << 16);
        if (i + 1 < len) v |= ((uint32_t)in[i + 1] << 8);
        if (i + 2 < len) v |= in[i + 2];
        out[o++] = B64[(v >> 18) & 0x3f];
        out[o++] = B64[(v >> 12) & 0x3f];
        out[o++] = (i + 1 < len) ? B64[(v >> 6) & 0x3f] : '=';
        out[o++] = (i + 2 < len) ? B64[v & 0x3f] : '=';
    }
    out[o] = '\0';
    return o;
}

static int b64_val(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static size_t b64_decode(const char *in, uint8_t *out) {
    size_t o = 0;
    uint8_t quad[4];
    int q = 0;
    for (size_t i = 0; in[i]; i++) {
        char c = in[i];
        if (c == '=' || c == '\n' || c == '\r') continue;
        int v = b64_val(c);
        if (v < 0) continue;
        quad[q++] = (uint8_t)v;
        if (q != 4) continue;
        out[o++] = (uint8_t)((quad[0] << 2) | (quad[1] >> 4));
        out[o++] = (uint8_t)(((quad[1] & 0x0f) << 4) | (quad[2] >> 2));
        out[o++] = (uint8_t)(((quad[2] & 0x03) << 6) | quad[3]);
        q = 0;
    }
    if (q >= 2) {
        out[o++] = (uint8_t)((quad[0] << 2) | (quad[1] >> 4));
        if (q >= 3) out[o++] = (uint8_t)(((quad[1] & 0x0f) << 4) | (quad[2] >> 2));
    }
    return o;
}

/* ---------- HTTP: kumpulkan seluruh respons ke buffer heap ---------- */

typedef struct {
    char *buf;
    size_t len;
    size_t cap;
    int status;
    bool done;
} http_ctx_t;

static esp_err_t http_event(esp_http_client_event_t *evt) {
    http_ctx_t *ctx = evt->user_data;
    switch (evt->event_id) {
    case HTTP_EVENT_ON_DATA:
        if (evt->data_len <= 0) break;
        if (ctx->len + evt->data_len + 1 > ctx->cap) {
            size_t new_cap = (ctx->len + evt->data_len + 1) * 2;
            char *nb = realloc(ctx->buf, new_cap);
            if (!nb) return ESP_ERR_NO_MEM;
            ctx->buf = nb;
            ctx->cap = new_cap;
        }
        memcpy(ctx->buf + ctx->len, evt->data, evt->data_len);
        ctx->len += evt->data_len;
        ctx->buf[ctx->len] = '\0';
        break;
    case HTTP_EVENT_DISCONNECTED:
        ctx->done = true;
        break;
    default:
        break;
    }
    return ESP_OK;
}

/* ---------- record & smart VAD ---------- */

static volatile bool s_record_stop_requested = false;

void voice_api_stop_record(void) {
    s_record_stop_requested = true;
    ESP_LOGI(TAG, "Permintaan penghentian rekam diterima");
}

static void *audio_alloc(size_t size) {
    void *ptr = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!ptr) {
        ptr = malloc(size);
    }
    return ptr;
}

bool voice_api_record(int seconds, uint8_t **out_wav, size_t *out_wav_len) {
    if (seconds < 1 || seconds > 12) seconds = 10; // Default 10s batas maksimum
    size_t total = (size_t)seconds * SAMPLE_RATE;
    int32_t *samples = (int32_t *)audio_alloc(total * sizeof(int32_t));
    if (!samples) return false;

    s_record_stop_requested = false;
    s_last_had_speech = false;
    size_t got = 0;

    // Parameter Smart Voice Activity Detection (VAD)
    const size_t CHUNK_SAMPLES = 800; // 50ms per jendela analisis pada 16kHz
    const int32_t ENERGY_THRESHOLD = 400; // Nilai RMS ambang batas suara aktif
    const int REQUIRED_SILENCE_FRAMES = 15; // 15 x 50ms = 750ms hening setelah bicara -> stop
    const int MIN_SPEECH_FRAMES = 8; // Minimal 400ms bicara aktif sebelum boleh auto-stop
    const int MAX_INITIAL_SILENCE_FRAMES = 60; // 3.0s hening awal tanpa suara sama sekali -> timeout

    bool speech_detected = false;
    int speech_frames = 0;
    int silence_frames = 0;

    ESP_LOGI(TAG, "Mulai merekam suara (Smart VAD aktif, maks %d detik)...", seconds);

    while (got < total && !s_record_stop_requested) {
        size_t to_read = (total - got < CHUNK_SAMPLES) ? (total - got) : CHUNK_SAMPLES;
        size_t n = 0;
        if (!nara_audio_read(samples + got, to_read, &n) || n == 0) break;

        // Hitung RMS energi suara pada chunk ini
        int64_t sum_sq = 0;
        for (size_t i = 0; i < n; i++) {
            int16_t s16 = (int16_t)(samples[got + i] >> 16);
            sum_sq += (int64_t)s16 * s16;
        }
        int32_t rms = (n > 0) ? (int32_t)sqrt(sum_sq / n) : 0;
        got += n;

        if (rms > ENERGY_THRESHOLD) {
            speech_detected = true;
            speech_frames++;
            silence_frames = 0;
        } else {
            silence_frames++;

            // Jika pengguna sudah bicara cukup lalu terdiam selama 750ms -> Auto Stop
            if (speech_detected && speech_frames >= MIN_SPEECH_FRAMES && silence_frames >= REQUIRED_SILENCE_FRAMES) {
                ESP_LOGI(TAG, "Smart VAD: Selesai berbicara terdeteksi (keheningan %d ms). Mengirim...",
                         silence_frames * 50);
                break;
            }

            // Jika 3 detik pertama tidak ada suara sama sekali -> Timeout
            if (!speech_detected && silence_frames >= MAX_INITIAL_SILENCE_FRAMES) {
                ESP_LOGI(TAG, "Smart VAD: Tidak ada suara pengguna dalam 3 detik awal.");
                break;
            }
        }
    }

    if (s_record_stop_requested) {
        ESP_LOGI(TAG, "Perekaman dihentikan lebih awal oleh pengguna.");
    }
    s_last_had_speech = speech_detected;

    if (got < SAMPLE_RATE / 4) { // Terlalu singkat / mic mati
        ESP_LOGW(TAG, "Record gagal: hanya %u sampel, butuh >= %u (cek INMP441/L-R)",
                 (unsigned)got, (unsigned)(SAMPLE_RATE / 4));
        free(samples);
        return false;
    }

    // Konversi 32-bit slot (24-bit terisi) -> 16-bit PCM WAV
    size_t pcm_bytes = got * 2;
    size_t wav_len = 44 + pcm_bytes;
    uint8_t *wav = (uint8_t *)audio_alloc(wav_len);
    if (!wav) { free(samples); return false; }

    // WAV header RIFF
    memcpy(wav, "RIFF", 4);
    uint32_t v;
    v = (uint32_t)(wav_len - 8);
    memcpy(wav + 4, &v, 4);
    memcpy(wav + 8, "WAVE", 4);
    memcpy(wav + 12, "fmt ", 4);
    v = 16; memcpy(wav + 16, &v, 4);
    uint16_t w;
    w = 1; memcpy(wav + 20, &w, 2);            // PCM
    w = 1; memcpy(wav + 22, &w, 2);            // mono
    v = SAMPLE_RATE; memcpy(wav + 24, &v, 4);
    v = (uint32_t)SAMPLE_RATE * 2; memcpy(wav + 28, &v, 4);  // byte rate
    w = 2; memcpy(wav + 32, &w, 2);            // block align
    w = 16; memcpy(wav + 34, &w, 2);           // bits per sample
    memcpy(wav + 36, "data", 4);
    v = (uint32_t)pcm_bytes; memcpy(wav + 40, &v, 4);

    int16_t *out16 = (int16_t *)(wav + 44);
    for (size_t i = 0; i < got; i++) out16[i] = (int16_t)(samples[i] >> 16);

    free(samples);
    *out_wav = wav;
    *out_wav_len = wav_len;
    ESP_LOGI(TAG, "Audio siap: %u ms (VAD adaptif) -> %d bytes WAV",
             (unsigned)(got * 1000 / SAMPLE_RATE), (int)wav_len);
    return true;
}

/* ---------- ask ---------- */

static bool ask_common(const uint8_t *wav, size_t wav_len, const char *image_b64,
                       const char *vision_mode,
                       const char *url, char **out_text, char **out_reply,
                       int16_t **out_pcm, size_t *out_pcm_len) {
    if (!wav || wav_len == 0 || !url || !out_text || !out_reply || !out_pcm || !out_pcm_len)
        return false;
    *out_text = NULL;
    *out_reply = NULL;
    *out_pcm = NULL;
    *out_pcm_len = 0;

    size_t b64_len = ((wav_len + 2) / 3) * 4 + 1;
    char *b64 = malloc(b64_len);
    if (!b64) return false;
    b64_encode(wav, wav_len, b64);

    cJSON *root = cJSON_CreateObject();
    if (!root) {
        free(b64);
        return false;
    }
    cJSON_AddStringToObject(root, "device_id", NARA_DEVICE_ID);
    cJSON_AddStringToObject(root, "audio", b64);
    if (image_b64) cJSON_AddStringToObject(root, "image", image_b64);
    if (vision_mode && vision_mode[0]) cJSON_AddStringToObject(root, "vision_mode", vision_mode);
    cJSON_AddStringToObject(root, "subject", "informatika");
    char *json = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    free(b64);
    if (!json) return false;

    http_ctx_t ctx = {0};
    ctx.status = 0;
    ctx.cap = 4096;
    ctx.buf = malloc(ctx.cap);
    if (!ctx.buf) { cJSON_free(json); return false; }
    ctx.buf[0] = '\0';

    esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .event_handler = http_event,
        .user_data = &ctx,
        .timeout_ms = 60000,
        .buffer_size = 4096,
        .buffer_size_tx = 8192,
        .skip_cert_common_name_check = false,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) { free(ctx.buf); cJSON_free(json); return false; }

    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "X-NARA-Device-Token", nara_runtime_device_token());
    esp_http_client_set_post_field(client, json, (int)strlen(json));
    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    cJSON_free(json);

    if (err != ESP_OK || status < 200 || status >= 300) {
        ESP_LOGE(TAG, "HTTP %d err=%d, body mulai: %.200s", status, err, ctx.buf ? ctx.buf : "");
        free(ctx.buf);
        return false;
    }

    cJSON *resp = cJSON_Parse(ctx.buf);
    const cJSON *text = resp ? cJSON_GetObjectItem(resp, "text") : NULL;
    const cJSON *reply = resp ? cJSON_GetObjectItem(resp, "reply") : NULL;
    const cJSON *audio = resp ? cJSON_GetObjectItem(resp, "audio") : NULL;
    if (!reply || !cJSON_IsString(reply)) {
        if (resp) cJSON_Delete(resp);
        free(ctx.buf);
        return false;
    }

    *out_text = strdup(cJSON_IsString(text) ? text->valuestring : "-");
    *out_reply = strdup(reply->valuestring);
    if (!*out_text || !*out_reply) {
        free(*out_text);
        free(*out_reply);
        *out_text = NULL;
        *out_reply = NULL;
        cJSON_Delete(resp);
        free(ctx.buf);
        return false;
    }

    if (audio && cJSON_IsString(audio) && audio->valuestring[0]) {
        size_t ab64 = strlen(audio->valuestring);
        size_t pcm_cap = (ab64 / 4 + 1) * 3;
        uint8_t *raw = malloc(pcm_cap);
        size_t raw_len = 0;
        if (raw) raw_len = b64_decode(audio->valuestring, raw);
        // Potong header WAV -> PCM mentah 16-bit, salin ke buffer own-nya sendiri
        // agar caller cukup free(*out_pcm).
        if (raw && raw_len > 44 && memcmp(raw, "RIFF", 4) == 0) {
            size_t pcm_bytes = (raw_len - 44) & ~(size_t)1;
            int16_t *pcm = malloc(pcm_bytes ? pcm_bytes : 2);
            if (pcm) {
                memcpy(pcm, raw + 44, pcm_bytes);
                *out_pcm = pcm;
                *out_pcm_len = pcm_bytes;
            } else {
                *out_pcm = NULL;
                *out_pcm_len = 0;
            }
        } else {
            *out_pcm = NULL;
            *out_pcm_len = 0;
            if (raw_len > 0) ESP_LOGW(TAG, "audio response bukan WAV (len=%d)", (int)raw_len);
        }
        free(raw);
    } else {
        *out_pcm = NULL;
        *out_pcm_len = 0;
    }

    if (resp) cJSON_Delete(resp);
    free(ctx.buf);
    return true;
}

bool voice_api_ask(const uint8_t *wav, size_t wav_len,
                   char **out_text, char **out_reply,
                   int16_t **out_pcm, size_t *out_pcm_len) {
    char url[256];
    build_api_url(url, sizeof(url), VOICE_PATH);
    return ask_common(wav, wav_len, NULL, NULL, url,
                      out_text, out_reply, out_pcm, out_pcm_len);
}

bool voice_api_ask_vision(const uint8_t *wav, size_t wav_len, const char *image_b64,
                          char **out_text, char **out_reply,
                          int16_t **out_pcm, size_t *out_pcm_len) {
    char url[256];
    build_api_url(url, sizeof(url), VISION_PATH);
    return ask_common(wav, wav_len, image_b64, "general", url,
                      out_text, out_reply, out_pcm, out_pcm_len);
}

bool voice_api_ask_vision_mode(const uint8_t *wav, size_t wav_len, const char *image_b64,
                               const char *vision_mode,
                               char **out_text, char **out_reply,
                               int16_t **out_pcm, size_t *out_pcm_len) {
    char url[256];
    build_api_url(url, sizeof(url), VISION_PATH);
    return ask_common(wav, wav_len, image_b64, vision_mode, url,
                      out_text, out_reply, out_pcm, out_pcm_len);
}

/* Teman belajar: kirim teks ke server, dapatkan audio, lalu mainkan. */
bool voice_api_speak(const char *text) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "device_id", NARA_DEVICE_ID);
    cJSON_AddStringToObject(root, "text", text);
    char *json = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!json) return false;

    http_ctx_t ctx = {0};
    ctx.cap = 4096;
    ctx.buf = malloc(ctx.cap);
    if (!ctx.buf) { cJSON_free(json); return false; }
    ctx.buf[0] = '\0';

    char speak_url[256];
    build_api_url(speak_url, sizeof(speak_url), SPEAK_PATH);

    esp_http_client_config_t cfg = {
        .url = speak_url,
        .method = HTTP_METHOD_POST,
        .event_handler = http_event,
        .user_data = &ctx,
        .timeout_ms = 60000,
        .buffer_size = 4096,
        .buffer_size_tx = 4096,
        .skip_cert_common_name_check = false,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) { free(ctx.buf); cJSON_free(json); return false; }

    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "X-NARA-Device-Token", nara_runtime_device_token());
    esp_http_client_set_post_field(client, json, (int)strlen(json));
    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    cJSON_free(json);

    bool ok = false;
    if (err == ESP_OK && status >= 200 && status < 300 && ctx.len > 0) {
        cJSON *resp = cJSON_Parse(ctx.buf);
        const cJSON *audio = resp ? cJSON_GetObjectItem(resp, "audio") : NULL;
        if (audio && cJSON_IsString(audio) && audio->valuestring[0]) {
            size_t ab64 = strlen(audio->valuestring);
            size_t pcm_cap = (ab64 / 4 + 1) * 3;
            uint8_t *raw = malloc(pcm_cap);
            if (raw) {
                size_t raw_len = b64_decode(audio->valuestring, raw);
                if (raw_len > 44 && memcmp(raw, "RIFF", 4) == 0) {
                    size_t pcm_bytes = (raw_len - 44) & ~(size_t)1;
                    voice_api_play_pcm((const int16_t *)(raw + 44), pcm_bytes);
                    ok = true;
                }
                free(raw);
            }
        }
        if (resp) cJSON_Delete(resp);
    } else {
        ESP_LOGE(TAG, "speak HTTP %d err=%d", status, err);
    }

    free(ctx.buf);
    return ok;
}

/* Playback: mainkan buffer PCM mentah (16 kHz mono 16-bit) via MAX98357 dengan gain volume. */
void voice_api_play_pcm(const int16_t *pcm, size_t pcm_len) {
    if (!playback_mutex || !pcm || pcm_len == 0) return;
    if (xSemaphoreTake(playback_mutex, portMAX_DELAY) != pdTRUE) return;
    int vol = s_speaker_volume;
    int16_t scaled[512];
    const int16_t *p = pcm;
    size_t remain = pcm_len / sizeof(int16_t);
    while (remain > 0) {
        size_t written = 0;
        size_t chunk = remain < 512 ? remain : 512;
        const int16_t *src = p;
        if (vol != 100) {
            for (size_t i = 0; i < chunk; ++i) {
                scaled[i] = (int16_t)(((int32_t)p[i] * vol) / 100);
            }
            src = scaled;
        }
        if (!nara_audio_write(src, chunk, &written) || written == 0) break;
        p += written;
        remain -= written;
    }
    xSemaphoreGive(playback_mutex);
}

/* HTTP + WAV/PCM: download WAV (16 kHz mono 16-bit) dari URL lalu stream
 * langsung ke I2S DMA (MAX98357) — tanpa decoder MP3/Opus. Blocking sampai
 * selesai playback. Digunakan untuk feedback suara jawaban salah. */
bool voice_api_speak_url(const char *url) {
    if (!url || !url[0]) return false;

    http_ctx_t ctx = {0};
    ctx.cap = 4096;
    ctx.buf = malloc(ctx.cap);
    if (!ctx.buf) return false;
    ctx.buf[0] = '\0';

    esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .event_handler = http_event,
        .user_data = &ctx,
        .timeout_ms = 30000,
        .buffer_size = 4096,
        .buffer_size_tx = 1024,
        .skip_cert_common_name_check = false,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) { free(ctx.buf); return false; }
    esp_http_client_set_header(client, "X-NARA-Device-Token", nara_runtime_device_token());

    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    bool ok = false;
    if (err == ESP_OK && status >= 200 && status < 300 && ctx.len > 44 &&
        memcmp(ctx.buf, "RIFF", 4) == 0) {
        // Cari chunk "data" (aman walau ada chunk lain seperti LIST/JUNK)
        size_t off = 12;
        size_t data_len = 0;
        while (off + 8 <= ctx.len) {
            uint32_t csz = 0;
            memcpy(&csz, ctx.buf + off + 4, 4);
            if (memcmp(ctx.buf + off, "data", 4) == 0) {
                off += 8;
                data_len = (off + csz <= ctx.len) ? csz : (ctx.len - off);
                break;
            }
            off += 8 + csz + (csz & 1);  // chunk padding
        }
        if (data_len > 0 && off + data_len <= ctx.len) {
            voice_api_play_pcm((const int16_t *)(ctx.buf + off), data_len);
            ESP_LOGI(TAG, "WAV dimainkan: %d bytes dari %s", (int)data_len, url);
            ok = true;
        } else {
            ESP_LOGW(TAG, "WAV tanpa chunk data (len=%d)", (int)ctx.len);
        }
    } else {
        ESP_LOGE(TAG, "WAV download gagal: HTTP %d err=%d len=%d", status, err, (int)ctx.len);
    }

    free(ctx.buf);
    return ok;
}
