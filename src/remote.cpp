#include "remote.h"

// Deklarasikan objek IRsend di sini agar hanya dapat diakses di file ini
IRsend irsend(kIrLedPin);

// Fungsi internal untuk mengirim sinyal (Bisa dipanggil dari fungsi publik)
void kirimSinyalIR(uint64_t data) {
    // Pastikan Anda menggunakan protokol yang benar! (Contoh: sendNEC)
    irsend.sendNEC(data, kTCLBits);
    // Tambahkan delay yang diperlukan jika ada (misalnya 50ms)
    delay(50);
}


// --- Implementasi Class TVRemote (Pilihan 1) ---
void TVRemote::begin() {
    irsend.begin();
    Serial.println("IRsend initialized.");
}

void TVRemote::sendCommand(String commandName) {
    if (commandName == "POWER") {
        kirimSinyalIR(kPowerToggle);
        Serial.println("Sent POWER command.");
    } else if (commandName == "MENU") {
        kirimSinyalIR(kMenu);
        Serial.println("Sent MENU command.");
    } 
    // Tambahkan logika untuk perintah lainnya di sini
    else if (commandName == "UP") {
        kirimSinyalIR(kUp);
        Serial.println("Sent UP command.");
    } 
    // Dst.
}

// --- Implementasi Fungsi Standar (Pilihan 2, jika Anda memilihnya) ---
/*
void remote_init() {
    irsend.begin();
    Serial.println("IRsend initialized.");
}

void remote_send_power() {
    kirimSinyalIR(kPowerToggle);
    Serial.println("Sent POWER command.");
}
// Tambahkan implementasi untuk fungsi lainnya...
*/