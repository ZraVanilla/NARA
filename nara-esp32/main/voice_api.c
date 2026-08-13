#include "voice_api.h"
#include "hardware.h"
#include "nara_config.h"

#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "cJSON.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "voice"
#define VOICE_URL NARA_API_URL "/api/v1/devices/voice"
#define SPEAK_URL NARA_API_URL "/api/v1/devices/learn/speak"
#define SAMPLE_RATE 16000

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
            ctx->cap = (ctx->len + evt->data_len + 1) * 2;
            char *nb = realloc(ctx->buf, ctx->cap);
            if (!nb) return ESP_ERR_NO_MEM;
            ctx->buf = nb;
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

/* ---------- record ---------- */

bool voice_api_record(int seconds, uint8_t **out_wav, size_t *out_wav_len) {
    if (seconds < 1 || seconds > 10) seconds = 3;
    size_t total = (size_t)seconds * SAMPLE_RATE;
    int32_t *samples = malloc(total * sizeof(int32_t));
    if (!samples) return false;

    size_t got = 0;
    while (got < total) {
        size_t n = 0;
        if (!nara_audio_read(samples + got, total - got, &n) || n == 0) break;
        got += n;
    }
    if (got < SAMPLE_RATE / 4) {  // terlalu singkat / mic mati
        free(samples);
        return false;
    }

    // Konversi 32-bit slot (24-bit terisi) -> 16-bit PCM.
    size_t pcm_bytes = got * 2;
    size_t wav_len = 44 + pcm_bytes;
    uint8_t *wav = malloc(wav_len);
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
    ESP_LOGI(TAG, "recorded %u ms -> %d bytes WAV", (unsigned)(got * 1000 / SAMPLE_RATE), (int)wav_len);
    return true;
}

/* ---------- ask ---------- */

bool voice_api_ask(const uint8_t *wav, size_t wav_len,
                   char **out_reply, int16_t **out_pcm, size_t *out_pcm_len) {
    size_t b64_len = ((wav_len + 2) / 3) * 4 + 1;
    char *b64 = malloc(b64_len);
    if (!b64) return false;
    b64_encode(wav, wav_len, b64);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "device_id", NARA_DEVICE_ID);
    cJSON_AddStringToObject(root, "audio", b64);
    cJSON_AddStringToObject(root, "education_level", "SD");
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
        .url = VOICE_URL,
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
    const cJSON *reply = resp ? cJSON_GetObjectItem(resp, "reply") : NULL;
    const cJSON *audio = resp ? cJSON_GetObjectItem(resp, "audio") : NULL;
    if (!reply || !cJSON_IsString(reply)) {
        if (resp) cJSON_Delete(resp);
        free(ctx.buf);
        return false;
    }

    *out_reply = strdup(reply->valuestring);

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

    esp_http_client_config_t cfg = {
        .url = SPEAK_URL,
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

/* Playback: mainkan buffer PCM mentah (16 kHz mono 16-bit) via MAX98357. */
void voice_api_play_pcm(const int16_t *pcm, size_t pcm_len) {
    const int16_t *p = pcm;
    size_t remain = pcm_len / sizeof(int16_t);
    while (remain > 0) {
        size_t written = 0;
        size_t chunk = remain < 1024 ? remain : 1024;
        if (!nara_audio_write(p, chunk, &written) || written == 0) break;
        p += written;
        remain -= written;
    }
}