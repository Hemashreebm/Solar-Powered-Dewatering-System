#pragma once
// ============================================================
// config.h — System-wide configuration constants
// Solar Powered Automatic Dewatering System — v1.1.0
// ============================================================

// ─── Wi-Fi Access Point (ESP32 hosts this) ─────────────────
#define WIFI_AP_SSID        "SolarDewatering"
#define WIFI_AP_PASSWORD    "dewater2024"
#define WIFI_AP_IP          "192.168.4.1"
#define WIFI_AP_GATEWAY     "192.168.4.1"
#define WIFI_AP_SUBNET      "255.255.255.0"
#define WIFI_AP_CHANNEL     1
#define WIFI_AP_MAX_CONN    4

// ─── Wi-Fi Station (connect to home router for Firebase) ───
// ↓↓ SET YOUR HOME WiFi SSID AND PASSWORD HERE ↓↓
#define WIFI_STA_ENABLED    true
#define WIFI_STA_SSID       "YourHomeWiFiName"      // ← Change this
#define WIFI_STA_PASSWORD   "YourHomeWiFiPassword"  // ← Change this
#define WIFI_STA_TIMEOUT_MS 15000UL  // 15 second connection timeout

// ─── Firebase Realtime Database ────────────────────────────
// ↓↓ SET YOUR FIREBASE PROJECT URL AND SECRET HERE ↓↓
// Get from Firebase Console → Project Settings → Service Accounts
#define FIREBASE_ENABLED    true
#define FIREBASE_HOST       "your-project-default-rtdb.firebaseio.com" // ← Change
#define FIREBASE_SECRET     "your-database-secret"                     // ← Change
#define FIREBASE_PUSH_MS    10000UL  // Push data every 10 seconds

// ─── GSM / SMS Configuration ───────────────────────────────
#define GSM_BAUD_RATE       9600
#define SMS_PHONE_NUMBER    "+917204023692"    // Updated number
#define SMS_ENABLED         true

// ─── Water Level Thresholds ────────────────────────────────
#define WATER_HIGH_PCT      80.0f   // Pump ON  threshold (%)
#define WATER_LOW_PCT       20.0f   // Pump OFF threshold (%)
#define WATER_CRITICAL_PCT  95.0f   // Emergency / buzzer threshold (%)

// ─── Tank Geometry Calibration (cm) ────────────────────────
#define TANK_HEIGHT_CM      100.0f  // Usable tank height (sensor top to empty bottom)
#define SENSOR_OFFSET_CM    5.0f    // Gap from sensor face to max water surface
#define MAX_DISTANCE_CM     110.0f  // Ultrasonic max valid reading
#define MIN_DISTANCE_CM     2.0f    // Ultrasonic min valid reading (blind zone)

// ─── Battery / ADC Configuration ──────────────────────────
#define BATTERY_MAX_VOLTAGE 4.20f   // Li-ion fully charged (V)
#define BATTERY_MIN_VOLTAGE 3.00f   // Li-ion cut-off (V)
#define BATTERY_LOW_PCT     20      // Low battery alert threshold (%)
#define BATTERY_CRITICAL_PCT 10     // Critical battery threshold (%)
#define ADC_VREF            3.3f    // ESP32 ADC reference voltage
#define ADC_RESOLUTION      4095    // 12-bit ADC max count
#define ADC_SAMPLES         20      // Rolling average sample count
#define ADC_MULTI_SAMPLE    8       // Samples per single read (averaged)
// Voltage divider: Vbat --> R1 --> junction(GPIO34) --> R2 --> GND
// Vbat = Vadc * (R1 + R2) / R2
// With 100kΩ + 100kΩ: Vbat = Vadc * 2  (max 3.3V → 4.2V battery OK)
#define VOLTAGE_DIVIDER_R1  100000  // Ohms — adjust to your actual resistors
#define VOLTAGE_DIVIDER_R2  100000  // Ohms — adjust to your actual resistors

// ─── Hardware Polarity Config ──────────────────────────────
// Set to 'true' if relay turns ON when GPIO is HIGH (most relay modules = false/active-LOW)
#define RELAY_ACTIVE_HIGH   false   // ← false = active LOW (most common relay modules)
// Set to 'true' if LED turns ON when GPIO is HIGH (common cathode = true)
#define LED_ACTIVE_HIGH     true    // ← true = LED anode to GPIO via resistor, cathode to GND
// Set to 'true' if float sensor triggers when GPIO reads HIGH
// With INPUT_PULLUP: float OFF=HIGH, float ON=LOW  → FLOAT_ACTIVE_LOW = true
#define FLOAT_ACTIVE_LOW    true    // ← true = triggered when GPIO reads LOW

// ─── Pump / Relay Control ──────────────────────────────────
#define PUMP_TIMEOUT_MS     300000UL  // Max pump run time = 5 min
#define PUMP_COOLDOWN_MS    30000UL   // Min off time before pump can restart

// ─── OLED Display ──────────────────────────────────────────
#define OLED_ADDRESS        0x3C
#define OLED_WIDTH          128
#define OLED_HEIGHT         64
#define OLED_PAGE_COUNT     3
#define OLED_PAGE_DURATION  3000  // ms per page auto-cycle

// ─── Ultrasonic JSN-SR04T Timing ──────────────────────────
#define ULTRASONIC_TRIG_US  15UL     // Trigger pulse width (15µs for JSN-SR04T)
#define ULTRASONIC_TIMEOUT_US 30000UL // pulseIn timeout = 30ms (~5m range)
#define ULTRASONIC_SAMPLES  5        // Median filter window (odd number)
#define ULTRASONIC_WARMUP   3        // Discard first N readings on boot

// ─── Scheduling Intervals (ms) ─────────────────────────────
#define INTERVAL_SENSOR_MS      1000UL
#define INTERVAL_BATTERY_MS     2000UL
#define INTERVAL_PUMP_LOGIC_MS  1000UL
#define INTERVAL_OLED_MS        3000UL
#define INTERVAL_WS_BROADCAST   1000UL
#define INTERVAL_GSM_SIGNAL     30000UL
#define INTERVAL_LED_UPDATE     500UL

// ─── Event Log ─────────────────────────────────────────────
#define EVENT_LOG_SIZE      40
#define SMS_LOG_SIZE        20

// ─── Watchdog ──────────────────────────────────────────────
#define WDT_TIMEOUT_SECONDS 30

// ─── Serial Debug ──────────────────────────────────────────
#define SERIAL_BAUD_RATE    115200
#define DEBUG_ENABLED       true

// ─── TinyGSM ───────────────────────────────────────────────
#define TINY_GSM_MODEM_SIM800
#define TINY_GSM_RX_BUFFER  512

// ─── Library Version Tags ──────────────────────────────────
#define FIRMWARE_VERSION    "1.1.0"
#define HARDWARE_VERSION    "ESP32-WROOM-32"
