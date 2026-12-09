#ifndef PINS_H
#define PINS_H

#include <Arduino.h>

/**
 * @file pins.h
 * @brief Definicion centralizada de pines GPIO para ESP32-S3.
 *
 * IMPORTANTE:
 * - No fijar pines sin verificar antes la serigrafia exacta de la placa fisica.
 * - El valor -1 indica "pendiente de asignacion / validacion".
 *
 * Criterios obligatorios para ESP32-S3:
 * 1. Bus I2C (OLED + SHT31): usar GPIOs digitales seguros de 3.3 V
 *    (evitar pines strapping: 0, 3, 45, 46; evitar pines reservados de
 *    Flash/PSRAM octal y pines USB nativos 19, 20 si se usa USB CDC).
 * 2. Sensor capacitivo de suelo: DEBE ir en un pin de ADC1 (GPIO 1..10),
 *    NUNCA en ADC2, ya que ADC2 entra en conflicto con Wi-Fi.
 * 3. Rele de bomba: usar un GPIO libre sin glitch en arranque y verificar
 *    compatibilidad logica 3.3 V -> modulo rele 5 V.
 */

constexpr int8_t PIN_I2C_SDA   = 17; // Confirmado en placa fisica (lado izquierdo, junto a 18)
constexpr int8_t PIN_I2C_SCL   = 18; // Confirmado en placa fisica (lado izquierdo, junto a 17)
constexpr int8_t PIN_SOIL_ADC  = 4;  // Confirmado en placa fisica (ADC1_CH3, debajo de RST)
constexpr int8_t PIN_RELAY     = 5;  // Confirmado en placa fisica (GPIO 5, verificar polaridad antes)

/**
 * @brief Indica si un pin ya fue asignado explicitamente.
 */
constexpr bool isPinAssigned(int8_t pin) {
    return pin >= 0;
}

#endif // PINS_H
