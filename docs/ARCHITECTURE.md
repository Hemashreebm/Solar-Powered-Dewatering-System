# Architecture

```mermaid
flowchart LR
    A["Sensors and ADC"] --> B["Validated sensor frame"] --> C["Pump decision and mock relay"]
```

Use `pio run -e solar_bench` for the default ESP32 cross-build. Serial accepts H (heartbeat), A (automatic), M (manual on request), O (off) and R (reset). The bench target emits mock relay and alert state on serial. The separate `esp32dev` environment is inherited firmware.

| Connection | GPIO |
|---|---|
| Ultrasonic trigger and echo | 5 and 16 |
| Float and battery ADC | 4 and 34 |

Use common ground and voltage limits appropriate to the ESP32 before wiring.
