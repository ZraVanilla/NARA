#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "nara_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "mqtt_client.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "cJSON.h"
#include "hardware.h"
#include "face_display.h"
#include "voice_api.h"
#include "learn.h"

static const char *TAG = "nara";
static esp_mqtt_client_handle_t mqtt;
static volatile bool wifi_ready = false;
static volatile bool provisioning = false;
static bool has_saved_wifi = false;
static bool mqtt_started = false;
static esp_timer_handle_t wifi_reconnect_timer = NULL;
static int mode = 0;

static void start_normal_mode(void);
static void wifi_provisioning_retry_task(void *arg);
static void exit_provisioning_task(void *arg);
static void start_mqtt(void);

static const char *mode_name(void) {
    static const char *names[] = {"voice_with_ai", "learning", "practice", "coding_lab"};
    return names[mode];
}

static int current_mode(void) { return mode; }

static void load_wifi_config(char *ssid, size_t ssid_len, char *password, size_t password_len) {
    ssid[0] = password[0] = '\0';
    nvs_handle_t nvs;
    if (nvs_open("nara", NVS_READONLY, &nvs) != ESP_OK) return;
    nvs_get_str(nvs, "wifi_ssid", ssid, &ssid_len);
    nvs_get_str(nvs, "wifi_pass", password, &password_len);
    nvs_close(nvs);
}

static void save_wifi_config(const char *ssid, const char *password) {
    nvs_handle_t nvs;
    ESP_ERROR_CHECK(nvs_open("nara", NVS_READWRITE, &nvs));
    ESP_ERROR_CHECK(nvs_set_str(nvs, "wifi_ssid", ssid));
    ESP_ERROR_CHECK(nvs_set_str(nvs, "wifi_pass", password));
    ESP_ERROR_CHECK(nvs_commit(nvs));
    nvs_close(nvs);
}

static void url_decode(char *text) {
    char *read = text;
    char *write = text;
    while (*read) {
        if (*read == '+') { *write++ = ' '; read++; continue; }
        if (*read == '%' && read[1] && read[2]) {
            char hex[3] = {read[1], read[2], '\0'};
            *write++ = (char)strtol(hex, NULL, 16);
            read += 3;
            continue;
        }
        *write++ = *read++;
    }
    *write = '\0';
}

static bool form_value(const char *body, const char *name, char *out, size_t out_len) {
    char key[32];
    snprintf(key, sizeof(key), "%s=", name);
    const char *start = strstr(body, key);
    if (!start) return false;
    start += strlen(key);
    const char *end = strchr(start, '&');
    size_t length = end ? (size_t)(end - start) : strlen(start);
    if (length >= out_len) length = out_len - 1;
    memcpy(out, start, length);
    out[length] = '\0';
    url_decode(out);
    return true;
}

