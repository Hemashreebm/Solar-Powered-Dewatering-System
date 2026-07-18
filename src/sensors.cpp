// ============================================================
// sensors.cpp — Ultrasonic JSN-SR04T + Float Sensor (FIXED v1.1)
// Fix: 15µs trigger pulse, 60ms inter-reading gap, 5-sample median,
//      configurable float polarity, warmup discard
// ============================================================
#include "sensors.h"
#include "pins.h"
#include "config.h"

// Global instance
SensorModule Sensors;

void SensorModule::begin() {
    pinMode(PIN_ULTRASONIC_TRIG, OUTPUT);
    pinMode(PIN_ULTRASONIC_ECHO, INPUT);
    pinMode(PIN_FLOAT_SENSOR,    INPUT_PULLUP);

    // Ensure trigger starts LOW
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
    delay(100);  // JSN-SR04T requires 100ms power-on stabilisation

    // Fill sample buffer with zero (safe)
    for (uint8_t i = 0; i < ULTRASONIC_SAMPLES; i++) _distSamples[i] = 0.0f;
    _sampleIdx   = 0;
    _healthy     = false;
    _floatPrev   = false;
    _warmupCount = 0;

    // Discard first N readings — JSN-SR04T is noisy at power-on
    Serial.println("[SENSOR] Warming up ultrasonic...");
    for (uint8_t i = 0; i < ULTRASONIC_WARMUP; i++) {
        readRawDistance();  // discard
        delay(80);          // 60ms min between JSN-SR04T readings
    }

    gLog.add(LOG_INFO, "Sensors: JSN-SR04T and Float initialized");
    Serial.println("[SENSOR] Warmup done — ultrasonic ready");
}

// ─── Single raw distance reading ────────────────────────────
float SensorModule::readRawDistance() {
    // Step 1: Ensure clean LOW before trigger
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
    delayMicroseconds(5);

    // Step 2: Trigger pulse — JSN-SR04T needs at least 10µs, use 15µs for reliability
    digitalWrite(PIN_ULTRASONIC_TRIG, HIGH);
    delayMicroseconds(ULTRASONIC_TRIG_US);   // 15µs (defined in config.h)
    digitalWrite(PIN_ULTRASONIC_TRIG, LOW);

    // Step 3: Wait for echo (30ms timeout = ~5m max range)
    uint32_t duration = pulseIn(PIN_ULTRASONIC_ECHO, HIGH, ULTRASONIC_TIMEOUT_US);

    if (duration == 0) {
        Serial.println("[SENSOR] Ultrasonic: echo timeout (check wiring / 5V power)");
        return -1.0f;  // Timeout — no echo received
    }

    // Step 4: Convert time to distance
    // Speed of sound ≈ 346 m/s at 25°C → 0.01715f cm/µs for round trip
    float dist = (float)duration * 0.01715f;

    Serial.printf("[SENSOR] Ultrasonic raw: %lu µs → %.1f cm\n", duration, dist);
    return dist;
}

// ─── 5-sample median filter (one new reading per call) ──────
float SensorModule::medianFilter() {
    float raw = readRawDistance();

    // On fault, fill with max distance (treat as empty tank)
    _distSamples[_sampleIdx] = (raw < 0.0f) ? MAX_DISTANCE_CM : raw;
    _sampleIdx = (_sampleIdx + 1) % ULTRASONIC_SAMPLES;

    // Sort a copy to find median
    float sorted[ULTRASONIC_SAMPLES];
    memcpy(sorted, _distSamples, sizeof(sorted));
    for (uint8_t i = 0; i < ULTRASONIC_SAMPLES - 1; i++) {
        for (uint8_t j = i + 1; j < ULTRASONIC_SAMPLES; j++) {
            if (sorted[j] < sorted[i]) {
                float tmp = sorted[i]; sorted[i] = sorted[j]; sorted[j] = tmp;
            }
        }
    }
    return sorted[ULTRASONIC_SAMPLES / 2];  // Middle value = median
}

// ─── Distance → water level % ───────────────────────────────
float SensorModule::distanceToWaterPct(float distCm) {
    // Sensor at top of tank.
    // Tank empty: distance = TANK_HEIGHT_CM + SENSOR_OFFSET_CM
    // Tank full:  distance = SENSOR_OFFSET_CM
    float emptyDist = TANK_HEIGHT_CM + SENSOR_OFFSET_CM;
    float fullDist  = SENSOR_OFFSET_CM;

    float clamped = constrain(distCm, fullDist, emptyDist);
    float pct = 100.0f - ((clamped - fullDist) / (emptyDist - fullDist)) * 100.0f;
    return constrain(pct, 0.0f, 100.0f);
}

// ─── Main update — called every INTERVAL_SENSOR_MS ──────────
void SensorModule::update() {
    // ── Ultrasonic ──────────────────────────────────────────
    float dist = medianFilter();

    bool fault = (dist < MIN_DISTANCE_CM || dist > MAX_DISTANCE_CM);

    if (fault) {
        _healthy = false;
        if (!gState.sensorFault) {
            gState.sensorFault = true;
            gLog.add(LOG_ERROR, "Sensor: Ultrasonic fault — check power and wiring");
        }
        // Hold last good distance value — don't override with bad reading
    } else {
        _healthy           = true;
        gState.sensorFault = false;
        gState.distanceCm  = dist;
    }

    gState.waterLevelPct = distanceToWaterPct(gState.distanceCm);

    Utils::debugPrintf("SENS", "Dist=%.1fcm  Level=%.1f%%  Fault=%s",
        gState.distanceCm, gState.waterLevelPct, fault ? "YES" : "NO");

    // ── Float Sensor ────────────────────────────────────────
    // FLOAT_ACTIVE_LOW = true → triggered when GPIO reads LOW (INPUT_PULLUP)
    bool rawRead = (digitalRead(PIN_FLOAT_SENSOR) == LOW);
    bool floatNow = FLOAT_ACTIVE_LOW ? rawRead : !rawRead;

    if (floatNow != _floatPrev) {
        gLog.add(LOG_INFO, floatNow
            ? "Float: TRIGGERED (water high)"
            : "Float: CLEAR");
        _floatPrev = floatNow;
        Serial.printf("[SENSOR] Float sensor: %s (GPIO=%d)\n",
            floatNow ? "TRIGGERED" : "CLEAR", digitalRead(PIN_FLOAT_SENSOR));
    }
    gState.floatTriggered = floatNow;
}
