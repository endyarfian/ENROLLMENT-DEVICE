# P7.5 — Production Configuration & Device Identity

**Status:** Static audit complete; production identity/version decisions and reproducible dependency configuration remain open.

See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for findings and release blockers.

## Key findings

- Current firmware identity remains `1.0.0-dev`, device ID `null`, hardware `ESP32-C3`, protocol `1.0`.
- A production device ID provisioning/registration lifecycle has not been approved. Do not invent an ID or silently substitute a MAC address.
- Release version/build metadata policy is not defined.
- ESP32 platform and most libraries are not pinned to exact versions. The recent supplied builds resolved ESP32 platform 9.0.0, Arduino framework 4.0.0, GFX 2.0.1, SSD1306 2.5.18, BusIO 1.17.4, Fingerprint 2.1.4, and ArduinoJson 7.4.3.
- Several project documents still describe the old P0 default and omit P7.
- Hardware pin/peripheral values remain the current baseline and require physical revision confirmation during regression.

## Decisions still required

1. Device ID provisioning source and re-provisioning policy.
2. Firmware release versioning and build metadata.
3. Exact platform/library versions for reproducible release builds.

## Safety

Do not change the current development identity to a production identity without an explicit release decision. Keep `default_envs = p6`. No upload or persistent fingerprint operation is authorized by this audit.