static esp_err_t send_html(httpd_req_t *req, const char *html) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, html, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t page_handler(httpd_req_t *req) {
    static const char page[] =
        "<!doctype html><html lang='id'><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>NARA - Konfigurasi Wi-Fi</title><style>"
        "*{box-sizing:border-box;margin:0;padding:0}"
        "body{font-family:'Plus Jakarta Sans','Segoe UI',system-ui,sans-serif;background:#4D7CFE;color:#111;"
        "min-height:100vh;display:flex;align-items:center;justify-content:center;padding:16px}"
        ".card{background:#fff;border:2px solid #111;border-radius:16px;box-shadow:6px 6px 0 #111;width:100%;max-width:420px;padding:24px}"
        ".logo{display:flex;align-items:center;gap:10px;margin-bottom:4px}"
        ".logo-dot{width:14px;height:14px;background:#FF6B9D;border-radius:50%;border:2px solid #111}"
        ".logo-name{font-size:22px;font-weight:800;letter-spacing:.5px}"
        "h1{font-size:20px;margin:12px 0 4px}"
        "p.sub{color:#666;font-size:14px;margin-bottom:16px}"
        "label{display:block;font-size:13px;font-weight:700;margin:12px 0 4px}"
        "select,input{width:100%;padding:12px;border:2px solid #111;border-radius:10px;font-size:14px;font-family:inherit;background:#fff;color:#111}"
        "select:focus,input:focus{outline:none;box-shadow:3px 3px 0 #FF6B9D}"
        "button{width:100%;margin-top:16px;padding:13px;border:2px solid #111;border-radius:10px;background:#4D7CFE;color:#fff;font-size:15px;font-weight:800;font-family:inherit;cursor:pointer;box-shadow:4px 4px 0 #111;transition:all .15s}"
        "button:hover{transform:translate(-1px,-1px);box-shadow:5px 5px 0 #111}"
        "button:active{transform:translate(2px,2px);box-shadow:1px 1px 0 #111}"
        ".hint{font-size:12px;color:#666;margin-top:16px;text-align:center}"
        "</style></head><body>"
        "<div class='card'>"
        "<div class='logo'><span class='logo-dot'></span><span class='logo-name'>NARA</span></div>"
        "<h1>Konfigurasi Wi-Fi</h1>"
        "<p class='sub'>Pilih jaringan di sekitar perangkat agar NARA bisa terhubung.</p>"
        "<form method='post' action='/save' id='form'>"
        "<label for='networks'>Jaringan Wi-Fi</label>"
        "<select id='networks' name='ssid' required></select>"
        "<label for='password'>Password</label>"
        "<input id='password' name='password' type='password' placeholder='Password Wi-Fi' autocomplete='off'>"
        "<button type='submit' id='submit'>Simpan &amp; Hubungkan</button>"
        "</form>"
        "<p class='hint'>Setelah disimpan, NARA akan restart dan mencoba terhubung.</p>"
        "</div>"
        "<script>"
        "function addOpt(s,t,v){var o=document.createElement('option');if(v!==undefined)o.value=v;o.textContent=t;s.appendChild(o)}"
        "async function load(){" 
        "var s=document.getElementById('networks');while(s.options.length>0)s.remove(0);"
        "try{var r=await fetch('/scan');var a=await r.json();"
        "a.filter(function(n){return n.ssid}).sort(function(x,y){return y.rssi-x.rssi}).forEach(function(n){addOpt(s,n.ssid+' ('+n.rssi+' dBm)',n.ssid)});"
        "if(s.options.length===0)addOpt(s,'Tidak ada jaringan ditemukan');}"
        "catch(e){addOpt(s,'Gagal memindai, coba lagi')}"
        "}"
        "load();setInterval(load,15000);"
        "document.getElementById('form').addEventListener('submit',function(){"
        "document.getElementById('submit').disabled=true;document.getElementById('submit').textContent='Menyimpan...';});"
        "</script></body></html>";
    return send_html(req, page);
}

static esp_err_t scan_handler(httpd_req_t *req) {
    uint16_t count = 0;
    wifi_scan_config_t scan = {.show_hidden = false};
    esp_err_t err = esp_wifi_scan_start(&scan, true);
    if (err == ESP_OK) esp_wifi_scan_get_ap_num(&count);
    wifi_ap_record_t *records = count ? calloc(count, sizeof(wifi_ap_record_t)) : NULL;
    if (records) esp_wifi_scan_get_ap_records(&count, records);
    cJSON *root = cJSON_CreateArray();
    for (uint16_t i = 0; i < count; i++) {
        if (records[i].ssid[0] == '\0') continue;
        cJSON *item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "ssid", (char *)records[i].ssid);
        cJSON_AddNumberToObject(item, "rssi", records[i].rssi);
        cJSON_AddItemToArray(root, item);
    }
    free(records);
    char *json = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    esp_err_t result = httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
    cJSON_free(json); cJSON_Delete(root);
    return result;
}

