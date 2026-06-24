#pragma once
#include "esp_log.h"
#include "esp_wifi.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

class WifiManager {
public:
  void connect();

  inline static int s_retry_num = 0;
  static const EventBits_t WIFI_CONNECTED_BIT = BIT1;

  inline static EventGroupHandle_t s_wifi_event_group = nullptr;

  static constexpr const char *TAG = "WifiManager";

  WifiManager();

  static void wait_until_connected();

private:
  /**
   *
   * Call back function that gets registered with esp32 internal FSA.
   * Essentially, we put all logic based on WIFI_EVENT_STA_DISCONNECTED
   * and then handle it custom.
   *
   * Everytime the WIFI_EVENT_STA_DISCONNECTED is encountered (as an event),
   * this function is called to take over and execution.
   *
   *
   * The function keeps retrying without respite, i.e., it
   * will keep retrying until it is able to establish connection
   * with the AP.
   */
  static void event_handler(void *arg, esp_event_base_t event_base,
                            int32_t event_id, void *event_data) {
    /// If we are disconnected, tell the driver to connect based
    /// on configuration set up and increase retry_num.
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
      xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
      esp_wifi_connect();
      s_retry_num++;
      ESP_LOGI(TAG, "Retrying connection to AP [%d]", s_retry_num);
    }

    /// Once connected, clean up the stale state and prep for next time
    /// we need to visit this function. This includes setting
    /// event group bit to WIFI_CONNECTED_BIT and retry_num to 0.
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
      ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
      ESP_LOGI(TAG, "Connection with AP established after %d tries.",
               s_retry_num);
      ESP_LOGI(TAG, "Got ip:" IPSTR, IP2STR(&event->ip_info.ip));
      s_retry_num = 0;
      xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
  }
};
