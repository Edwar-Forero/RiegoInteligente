#include <Arduino.h>
#include "config.h"
#include "pins.h"
#include "actuators/pump_controller.h"

namespace {

bool pumpReady = false;
uint32_t lastStatusMs = 0;

void printMenu() {
    Serial.println(F("Comandos por Serial:"));
    Serial.println(F("  1 -> Encender bomba (maximo 5 s por seguridad)"));
    Serial.println(F("  0 -> Apagar bomba inmediatamente"));
    Serial.println(F("  s -> Ver estado actual"));
}

} // namespace

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    const uint32_t startWaitMs = millis();
    while (!Serial && (millis() - startWaitMs < 1500)) {
        delay(10);
    }

    Serial.println();
    Serial.println(F("========================================"));
    Serial.println(F("  Prueba 4: Solo Bomba + Rele HW-307"));
    Serial.println(F("========================================"));

    pumpReady = initPumpController(PIN_RELAY,
                                   RELAY_ACTIVE_LEVEL,
                                   TEST_PUMP_MAX_RUNTIME_MS,
                                   0); // Sin cooldown largo para facilitar pruebas manuales

    if (!pumpReady) {
        Serial.println(F("-> Verifica polaridad fisica y cambia RELAY_ACTIVE_LEVEL en config.h (HIGH o LOW)."));
    } else {
        printMenu();
    }

    lastStatusMs = millis();
}

void loop() {
    const uint32_t nowMs = millis();
    updatePumpProtections(nowMs);

    while (Serial.available() > 0) {
        const char cmd = static_cast<char>(Serial.read());
        if (cmd == '\r' || cmd == '\n' || cmd == ' ') {
            continue;
        }

        if (cmd == '1') {
            if (!requestPumpStart()) {
                Serial.println(F("[TEST PUMP] No se pudo encender (revisa RELAY_ACTIVE_LEVEL)."));
            }
        } else if (cmd == '0') {
            requestPumpStop(false);
        } else if (cmd == 's' || cmd == 'S') {
            const PumpStatus st = getPumpStatus();
            Serial.printf("[TEST PUMP] ready=%s | running=%s | timedOut=%s\n",
                          st.relayReady ? "SI" : "NO",
                          st.isRunning ? "ON" : "OFF",
                          st.timedOut ? "SI" : "NO");
        }
    }

    if (nowMs - lastStatusMs >= 3000) {
        lastStatusMs = nowMs;
        const PumpStatus st = getPumpStatus();
        Serial.printf("[TEST PUMP] Estado: %s | ready=%s\n",
                      st.isRunning ? "ENCENDIDA" : "APAGADA",
                      st.relayReady ? "SI" : "NO (pendiente RELAY_ACTIVE_LEVEL)");
    }
}
