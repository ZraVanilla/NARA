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
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "mqtt_client.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "cJSON.h"
#include "hardware.h"
#include "voice_api.h"
#include "learn.h"
#include "camera_api.h"
#include "gamepad.h"
#include "nara_ui.h"
#include "ui.h"
#include "dns_server.h"
#include "wifi_manager.h"
#include "device_state.h"
#include "nara_bootstrap.h"
#include "ota_updater.h"

static const char *TAG = "nara";
static esp_mqtt_client_handle_t mqtt;
static volatile bool wifi_ready = false;
static volatile bool mqtt_ready = false;
static volatile bool provisioning = false;
static bool has_saved_wifi = false;
static bool mqtt_started = false;
static esp_timer_handle_t wifi_reconnect_timer = NULL;
static int mode = 0;
static bool learning_busy = false;
static bool voice_busy = false;

static void start_normal_mode(void);
static void exit_provisioning_task(void *arg);
static void speak_flow_task(void *arg);
static bool start_mqtt(void);
static void enter_mode(int new_mode);
static void voice_flow_task(void *arg);
static void learn_ui_task(void *arg);
static void material_open_task(void *arg);
static void quiz_answer_task(void *arg);
static void coding_run_task(void *arg);
static void coding_next_task(void *arg);
static bool start_guarded_task(TaskFunction_t task, const char *name,
                               uint32_t stack_size, void *arg, bool *busy);

static const char *mode_name(void) {
    static const char *names[] = {"voice_with_ai", "learning", "practice", "coding_lab"};
    return names[mode];
}

static void load_wifi_config(char *ssid, size_t ssid_len, char *password, size_t password_len) {
    nara_wifi_profile_t p;
    if (wifi_manager_select_best_profile(&p)) {
        strlcpy(ssid, p.ssid, ssid_len);
        strlcpy(password, p.password, password_len);
    } else {
        ssid[0] = '\0';
        password[0] = '\0';
    }
}

