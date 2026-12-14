# P7.5 — Production Configuration & Device Identity

**Status:** Static audit complete; documentation refreshed and exact toolchain/library versions pinned. Identity/version policy proposal documented; approval and implementation remain open.

See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for findings and [IDENTITY-VERSION-POLICY-PROPOSAL.md](./IDENTITY-VERSION-POLICY-PROPOSAL.md) for the proposed device identity lifecycle, provisioning authorization, re-provisioning rules, SemVer policy, and release gates.

## Key findings and remediation

- Current firmware identity remains `1.0.0-dev`, device ID `null`, hardware `ESP32-C3`, protocol `1.0`.
- A production device ID provisioning/registration lifecycle has not been approved. Do not invent an ID or silently substitute a MAC address.
- Release version/build metadata policy is not yet approved.
- PlatformIO pins ESP32 platform 9.0.0, GFX 2.0.1, SSD1306 2.5.18, BusIO 1.17.4, Fingerprint 2.1.4, and ArduinoJson 7.4.3. Arduino framework resolves as 4.0.0 through the pinned platform.
- Root README, development workflow, and P7 source README describe the actual P6/P7 structure and current build selection.
- Hardware pin/peripheral values remain the current baseline and require physical revision confirmation.

## Verification evidence

After pulling the pinned configuration, the user ran:

```powershell
pio run -e p6
pio run -e p7
```

Both environments completed successfully on 2026-12-14. See [AUDIT-REPORT.md](./AUDIT-REPORT.md) for exact timings and resource use. This verifies the user's current PlatformIO installation, not an independent clean-machine build.

## Decisions still required

1. Device-vs-logical-asset identity model and backend-issued ID format.
2. Authenticated provisioning mechanism and NVS persistence/replacement policy.
3. Firmware SemVer and build metadata policy.
4. Explicit approval of the proposal before implementation.

## Safety and release gates

- Do not change the current development identity to a production identity without an explicit release decision.
- Keep `default_envs = p6`.
- No firmware upload or persistent fingerprint operation is authorized by this audit.
- Provisioning must not treat HELLO or physical USB presence alone as administrator authorization.
