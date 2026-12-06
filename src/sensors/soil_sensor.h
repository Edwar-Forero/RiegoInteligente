#ifndef SOIL_SENSOR_H
#define SOIL_SENSOR_H

#include <Arduino.h>

/**
 * @brief Resultado de una lectura del sensor capacitivo de humedad del suelo.
 */
struct SoilData {
    int raw = -1;
    float percent = 0.0f;
    bool valid = false;
    bool calibrated = false;
};

/**
 * @brief Configura el pin ADC1 y la atenuacion para el sensor capacitivo.
 * @return true si el pin es valido.
 */
bool initSoilSensor(int8_t adcPin);

/**
 * @brief Toma varias muestras ADC, las promedia y calcula el porcentaje si ya esta calibrado.
 */
SoilData readSoilSensor(int dryRaw, int wetRaw, uint8_t samples);

#endif // SOIL_SENSOR_H
