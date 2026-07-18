#pragma once
// ============================================================
// gsm.h — SIM800L GSM Module Interface (TinyGSM)
// ============================================================
#include <Arduino.h>
#include "config.h"
#include "utilities.h"

// TinyGSM must be defined BEFORE including the header
#ifndef TINY_GSM_MODEM_SIM800
  #define TINY_GSM_MODEM_SIM800
#endif
#include <TinyGsmClient.h>

// ─── SMS Message Types ─────────────────────────────────────
enum SmsType {
    SMS_PUMP_ON,
    SMS_PUMP_OFF,
    SMS_WATER_HIGH,
    SMS_WATER_LOW,
    SMS_BATTERY_LOW,
    SMS_SENSOR_FAULT,
    SMS_SYSTEM_RESTART,
    SMS_CUSTOM
};

class GsmModule {
public:
    GsmModule();

    // Call once in setup()
    bool begin();

    // Call every INTERVAL_GSM_SIGNAL — updates signal quality
    void updateSignal();

    // Send predefined SMS
    bool sendSms(SmsType type, const char* extra = nullptr);

    // Send raw SMS text
    bool sendRawSms(const char* text);

    bool isReady()    const { return _ready; }
    bool isEnabled()  const { return SMS_ENABLED; }

private:
    bool     initModem();
    bool     waitForNetwork(uint32_t timeoutMs = 60000UL);
    void     buildMessage(SmsType type, const char* extra, char* buf, size_t bufLen);

    HardwareSerial _serial;
    TinyGsm        _modem;
    bool           _ready;
    uint32_t       _lastSmsTime;
    static const uint32_t SMS_THROTTLE_MS = 5000UL;  // Min gap between SMS
};

extern GsmModule GSM;
