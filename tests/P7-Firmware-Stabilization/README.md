# P7 — Firmware Stabilization & Release Preparation

P7 is a stabilization track for the existing P6 firmware. It introduces no product features. Work is isolated under `src/firmware-stabilization/`; the validated P6 source remains under `src/protocol/`.

The P7 firmware entry point is `src/firmware-stabilization/p7_main.cpp`. P6 protocol modules remain named and organized by their original P6 phase because P7 stabilizes that existing protocol implementation.

## Build environments

- p6: baseline firmware, source filter `src/protocol/`.
- p7: stabilization firmware, source filter `src/firmware-stabilization/`.
- Default remains `p6` until P7 is release-ready.

## Phases

| Phase | Scope | Status |
|---|---|---|
| P7.1 | Source & module architecture audit | Static audit complete; findings and remediation documented |
| P7.2 | USB CDC & protocol session security | 1,000 ms USB host-absence debounce implemented; session stability and reconnect hardware tests PASS in P7.7 |
| P7.3 | Enrollment state & recovery audit | Static audit complete; HIGH finding corrected; P6/P7 builds PASS; hardware fault-injection remains unverified |
| P7.4 | R503, OLED & error recovery audit | Bounded R503 recovery and non-fatal LED diagnostics implemented; build PASS; OLED runtime health monitoring is not claimed |
| P7.5 | Production configuration & device identity | Static audit complete; production device identity/provisioning and release-version policy remain OPEN |
| P7.6 | Release build verification | P6 and P7 builds PASS after the USB debounce correction on 2026-12-14 |
| P7.7 | Hardware regression test | PASS for executed scope: handshake, protocol commands, ~9-minute idle session, USB reconnect, status and template integrity |

## P7.6 build evidence — 2026-12-14

After pulling commit `70d7cb1bc037cd75195897d999a836d4a1917dd2` (USB absence debounce correction), the user ran:

| Metric | P6 | P7 |
|---|---:|---:|
| PlatformIO platform | espressif32 9.0.0 | espressif32 9.0.0 |
| Arduino framework | 4.0.0 | 4.0.0 |
| RAM | 15,884 B (4.8%) | 15,892 B (4.8%) |
| Flash | 389,595 B (29.7%) | 390,479 B (29.8%) |
| Duration | 3.462 s | 9.749 s |
| Result | SUCCESS | SUCCESS |

P6 compiled from `src/protocol/`; P7 compiled from `src/firmware-stabilization/`. These are user-supplied local build results, not a claim of clean-machine reproducibility.

## P7.7 hardware regression

The corrected P7 firmware was uploaded to COM7 and passed the executed regression scope. Full details and timestamped evidence are recorded in [P7.7 Hardware Regression](P7.7-hardware-regression/README.md).

The test confirmed:
- HELLO/DEVICE_READY and PING.
- GET_INFO, GET_STATUS, and GET_CAPABILITIES.
- Session remained active through approximately 9 minutes of idle time.
- USB device-loss detection, reconnect, new HELLO, and read-only commands.
- Template count 2; slots 1 and 2 occupied; slot 3 empty; next available slot 3.
- Firmware-reported OLED, R503, and R503 LED status were OK.

No persistent fingerprint operation was performed. Slots 1 and 2 were preserved.

## P7.5 release blockers

The firmware remains a development build:
- `firmware_version = 1.0.0-dev`.
- `device_id = null`.
- `protocol_version = 1.0`.
- Production device identity/provisioning lifecycle has not been approved.
- Production release-version policy has not been approved.

Do not invent a production device ID, derive one from MAC without an approved policy, or change the firmware version to a production value until the provisioning and versioning decisions are explicitly made.

## Safety rules

- Do not upload changed firmware without explicit user authorization.
- Do not execute persistent fingerprint operations without explicit user authorization.
- Preserve existing fingerprint templates in slots 1 and 2.
- No template commit, overwrite, delete, or database clear during stabilization unless specifically authorized.
- A build pass is not a hardware regression pass.
- Do not mark a phase complete without recorded evidence.
- Keep development identity `1.0.0-dev` and `device_id: null` until production identity/versioning are explicitly approved.

## Validation commands

```powershell
pio run -e p6
pio run -e p7
```

Run both builds after source or build-configuration changes. Do not change `default_envs = p6` until P7 release approval.
