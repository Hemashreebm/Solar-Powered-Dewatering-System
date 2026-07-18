#pragma once
// ============================================================
// battery.h — Battery Voltage, Percentage, Charging Detection
// ============================================================
#include <Arduino.h>
#include "utilities.h"

class BatteryModule {
public:
    BatteryModule() = default;

    // Call once in setup()
    void begin();

    // Call every INTERVAL_BATTERY_MS — fills gState battery fields
    void update();

    bool isLow()      const { return gState.batteryPct <= BATTERY_LOW_PCT; }
    bool isCritical() const { return gState.batteryPct <= BATTERY_CRITICAL_PCT; }

private:
    float    readRawVoltage();   // Returns battery voltage in V
    uint8_t  voltageToPercent(float v);
    bool     detectCharging();

    float    _voltageHistory[ADC_SAMPLES];
    uint8_t  _histIdx;
    bool     _initialized;
    float    _lastGoodVoltage;   // Fallback when ADC reads 0 (GPIO floating)
};

extern BatteryModule Battery;
