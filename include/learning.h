// File: learning.h (Revisi)
#ifndef LEARNING_H
#define LEARNING_H

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRutils.h>
#include <vector> // <-- Pastikan vector di-include di sini

// ===============================================
// DEKLARASI KONSTANTA DAN VARIABEL GLOBAL
// ===============================================

const uint16_t RECV_PIN = 14;

// Deklarasi objek IR
extern IRrecv irrecv;
extern decode_results results;

// Struct untuk menyimpan data IR
struct IRData {
    String protocol;
    uint16_t bits;
    std::vector<String> hexCodes;
};

// Variabel untuk learning
extern bool isLearning;
extern String learnedIRCode;
extern IRData currentIRData;

// ===============================================
// DEKLARASI PROTOTIPE FUNGSI
// ===============================================

void init_ir_learning();
void handle_ir_learning();
void start_ir_learning();
void stop_ir_learning();
String get_learned_ir_code();
void send_ir_code(String code);
void clear_ir_data();

#endif // LEARNING_H