static void save_wifi_config(const char *ssid, const char *password) {
    wifi_manager_save_profile(ssid, password);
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

static esp_err_t captive_redirect_handler(httpd_req_t *req) {
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", "http://192.168.4.1/");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

static esp_err_t page_handler(httpd_req_t *req) {
    static const char page[] =
        "<!doctype html><html lang='id'><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>NARA - Konfigurasi Wi-Fi</title><style>"
        "*{box-sizing:border-box;margin:0;padding:0}"
        "body{font-family:'Plus Jakarta Sans','Segoe UI',system-ui,sans-serif;background:#4D7CFE;color:#111;"
        "min-height:100vh;display:flex;align-items:center;justify-content:center;padding:16px}"
        ".card{background:#fff;border:2px solid #111;border-radius:16px;box-shadow:6px 6px 0 #111;width:100%;max-width:440px;padding:24px}"
        ".logo{display:flex;align-items:center;gap:10px;margin-bottom:4px}"
        ".logo-dot{width:14px;height:14px;background:#FF6B9D;border-radius:50%;border:2px solid #111}"
        ".logo-name{font-size:22px;font-weight:800;letter-spacing:.5px}"
        "h1{font-size:20px;margin:12px 0 4px}"
        "p.sub{color:#666;font-size:14px;margin-bottom:14px}"
        ".saved-box{background:#F0F4FF;border:2px dashed #4D7CFE;border-radius:10px;padding:10px;margin-bottom:14px}"
        ".saved-title{font-size:12px;font-weight:800;color:#1E56F0;margin-bottom:6px;text-transform:uppercase;letter-spacing:.5px}"
        ".saved-list{display:flex;flex-wrap:wrap;gap:6px}"
        ".saved-chip{font-size:11px;font-weight:700;background:#4D7CFE;color:#fff;padding:4px 9px;border-radius:6px;cursor:pointer;border:1px solid #111;box-shadow:2px 2px 0 #111}"
        ".saved-chip:hover{background:#256BEF}"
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
        "<p class='sub'>Pilih jaringan di sekitar perangkat agar NARA bisa terhubung otomatis.</p>"
        "<div id='saved-box' class='saved-box' style='display:none'>"
        "<div class='saved-title'>Jaringan Tersimpan (Klik untuk Pilih):</div>"
        "<div id='saved-list' class='saved-list'></div>"
        "</div>"
        "<form method='post' action='/save' id='form'>"
        "<label for='networks'>Jaringan Wi-Fi Sekitar</label>"
        "<select id='networks' name='ssid' required></select>"
        "<label for='password'>Password</label>"
        "<input id='password' name='password' type='password' placeholder='Password Wi-Fi' autocomplete='off'>"
        "<details style='margin-top:12px'><summary style='font-size:12px;font-weight:700;color:#4D7CFE;cursor:pointer'>Pengaturan Server Lanjutan (Opsional)</summary>"
        "<label for='api_url'>API Server URL</label>"
        "<input id='api_url' name='api_url' type='text' placeholder='" NARA_API_URL "' autocomplete='off'>"
        "<label for='mqtt_uri'>MQTT Broker URI</label>"
        "<input id='mqtt_uri' name='mqtt_uri' type='text' placeholder='" NARA_MQTT_URI "' autocomplete='off'>"
        "</details>"
        "<button type='submit' id='submit'>Simpan &amp; Hubungkan</button>"
        "</form>"
        "<p class='hint'>NARA dapat mengingat hingga 5 Wi-Fi dan otomatis terhubung ke sinyal terkuat.</p>"
        "</div>"
        "<script>"
        "function addOpt(s,t,v){var o=document.createElement('option');if(v!==undefined)o.value=v;o.textContent=t;s.appendChild(o)}"
        "async function loadProfiles(){"
        "try{var r=await fetch('/profiles');var ps=await r.json();"
        "var box=document.getElementById('saved-box');var list=document.getElementById('saved-list');"
        "list.innerHTML='';if(ps&&ps.length>0){box.style.display='block';"
        "ps.forEach(function(p){var chip=document.createElement('span');chip.className='saved-chip';chip.textContent=p.ssid;"
        "chip.onclick=function(){var s=document.getElementById('networks');"
        "for(var i=0;i<s.options.length;i++){if(s.options[i].value===p.ssid){s.selectedIndex=i;return;}}"
        "addOpt(s,p.ssid+' (Tersimpan)',p.ssid);s.value=p.ssid;};"
        "list.appendChild(chip);});}"
        "}catch(e){}}"
        "async function load(){" 
        "var s=document.getElementById('networks');while(s.options.length>0)s.remove(0);"
        "try{var r=await fetch('/scan');var a=await r.json();"
        "a.filter(function(n){return n.ssid}).sort(function(x,y){return y.rssi-x.rssi}).forEach(function(n){addOpt(s,n.ssid+' ('+n.rssi+' dBm)',n.ssid)});"
        "if(s.options.length===0)addOpt(s,'Tidak ada jaringan ditemukan');}"
        "catch(e){addOpt(s,'Gagal memindai, coba lagi')}"
        "loadProfiles();}"
        "load();setInterval(load,15000);"
        "document.getElementById('form').addEventListener('submit',function(){"
        "document.getElementById('submit').disabled=true;document.getElementById('submit').textContent='Menyimpan...';});"
        "</script></body></html>";
    return send_html(req, page);
}

static esp_err_t profiles_handler(httpd_req_t *req) {
    nara_wifi_profile_t profiles[NARA_MAX_WIFI_PROFILES];
    int count = wifi_manager_load_profiles(profiles, NARA_MAX_WIFI_PROFILES);

    cJSON *root = cJSON_CreateArray();
    for (int i = 0; i < count; i++) {
        cJSON *item = cJSON_CreateObject();
        cJSON_AddStringToObject(item, "ssid", profiles[i].ssid);
        cJSON_AddItemToArray(root, item);
    }
    char *json = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    esp_err_t result = httpd_resp_send(req, json ? json : "[]", HTTPD_RESP_USE_STRLEN);
    if (json) cJSON_free(json);
    cJSON_Delete(root);
    return result;
}

static esp_err_t scan_handler(httpd_req_t *req) {
    uint16_t count = 0;
    wifi_scan_config_t scan = {.show_hidden = false};
    // AP murni tidak bisa scan jaringan sekitar (scan = fitur STA).
    // Pindah sementara ke APSTA biar radio ikut scan, lalu balik ke AP.
    esp_wifi_set_mode(WIFI_MODE_APSTA);
    esp_wifi_disconnect();
    vTaskDelay(pdMS_TO_TICKS(50));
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
    esp_wifi_set_mode(WIFI_MODE_AP);   // kembali ke hotspot
    return result;
}

static esp_err_t save_handler(httpd_req_t *req) {
    char body[768] = {0};
    // Baca body sampe habis (bisa kebagi beberapa chunk).
    int received = 0;
    for (;;) {
        int ret = httpd_req_recv(req, body + received, sizeof(body) - 1 - received);
        if (ret <= 0) break;
        received += ret;
        if (received >= (int)sizeof(body) - 1) break;
    }
    body[received] = '\0';
    char ssid[33] = {0};
    char password[65] = {0};
    char api_url[128] = {0};
    char mqtt_uri[128] = {0};
    if (received <= 0 || !form_value(body, "ssid", ssid, sizeof(ssid)) || ssid[0] == '\0') {
        // Error page yang jelas, bukan teks polos 400.
        const char *err =
            "<!doctype html><html lang='id'><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
            "<title>NARA - Gagal</title><style>"
            "body{font-family:'Plus Jakarta Sans','Segoe UI',system-ui,sans-serif;background:#FF6B9D;color:#111;"
            "min-height:100vh;display:flex;align-items:center;justify-content:center;padding:16px}"
            ".card{background:#fff;border:2px solid #111;border-radius:16px;box-shadow:6px 6px 0 #111;width:100%;max-width:420px;padding:24px;text-align:center}"
            "h1{font-size:20px;margin:0 0 8px}a{display:inline-block;margin-top:16px;padding:12px 20px;border:2px solid #111;border-radius:10px;background:#4D7CFE;color:#fff;font-weight:800;text-decoration:none;box-shadow:4px 4px 0 #111}"
            "</style></head><body><div class='card'><h1>Gagal Menyimpan</h1>"
            "<p>Pilih dulu jaringan Wi-Fi yang mau dipakai, terus coba lagi.</p>"
            "<a href='/'>Kembali</a></div></body></html>";
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        httpd_resp_send(req, err, HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }
    form_value(body, "password", password, sizeof(password));
    wifi_manager_save_profile(ssid, password);

    // Simpan override server API/MQTT ke NVS namespace "nara_cfg" (dibaca nara_bootstrap.cc)
    form_value(body, "api_url", api_url, sizeof(api_url));
    form_value(body, "mqtt_uri", mqtt_uri, sizeof(mqtt_uri));
    if (api_url[0] != '\0' || mqtt_uri[0] != '\0') {
        nvs_handle_t cfg_nvs;
        if (nvs_open("nara_cfg", NVS_READWRITE, &cfg_nvs) == ESP_OK) {
            if (api_url[0] != '\0') nvs_set_str(cfg_nvs, "api_url", api_url);
            if (mqtt_uri[0] != '\0') nvs_set_str(cfg_nvs, "mqtt_uri", mqtt_uri);
            nvs_commit(cfg_nvs);
            nvs_close(cfg_nvs);
            ESP_LOGI(TAG, "Override server tersimpan ke NVS (api=%s, mqtt=%s)", api_url, mqtt_uri);
        }
    }
    char success[4096];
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
        "<p>Kalau berhasil, hotspot <b>NARA</b> akan hilang dan konsol siap digunakan.</p>"
        "<p>NARA menyimpan profil ini sehingga di masa depan akan langsung terhubung otomatis.</p>"
        "</div></body></html>", ssid);
    send_html(req, success);
    // Biar halaman "Wi-Fi Tersimpan" sempat kebaca user, kasih jeda dulu
    // sebelum restart — kalau langsung restart, user ngira gagal.
    vTaskDelay(pdMS_TO_TICKS(3000));
    esp_restart();
    return ESP_OK;
}

static httpd_handle_t provisioning_server = NULL;

static httpd_handle_t start_provisioning_server(void) {
    if (provisioning_server) return provisioning_server;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 16;
    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) != ESP_OK) return NULL;

    httpd_uri_t page = {.uri = "/", .method = HTTP_GET, .handler = page_handler};
    httpd_uri_t scan = {.uri = "/scan", .method = HTTP_GET, .handler = scan_handler};
    httpd_uri_t profiles = {.uri = "/profiles", .method = HTTP_GET, .handler = profiles_handler};
    httpd_uri_t save = {.uri = "/save", .method = HTTP_POST, .handler = save_handler};

    // Captive portal probes & redirection (Android, iOS, Windows, Chrome)
    httpd_uri_t cp_gen204 = {.uri = "/generate_204", .method = HTTP_GET, .handler = captive_redirect_handler};
    httpd_uri_t cp_gen204_2 = {.uri = "/gen_204", .method = HTTP_GET, .handler = captive_redirect_handler};
    httpd_uri_t cp_apple = {.uri = "/hotspot-detect.html", .method = HTTP_GET, .handler = page_handler};
    httpd_uri_t cp_canonical = {.uri = "/canonical.html", .method = HTTP_GET, .handler = captive_redirect_handler};
    httpd_uri_t cp_win = {.uri = "/connecttest.txt", .method = HTTP_GET, .handler = captive_redirect_handler};
    httpd_uri_t cp_ncsi = {.uri = "/ncsi.txt", .method = HTTP_GET, .handler = captive_redirect_handler};
    httpd_uri_t cp_redirect = {.uri = "/redirect", .method = HTTP_GET, .handler = captive_redirect_handler};

    httpd_register_uri_handler(server, &page);
    httpd_register_uri_handler(server, &scan);
    httpd_register_uri_handler(server, &profiles);
    httpd_register_uri_handler(server, &save);

    httpd_register_uri_handler(server, &cp_gen204);
    httpd_register_uri_handler(server, &cp_gen204_2);
    httpd_register_uri_handler(server, &cp_apple);
    httpd_register_uri_handler(server, &cp_canonical);
    httpd_register_uri_handler(server, &cp_win);
    httpd_register_uri_handler(server, &cp_ncsi);
    httpd_register_uri_handler(server, &cp_redirect);

    provisioning_server = server;
    return server;
}

