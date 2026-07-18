#pragma once
// ============================================================
// pins.h — GPIO Pin Assignments
// Solar Powered Automatic Dewatering System
// ESP32 DevKit V1 (ESP32-WROOM-32)
// ============================================================

// ─── I2C — OLED SSD1306 ────────────────────────────────────
#define PIN_OLED_SDA        21
#define PIN_OLED_SCL        22

// ─── Ultrasonic JSN-SR04T ──────────────────────────────────
#define PIN_ULTRASONIC_TRIG  5
#define PIN_ULTRASONIC_ECHO 16

// ─── Float Sensor ──────────────────────────────────────────
#define PIN_FLOAT_SENSOR     4

// ─── Relay Module ──────────────────────────────────────────
#define PIN_RELAY           23

// ─── SIM800L GSM (UART2) ───────────────────────────────────
// ESP GPIO17 (TX) → SIM800L RX
// ESP GPIO18 (RX) → SIM800L TX
#define PIN_SIM800_TX       17    // ESP transmits to SIM800 RX
#define PIN_SIM800_RX       18    // ESP receives from SIM800 TX

// ─── Indicators ────────────────────────────────────────────
#define PIN_BUZZER          25
#define PIN_LED_GREEN       26
#define PIN_LED_RED         27

// ─── ADC — Battery Voltage Divider ─────────────────────────
// GPIO34 is input-only (no internal pullup) — ideal for ADC
#define PIN_BATTERY_ADC     34

// ─── Built-in LED ──────────────────────────────────────────
#define PIN_BUILTIN_LED      2

// ─── Pin Mode Summary ──────────────────────────────────────
// OUTPUT  : RELAY, BUZZER, LED_GREEN, LED_RED, BUILTIN_LED, ULTRASONIC_TRIG
// INPUT   : FLOAT_SENSOR, BATTERY_ADC
// INPUT   : ULTRASONIC_ECHO
// UART    : SIM800_TX, SIM800_RX (managed by HardwareSerial)
// I2C     : OLED_SDA, OLED_SCL (managed by Wire)
