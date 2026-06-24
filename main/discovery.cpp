#include "discovery.hpp"
#include "bootstrap_config.hpp"
#include "esp_log.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "mdns.h"
#include "wifi_man.hpp"

void Discovery::discoverHostName() {

  /// FIXME: This is costly asf. Takes ~1.1s per lookup
  /// Should either migrate to caching and then invalidation->discovery
  /// or see if we can squeeze (low chance.);
  


  ESP_LOGI(TAG, "Attempting to resolve hostname=%s", BootstrapConfig::HOSTNAME);

  /// Keep hoping for a connection.
  /// We have to establish connection with the
  /// host or else we have dangling nodes with
  /// no way to communicate.
  ///
  /// So for an ESP32 that cannot connect to its
  /// host, it really has no option but to keep trying
  /// Quite synonymous to how we need to keep hoping for
  /// Wifi.
  while (true) {

    /// no point trying to connect without internet
    /// sleep until the internet's connected.
    /// Once connected, then only move into
    /// mdns_query.
    WifiManager::wait_until_connected();

    esp_err_t err =
        mdns_query_a(BootstrapConfig::HOSTNAME, 2000, &hostname_addr_ip4);

    if (err == ESP_OK) {
      ESP_LOGI(TAG, "Resolved hostname=%s at IP Addr: %d.%d.%d.%d",
               BootstrapConfig::HOSTNAME, IP2STR(&hostname_addr_ip4));

      return;
    }
    ESP_LOGW(TAG, "Failed to resolve hostname=%s (%s), re-attempting...",
             BootstrapConfig::HOSTNAME, esp_err_to_name(err));

    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}

Discovery::Discovery() { ESP_ERROR_CHECK(mdns_init()); }
