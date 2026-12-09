#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include <Arduino.h>
#include <Wire.h>
#include "types.h"

/**
 * @brief Inicializa la pantalla OLED SSD1306 usando un bus Wire ya configurado.
 * @param wire Referencia al bus I2C (Wire o Wire1).
 * @param i2cAddr Direccion I2C confirmada (ej. 0x3C).
 * @return true si la pantalla respondio e inicializo correctamente.
 */
bool initOledDisplay(TwoWire& wire, uint8_t i2cAddr);

/**
 * @brief Muestra la pantalla de prueba de la Etapa 2 con tiempo activo.
 * @param uptimeMs Tiempo transcurrido desde el arranque en milisegundos.
 */
void showOledTestScreen(uint32_t uptimeMs);

/**
 * @brief Muestra en la OLED las mediciones, modo, estado de bomba, errores e IP local.
 */
void showOledSystemStatus(const SystemState& state, const char* ipAddress);

#endif // OLED_DISPLAY_H
