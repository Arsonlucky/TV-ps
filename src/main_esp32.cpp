#include <painlessMesh.h>
#include "wifi_config_esp32.h"  // ESP32 WiFi config with AP fallback
#include "mesh_server.h"
#include "web_interface.h"
#include "billing.h"

// Mesh configuration
#define MESH_PREFIX "MESH_SSID"
#define MESH_PASSWORD "MESH_PASSWORD"
#define MESH_PORT 5555

painlessMesh mesh;
Scheduler userScheduler; // For painlessMesh

void setup() {
  Serial.begin(115200);

  // 1. Setup WiFi with STA attempt and AP fallback
  setup_wifi_ota();

  // 2. Initialize web interface (always available)
  initWebInterface(server);

  // 3. Initialize OTA (only if STA connected)
  if (!isApMode) {
    init_ota_service();

    // 4. Initialize mesh as root (only if STA connected)
    initMeshServer(mesh, MESH_PREFIX, MESH_PASSWORD, MESH_PORT);

    // Initialize billing
    initBilling();

    Serial.println("ESP32 Mesh Server initialized");
  } else {
    Serial.println("ESP32 in AP Config Mode - Connect to AP to configure WiFi");
  }
}

void loop() {
  // Handle OTA updates (includes web server and DNS if in AP mode)
  handle_ota_updates();

  // Only run mesh and billing if connected to STA
  if (!isApMode) {
    mesh.update();
    updateBilling();
  }
}