static void start_access_point(void) {
    nara_state_set(NARA_STATE_WIFI_CONFIGURING);
    provisioning = true;
    wifi_config_t ap = {0};
    strlcpy((char *)ap.ap.ssid, "NARA", sizeof(ap.ap.ssid));
    ap.ap.ssid_len = strlen("NARA");
    ap.ap.channel = 1; ap.ap.max_connection = 4; ap.ap.authmode = WIFI_AUTH_OPEN;
    // Mode AP murni: ESP32 jadi hotspot "NARA" (192.168.4.1), perangkat tinggal konek.
    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &ap);
    esp_wifi_start();

    // Aktifkan DNS Captive Portal di UDP port 53
    dns_server_start();

    // Web konfigurasi (192.168.4.1): pilih WiFi + simpan password ke NVS.
    start_provisioning_server();
    if (nara_ui_active()) {
        nara_ui_show_wifi_provisioning("NARA", "192.168.4.1");
    } else {
        nara_display_status("NARA", "NARA", "192.168.4.1");
    }
    ESP_LOGI(TAG, "Hotspot NARA aktif: konek ke SSID 'NARA' (Captive Portal 192.168.4.1)");
}

static void exit_provisioning_task(void *arg) {
    dns_server_stop();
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
        if (!provisioning) esp_wifi_connect();
    } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_ready = false;
        if (nara_ui_lock()) {
            ui_home_set_status(false, mqtt_ready);
            nara_ui_unlock();
        }
        wifi_event_sta_disconnected_t *e = (wifi_event_sta_disconnected_t *)data;
        ESP_LOGW(TAG, "Wi-Fi disconnect reason=%d, reconnect...", e ? e->reason : -1);
        if (!provisioning) {
            if (wifi_reconnect_timer) {
                esp_timer_stop(wifi_reconnect_timer);
                esp_timer_start_once(wifi_reconnect_timer, 3000 * 1000ULL);
            } else {
                esp_wifi_connect();
            }
        }
    } else if (id == WIFI_EVENT_AP_STACONNECTED) {
        ESP_LOGI(TAG, "Perangkat terhubung ke hotspot NARA");
    } else if (id == WIFI_EVENT_AP_STADISCONNECTED) {
        ESP_LOGI(TAG, "Perangkat terputus dari hotspot NARA");
    }
    else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        wifi_ready = true;
        if (nara_ui_lock()) {
            ui_home_set_status(true, mqtt_ready);
            nara_ui_unlock();
        }
        ESP_LOGI(TAG, "Wi-Fi terhubung");
        if (provisioning) {
            ESP_LOGI(TAG, "Saved WiFi connect berhasil, keluar dari mode provisioning");
            dns_server_stop();
            if (provisioning_server) { httpd_stop(provisioning_server); provisioning_server = NULL; }
            provisioning = false;
            if (xTaskCreate(exit_provisioning_task, "exit_prov", 3072,
                            NULL, 5, NULL) != pdPASS) {
                ESP_LOGE(TAG, "task exit_prov gagal dibuat");
                esp_wifi_set_mode(WIFI_MODE_STA);
                start_normal_mode();
            }
            return;
        }
        if (!nara_ui_active()) nara_display_status("NARA", "WIFI OK", "CONNECTING");
    }
}

