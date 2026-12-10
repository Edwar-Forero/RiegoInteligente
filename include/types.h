#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>

/**
 * @brief Modos de operacion del sistema de riego.
 */
enum class SystemMode : uint8_t {
    AUTO = 0,
    MANUAL,
    OFF
};

/**
 * @brief Codigos de error de sensores y seguridad.
 * Se pueden combinar como mascara de bits si ocurren simultaneamente.
 */
enum ErrorFlags : uint8_t {
    ERR_NONE               = 0x00,
    ERR_SOIL_INVALID       = 0x01,
    ERR_SHT31_COMM         = 0x02,
    ERR_OLED_INIT          = 0x04,
    ERR_PUMP_TIMEOUT       = 0x08,
    ERR_RELAY_UNCONFIGURED = 0x10
};

/**
 * @brief Lecturas consolidadas de todos los sensores.
 */
struct SensorReadings {
    int rawSoil = -1;
    float soilPercent = 0.0f;
    bool soilValid = false;

    float airTempC = 0.0f;
    float airHumidity = 0.0f;
    bool sht31Valid = false;

    uint32_t lastUpdateMs = 0;
};

/**
 * @brief Estado operativo de la bomba y sus protecciones.
 */
struct PumpStatus {
    bool isRunning = false;
    bool inCooldown = false;
    bool timedOut = false;
    bool relayReady = false;
    uint32_t lastStartMs = 0;
    uint32_t lastStopMs = 0;
};

/**
 * @brief Estado global del sistema compartido entre logica, pantalla y web.
 */
struct SystemState {
    SystemMode mode = SystemMode::OFF;
    uint8_t errorFlags = ERR_NONE;
    float startThresholdPct = 30.0f;
    float stopThresholdPct = 55.0f;
    uint32_t maxPumpRuntimeMs = 8000;
    SensorReadings sensors;
    PumpStatus pump;
};

#endif // TYPES_H
