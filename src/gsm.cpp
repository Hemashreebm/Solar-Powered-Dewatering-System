// ============================================================
// gsm.cpp — SIM800L GSM Module via TinyGSM
// UART2: TX=GPIO17, RX=GPIO18
// ============================================================
#include "gsm.h"
#include "pins.h"
#include <esp_task_wdt.h>

// Global instance
// HardwareSerial(2) = UART2
GsmModule GSM;

// Constructor — bind _serial to UART2, pass to TinyGsm
GsmModule::GsmModule()
    : _serial(2)
    , _modem(_serial)
    , _ready(false)
    , _lastSmsTime(0)
{}

bool GsmModule::begin() {
    // Start UART2 with custom RX/TX pins
    _serial.begin(GSM_BAUD_RATE, SERIAL_8N1, PIN_SIM800_RX, PIN_SIM800_TX);
    delay(300);

    gLog.add(LOG_INFO, "GSM: Initializing SIM800L...");

    if (!initModem()) {
        gLog.add(LOG_ERROR, "GSM: Modem init FAILED");
        gState.simReady    = false;
        gState.signalBars  = 0;
        return false;
    }

    gLog.add(LOG_INFO, "GSM: Modem OK — waiting for network...");

    if (!waitForNetwork(60000UL)) {
        gLog.add(LOG_WARN, "GSM: Network not available");
        gState.simReady = false;
        return false;
    }

    gState.simReady = true;
    gLog.add(LOG_INFO, "GSM: Network registered — SIM ready");

    updateSignal();
    return true;
}

bool GsmModule::initModem() {
    // Restart modem
    _modem.restart();
    delay(3000);

    // Test AT communication
    if (!_modem.testAT(5000)) {
        return false;
    }

    // Set SMS text mode
    _modem.sendAT("+CMGF=1");
    _modem.waitResponse(2000);

    // Set character set
    _modem.sendAT("+CSCS=\"GSM\"");
    _modem.waitResponse(2000);

    return true;
}

bool GsmModule::waitForNetwork(uint32_t timeoutMs) {
    uint32_t start = millis();
    while (millis() - start < timeoutMs) {
        esp_task_wdt_reset(); // Feed the watchdog timer
        if (_modem.isNetworkConnected()) return true;
        delay(1000);
    }
    return false;
}

void GsmModule::updateSignal() {
    if (!_ready && !gState.simReady) return;

    int8_t quality = _modem.getSignalQuality();
    gState.signalQuality = quality;
    gState.signalBars    = Utils::signalToBar(quality);

    Utils::debugPrintf("GSM", "Signal: %d (%d bars)", quality, gState.signalBars);
}

// ─── Build typed SMS message ────────────────────────────────
void GsmModule::buildMessage(SmsType type, const char* extra, char* buf, size_t bufLen) {
    char ts[20];
    uint32_t uptime = gState.uptime;
    snprintf(ts, sizeof(ts), "%02lu:%02lu:%02lu",
             uptime / 3600, (uptime % 3600) / 60, uptime % 60);

    switch (type) {
        case SMS_PUMP_ON:
            snprintf(buf, bufLen,
                "Solar Powered Dewatering System ALERT\nPump STARTED\nWater Level: %.1f%%\nDist: %.1fcm\nTime: %s",
                gState.waterLevelPct, gState.distanceCm, ts);
            break;
        case SMS_PUMP_OFF:
            snprintf(buf, bufLen,
                "Solar Powered Dewatering System ALERT\nPump STOPPED\nWater Level: %.1f%%\nDist: %.1fcm\nTime: %s",
                gState.waterLevelPct, gState.distanceCm, ts);
            break;
        case SMS_WATER_HIGH:
            snprintf(buf, bufLen,
                "Solar Powered Dewatering System ALERT\nWater Level HIGH: %.1f%%\nFloat: %s\nTime: %s",
                gState.waterLevelPct, gState.floatTriggered ? "Triggered" : "Clear", ts);
            break;
        case SMS_WATER_LOW:
            snprintf(buf, bufLen,
                "Solar Powered Dewatering System INFO\nWater Level LOW: %.1f%%\nPump auto-stopped\nTime: %s",
                gState.waterLevelPct, ts);
            break;
        case SMS_BATTERY_LOW:
            snprintf(buf, bufLen,
                "Solar Powered Dewatering System ALERT\nBattery LOW: %d%% (%.2fV)\nCharging: %s\nTime: %s",
                gState.batteryPct, gState.batteryVoltage,
                gState.isCharging ? "Yes" : "No", ts);
            break;
        case SMS_SENSOR_FAULT:
            snprintf(buf, bufLen,
                "Solar Powered Dewatering System FAULT\nSensor ERROR detected\nCheck ultrasonic wiring\nTime: %s", ts);
            break;
        case SMS_SYSTEM_RESTART:
            snprintf(buf, bufLen,
                "Solar Powered Dewatering System INFO\nSystem RESTARTED\nFirmware: %s\nTime: %s",
                FIRMWARE_VERSION, ts);
            break;
        case SMS_CUSTOM:
            snprintf(buf, bufLen, "Solar Powered Dewatering System: %s [%s]", extra ? extra : "", ts);
            break;
        default:
            snprintf(buf, bufLen, "Solar Powered Dewatering System: Unknown event");
            break;
    }
}

bool GsmModule::sendSms(SmsType type, const char* extra) {
    if (!SMS_ENABLED) return false;
    if (!gState.simReady) {
        gLog.add(LOG_WARN, "GSM: SMS skipped — SIM not ready");
        return false;
    }

    // Throttle: don't send faster than SMS_THROTTLE_MS
    if (millis() - _lastSmsTime < SMS_THROTTLE_MS) {
        return false;
    }

    char msg[160];
    buildMessage(type, extra, msg, sizeof(msg));
    return sendRawSms(msg);
}

bool GsmModule::sendRawSms(const char* text) {
    if (!SMS_ENABLED) return false;

    gLog.add(LOG_INFO, String("GSM: Sending SMS → ") + String(gState.smsPhoneNumber));

    bool ok = _modem.sendSMS(gState.smsPhoneNumber, text);

    if (ok) {
        gState.smsSentCount++;
        strncpy(gState.lastSms, text, sizeof(gState.lastSms) - 1);
        _lastSmsTime = millis();
        gLog.add(LOG_INFO, "GSM: SMS sent OK");
    } else {
        gLog.add(LOG_ERROR, "GSM: SMS send FAILED");
    }
    return ok;
}
