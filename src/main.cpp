// ============================================================
// main.cpp — Program Entry Point v1.1
// Added: Firebase push schedule, improved startup logging
// ============================================================
#include <Arduino.h>
#include <esp_task_wdt.h>

#include "config.h"
#include "pins.h"
#include "utilities.h"
#include "sensors.h"
#include "battery.h"
#include "gsm.h"
#include "relay.h"
#include "oled.h"
#include "web.h"

// ─── millis() Scheduler ──────────────────────────────────────
static uint32_t lastSensorMs      = 0;
static uint32_t lastBatteryMs     = 0;
static uint32_t lastPumpLogicMs   = 0;
static uint32_t lastOledMs        = 0;
static uint32_t lastWsBroadcastMs = 0;
static uint32_t lastGsmSignalMs   = 0;
static uint32_t lastUptimeMs      = 0;
static uint32_t lastFirebaseMs    = 0;

// SMS dedup flags
static bool battLowSmsSent     = false;
static bool sensorFaultSmsSent = false;

static void initHardware();
static void initModules();
static void handleAlerts();

// ============================================================
void setup() {
    Serial.begin(SERIAL_BAUD_RATE);
    delay(500);
    Serial.println("\n\n╔═════════════════════════════════════════╗");
    Serial.println("║  Solar Powered Dewatering System       ║");
    Serial.printf ("║  Firmware v%-29s║\n", FIRMWARE_VERSION);
    Serial.println("╚═════════════════════════════════════════╝\n");

    // Load persisted settings (like custom SMS number) from NVS
    Utils::loadSettings();

    // Hardware watchdog — resets ESP if blocked > WDT_TIMEOUT_SECONDS
    esp_task_wdt_init(WDT_TIMEOUT_SECONDS, true);
    esp_task_wdt_add(NULL);

    strncpy(gState.firmwareVer, FIRMWARE_VERSION, sizeof(gState.firmwareVer));
    gState.manualMode    = false;
    gState.bootTime      = millis();
    gState.waterLevelPct = 0.0f;
    gState.distanceCm    = TANK_HEIGHT_CM;

    initHardware();
    initModules();

    gLog.add(LOG_INFO, "System startup complete v" FIRMWARE_VERSION);
    Serial.println("\n[MAIN] System ready — all modules initialized\n");
}

static void initHardware() {
    pinMode(PIN_BUILTIN_LED, OUTPUT);
    digitalWrite(PIN_BUILTIN_LED, HIGH);  // ON during boot
}

static void initModules() {
    Serial.println("[MAIN] Init: Sensors");
    Sensors.begin();

    Serial.println("[MAIN] Init: Battery ADC");
    Battery.begin();

    Serial.println("[MAIN] Init: OLED");
    OLED.begin();

    Serial.println("[MAIN] Init: Relay + LEDs + Buzzer (self-test will run)");
    Relay.begin();

    Serial.println("[MAIN] Init: GSM SIM800L");
    bool gsmOk = GSM.begin();
    if (!gsmOk) {
        OLED.showFault("GSM init failed");
        delay(2000);
    }

    Serial.println("[MAIN] Init: Web Server + WiFi");
    bool webOk = WebApp.begin();
    if (!webOk) {
        OLED.showFault("Web init failed");
        delay(2000);
    }

    GSM.sendSms(SMS_SYSTEM_RESTART);

    digitalWrite(PIN_BUILTIN_LED, LOW);
    Serial.println("[MAIN] All modules ready");
}

// ============================================================
void loop() {
    esp_task_wdt_reset();

    uint32_t now = millis();

    // ── Sensors ──────────────────────────────────────────────
    if (now - lastSensorMs >= INTERVAL_SENSOR_MS) {
        lastSensorMs = now;
        Sensors.update();
    }

    // ── Battery ──────────────────────────────────────────────
    if (now - lastBatteryMs >= INTERVAL_BATTERY_MS) {
        lastBatteryMs = now;
        Battery.update();
    }

    // ── Pump auto-logic + timeout ─────────────────────────────
    if (now - lastPumpLogicMs >= INTERVAL_PUMP_LOGIC_MS) {
        lastPumpLogicMs = now;
        Relay.updateAutoLogic();
        Relay.checkTimeout();
    }

    // ── OLED ─────────────────────────────────────────────────
    if (now - lastOledMs >= INTERVAL_OLED_MS) {
        lastOledMs = now;
        OLED.update();
    }

    // ── WebSocket broadcast ───────────────────────────────────
    if (now - lastWsBroadcastMs >= INTERVAL_WS_BROADCAST) {
        lastWsBroadcastMs = now;
        WebApp.broadcastTelemetry();
    }

    // ── Firebase push ─────────────────────────────────────────
    if (FIREBASE_ENABLED && (now - lastFirebaseMs >= FIREBASE_PUSH_MS)) {
        lastFirebaseMs = now;
        WebApp.pushToFirebase();
    }

    // ── GSM signal ────────────────────────────────────────────
    if (now - lastGsmSignalMs >= INTERVAL_GSM_SIGNAL) {
        lastGsmSignalMs = now;
        GSM.updateSignal();
    }

    // ── Uptime ───────────────────────────────────────────────
    if (now - lastUptimeMs >= 1000UL) {
        lastUptimeMs = now;
        gState.uptime = (now - gState.bootTime) / 1000UL;
    }

    // ── Alerts (deduped SMS) ─────────────────────────────────
    handleAlerts();

    yield();
}

static void handleAlerts() {
    // Battery low SMS (only send once per low event)
    if (Battery.isLow() && !battLowSmsSent) {
        GSM.sendSms(SMS_BATTERY_LOW);
        battLowSmsSent = true;
        gLog.add(LOG_WARN, "Alert: Battery low SMS sent");
    } else if (!Battery.isLow()) {
        battLowSmsSent = false;
    }

    // Sensor fault SMS
    if (gState.sensorFault && !sensorFaultSmsSent) {
        GSM.sendSms(SMS_SENSOR_FAULT);
        sensorFaultSmsSent = true;
        gLog.add(LOG_ERROR, "Alert: Sensor fault SMS sent");
    } else if (!gState.sensorFault) {
        sensorFaultSmsSent = false;
    }
}
