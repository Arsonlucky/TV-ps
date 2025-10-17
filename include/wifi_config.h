#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>
#include <ESP8266HTTPUpdateServer.h>

// ==========================================================
// KONSTANTA WIFI MANAGER
// ==========================================================
#define CONFIG_TIMEOUT_MS 15000     // Batas waktu koneksi STA (15 detik)
#define AP_SSID_DEFAULT "SETUP_PS_NODE" // SSID default AP Mode
#define AP_PASS_DEFAULT "12345678"      // Password default AP Mode
#define WIFI_CONFIG_FILE "/config.txt"  // File kredensial

// ==========================================================
// PENGATURAN OTA
// ==========================================================
// Hostname unik akan diambil dari MAC Address perangkat.
extern const char* OTA_HOST_PREFIX;
extern const char* OTA_PASSWORD;

// ==========================================================
// DEKLARASI GLOBAL
// ==========================================================
// Deklarasi extern agar objek bisa diakses di semua file
extern ESP8266WebServer server;
extern DNSServer dnsServer;
extern std::vector<String> scannedSSIDs;
extern bool isApMode;

// ==========================================================
// PROTOTIPE FUNGSI
// ==========================================================

// Fungsi Koneksi & Kontrol Utama
void setup_wifi_ota();
void handle_wifi_config();
void init_ota_service();
void handle_ota_updates();

// Fungsi Internal Web Server
bool setup_filesystem();
bool try_connect_sta();
void start_ap_portal();
void handle_root(); // Menangani halaman utama WebConfig
void handle_save(); // Menangani penyimpanan kredensial
void handle_serial(); // Menangani request serial monitor
void handle_toggle_ir(); // Menangani toggle IR learning
void handle_clear_ir(); // Menangani clear IR data
String get_config_html(); // Generator HTML dengan info MAC

#endif // WIFI_CONFIG_H