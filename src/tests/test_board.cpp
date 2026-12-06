#include <Arduino.h>
#include "config.h"

namespace {

uint32_t lastHeartbeatMs = 0;
uint32_t heartbeatCount = 0;

void printBoardDiagnostics() {
    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Prueba 1: Diagnostico ESP32-S3"));
    Serial.println(F("========================================"));
    Serial.printf("Chip Model   : %s (rev %d)\n", ESP.getChipModel(), ESP.getChipRevision());
    Serial.printf("CPU Freq     : %lu MHz\n", static_cast<unsigned long>(ESP.getCpuFreqMHz()));
    Serial.printf("Flash Size   : %lu MB\n", static_cast<unsigned long>(ESP.getFlashChipSize() / (1024U * 1024U)));
    Serial.printf("PSRAM Found  : %s\n", psramFound() ? "SI" : "NO");
    if (psramFound()) {
        Serial.printf("PSRAM Size   : %lu MB\n", static_cast<unsigned long>(ESP.getPsramSize() / (1024U * 1024U)));
    }
    Serial.printf("Free Heap    : %lu bytes\n", static_cast<unsigned long>(ESP.getFreeHeap()));
    Serial.println(F("========================================"));
}

} // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    const uint32_t startWaitMs = millis();
    while (!Serial && (millis() - startWaitMs < 1500)) {
        delay(10);
    }

    printBoardDiagnostics();
    lastHeartbeatMs = millis();
}

void loop() {
    const uint32_t nowMs = millis();
    if (nowMs - lastHeartbeatMs >= HEARTBEAT_INTERVAL_MS) {
        lastHeartbeatMs = nowMs;
        heartbeatCount++;
        Serial.printf("[Test Board] ESP32-S3 activo | Heartbeat #%lu | uptime: %lu ms\n",
                      static_cast<unsigned long>(heartbeatCount),
                      static_cast<unsigned long>(nowMs));
    }
}
