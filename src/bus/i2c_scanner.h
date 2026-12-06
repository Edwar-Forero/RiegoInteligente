#ifndef I2C_SCANNER_H
#define I2C_SCANNER_H

#include <Arduino.h>
#include <Wire.h>

/**
 * @brief Inicializa el bus I2C con los pines configurados.
 * @return true si los pines son validos y Wire.begin tuvo exito.
 */
bool initI2CBus(int8_t sdaPin, int8_t sclPin, uint32_t clockHz);

/**
 * @brief Escanea direcciones I2C (0x08..0x77) e imprime los dispositivos encontrados por Serial.
 * @return Cantidad de dispositivos detectados.
 */
uint8_t scanI2CBus();

#endif // I2C_SCANNER_H
