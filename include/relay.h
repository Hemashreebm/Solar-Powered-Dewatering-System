#pragma once
// ============================================================
// relay.h — Relay and Pump Control Module
// ============================================================
#include <Arduino.h>
#include "utilities.h"

class RelayModule {
public:
    RelayModule() = default;

    // Call once in setup()
    void begin();

    // Automatic pump logic — call every INTERVAL_PUMP_LOGIC_MS
    void updateAutoLogic();

    // Manual control
    void pumpOn(const char* reason = "Manual");
    void pumpOff(const char* reason = "Manual");
    void togglePump();

    // Timeout & safety check — call in every loop tick
    void checkTimeout();

    bool isPumpOn()       const { return gState.pumpOn; }
    bool isTimedOut()     const { return gState.pumpTimedOut; }
    bool isCooldownDone() const;

private:
    void setRelay(bool on);
    void selfTest();   // Blink LEDs + buzz on boot to verify GPIO
};

extern RelayModule Relay;
