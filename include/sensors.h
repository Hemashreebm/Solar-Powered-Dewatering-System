#pragma once
// ============================================================
// sensors.h — Ultrasonic + Float Sensor Interface
// ============================================================
#include <Arduino.h>
#include "utilities.h"

class SensorModule {
public:
    SensorModule() = default;

    // Call once in setup()
    void begin();

    // Call every INTERVAL_SENSOR_MS — fills gState fields
    void update();

    // Returns true if ultrasonic gives valid reading
    bool isHealthy() const { return _healthy; }

private:
    // Ultrasonic
    float    readRawDistance();      // Returns distance in cm
    float    medianFilter();         // Median of ULTRASONIC_SAMPLES readings
    float    distanceToWaterPct(float distCm);

    // State
    bool     _healthy;
    float    _distSamples[ULTRASONIC_SAMPLES];
    uint8_t  _sampleIdx;
    uint8_t  _warmupCount;           // Discard first N readings
    bool     _floatPrev;             // For edge detection
};

extern SensorModule Sensors;
