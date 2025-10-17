#ifndef MESH_SERVER_H
#define MESH_SERVER_H

#include <painlessMesh.h>
#include <vector>
#include <map>

// Struct to hold device information
struct DeviceInfo {
    uint32_t nodeId;
    String macAddress;
    String status; // "standby", "running", "disconnected"
    unsigned long lastSeen;
    unsigned long timerStart;
    unsigned long timerDuration;
};

extern std::vector<DeviceInfo> devices;
extern std::map<uint32_t, String> nodeToMac;

void initMeshServer(painlessMesh& mesh, const char* prefix, const char* password, uint16_t port);
void receivedCallback(uint32_t from, String &msg);
void newConnectionCallback(uint32_t nodeId);
void changedConnectionCallback();
void nodeTimeAdjustedCallback(int32_t offset);
void updateDeviceStatus();
void updateDeviceStatus(uint32_t nodeId, String status);
void sendTimerCommand(uint32_t nodeId, String command, unsigned long duration = 0);

#endif // MESH_SERVER_H
