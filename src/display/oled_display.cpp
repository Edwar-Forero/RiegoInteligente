#include "oled_display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

namespace {

Adafruit_SSD1306* oled = nullptr;
bool oledReady = false;

const char* modeToShortText(SystemMode mode) {
    switch (mode) {
        case SystemMode::AUTO:
            return "AUTO";
        case SystemMode::MANUAL:
            return "MANUAL";
        case SystemMode::OFF:
        default:
            return "OFF";
    }
}

} // namespace

bool initOledDisplay(TwoWire& wire, uint8_t i2cAddr) {
    if (i2cAddr == 0x00) {
        Serial.println(F("[OLED] Error: direccion I2C no configurada."));
        return false;
    }

    wire.beginTransmission(i2cAddr);
    if (wire.endTransmission() != 0) {
        Serial.printf("[OLED] Error: pantalla no responde en I2C 0x%02X. Revisa SDA/SCL/3.3V.\n", i2cAddr);
        oledReady = false;
        return false;
    }

    if (oled == nullptr) {
        oled = new Adafruit_SSD1306(OLED_WIDTH, OLED_HEIGHT, &wire, -1);
    }

    // periphBegin = false para conservar los pines SDA/SCL configurados en initI2CBus
    if (!oled->begin(SSD1306_SWITCHCAPVCC, i2cAddr, true, false)) {
        Serial.printf("[OLED] Error: no se pudo inicializar SSD1306 en 0x%02X\n", i2cAddr);
        oledReady = false;
        return false;
    }

    oledReady = true;
    oled->clearDisplay();
    oled->setTextColor(SSD1306_WHITE);
    oled->display();

    Serial.printf("[OLED] Pantalla SSD1306 (%ux%u) lista en 0x%02X\n",
                  OLED_WIDTH, OLED_HEIGHT, i2cAddr);
    return true;
}

void showOledTestScreen(uint32_t uptimeMs) {
    if (!oledReady || oled == nullptr) {
        return;
    }

    const uint32_t uptimeSec = uptimeMs / 1000UL;

    oled->clearDisplay();
    oled->drawRect(0, 0, OLED_WIDTH, OLED_HEIGHT, SSD1306_WHITE);

    oled->setTextSize(1);
    oled->setCursor(8, 8);
    oled->println(F("RIEGO INTELIGENTE"));

    oled->drawLine(4, 20, OLED_WIDTH - 5, 20, SSD1306_WHITE);

    oled->setCursor(8, 28);
    oled->println(F("Etapa 2: Prueba OLED"));

    oled->setCursor(8, 40);
    oled->printf("I2C: 0x%02X  OK", OLED_I2C_ADDR);

    oled->setCursor(8, 52);
    oled->printf("Activo: %lu s", static_cast<unsigned long>(uptimeSec));

    oled->display();
}

void showOledSystemStatus(const SystemState& state, const char* ipAddress) {
    if (!oledReady || oled == nullptr) {
        return;
    }

    oled->clearDisplay();
    oled->setTextSize(1);

    // Linea 1: Encabezado + modo
    oled->setCursor(0, 0);
    oled->printf("RIEGO   Modo: %s", modeToShortText(state.mode));
    oled->drawLine(0, 10, OLED_WIDTH - 1, 10, SSD1306_WHITE);

    // Linea 2: Humedad del suelo
    oled->setCursor(0, 14);
    if (state.sensors.soilValid) {
        oled->printf("Suelo: %.1f%% (%d)", state.sensors.soilPercent, state.sensors.rawSoil);
    } else {
        oled->print(F("Suelo: ERROR SENSOR"));
    }

    // Linea 3: Temperatura y humedad ambiental
    oled->setCursor(0, 26);
    if (state.sensors.sht31Valid) {
        oled->printf("Amb: %.1fC  %.0f%% HR", state.sensors.airTempC, state.sensors.airHumidity);
    } else {
        oled->print(F("Amb: SHT31 ERROR"));
    }

    // Linea 4: Estado de la bomba
    oled->setCursor(0, 38);
    if (!state.pump.relayReady) {
        oled->print(F("Bomba: SIN POLARIDAD"));
    } else if (state.pump.isRunning) {
        oled->print(F("Bomba: ENCENDIDA"));
    } else if (state.pump.inCooldown) {
        oled->print(F("Bomba: ESPERA (COOL)"));
    } else if (state.pump.timedOut) {
        oled->print(F("Bomba: LIMITE TIEMPO"));
    } else {
        oled->print(F("Bomba: APAGADA"));
    }

    // Linea 5: IP o alerta
    oled->setCursor(0, 52);
    if (state.errorFlags != ERR_NONE && !state.sensors.soilValid) {
        oled->printf("ERR: 0x%02X  %s", state.errorFlags, ipAddress ? ipAddress : "");
    } else {
        oled->printf("Web: %s", ipAddress ? ipAddress : "AP OFF");
    }

    oled->display();
}
