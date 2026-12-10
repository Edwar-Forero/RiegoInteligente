#include "irrigation_logic.h"

#include "config.h"
#include "actuators/pump_controller.h"

namespace {

bool manualPumpDesired = false;

void syncPumpState(SystemState& state) {
    state.pump = getPumpStatus();
    if (!state.pump.relayReady) {
        state.errorFlags |= ERR_RELAY_UNCONFIGURED;
    } else {
        state.errorFlags &= static_cast<uint8_t>(~ERR_RELAY_UNCONFIGURED);
    }

    if (state.pump.timedOut) {
        state.errorFlags |= ERR_PUMP_TIMEOUT;
    } else {
        state.errorFlags &= static_cast<uint8_t>(~ERR_PUMP_TIMEOUT);
    }
}

} // namespace

void initIrrigationLogic(SystemState& state, float startPct, float stopPct) {
    state.mode = SystemMode::OFF;
    state.maxPumpRuntimeMs = MAX_PUMP_RUNTIME_MS;
    manualPumpDesired = false;

    if (!updateIrrigationThresholds(state, startPct, stopPct)) {
        state.startThresholdPct = SOIL_START_THRESHOLD_PCT;
        state.stopThresholdPct = SOIL_STOP_THRESHOLD_PCT;
    }

    requestPumpStop(false);
    syncPumpState(state);
}

void setIrrigationMode(SystemState& state, SystemMode newMode) {
    if (state.mode == newMode) {
        return;
    }

    state.mode = newMode;
    manualPumpDesired = false;
    clearPumpTimeoutFlag();
    requestPumpStop(false);
    // No heredar el cooldown de una prueba manual al pasar a AUTO o OFF
    clearPumpCooldown();
    syncPumpState(state);

    const char* modeLabel = (newMode == SystemMode::AUTO)     ? "AUTO"
                            : (newMode == SystemMode::MANUAL) ? "MANUAL"
                                                              : "OFF";
    Serial.printf("[CTRL] Modo cambiado a %s (suelo=%.1f%%, inicio=%.1f%%, parada=%.1f%%, valido=%s)\n",
                  modeLabel,
                  state.sensors.soilPercent,
                  state.startThresholdPct,
                  state.stopThresholdPct,
                  state.sensors.soilValid ? "SI" : "NO");
}

bool setManualPumpCommand(SystemState& state, bool turnOn) {
    if (state.mode != SystemMode::MANUAL) {
        return false;
    }

    if (!turnOn) {
        manualPumpDesired = false;
        clearPumpTimeoutFlag();
        requestPumpStop(false);
        syncPumpState(state);
        return true;
    }

    // En modo MANUAL permitimos encender aunque haya cooldown previo, respetando siempre maxRuntimeMs
    if (!getPumpStatus().relayReady) {
        manualPumpDesired = false;
        syncPumpState(state);
        return false;
    }

    manualPumpDesired = true;
    clearPumpTimeoutFlag();
    const uint32_t manualLimitMs = (state.maxPumpRuntimeMs > MANUAL_MAX_RUNTIME_MS)
                                     ? state.maxPumpRuntimeMs
                                     : MANUAL_MAX_RUNTIME_MS;
    const bool started = requestPumpStart(true, manualLimitMs);
    if (!started) {
        manualPumpDesired = false;
    }
    syncPumpState(state);
    return started;
}

bool updatePulseDurationSec(SystemState& state, uint32_t seconds) {
    const uint32_t ms = seconds * 1000UL;
    if (ms < MIN_PULSE_RUNTIME_MS || ms > MAX_PULSE_RUNTIME_CAP_MS) {
        return false;
    }
    state.maxPumpRuntimeMs = ms;
    setPumpMaxRuntimeMs(ms);
    return true;
}

bool updateIrrigationThresholds(SystemState& state, float startPct, float stopPct) {
    if (startPct < 0.0f || stopPct > 100.0f) {
        return false;
    }
    if ((stopPct - startPct) < SOIL_MIN_HYSTERESIS_GAP_PCT) {
        return false;
    }

    state.startThresholdPct = startPct;
    state.stopThresholdPct = stopPct;
    return true;
}

void evaluateIrrigationLogic(SystemState& state) {
    syncPumpState(state);

    // En modo OFF o si el rele no esta verificado, mantener bomba apagada
    if (state.mode == SystemMode::OFF || !state.pump.relayReady) {
        manualPumpDesired = false;
        if (state.pump.isRunning) {
            requestPumpStop(false);
            syncPumpState(state);
        }
        return;
    }

    // En modo MANUAL, la bomba solo se detiene por orden manual o por limite de seguridad
    if (state.mode == SystemMode::MANUAL) {
        if (state.pump.timedOut) {
            manualPumpDesired = false;
        }
        if (!manualPumpDesired && state.pump.isRunning) {
            requestPumpStop(false);
            syncPumpState(state);
        }
        return;
    }

    // Modo AUTO: seguridad primero ante lectura invalida del sensor de suelo
    if (!state.sensors.soilValid) {
        if (state.pump.isRunning) {
            requestPumpStop(false);
            syncPumpState(state);
        }
        return;
    }

    // Histeresis de humedad del suelo
    if (!state.pump.isRunning) {
        if (state.sensors.soilPercent < state.startThresholdPct && !state.pump.inCooldown) {
            requestPumpStart();
        }
    } else {
        if (state.sensors.soilPercent >= state.stopThresholdPct) {
            requestPumpStop(false);
        }
    }

    syncPumpState(state);
}