static bool start_station(const char *ssid, const char *password) {
    wifi_config_t config = {0};
    strlcpy((char *)config.sta.ssid, ssid, sizeof(config.sta.ssid));
    strlcpy((char *)config.sta.password, password, sizeof(config.sta.password));
    ESP_LOGI(TAG, "Mencoba konek ke SSID: '%s' (pass len=%d)", ssid, (int)strlen(password));
    if (nara_ui_active()) {
        nara_ui_show_wifi_connecting(ssid, "Menghubungkan ke jaringan Wi-Fi...");
    }
    esp_wifi_disconnect();
    esp_wifi_stop();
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
    if (!root) return;
    cJSON_AddStringToObject(root, "status", status);
    cJSON_AddStringToObject(root, "firmware", NARA_FIRMWARE_VERSION);
    cJSON_AddStringToObject(root, "mode", mode_name());
    cJSON_AddStringToObject(root, "state", nara_state_name(nara_state_get()));
    cJSON_AddStringToObject(root, "device_token", nara_runtime_device_token());
    char *json = cJSON_PrintUnformatted(root); char topic[128];
    if (!json) {
        cJSON_Delete(root);
        return;
    }
    snprintf(topic, sizeof(topic), "nara/device/%s/status", NARA_DEVICE_ID);
    // Do not retain the device token in the broker.
    esp_mqtt_client_publish(mqtt, topic, json, 0, 1, false);
    cJSON_free(json); cJSON_Delete(root);
}

static void publish_command_response(const cJSON *command, bool accepted, const char *message) {
    const cJSON *id = command ? cJSON_GetObjectItem(command, "command_id") : NULL;
    if (!mqtt || !cJSON_IsNumber(id)) return;
    cJSON *root = cJSON_CreateObject();
    if (!root) return;
    cJSON_AddNumberToObject(root, "command_id", id->valuedouble);
    cJSON_AddBoolToObject(root, "accepted", accepted);
    cJSON_AddStringToObject(root, "message", message ? message : (accepted ? "ok" : "rejected"));
    cJSON_AddStringToObject(root, "device_token", nara_runtime_device_token());
    char *json = cJSON_PrintUnformatted(root);
    char topic[128];
    snprintf(topic, sizeof(topic), "nara/device/%s/response", NARA_DEVICE_ID);
    if (json) {
        esp_mqtt_client_publish(mqtt, topic, json, 0, 1, false);
        cJSON_free(json);
    }
    cJSON_Delete(root);
}

/* ---------- weak callback dari ui.c (NARA UI LVGL) ---------- */

void on_splash_finished(void) {
    publish_status("online");
}

bool on_mode_selected(int mode_idx) {
    if (mode_idx == UI_MODE_BELAJAR) {
        if (!start_guarded_task(learn_ui_task, "learn_ui", 6144,
                                (void *)(intptr_t)UI_MODE_BELAJAR, &learning_busy)) return false;
        enter_mode(1);
    } else if (mode_idx == UI_MODE_LATIHAN) {
        if (!start_guarded_task(learn_ui_task, "quiz_ui", 6144,
                                (void *)(intptr_t)UI_MODE_LATIHAN, &learning_busy)) return false;
        enter_mode(2);
    } else if (mode_idx == UI_MODE_CODING) {
        if (!start_guarded_task(learn_ui_task, "coding_ui", 6144,
                                (void *)(intptr_t)UI_MODE_CODING, &learning_busy)) return false;
        enter_mode(3);
    } else {
        if (__atomic_exchange_n(&learning_busy, true, __ATOMIC_ACQ_REL)) return false;
        if (mode_idx == UI_MODE_VOICE) enter_mode(0);
        __atomic_store_n(&learning_busy, false, __ATOMIC_RELEASE);
    }
    return true;
}

void on_belajar_page(int delta) {
    if (__atomic_load_n(&learning_busy, __ATOMIC_ACQUIRE)) return;
    nara_learn_ui_belajar_page(delta);
}

void on_belajar_select(int material_index) {
    start_guarded_task(material_open_task, "material_open", 6144,
                       (void *)(intptr_t)(material_index + 1), &learning_busy);
}

void on_belajar_retry(void) {
    start_guarded_task(learn_ui_task, "material_retry", 6144,
                       (void *)(intptr_t)UI_MODE_BELAJAR, &learning_busy);
}

void on_belajar_speak(const char *page_text) {
    if (!page_text || !page_text[0]) return;
    char *copy = strdup(page_text);
    if (!copy) return;
    if (!start_guarded_task(speak_flow_task, "belajar_speak", 8192, copy, &voice_busy)) {
        free(copy);
    }
}

void on_latihan_answer(int option_index) {
    start_guarded_task(quiz_answer_task, "quiz_answer", 6144,
                       (void *)(intptr_t)(option_index + 1), &learning_busy);
}

void on_coding_run(const char *code) {
    if (!code || !code[0]) return;
    char *copy = strdup(code);
    if (!copy) return;
    if (!start_guarded_task(coding_run_task, "coding_run", 6144, copy, &learning_busy)) {
        free(copy);
    }
}

void on_coding_next(void) {
    start_guarded_task(coding_next_task, "coding_next", 4096, NULL, &learning_busy);
}

bool on_result_action(bool coding, ui_result_action_t action) {
    if (action == UI_RESULT_REVIEW) return nara_learn_ui_result_review(coding, 0);
    if (action == UI_RESULT_HOME) return true;
    return start_guarded_task(learn_ui_task, coding ? "coding_retry" : "quiz_retry", 6144,
                              (void *)(intptr_t)(coding ? UI_MODE_CODING : UI_MODE_LATIHAN),
                              &learning_busy);
}

void on_result_review_page(bool coding, int delta) {
    nara_learn_ui_result_review(coding, delta);
}

static volatile bool cam_preview_running = false;
static uint8_t *cam_preview_buf = NULL;

