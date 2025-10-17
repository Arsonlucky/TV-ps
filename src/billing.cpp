#include "billing.h"
#include <LittleFS.h>
#include <Arduino.h>
#include "mesh_server.h"

std::vector<BillingRecord> billingRecords;

void initBilling() {
    loadBillingData();
}

void updateBilling() {
    // Check for completed timers and save billing
    // This would be called in loop()
}

void saveBillingData(String deviceMac) {
    // Find the device and calculate billing
    for (auto& device : devices) {
        if (device.macAddress == deviceMac && device.timerStart > 0) {
            unsigned long duration = millis() - device.timerStart;
            float cost = calculateCost(duration);
            BillingRecord record = {deviceMac, device.timerStart, duration, cost};
            billingRecords.push_back(record);

            // Save to file (append mode)
            File file = LittleFS.open("/billing.txt", "a");
            if (file) {
                file.printf("%s,%lu,%lu,%.2f\n", deviceMac.c_str(), device.timerStart, duration, cost);
                file.close();
                Serial.printf("Billing saved to LittleFS: %s, duration: %lu ms, cost: %.2f\n", deviceMac.c_str(), duration, cost);
            } else {
                Serial.println("Failed to save billing data to LittleFS");
            }

            device.timerStart = 0; // Reset timer
            break;
        }
    }
}

void loadBillingData() {
    File file = LittleFS.open("/billing.txt", "r");
    if (file) {
        billingRecords.clear(); // Clear existing records
        while (file.available()) {
            String line = file.readStringUntil('\n');
            line.trim();
            if (line.length() > 0) {
                // Parse line: deviceMac,startTime,duration,cost
                int comma1 = line.indexOf(',');
                int comma2 = line.indexOf(',', comma1 + 1);
                int comma3 = line.indexOf(',', comma2 + 1);
                if (comma1 > 0 && comma2 > comma1 && comma3 > comma2) {
                    String deviceMac = line.substring(0, comma1);
                    unsigned long startTime = line.substring(comma1 + 1, comma2).toInt();
                    unsigned long duration = line.substring(comma2 + 1, comma3).toInt();
                    float cost = line.substring(comma3 + 1).toFloat();
                    BillingRecord record = {deviceMac, startTime, duration, cost};
                    billingRecords.push_back(record);
                }
            }
        }
        file.close();
        Serial.printf("Loaded %d billing records from LittleFS\n", billingRecords.size());
    } else {
        Serial.println("No billing data file found, starting fresh");
    }
}

float calculateCost(unsigned long duration) {
    // Simple cost calculation: $0.10 per minute
    return (duration / 60000.0) * 0.10;
}
