// ============================================================
// relay.cpp — Relay + Pump + LED + Buzzer Control (FIXED v1.1)
// Fix: configurable polarity, startup test, tone buzzer
// ============================================================
#include "relay.h"
#include "pins.h"
#include "gsm.h"

// Global instance
RelayModule Relay;

// ─── Polarity helpers ────────────────────────────────────────
inline void setLedGreen(bool on) {
    digitalWrite(PIN_LED_GREEN, (LED_ACTIVE_HIGH ? on : !on) ? HIGH : LOW);
}
inline void setLedRed(bool on) {
    digitalWrite(PIN_LED_RED, (LED_ACTIVE_HIGH ? on : !on) ? HIGH : LOW);
}
inline void setBuzzerPin(bool on) {
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

void RelayModule::begin() {
    pinMode(PIN_RELAY,     OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_RED,   OUTPUT);
    pinMode(PIN_BUZZER,    OUTPUT);

    // Start in safe OFF state
    setRelay(false);
    setLedGreen(false);
    setLedRed(false);
    setBuzzerPin(false);

    gState.pumpOn          = false;
    gState.relayOn         = false;
    gState.pumpTimedOut    = false;
    gState.pumpStartTime   = 0;
    gState.pumpLastOffTime = 0;

    gLog.add(LOG_INFO, "Relay: Hardware initialized");

    // ── Startup Self-Test ──────────────────────────────────
    // Blinks LEDs and buzzes once to confirm GPIO is working
    Serial.println("[RELAY] Running startup self-test...");
    selfTest();
}

// ─── Startup self-test: blink LEDs + buzz ───────────────────
void RelayModule::selfTest() {
    // Green LED on 300ms
    setLedGreen(true);  delay(300);  setLedGreen(false);  delay(100);
    // Red LED on 300ms
    setLedRed(true);    delay(300);  setLedRed(false);    delay(100);
    // Both together 200ms
    setLedGreen(true);  setLedRed(true);  delay(200);
    setLedGreen(false); setLedRed(false); delay(100);
    // Buzzer beep (short) — confirms buzzer is wired and working
    setBuzzerPin(true);  delay(150);  setBuzzerPin(false);
    Serial.println("[RELAY] Self-test done — if LEDs/buzzer did not activate, check wiring and polarity in config.h");
    gLog.add(LOG_INFO, "Relay: Startup self-test done");
}

// ─── Low-level relay toggle ──────────────────────────────────
void RelayModule::setRelay(bool on) {
    // RELAY_ACTIVE_HIGH = false (common relay module) → LOW = ON
    bool pin = RELAY_ACTIVE_HIGH ? on : !on;
    digitalWrite(PIN_RELAY, pin ? HIGH : LOW);
    gState.relayOn = on;
    gState.pumpOn  = on;
    Serial.printf("[RELAY] Relay %s (GPIO%d = %s)\n",
        on ? "ON" : "OFF", PIN_RELAY, (pin ? "HIGH" : "LOW"));
}

// ─── Cooldown check ──────────────────────────────────────────
bool RelayModule::isCooldownDone() const {
    if (gState.pumpLastOffTime == 0) return true;
    return (millis() - gState.pumpLastOffTime) >= PUMP_COOLDOWN_MS;
}

// ─── Pump ON ─────────────────────────────────────────────────
void RelayModule::pumpOn(const char* reason) {
    if (gState.pumpOn) return;

    if (!isCooldownDone()) {
        uint32_t remaining = (PUMP_COOLDOWN_MS - (millis() - gState.pumpLastOffTime)) / 1000;
        char msg[80];
        snprintf(msg, sizeof(msg), "Relay: Pump blocked — cooldown %lus remaining", remaining);
        gLog.add(LOG_WARN, msg);
        return;
    }

    setRelay(true);
    gState.pumpStartTime = millis();
    gState.pumpTimedOut  = false;

    char msg[80];
    snprintf(msg, sizeof(msg), "Relay: Pump ON [%s] Level=%.1f%%", reason, gState.waterLevelPct);
    gLog.add(LOG_INFO, msg);

    GSM.sendSms(SMS_PUMP_ON);
}

// ─── Pump OFF ────────────────────────────────────────────────
void RelayModule::pumpOff(const char* reason) {
    if (!gState.pumpOn) return;

    setRelay(false);
    gState.pumpLastOffTime = millis();

    char msg[80];
    snprintf(msg, sizeof(msg), "Relay: Pump OFF [%s] Level=%.1f%%", reason, gState.waterLevelPct);
    gLog.add(LOG_INFO, msg);

    GSM.sendSms(SMS_PUMP_OFF);
}

void RelayModule::togglePump() {
    if (gState.pumpOn) pumpOff("Manual toggle");
    else               pumpOn("Manual toggle");
}

// ─── Safety timeout ──────────────────────────────────────────
void RelayModule::checkTimeout() {
    if (!gState.pumpOn) return;
    if (millis() - gState.pumpStartTime >= PUMP_TIMEOUT_MS) {
        gState.pumpTimedOut = true;
        pumpOff("TIMEOUT safety stop");
        gLog.add(LOG_WARN, "Relay: Pump TIMEOUT — auto stopped");
    }
}

// ─── Automatic control logic ─────────────────────────────────
void RelayModule::updateAutoLogic() {
    if (gState.manualMode) return;
    if (gState.sensorFault) return;

    float level = gState.waterLevelPct;
    bool  flt   = gState.floatTriggered;

    if (!gState.pumpOn) {
        if (level >= WATER_HIGH_PCT || flt) {
            pumpOn("Auto: high water");
            if (flt) GSM.sendSms(SMS_WATER_HIGH);
        }
    } else {
        if (level <= WATER_LOW_PCT && !flt) {
            pumpOff("Auto: low water");
            GSM.sendSms(SMS_WATER_LOW);
        }
    }

    // ── LED status ───────────────────────────────────────────
    bool fault   = gState.sensorFault || gState.pumpTimedOut;
    bool pumpRun = gState.pumpOn;

    gState.greenLedOn = pumpRun;
    gState.redLedOn   = fault;

    setLedGreen(pumpRun);
    setLedRed(fault);

    // ── Buzzer (critical water level) ────────────────────────
    bool buzz = (level >= WATER_CRITICAL_PCT);
    if (buzz != gState.buzzerOn) {
        setBuzzerPin(buzz);
        gState.buzzerOn = buzz;
        if (buzz) gLog.add(LOG_WARN, "BUZZER: Critical water level!");
    }
}