static void cam_preview_task(void *arg) {
    (void)arg;
    const size_t buf_sz = 320 * 240 * 2;
    if (!cam_preview_buf) {
        cam_preview_buf = heap_caps_malloc(buf_sz, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    }
    if (!cam_preview_buf || !camera_api_start_preview()) {
        cam_preview_running = false;
        vTaskDelete(NULL);
        return;
    }
    while (cam_preview_running) {
        uint16_t w = 0, h = 0;
        if (camera_api_grab_preview(cam_preview_buf, buf_sz, &w, &h)) {
            if (nara_ui_active() && nara_ui_lock()) {
                ui_voice_update_camera_frame(cam_preview_buf, w, h);
                nara_ui_unlock();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(120)); /* ~8 FPS live viewfinder */
    }
    vTaskDelete(NULL);
}

void on_camera_preview_toggle(bool active) {
    if (active) {
        if (cam_preview_running) return;
        cam_preview_running = true;
        if (xTaskCreate(cam_preview_task, "cam_prev", 4096, NULL, 4, NULL) != pdPASS) {
            cam_preview_running = false;
        }
    } else {
        cam_preview_running = false;
    }
}

void on_voice_action(bool vision) {
    if (wifi_ready && !provisioning) {
        start_guarded_task(voice_flow_task, vision ? "vision" : "voice", 16384,
                           (void *)(intptr_t)(vision ? 2 : 1), &voice_busy);
    }
}

static void ota_trigger_task(void *arg) {
    (void)arg;
    char url[192];
    snprintf(url, sizeof(url), "%s/static/firmware/nara-esp32.bin", NARA_API_URL);
    if (nara_ui_active() && nara_ui_lock()) {
        ui_companion_show_speak("UPDATE FIRMWARE OTA", "Mengunduh firmware terbaru via Wi-Fi...");
        nara_ui_unlock();
    }
    if (!nara_ota_start_from_url(url)) {
        if (nara_ui_active() && nara_ui_lock()) {
            ui_companion_show_speak("OTA INFO", "Firmware sudah terbaru atau server OTA belum tersedia.");
            nara_ui_unlock();
        }
    }
    vTaskDelete(NULL);
}

void on_setting_action(int action) {
    if (action == 0) {
        publish_status("online");
    } else if (action == 1) {
        if (mqtt) esp_mqtt_client_reconnect(mqtt);
        if (!wifi_ready && !provisioning) esp_wifi_connect();
    } else if (action == 2) {
        if (wifi_ready && !provisioning) {
            xTaskCreate(ota_trigger_task, "ota_btn", 8192, NULL, 4, NULL);
        }
    } else if (action == 3) {
        if (!provisioning) {
            esp_wifi_stop();
            start_access_point();
        }
    }
}

void on_setting_volume_changed(int volume) {
    voice_api_set_volume(volume);
}

void on_setting_brightness_changed(int brightness) {
    nara_hardware_set_brightness(brightness);
}

void on_belajar_ask_ai(const char *chapter_title, const char *page_text) {
    (void)chapter_title;
    if (page_text && page_text[0]) on_belajar_speak(page_text);
}

void on_belajar_complete(int material_index) {
    ui_belajar_mark_completed(material_index, true);
    ui_profile_unlock_badge(3, "Modul KKA Selesai! +25 XP");
    publish_status("online");
}

void on_latihan_blitz_toggle(bool start) {
    if (start) {
        nara_learn_ui_latihan();
        ui_island_toast("Blitz 60s Dimulai!");
    } else {
        ui_latihan_set_blitz_hud(false, 0, 0, 0, 0);
    }
}

static void beep_task(void *arg) {
    (void)arg;
    voice_api_play_beep();
    __atomic_store_n(&voice_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

void on_setting_test_speaker(void) {
    start_guarded_task(beep_task, "beep", 4096, NULL, &voice_busy);
}

static void speak_flow_task(void *arg) {
    char *text = (char *)arg;
    ESP_LOGI(TAG, "speak: %.*s", 120, text);
    if (nara_ui_active() && nara_ui_lock()) {
        ui_companion_show_speak("NARA BERBICARA", text);
        nara_ui_unlock();
    }
    voice_api_speak(text);
    if (nara_ui_active() && nara_ui_lock()) {
        ui_companion_hide_speak();
        nara_ui_unlock();
    }
    free(text);
    __atomic_store_n(&voice_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

static bool start_guarded_task(TaskFunction_t task, const char *name,
                               uint32_t stack_size, void *arg, bool *busy) {
    if (__atomic_exchange_n(busy, true, __ATOMIC_ACQ_REL)) return false;
    if (xTaskCreate(task, name, stack_size, arg, 5, NULL) != pdPASS) {
        __atomic_store_n(busy, false, __ATOMIC_RELEASE);
        ESP_LOGE(TAG, "task %s gagal dibuat", name);
        return false;
    }
    return true;
}

/* Keep network requests outside the LVGL mutex held by key handling. */
static void learn_ui_task(void *arg) {
    int selected_mode = (int)(intptr_t)arg;
    if (selected_mode == UI_MODE_BELAJAR) nara_learn_ui_belajar();
    else if (selected_mode == UI_MODE_LATIHAN) nara_learn_ui_latihan();
    else nara_learn_ui_coding();
    __atomic_store_n(&learning_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

static void material_open_task(void *arg) {
    int material_index = (int)(intptr_t)arg - 1;
    nara_learn_ui_belajar_open(material_index);
    __atomic_store_n(&learning_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

static void quiz_answer_task(void *arg) {
    int option_index = (int)(intptr_t)arg - 1;
    nara_learn_ui_latihan_answer(option_index);
    __atomic_store_n(&learning_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

static void coding_run_task(void *arg) {
    char *code = (char *)arg;
    nara_learn_ui_coding_run(code);
    free(code);
    __atomic_store_n(&learning_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

static void coding_next_task(void *arg) {
    (void)arg;
    nara_learn_ui_coding_next();
    __atomic_store_n(&learning_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

static void on_mqtt_event(void *args, esp_event_base_t base, int32_t event_id, void *event_data) {
    esp_mqtt_event_handle_t event = event_data;
    if (event_id == MQTT_EVENT_CONNECTED) {
        mqtt_ready = true;
        char topic[128]; snprintf(topic, sizeof(topic), "nara/device/%s/command", NARA_DEVICE_ID);
        esp_mqtt_client_subscribe(mqtt, topic, 1); publish_status("online");
        if (nara_ui_lock()) { ui_home_set_status(wifi_ready, true); nara_ui_unlock(); }
        ESP_LOGI(TAG, "MQTT terhubung ke broker");
    } else if (event_id == MQTT_EVENT_DISCONNECTED || event_id == MQTT_EVENT_ERROR) {
        mqtt_ready = false;
        if (!nara_ui_active()) nara_display_status("NARA", "MQTT OFFLINE", "RECONNECT");
        if (nara_ui_lock()) { ui_home_set_status(wifi_ready, false); nara_ui_unlock(); }
        ESP_LOGW(TAG, "MQTT terputus, akan coba lagi");
    } else if (event_id == MQTT_EVENT_DATA) {
        char *payload = calloc(1, event->data_len + 1); if (!payload) return;
        memcpy(payload, event->data, event->data_len); cJSON *root = cJSON_Parse(payload);
        const cJSON *command = root ? cJSON_GetObjectItem(root, "command") : NULL;
        if (cJSON_IsString(command) && strcmp(command->valuestring, "set_mode") == 0) {
            const cJSON *p = cJSON_GetObjectItem(root, "payload"); const cJSON *m = p ? cJSON_GetObjectItem(p, "mode") : NULL;
            int requested_mode = -1;
            if (cJSON_IsNumber(m) && m->valueint >= 0 && m->valueint < 4) requested_mode = m->valueint;
            else if (cJSON_IsString(m)) {
                const char *val = m->valuestring;
                if (strcasecmp(val, "voice_with_ai") == 0 || strcasecmp(val, "voice") == 0) requested_mode = 0;
                else if (strcasecmp(val, "learning") == 0 || strcasecmp(val, "belajar") == 0) requested_mode = 1;
                else if (strcasecmp(val, "practice") == 0 || strcasecmp(val, "latihan") == 0) requested_mode = 2;
                else if (strcasecmp(val, "coding_lab") == 0 || strcasecmp(val, "coding") == 0 || strcasecmp(val, "coding-lab") == 0) requested_mode = 3;
            }
            bool accepted = requested_mode >= 0;
            bool mode_reserved = false;
            bool ui_locked = accepted && (!nara_ui_active() || nara_ui_lock());
            if (!ui_locked) {
                accepted = false;
            } else if (requested_mode == 1) {
                accepted = start_guarded_task(learn_ui_task, "learn_mqtt", 6144,
                                              (void *)(intptr_t)UI_MODE_BELAJAR, &learning_busy);
            } else if (requested_mode == 2) {
                accepted = start_guarded_task(learn_ui_task, "quiz_mqtt", 6144,
                                              (void *)(intptr_t)UI_MODE_LATIHAN, &learning_busy);
            } else if (requested_mode == 3) {
                accepted = start_guarded_task(learn_ui_task, "coding_mqtt", 6144,
                                              (void *)(intptr_t)UI_MODE_CODING, &learning_busy);
            } else if (requested_mode == 0) {
                mode_reserved = !__atomic_exchange_n(&learning_busy, true, __ATOMIC_ACQ_REL);
                accepted = mode_reserved;
            }
            if (accepted) {
                mode = requested_mode;
                publish_status("online");
                if (nara_ui_active()) {
                    if (mode == 0) ui_show_screen(UI_SCREEN_VOICE);
                    else if (mode == 1) ui_show_screen(UI_SCREEN_BELAJAR);
                    else if (mode == 2) ui_show_screen(UI_SCREEN_LATIHAN);
                    else ui_show_screen(UI_SCREEN_CODING);
                }
                ESP_LOGI(TAG, "Mode: %s", mode_name());
            } else {
                ESP_LOGW(TAG, "Perubahan mode ditolak: nilai invalid atau task belajar masih aktif");
            }
            publish_command_response(root, accepted, accepted ? "mode changed" : "mode rejected");
            if (ui_locked && nara_ui_active()) nara_ui_unlock();
            if (mode_reserved) __atomic_store_n(&learning_busy, false, __ATOMIC_RELEASE);
        } else if (cJSON_IsString(command) && strcmp(command->valuestring, "speak") == 0) {
            // Teman belajar: server mengirim teks pembahasan untuk dibacakan.
            const cJSON *p = cJSON_GetObjectItem(root, "payload");
            const cJSON *t = p ? cJSON_GetObjectItem(p, "text") : NULL;
            if (t && cJSON_IsString(t) && t->valuestring[0] && wifi_ready && !provisioning) {
                char *text = strdup(t->valuestring);
                bool accepted = text && start_guarded_task(speak_flow_task, "speak", 8192,
                                                           text, &voice_busy);
                if (!accepted) free(text);
                publish_command_response(root, accepted, accepted ? "speech queued" : "speech rejected");
            }
        } else if (cJSON_IsString(command) && strcmp(command->valuestring, "ota_update") == 0) {
            const cJSON *p = cJSON_GetObjectItem(root, "payload");
            const cJSON *u = p ? cJSON_GetObjectItem(p, "url") : NULL;
            bool accepted = (u && cJSON_IsString(u) && u->valuestring[0] && wifi_ready && !provisioning)
                ? nara_ota_start_from_url(u->valuestring)
                : false;
            publish_command_response(root, accepted, accepted ? "ota started" : "ota rejected");
        } else if (cJSON_IsString(command) &&
                   (strcasecmp(command->valuestring, "pair") == 0 ||
                    strcasecmp(command->valuestring, "show_pairing_code") == 0)) {
            // Pairing: server mengirim kode untuk ditampilkan di layar.
            const cJSON *p = cJSON_GetObjectItem(root, "payload");
            const cJSON *c = p ? cJSON_GetObjectItem(p, "code") : cJSON_GetObjectItem(root, "code");
            if (cJSON_IsString(c) && c->valuestring[0]) {
                if (!nara_ui_active()) {
                    nara_display_status("PAIRING", c->valuestring, "MASUKKAN DI APP");
                } else {
                    nara_ui_set_pairing_code(c->valuestring);
                    if (nara_ui_lock()) { ui_show_screen(UI_SCREEN_PAIRING); nara_ui_unlock(); }
                }
                ESP_LOGI(TAG, "Pairing code: %s", c->valuestring);
            }
        }
        cJSON_Delete(root); free(payload);
    }
}

static void enter_mode(int new_mode) {
    mode = new_mode;
    publish_status("online");
    if (!nara_ui_active()) {
        nara_display_status("NARA", "ONLINE", mode_name());
        nara_learn_enter_mode(mode);
    }
    ESP_LOGI(TAG, "Mode: %s", mode_name());
}

static void voice_flow_task(void *arg) {
    bool vision = (intptr_t)arg == 2;
    const int max_turns = vision ? 1 : 3;

    for (int turn = 0; turn < max_turns; ++turn) {
        if (turn > 0 && ui_get_active_screen() != UI_SCREEN_VOICE) break;

        if (nara_ui_lock()) { ui_voice_set_state(UI_VOICE_LISTENING); nara_ui_unlock(); }
        voice_api_play_chime(true);

        uint8_t *wav = NULL; size_t wav_len = 0;
        if (!voice_api_record(10, &wav, &wav_len)) {
            if (turn == 0 && nara_ui_lock()) {
                ui_voice_show_error("Mic tidak terdeteksi. Cek INMP441 lalu coba lagi.");
                nara_ui_unlock();
                vTaskDelay(pdMS_TO_TICKS(2000));
            }
            break;
        }

        // Pada giliran lanjutan (follow-up), bila siswa diam saja -> akhiri sesi dengan halus
        if (turn > 0 && !voice_api_last_had_speech()) {
            free(wav);
            break;
        }
        voice_api_play_chime(false);

        char *image_b64 = NULL;
        if (vision) {
            if (nara_ui_lock()) { ui_voice_set_state(UI_VOICE_CAPTURING); nara_ui_unlock(); }
            image_b64 = camera_api_capture_preview_b64();
            camera_api_stop_preview();
            if (!image_b64) {
                free(wav);
                if (nara_ui_lock()) {
                    ui_voice_show_error("Kamera tidak tersedia. Pilih Voice atau periksa OV2640.");
                    nara_ui_unlock();
                }
                break;
            }
            ESP_LOGI(TAG, "Foto %d char base64 utk vision", (int)strlen(image_b64));
        }
        if (nara_ui_lock()) { ui_voice_set_state(UI_VOICE_ANSWERING); nara_ui_unlock(); }

        char *transcript = NULL; char *reply = NULL; int16_t *pcm = NULL; size_t pcm_len = 0;
        int vmode = ui_voice_get_mode();
        const char *vmode_str = (vmode == 1) ? "soal" : (vmode == 2) ? "komponen" : "general";
        bool ok = vision
            ? voice_api_ask_vision_mode(wav, wav_len, image_b64, vmode_str,
                                        &transcript, &reply, &pcm, &pcm_len)
            : voice_api_ask(wav, wav_len, &transcript, &reply, &pcm, &pcm_len);
        free(image_b64);
        free(wav);
        if (!ok) {
            if (nara_ui_lock()) {
                ui_voice_show_error(vision ? "Vision gagal diproses server." : "Voice AI gagal diproses server.");
                nara_ui_unlock();
            }
            free(transcript);
            free(reply);
            free(pcm);
            vTaskDelay(pdMS_TO_TICKS(1500));
            break;
        }
        ESP_LOGI(TAG, "AI: %s", reply);

        // Tampilkan teks jawaban lebih dulu supaya siswa bisa baca sambil mendengar suara NARA
        if (nara_ui_lock()) {
            ui_voice_set_answer(transcript, reply);
            if (pcm && pcm_len) ui_voice_set_state(UI_VOICE_PLAYING);
            nara_ui_unlock();
        }
        if (pcm && pcm_len) {
            voice_api_play_pcm(pcm, pcm_len);
        }
        bool had_transcript = (transcript && transcript[0] != '\0');
        free(pcm); free(reply); free(transcript);

        if (vision || !had_transcript) break;
        vTaskDelay(pdMS_TO_TICKS(350));
    }

    if (nara_ui_lock()) {
        ui_voice_set_state(UI_VOICE_IDLE);
        nara_ui_unlock();
    }
    __atomic_store_n(&voice_busy, false, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

static volatile bool device_paired = false;

static void apply_bootstrap_profile(const nara_bootstrap_info_t *info) {
    if (!info || !info->ok) return;
    bool was_paired = device_paired;
    device_paired = info->paired;
    if (info->paired && nara_ui_active() && nara_ui_lock()) {
        ui_profile_set_user(
            info->user_name[0] ? info->user_name : "Siswa NARA",
            info->education_level[0] ? info->education_level : "UMUM",
            info->xp,
            info->streak_days > 0 ? info->streak_days : 1
        );
        if (!was_paired && ui_get_active_screen() == UI_SCREEN_PAIRING) {
            nara_state_set(NARA_STATE_IDLE);
            ui_show_screen(UI_SCREEN_HOME);
        }
        nara_ui_unlock();
    }
}

static void heartbeat_task(void *arg) {
    for (;;) {
        if (wifi_ready && !provisioning) {
            publish_status("online");
            nara_bootstrap_info_t info = {0};
            if (nara_bootstrap_fetch(&info)) {
                apply_bootstrap_profile(&info);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(device_paired ? 30000 : 6000));
    }
}

void gamepad_on_event(gamepad_event_t event) {
    if (!nara_ui_active() || !nara_ui_lock()) return;

    if (__atomic_load_n(&voice_busy, __ATOMIC_ACQUIRE)) {
        if (event == GAMEPAD_EVENT_A || event == GAMEPAD_EVENT_X ||
            event == GAMEPAD_EVENT_B) {
            voice_api_stop_record();
            nara_ui_unlock();
            return;
        }
    }

    if (__atomic_load_n(&learning_busy, __ATOMIC_ACQUIRE) &&
        (event == GAMEPAD_EVENT_B || event == GAMEPAD_EVENT_X ||
         event == GAMEPAD_EVENT_Y)) {
        nara_ui_unlock();
        return;
    }

    switch (event) {
        case GAMEPAD_EVENT_UP:     ui_handle_key_up(); break;
        case GAMEPAD_EVENT_DOWN:   ui_handle_key_down(); break;
        case GAMEPAD_EVENT_LEFT:   ui_handle_key_left(); break;
        case GAMEPAD_EVENT_RIGHT:  ui_handle_key_right(); break;
        case GAMEPAD_EVENT_A:      ui_handle_key_ok(); break;
        case GAMEPAD_EVENT_B:      ui_handle_key_back(); break;
        case GAMEPAD_EVENT_X:
            if (on_mode_selected(UI_MODE_VOICE)) {
                ui_voice_select_mode(false);
                ui_show_screen(UI_SCREEN_VOICE);
            }
            break;
        case GAMEPAD_EVENT_Y:      ui_show_screen(UI_SCREEN_HOME); break;
        default:
            break;
    }
    nara_ui_unlock();
}

static void start_normal_mode(void) {
    if (mqtt_started) return;

    nara_state_set(NARA_STATE_BOOTSTRAPPING);
    if (nara_ui_active()) {
        nara_ui_show_wifi_connecting("Server NARA", "Sinkronisasi konfigurasi konsol...");
    }
    nara_bootstrap_info_t boot_info = {0};
    if (nara_bootstrap_fetch(&boot_info)) {
        apply_bootstrap_profile(&boot_info);
        if (!boot_info.paired && boot_info.pairing_code[0]) {
            nara_state_set(NARA_STATE_ACTIVATING);
            nara_ui_set_pairing_code(boot_info.pairing_code);
            nara_ui_show_pairing();
            ESP_LOGI(TAG, "Perangkat belum di-pair, kode aktivasi: %s", boot_info.pairing_code);
        } else {
            nara_state_set(NARA_STATE_IDLE);
            nara_ui_show_home();
        }
        if (boot_info.update_available) {
            ESP_LOGI(TAG, "Update firmware tersedia: %s (%s)",
                     boot_info.latest_version, boot_info.firmware_url);
        }
    } else {
        nara_state_set(NARA_STATE_IDLE);
        nara_ui_show_home();
    }

    if (!start_mqtt()) {
        ESP_LOGE(TAG, "MQTT gagal dimulai");
        return;
    }
    mqtt_started = true;
    if (xTaskCreate(heartbeat_task, "heartbeat", 6144, NULL, 4, NULL) != pdPASS) {
        ESP_LOGE(TAG, "task heartbeat gagal dibuat");
    }
    if (!nara_ui_active()) nara_display_status("NARA", "ONLINE", mode_name());
    ESP_LOGI(TAG, "Normal mode aktif (state=%s)", nara_state_name(nara_state_get()));
}

static bool start_mqtt(void) {
    const char *uri = nara_runtime_mqtt_uri();
    const char *user = nara_runtime_mqtt_username();
    const char *pass = nara_runtime_mqtt_password();
    esp_mqtt_client_config_t config = {
        .broker.address.uri = uri,
        .credentials.username = (user && user[0]) ? user : NULL,
        .credentials.authentication.password = (pass && pass[0]) ? pass : NULL,
        .credentials.client_id = NARA_DEVICE_ID,
    };
    ESP_LOGI(TAG, "Menghubungkan MQTT ke %s", uri);
    mqtt = esp_mqtt_client_init(&config);
    if (!mqtt) return false;
    esp_err_t err = esp_mqtt_client_register_event(mqtt, ESP_EVENT_ANY_ID,
                                                   on_mqtt_event, NULL);
    if (err == ESP_OK) err = esp_mqtt_client_start(mqtt);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "startup MQTT gagal: %s", esp_err_to_name(err));
        esp_mqtt_client_destroy(mqtt);
        mqtt = NULL;
        return false;
    }
    return true;
}

void app_main(void) {
    nara_state_set(NARA_STATE_STARTING);
    esp_err_t nvs_err = nvs_flash_init();
    if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES ||
        nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs_err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs_err);
    nara_runtime_init();
    if (!nara_hardware_init()) {
        ESP_LOGW(TAG, "Hardware initialization incomplete; continuing with network services");
    }
    if (!voice_api_init()) ESP_LOGW(TAG, "playback audio tidak aktif");
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    nara_ui_start();
    if (nara_ui_lock()) {
        ui_setting_set_device_info(NARA_DEVICE_ID, NARA_FIRMWARE_VERSION);
        ui_home_set_status(false, false);
        nara_ui_unlock();
    }
    if (!gamepad_init()) ESP_LOGW(TAG, "gamepad tidak aktif");
    nara_learn_init();
    esp_ota_mark_app_valid_cancel_rollback();
    // Beri waktu 4 detik agar animasi intro / splash NARA tampil penuh sebelum masuk Wi-Fi/Home
    vTaskDelay(pdMS_TO_TICKS(4000));
    wifi_init_config_t wifi_cfg = WIFI_INIT_CONFIG_DEFAULT(); ESP_ERROR_CHECK(esp_wifi_init(&wifi_cfg));
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi_event, NULL);
    esp_timer_create_args_t timer_args = {
        .callback = wifi_reconnect_cb,
        .name = "wifi_reconnect_timer"
    };
    esp_err_t timer_err = esp_timer_create(&timer_args, &wifi_reconnect_timer);
    if (timer_err != ESP_OK) {
        wifi_reconnect_timer = NULL;
        ESP_LOGW(TAG, "timer reconnect gagal dibuat: %s", esp_err_to_name(timer_err));
    }
    wifi_manager_init();
    esp_netif_create_default_wifi_sta();
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();

    nara_wifi_profile_t best_profile;
    bool connected = false;

    if (wifi_manager_select_best_profile(&best_profile)) {
        has_saved_wifi = true;
        ESP_LOGI(TAG, "Mencoba konek ke Wi-Fi tersimpan: '%s'", best_profile.ssid);
        connected = start_station(best_profile.ssid, best_profile.password);

        if (!connected) {
            // Coba profil cadangan lain yang tersimpan jika ada
            nara_wifi_profile_t all_profiles[NARA_MAX_WIFI_PROFILES];
            int count = wifi_manager_load_profiles(all_profiles, NARA_MAX_WIFI_PROFILES);
            for (int i = 0; i < count && !connected; i++) {
                if (strcmp(all_profiles[i].ssid, best_profile.ssid) == 0) continue;
                ESP_LOGI(TAG, "Mencoba profil cadangan [%d]: '%s'", i + 1, all_profiles[i].ssid);
                connected = start_station(all_profiles[i].ssid, all_profiles[i].password);
            }
        }
    }

    if (!connected) {
        ESP_LOGW(TAG, "Semua profil Wi-Fi gagal atau belum ada profil. Masuk mode Hotspot Captive Portal...");
        esp_wifi_stop();
        esp_netif_create_default_wifi_ap();
        start_access_point();
    } else {
        start_normal_mode();
    }
}
