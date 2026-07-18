// ============================================================
// utilities.cpp — System State, Event Log, Utility Functions
// ============================================================
#include "utilities.h"
#include <stdarg.h>
#include <Preferences.h>

// ─── Global Instances ──────────────────────────────────────
SystemState gState = {};
EventLog    gLog;

// ─── EventLog Implementation ───────────────────────────────
EventLog::EventLog() : _head(0), _count(0) {
    memset(_buf, 0, sizeof(_buf));
}

void EventLog::add(LogLevel level, const char* msg) {
    EventEntry& e = _buf[_head];
    e.timestamp = millis();
    e.level     = level;
    strncpy(e.message, msg, sizeof(e.message) - 1);
    e.message[sizeof(e.message) - 1] = '\0';

    _head = (_head + 1) % EVENT_LOG_SIZE;
    if (_count < EVENT_LOG_SIZE) _count++;

    // Echo to Serial
    if (DEBUG_ENABLED) {
        const char* lvl[] = { "INFO", "WARN", "ERRO" };
        Serial.printf("[%s][%8lu] %s\n", lvl[level], e.timestamp, msg);
    }
}

void EventLog::add(LogLevel level, const String& msg) {
    add(level, msg.c_str());
}

uint8_t EventLog::count() const { return _count; }

const EventEntry& EventLog::get(uint8_t idx) const {
    // Return entries in newest-first order
    int8_t realIdx = ((int16_t)_head - 1 - idx + EVENT_LOG_SIZE) % EVENT_LOG_SIZE;
    return _buf[realIdx];
}

void EventLog::fillJson(JsonArray& arr) const {
    uint8_t n = min(_count, (uint8_t)20);  // Return latest 20
    for (uint8_t i = 0; i < n; i++) {
        const EventEntry& e = get(i);
        JsonObject obj = arr.createNestedObject();
        obj["ts"]  = e.timestamp;
        obj["lvl"] = Utils::logLevelStr(e.level);
        obj["msg"] = e.message;
    }
}

// ─── Utils Namespace Implementation ────────────────────────
namespace Utils {

void debugPrint(const char* tag, const char* msg) {
    if (DEBUG_ENABLED) {
        Serial.printf("[%s] %s\n", tag, msg);
    }
}

void debugPrintf(const char* tag, const char* fmt, ...) {
    if (!DEBUG_ENABLED) return;
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    Serial.printf("[%s] %s\n", tag, buf);
}

String formatUptime(uint32_t seconds) {
    uint32_t h = seconds / 3600;
    uint32_t m = (seconds % 3600) / 60;
    uint32_t s = seconds % 60;
    char buf[16];
    snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, s);
    return String(buf);
}

String formatMillis(uint32_t ms) {
    return formatUptime(ms / 1000);
}

uint8_t voltageToPercent(float voltage, float vMin, float vMax) {
    if (voltage <= vMin) return 0;
    if (voltage >= vMax) return 100;
    return (uint8_t)(((voltage - vMin) / (vMax - vMin)) * 100.0f);
}

uint8_t signalToBar(int8_t rssi) {
    // rssi: 0-31 (TinyGSM). 99 = unknown
    if (rssi == 99 || rssi < 0) return 0;
    if (rssi >= 24) return 5;
    if (rssi >= 18) return 4;
    if (rssi >= 12) return 3;
    if (rssi >= 6)  return 2;
    if (rssi >= 2)  return 1;
    return 0;
}

const char* logLevelStr(LogLevel l) {
    switch (l) {
        case LOG_INFO:  return "info";
        case LOG_WARN:  return "warn";
        case LOG_ERROR: return "error";
    }
    return "info";
}

const char* boolStr(bool v) { return v ? "true" : "false"; }

void loadSettings() {
    Preferences prefs;
    prefs.begin("sys_settings", false);
    String phone = prefs.getString("phone_num", SMS_PHONE_NUMBER);
    strncpy(gState.smsPhoneNumber, phone.c_str(), sizeof(gState.smsPhoneNumber) - 1);
    gState.smsPhoneNumber[sizeof(gState.smsPhoneNumber) - 1] = '\0';
    prefs.end();
}

void savePhoneNumber(const char* phone) {
    Preferences prefs;
    prefs.begin("sys_settings", false);
    prefs.putString("phone_num", phone);
    strncpy(gState.smsPhoneNumber, phone, sizeof(gState.smsPhoneNumber) - 1);
    gState.smsPhoneNumber[sizeof(gState.smsPhoneNumber) - 1] = '\0';
    prefs.end();
    gLog.add(LOG_INFO, String("Phone number updated to: ") + phone);
}

} // namespace Utils
