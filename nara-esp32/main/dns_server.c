#include "dns_server.h"

#include <string.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"

static const char *TAG = "dns_server";

#define DNS_PORT 53
#define DNS_BUFFER_SIZE 512

static TaskHandle_t dns_task_handle = NULL;
static int dns_socket = -1;
static volatile bool dns_running = false;

static void dns_server_task(void *pvParameters) {
    uint8_t rx_buffer[DNS_BUFFER_SIZE];
    uint8_t tx_buffer[DNS_BUFFER_SIZE];
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);

    ESP_LOGI(TAG, "DNS Captive Portal aktif di port 53 (semua query diarahkan ke 192.168.4.1)");

    while (dns_running) {
        int rx_len = recvfrom(dns_socket, rx_buffer, sizeof(rx_buffer), 0,
                              (struct sockaddr *)&client_addr, &client_addr_len);

        if (rx_len < 0) {
            if (dns_running) {
                ESP_LOGD(TAG, "recvfrom error atau timeout");
            }
            continue;
        }

        // DNS header minimal 12 bytes
        if (rx_len < 12) {
            continue;
        }

        // Cek flag: jika bit QR (0x80) aktif, abaikan karena itu respon bukan query
        if (rx_buffer[2] & 0x80) {
            continue;
        }

        // Salin header DNS dan ubah flag menjadi respon
        memcpy(tx_buffer, rx_buffer, 12);

        // Flags: 0x8180 (Standard query response, No error)
        tx_buffer[2] = 0x81;
        tx_buffer[3] = 0x80;

        // QDCOUNT (tetap seperti query)
        // ANCOUNT = 1
        tx_buffer[6] = 0x00;
        tx_buffer[7] = 0x01;
        // NSCOUNT = 0
        tx_buffer[8] = 0x00;
        tx_buffer[9] = 0x00;
        // ARCOUNT = 0
        tx_buffer[10] = 0x00;
        tx_buffer[11] = 0x00;

        // Parse Question section
        int q_offset = 12;
        while (q_offset < rx_len && rx_buffer[q_offset] != 0) {
            uint8_t label_len = rx_buffer[q_offset];
            q_offset += label_len + 1;
        }

        if (q_offset >= rx_len) {
            continue; // Paket tidak valid
        }

        q_offset++; // Lewati label terminator 0x00
        q_offset += 4; // Lewati QTYPE (2 bytes) dan QCLASS (2 bytes)

        if (q_offset > rx_len || q_offset + 16 > DNS_BUFFER_SIZE) {
            continue;
        }

        // Salin pertanyaan ke buffer tx
        memcpy(tx_buffer + 12, rx_buffer + 12, q_offset - 12);

        // Tambah Answer Section: A Record ke 192.168.4.1
        int ans_offset = q_offset;
        // Name pointer ke QNAME (offset 12)
        tx_buffer[ans_offset++] = 0xC0;
        tx_buffer[ans_offset++] = 0x0C;
        // Type: 0x0001 (A record)
        tx_buffer[ans_offset++] = 0x00;
        tx_buffer[ans_offset++] = 0x01;
        // Class: 0x0001 (IN)
        tx_buffer[ans_offset++] = 0x00;
        tx_buffer[ans_offset++] = 0x01;
        // TTL: 60 detik (0x0000003C)
        tx_buffer[ans_offset++] = 0x00;
        tx_buffer[ans_offset++] = 0x00;
        tx_buffer[ans_offset++] = 0x00;
        tx_buffer[ans_offset++] = 0x3C;
        // Data length: 4 bytes
        tx_buffer[ans_offset++] = 0x00;
        tx_buffer[ans_offset++] = 0x04;
        // IP Address: 192.168.4.1
        tx_buffer[ans_offset++] = 192;
        tx_buffer[ans_offset++] = 168;
        tx_buffer[ans_offset++] = 4;
        tx_buffer[ans_offset++] = 1;

        // Kirim respon balik ke client
        sendto(dns_socket, tx_buffer, ans_offset, 0,
               (struct sockaddr *)&client_addr, client_addr_len);
    }

    if (dns_socket >= 0) {
        close(dns_socket);
        dns_socket = -1;
    }

    dns_task_handle = NULL;
    vTaskDelete(NULL);
}

esp_err_t dns_server_start(void) {
    if (dns_running) {
        return ESP_OK;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(DNS_PORT);

    dns_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (dns_socket < 0) {
        ESP_LOGE(TAG, "Gagal membuat socket DNS: errno %d", errno);
        return ESP_FAIL;
    }

    // Set socket receive timeout agar task bisa shutdown secara berkala
    struct timeval timeout = {
        .tv_sec = 2,
        .tv_usec = 0
    };
    setsockopt(dns_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    int ret = bind(dns_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    if (ret < 0) {
        ESP_LOGE(TAG, "Gagal bind socket DNS ke port 53: errno %d", errno);
        close(dns_socket);
        dns_socket = -1;
        return ESP_FAIL;
    }

    dns_running = true;
    BaseType_t task_ret = xTaskCreate(dns_server_task, "dns_server", 3584, NULL, 5, &dns_task_handle);
    if (task_ret != pdPASS) {
        ESP_LOGE(TAG, "Gagal membuat task DNS server");
        dns_running = false;
        close(dns_socket);
        dns_socket = -1;
        return ESP_FAIL;
    }

    return ESP_OK;
}

void dns_server_stop(void) {
    if (!dns_running) {
        return;
    }

    ESP_LOGI(TAG, "Menghentikan DNS server captive portal...");
    dns_running = false;

    if (dns_socket >= 0) {
        // Shutdown socket untuk unblock recvfrom jika sedang blocking
        shutdown(dns_socket, SHUT_RDWR);
        close(dns_socket);
        dns_socket = -1;
    }

    // Beri waktu task untuk exit dengan sendirinya
    int wait_count = 0;
    while (dns_task_handle != NULL && wait_count < 10) {
        vTaskDelay(pdMS_TO_TICKS(50));
        wait_count++;
    }

    if (dns_task_handle != NULL) {
        vTaskDelete(dns_task_handle);
        dns_task_handle = NULL;
    }

    ESP_LOGI(TAG, "DNS server captive portal dihentikan");
}
