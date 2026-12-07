# SolarSafe

Intelligent Dewatering and Pump Safety Controller. A local ESP32 bench variant models relay and alert transitions and checks water-level hysteresis, battery voltage, sample age and a communication heartbeat.

[Architecture](docs/ARCHITECTURE.md) · [Curriculum](docs/SYLLABUS_MAPPING.md) · [Evidence](docs/TEST_EVIDENCE.md) · [Status](STATUS.md) · [Legacy documentation](docs/LEGACY_README.md)

## Setup and verification

Python 3 and g++ with C++17 support. PlatformIO Core 6.1.19 and Espressif32 6.10.0 reproduce the ESP32 bench cross-build.

### Run

Use `pio run -e solar_bench` for the default ESP32 cross-build. Serial accepts H (heartbeat), A (automatic), M (manual on request), O (off) and R (reset). The bench target emits mock relay and alert state on serial. The separate `esp32dev` environment is inherited firmware.

```powershell
py scripts/verify.py
```

Use `python3 scripts/verify.py` on other platforms.

## Results and scope

- Seventeen host checks passed, including a latched five-minute timeout and manual lockout.

Preserves the existing firmware, dashboard and Git history. The portable pump controller, host checks and serial-only bench firmware are portfolio additions. The inherited example configuration uses placeholders.

## Limitations and next checks

The default firmware was cross-compiled and the portable code ran against synthetic readings. Pump operation, SMS delivery, sensor calibration and the existing dashboard need dedicated bench verification.

## Attribution and license

See [attribution](docs/ORIGINALITY.md) for the implementation history and team context. The repository does not declare a project-wide open-source license.
