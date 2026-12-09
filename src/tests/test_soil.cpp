#include <Arduino.h>
#include "config.h"
#include "pins.h"
#include "sensors/soil_sensor.h"

namespace {

bool soilReady = false;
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
    Serial.println(F("  Prueba 3: Sensor Capacitivo de Suelo"));
    Serial.println(F("========================================"));

    soilReady = initSoilSensor(PIN_SOIL_ADC);
    lastReadMs = millis();
}

void loop() {
    if (!soilReady) {
        return;
    }

    const uint32_t nowMs = millis();
    if (nowMs - lastReadMs >= SENSOR_READ_INTERVAL_MS) {
        lastReadMs = nowMs;
        const SoilData reading = readSoilSensor(SOIL_DRY_RAW, SOIL_WET_RAW, SOIL_ADC_SAMPLES);

        if (reading.calibrated) {
            Serial.printf("[SOIL] RAW: %4d | Humedad: %.1f %% | Valido: %s\n",
                          reading.raw, reading.percent, reading.valid ? "SI" : "NO");
        } else {
            Serial.printf("[SOIL] RAW: %4d | (sin calibrar: medir en seco y humedo)\n",
                          reading.raw);
        }

        if (!reading.valid) {
            Serial.println(F("[SOIL] Aviso: lectura fuera de rango valido, verifica cableado."));
        }
    }
}
