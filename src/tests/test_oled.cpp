#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "pins.h"
#include "bus/i2c_scanner.h"
#include "display/oled_display.h"

namespace {

bool i2cReady = false;
bool oledReady = false;
uint32_t lastDisplayUpdateMs = 0;

} // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    const uint32_t startWaitMs = millis();
    while (!Serial && (millis() - startWaitMs < 1500)) {
        delay(10);
    }

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Prueba 2B: Pantalla OLED SSD1306"));
    Serial.println(F("========================================"));

    i2cReady = initI2CBus(PIN_I2C_SDA, PIN_I2C_SCL, I2C_CLOCK_HZ);
    if (i2cReady) {
        oledReady = initOledDisplay(Wire, OLED_I2C_ADDR);
        if (oledReady) {
            showOledTestScreen(millis());
        }
    }

    lastDisplayUpdateMs = millis();
}

void loop() {
    if (!oledReady) {
        return;
    }

    const uint32_t nowMs = millis();
    if (nowMs - lastDisplayUpdateMs >= OLED_UPDATE_INTERVAL_MS) {
        lastDisplayUpdateMs = nowMs;
        showOledTestScreen(nowMs);
    }
}
