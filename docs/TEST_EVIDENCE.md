# Verification evidence

- A local ESP32 bench variant models relay and alert transitions and checks water-level hysteresis, battery voltage, sample age and a communication heartbeat.
- Seventeen host checks passed, including a latched five-minute timeout and manual lockout.

[Command output](../logs/verification.txt) · [Generated artifact](../examples/pump-trace.csv)

PlatformIO cross-build passed for `solar_bench`. [Build log excerpt](../logs/board-build.txt)
