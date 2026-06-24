#include "auth.hpp"
#include "bootstrap_config.hpp"
#include "esp_log.h"
#include "esp_mac.h"
#include "monocypher-ed25519.h"

esp_err_t Authenticator::authenticate(const esp_ip4_addr_t &host_ip,
                                      uint16_t host_port) {
  int sock;
  esp_err_t err = establish_conn(host_ip, host_port, sock);

  if (err == ESP_FAIL)
    return ESP_FAIL;

  /// Step1: Send a Hello message to the Server.
  HelloPacket hpkt{};
  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  snprintf(hpkt.device_id, sizeof hpkt.device_id,
           "esp32-node-%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2],
           mac[3], mac[4], mac[5]);
  strncpy(hpkt.firmware_version, BootstrapConfig::FIRMWARE_VERSION,
          sizeof(hpkt.firmware_version));
  ESP_LOGI(TAG, "Generated device-id=%s", hpkt.device_id);
  ssize_t sent = send(sock, &hpkt, sizeof(hpkt), 0);

  if (sent < 0) {
    ESP_LOGE(TAG, "Failed to send hello packet: errno=%d", errno);
    close(sock);
    return ESP_FAIL;
  }
  ESP_LOGI(TAG, "Sent Hello Packet: %d bytes", (int)sent);

  /// Step2: Receive the Challenge Packet and
  /// verify the integrity of the packet
  /// + sender via burnt SERVER_PK
  ESP_LOGI(TAG, "Challenge Packet Size:%ld", sizeof(ChallengePacket));
  ChallengePacket cpkt{};
  if (recv_exact(sock, &cpkt, sizeof(cpkt)) != ESP_OK) {
    ESP_LOGE(TAG, "Could not receive Challenge Packet. Please try again");
    return ESP_FAIL;
  }

  ESP_LOGI(TAG,
           "Received Challenge Packet. Proceeding to authenticate sender...");
  int ret = crypto_ed25519_check(cpkt.signature, BootstrapConfig::SERVER_PK,
                                 reinterpret_cast<uint8_t *>(&cpkt),
                                 sizeof(cpkt) - sizeof(cpkt.signature));

  if (ret == 0) {
    ESP_LOGI(TAG,
             "Authenticated sender. Proceeding to fulfil self-authentication");
  } else {
    ESP_LOGE(TAG, "Signture of sender not authenticated ");
    return ESP_FAIL;
  }

  /// Step 3: Communicate back with signed(nonce || timestamp || device_id)
  ReplyPacket rpkt{};
  memcpy(rpkt.device_id, hpkt.device_id, sizeof rpkt.device_id);

  uint8_t secret_key[64], public_key[32];
  uint8_t seed[32];
  memcpy(seed, BootstrapConfig::ESP_SEED, sizeof seed);
  crypto_ed25519_key_pair(secret_key, public_key, seed);

  struct __attribute__((packed)) {
    uint8_t nonce[32];
    uint64_t timestamp;
    uint8_t device_id[32];
  } signed_data;

  memcpy(&signed_data, &cpkt, sizeof(cpkt) - sizeof(cpkt.signature));

  memcpy(signed_data.device_id, hpkt.device_id, sizeof(signed_data.device_id));

  crypto_ed25519_sign(rpkt.signature, secret_key,
                      reinterpret_cast<const uint8_t *>(&signed_data),
                      sizeof(signed_data));

  sent = send(sock, &rpkt, sizeof(rpkt), 0);

  /// Wipe from memory. Not critical, but I guess
  /// good programming habits dont hurt?
  crypto_wipe(secret_key, sizeof(secret_key));
  crypto_wipe(seed, sizeof(seed));
  if (sent < 0) {
    ESP_LOGE(TAG, "Failed to send hello packet: errno=%d", errno);
    close(sock);
    return ESP_FAIL;
  }
  ESP_LOGI(TAG, "Sent Reply Packet: %d bytes", (int)sent);

  /// Did I pass?
  uint8_t did_I_pass;
  if (recv_exact(sock, &did_I_pass, sizeof(did_I_pass)) != ESP_OK) {
    ESP_LOGE(TAG, "Failed to receive auth result");
    close(sock);
    return ESP_FAIL;
  }

  return did_I_pass ? ESP_OK : ESP_FAIL;
}
