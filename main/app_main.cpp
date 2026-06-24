#include "auth.hpp"
#include "discovery.hpp"
#include "freertos/task.h"
#include "wifi_man.hpp"
extern "C" void app_main() {
  WifiManager wifiman{};
  Discovery discovery{};

  wifiman.connect();
  discovery.discoverHostName();

  if (Authenticator::authenticate(discovery.getIp(), 8080) != ESP_OK) {
    ESP_LOGE("MAIN",
             "Could not complete authentication with Server. Try again");
  }
  ESP_LOGI("MAIN", "Completed authentication with Server:)");

  while (true) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
