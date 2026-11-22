#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool ok;
    bool paired;
    bool update_available;
    char pairing_code[8];
    char mode[24];
    char latest_version[32];
    char firmware_url[192];
    char user_name[48];
    char education_level[24];
    int xp;
    int streak_days;
} nara_bootstrap_info_t;

/* Load persisted runtime config from NVS (falling back to nara_config.h). */
void nara_runtime_init(void);

/* Accessors for active runtime endpoints and credentials. */
const char *nara_runtime_api_url(void);
const char *nara_runtime_mqtt_uri(void);
const char *nara_runtime_mqtt_username(void);
const char *nara_runtime_mqtt_password(void);
const char *nara_runtime_device_token(void);

/* Fetch dynamic config & activation code from POST /api/v1/devices/bootstrap. */
bool nara_bootstrap_fetch(nara_bootstrap_info_t *out);

#ifdef __cplusplus
}

#include <string>

namespace nara {

class BootstrapClient {
public:
    static BootstrapClient &Instance();

    void LoadFromNvs();
    bool Fetch(nara_bootstrap_info_t *out);

    const std::string &api_url() const { return api_url_; }
    const std::string &mqtt_uri() const { return mqtt_uri_; }
    const std::string &mqtt_username() const { return mqtt_user_; }
    const std::string &mqtt_password() const { return mqtt_pass_; }
    const std::string &device_token() const { return device_token_; }

private:
    BootstrapClient() = default;

    std::string api_url_ = "";
    std::string mqtt_uri_ = "";
    std::string mqtt_user_ = "";
    std::string mqtt_pass_ = "";
    std::string device_token_ = "";
    bool initialized_ = false;
};

} // namespace nara
#endif
