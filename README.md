# SolarSafe

Intelligent Dewatering and Pump Safety Controller. A local ESP32 bench variant models relay and alert transitions and checks water-level hysteresis, battery voltage, sample age and a communication heartbeat.

[Architecture](docs/ARCHITECTURE.md) · [Curriculum](docs/SYLLABUS_MAPPING.md) · [Evidence](docs/TEST_EVIDENCE.md) · [Status](STATUS.md) · [Legacy documentation](docs/LEGACY_README.md)

## Reproduce

Use `pio run -e solar_bench` for the default ESP32 cross-build. Serial accepts H (heartbeat), A (automatic), M (manual on request), O (off) and R (reset). The bench target emits mock relay and alert state on serial. The separate `esp32dev` environment is inherited firmware.

```powershell
py scripts/verify.py
```

Use `python3 scripts/verify.py` on other platforms.

## Results and scope

- Seventeen host checks passed, including a latched five-minute timeout and manual lockout.

Preserves the existing firmware, dashboard and Git history. The portable pump controller, host checks and serial-only bench firmware are portfolio additions. The inherited example configuration uses placeholders.
