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
| P7.1 | Source & module architecture audit | Static audit complete with findings; remediation and hardware verification remain |
| P7.2 | USB CDC & protocol session security | USB session teardown corrected to use HWCDC::isPlugged() host-presence detection; rebuild and hardware verification pending |
| P7.3 | Enrollment state & recovery audit | Static audit complete; one HIGH finding corrected; P6/P7 builds pass; hardware verification pending |
| P7.4 | R503, OLED & error recovery audit | R503 bounded recovery and LED diagnostics implemented; OLED boot-only limitation documented; user-supplied P6/P7 builds PASS; hardware verification pending |
| P7.5 | Production configuration & device identity | Static audit complete; pinned dependency configuration verified by successful P6/P7 builds; production identity/version decisions remain open |
| P7.6 | Release build verification | P6 and P7 builds PASS on 2026-12-14 for the previous source revision; rerun both after the USB session correction |
| P7.7 | Hardware regression test | Initial P7 upload succeeded; HELLO passed but immediate PING returned SESSION_REQUIRED; corrected source awaits rebuild and authorized re-upload |

## Previous build evidence — 2026-12-14

| Metric | P6 | P7 |
|---|---:|---:|
| PlatformIO platform | espressif32 9.0.0 | espressif32 9.0.0 |
| Arduino framework | 4.0.0 | 4.0.0 |
| Libraries | GFX 2.0.1; SSD1306 2.5.18; BusIO 1.17.4; Fingerprint 2.1.4; ArduinoJson 7.4.3 | Same pinned versions |
| RAM | 15,884 B (4.8%) | 15,884 B (4.8%) |
| Flash | 389,595 B (29.7%) | 390,419 B (29.8%) |
| Duration | 70.224 s | 72.977 s |
| Result | SUCCESS | SUCCESS |

P6 compiled from `src/protocol/`; P7 compiled from `src/firmware-stabilization/`. These results apply to the previous source revision only. The USB session correction has not yet been built or hardware-verified.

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
