#ifndef SHT31_SENSOR_H
#define SHT31_SENSOR_H

#include <Arduino.h>
#include <Wire.h>

/**
 * @brief Resultado de una lectura del sensor ambiental SHT31.
 */
struct Sht31Data {
    float temperatureC = 0.0f;
    float humidityPct = 0.0f;
    bool valid = false;
};

/**
 * @brief Inicializa el sensor SHT31 en el bus I2C indicado.
 *        Si i2cAddr es 0x00, prueba 0x44 y 0x45 automaticamente y reporta cual respondio.
 * @return Direccion I2C activa (0x44 o 0x45), o 0x00 si fallo la deteccion.
 */
uint8_t initSht31Sensor(TwoWire& wire, uint8_t i2cAddr);

/**
 * @brief Lee temperatura (C) y humedad relativa (%) validando NaN y rangos fisicos.
 */
Sht31Data readSht31Sensor();

#endif // SHT31_SENSOR_H
