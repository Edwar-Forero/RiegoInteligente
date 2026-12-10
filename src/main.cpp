#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "pins.h"
#include "types.h"
#include "bus/i2c_scanner.h"
#include "display/oled_display.h"
#include "sensors/sht31_sensor.h"
#include "sensors/soil_sensor.h"
#include "actuators/pump_controller.h"
#include "control/irrigation_logic.h"
#include "web/web_server.h"

namespace {

SystemState systemState;
bool i2cReady = false;
bool oledReady = false;
bool sht31Ready = false;
bool soilReady = false;

uint32_t lastSensorReadMs = 0;
uint32_t lastOledUpdateMs = 0;

void updateSensors(uint32_t nowMs) {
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
    } else {
        systemState.sensors.soilValid = false;
        systemState.errorFlags |= ERR_SOIL_INVALID;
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

    systemState.sensors.lastUpdateMs = nowMs;
}

} // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    const uint32_t startWaitMs = millis();
    while (!Serial && (millis() - startWaitMs < 1500)) {
        delay(10);
    }

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Riego Inteligente - Sistema Completo"));
    Serial.println(F("========================================"));

    // 1. Garantizar bomba apagada desde el arranque
    initPumpController(PIN_RELAY, RELAY_ACTIVE_LEVEL, MAX_PUMP_RUNTIME_MS, PUMP_COOLDOWN_MS);
    initIrrigationLogic(systemState, SOIL_START_THRESHOLD_PCT, SOIL_STOP_THRESHOLD_PCT);

    // 2. Inicializar bus I2C, OLED y SHT31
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
    } else {
        systemState.errorFlags |= (ERR_OLED_INIT | ERR_SHT31_COMM);
    }

    // 3. Inicializar sensor capacitivo de suelo
    soilReady = initSoilSensor(PIN_SOIL_ADC);
    if (!soilReady) {
        systemState.errorFlags |= ERR_SOIL_INVALID;
    }

    // 4. Iniciar Wi-Fi AP y panel web local
    initWebServer(systemState, WIFI_AP_SSID, WIFI_AP_PASS, WEB_SERVER_PORT);

    // 5. Lectura inicial y refresco de OLED
    updateSensors(millis());
    if (oledReady) {
        showOledSystemStatus(systemState, getWebServerIp());
    }

    lastSensorReadMs = millis();
    lastOledUpdateMs = millis();
}

void loop() {
    const uint32_t nowMs = millis();

    // Atender servidor web y protecciones de tiempo de la bomba en cada ciclo
    handleWebServer();
    updatePumpProtections(millis());

    if (nowMs - lastSensorReadMs >= SENSOR_READ_INTERVAL_MS) {
        lastSensorReadMs = nowMs;
        updateSensors(nowMs);
        evaluateIrrigationLogic(systemState);
    }

    if (nowMs - lastOledUpdateMs >= OLED_UPDATE_INTERVAL_MS) {
        lastOledUpdateMs = nowMs;
        if (oledReady) {
            showOledSystemStatus(systemState, getWebServerIp());
        }

        Serial.printf("[SYS] Modo:%d | Suelo:%.1f%%(%d) | Amb:%.1fC %.0f%% | Bomba:%s | Err:0x%02X\n",
                      static_cast<int>(systemState.mode),
                      systemState.sensors.soilPercent,
                      systemState.sensors.rawSoil,
                      systemState.sensors.airTempC,
                      systemState.sensors.airHumidity,
                      systemState.pump.isRunning ? "ON" : "OFF",
                      systemState.errorFlags);
    }
}
