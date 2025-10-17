#ifndef WEB_INTERFACE_H
#define WEB_INTERFACE_H

#include <WebServer.h>

extern WebServer server;

void initWebInterface(WebServer& server);
void handleRoot();
void handleSettings();
void handleWiFiSettings();
void handleScanNetworks();
void handleDeviceSetup();
void handleGetDevices();
void handleSaveDevices();
void handleSetupRent();
void handleSaveRentSettings();
void handleUpdateFirmware();
void handleStartTimer();
void handleSaveBilling();
String generateHomepageHTML();
String generateSettingsHTML();
String generateWiFiSettingsHTML();
String generateDeviceSetupHTML();
String generateSetupRentHTML();
String generateUpdateFirmwareHTML();

#endif // WEB_INTERFACE_H
