# P7.5 — Production Configuration & Device Identity

**Status:** Static audit complete; documentation refreshed and exact toolchain/library versions pinned. Identity/version policy and clean-build verification remain open.

See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for findings and release blockers.

## Key findings and remediation

- Current firmware identity remains `1.0.0-dev`, device ID `null`, hardware `ESP32-C3`, protocol `1.0`.
- A production device ID provisioning/registration lifecycle has not been approved. Do not invent an ID or silently substitute a MAC address.
- Release version/build metadata policy is not defined.
- PlatformIO now pins ESP32 platform 9.0.0, GFX 2.0.1, SSD1306 2.5.18, BusIO 1.17.4, Fingerprint 2.1.4, and ArduinoJson 7.4.3. Arduino framework resolves as 4.0.0 through the pinned platform.
- Root README, development workflow, and P7 source README have been refreshed to describe the actual P6/P7 structure and current build selection.
- Hardware pin/peripheral values remain the current baseline and require physical revision confirmation during regression.

## Verification still required

Run clean/re-resolved builds after pulling the pinned configuration:

```powershell
pio run -e p6
pio run -e p7
```

## Decisions still required

1. Device ID provisioning source and re-provisioning policy.
2. Firmware release versioning and build metadata.

## Safety

Do not change the current development identity to a production identity without an explicit release decision. Keep `default_envs = p6`. No upload or persistent fingerprint operation is authorized by this audit.
