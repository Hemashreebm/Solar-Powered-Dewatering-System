// ============================================================
// oled.cpp — SSD1306 OLED Multi-Page Display
// I2C: SDA=GPIO21, SCL=GPIO22
// ============================================================
#include "oled.h"
#include "pins.h"
#include "config.h"
#include <Wire.h>

// Global instance
OledModule OLED;

OledModule::OledModule()
    : _display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1)
    , _page(0)
    , _lastCycle(0)
    , _ok(false)
{}

bool OledModule::begin() {
    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);

    if (!_display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        gLog.add(LOG_ERROR, "OLED: SSD1306 allocation FAILED — check wiring");
        _ok = false;
        return false;
    }
    _ok = true;

    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    showSplash();

    gLog.add(LOG_INFO, "OLED: SSD1306 initialized");
    return true;
}

// ─── Splash screen ──────────────────────────────────────────
void OledModule::showSplash() {
    if (!_ok) return;
    _display.clearDisplay();
    _display.setTextSize(1);
    _display.setCursor(25, 4);
    _display.print("SOLAR POWERED");
    _display.setCursor(13, 16);
    _display.print("DEWATERING SYSTEM");
    _display.setCursor(4, 36);
    _display.print("FW: v" FIRMWARE_VERSION);
    _display.setCursor(4, 48);
    _display.print("Solar-Powered IoT");
    _display.display();
    delay(2500);
}

// ─── Fault overlay ──────────────────────────────────────────
void OledModule::showFault(const char* msg) {
    if (!_ok) return;
    _display.clearDisplay();
    _display.setTextSize(1);
    _display.setCursor(30, 4);
    _display.print("!! FAULT !!");
    _display.setCursor(0, 20);
    _display.print(msg);
    _display.display();
}

// ─── Progress bar helper ─────────────────────────────────────
void OledModule::drawProgressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t pct) {
    _display.drawRect(x, y, w, h, SSD1306_WHITE);
    uint16_t filled = (uint16_t)(((uint32_t)pct * (w - 2)) / 100);
    if (filled > 0) {
        _display.fillRect(x + 1, y + 1, filled, h - 2, SSD1306_WHITE);
    }
}

// ─── Battery icon ────────────────────────────────────────────
void OledModule::drawBattIcon(int16_t x, int16_t y, uint8_t pct) {
    // Outer body
    _display.drawRect(x, y, 18, 8, SSD1306_WHITE);
    // Terminal
    _display.fillRect(x + 18, y + 2, 2, 4, SSD1306_WHITE);
    // Fill
    uint8_t fillW = (uint8_t)((16UL * pct) / 100);
    if (fillW > 0) _display.fillRect(x + 1, y + 1, fillW, 6, SSD1306_WHITE);
}

// ─── Common header ────────────────────────────────────────────
void OledModule::drawHeader(uint8_t page) {
    const char* titles[] = { "Water Level", "Battery", "GSM & Relay" };
    _display.setTextSize(1);
    _display.setCursor(0, 0);
    _display.print(titles[page]);

    // Page indicator dots
    for (uint8_t i = 0; i < OLED_PAGE_COUNT; i++) {
        int16_t dx = 100 + i * 10;
        if (i == page) _display.fillCircle(dx, 3, 2, SSD1306_WHITE);
        else           _display.drawCircle(dx, 3, 2, SSD1306_WHITE);
    }
    _display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
}

// ─── Page 0: Water Level, Distance, Pump ────────────────────
void OledModule::drawPage0() {
    drawHeader(0);

    // Water Level %
    _display.setTextSize(2);
    _display.setCursor(0, 14);
    char buf[12];
    snprintf(buf, sizeof(buf), "%3.0f%%", gState.waterLevelPct);
    _display.print(buf);

    // Progress bar
    drawProgressBar(0, 34, 128, 8, (uint8_t)gState.waterLevelPct);

    // Distance
    _display.setTextSize(1);
    _display.setCursor(0, 46);
    snprintf(buf, sizeof(buf), "Dist: %.1fcm", gState.distanceCm);
    _display.print(buf);

    // Pump status
    _display.setCursor(0, 56);
    _display.print("Pump: ");
    _display.print(gState.pumpOn ? "RUNNING" : "IDLE");
    if (gState.pumpTimedOut) _display.print(" TIMEOUT");
}

// ─── Page 1: Battery, Voltage, Charging ─────────────────────
void OledModule::drawPage1() {
    drawHeader(1);

    // Battery %
    _display.setTextSize(2);
    _display.setCursor(0, 14);
    char buf[12];
    snprintf(buf, sizeof(buf), "%3d%%", gState.batteryPct);
    _display.print(buf);

    // Battery icon
    drawBattIcon(80, 14, gState.batteryPct);

    // Voltage
    _display.setTextSize(1);
    _display.setCursor(0, 36);
    snprintf(buf, sizeof(buf), "Voltage: %.2fV", gState.batteryVoltage);
    _display.print(buf);

    // Charging status
    _display.setCursor(0, 46);
    _display.print("Charge: ");
    _display.print(gState.isCharging ? "CHARGING" : "IDLE");

    // Solar
    _display.setCursor(0, 56);
    _display.print("Solar:  ");
    if (gState.isCharging) {
        snprintf(buf, sizeof(buf), "~%.1fV", gState.solarVoltage);
        _display.print(buf);
    } else {
        _display.print("--");
    }
}

// ─── Page 2: GSM Signal, Relay, Float ───────────────────────
void OledModule::drawPage2() {
    drawHeader(2);

    // Signal bars
    _display.setTextSize(1);
    _display.setCursor(0, 14);
    _display.print("Signal: ");
    for (uint8_t i = 0; i < 5; i++) {
        if (i < gState.signalBars) _display.fillRect(65 + i * 9, 14 - i * 1, 6, 8 + i, SSD1306_WHITE);
        else                       _display.drawRect(65 + i * 9, 14 - i * 1, 6, 8 + i, SSD1306_WHITE);
    }

    // SIM status
    _display.setCursor(0, 26);
    _display.print("SIM: ");
    _display.print(gState.simReady ? "READY" : "NO SIM");

    // Relay status
    _display.setCursor(0, 36);
    _display.print("Relay: ");
    _display.print(gState.relayOn ? "ENERGIZED" : "OFF");

    // Float sensor
    _display.setCursor(0, 46);
    _display.print("Float: ");
    _display.print(gState.floatTriggered ? "TRIGGERED" : "CLEAR");

    // Mode
    _display.setCursor(0, 56);
    _display.print("Mode: ");
    _display.print(gState.manualMode ? "MANUAL" : "AUTO");
}

// ─── Page cycling ────────────────────────────────────────────
void OledModule::cyclePage() {
    if (millis() - _lastCycle >= OLED_PAGE_DURATION) {
        _page = (_page + 1) % OLED_PAGE_COUNT;
        _lastCycle = millis();
    }
}

void OledModule::setPage(uint8_t page) {
    _page = page % OLED_PAGE_COUNT;
    _lastCycle = millis();
}

// ─── Main update ─────────────────────────────────────────────
void OledModule::update() {
    if (!_ok) return;

    cyclePage();  // Auto-advance page timer

    _display.clearDisplay();

    switch (_page) {
        case 0: drawPage0(); break;
        case 1: drawPage1(); break;
        case 2: drawPage2(); break;
        default: drawPage0(); break;
    }

    _display.display();
}
