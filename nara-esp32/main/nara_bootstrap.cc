#include "nara_bootstrap.h"
#include "nara_config.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <string>

#include "cJSON.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "nvs.h"

namespace {

constexpr const char *kTag = "nara_boot";
constexpr const char *kNvsNamespace = "nara_cfg";
constexpr size_t kMaxResponseBytes = 8192;

struct CJsonDeleter {
    void operator()(cJSON *ptr) const {
        if (ptr) cJSON_Delete(ptr);
    }
};
using UniqueJson = std::unique_ptr<cJSON, CJsonDeleter>;

struct NvsGuard {
    nvs_handle_t handle = 0;
    bool open = false;

    NvsGuard(const char *ns, nvs_open_mode_t mode) {
        open = (nvs_open(ns, mode, &handle) == ESP_OK);
    }
    ~NvsGuard() {
        if (open) nvs_close(handle);
    }
};

void LoadNvsString(nvs_handle_t handle, const char *key, std::string &dst) {
    size_t len = 0;
    if (nvs_get_str(handle, key, nullptr, &len) != ESP_OK || len <= 1 || len > 256) {
        return;
    }
    std::string buf(len, '\0');
    if (nvs_get_str(handle, key, buf.data(), &len) == ESP_OK) {
        if (!buf.empty() && buf.back() == '\0') buf.pop_back();
        if (!buf.empty()) dst = std::move(buf);
    }
}

void SaveNvsIfChanged(nvs_handle_t handle, const char *key, std::string &dst, const cJSON *item) {
    if (!cJSON_IsString(item) || !item->valuestring || item->valuestring[0] == '\0') return;
    if (dst == item->valuestring) return;
    dst = item->valuestring;
    nvs_set_str(handle, key, dst.c_str());
}

esp_err_t OnHttpEvent(esp_http_client_event_t *evt) {
    if (evt->event_id != HTTP_EVENT_ON_DATA || evt->data_len <= 0 || !evt->user_data) {
        return ESP_OK;
    }
    auto *resp = static_cast<std::string *>(evt->user_data);
    if (resp->size() + static_cast<size_t>(evt->data_len) > kMaxResponseBytes) {
        return ESP_ERR_NO_MEM;
    }
    resp->append(static_cast<const char *>(evt->data), static_cast<size_t>(evt->data_len));
    return ESP_OK;
}

} // namespace

namespace nara {

BootstrapClient &BootstrapClient::Instance() {
    static BootstrapClient instance;
    return instance;
}

void BootstrapClient::LoadFromNvs() {
    api_url_ = NARA_API_URL;
    mqtt_uri_ = NARA_MQTT_URI;
    mqtt_user_ = NARA_MQTT_USERNAME;
    mqtt_pass_ = NARA_MQTT_PASSWORD;
    device_token_ = NARA_DEVICE_TOKEN;

    NvsGuard nvs(kNvsNamespace, NVS_READONLY);
    if (nvs.open) {
        LoadNvsString(nvs.handle, "api_url", api_url_);
        LoadNvsString(nvs.handle, "mqtt_uri", mqtt_uri_);
        LoadNvsString(nvs.handle, "mqtt_user", mqtt_user_);
        LoadNvsString(nvs.handle, "mqtt_pass", mqtt_pass_);
        LoadNvsString(nvs.handle, "dev_token", device_token_);
    }
    initialized_ = true;
    ESP_LOGI(kTag, "Runtime config: api=%s mqtt=%s", api_url_.c_str(), mqtt_uri_.c_str());
}

bool BootstrapClient::Fetch(nara_bootstrap_info_t *out) {
    if (!initialized_) LoadFromNvs();
    if (out) std::memset(out, 0, sizeof(*out));

    uint8_t mac[6] = {0};
    char mac_str[20] = {0};
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK) {
        std::snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
                      mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    }

    UniqueJson req(cJSON_CreateObject());
    if (!req) return false;
    cJSON_AddStringToObject(req.get(), "device_id", NARA_DEVICE_ID);
    cJSON_AddStringToObject(req.get(), "firmware_version", NARA_FIRMWARE_VERSION);
    if (mac_str[0]) cJSON_AddStringToObject(req.get(), "mac_address", mac_str);

    char *raw_req = cJSON_PrintUnformatted(req.get());
    if (!raw_req) return false;
    std::string req_body(raw_req);
    cJSON_free(raw_req);

