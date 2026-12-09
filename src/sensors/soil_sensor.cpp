#include "soil_sensor.h"
#include "config.h"

namespace {

int8_t soilAdcPin = -1;
bool soilReady = false;

float mapRawToPercent(int rawValue, int dryRaw, int wetRaw) {
    if (dryRaw == wetRaw) {
        return 0.0f;
    }

    // Soporta automaticamente sensores donde wetRaw < dryRaw o wetRaw > dryRaw
    const float ratio = static_cast<float>(rawValue - dryRaw) /
                        static_cast<float>(wetRaw - dryRaw);
    const float pct = ratio * 100.0f;

    if (pct < 0.0f) {
        return 0.0f;
    }
    if (pct > 100.0f) {
        return 100.0f;
    }
    return pct;
}

} // namespace

bool initSoilSensor(int8_t adcPin) {
    if (adcPin < 0) {
        Serial.println(F("[SOIL] Error: pin ADC no asignado."));
        soilReady = false;
        return false;
    }

    soilAdcPin = adcPin;
    pinMode(soilAdcPin, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(static_cast<uint8_t>(soilAdcPin), ADC_11db);

    soilReady = true;
    Serial.printf("[SOIL] Sensor capacitivo configurado en GPIO%d (ADC1 12-bit, 11dB)\n",
                  soilAdcPin);
    return true;
}

SoilData readSoilSensor(int dryRaw, int wetRaw, uint8_t samples) {
    SoilData data;
    if (!soilReady || soilAdcPin < 0) {
        return data;
    }

    const uint8_t count = (samples == 0) ? 1 : samples;
    long sum = 0;
    for (uint8_t i = 0; i < count; ++i) {
        sum += analogRead(soilAdcPin);
    }

    data.raw = static_cast<int>(sum / count);
    data.valid = (data.raw >= SOIL_RAW_MIN_VALID && data.raw <= SOIL_RAW_MAX_VALID);
    data.calibrated = (dryRaw != wetRaw);

    if (data.calibrated) {
        data.percent = mapRawToPercent(data.raw, dryRaw, wetRaw);
    }

    return data;
}
