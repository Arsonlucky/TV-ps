#include "wifi_config_esp32.h"  // Semua konfigurasi nirkabel dan Web Server ada di sini
#include "remote.h"
#include <painlessMesh.h> // Library Mesh Network Anda

// Tambahkan pustaka utama Anda di sini (MESH, IR, Relay)
painlessMesh mesh;
TVRemote myRemote; // Declare the TVRemote object

void setup() {
  Serial.begin(115200);

  // 1. Inisialisasi IR Remote (for transmitting)
  myRemote.begin(); // Panggil inisialisasi IRsend

  // 2. Konfigurasi Wi-Fi (Termasuk Web Server jika gagal)
  setup_wifi_ota();

  // 3. Inisialisasi OTA (Hanya jika koneksi STA berhasil)
  init_ota_service();

  // 4. Logika Utama (Hanya jika STA berhasil)
  if (WiFi.status() == WL_CONNECTED) {
    // Inisialisasi MESH sebagai client
    mesh.init("MESH_SSID", "MESH_PASSWORD", 5555); // Ganti dengan SSID dan password mesh Anda
    mesh.onReceive(&receivedCallback);
    mesh.onNewConnection(&newConnectionCallback);
    mesh.onChangedConnections(&changedConnectionCallback);
    mesh.onNodeTimeAdjusted(&nodeTimeAdjustedCallback);
    pinMode(RELAY_PIN, OUTPUT);
  }
}

void loop() {
  // Wajib untuk Web Server, OTA, dan DNS Captive Portal
  handle_ota_updates();

  // Logika MESH dan Timer hanya berjalan jika sudah terhubung ke jaringan
  if (WiFi.status() == WL_CONNECTED) {
    mesh.update();
    // Handle timer logic here if needed
    delay(100);
  } else {
    // Jika dalam AP Config Mode, loop hanya menunggu input dari user
    delay(50);
  }
}

// Mesh callbacks (placeholders, implement as needed)
void receivedCallback(uint32_t from, String &msg) {
  Serial.printf("Received from %u msg=%s\n", from, msg.c_str());
}

void newConnectionCallback(uint32_t nodeId) {
  Serial.printf("New Connection, nodeId = %u\n", nodeId);
}

void changedConnectionCallback() {
  Serial.printf("Changed connections\n");
}

void nodeTimeAdjustedCallback(int32_t offset) {
  Serial.printf("Adjusted time %u. Offset = %d\n", mesh.getNodeTime(), offset);
}