    std::string url = api_url_ + "/api/v1/devices/bootstrap";
    std::string resp_body;
    resp_body.reserve(512);

    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.method = HTTP_METHOD_POST;
    cfg.timeout_ms = 8000;
    cfg.event_handler = OnHttpEvent;
    cfg.user_data = &resp_body;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) return false;

    esp_http_client_set_header(client, "Content-Type", "application/json");
    if (!device_token_.empty()) {
        esp_http_client_set_header(client, "X-NARA-Device-Token", device_token_.c_str());
    }
    esp_http_client_set_post_field(client, req_body.c_str(), static_cast<int>(req_body.size()));

    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    if (err != ESP_OK || status != 200 || resp_body.empty()) {
        ESP_LOGW(kTag, "Bootstrap gagal (err=%s, http=%d); pakai config tersimpan",
                 esp_err_to_name(err), status);
        return false;
    }

    UniqueJson root(cJSON_Parse(resp_body.c_str()));
    if (!root) {
        ESP_LOGW(kTag, "Bootstrap JSON tidak valid");
        return false;
    }

    const cJSON *j_mqtt = cJSON_GetObjectItem(root.get(), "mqtt_uri");
    const cJSON *j_muser = cJSON_GetObjectItem(root.get(), "mqtt_username");
    const cJSON *j_mpass = cJSON_GetObjectItem(root.get(), "mqtt_password");
    const cJSON *j_tok = cJSON_GetObjectItem(root.get(), "device_token");
    const cJSON *j_paired = cJSON_GetObjectItem(root.get(), "paired");
    const cJSON *j_code = cJSON_GetObjectItem(root.get(), "pairing_code");
    const cJSON *j_mode = cJSON_GetObjectItem(root.get(), "mode");
    const cJSON *j_fw = cJSON_GetObjectItem(root.get(), "firmware");
    const cJSON *j_user = cJSON_GetObjectItem(root.get(), "user");

    NvsGuard nvs(kNvsNamespace, NVS_READWRITE);
    if (nvs.open) {
        SaveNvsIfChanged(nvs.handle, "mqtt_uri", mqtt_uri_, j_mqtt);
        SaveNvsIfChanged(nvs.handle, "mqtt_user", mqtt_user_, j_muser);
        SaveNvsIfChanged(nvs.handle, "mqtt_pass", mqtt_pass_, j_mpass);
        SaveNvsIfChanged(nvs.handle, "dev_token", device_token_, j_tok);
        nvs_commit(nvs.handle);
    } else {
        if (cJSON_IsString(j_mqtt) && j_mqtt->valuestring[0]) mqtt_uri_ = j_mqtt->valuestring;
        if (cJSON_IsString(j_tok) && j_tok->valuestring[0]) device_token_ = j_tok->valuestring;
    }

    if (out) {
        out->ok = true;
        out->paired = cJSON_IsBool(j_paired) && cJSON_IsTrue(j_paired);
        if (cJSON_IsString(j_code) && j_code->valuestring[0]) {
            strlcpy(out->pairing_code, j_code->valuestring, sizeof(out->pairing_code));
        }
        if (cJSON_IsString(j_mode) && j_mode->valuestring[0]) {
            strlcpy(out->mode, j_mode->valuestring, sizeof(out->mode));
        }
        if (cJSON_IsObject(j_fw)) {
            const cJSON *j_ver = cJSON_GetObjectItem(j_fw, "version");
            const cJSON *j_url = cJSON_GetObjectItem(j_fw, "url");
            const cJSON *j_upd = cJSON_GetObjectItem(j_fw, "update_available");
            if (cJSON_IsString(j_ver)) strlcpy(out->latest_version, j_ver->valuestring, sizeof(out->latest_version));
            if (cJSON_IsString(j_url)) strlcpy(out->firmware_url, j_url->valuestring, sizeof(out->firmware_url));
            out->update_available = cJSON_IsBool(j_upd) && cJSON_IsTrue(j_upd);
        }
        if (cJSON_IsObject(j_user)) {
            const cJSON *j_uname = cJSON_GetObjectItem(j_user, "name");
            const cJSON *j_ulvl = cJSON_GetObjectItem(j_user, "education_level");
            const cJSON *j_uxp = cJSON_GetObjectItem(j_user, "xp");
            const cJSON *j_ustr = cJSON_GetObjectItem(j_user, "streak_days");
            if (cJSON_IsString(j_uname) && j_uname->valuestring[0]) {
                strlcpy(out->user_name, j_uname->valuestring, sizeof(out->user_name));
            }
            if (cJSON_IsString(j_ulvl) && j_ulvl->valuestring[0]) {
                strlcpy(out->education_level, j_ulvl->valuestring, sizeof(out->education_level));
            }
            if (cJSON_IsNumber(j_uxp)) out->xp = j_uxp->valueint;
            if (cJSON_IsNumber(j_ustr)) out->streak_days = j_ustr->valueint;
        }
    }

    ESP_LOGI(kTag, "Bootstrap OK: mqtt=%s paired=%d code=%s user=%s (%s)",
             mqtt_uri_.c_str(),
             (out && out->paired) ? 1 : 0,
             (out && out->pairing_code[0]) ? out->pairing_code : "-",
             (out && out->user_name[0]) ? out->user_name : "-",
             (out && out->education_level[0]) ? out->education_level : "-");

    return true;
}

} // namespace nara

extern "C" {

void nara_runtime_init(void) {
    nara::BootstrapClient::Instance().LoadFromNvs();
}

const char *nara_runtime_api_url(void) {
    return nara::BootstrapClient::Instance().api_url().c_str();
}

const char *nara_runtime_mqtt_uri(void) {
    return nara::BootstrapClient::Instance().mqtt_uri().c_str();
}

const char *nara_runtime_mqtt_username(void) {
    return nara::BootstrapClient::Instance().mqtt_username().c_str();
}

const char *nara_runtime_mqtt_password(void) {
    return nara::BootstrapClient::Instance().mqtt_password().c_str();
}

const char *nara_runtime_device_token(void) {
    return nara::BootstrapClient::Instance().device_token().c_str();
}

bool nara_bootstrap_fetch(nara_bootstrap_info_t *out) {
    return nara::BootstrapClient::Instance().Fetch(out);
}

} // extern "C"
