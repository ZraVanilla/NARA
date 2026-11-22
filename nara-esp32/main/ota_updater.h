#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Jalankan update firmware OTA (Over-The-Air) dari URL HTTP/HTTPS.
 * Jika berhasil, perangkat akan otomatis restart ke partisi baru.
 */
bool nara_ota_start_from_url(const char *url);

#ifdef __cplusplus
}
#endif
