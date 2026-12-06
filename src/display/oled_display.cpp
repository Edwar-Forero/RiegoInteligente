#include "oled_display.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

namespace {

Adafruit_SSD1306* oled = nullptr;
bool oledReady = false;

} // namespace

bool initOledDisplay(TwoWire& wire, uint8_t i2cAddr) {
    if (i2cAddr == 0x00) {
        Serial.println(F("[OLED] Error: direccion I2C no configurada."));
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
