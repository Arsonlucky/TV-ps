# TODO: Fix ESP32 STA Mode Switching Issue

- [x] Change main.cpp to include "wifi_config_esp32.h" instead of "wifi_config.h" for ESP32 compatibility.
- [x] Unify config file to "/wifi_config.txt" in wifi_config_esp32.cpp and read mode, ssid, password, apSsid, apPassword from it.
- [x] Modify setup_wifi_ota() to handle mode switching: for "router", try STA connection; if fails, start AP. Remove redundant try_connect_sta() call.
- [x] Ensure WiFi.disconnect() before switching modes.
