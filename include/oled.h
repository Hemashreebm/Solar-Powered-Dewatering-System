#pragma once
// ============================================================
// oled.h — SSD1306 OLED Multi-Page Display Module
// ============================================================
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "utilities.h"

class OledModule {
public:
    OledModule();

    // Call once in setup()
    bool begin();

    // Render current page — call every INTERVAL_OLED_MS
    void update();

    // Auto-advance page every OLED_PAGE_DURATION ms
    void cyclePage();

    // Jump to specific page (0-indexed)
    void setPage(uint8_t page);
    uint8_t currentPage() const { return _page; }

    // Show splash screen
    void showSplash();

    // Show fault overlay
    void showFault(const char* msg);

private:
    void drawPage0();    // Water Level, Distance, Pump
    void drawPage1();    // Battery %, Voltage, Charging
    void drawPage2();    // Signal, Relay, Float

    void drawHeader(uint8_t page);
    void drawFooter();
    void drawProgressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t pct);
    void drawBattIcon(int16_t x, int16_t y, uint8_t pct);

    Adafruit_SSD1306 _display;
    uint8_t          _page;
    uint32_t         _lastCycle;
    bool             _ok;
};

extern OledModule OLED;
