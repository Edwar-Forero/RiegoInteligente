#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

/**
 * @file config.h
 * @brief Parametros globales de configuracion, calibracion y seguridad.
 */

// --- Comunicacion serie ---
constexpr uint32_t SERIAL_BAUD_RATE = 115200;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 2000;

// --- Bus I2C (valores 0x00 = pendientes de escaner I2C en Etapa 2) ---
constexpr uint32_t I2C_CLOCK_HZ = 100000;
constexpr uint8_t OLED_I2C_ADDR  = 0x3C; // Confirmado por escaner I2C
constexpr uint8_t SHT31_I2C_ADDR = 0x00; // Tipico: 0x44 o 0x45 (confirmar con escaner)

// --- Pantalla OLED SSD1306 ---
constexpr uint8_t OLED_WIDTH  = 128;
constexpr uint8_t OLED_HEIGHT = 64;
constexpr uint32_t OLED_UPDATE_INTERVAL_MS = 1000;

// --- Sensor de suelo (calibracion pendiente de medicion real en Etapa 3) ---
constexpr uint32_t SENSOR_READ_INTERVAL_MS = 1000;
constexpr uint8_t SOIL_ADC_SAMPLES = 10;
constexpr int SOIL_DRY_RAW = 0; // Pendiente de calibracion con sustrato seco
constexpr int SOIL_WET_RAW = 0; // Pendiente de calibracion con sustrato humedo

// --- Histeresis de riego automatico (valores iniciales de prueba) ---
constexpr float SOIL_START_THRESHOLD_PCT = 35.0f;
constexpr float SOIL_STOP_THRESHOLD_PCT  = 50.0f;

// --- Protecciones de bomba y rele ---
// Polaridad pendiente de verificacion fisica (LOW o HIGH segun modulo de rele).
// Valor -1 indica no verificada aun; el controlador mantendra la bomba apagada.
constexpr int8_t RELAY_ACTIVE_LEVEL = -1;

constexpr uint32_t MAX_PUMP_RUNTIME_MS = 10000; // Maximo continuo por ciclo (10 s)
constexpr uint32_t PUMP_COOLDOWN_MS    = 60000; // Espera minima entre ciclos (60 s)

#endif // CONFIG_H
