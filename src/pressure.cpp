#include <Arduino.h>
#include <Preferences.h>
#include <atomic>
#include <math.h>
#include <mutex>

#include "config.h"
#include "pressure.h"
#include "settings.h"

namespace
{
    constexpr unsigned SAMPLE_COUNT = 32;
    constexpr uint32_t SAMPLE_INTERVAL_MS = 30;
    constexpr float DIVIDER_INVERSE = 2.0f; // Two 10 kΩ resistors.
    struct Calibration
    {
        float zeroMv;
        float mvPerBar;
    };

    Preferences pressurePrefs;
    std::mutex calibrationMutex;
    bool storageReady = false;

    bool validSignal(float mv)
    {
        return mv >= 350.0f && mv <= 4750.0f;
    }

    bool validCalibration(const Calibration& calibration)
    {
        return validSignal(calibration.zeroMv) &&
               calibration.mvPerBar >= 400.0f && calibration.mvPerBar <= 1200.0f;
    }

    struct PressureChannel
    {
        std::atomic<float> sensorMv{NAN};
        Calibration calibration{526.0f, 750.0f};
        uint32_t sumMv = 0;
        unsigned sampleCount = 0;
    };

    PressureChannel channels[MAX_KEGS];
    uint32_t lastSampleAt = 0;
}

void pressureBegin()
{
    storageReady = pressurePrefs.begin("pressure", false);
    for (size_t i = 0; i < getActiveKegCount(); ++i)
    {
        if (!isPressureFeatureEnabled(i))
            continue;

        analogSetPinAttenuation(PRESSURE_SENSOR_PINS[i], ADC_11db);
        const String key = "keg" + String(i);
        Calibration saved{};
        if (storageReady && pressurePrefs.getBytesLength(key.c_str()) == sizeof(saved) &&
            pressurePrefs.getBytes(key.c_str(), &saved, sizeof(saved)) == sizeof(saved) &&
            validCalibration(saved))
            channels[i].calibration = saved;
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
        channel.sensorMv = validSignal(sensorMv) ? sensorMv : NAN;
        channel.sumMv = 0;
        channel.sampleCount = 0;
    }
}

float getPressureSensorMv(size_t index)
{
    return index < MAX_KEGS ? channels[index].sensorMv.load() : NAN;
}

float getPressureBar(size_t index)
{
    if (index >= MAX_KEGS)
        return NAN;

    const float mv = getPressureSensorMv(index);
    if (!isfinite(mv))
        return NAN;

    const std::lock_guard<std::mutex> lock(calibrationMutex);
    const Calibration& calibration = channels[index].calibration;
    return max(0.0f, (mv - calibration.zeroMv) / calibration.mvPerBar);
}

bool savePressureCalibration(size_t index, float zeroMv, float referenceMv, float referenceBar)
{
    if (index >= getActiveKegCount() || !isPressureFeatureEnabled(index) ||
        !storageReady || !validSignal(referenceMv) ||
        !(referenceBar >= 0.1f && referenceBar <= 5.0f))
        return false;

    const Calibration calibration{zeroMv, (referenceMv - zeroMv) / referenceBar};
    if (!validCalibration(calibration))
        return false;

    const String key = "keg" + String(index);
    const std::lock_guard<std::mutex> lock(calibrationMutex);
    if (pressurePrefs.putBytes(key.c_str(), &calibration, sizeof(calibration)) != sizeof(calibration))
        return false;

    channels[index].calibration = calibration;
    return true;
}
