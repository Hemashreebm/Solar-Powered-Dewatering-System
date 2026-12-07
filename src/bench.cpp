// Default ESP32 firmware. Output is a serial relay trace only.
#include <Arduino.h>
#include "pump_controller.h"
#include "pins.h"

PumpController controller;
uint32_t heartbeat, sampled;
bool connected = false;
Request mode = Request::Auto;
SensorReading frame{0, 0, false, false, false, 0};

void setup() {
    Serial.begin(115200);
    pinMode(PIN_FLOAT_SENSOR, INPUT_PULLUP);
    pinMode(PIN_ULTRASONIC_TRIG, OUTPUT);
    pinMode(PIN_ULTRASONIC_ECHO, INPUT);
}
void loop() {
    const uint32_t now = millis();
    if (Serial.available()) {
        const char c = Serial.read();
        if (c == 'H') { heartbeat = now; connected = true; }
        if (c == 'A') mode = Request::Auto;
        if (c == 'M') mode = Request::On;
        if (c == 'O') mode = Request::Off;
        if (c == 'R') mode = Request::Reset;
    }
    if (now - sampled >= 250) {
        sampled = now;
        digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
        delayMicroseconds(4);
        digitalWrite(PIN_ULTRASONIC_TRIG, HIGH);
        delayMicroseconds(15);
        digitalWrite(PIN_ULTRASONIC_TRIG, LOW);
        unsigned long width = pulseIn(PIN_ULTRASONIC_ECHO, HIGH, 30000);
        float distance = width * 0.01715f;
        // Example bench geometry: empty 120 cm, full 25 cm.
        frame = {(120.0f - distance) * 100.0f / 95.0f,
                 batteryVolts(analogReadMilliVolts(PIN_BATTERY_ADC)),
                 digitalRead(PIN_FLOAT_SENSOR) == LOW, width != 0, false, sampled};
    }
    frame.link = connected && now - heartbeat <= 1500;
    const bool before = controller.on;
    const Fault previous = controller.fault;
    controller.update(millis(), frame, mode);
    if (mode == Request::Reset) mode = Request::Off;
    if (before != controller.on || previous != controller.fault)
        Serial.printf("mock_relay=%d fault=%d mock_sms=state_changed\n",
                      controller.on, static_cast<int>(controller.fault));
}
