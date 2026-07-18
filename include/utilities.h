#pragma once
// ============================================================
// utilities.h — Logging, System State, Shared Structures
// ============================================================
#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"

// ─── Log Level Enum ────────────────────────────────────────
enum LogLevel { LOG_INFO, LOG_WARN, LOG_ERROR };

// ─── Event Log Entry ───────────────────────────────────────
struct EventEntry {
    uint32_t timestamp;      // millis()
    LogLevel level;
    char     message[80];
};

// ─── SMS Log Entry ─────────────────────────────────────────
struct SmsEntry {
    uint32_t timestamp;
    char     message[80];
    bool     sent;
};

// ─── Central System State ──────────────────────────────────
struct SystemState {
    // — Water Sensors —
    float    waterLevelPct;
    float    distanceCm;
    bool     floatTriggered;
    bool     sensorFault;

    // — Battery —
    float    batteryVoltage;
    uint8_t  batteryPct;
    bool     isCharging;
    float    solarVoltage;    // Estimated
    float    prevBattVoltage;

    // — Pump & Relay —
    bool     pumpOn;
    bool     relayOn;
    bool     manualMode;
    bool     pumpTimedOut;
    uint32_t pumpStartTime;
    uint32_t pumpLastOffTime;

    // — GSM —
    bool     simReady;
    int8_t   signalQuality;   // 0-31, 99=unknown
    uint8_t  signalBars;      // 0-5
    uint8_t  smsSentCount;
    char     lastSms[80];

    // — Indicators —
    bool     greenLedOn;
    bool     redLedOn;
    bool     buzzerOn;

    // — System —
    uint32_t uptime;          // seconds
    uint32_t bootTime;
    char     firmwareVer[12];
    char     wifiIp[16];
    char     smsPhoneNumber[16]; // Active target phone number
};

// ─── Circular Event Log ────────────────────────────────────
class EventLog {
public:
    EventLog();
    void     add(LogLevel level, const char* msg);
    void     add(LogLevel level, const String& msg);
    uint8_t  count() const;
    const EventEntry& get(uint8_t idx) const;
    void     fillJson(JsonArray& arr) const;

private:
    EventEntry _buf[EVENT_LOG_SIZE];
    uint8_t    _head;
    uint8_t    _count;
};

// ─── Utility Functions ─────────────────────────────────────
namespace Utils {
    void    debugPrint(const char* tag, const char* msg);
    void    debugPrintf(const char* tag, const char* fmt, ...);
    String  formatUptime(uint32_t seconds);
    String  formatMillis(uint32_t ms);
    uint8_t voltageToPercent(float voltage, float vMin, float vMax);
    uint8_t signalToBar(int8_t rssi);
    const char* logLevelStr(LogLevel l);
    const char* boolStr(bool v);
    void    loadSettings();
    void    savePhoneNumber(const char* phone);
}

// ─── Global State (defined in utilities.cpp) ───────────────
extern SystemState gState;
extern EventLog    gLog;
