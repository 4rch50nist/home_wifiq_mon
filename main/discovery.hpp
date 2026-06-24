#include "esp_wifi.h"

class Discovery {

  esp_ip4_addr_t hostname_addr_ip4{};

public:
  static constexpr const char *TAG = "Discovery";
  /**
   * Discover hostname to connect to via
   * mDNS. Once done, the discovery occurs
   * only if an external dependency finds
   * the host incommunicado.
   */
  void discoverHostName();
  Discovery();

  /**
   * Get IP of Host
   */
  esp_ip4_addr_t getIp() const { return hostname_addr_ip4; }
};
