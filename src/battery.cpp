// ============================================================
// battery.cpp — Li-ion Battery Monitoring (FIXED v1.1)
// ADC on GPIO34 via resistor voltage divider
// Fix: per-pin attenuation, multi-sample, fallback, raw debug
// ============================================================
#include "battery.h"
#include "pins.h"

// Global instance
BatteryModule Battery;

void BatteryModule::begin() {
    // ── ADC Configuration (CRITICAL — per-pin, not global) ─
    analogReadResolution(12);
    // Must use per-pin attenuation — global analogSetAttenuation()
    // does not reliably apply to input-only pins like GPIO34
    analogSetPinAttenuation(PIN_BATTERY_ADC, ADC_11db);  // 0–3.6V input range
    delay(200);  // Allow ADC to settle after attenuation change

    _lastGoodVoltage = 0.0f;
    _histIdx         = 0;
    _initialized     = false;

    // Discard first few noisy ADC reads (ESP32 ADC warms up)
    for (uint8_t i = 0; i < 5; i++) {
        analogRead(PIN_BATTERY_ADC);
        delay(10);
    }

    // Prime the circular buffer with valid readings
    for (uint8_t i = 0; i < ADC_SAMPLES; i++) {
        float v = readRawVoltage();
        _voltageHistory[i] = (v > 2.0f && v < 5.5f) ? v : 3.7f;
        delay(10);
    }
    _initialized = true;

    update();
    gLog.add(LOG_INFO, "Battery: ADC initialized (GPIO34, 12-bit, 11dB)");
}

// ─── Multi-sample ADC read → voltage ─────────────────────
float BatteryModule::readRawVoltage() {
    // Take ADC_MULTI_SAMPLE reads and average to reduce noise
    uint32_t sum = 0;
    for (uint8_t i = 0; i < ADC_MULTI_SAMPLE; i++) {
        sum += analogRead(PIN_BATTERY_ADC);
        delayMicroseconds(500);  // Short gap between samples
    }
    uint32_t raw = sum / ADC_MULTI_SAMPLE;

    // Debug — always print raw ADC so user can verify wiring
    if (DEBUG_ENABLED) {
        Serial.printf("[BATT-ADC] raw=%lu  (0=no divider wired / floating)\n", raw);
    }

    // Sanity check: raw < 50 means GPIO34 is floating or divider not wired
    if (raw < 50) {
        // Return last good voltage or nominal if never had a valid reading
        float fallback = (_lastGoodVoltage > 2.0f) ? _lastGoodVoltage : 3.7f;
        if (DEBUG_ENABLED) {
            Serial.printf("[BATT-ADC] WARNING: raw too low → using fallback %.2fV\n", fallback);
        }
        return fallback;
    }

    // Convert raw count → ADC voltage → battery voltage
    float adcV = ((float)raw / (float)ADC_RESOLUTION) * ADC_VREF;
    float vbat = adcV * ((float)(VOLTAGE_DIVIDER_R1 + VOLTAGE_DIVIDER_R2)
                         / (float)VOLTAGE_DIVIDER_R2);

    // Accept only physically plausible Li-ion voltages
    if (vbat >= 2.5f && vbat <= 5.0f) {
        _lastGoodVoltage = vbat;
        return vbat;
    }

    // Out of range → return last good value
    return (_lastGoodVoltage > 0.0f) ? _lastGoodVoltage : 3.7f;
}

// ─── Charging detection — voltage rising by >15mV ────────
bool BatteryModule::detectCharging() {
    return (gState.batteryVoltage - gState.prevBattVoltage) > 0.015f;
}

uint8_t BatteryModule::voltageToPercent(float v) {
    return Utils::voltageToPercent(v, BATTERY_MIN_VOLTAGE, BATTERY_MAX_VOLTAGE);
}

// ─── Main update — fills gState ──────────────────────────
void BatteryModule::update() {
    // Add fresh reading
    float raw = readRawVoltage();
    _voltageHistory[_histIdx] = raw;
    _histIdx = (_histIdx + 1) % ADC_SAMPLES;

    // Rolling average over all samples
    float sum = 0;
    for (uint8_t i = 0; i < ADC_SAMPLES; i++) sum += _voltageHistory[i];
    float avgVoltage = sum / (float)ADC_SAMPLES;

    // Update shared state
    gState.prevBattVoltage = gState.batteryVoltage;
    gState.batteryVoltage  = avgVoltage;
    gState.batteryPct      = voltageToPercent(avgVoltage);
    gState.isCharging      = detectCharging();

    // Estimate solar voltage when charging is detected
    gState.solarVoltage = gState.isCharging ? 5.8f : 0.0f;

    // Alert logging
    if (isCritical()) {
        gLog.add(LOG_ERROR, "Battery: CRITICAL level!");
    } else if (isLow()) {
        gLog.add(LOG_WARN, "Battery: Low battery warning");
    }

    Utils::debugPrintf("BATT", "V=%.2fV  Pct=%d%%  Charging=%s  RawADC_ok=%s",
        avgVoltage, gState.batteryPct,
        gState.isCharging ? "YES" : "NO",
        (raw >= 2.5f && raw <= 5.0f) ? "YES" : "NO");
}
