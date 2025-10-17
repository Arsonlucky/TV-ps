#ifndef WIFI_CONFIG_ESP32_H
#define WIFI_CONFIG_ESP32_H

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>

// Function declarations
bool setup_filesystem();
void start_ap_portal();
bool try_connect_sta();
void setup_wifi_ota();
void init_ota_service();
void handle_ota_updates();

extern WebServer server;
extern DNSServer dnsServer;
extern bool isApMode;

#endif // WIFI_CONFIG_ESP32_H
