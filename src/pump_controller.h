#pragma once
#include <stdint.h>
#include <math.h>

enum class Request { Auto, On, Off, Reset };
enum class Fault { None, Invalid, Conflict, Stale, Battery, Link, Timeout };

struct SensorReading {
    float level, volts;
    bool highFloat, valid, link;
    uint32_t sampled;
};

inline float batteryVolts(unsigned adcMillivolts, float dividerRatio = 2.0f) {
    return adcMillivolts * dividerRatio / 1000.0f;
}

struct PumpController {
    bool on = false;
    Fault fault = Fault::None;
    uint32_t started = 0;

    void update(uint32_t now, SensorReading s, Request request = Request::Auto) {
        Fault issue = Fault::None;
        if (!s.valid || !isfinite(s.level) || !isfinite(s.volts) ||
            s.level < 0 || s.level > 100 || s.volts > 4.25f) issue = Fault::Invalid;
        else if (now - s.sampled > 1500) issue = Fault::Stale;
        else if (!s.link) issue = Fault::Link;
        else if (s.volts < 3.35f) issue = Fault::Battery;
        else if ((s.highFloat && s.level <= 20) || (!s.highFloat && s.level >= 80)) issue = Fault::Conflict;
        else if (on && now - started >= 300000) issue = Fault::Timeout;
        if (issue != Fault::None) fault = issue;
        else if (request == Request::Reset) fault = Fault::None;
        bool next = fault == Fault::None && request != Request::Reset &&
                    request != Request::Off && s.level > 20 &&
                    (on || request == Request::On || s.level >= 80);
        if (next && !on) started = now;
        on = next;
    }
};
