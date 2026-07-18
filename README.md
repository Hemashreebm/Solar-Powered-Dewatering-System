# HydraSol — Solar Powered Automatic Dewatering System
## Complete PlatformIO / Arduino Project for ESP32 DevKit V1

---

## 📁 Project Structure

```
SolarDewatering/
├── platformio.ini          ← PlatformIO config + library deps
├── tools/pre_build.py      ← Pre-build hook
├── src/
│   ├── main.cpp            ← Setup + millis() scheduler loop
│   ├── sensors.cpp         ← Ultrasonic JSN-SR04T + float sensor
│   ├── battery.cpp         ← ADC battery voltage + % calculation
│   ├── gsm.cpp             ← SIM800L TinyGSM SMS module
│   ├── relay.cpp           ← Relay/pump auto + manual control
│   ├── oled.cpp            ← SSD1306 3-page display
│   ├── web.cpp             ← ESPAsyncWebServer + WebSocket
│   └── utilities.cpp       ← State, event log, helpers
├── include/
│   ├── config.h            ← All constants + thresholds
│   ├── pins.h              ← GPIO pin definitions
│   ├── sensors.h
│   ├── battery.h
│   ├── gsm.h
│   ├── relay.h
│   ├── oled.h
│   ├── web.h
│   └── utilities.h
├── data/                   ← SPIFFS web files
│   ├── index.html          ← SPA Dashboard (7 pages)
│   ├── style.css           ← Design system
│   ├── app.js              ← WebSocket + navigation
│   ├── dashboard.js        ← Chart.js gauges
│   └── simulation.js       ← SVG animation
└── README.md
```

---

## ⚡ Hardware GPIO Map

| GPIO | Direction | Connected To         |
|------|-----------|----------------------|
| 21   | I²C SDA   | OLED SSD1306         |
| 22   | I²C SCL   | OLED SSD1306         |
| 5    | OUTPUT    | Ultrasonic TRIG      |
| 16   | INPUT     | Ultrasonic ECHO      |
| 4    | INPUT_PU  | Float Sensor         |
| 23   | OUTPUT    | Relay IN             |
| 17   | UART2 TX  | SIM800L RX           |
| 18   | UART2 RX  | SIM800L TX           |
| 25   | OUTPUT    | Buzzer               |
| 26   | OUTPUT    | Green LED            |
| 27   | OUTPUT    | Red LED              |
| 34   | ADC INPUT | Battery Voltage Div. |
| 2    | OUTPUT    | Built-in LED         |

---

## 🚀 Build & Flash Steps

### 1. Install PlatformIO
```
pip install platformio
# or use PlatformIO IDE extension in VS Code
```

### 2. Open project
```
cd "SolarDewatering"
code .          # Opens in VS Code with PlatformIO extension
```

### 3. Edit configuration
Open `include/config.h` and update:
- `SMS_PHONE_NUMBER` — Your mobile number (E.164 format: +91XXXXXXXXXX)
- `WATER_HIGH_PCT` / `WATER_LOW_PCT` — Thresholds for your tank
- `TANK_HEIGHT_CM` — Actual distance from sensor to tank bottom when empty
- `VOLTAGE_DIVIDER_R1` / `VOLTAGE_DIVIDER_R2` — Your actual resistor values

### 4. Calibrate battery ADC
With a multimeter, measure actual battery voltage.
Then check serial output: `[BATT] V=X.XXV`
Adjust `VOLTAGE_DIVIDER_R1`/`R2` in `config.h` until they match.

### 5. Build firmware
```bash
pio run
```

### 6. Upload firmware to ESP32
```bash
pio run --target upload
```

### 7. Upload web files to SPIFFS (IMPORTANT — do this separately!)
```bash
pio run --target uploadfs
```

> ⚠️ **Note**: The firmware upload and SPIFFS upload are two separate operations.  
> Both are required. If dashboard shows 404, re-run `uploadfs`.

### 8. Monitor serial output
```bash
pio device monitor
```

---

## 📱 Using the Dashboard

1. After booting, ESP32 creates Wi-Fi AP:
   - **SSID**: `SolarDewatering`
   - **Password**: `dewater2024`

2. Connect your phone/laptop to this Wi-Fi

3. Open browser → `http://192.168.4.1`

4. Dashboard connects via WebSocket and shows live data

### Dashboard Pages

| Page        | Description                              |
|-------------|------------------------------------------|
| Home        | KPI cards, quick controls, system status |
| Dashboard   | Doughnut gauges + time-series charts     |
| Simulation  | Animated SVG system visualization        |
| Components  | Interactive BOM with click-for-detail    |
| Circuit     | Zoomable/pannable circuit diagram        |
| Logs        | Event log, SMS log, alert status         |
| Settings    | Thresholds, device info                  |

