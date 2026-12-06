#include "i2c_scanner.h"

bool initI2CBus(int8_t sdaPin, int8_t sclPin, uint32_t clockHz) {
    if (sdaPin < 0 || sclPin < 0) {
        Serial.println(F("[I2C] Error: pines SDA/SCL no asignados."));
        return false;
    }

    if (!Wire.begin(sdaPin, sclPin)) {
        Serial.println(F("[I2C] Error al inicializar Wire."));
        return false;
    }

    Wire.setClock(clockHz);
    Serial.printf("[I2C] Bus inicializado en SDA=GPIO%d, SCL=GPIO%d (%lu Hz)\n",
                  sdaPin, sclPin, static_cast<unsigned long>(clockHz));
    return true;
}

uint8_t scanI2CBus() {
    uint8_t foundCount = 0;

    Serial.println(F("[I2C] Escaneando direcciones 0x08..0x77..."));
    for (uint8_t address = 0x08; address <= 0x77; ++address) {
        Wire.beginTransmission(address);
        const uint8_t error = Wire.endTransmission();

        if (error == 0) {
            Serial.printf("  -> Dispositivo I2C encontrado en 0x%02X", address);
            if (address == 0x3C || address == 0x3D) {
                Serial.print(F(" (probable OLED SSD1306)"));
            } else if (address == 0x44 || address == 0x45) {
                Serial.print(F(" (probable SHT31)"));
            }
            Serial.println();
            foundCount++;
        } else if (error == 4) {
            Serial.printf("  -> Error desconocido en direccion 0x%02X\n", address);
        }
    }

    if (foundCount == 0) {
        Serial.println(F("[I2C] No se encontraron dispositivos. Revisa VCC (3.3V), GND, SDA y SCL."));
    } else {
        Serial.printf("[I2C] Total detectados: %u\n", foundCount);
    }

    return foundCount;
}