static esp_err_t save_handler(httpd_req_t *req) {
    char body[512] = {0};
    int received = httpd_req_recv(req, body, sizeof(body) - 1);
    char ssid[33] = {0};
    char password[65] = {0};
    if (received <= 0 || !form_value(body, "ssid", ssid, sizeof(ssid)) || ssid[0] == '\0') {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "SSID tidak valid");
        return ESP_FAIL;
    }
    form_value(body, "password", password, sizeof(password));
    save_wifi_config(ssid, password);
    char success[2048];
    snprintf(success, sizeof(success),
        "<!doctype html><html lang='id'><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>NARA - Tersimpan</title><style>"
        "*{box-sizing:border-box;margin:0;padding:0}"
        "body{font-family:'Plus Jakarta Sans','Segoe UI',system-ui,sans-serif;background:#FF6B9D;color:#111;"
        "min-height:100vh;display:flex;align-items:center;justify-content:center;padding:16px}"
        ".card{background:#fff;border:2px solid #111;border-radius:16px;box-shadow:6px 6px 0 #111;width:100%%;max-width:420px;padding:24px;text-align:center}"
        ".logo{display:flex;align-items:center;justify-content:center;gap:10px;margin-bottom:12px}"
        ".logo-dot{width:14px;height:14px;background:#4D7CFE;border-radius:50%%;border:2px solid #111}"
        ".logo-name{font-size:22px;font-weight:800;letter-spacing:.5px}"
        "h1{font-size:20px;margin:8px 0 8px}"
        "p{color:#444;font-size:14px;line-height:1.5}"
        "b{color:#111}"
        ".spinner{width:40px;height:40px;border:4px solid #eee;border-top-color:#4D7CFE;border-radius:50%%;margin:16px auto 8px;animation:spin 1s linear infinite}"
        "@keyframes spin{to{transform:rotate(360deg)}}"
        "</style></head><body>"
        "<div class='card'>"
        "<div class='logo'><span class='logo-dot'></span><span class='logo-name'>NARA</span></div>"
        "<h1>Wi-Fi Tersimpan</h1>"
        "<p>NARA akan restart dan mencoba terhubung ke <b>%s</b>.</p>"
        "<div class='spinner'></div>"
        "<p>Koneksikan kembali perangkat Anda ke hotspot sebelumnya.</p>"
        "</div></body></html>", ssid);
    send_html(req, success);
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
    return ESP_OK;
}

static httpd_handle_t provisioning_server = NULL;

static httpd_handle_t start_provisioning_server(void) {
    if (provisioning_server) return provisioning_server;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) != ESP_OK) return NULL;
    httpd_uri_t page = {.uri = "/", .method = HTTP_GET, .handler = page_handler};
    httpd_uri_t scan = {.uri = "/scan", .method = HTTP_GET, .handler = scan_handler};
    httpd_uri_t save = {.uri = "/save", .method = HTTP_POST, .handler = save_handler};
    httpd_register_uri_handler(server, &page);
    httpd_register_uri_handler(server, &scan);
    httpd_register_uri_handler(server, &save);
    provisioning_server = server;
    return server;
}

static void start_access_point(void) {
    provisioning = true;
    wifi_config_t ap = {0};
    strlcpy((char *)ap.ap.ssid, "NARA-WIFI", sizeof(ap.ap.ssid));
    ap.ap.ssid_len = strlen("NARA-WIFI");
    ap.ap.channel = 1; ap.ap.max_connection = 4; ap.ap.authmode = WIFI_AUTH_OPEN;
    // APSTA keeps the provisioning hotspot alive while scanning nearby Wi-Fi.
    esp_wifi_set_mode(WIFI_MODE_APSTA);
    esp_wifi_set_config(WIFI_IF_AP, &ap);
    esp_wifi_start();
    start_provisioning_server();
    nara_display_status("NARA WIFI", "NARA-WIFI", "192.168.4.1");
    ESP_LOGI(TAG, "Provisioning aktif: konek ke NARA-WIFI lalu buka http://192.168.4.1");
    // Keep retrying the saved WiFi so a temporarily-off hotspot reconnects automatically.
    if (has_saved_wifi) {
        xTaskCreate(wifi_provisioning_retry_task, "wifi_retry", 3072, NULL, 4, NULL);
    }
}

