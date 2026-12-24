#pragma once

#include <stddef.h>

void pressureBegin();
void pressureLoop();
float getPressureBar(size_t index);
float getPressureSensorMv(size_t index);
bool savePressureCalibration(size_t index, float zeroMv, float referenceMv, float referenceBar);
