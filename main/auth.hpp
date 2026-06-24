#pragma once
#include "esp_log.h"
#include "esp_wifi.h"
#include "lwip/sockets.h"
struct HelloPacket {
  char device_id[32];
  char firmware_version[16];
};

struct __attribute__((packed)) ChallengePacket {
  uint8_t nonce[32];
  uint64_t timestamp;
  uint8_t signature[64];
};

struct __attribute__((packed)) ReplyPacket {
  char device_id[32];
  uint8_t signature[64];
};

class Authenticator {
public:
  static esp_err_t authenticate(const esp_ip4_addr_t &host_ip,
                                uint16_t host_port);

  static bool is_authenticated() { return is_auth; }

private:
  inline static bool is_auth = false;

  /// TCP does not guarantee a single logical "recieve" will be
  /// received in a single recv(), hence we must keep looping
  /// until we get the full recv length of the message and so on...
  static esp_err_t recv_exact(int sock, void *buf, size_t len) {
    uint8_t *ptr = static_cast<uint8_t *>(buf);
    size_t total = 0;

    while (total < len) {
      int n = recv(sock, ptr + total, len - total, 0);

      if (n <= 0) {
        ESP_LOGE(TAG, "recv failed: errno=%d", errno);
        return ESP_FAIL;
      }

      total += n;
    }

    return ESP_OK;
  }

  static constexpr const char *TAG = "Authenticator";

  /// Establishes a connection with the Pi's IP and socket
  /// exposed for authentication.
  ///
  /// ESP_OK -> Connection was established.
  /// ESP_FAIL -> Socket could not connect, or could not be created
  ///
  /// sock is then populated with the socket created.
  static esp_err_t establish_conn(const esp_ip4_addr_t host_ip,
                                  uint16_t host_port, int &sock) {

    struct sockaddr_in dest_addr;

    dest_addr.sin_addr.s_addr = host_ip.addr;
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(host_port);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
      ESP_LOGE(TAG, "Unable to create socket: errno %d", errno);
      return ESP_FAIL;
    }
    ESP_LOGI(TAG, "Socket created, connecting to " IPSTR ":%d",
             IP2STR(&host_ip), host_port);

    int ret = connect(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    if (ret != 0) {
      ESP_LOGE(TAG, "Socket unable to connect: errno %d", errno);
      close(sock);
      return ESP_FAIL;
    }
    ESP_LOGI(TAG, "Successfully connected");

    return ESP_OK;
  }
};
