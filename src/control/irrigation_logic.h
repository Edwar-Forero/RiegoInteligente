#ifndef IRRIGATION_LOGIC_H
#define IRRIGATION_LOGIC_H

#include <Arduino.h>
#include "types.h"

/**
 * @brief Inicializa el estado logico de riego en modo seguro (OFF) con umbrales por defecto.
 */
void initIrrigationLogic(SystemState& state, float startPct, float stopPct);

/**
 * @brief Cambia el modo de operacion (AUTO, MANUAL u OFF) apagando la bomba al cambiar.
 */
void setIrrigationMode(SystemState& state, SystemMode newMode);

/**
 * @brief Solicita encendido o apagado manual (solo tiene efecto en modo MANUAL).
 * @return true si la orden fue aceptada.
 */
bool setManualPumpCommand(SystemState& state, bool turnOn);

/**
 * @brief Valida y actualiza los umbrales de histeresis (start < stop, separacion minima).
 * @return true si los valores son validos y se aplicaron.
 */
bool updateIrrigationThresholds(SystemState& state, float startPct, float stopPct);

/**
 * @brief Valida y actualiza el tiempo maximo por pulso de riego (segun tamano de matera).
 * @return true si el valor en segundos esta dentro del rango permitido.
 */
bool updatePulseDurationSec(SystemState& state, uint32_t seconds);

/**
 * @brief Evalua sensores, errores y modo actual para decidir el estado de la bomba.
 */
void evaluateIrrigationLogic(SystemState& state);

#endif // IRRIGATION_LOGIC_H