static void wifi_provisioning_retry_task(void *arg) {
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        if (!provisioning) break;
        if (!wifi_ready) {
            ESP_LOGI(TAG, "Provisioning mode: retry saved WiFi...");
            esp_wifi_connect();
        }
    }
    vTaskDelete(NULL);
}

static void exit_provisioning_task(void *arg) {
    vTaskDelay(pdMS_TO_TICKS(100));
    esp_wifi_set_mode(WIFI_MODE_STA);
    start_normal_mode();
    vTaskDelete(NULL);
}

static void wifi_reconnect_cb(void *arg) {
    if (!wifi_ready && !provisioning) {
        ESP_LOGI(TAG, "Backoff reconnect...");
        esp_wifi_connect();
    }
}

static void on_wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
    if (id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_ready = false;
        wifi_event_sta_disconnected_t *e = (wifi_event_sta_disconnected_t *)data;
        ESP_LOGW(TAG, "Wi-Fi disconnect reason=%d, reconnect...", e ? e->reason : -1);
        if (!provisioning) esp_timer_start_once(wifi_reconnect_timer, 3000 * 1000ULL);
    }
    else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        wifi_ready = true;
        ESP_LOGI(TAG, "Wi-Fi terhubung");
        if (provisioning) {
            ESP_LOGI(TAG, "Saved WiFi connect berhasil, keluar dari mode provisioning");
            if (provisioning_server) { httpd_stop(provisioning_server); provisioning_server = NULL; }
            provisioning = false;
            xTaskCreate(exit_provisioning_task, "exit_prov", 3072, NULL, 5, NULL);
            return;
        }
        nara_display_status("NARA", "WIFI OK", "CONNECTING");
    }
}

static bool start_station(const char *ssid, const char *password) {
    wifi_config_t config = {0};
    strlcpy((char *)config.sta.ssid, ssid, sizeof(config.sta.ssid));
    strlcpy((char *)config.sta.password, password, sizeof(config.sta.password));
    ESP_LOGI(TAG, "Mencoba konek ke SSID: '%s' (pass len=%d)", ssid, (int)strlen(password));
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &config);
    esp_wifi_start();
    for (int i = 0; i < 60 && !wifi_ready; i++) vTaskDelay(pdMS_TO_TICKS(500));
    ESP_LOGW(TAG, "start_station selesai, wifi_ready=%d", wifi_ready);
    return wifi_ready;
}

static void publish_status(const char *status) {
    if (!mqtt) return;
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "status", status);
    cJSON_AddStringToObject(root, "firmware", NARA_FIRMWARE_VERSION);
    cJSON_AddStringToObject(root, "mode", mode_name());
    char *json = cJSON_PrintUnformatted(root); char topic[128];
    snprintf(topic, sizeof(topic), "nara/device/%s/status", NARA_DEVICE_ID);
    esp_mqtt_client_publish(mqtt, topic, json, 0, 1, true);
    cJSON_free(json); cJSON_Delete(root);
}

static void speak_flow_task(void *arg) {
    char *text = (char *)arg;
    nara_face_hide();
    nara_display_status("NARA", "MEMBACA...", "");
    ESP_LOGI(TAG, "speak: %.*s", 120, text);
    voice_api_speak(text);
    nara_face_show(mode_name());
    free(text);
    vTaskDelete(NULL);
}

