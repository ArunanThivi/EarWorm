#include <Arduino.h>
#include <HTTPClient.h>

bool run_sync(HTTPClient& client);

bool handle_wifi_connection(String SSID, String Password, uint32_t timeout = 10000);