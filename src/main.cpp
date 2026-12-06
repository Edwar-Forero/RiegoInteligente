#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "pins.h"
#include "types.h"
#include "bus/i2c_scanner.h"
#include "display/oled_display.h"
#include "sensors/sht31_sensor.h"
#include "sensors/soil_sensor.h"

namespace {

SystemState systemState;
bool i2cReady = false;
bool oledReady = false;
bool sht31Ready = false;
bool soilReady = false;

uint32_t lastSensorReadMs = 0;

void updateSensors() {
    if (soilReady) {
        const SoilData soil = readSoilSensor(SOIL_DRY_RAW, SOIL_WET_RAW, SOIL_ADC_SAMPLES);
        systemState.sensors.rawSoil = soil.raw;
        systemState.sensors.soilPercent = soil.percent;
        systemState.sensors.soilValid = soil.valid;
        if (!soil.valid) {
            systemState.errorFlags |= ERR_SOIL_INVALID;
        } else {
            systemState.errorFlags &= static_cast<uint8_t>(~ERR_SOIL_INVALID);
        }
    }

    if (sht31Ready) {
        const Sht31Data env = readSht31Sensor();
        systemState.sensors.airTempC = env.temperatureC;
        systemState.sensors.airHumidity = env.humidityPct;
        systemState.sensors.sht31Valid = env.valid;
        if (!env.valid) {
            systemState.errorFlags |= ERR_SHT31_COMM;
        } else {
            systemState.errorFlags &= static_cast<uint8_t>(~ERR_SHT31_COMM);
        }
    }

    systemState.sensors.lastUpdateMs = millis();
}

} // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    const uint32_t startWaitMs = millis();
    while (!Serial && (millis() - startWaitMs < 1500)) {
        delay(10);
    }

    // Estado inicial seguro
    systemState.mode = SystemMode::OFF;
    systemState.pump.isRunning = false;

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Riego Inteligente - Firmware Principal"));
    Serial.println(F("========================================"));

    i2cReady = initI2CBus(PIN_I2C_SDA, PIN_I2C_SCL, I2C_CLOCK_HZ);
    if (i2cReady) {
        oledReady = initOledDisplay(Wire, OLED_I2C_ADDR);
        if (!oledReady) {
            systemState.errorFlags |= ERR_OLED_INIT;
        }
        sht31Ready = (initSht31Sensor(Wire, SHT31_I2C_ADDR) != 0x00);
        if (!sht31Ready) {
            systemState.errorFlags |= ERR_SHT31_COMM;
        }
    }

    if (isPinAssigned(PIN_SOIL_ADC)) {
        soilReady = initSoilSensor(PIN_SOIL_ADC);
    }

    lastSensorReadMs = millis();
}

void loop() {
    const uint32_t nowMs = millis();
    if (nowMs - lastSensorReadMs >= SENSOR_READ_INTERVAL_MS) {
        lastSensorReadMs = nowMs;
        updateSensors();

        if (oledReady) {
            showOledTestScreen(nowMs);
        }

        Serial.printf("[MAIN] Suelo RAW: %d (%.1f%%) | Temp: %.2f C | Hum: %.2f%% | Err: 0x%02X\n",
                      systemState.sensors.rawSoil,
                      systemState.sensors.soilPercent,
                      systemState.sensors.airTempC,
                      systemState.sensors.airHumidity,
                      systemState.errorFlags);
    }
}
