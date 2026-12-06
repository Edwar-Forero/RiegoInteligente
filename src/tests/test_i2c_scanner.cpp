#include <Arduino.h>
#include "config.h"
#include "pins.h"
#include "bus/i2c_scanner.h"

namespace {

constexpr uint32_t I2C_SCAN_INTERVAL_MS = 5000;

bool i2cReady = false;
uint32_t lastScanMs = 0;

} // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    const uint32_t startWaitMs = millis();
    while (!Serial && (millis() - startWaitMs < 1500)) {
        delay(10);
    }

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Prueba 2A: Escaner Bus I2C"));
    Serial.println(F("========================================"));

    i2cReady = initI2CBus(PIN_I2C_SDA, PIN_I2C_SCL, I2C_CLOCK_HZ);
    if (i2cReady) {
        scanI2CBus();
    }

    lastScanMs = millis();
}

void loop() {
    if (!i2cReady) {
        return;
    }

    const uint32_t nowMs = millis();
    if (nowMs - lastScanMs >= I2C_SCAN_INTERVAL_MS) {
        lastScanMs = nowMs;
        scanI2CBus();
    }
}
