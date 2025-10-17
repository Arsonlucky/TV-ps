#include "web_interface.h"
#include "mesh_server.h"
#include <Arduino.h>
#include <LittleFS.h>
#include "billing.h"

WebServer* serverPtr = nullptr;

void handleSaveWiFi() {
    if (serverPtr->hasArg("mode")) {
        String mode = serverPtr->arg("mode");
        String ssid = serverPtr->arg("ssid");
        String password = serverPtr->arg("password");
        String apSsid = serverPtr->arg("ap-ssid");
        String apPassword = serverPtr->arg("ap-password");

        File file = LittleFS.open("/wifi_settings.txt", "w");
        if (file) {
            file.println("mode=" + mode);
            if (mode == "router") {
                file.println("ssid=" + ssid);
                file.println("password=" + password);
            } else {
                file.println("ap-ssid=" + apSsid);
                file.println("ap-password=" + apPassword);
            }
            file.close();
            Serial.println("WiFi settings saved: mode=" + mode);

            serverPtr->send(200, "text/plain", "WiFi settings saved successfully");
            delay(500);
            ESP.restart(); // Only restart, do not switch WiFi here
        } else {
            serverPtr->send(500, "text/plain", "Failed to save WiFi settings");
        }
    } else {
        serverPtr->send(400, "text/plain", "Missing WiFi mode");
    }
}


void initWebInterface(WebServer& srv) {
    serverPtr = &srv;

    // Routes
    srv.on("/", HTTP_GET, handleRoot);
    srv.on("/settings", HTTP_GET, handleSettings);
    srv.on("/wifi_config", HTTP_GET, handleWiFiSettings);
    srv.on("/scan_networks", HTTP_GET, handleScanNetworks);
    srv.on("/device_setup", HTTP_GET, handleDeviceSetup);
    srv.on("/update_firmware", HTTP_GET, handleUpdateFirmware);

    srv.on("/save_billing", HTTP_POST, handleSaveBilling);
    srv.on("/get_billing", HTTP_GET, []() {
        // Return billing records as JSON
        String json = "[";
        for (size_t i = 0; i < billingRecords.size(); i++) {
            json += "{";
            json += "\"deviceMac\":\"" + billingRecords[i].deviceMac + "\",";
            json += "\"startTime\":" + String(billingRecords[i].startTime) + ",";
            json += "\"duration\":" + String(billingRecords[i].duration) + ",";
            json += "\"cost\":" + String(billingRecords[i].cost, 2);
            json += "}";
            if (i < billingRecords.size() - 1) json += ",";
        }
        json += "]";
        serverPtr->send(200, "application/json", json);
    });
    srv.on("/start_timer", HTTP_POST, []() {
        if (serverPtr->hasArg("device") && serverPtr->hasArg("duration")) {
            String deviceMac = serverPtr->arg("device");
            int duration = serverPtr->arg("duration").toInt();
            // Start timer logic here
            Serial.println("Starting timer for device: " + deviceMac + " for " + String(duration) + " hours");
            serverPtr->send(200, "text/plain", "Timer started");
        } else {
            serverPtr->send(400, "text/plain", "Missing device or duration");
        }
    });
    srv.on("/stop_timer", HTTP_POST, []() {
        if (serverPtr->hasArg("device")) {
            String deviceMac = serverPtr->arg("device");
            // Stop timer logic here
            Serial.println("Stopping timer for device: " + deviceMac);
            serverPtr->send(200, "text/plain", "Timer stopped");
        } else {
            serverPtr->send(400, "text/plain", "Missing device");
        }
    });
    srv.on("/get_devices", HTTP_GET, handleGetDevices);
    srv.on("/save_devices", HTTP_POST, handleSaveDevices);
    srv.on("/setup_rent", HTTP_GET, handleSetupRent);
    srv.on("/save_rent_settings", HTTP_POST, handleSaveRentSettings);
    srv.on("/devices.json", HTTP_GET, []() {
        // Load devices from LittleFS to ensure we have the latest data
        File file = LittleFS.open("/devices.json", "r");
        if (file) {
            String devicesData = file.readString();
            file.close();
            serverPtr->send(200, "application/json", devicesData);
        } else {
            serverPtr->send(200, "application/json", "[]");
        }
    });
    srv.on("/save_wifi", HTTP_POST, handleSaveWiFi); // <-- Add this line

    srv.begin();
    Serial.println("Web interface initialized");
}

void handleRoot() {
    serverPtr->send(200, "text/html", generateHomepageHTML());
}



void handleSettings() {
    serverPtr->send(200, "text/html", generateSettingsHTML());
}

void handleWiFiSettings() {
    serverPtr->send(200, "text/html", generateWiFiSettingsHTML());
}

void handleScanNetworks() {
    int n = WiFi.scanNetworks();
    String json = "[";
    for (int i = 0; i < n; ++i) {
        if (i > 0) json += ",";
        json += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"signal\":" + String(WiFi.RSSI(i)) + ",\"encryption\":" + String(WiFi.encryptionType(i)) + "}";
    }
    json += "]";
    serverPtr->send(200, "application/json", json);
}

void handleDeviceSetup() {
    serverPtr->send(200, "text/html", generateDeviceSetupHTML());
}

void handleGetDevices() {
    // Load devices data from LittleFS
    File file = LittleFS.open("/devices.json", "r");
    if (file) {
        String devicesData = file.readString();
        file.close();
        serverPtr->send(200, "application/json", devicesData);
    } else {
        serverPtr->send(200, "application/json", "[]");
    }
}

