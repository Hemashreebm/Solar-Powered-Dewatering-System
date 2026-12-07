# Acceptance criteria

- Boot with pump off. Apply separate high and low level thresholds.
- Reject contradictory or stale sensor frames, low battery and missing communication heartbeat.
- Latch faults, enforce a maximum continuous runtime, and gate manual requests on safety.
- Capture deterministic mock relay and SMS events without a physical pump or modem.

[Recorded evidence](TEST_EVIDENCE.md)
