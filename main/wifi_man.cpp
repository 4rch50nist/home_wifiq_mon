#include "wifi_man.hpp"
#include "bootstrap_config.hpp"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include <cstring>

/**
 *
 * Tries to connect to the Wifi.
 * It picks up the WIFI_SSD and
 * WIFI_PASS from BootStrapConfig.
 * Each connect triggers a clearing of WIFI_CONNECTED_BIT
 * so as to sanitize and treat stale state.
 *
 * This then triggers a fresh set of requests based on the event_handler
 * implementation in WifiManager.
 *
 */
void WifiManager::connect() {
  /// request connection to configured AP.
  esp_wifi_connect();

  wait_until_connected();

  /// Sleep until the connection is established.
  /// The bits are set by event_handler()

  ESP_LOGI(TAG, "Connected to ap SSID:%s", BootstrapConfig::WIFI_SSID);
}

/**
 *
 * Handles the single time initialisation of the Wifi stack.
 * ITS JOB IS TO SIMPLY INITIALISE THE
 * WIFI STACK so that WifiManager::connect() can be called safely and securely
 * and later on a WIFI_STA_DISCONNECTED event the event_handler() can be
 * dispatched safely and securely.
 *
 */
WifiManager::WifiManager() {

  ESP_LOGI(TAG, "Initialising Wifi");
  // Initialize NVS
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
      ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  if (CONFIG_LOG_MAXIMUM_LEVEL > CONFIG_LOG_DEFAULT_LEVEL) {

    /// If you only want to open more logs in the wifi module, you need to make
    /// the max level greater than the default level, and call
    /// esp_log_level_set() before esp_wifi_init() to improve the log level of
    /// the wifi module.
    esp_log_level_set("wifi", ESP_LOG_WARN);
  }

  ESP_LOGI(TAG, "ESP_WIFI_MODE_STA");

  /// Create a thread-safe shared state object
  /// that will store wifi related info.
  s_wifi_event_group = xEventGroupCreate();

  ESP_ERROR_CHECK(esp_netif_init());

  ESP_ERROR_CHECK(esp_event_loop_create_default());

  /// Create default wifi Station with config.
  esp_netif_create_default_wifi_sta();
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&cfg));

  /// Register the event_handler callback that fires on STA_DISCONNECTED
  /// directly from driver. No need to code the logic by ourselves.
  esp_event_handler_instance_t instance_any_id;
  esp_event_handler_instance_t instance_got_ip;
  ESP_ERROR_CHECK(esp_event_handler_instance_register(
      WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, &instance_any_id));
  ESP_ERROR_CHECK(esp_event_handler_instance_register(
      IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, &instance_got_ip));

  wifi_config_t wifi_config = {};
  strncpy(reinterpret_cast<char *>(wifi_config.sta.ssid),
          BootstrapConfig::WIFI_SSID, sizeof(wifi_config.sta.ssid));
  strncpy(reinterpret_cast<char *>(wifi_config.sta.password),
          BootstrapConfig::WIFI_PASS, sizeof(wifi_config.sta.password));

  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
  ESP_ERROR_CHECK(esp_wifi_start());

  ESP_LOGI(TAG, "Wifi Initailisation Finished.");
}

void WifiManager::wait_until_connected() {
  xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdFALSE,
                      portMAX_DELAY);
}