static void on_mqtt_event(void *args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    if (event_id == MQTT_EVENT_CONNECTED) {
        char topic[128]; snprintf(topic, sizeof(topic), "nara/device/%s/command", NARA_DEVICE_ID);
        esp_mqtt_client_subscribe(mqtt, topic, 1); publish_status("online");
        nara_face_request_mode(mode);
        nara_face_show(mode_name());
        ESP_LOGI(TAG, "MQTT terhubung ke broker");
    } else if (event_id == MQTT_EVENT_DISCONNECTED || event_id == MQTT_EVENT_ERROR) {
        nara_face_hide();
        nara_display_status("NARA", "MQTT OFFLINE", "RECONNECT");
        ESP_LOGW(TAG, "MQTT terputus, akan coba lagi");
    } else if (event_id == MQTT_EVENT_DATA) {
        char *payload = calloc(1, event->data_len + 1); if (!payload) return;
        memcpy(payload, event->data, event->data_len); cJSON *root = cJSON_Parse(payload);
        const cJSON *command = root ? cJSON_GetObjectItem(root, "command") : NULL;
        if (cJSON_IsString(command) && strcmp(command->valuestring, "set_mode") == 0) {
            const cJSON *p = cJSON_GetObjectItem(root, "payload"); const cJSON *m = p ? cJSON_GetObjectItem(p, "mode") : NULL;
            if (cJSON_IsNumber(m) && m->valueint >= 0 && m->valueint < 4) mode = m->valueint;
            else if (cJSON_IsString(m)) {
                const char *names[] = {"voice_with_ai", "learning", "practice", "coding_lab"};
                for (int i = 0; i < 4; i++) if (strcmp(m->valuestring, names[i]) == 0) mode = i;
            }
            publish_status("online");
            nara_display_status("NARA", "ONLINE", mode_name());
            nara_face_request_mode(mode);
            nara_face_show(mode_name());
            nara_learn_enter_mode(mode);
            ESP_LOGI(TAG, "Mode: %s", mode_name());
        } else if (cJSON_IsString(command) && strcmp(command->valuestring, "speak") == 0) {
            // Teman belajar: server mengirim teks pembahasan untuk dibacakan.
            const cJSON *p = cJSON_GetObjectItem(root, "payload");
            const cJSON *t = p ? cJSON_GetObjectItem(p, "text") : NULL;
            if (t && cJSON_IsString(t) && t->valuestring[0] && wifi_ready && !provisioning) {
                char *text = strdup(t->valuestring);
                if (text) xTaskCreate(speak_flow_task, "speak", 8192, text, 5, NULL);
            }
        } else if (cJSON_IsString(command) && strcmp(command->valuestring, "pair") == 0) {
            // Pairing: server mengirim kode untuk ditampilkan di layar.
            const cJSON *p = cJSON_GetObjectItem(root, "payload");
            const cJSON *c = p ? cJSON_GetObjectItem(p, "code") : NULL;
            if (cJSON_IsString(c) && c->valuestring[0]) {
                nara_display_status("PAIRING", c->valuestring, "MASUKKAN DI APP");
                ESP_LOGI(TAG, "Pairing code: %s", c->valuestring);
            }
        }
        cJSON_Delete(root); free(payload);
    }
}

static void enter_mode(int new_mode) {
    mode = new_mode;
    publish_status("online");
    nara_display_status("NARA", "ONLINE", mode_name());
    nara_face_request_mode(mode);
    nara_face_show(mode_name());
    nara_learn_enter_mode(mode);
    ESP_LOGI(TAG, "Mode: %s", mode_name());
}

static void voice_flow_task(void *arg) {
    nara_face_hide();
    nara_display_status("NARA", "MENDENGAR...", "BICARALAH");
    uint8_t *wav = NULL; size_t wav_len = 0;
    if (!voice_api_record(4, &wav, &wav_len)) {
        nara_display_status("NARA", "TIDAK TERDENGAR", "COBA LAGI");
        vTaskDelay(pdMS_TO_TICKS(1500));
        nara_face_show(mode_name());
        vTaskDelete(NULL);
        return;
    }
    nara_display_status("NARA", "MEMIKIRKAN...", "");
    char *reply = NULL; int16_t *pcm = NULL; size_t pcm_len = 0;
    bool ok = voice_api_ask(wav, wav_len, &reply, &pcm, &pcm_len);
    free(wav);
    if (!ok) {
        nara_display_status("NARA", "GAGAL KONEKSI", "COBA LAGI");
        vTaskDelay(pdMS_TO_TICKS(1500));
        nara_face_show(mode_name());
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG, "AI: %s", reply);
    nara_display_status("NARA", "MENJAWAB...", "");
    if (pcm && pcm_len) voice_api_play_pcm(pcm, pcm_len);
    free(pcm); free(reply);
    nara_face_show(mode_name());
    vTaskDelete(NULL);
}

