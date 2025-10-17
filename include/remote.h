#ifndef REMOTE_H
#define REMOTE_H

#include <Arduino.h>
#include <IRremoteESP8266.h> // Pastikan Anda menyertakannya di sini
#include <IRsend.h>

// Deklarasi Pin IR LED (Ganti dengan GPIO yang Anda gunakan)
const uint16_t kIrLedPin = 4; // Contoh: GPIO 4

// Deklarasi KODE HEX (JANGAN LUPA GANTI DENGAN KODE TV TCL ANDA)
const uint16_t kTCLBits = 32;

// Deklarasikan semua perintah yang Anda catat
const uint64_t kPowerToggle   = 0x4808F00FL;
const uint64_t kMenu          = 0x480838C7L;
const uint64_t kSourceAV      = 0x4808A857L;
const uint64_t kOKEnter       = 0x4808B847L;
const uint64_t kUp            = 0x4808E01FL;
const uint64_t kDown          = 0x4808D827L;
const uint64_t kLeft          = 0x4808A05FL;
const uint64_t kRight         = 0x4808C837L;
const uint64_t kTimer         = 0x480840BFL;


// Deklarasi Class atau Fungsi yang akan dipanggil dari main.cpp

// Pilihan 1: Menggunakan Class (Lebih rapi)
class TVRemote {
public:
    void begin();
    void sendCommand(String commandName);
    
private:
    // IRsend object dideklarasikan di .cpp untuk enkapsulasi
};

// Pilihan 2: Menggunakan Fungsi Standar (Lebih sederhana)
void remote_init();
void remote_send_power();
void remote_send_menu();
// Tambahkan deklarasi untuk setiap perintah di sini

#endif // REMOTE_H