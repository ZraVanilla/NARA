#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Memulai DNS Server mini (UDP port 53) untuk Captive Portal.
 * Semua query domain akan dijawab dengan IP SoftAP NARA (192.168.4.1).
 */
esp_err_t dns_server_start(void);

/**
 * @brief Menghentikan DNS Server mini dan menutup socket UDP.
 */
void dns_server_stop(void);

#ifdef __cplusplus
}
#endif