static void buttons_task(void *arg) {
    int pins[] = {NARA_BUTTON_MODE, NARA_BUTTON_ACTION, NARA_BUTTON_BACK};
    for (;;) { for (int i = 0; i < 3; i++) if (gpio_get_level(pins[i]) == 0) {
        uint32_t t0 = xTaskGetTickCount();
        while (gpio_get_level(pins[i]) == 0) vTaskDelay(pdMS_TO_TICKS(10));
        uint32_t held = (xTaskGetTickCount() - t0) * portTICK_PERIOD_MS;
        if (held < 40) continue;
        bool long_press = held > 800;
        if (i == 0) {
            // MODE: short = ganti mode, long = keluar dari mode belajar/latihan ke voice
            if (long_press) { enter_mode(0); }
            else enter_mode((mode + 1) % 4);
        } else if (i == 1 && mode == 0 && wifi_ready && !provisioning) {
            ESP_LOGI(TAG, "Voice round-trip mulai");
            xTaskCreate(voice_flow_task, "voice", 8192, NULL, 5, NULL);
        } else {
            // belajar/latihan: ACTION/BACK
            if (!nara_learn_button(i == 1 ? 1 : 2, long_press)) {
                ESP_LOGW(TAG, "tombol %d di mode %d tidak ditangani", i, mode);
            }
        }
    } vTaskDelay(pdMS_TO_TICKS(20)); }
}

static void heartbeat_task(void *arg) {
    for (;;) { if (wifi_ready && !provisioning) publish_status("online"); vTaskDelay(pdMS_TO_TICKS(30000)); }
}

static void start_normal_mode(void) {
    if (mqtt_started) return;
    mqtt_started = true;
    start_mqtt();
    xTaskCreate(buttons_task, "buttons", 3072, NULL, 5, NULL);
    xTaskCreate(heartbeat_task, "heartbeat", 2048, NULL, 4, NULL);
    nara_display_status("NARA", "ONLINE", mode_name());
    ESP_LOGI(TAG, "Normal mode aktif");
}

static void start_mqtt(void) {
    esp_mqtt_client_config_t config = {.broker.address.uri = NARA_MQTT_URI,
        .credentials.username = NARA_MQTT_USERNAME, .credentials.authentication.password = NARA_MQTT_PASSWORD,
        .credentials.client_id = NARA_DEVICE_ID};
    mqtt = esp_mqtt_client_init(&config);
    esp_mqtt_client_register_event(mqtt, ESP_EVENT_ANY_ID, on_mqtt_event, NULL);
    esp_mqtt_client_start(mqtt);
}

void app_main(void) {
    ESP_ERROR_CHECK(nvs_flash_init());
    if (!nara_hardware_init()) {
        ESP_LOGW(TAG, "Hardware initialization incomplete; continuing with network services");
    }
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    nara_face_start();
    nara_learn_init();
    wifi_init_config_t wifi_cfg = WIFI_INIT_CONFIG_DEFAULT(); ESP_ERROR_CHECK(esp_wifi_init(&wifi_cfg));
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi_event, NULL);
    esp_timer_create_args_t timer_args = {
        .callback = wifi_reconnect_cb,
        .name = "wifi_reconnect_timer"
    };
    esp_timer_create(&timer_args, &wifi_reconnect_timer);
    int pins[] = {NARA_BUTTON_MODE, NARA_BUTTON_ACTION, NARA_BUTTON_BACK};
    for (int i = 0; i < 3; i++) { gpio_reset_pin(pins[i]); gpio_set_direction(pins[i], GPIO_MODE_INPUT); gpio_set_pull_mode(pins[i], GPIO_PULLUP_ONLY); }
    char ssid[33], password[65]; load_wifi_config(ssid, sizeof(ssid), password, sizeof(password));
    has_saved_wifi = ssid[0] != '\0';
    esp_netif_create_default_wifi_sta();
    if (!has_saved_wifi || !start_station(ssid, password)) {
        esp_wifi_stop(); esp_netif_create_default_wifi_ap(); start_access_point();
    } else {
        start_normal_mode();
    }
}
