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

// --- Bus I2C ---
constexpr uint32_t I2C_CLOCK_HZ = 100000;
constexpr uint8_t OLED_I2C_ADDR  = 0x3C; // Confirmado por escaner I2C
constexpr uint8_t SHT31_I2C_ADDR = 0x00; // 0x00 = autodetectar 0x44 / 0x45

// --- Pantalla OLED SSD1306 ---
constexpr uint8_t OLED_WIDTH  = 128;
constexpr uint8_t OLED_HEIGHT = 64;
constexpr uint32_t OLED_UPDATE_INTERVAL_MS = 1000;

// --- Sensor capacitivo de suelo ---
constexpr uint32_t SENSOR_READ_INTERVAL_MS = 1000;
constexpr uint8_t SOIL_ADC_SAMPLES = 10;
constexpr int SOIL_DRY_RAW = 3324; // Calibracion inicial medida en seco (aire/sustrato seco)
constexpr int SOIL_WET_RAW = 1400; // Calibracion inicial medida en agua/humedo (ajustar en sustrato real)
constexpr int SOIL_RAW_MIN_VALID = 200;  // Por debajo sugiere corto a GND
constexpr int SOIL_RAW_MAX_VALID = 4000; // Por encima sugiere cable desconectado

// --- Histeresis de riego automatico ---
constexpr float SOIL_START_THRESHOLD_PCT   = 35.0f;
constexpr float SOIL_STOP_THRESHOLD_PCT    = 50.0f;
constexpr float SOIL_MIN_HYSTERESIS_GAP_PCT = 5.0f;

// --- Protecciones de bomba y rele ---
// IMPORTANTE: verificar fisicamente con fuente de 5V antes de activar la bomba.
// Cambiar -1 por HIGH o LOW segun la prueba del modulo HW-307.
// Mientras valga -1, la bomba permanecera deshabilitada por seguridad.
constexpr int8_t RELAY_ACTIVE_LEVEL = -1;

constexpr uint32_t MAX_PUMP_RUNTIME_MS      = 10000; // Maximo continuo por ciclo (10 s)
constexpr uint32_t PUMP_COOLDOWN_MS         = 60000; // Espera minima entre ciclos (60 s)
constexpr uint32_t TEST_PUMP_MAX_RUNTIME_MS = 5000;  // Maximo por prueba en test_pump (5 s)

// --- Red Wi-Fi local (Access Point) y servidor web ---
constexpr const char* WIFI_AP_SSID = "RiegoInteligente-AP";
constexpr const char* WIFI_AP_PASS = "riego1234";
constexpr uint16_t WEB_SERVER_PORT = 80;

#endif // CONFIG_H
