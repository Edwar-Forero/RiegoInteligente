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

// --- Sensor capacitivo de suelo (calibrado con mediciones reales en matera) ---
constexpr uint32_t SENSOR_READ_INTERVAL_MS = 1000;
constexpr uint8_t SOIL_ADC_SAMPLES = 10;
constexpr int SOIL_DRY_RAW = 3250; // Tierra seca / aire (~3300 aire, ~2943 seca 3 dias = 15%)
constexpr int SOIL_WET_RAW = 1220; // Tierra bien regada medida en matera (~1210..1240 = 100%)
constexpr int SOIL_RAW_MIN_VALID = 200;  // Por debajo sugiere corto a GND
constexpr int SOIL_RAW_MAX_VALID = 4000; // Por encima sugiere cable desconectado

// --- Histeresis de riego automatico (calibrado para plantas reales) ---
constexpr float SOIL_START_THRESHOLD_PCT    = 30.0f; // Inicia antes de llegar a seca (~15%)
constexpr float SOIL_STOP_THRESHOLD_PCT     = 55.0f; // Para alrededor de ~2125 RAW (bien humeda)
constexpr float SOIL_MIN_HYSTERESIS_GAP_PCT = 5.0f;

// --- Protecciones de bomba y rele ---
// Con etapa driver NPN (2N2222A + 1k) sobre el modulo HW-307 activo en LOW:
// GPIO 5 HIGH satura el 2N2222A -> lleva IN a GND -> activa el rele de forma segura.
constexpr int8_t RELAY_ACTIVE_LEVEL = HIGH;

constexpr uint32_t MAX_PUMP_RUNTIME_MS      = 8000;  // Pulso inicial en AUTO (8 s; editable en web 1..30 s)
constexpr uint32_t MANUAL_MAX_RUNTIME_MS    = 20000; // Limite de seguridad por encendido en MANUAL (20 s)
constexpr uint32_t MIN_PULSE_RUNTIME_MS     = 1000;  // Limite minimo configurable (1 s)
constexpr uint32_t MAX_PULSE_RUNTIME_CAP_MS = 30000; // Limite maximo de seguridad (30 s)
constexpr uint32_t PUMP_COOLDOWN_MS         = 30000; // Espera minima entre ciclos AUTO (30 s)
constexpr uint32_t TEST_PUMP_MAX_RUNTIME_MS = 5000;  // Maximo por prueba en test_pump (5 s)

// --- Red Wi-Fi local (Access Point) y servidor web ---
constexpr const char* WIFI_AP_SSID = "RiegoInteligente-AP";
constexpr const char* WIFI_AP_PASS = "riego1234";
constexpr uint16_t WEB_SERVER_PORT = 80;

#endif // CONFIG_H
