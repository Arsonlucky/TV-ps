#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRutils.h>
#include <vector>
#include "learning.h"

// ===============================================
// PENGATURAN PIN
// D5 pada NodeMCU/D1 Mini = GPIO 14
// ===============================================

// Inisialisasi objek penerima IR
IRrecv irrecv(RECV_PIN); // This must match the extern in learning.h
decode_results results;

// Global variables for IR learning
bool isLearning = true; // Default to true for testing
String learnedIRCode = "";
IRData currentIRData;

// ===============================================
// FUNGSI INTI
// ===============================================

void init_ir_learning() {
    irrecv.enableIRIn(); // Aktifkan Receiver
    Serial.println("\n=========================================");
    Serial.println("IR LEARNING - GPIO 14 (D5) RECV");
    Serial.println("=========================================");
    Serial.println("Arahkan remote dan tekan tombol untuk mendapatkan kode.");
}

void handle_ir_learning() {
    if (isLearning && irrecv.decode(&results)) {
        Serial.println("--- Sinyal Diterima ---");
        Serial.print("Protokol: ");
        Serial.println(typeToString(results.decode_type));
        Serial.print("KODE HEXA (Data): 0x");
        if (results.decode_type != UNKNOWN) {
            Serial.println(results.value, HEX);
            learnedIRCode = String(results.value, HEX);
            currentIRData.hexCodes.push_back(learnedIRCode);
            // Set protocol and bits only once per learning session
            if (currentIRData.protocol == "") {
                currentIRData.protocol = typeToString(results.decode_type);
                currentIRData.bits = results.bits;
            }
        } else {
            Serial.println("UNKNOWN (Coba re-tekan)");
        }
        Serial.print("Bits: ");
        Serial.println(results.bits);
        irrecv.resume();
    }
}

void start_ir_learning() {
    isLearning = true;
    // Clear previous data
    currentIRData.protocol = "";
    currentIRData.bits = 0;
    currentIRData.hexCodes.clear();
    Serial.println("IR Learning started. Point remote and press button.");
}

void stop_ir_learning() {
    isLearning = false;
    Serial.println("IR Learning stopped.");
}

String get_learned_ir_code() {
    return learnedIRCode;
}

void send_ir_code(String code) {
    // IR sending not implemented to avoid interference with receiving
    Serial.println("IR sending disabled to prevent interference with learning.");
}

void clear_ir_data() {
    currentIRData.protocol = "";
    currentIRData.bits = 0;
    currentIRData.hexCodes.clear();
    Serial.println("IR data cleared.");
}
