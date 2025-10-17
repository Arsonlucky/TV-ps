#include "wifi_config.h"
#include "learning.h"

// ==========================================================
// DEFINISI KONSTANTA GLOBAL
// ==========================================================
const char* OTA_HOST_PREFIX = "psku";
const char* OTA_PASSWORD = "update";

// Inisialisasi Objek Global
ESP8266WebServer server(80);
DNSServer dnsServer;
ESP8266HTTPUpdateServer httpUpdater;
std::vector<String> scannedSSIDs;
bool isApMode = false;

// ==========================================================
// 1. FUNGSI UTILITY (FILE SYSTEM & HTML)
// ==========================================================

bool setup_filesystem() {
    if (!LittleFS.begin()) {
        Serial.println("[FS] Gagal Mount LittleFS. Mencoba Format...");
        LittleFS.format();
        return LittleFS.begin();
    }
    Serial.println("[FS] LittleFS Berhasil diinisialisasi.");
    return true;
}

// Generator HTML dinamis dengan info MAC
String get_config_html() {
    String mac_addr = WiFi.macAddress();
    String current_ssid = LittleFS.exists(WIFI_CONFIG_FILE) ? "" : "[Belum Disimpan]";

    String ssidOptions = "";
    for (const String& ssid : scannedSSIDs) {
        ssidOptions += "<option value=\"" + ssid + "\">" + ssid + "</option>";
    }

    String html = R"raw(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width, initial-scale=1">
<title>WiFi Config Node</title><style>
body{font-family:Arial,sans-serif; text-align:center;}
input, select{width:90%; padding:10px; margin:5px; border:1px solid #ccc; border-radius:5px;}
button{background-color:#007bff; color:white; padding:10px 20px; border:none; border-radius:5px; cursor:pointer;}
.info-box{background-color:#f0f0f0; border-radius:8px; padding:10px; margin:15px auto; width:90%; text-align:left;}
.serial-monitor{background-color:#f8f9fa; border:1px solid #dee2e6; border-radius:5px; padding:10px; margin:15px auto; width:90%; height:200px; overflow-y:auto; font-family:monospace; font-size:12px; text-align:left;}
</style></head><body>
<h2>Konfigurasi WiFi Node</h2>
<div class="info-box">
  <h3>Info Perangkat</h3>
  <p><strong>MAC Address:</strong> %MAC_ADDRESS%</p>
  <p><strong>Status:</strong> Access Point Mode</p>
  <p><strong>IP Lokal:</strong> 192.168.4.1</p>
</div>
<form action="/save" method="post">
  <label>SSID Jaringan Lokal:</label><br>
  <select name="ssid">
    <option value="">Pilih SSID dari daftar</option>
    %SSID_OPTIONS%
  </select><br>
  <label>Password Jaringan Lokal:</label><br>
  <input type="password" name="pass" placeholder="Masukkan Password WiFi"><br>
  <button type="submit">Simpan & Restart</button>
</form>
<hr>
<h3>Update Firmware OTA</h3>
<form method='POST' action='/update' enctype='multipart/form-data'>
  <input type='file' name='update'>
  <input type='submit' value='Update'>
</form>
<hr>
<h3>IR Learning Control</h3>
<button id="toggleIRBtn" onclick="toggleIRLearning()">Start IR Learning</button>
<p id="irStatus">IR Learning: Inactive</p>
<button id="clearIRBtn" onclick="clearIRData()">Clear IR Data</button>
<hr>
<h3>Serial Monitor</h3>
<div class="serial-monitor" id="serialMonitor">Loading...</div>
<script>
function updateSerialMonitor() {
  fetch('/serial')
    .then(response => response.text())
    .then(data => {
      document.getElementById('serialMonitor').innerHTML = data.replace(/\n/g, '<br>');
      // Update IR status
      if (data.includes('IR Learning: Active')) {
        document.getElementById('toggleIRBtn').innerHTML = 'Stop IR Learning';
        document.getElementById('irStatus').innerHTML = 'IR Learning: Active';
      } else {
        document.getElementById('toggleIRBtn').innerHTML = 'Start IR Learning';
        document.getElementById('irStatus').innerHTML = 'IR Learning: Inactive';
      }
    })
    .catch(error => console.error('Error fetching serial data:', error));
}

function toggleIRLearning() {
  fetch('/toggle_ir')
    .then(response => response.text())
    .then(data => {
      console.log(data);
      updateSerialMonitor(); // Refresh status immediately
    })
    .catch(error => console.error('Error toggling IR learning:', error));
}

function clearIRData() {
  fetch('/clear_ir')
    .then(response => response.text())
    .then(data => {
      console.log(data);
      updateSerialMonitor(); // Refresh status immediately
    })
    .catch(error => console.error('Error clearing IR data:', error));
}

setInterval(updateSerialMonitor, 2000);
updateSerialMonitor();
</script>
</body></html>
)raw";
    html.replace("%MAC_ADDRESS%", mac_addr);
    html.replace("%SSID_OPTIONS%", ssidOptions);
    return html;
}

// ==========================================================
// 2. FUNGSI WEB SERVER (AP MODE)
// ==========================================================

void handle_root() {
    Serial.println("[WEB] Root page requested");
    server.send(200, "text/html", get_config_html());
}

void handle_save() {
    if (server.hasArg("ssid") && server.hasArg("pass")) {
        String ssid = server.arg("ssid");
        String password = server.arg("pass");

        File file = LittleFS.open(WIFI_CONFIG_FILE, "w");
        if (file) {
            file.println(ssid);
            file.println(password);
            file.close();
            Serial.println("[CONFIG] Kredensial disimpan. Restart...");
            server.send(200, "text/html", "<h1>Kredensial disimpan!</h1><p>Perangkat akan restart dalam 2 detik dan mencoba terhubung.</p>");
            delay(2000);
            ESP.restart();
        } else {
            server.send(500, "text/plain", "Gagal menyimpan ke File System.");
        }
    } else {
        server.send(400, "text/plain", "Data tidak lengkap.");
    }
}

void handle_serial() {
    String serialData = "";
    // Collect recent serial output (you might need to implement a buffer for this)
    // For now, just return some status info
    serialData += "WiFi Status: " + String(WiFi.status()) + "\n";
    serialData += "AP Mode: " + String(isApMode ? "Yes" : "No") + "\n";
    serialData += "IR Learning: " + String(isLearning ? "Active" : "Inactive") + "\n";
    if (learnedIRCode.length() > 0) {
        serialData += "Learned IR Code: " + learnedIRCode + "\n";
    }
    serialData += "Uptime: " + String(millis() / 1000) + " seconds\n";

    // Add IR data details
    if (currentIRData.protocol.length() > 0) {
        serialData += "\n--- IR Data ---\n";
        serialData += "Protocol: " + currentIRData.protocol + "\n";
        serialData += "Bits: " + String(currentIRData.bits) + "\n";
        serialData += "Hex Codes:\n";
        for (size_t i = 0; i < currentIRData.hexCodes.size(); i++) {
            serialData += String(i + 1) + ". 0x" + currentIRData.hexCodes[i] + "\n";
        }
    }

    server.send(200, "text/plain", serialData);
}

void handle_toggle_ir() {
    if (isLearning) {
        stop_ir_learning();
        server.send(200, "text/plain", "IR Learning Stopped");
    } else {
        start_ir_learning();
        server.send(200, "text/plain", "IR Learning Started");
    }
}

void handle_clear_ir() {
    clear_ir_data();
    server.send(200, "text/plain", "IR Data Cleared");
}



void start_ap_portal() {
    Serial.println("[AP] Gagal terhubung STA. Memulai AP Mode...");
    WiFi.mode(WIFI_AP);
    isApMode = true;

    // Scan nearby WiFi networks first
    Serial.println("[AP] Scanning nearby WiFi networks...");
    int n = WiFi.scanNetworks();
    scannedSSIDs.clear();
    for (int i = 0; i < n; ++i) {
        scannedSSIDs.push_back(WiFi.SSID(i));
        Serial.printf("[AP] Found SSID: %s\n", WiFi.SSID(i).c_str());
    }
    Serial.printf("[AP] Scan complete. Found %d networks.\n", n);

    WiFi.softAP(AP_SSID_DEFAULT, AP_PASS_DEFAULT);

    Serial.print("[AP] SSID: ");
    Serial.print(AP_SSID_DEFAULT);
    Serial.print(" | IP: ");
    Serial.println(WiFi.softAPIP());

    // Konfigurasi Captive Portal
    dnsServer.start(53, "*", WiFi.softAPIP());

    // Konfigurasi Rute Web Server
    server.on("/", handle_root);
    server.on("/save", HTTP_POST, handle_save);
    server.on("/serial", handle_serial);
    server.on("/toggle_ir", handle_toggle_ir);
    server.on("/clear_ir", handle_clear_ir);
    server.onNotFound([]() {
        Serial.println("[WEB] Not found, redirecting to root");
        server.send(200, "text/html", get_config_html());
    });

    server.begin();
    httpUpdater.setup(&server);
    Serial.println("[AP] Web server started on port 80");
}

// ==========================================================
// 3. FUNGSI KONEKSI DAN OTA UTAMA
// ==========================================================

bool try_connect_sta() {
    if (!LittleFS.exists(WIFI_CONFIG_FILE)) {
        Serial.println("[STA] Tidak ada kredensial tersimpan.");
        return false;
    }

    File file = LittleFS.open(WIFI_CONFIG_FILE, "r");
    if (!file) {
        Serial.println("[STA] Gagal membaca file kredensial.");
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
        Serial.println("\n[STA] Koneksi Gagal.");
        return false;
    }
}


void setup_wifi_ota() {
    // 1. Inisialisasi File System
    if (!setup_filesystem()) {
        Serial.println("[FATAL] File System Gagal. Memulai AP tanpa penyimpanan.");
    }
    
    // 2. Tampilkan MAC Address
    Serial.println("\n==========================================");
    Serial.print("NODE MAC ADDRESS: ");
    Serial.println(WiFi.macAddress());
    Serial.println("==========================================");
    
    // 3. Coba koneksi STA, jika gagal masuk AP Portal
    if (!try_connect_sta()) {
        start_ap_portal();
    }
}

void init_ota_service() {
    // Inisialisasi OTA hanya jika perangkat tidak sedang di AP Mode murni
    if (!isApMode) {
        String mac_address = WiFi.macAddress();
        mac_address.replace(":", "");
        String hostname = OTA_HOST_PREFIX + mac_address.substring(mac_address.length() - 4);

        ArduinoOTA.setHostname(hostname.c_str());
        ArduinoOTA.setPassword(OTA_PASSWORD);

        // ... (Konfigurasi Feedback OTA) ...
        ArduinoOTA.onStart([]() { Serial.println("[OTA] Mulai..."); });
        ArduinoOTA.onEnd([]() { Serial.println("[OTA] Selesai! Rebooting..."); });
        ArduinoOTA.onError([](ota_error_t error) { Serial.printf("[OTA] Error[%u]\n", error); });

        ArduinoOTA.begin();
        Serial.printf("[OTA] Siap. Hostname: %s.local\n", hostname.c_str());
    } else {
        Serial.println("[OTA] Dilewati. Sedang di Konfigurasi AP Mode.");
    }
}

void handle_ota_updates() {
    if (!isApMode) {
        ArduinoOTA.handle();
    }
    // Jika dalam AP Mode, Web Server dan DNS yang harus di-handle
    if (isApMode) {
        dnsServer.processNextRequest();
        server.handleClient();

    }
}
