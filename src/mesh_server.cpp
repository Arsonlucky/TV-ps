#include "mesh_server.h"
#include <Arduino.h>

std::vector<DeviceInfo> devices;
std::map<uint32_t, String> nodeToMac;

void initMeshServer(painlessMesh& mesh, const char* prefix, const char* password, uint16_t port) {
    mesh.init(prefix, password, port);
    mesh.onReceive(&receivedCallback);
    mesh.onNewConnection(&newConnectionCallback);
    mesh.onChangedConnections(&changedConnectionCallback);
    mesh.onNodeTimeAdjusted(&nodeTimeAdjustedCallback);
    mesh.setRoot(true); // Set as root
    mesh.setContainsRoot(true);
}

void receivedCallback(uint32_t from, String &msg) {
    Serial.printf("Received from %u: %s\n", from, msg.c_str());

    // Parse message (assuming JSON format: {"type":"status","status":"running"})
    if (msg.startsWith("{")) {
        // Simple parsing for demo
        if (msg.indexOf("\"status\"") != -1) {
            String status = msg.substring(msg.indexOf("\"status\":\"") + 10);
            status = status.substring(0, status.indexOf("\""));
            updateDeviceStatus(from, status);
        }
    }
}

void newConnectionCallback(uint32_t nodeId) {
    Serial.printf("New Connection: %u\n", nodeId);
    DeviceInfo newDevice = {nodeId, "", "standby", millis(), 0, 0};
    devices.push_back(newDevice);
}

void changedConnectionCallback() {
    Serial.println("Changed connections");
    updateDeviceStatus();
}

void nodeTimeAdjustedCallback(int32_t offset) {
    Serial.printf("Adjusted time. Offset = %d\n", offset);
}

void updateDeviceStatus() {
    // Mark disconnected devices
    for (auto& device : devices) {
        if (millis() - device.lastSeen > 30000) { // 30 seconds timeout
            device.status = "disconnected";
        }
    }
}

void updateDeviceStatus(uint32_t nodeId, String status) {
    for (auto& device : devices) {
        if (device.nodeId == nodeId) {
            device.status = status;
            device.lastSeen = millis();
            break;
        }
    }
}

void sendTimerCommand(uint32_t nodeId, String command, unsigned long duration) {
    String msg = "{\"command\":\"" + command + "\",\"duration\":" + String(duration) + "}";
    // mesh.sendSingle(nodeId, msg); // Will be called from main with the mesh instance
    Serial.printf("Sent to %u: %s\n", nodeId, msg.c_str());
}
