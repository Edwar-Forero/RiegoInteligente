#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "pins.h"
#include "bus/i2c_scanner.h"
#include "sensors/sht31_sensor.h"

namespace {

bool i2cReady = false;
uint8_t detectedShtAddr = 0x00;
uint32_t lastReadMs = 0;

} // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    const uint32_t startWaitMs = millis();
    while (!Serial && (millis() - startWaitMs < 1500)) {
        delay(10);
    }

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Prueba 2C: Sensor Ambiental SHT31"));
    Serial.println(F("========================================"));

    i2cReady = initI2CBus(PIN_I2C_SDA, PIN_I2C_SCL, I2C_CLOCK_HZ);
    if (i2cReady) {
        scanI2CBus();
        detectedShtAddr = initSht31Sensor(Wire, SHT31_I2C_ADDR);
    }

    lastReadMs = millis();
}

void loop() {
    if (!i2cReady || detectedShtAddr == 0x00) {
        return;
    }

    const uint32_t nowMs = millis();
    if (nowMs - lastReadMs >= SENSOR_READ_INTERVAL_MS) {
        lastReadMs = nowMs;
        const Sht31Data reading = readSht31Sensor();
        if (reading.valid) {
            Serial.printf("[SHT31 0x%02X] Temp: %.2f C | Humedad: %.2f %%\n",
                          detectedShtAddr, reading.temperatureC, reading.humidityPct);
        } else {
            Serial.println(F("[SHT31] Error: lectura invalida."));
        }
    }
}