---

## 🔧 Library Dependencies

All auto-installed by PlatformIO from `platformio.ini`:

| Library               | Version   | Purpose               |
|-----------------------|-----------|-----------------------|
| AsyncTCP              | latest    | TCP async foundation  |
| ESPAsyncWebServer     | latest    | HTTP + WebSocket      |
| ArduinoJson           | ^6.21.5   | JSON serialize/parse  |
| Adafruit SSD1306      | ^2.5.9    | OLED display driver   |
| Adafruit GFX Library  | ^1.11.9   | Graphics primitives   |
| TinyGSM               | ^0.11.7   | SIM800L AT commands   |

---

## 📡 WebSocket API

### ESP32 → Browser (every 1 second)
```json
{
  "type": "telemetry",
  "data": {
    "waterLevelPct": 45.2,
    "distanceCm": 54.8,
    "floatTriggered": false,
    "sensorFault": false,
    "batteryVoltage": 3.85,
    "batteryPct": 68,
    "isCharging": true,
    "solarVoltage": 5.8,
    "pumpOn": false,
    "relayOn": false,
    "manualMode": false,
    "pumpTimedOut": false,
    "simReady": true,
    "signalQuality": 18,
    "signalBars": 4,
    "smsSentCount": 3,
    "lastSms": "Pump STARTED...",
    "greenLed": false,
    "redLed": false,
    "buzzerOn": false,
    "uptime": 3600,
    "freeHeap": 180000
  }
}
```

### Browser → ESP32 (control commands)
```json
{ "type": "control", "action": "pumpOn"     }
{ "type": "control", "action": "pumpOff"    }
{ "type": "control", "action": "setAuto"    }
{ "type": "control", "action": "setManual"  }
```

---

## 🔋 Battery Voltage Divider Wiring

```
Battery+ ──┬── R1 (100kΩ) ──┬── R2 (100kΩ) ── GND
           │                 │
           │              GPIO34 (ADC)
           └── TP4056 B+
```

**Formula**: `Vbat = Vadc × (R1 + R2) / R2`  
With 100kΩ / 100kΩ: `Vbat = Vadc × 2`  
Max: 4.2V battery → 2.1V at GPIO34 ✓ (within 3.3V ADC range)

---

## 📏 Tank Calibration

Edit `include/config.h`:
```c
#define TANK_HEIGHT_CM   100.0f  // Measure: sensor top → tank bottom (empty)
#define SENSOR_OFFSET_CM   5.0f  // Measure: sensor → max water surface (full)
```

---

## 🚨 SMS Alert Types

| Event              | SMS Content                              |
|--------------------|------------------------------------------|
| System Restart     | Firmware version, timestamp              |
| Pump ON            | Water level %, distance, time            |
| Pump OFF           | Water level %, distance, time            |
| Water High         | Level %, float status                    |
| Water Low          | Level %, pump auto-stopped               |
| Battery Low        | Level %, voltage, charging status        |
| Sensor Fault       | Error notification, check wiring         |

---

## ⚙️ Automatic Pump Logic

```
Water Level >= 80% (HIGH_PCT)  →  Relay ON  → Pump runs
Water Level <= 20% (LOW_PCT)   →  Relay OFF → Pump stops
Pump runs > 5 min (TIMEOUT)    →  Relay OFF → Safety stop + SMS
Float triggered                →  Treated as high water condition
Battery critical (<10%)        →  Pump blocked (protect battery)
Sensor fault                   →  Pump blocked (fail-safe)
```

---

## 🐛 Troubleshooting

| Problem              | Solution                                        |
|----------------------|-------------------------------------------------|
| Dashboard 404        | Run `pio run --target uploadfs`                 |
| OLED not showing     | Check I2C address (0x3C or 0x3D), wiring        |
| GSM no response      | Check baud rate, VCC (needs 4.0V regulated)     |
| ADC reading wrong    | Calibrate R1/R2 in config.h with multimeter     |
| Ultrasonic 0cm       | Check 5V power, TRIG/ECHO not swapped           |
| WDT reset loop       | Check blocking code in loop; reduce delays      |
| WebSocket drops      | Reduce broadcastTelemetry frequency             |

---

## 📄 License

MIT License — Free to use, modify, and distribute with attribution.

---

*HydraSol Firmware v1.0.0 | ESP32 DevKit V1 | Solar Dewatering System*