void handleSaveDevices() {
    if (serverPtr->hasArg("plain")) {
        // Save devices data to LittleFS
        String devicesData = serverPtr->arg("plain");
        File file = LittleFS.open("/devices.json", "w");
        if (file) {
            file.print(devicesData);
            file.close();
            Serial.println("Devices saved to LittleFS: " + devicesData);
            serverPtr->send(200, "text/plain", "Devices saved successfully");
        } else {
            Serial.println("Failed to save devices to LittleFS");
            serverPtr->send(500, "text/plain", "Failed to save devices");
        }
    } else {
        serverPtr->send(400, "text/plain", "No data received");
    }
}

void handleSetupRent() {
    serverPtr->send(200, "text/html", generateSetupRentHTML());
}

void handleSaveRentSettings() {
    if (serverPtr->hasArg("cost_per_hour")) {
        String costPerHour = serverPtr->arg("cost_per_hour");
        // Save rent settings to LittleFS
        File file = LittleFS.open("/rent_settings.txt", "w");
        if (file) {
            file.println(costPerHour);
            file.close();
            Serial.println("Rent cost per hour saved to LittleFS: " + costPerHour);
            serverPtr->send(200, "text/plain", "Rent settings saved successfully");
        } else {
            Serial.println("Failed to save rent settings to LittleFS");
            serverPtr->send(500, "text/plain", "Failed to save rent settings");
        }
    } else {
        serverPtr->send(400, "text/plain", "Missing cost per hour");
    }
}

void handleUpdateFirmware() {
    serverPtr->send(200, "text/html", generateUpdateFirmwareHTML());
}



void handleSaveBilling() {
    if (serverPtr->hasArg("device")) {
        String deviceMac = serverPtr->arg("device");
        // Save billing data
        saveBillingData(deviceMac);
        serverPtr->send(200, "text/plain", "Billing saved");
    } else {
        serverPtr->send(400, "text/plain", "Missing device");
    }
}



