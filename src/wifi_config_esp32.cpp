#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include "web_interface.h"

// ==========================================================
// DEFINISI KONSTANTA GLOBAL
// ==========================================================
#define WIFI_CONFIG_FILE "/wifi_config.txt"
#define AP_SSID_DEFAULT "ESP32-Web"
#define AP_PASS_DEFAULT "webaccess"
#define CONFIG_TIMEOUT_MS 30000  // 30 seconds timeout for STA connection

// Inisialisasi Objek Global
WebServer server(80);
DNSServer dnsServer;
bool isApMode = false;

// Definition of WiFiSetup struct
struct WiFiSetup {
    String mode;
    String ssid;
    String password;
    String apSsid;
    String apPassword;
};

WiFiSetup read_wifi_setup() {
    WiFiSetup setup;
    File file = LittleFS.open(WIFI_CONFIG_FILE, "r");
    if (file) {
        while (file.available()) {
            String line = file.readStringUntil('\n');
            line.trim();
            if (line.startsWith("mode=")) setup.mode = line.substring(5);
            else if (line.startsWith("ssid=")) setup.ssid = line.substring(5);
            else if (line.startsWith("password=")) setup.password = line.substring(9);
            else if (line.startsWith("ap-ssid=")) setup.apSsid = line.substring(8);
            else if (line.startsWith("ap-password=")) setup.apPassword = line.substring(12);
        }
        file.close();
    }
    return setup;
}

// ==========================================================
// 1. FUNGSI UTILITY (FILE SYSTEM)
// ==========================================================

bool setup_filesystem() {
    if (!LittleFS.begin(true)) {  // true to format if mount fails
        Serial.println("[FS] Gagal Mount LittleFS. Mencoba Format...");
        return false;
    }
    Serial.println("[FS] LittleFS Berhasil diinisialisasi.");
    return true;
}

// ==========================================================
// 2. FUNGSI WEB SERVER (AP MODE)
// ==========================================================



void start_ap_portal() {
    Serial.println("[AP] Memulai AP Mode untuk konfigurasi...");
    WiFi.mode(WIFI_AP);
    isApMode = true;

    // Read saved AP SSID and password
    WiFiSetup setup = read_wifi_setup();
    String apSsid = setup.apSsid.length() > 0 ? setup.apSsid : AP_SSID_DEFAULT;
    String apPassword = setup.apPassword.length() > 0 ? setup.apPassword : AP_PASS_DEFAULT;

    WiFi.softAP(apSsid.c_str(), apPassword.c_str());

    Serial.print("[AP] SSID: ");
    Serial.print(apSsid);
    Serial.print(" | IP: ");
    Serial.println(WiFi.softAPIP());

    // Konfigurasi Captive Portal
    dnsServer.start(53, "*", WiFi.softAPIP());

    server.begin();
    Serial.println("[AP] Web server started on port 80");
}

// ==========================================================
// 3. FUNGSI KONEKSI DAN OTA UTAMA
// ==========================================================

bool try_connect_sta() {
    if (!LittleFS.exists(WIFI_CONFIG_FILE)) {
        Serial.println("[STA] Tidak ada kredensial tersimpan. Memulai AP Mode.");
        start_ap_portal();
        return false;
    }

    File file = LittleFS.open(WIFI_CONFIG_FILE, "r");
    if (!file) {
        Serial.println("[STA] Gagal membaca file kredensial. Memulai AP Mode.");
        start_ap_portal();
        return false;
    }

    String ssid = file.readStringUntil('\n');
    String password = file.readStringUntil('\n');
    file.close();
    ssid.trim();
    password.trim();

    Serial.printf("[STA] Mencoba koneksi ke: %s\n", ssid.c_str());
    WiFi.mode(WIFI_AP_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    // Loop Cepat untuk menunggu koneksi
    unsigned long start_time = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start_time < CONFIG_TIMEOUT_MS) {
        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n[STA] Koneksi Berhasil!");
        Serial.print("[STA] IP: ");
        Serial.println(WiFi.localIP());
        isApMode = false;
        return true;
    } else {
        Serial.println("\n[STA] Koneksi Gagal. Memulai AP Mode.");
        start_ap_portal();
        return false;
    }
}

void setup_wifi_ota() {
    if (!setup_filesystem()) {
        Serial.println("[FATAL] File System Gagal.");
    }

    // Read WiFi settings from unified config file
    WiFiSetup setup = read_wifi_setup();

    // Use defaults if custom AP SSID/pass not set
    if (setup.apSsid.length() == 0) setup.apSsid = AP_SSID_DEFAULT;
    if (setup.apPassword.length() == 0) setup.apPassword = AP_PASS_DEFAULT;

    if (setup.mode == "router") {
        // Try STA mode
        WiFi.mode(WIFI_STA);
        WiFi.disconnect();
        delay(100);
        WiFi.begin(setup.ssid.c_str(), setup.password.c_str());
        Serial.printf("[STA] Connecting to: %s\n", setup.ssid.c_str());
        unsigned long start_time = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start_time < CONFIG_TIMEOUT_MS) {
            delay(500);
            Serial.print(".");
        }
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("\n[STA] Connected!");
            Serial.print("[STA] IP: ");
            Serial.println(WiFi.localIP());
            isApMode = false;
        } else {
            Serial.println("\n[STA] Connection failed. Starting AP mode.");
            WiFi.mode(WIFI_AP);
            WiFi.softAP(setup.apSsid.c_str(), setup.apPassword.c_str());
            Serial.print("[AP] SSID: ");
            Serial.print(setup.apSsid);
            Serial.print(" | IP: ");
            Serial.println(WiFi.softAPIP());
            isApMode = true;
        }
    } else { // "hotspot" or missing mode
        WiFi.mode(WIFI_AP);
        WiFi.softAP(setup.apSsid.c_str(), setup.apPassword.c_str());
        Serial.print("[AP] SSID: ");
        Serial.print(setup.apSsid);
        Serial.print(" | IP: ");
        Serial.println(WiFi.softAPIP());
        isApMode = true;
    }

    // Show MAC Address
    Serial.println("\n==========================================");
    Serial.print("ESP32 MAC ADDRESS: ");
    Serial.println(WiFi.macAddress());
    Serial.println("==========================================");
}

void init_ota_service() {
    // Inisialisasi OTA
    String mac_address = WiFi.macAddress();
    mac_address.replace(":", "");
    String hostname = "esp32-" + mac_address.substring(mac_address.length() - 4);

    ArduinoOTA.setHostname(hostname.c_str());
    ArduinoOTA.setPassword("update");

    ArduinoOTA.onStart([]() { Serial.println("[OTA] Mulai..."); });
    ArduinoOTA.onEnd([]() { Serial.println("[OTA] Selesai! Rebooting..."); });
    ArduinoOTA.onError([](ota_error_t error) { Serial.printf("[OTA] Error[%u]\n", error); });

    ArduinoOTA.begin();
    Serial.printf("[OTA] Siap. Hostname: %s.local\n", hostname.c_str());
}


void handle_ota_updates() {
    ArduinoOTA.handle();
    server.handleClient();
    if (isApMode) {
        dnsServer.processNextRequest();
    }
}


