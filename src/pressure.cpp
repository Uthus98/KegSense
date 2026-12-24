#include <Arduino.h>
#include <atomic>
#include <math.h>

#include "config.h"
#include "pressure.h"
#include "settings.h"

namespace
{
    constexpr unsigned SAMPLE_COUNT = 32;
    constexpr uint32_t SAMPLE_INTERVAL_MS = 30;
    constexpr float DIVIDER_INVERSE = 2.0f; // Two 10 kΩ resistors.
    constexpr float ZERO_SENSOR_MV = 526.0f;
    constexpr float SENSOR_MV_PER_BAR = 750.0f;

    struct PressureChannel
    {
        std::atomic<float> bar{NAN};
        uint32_t sumMv = 0;
        unsigned sampleCount = 0;
    };

    PressureChannel channels[MAX_KEGS];
    uint32_t lastSampleAt = 0;
}

void pressureBegin()
{
    for (size_t i = 0; i < getActiveKegCount(); ++i)
    {
        if (isPressureFeatureEnabled(i))
            analogSetPinAttenuation(PRESSURE_SENSOR_PINS[i], ADC_11db);
    }
}

void pressureLoop()
{
    const uint32_t now = millis();
    if (now - lastSampleAt < SAMPLE_INTERVAL_MS)
        return;
    lastSampleAt = now;
    for (size_t i = 0; i < getActiveKegCount(); ++i)
    {
        if (!isPressureFeatureEnabled(i))
            continue;

        PressureChannel& channel = channels[i];
        channel.sumMv += analogReadMilliVolts(PRESSURE_SENSOR_PINS[i]);
        if (++channel.sampleCount < SAMPLE_COUNT)
            continue;

        const float sensorMv = DIVIDER_INVERSE * channel.sumMv / SAMPLE_COUNT;
        // Suppress implausible readings, including a signal pulled to ground.
        channel.bar = sensorMv >= 350.0f && sensorMv <= 4750.0f
            ? max(0.0f, (sensorMv - ZERO_SENSOR_MV) / SENSOR_MV_PER_BAR)
            : NAN;
        channel.sumMv = 0;
        channel.sampleCount = 0;
    }
}

float getPressureBar(size_t index)
{
    return index < MAX_KEGS ? channels[index].bar.load() : NAN;
}