String generateHomepageHTML() {
    String html = R"raw(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Mesh Server Monitor</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; color: #333; }
        .container { max-width: 1200px; margin: 0 auto; padding: 20px; }
        .header { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 20px; margin-bottom: 30px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); }
        .header h1 { color: #2c3e50; font-weight: 300; margin-bottom: 20px; text-align: center; }
        .tabs { display: flex; justify-content: center; gap: 10px; flex-wrap: wrap; }
        .tab-btn { background: linear-gradient(45deg, #95a5a6, #7f8c8d); border: none; color: white; padding: 12px 20px; border-radius: 25px; cursor: pointer; font-size: 14px; font-weight: 500; transition: all 0.3s ease; min-width: 120px; }
        .tab-btn:hover { transform: translateY(-2px); box-shadow: 0 4px 15px rgba(127, 140, 141, 0.4); }
        .tab-btn.active { background: linear-gradient(45deg, #3498db, #2980b9); box-shadow: 0 4px 15px rgba(52, 152, 219, 0.3); }
        .tab-content { display: none; }
        .tab-content.active { display: block; }
        .devices-grid { display: flex; flex-wrap: wrap; gap: 20px; margin-bottom: 30px; }
        .device-card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 20px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); transition: all 0.3s ease; display: flex; flex-direction: row; gap: 15px; align-items: center; min-width: 600px; }
        .device-card:hover { transform: translateY(-5px); box-shadow: 0 12px 40px rgba(0,0,0,0.15); }
        .device-card.standby { border-left: 5px solid #f39c12; }
        .device-card.running { border-left: 5px solid #27ae60; }
        .device-card.disconnected { border-left: 5px solid #e74c3c; }
        .device-card.renting { border-left: 5px solid #9b59b6; }
        .device-section { display: flex; flex-direction: column; gap: 5px; flex: 1; }
        .device-section.name { font-weight: 600; font-size: 18px; color: #2c3e50; text-align: center; }
        .device-section.status { text-align: center; }
        .device-status { display: inline-block; padding: 5px 12px; border-radius: 20px; font-size: 12px; font-weight: 500; }
        .standby .device-status { background: #f39c12; color: white; }
        .running .device-status { background: #27ae60; color: white; }
        .disconnected .device-status { background: #e74c3c; color: white; }
        .renting .device-status { background: #9b59b6; color: white; }
        .device-section.timer { text-align: center; }
        .timer-select { width: 100%; padding: 8px; border: 2px solid #e1e8ed; border-radius: 8px; font-size: 14px; transition: border-color 0.3s ease; }
        .timer-select:focus { outline: none; border-color: #3498db; }
        .device-section.action { display: flex; gap: 5px; justify-content: center; }
        .btn { background: linear-gradient(45deg, #3498db, #2980b9); border: none; color: white; padding: 8px 12px; border-radius: 20px; cursor: pointer; font-size: 12px; font-weight: 500; transition: all 0.3s ease; flex: 1; }
        .btn:hover { transform: translateY(-2px); box-shadow: 0 4px 15px rgba(52, 152, 219, 0.4); }
        .btn-stop { background: linear-gradient(45deg, #e74c3c, #c0392b); }
        .btn-stop:hover { box-shadow: 0 4px 15px rgba(231, 76, 60, 0.4); }
        .device-section.countdown { text-align: center; font-size: 20px; font-weight: 600; color: #3498db; }
        .device-section.billing { text-align: center; }
        .btn-total { background: linear-gradient(45deg, #f39c12, #e67e22); width: 100%; }
        .btn-total:hover { box-shadow: 0 4px 15px rgba(243, 156, 18, 0.4); }
        .total-modal { display: none; position: fixed; top: 0; left: 0; width: 100%; height: 100%; background: rgba(0,0,0,0.5); z-index: 1000; }
        .total-modal.show { display: flex; align-items: center; justify-content: center; }
        .total-modal-content { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 30px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); max-width: 400px; width: 90%; }
        .total-modal h3 { color: #2c3e50; margin-bottom: 20px; font-weight: 300; text-align: center; }
        .total-summary { margin-bottom: 20px; }
        .total-row { display: flex; justify-content: space-between; margin-bottom: 10px; padding: 5px 0; }
        .total-row.total { border-top: 2px solid #e1e8ed; padding-top: 15px; font-weight: 600; color: #27ae60; }
        .total-input { width: 100%; padding: 12px; border: 2px solid #e1e8ed; border-radius: 8px; font-size: 16px; margin-bottom: 20px; }
        .total-buttons { display: flex; gap: 10px; }
        .btn-modal { flex: 1; padding: 12px; border-radius: 8px; border: none; font-size: 16px; cursor: pointer; }
        .btn-confirm { background: linear-gradient(45deg, #27ae60, #2ecc71); color: white; }
        .btn-cancel { background: linear-gradient(45deg, #95a5a6, #7f8c8d); color: white; }

        .timer-form { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 20px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); }
        .form-group { margin-bottom: 15px; }
        .form-group label { display: block; margin-bottom: 5px; font-weight: 500; color: #2c3e50; }
        .form-group select { width: 100%; padding: 12px; border: 2px solid #e1e8ed; border-radius: 8px; font-size: 16px; transition: border-color 0.3s ease; }
        .form-group select:focus { outline: none; border-color: #3498db; }
        .btn { background: linear-gradient(45deg, #3498db, #2980b9); border: none; color: white; padding: 12px 30px; border-radius: 25px; cursor: pointer; font-size: 16px; font-weight: 500; box-shadow: 0 4px 15px rgba(52, 152, 219, 0.3); transition: all 0.3s ease; }
        .btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(52, 152, 219, 0.4); }
        .billing-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(400px, 1fr)); gap: 20px; margin-bottom: 30px; }
        .billing-card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 20px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); transition: all 0.3s ease; }
        .billing-card:hover { transform: translateY(-5px); box-shadow: 0 12px 40px rgba(0,0,0,0.15); }
        .billing-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 15px; }
        .billing-device { font-weight: 600; font-size: 16px; color: #2c3e50; }
        .billing-cost { font-size: 18px; font-weight: 600; color: #27ae60; }
        .billing-details { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-bottom: 15px; }
        .billing-item { text-align: center; }
        .billing-label { font-size: 12px; color: #7f8c8d; margin-bottom: 5px; text-transform: uppercase; letter-spacing: 0.5px; }
        .billing-value { font-size: 14px; font-weight: 500; color: #2c3e50; }
        .settings-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 20px; }
        .setting-card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 25px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); transition: all 0.3s ease; cursor: pointer; text-align: center; }
        .setting-card:hover { transform: translateY(-5px); box-shadow: 0 12px 40px rgba(0,0,0,0.15); }
        .setting-card h3 { color: #2c3e50; margin-bottom: 10px; font-weight: 500; }
        .setting-card p { color: #7f8c8d; font-size: 14px; line-height: 1.4; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>Device Monitoring</h1>
            <div class="tabs">
                <button class="tab-btn active" onclick="showTab('devices')">Devices</button>
                <button class="tab-btn" onclick="showTab('billing')">Billing</button>
                <button class="tab-btn" onclick="showTab('settings')">Settings</button>
            </div>
        </div>

        <!-- Devices Tab -->
        <div id="devices-tab" class="tab-content active">
            <div id="devices" class="devices-grid">
                <!-- Devices will be loaded here -->
            </div>
        </div>

        <!-- Billing Tab -->
        <div id="billing-tab" class="tab-content">
            <div class="billing-section">
                <h2 style="color: #2c3e50; margin-bottom: 20px; font-weight: 300;">Billing Report</h2>
                <div id="billing-records" class="billing-grid">
                    <!-- Billing records will be loaded here -->
                </div>
            </div>
        </div>

        <!-- Settings Tab -->
        <div id="settings-tab" class="tab-content">
            <div class="settings-grid">
                <div class="setting-card" onclick="window.location.href='/wifi_config'">
                    <h3>WiFi Configuration</h3>
                    <p>Configure WiFi settings and network connection</p>
                </div>
                <div class="setting-card" onclick="window.location.href='/device_setup'">
                    <h3>Device Setup</h3>
                    <p>Add and manage registered devices</p>
                </div>
                <div class="setting-card" onclick="window.location.href='/setup_rent'">
                    <h3>Rent Setup</h3>
                    <p>Configure rental pricing and settings</p>
                </div>
                <div class="setting-card" onclick="window.location.href='/update_firmware'">
                    <h3>Update Firmware</h3>
                    <p>Upload new firmware to the device</p>
                </div>
            </div>
        </div>

    </div>

    <!-- Total Modal -->
    <div id="totalModal" class="total-modal">
        <div class="total-modal-content">
            <h3 id="totalDeviceName">Device Total</h3>
            <div class="total-summary">
                <div class="total-row">
                    <span>Device:</span>
                    <span id="totalDeviceDisplay">-</span>
                </div>
                <div class="total-row">
                    <span>Duration:</span>
                    <span id="totalDuration">-</span>
                </div>
                <div class="total-row">
                    <span>Rental Cost:</span>
                    <span id="totalRentalCost">$-</span>
                </div>
                <div class="total-row">
                    <span>Additional Cost:</span>
                    <input type="number" id="additionalCost" class="total-input" placeholder="0.00" step="0.01" min="0">
                </div>
                <div class="total-row total">
                    <span>Total Amount:</span>
                    <span id="totalAmount">$-</span>
                </div>
            </div>
            <div class="total-buttons">
                <button class="btn-modal btn-confirm" onclick="confirmTotal()">Confirm Payment</button>
                <button class="btn-modal btn-cancel" onclick="closeTotalModal()">Cancel</button>
            </div>
        </div>
    </div>

    <script>
        function showTab(tabName) {
            // Hide all tab contents
            const tabContents = document.querySelectorAll('.tab-content');
            tabContents.forEach(content => content.classList.remove('active'));

            // Remove active class from all tab buttons
            const tabButtons = document.querySelectorAll('.tab-btn');
            tabButtons.forEach(btn => btn.classList.remove('active'));

            // Show selected tab content
            document.getElementById(tabName + '-tab').classList.add('active');

            // Add active class to clicked button
            event.target.classList.add('active');
        }

        function updateDevices() {
            fetch('/devices.json')
                .then(r => r.json())
                .then(data => {
                    let html = '';
                    data.forEach(d => {
                        let deviceMac = d.mac;
                        let deviceName = d.name;
                        let deviceIp = d.ip;
                        // Use device status from JSON, default to 'disconnected'
                        let statusClass = d.status ? d.status.toLowerCase() : 'disconnected';
                        let statusText = statusClass.charAt(0).toUpperCase() + statusClass.slice(1);

                        let remainingTime = Math.floor(Math.random() * 3600); // Demo
                        let totalCost = (remainingTime / 3600 * 2.50).toFixed(2);

                        let timerDisplay = '';
                        let timerControls = '';
                        let billingControls = '';

                        // Always show countdown and Total button, but grey out if disconnected/notconnected
                        if (statusClass === 'disconnected' || statusClass === 'notconnected') {
                            timerDisplay = `<div class="device-section countdown" style="color:#bbb;">${formatTime(remainingTime)}</div>`;
                            timerControls = `
                                <div class="device-section action">
                                    <button class="btn btn-stop" style="background: #ccc; color: #888; cursor: not-allowed;" disabled>Stop</button>
                                </div>
                            `;
                            billingControls = `<div class="device-section billing"><button class="btn btn-total" style="background: #ccc; color: #888; cursor: not-allowed;" disabled>Total</button></div>`;
                        } else {
                            timerDisplay = `<div class="device-section countdown">${formatTime(remainingTime)}</div>`;
                            timerControls = `
                                <div class="device-section action">
                                    <button class="btn btn-stop" onclick="stopTimer('${deviceMac}')">Stop</button>
                                </div>
                            `;
                            billingControls = `<div class="device-section billing"><button class="btn btn-total" onclick="showTotal('${deviceMac}', '${deviceName}', ${remainingTime}, ${totalCost})">Total</button></div>`;
                        }

                        html += `
                            <div class="device-card ${statusClass}">
                                <div class="device-section name">${deviceName}</div>
                                <div class="device-section status"><span class="device-status">${statusText}</span></div>
                                ${timerDisplay}
                                ${timerControls}
                                ${billingControls}
                            </div>
                        `;
                    });
                    document.getElementById('devices').innerHTML = html;
                })
                .catch(error => console.error('Error fetching devices:', error));
        }

        function showTotal(deviceMac, deviceName, remainingTime, totalCost) {
            const duration = formatDuration(remainingTime);
            const rentalCost = parseFloat(totalCost);
            const additionalCost = parseFloat(document.getElementById('additionalCost').value) || 0;
            const finalTotal = rentalCost + additionalCost;

            document.getElementById('totalDeviceName').textContent = deviceName;
            document.getElementById('totalDeviceDisplay').textContent = deviceName;
            document.getElementById('totalDuration').textContent = duration;
            document.getElementById('totalRentalCost').textContent = '$' + rentalCost.toFixed(2);
            document.getElementById('additionalCost').value = additionalCost.toFixed(2);
            document.getElementById('totalAmount').textContent = '$' + finalTotal.toFixed(2);

            document.getElementById('totalModal').classList.add('show');
        }

        function closeTotalModal() {
            document.getElementById('totalModal').classList.remove('show');
            document.getElementById('additionalCost').value = '0.00';
        }

        function confirmTotal() {
            const deviceName = document.getElementById('totalDeviceDisplay').textContent;
            const totalAmount = document.getElementById('totalAmount').textContent;
            alert(`Payment confirmed for ${deviceName}\nTotal Amount: ${totalAmount}\n\nThank you for your payment!`);
            closeTotalModal();
        }

        function formatDuration(seconds) {
            const hours = Math.floor(seconds / 3600);
            const minutes = Math.floor((seconds % 3600) / 60);
            return `${hours}h ${minutes}m`;
        }

        function formatTime(seconds) {
            let hours = Math.floor(seconds / 3600);
            let minutes = Math.floor((seconds % 3600) / 60);
            let secs = seconds % 60;
            return `${hours.toString().padStart(2, '0')}:${minutes.toString().padStart(2, '0')}:${secs.toString().padStart(2, '0')}`;
        }



        function stopTimer(deviceMac) {
            // Send stop timer request to server
            fetch('/stop_timer', {
                method: 'POST',
                headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                body: 'device=' + encodeURIComponent(deviceMac)
            })
            .then(response => response.text())
            .then result => {
                console.log('Timer stopped:', result);
                updateDevices(); // Refresh device list
            })
            .catch(error => {
                console.error('Error stopping timer:', error);
                alert('Failed to stop timer for device: ' + deviceMac);
            });
        }

        setInterval(updateDevices, 5000);
        updateDevices();

        function updateBilling() {
            fetch('/get_billing')
                .then(response => response.json())
                .then(data => {
                    let html = '';
                    if (data.length === 0) {
                        html = '<div style="text-align: center; color: #7f8c8d; font-size: 16px; padding: 40px;">No billing records yet</div>';
                    } else {
                        data.forEach(record => {
                            const startTime = new Date(record.startTime * 1000);
                            const durationHours = record.duration / 3600;
                            html += `
                                <div class="billing-card">
                                    <div class="billing-header">
                                        <div class="billing-device">Device ${record.deviceMac.slice(-4)}</div>
                                        <div class="billing-cost">$${record.cost.toFixed(2)}</div>
                                    </div>
                                    <div class="billing-details">
                                        <div class="billing-item">
                                            <div class="billing-label">Start Time</div>
                                            <div class="billing-value">${startTime.toLocaleString()}</div>
                                        </div>
                                        <div class="billing-item">
                                            <div class="billing-label">Duration</div>
                                            <div class="billing-value">${durationHours.toFixed(2)} hours</div>
                                        </div>
                                    </div>
                                </div>
                            `;
                        });
                    }
                    document.getElementById('billing-records').innerHTML = html;
                })
                .catch(error => console.error('Error fetching billing records:', error));
        }

        setInterval(updateBilling, 5000);
        updateBilling();


    </script>
</body>
</html>
)raw";
    return html;
}

String generateSettingsHTML() {
    String html = R"raw(
<!DOCTYPE html>
<html><head><title>Settings</title></head>
<body>
<h1>Settings</h1>
<form action="/save_settings" method="post">
    <label>Client MACs (comma separated):</label><br>
    <textarea name="macs" rows="5" cols="50"></textarea><br>
    <button type="submit">Save</button>
</form>
</body>
</html>
)raw";
    return html;
}

String generateWiFiSettingsHTML() {
    String html = R"raw(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>WiFi Settings</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; color: #333; }
        .container { max-width: 600px; margin: 0 auto; padding: 20px; }
        .back-btn { background: linear-gradient(45deg, #95a5a6, #7f8c8d); border: none; color: white; padding: 12px 20px; border-radius: 25px; cursor: pointer; font-size: 16px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(127, 140, 141, 0.3); transition: all 0.3s ease; }
        .back-btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(127, 140, 141, 0.4); }
        .card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 30px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); }
        .card h1 { color: #2c3e50; margin-bottom: 30px; font-weight: 300; text-align: center; }
        .mode-selection { margin-bottom: 30px; }
        .mode-option { display: flex; align-items: center; margin-bottom: 15px; }
        .mode-option input[type="radio"] { margin-right: 10px; transform: scale(1.2); }
        .mode-option label { font-weight: 500; cursor: pointer; }
        .form-group { margin-bottom: 20px; }
        .form-group label { display: block; margin-bottom: 8px; font-weight: 500; color: #2c3e50; }
        .form-group select { width: 100%; padding: 12px; border: 2px solid #e1e8ed; border-radius: 8px; font-size: 16px; transition: border-color 0.3s ease; background: white; }
        .form-group select:focus { outline: none; border-color: #3498db; }
        .form-group input { width: 100%; padding: 12px; border: 2px solid #e1e8ed; border-radius: 8px; font-size: 16px; transition: border-color 0.3s ease; }
        .form-group input:focus { outline: none; border-color: #3498db; }
        .btn { background: linear-gradient(45deg, #3498db, #2980b9); border: none; color: white; padding: 15px 30px; border-radius: 25px; cursor: pointer; font-size: 16px; font-weight: 500; width: 100%; box-shadow: 0 4px 15px rgba(52, 152, 219, 0.3); transition: all 0.3s ease; }
        .btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(52, 152, 219, 0.4); }
        .scan-btn { background: linear-gradient(45deg, #f39c12, #e67e22); margin-bottom: 20px; }
        .scan-btn:hover { box-shadow: 0 6px 20px rgba(243, 156, 18, 0.4); }
        .loading { display: inline-block; width: 20px; height: 20px; border: 3px solid #f3f3f3; border-top: 3px solid #3498db; border-radius: 50%; animation: spin 1s linear infinite; margin-right: 10px; }
        @keyframes spin { 0% { transform: rotate(0deg); } 100% { transform: rotate(360deg); } }
        .hidden { display: none; }
        .router-config, .hotspot-config { display: none; }
        .router-config.show, .hotspot-config.show { display: block; }
    </style>
</head>
<body>
    <div class="container">
        <button class="back-btn" onclick="window.history.back()">← Back</button>
        <div class="card">
            <h1>WiFi Configuration</h1>

            <div class="mode-selection">
                <div class="mode-option">
                    <input type="radio" id="mode-router" name="wifi-mode" value="router" checked>
                    <label for="mode-router">Connect to Router (Station Mode)</label>
                </div>
                <div class="mode-option">
                    <input type="radio" id="mode-hotspot" name="wifi-mode" value="hotspot">
                    <label for="mode-hotspot">Create Hotspot (Access Point Mode)</label>
                </div>
            </div>

            <div id="router-config" class="router-config show">
                <button type="button" class="btn scan-btn" onclick="scanNetworks()" id="scanBtn">
                    <span id="scanText">Scan for Networks</span>
                </button>
                <form action="/save_wifi" method="post" id="routerForm">
                    <input type="hidden" name="mode" value="router">
                    <div class="form-group">
                        <label for="ssid">Available Networks:</label>
                        <select id="ssid" name="ssid" required>
                            <option value="">Select a network...</option>
                        </select>
                    </div>
                    <div class="form-group">
                        <label for="password">Password:</label>
                        <input type="password" id="password" name="password" placeholder="Enter WiFi password (leave empty for open networks)">
                    </div>
                    <button type="submit" class="btn">Connect to Router</button>
                </form>
            </div>

            <div id="hotspot-config" class="hotspot-config">
                <form action="/save_wifi" method="post" id="hotspotForm">
                    <input type="hidden" name="mode" value="hotspot">
                    <div class="form-group">
                        <label for="ap-ssid">Hotspot Name (SSID):</label>
                        <input type="text" id="ap-ssid" name="ap-ssid" required placeholder="e.g., MyESP32Hotspot">
                    </div>
                    <div class="form-group">
                        <label for="ap-password">Password:</label>
                        <input type="password" id="ap-password" name="ap-password" placeholder="Leave empty for open hotspot">
                    </div>
                    <button type="submit" class="btn">Create Hotspot</button>
                </form>
            </div>
        </div>
    </div>

    <script>
        // Remember last selected mode using localStorage
        window.addEventListener('DOMContentLoaded', function() {
            const modeRouter = document.getElementById('mode-router');
            const modeHotspot = document.getElementById('mode-hotspot');
            const routerConfig = document.getElementById('router-config');
            const hotspotConfig = document.getElementById('hotspot-config');

            // Restore last selection
            const lastMode = localStorage.getItem('wifi-mode') || 'router';
            if (lastMode === 'router') {
                modeRouter.checked = true;
                routerConfig.classList.add('show');
                hotspotConfig.classList.remove('show');
            } else {
                modeHotspot.checked = true;
                routerConfig.classList.remove('show');
                hotspotConfig.classList.add('show');
            }

            // Save selection on change
            document.querySelectorAll('input[name="wifi-mode"]').forEach(radio => {
                radio.addEventListener('change', function() {
                    localStorage.setItem('wifi-mode', this.value);
                    if (this.value === 'router') {
                        routerConfig.classList.add('show');
                        hotspotConfig.classList.remove('show');
                    } else {
                        routerConfig.classList.remove('show');
                        hotspotConfig.classList.add('show');
                    }
                });
            });
        });

        function scanNetworks() {
            const scanBtn = document.getElementById('scanBtn');
            const scanText = document.getElementById('scanText');
            const ssidSelect = document.getElementById('ssid');

            scanBtn.disabled = true;
            scanText.innerHTML = '<div class="loading"></div>Scanning...';

            fetch('/scan_networks')
                .then(response => response.json())
                .then(data => {
                    networks = data;
                    updateNetworkList();
                    scanBtn.disabled = false;
                    scanText.textContent = 'Scan Complete - Found ' + networks.length + ' networks';
                })
                .catch(error => {
                    console.error('Error scanning networks:', error);
                    scanBtn.disabled = false;
                    scanText.textContent = 'Scan Failed - Try Again';
                });
        }

        function updateNetworkList() {
            const ssidSelect = document.getElementById('ssid');
            ssidSelect.innerHTML = '<option value="">Select a network...</option>';

            networks.forEach(network => {
                const option = document.createElement('option');
                option.value = network.ssid;
                option.textContent = network.ssid;
                ssidSelect.appendChild(option);
            });
        }

        // Auto-scan on page load
        window.addEventListener('load', function() {
            scanNetworks();
        });
    </script>
</body>
</html>
)raw";
    return html;
}

String generateDeviceSetupHTML() {
    String html = R"raw(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Device Setup</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; color: #333; }
        .container { max-width: 1000px; margin: 0 auto; padding: 20px; }
        .back-btn { background: linear-gradient(45deg, #95a5a6, #7f8c8d); border: none; color: white; padding: 12px 20px; border-radius: 25px; cursor: pointer; font-size: 16px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(127, 140, 141, 0.3); transition: all 0.3s ease; }
        .back-btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(127, 140, 141, 0.4); }
        .header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 30px; }
        .add-btn { background: linear-gradient(45deg, #27ae60, #2ecc71); border: none; color: white; padding: 15px 25px; border-radius: 25px; cursor: pointer; font-size: 16px; font-weight: 500; box-shadow: 0 4px 15px rgba(39, 174, 96, 0.3); transition: all 0.3s ease; }
        .add-btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(39, 174, 96, 0.4); }
        .devices-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 20px; margin-bottom: 30px; }
        .device-card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 20px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); transition: all 0.3s ease; position: relative; }
        .device-card:hover { transform: translateY(-5px); box-shadow: 0 12px 40px rgba(0,0,0,0.15); }
        .device-name { font-weight: 600; font-size: 18px; margin-bottom: 10px; color: #2c3e50; }
        .device-mac { font-size: 14px; color: #7f8c8d; margin-bottom: 5px; }
        .device-ip { font-size: 14px; color: #7f8c8d; }
        .delete-btn { position: absolute; top: 10px; right: 10px; background: linear-gradient(45deg, #e74c3c, #c0392b); border: none; color: white; width: 30px; height: 30px; border-radius: 50%; cursor: pointer; font-size: 16px; display: flex; align-items: center; justify-content: center; box-shadow: 0 2px 10px rgba(231, 76, 60, 0.3); transition: all 0.3s ease; }
        .delete-btn:hover { transform: scale(1.1); box-shadow: 0 4px 15px rgba(231, 76, 60, 0.4); }
        .modal { display: none; position: fixed; top: 0; left: 0; width: 100%; height: 100%; background: rgba(0,0,0,0.5); z-index: 1000; }
        .modal.show { display: flex; align-items: center; justify-content: center; }
        .modal-content { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 30px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); max-width: 500px; width: 90%; }
        .modal h2 { color: #2c3e50; margin-bottom: 20px; font-weight: 300; text-align: center; }
        .form-group { margin-bottom: 20px; }
        .form-group label { display: block; margin-bottom: 8px; font-weight: 500; color: #2c3e50; }
        .form-group input { width: 100%; padding: 12px; border: 2px solid #e1e8ed; border-radius: 8px; font-size: 16px; transition: border-color 0.3s ease; }
        .form-group input:focus { outline: none; border-color: #3498db; }
        .modal-buttons { display: flex; gap: 15px; margin-top: 30px; }
        .btn { background: linear-gradient(45deg, #3498db, #2980b9); border: none; color: white; padding: 12px 25px; border-radius: 25px; cursor: pointer; font-size: 16px; font-weight: 500; flex: 1; box-shadow: 0 4px 15px rgba(52, 152, 219, 0.3); transition: all 0.3s ease; }
        .btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(52, 152, 219, 0.4); }
        .btn-cancel { background: linear-gradient(45deg, #95a5a6, #7f8c8d); }
        .btn-cancel:hover { box-shadow: 0 6px 20px rgba(127, 140, 141, 0.4); }
        .empty-state { text-align: center; color: #7f8c8d; font-size: 18px; margin: 50px 0; }
    </style>
</head>
<body>
    <div class="container">
        <button class="back-btn" onclick="window.history.back()">← Back</button>

        <div class="header">
            <h1 style="color: #2c3e50; font-weight: 300;">Device Setup</h1>
            <button class="add-btn" onclick="showAddDeviceModal()">+ Add Device</button>
        </div>

        <div id="devices" class="devices-grid">
            <!-- Devices will be loaded here -->
        </div>
    </div>

    <!-- Add Device Modal -->
    <div id="addDeviceModal" class="modal">
        <div class="modal-content">
            <h2>Add New Device</h2>
            <form id="addDeviceForm">
                <div class="form-group">
                    <label for="deviceName">Device Name:</label>
                    <input type="text" id="deviceName" name="deviceName" required placeholder="e.g., Living Room TV">
                </div>
                <div class="form-group">
                    <label for="deviceMac">MAC Address:</label>
                    <input type="text" id="deviceMac" name="deviceMac" required placeholder="AA:BB:CC:DD:EE:FF" pattern="^([0-9A-Fa-f]{2}[:-]){5}([0-9A-Fa-f]{2})$">
                </div>
                <div class="form-group">
                    <label for="deviceIp">IP Address (Optional):</label>
                    <input type="text" id="deviceIp" name="deviceIp" placeholder="192.168.1.100">
                </div>
                <div class="modal-buttons">
                    <button type="button" class="btn btn-cancel" onclick="hideAddDeviceModal()">Cancel</button>
                    <button type="submit" class="btn">Save Device</button>
                </div>
            </form>
        </div>
    </div>

    <script>
        let devices = [];

        function loadDevices() {
            fetch('/get_devices')
                .then(response => response.json())
                .then(data => {
                    devices = data;
                    renderDevices();
                })
                .catch(error => console.error('Error loading devices:', error));
        }

        function renderDevices() {
            const container = document.getElementById('devices');
            if (devices.length === 0) {
                container.innerHTML = '<div class="empty-state">No devices configured yet.<br>Click "Add Device" to get started.</div>';
                return;
            }

            container.innerHTML = devices.map((device, index) => `
                <div class="device-card">
                    <button class="delete-btn" onclick="deleteDevice(${index})">×</button>
                    <div class="device-name">${device.name}</div>
                    <div class="device-mac">MAC: ${device.mac}</div>
                    ${device.ip ? `<div class="device-ip">IP: ${device.ip}</div>` : ''}
                </div>
            `).join('');
        }

        function showAddDeviceModal() {
            document.getElementById('addDeviceModal').classList.add('show');
            document.getElementById('deviceName').focus();
        }

        function hideAddDeviceModal() {
            document.getElementById('addDeviceModal').classList.remove('show');
            document.getElementById('addDeviceForm').reset();
        }

        function deleteDevice(index) {
            if (confirm('Are you sure you want to delete this device?')) {
                devices.splice(index, 1);
                saveDevices();
                renderDevices();
            }
        }

        function saveDevices() {
            fetch('/save_devices', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(devices)
            })
            .then(response => response.text())
            .then(result => console.log('Devices saved:', result))
            .catch(error => console.error('Error saving devices:', error));
        }

        document.getElementById('addDeviceForm').addEventListener('submit', function(e) {
            e.preventDefault();
            const formData = new FormData(e.target);
            const newDevice = {
                name: formData.get('deviceName'),
                mac: formData.get('deviceMac').toUpperCase(),
                ip: formData.get('deviceIp') || null
            };

            // Check for duplicate MAC
            if (devices.some(d => d.mac === newDevice.mac)) {
                alert('A device with this MAC address already exists!');
                return;
            }

            devices.push(newDevice);
            saveDevices();
            renderDevices();
            hideAddDeviceModal();
        });

        // Load devices on page load
        window.addEventListener('load', loadDevices);
    </script>
</body>
</html>
)raw";
    return html;
}

String generateSetupRentHTML() {
    String html = R"raw(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Rent Setup</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; color: #333; }
        .container { max-width: 600px; margin: 0 auto; padding: 20px; }
        .back-btn { background: linear-gradient(45deg, #95a5a6, #7f8c8d); border: none; color: white; padding: 12px 20px; border-radius: 25px; cursor: pointer; font-size: 16px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(127, 140, 141, 0.3); transition: all 0.3s ease; }
        .back-btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(127, 140, 141, 0.4); }
        .card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 30px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); }
        .card h1 { color: #2c3e50; margin-bottom: 30px; font-weight: 300; text-align: center; }
        .form-group { margin-bottom: 20px; }
        .form-group label { display: block; margin-bottom: 8px; font-weight: 500; color: #2c3e50; }
        .form-group input { width: 100%; padding: 12px; border: 2px solid #e1e8ed; border-radius: 8px; font-size: 16px; transition: border-color 0.3s ease; }
        .form-group input:focus { outline: none; border-color: #3498db; }
        .btn { background: linear-gradient(45deg, #3498db, #2980b9); border: none; color: white; padding: 15px 30px; border-radius: 25px; cursor: pointer; font-size: 16px; font-weight: 500; width: 100%; box-shadow: 0 4px 15px rgba(52, 152, 219, 0.3); transition: all 0.3s ease; }
        .btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(52, 152, 219, 0.4); }
    </style>
</head>
<body>
    <div class="container">
        <button class="back-btn" onclick="window.history.back()">← Back</button>
        <div class="card">
            <h1>Rent Setup</h1>
            <form action="/save_rent_settings" method="post">
                <div class="form-group">
                    <label for="cost_per_hour">Cost per Hour ($):</label>
                    <input type="number" id="cost_per_hour" name="cost_per_hour" step="0.01" min="0" required placeholder="e.g., 2.50">
                </div>
                <button type="submit" class="btn">Save Rent Settings</button>
            </form>
        </div>
    </div>
</body>
</html>
)raw";
    return html;
}

String generateUpdateFirmwareHTML() {
    String html = R"raw(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Update Firmware</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; color: #333; }
        .container { max-width: 600px; margin: 0 auto; padding: 20px; }
        .back-btn { background: linear-gradient(45deg, #95a5a6, #7f8c8d); border: none; color: white; padding: 12px 20px; border-radius: 25px; cursor: pointer; font-size: 16px; margin-bottom: 20px; box-shadow: 0 4px 15px rgba(127, 140, 141, 0.3); transition: all 0.3s ease; }
        .back-btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(127, 140, 141, 0.4); }
        .card { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 30px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); }
        .card h1 { color: #2c3e50; margin-bottom: 30px; font-weight: 300; text-align: center; }
        .form-group { margin-bottom: 20px; }
        .form-group label { display: block; margin-bottom: 8px; font-weight: 500; color: #2c3e50; }
        .file-input { width: 100%; padding: 12px; border: 2px solid #e1e8ed; border-radius: 8px; background: white; transition: border-color 0.3s ease; }
        .file-input:focus { outline: none; border-color: #3498db; }
        .btn { background: linear-gradient(45deg, #e74c3c, #c0392b); border: none; color: white; padding: 15px 30px; border-radius: 25px; cursor: pointer; font-size: 16px; font-weight: 500; width: 100%; box-shadow: 0 4px 15px rgba(231, 76, 60, 0.3); transition: all 0.3s ease; }
        .btn:hover { transform: translateY(-2px); box-shadow: 0 6px 20px rgba(231, 76, 60, 0.4); }
        .warning { background: rgba(243, 156, 18, 0.1); border: 1px solid #f39c12; border-radius: 8px; padding: 15px; margin-bottom: 20px; }
        .warning p { margin: 0; color: #e67e22; font-weight: 500; }
    </style>
</head>
<body>
    <div class="container">
        <button class="back-btn" onclick="window.history.back()">← Back</button>
        <div class="card">
            <h1>Firmware Update</h1>
            <div class="warning">
                <p>⚠️ Warning: Firmware update will restart the device. Make sure you have a stable connection.</p>
            </div>
            <form method="POST" action="/update" enctype="multipart/form-data">
                <div class="form-group">
                    <label for="update">Select Firmware File (.bin):</label>
                    <input type="file" id="update" name="update" accept=".bin" class="file-input" required>
                </div>
                <button type="submit" class="btn">Update Firmware</button>
            </form>
        </div>
    </div>
</body>
</html>
)raw";
    return html;
}


