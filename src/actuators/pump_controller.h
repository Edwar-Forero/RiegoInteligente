#ifndef PUMP_CONTROLLER_H
#define PUMP_CONTROLLER_H

#include <Arduino.h>
#include "types.h"

/**
 * @brief Configura el pin del rele en estado apagado seguro y guarda los limites de tiempo.
 * @param relayPin GPIO conectado al pin IN del rele.
 * @param activeLevel HIGH o LOW segun polaridad verificada; -1 mantiene deshabilitada la bomba.
 * @param maxRuntimeMs Tiempo maximo continuo permitido en milisegundos.
 * @param cooldownMs Tiempo minimo de espera entre ciclos en milisegundos.
 * @return true si el rele quedo configurado y habilitado con polaridad valida.
 */
bool initPumpController(int8_t relayPin,
                        int8_t activeLevel,
                        uint32_t maxRuntimeMs,
                        uint32_t cooldownMs);

/**
 * @brief Solicita encender la bomba respetando polaridad validada y cooldown.
 * @return true si la bomba arranco o ya estaba encendida.
 */
bool requestPumpStart();

/**
 * @brief Detiene la bomba inmediatamente y, si estaba encendida, inicia la espera (cooldown).
 */
void requestPumpStop(bool dueToTimeout = false);

/**
 * @brief Actualiza temporizadores de seguridad (tiempo maximo continuo y cooldown).
 *        Debe llamarse en cada iteracion de loop() sin bloqueos.
 */
void updatePumpProtections(uint32_t nowMs);

/**
 * @brief Limpia la bandera de timeout tras reconocimiento del usuario o cambio de modo.
 */
void clearPumpTimeoutFlag();

/**
 * @brief Devuelve una copia del estado actual de la bomba y sus protecciones.
 */
PumpStatus getPumpStatus();

#endif // PUMP_CONTROLLER_H
