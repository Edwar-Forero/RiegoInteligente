#include "sht31_sensor.h"

#include <Adafruit_SHT31.h>
#include <cmath>

namespace {

Adafruit_SHT31* sht31 = nullptr;
bool sht31Ready = false;
uint8_t activeAddr = 0x00;

bool probeI2CAddress(TwoWire& wire, uint8_t addr) {
    wire.beginTransmission(addr);
    return wire.endTransmission() == 0;
}

bool tryBeginAt(TwoWire& wire, uint8_t addr) {
    if (!probeI2CAddress(wire, addr)) {
        return false;
    }
    if (sht31->begin(addr)) {
        activeAddr = addr;
        sht31Ready = true;
        Serial.printf("[SHT31] Sensor inicializado en direccion 0x%02X\n", activeAddr);
        return true;
    }
    return false;
}

} // namespace

uint8_t initSht31Sensor(TwoWire& wire, uint8_t i2cAddr) {
    if (sht31 == nullptr) {
        sht31 = new Adafruit_SHT31(&wire);
    }

    sht31Ready = false;
    activeAddr = 0x00;

    if (i2cAddr != 0x00) {
        tryBeginAt(wire, i2cAddr);
    } else {
        // Direccion aun pendiente en config.h: probar 0x44 y 0x45 tras el escaner
        if (!tryBeginAt(wire, 0x44)) {
            tryBeginAt(wire, 0x45);
        }
    }

    if (!sht31Ready) {
        Serial.println(F("[SHT31] Error: sensor no detectado en 0x44/0x45. Revisa conexiones."));
    }

    return activeAddr;
}

Sht31Data readSht31Sensor() {
    Sht31Data data;
    if (!sht31Ready || sht31 == nullptr) {
        return data;
    }

    const float temp = sht31->readTemperature();
    const float hum = sht31->readHumidity();

    if (std::isnan(temp) || std::isnan(hum)) {
        return data;
    }

    // Validacion basica de rango fisico del SHT31
    if (temp < -40.0f || temp > 125.0f || hum < 0.0f || hum > 100.0f) {
        return data;
    }

    data.temperatureC = temp;
    data.humidityPct = hum;
    data.valid = true;
    return data;
}
