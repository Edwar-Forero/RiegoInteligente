#include "pump_controller.h"

namespace {

int8_t configuredPin = -1;
int8_t activeLogicLevel = -1;
int8_t inactiveLogicLevel = LOW;
uint32_t defaultMaxRuntimeMs = 4000;
uint32_t activeRunLimitMs = 4000;
uint32_t cooldownLimitMs = 60000;

PumpStatus status;

void writeRelayPin(bool turnOn) {
    if (!status.relayReady || configuredPin < 0) {
        return;
    }
    digitalWrite(configuredPin, turnOn ? activeLogicLevel : inactiveLogicLevel);
}

} // namespace

bool initPumpController(int8_t relayPin,
                        int8_t activeLevel,
                        uint32_t maxRuntimeMs,
                        uint32_t cooldownMs) {
    configuredPin = relayPin;
    defaultMaxRuntimeMs = maxRuntimeMs;
    activeRunLimitMs = maxRuntimeMs;
    cooldownLimitMs = cooldownMs;

    status = PumpStatus{};

    if (relayPin < 0) {
        Serial.println(F("[PUMP] Aviso: PIN_RELAY no asignado. Bomba deshabilitada."));
        return false;
    }

    if (activeLevel != LOW && activeLevel != HIGH) {
        Serial.println(F("[PUMP] Polaridad RELAY_ACTIVE_LEVEL pendiente (-1). Bomba deshabilitada por seguridad."));
        return false;
    }

    activeLogicLevel = activeLevel;
    inactiveLogicLevel = (activeLevel == HIGH) ? LOW : HIGH;

    // Escribir el nivel inactivo antes de configurar como salida evita pulsos al arrancar
    digitalWrite(configuredPin, inactiveLogicLevel);
    pinMode(configuredPin, OUTPUT);
    digitalWrite(configuredPin, inactiveLogicLevel);

    status.relayReady = true;
    Serial.printf("[PUMP] Rele listo en GPIO%d (activo=%s, max=%lu ms, cooldown=%lu ms)\n",
                  configuredPin,
                  (activeLogicLevel == HIGH) ? "HIGH" : "LOW",
                  static_cast<unsigned long>(defaultMaxRuntimeMs),
                  static_cast<unsigned long>(cooldownLimitMs));
    return true;
}

bool requestPumpStart(bool ignoreCooldown, uint32_t overrideRuntimeMs) {
    if (!status.relayReady) {
        return false;
    }

    if (status.isRunning) {
        return true;
    }

    if (status.inCooldown && !ignoreCooldown) {
        return false;
    }

    if (ignoreCooldown) {
        status.inCooldown = false;
    }

    activeRunLimitMs = (overrideRuntimeMs > 0) ? overrideRuntimeMs : defaultMaxRuntimeMs;

    writeRelayPin(true);
    status.isRunning = true;
    status.timedOut = false;
    status.lastStartMs = millis();
    Serial.printf("[PUMP] Bomba ENCENDIDA (limite=%lu ms).\n",
                  static_cast<unsigned long>(activeRunLimitMs));
    return true;
}

void setPumpMaxRuntimeMs(uint32_t maxRuntimeMs) {
    defaultMaxRuntimeMs = maxRuntimeMs;
    Serial.printf("[PUMP] Duracion maxima por pulso actualizada a %lu ms\n",
                  static_cast<unsigned long>(defaultMaxRuntimeMs));
}

void requestPumpStop(bool dueToTimeout) {
    const bool wasRunning = status.isRunning;
    writeRelayPin(false);
    status.isRunning = false;

    if (wasRunning) {
        status.lastStopMs = millis();
        status.inCooldown = (cooldownLimitMs > 0);
        if (dueToTimeout) {
            status.timedOut = true;
            Serial.println(F("[PUMP] APAGADO DE SEGURIDAD: tiempo maximo de riego alcanzado."));
        } else {
            Serial.println(F("[PUMP] Bomba APAGADA."));
        }
    }
}

void updatePumpProtections(uint32_t nowMs) {
    if (!status.relayReady) {
        return;
    }

    if (status.isRunning &&
        (nowMs >= status.lastStartMs) &&
        (nowMs - status.lastStartMs >= activeRunLimitMs)) {
        requestPumpStop(true);
    }

    if (status.inCooldown &&
        (nowMs >= status.lastStopMs) &&
        (nowMs - status.lastStopMs >= cooldownLimitMs)) {
        status.inCooldown = false;
        Serial.println(F("[PUMP] Espera entre ciclos (cooldown) finalizada."));
    }
}

void clearPumpTimeoutFlag() {
    status.timedOut = false;
}

void clearPumpCooldown() {
    status.inCooldown = false;
}

PumpStatus getPumpStatus() {
    return status;
}
