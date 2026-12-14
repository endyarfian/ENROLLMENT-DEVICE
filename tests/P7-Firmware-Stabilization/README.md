# P7 — Firmware Stabilization & Release Preparation

P7 is a stabilization track for the existing P6 firmware. It introduces no product features. Work is isolated under `src/firmware-stabilization/`; the validated P6 source remains under `src/protocol/`.

## Build environments

- p6: baseline firmware, source filter `src/protocol/`.
- p7: stabilization firmware, source filter `src/firmware-stabilization/`.
- Default remains `p6` until P7 is release-ready.

## Phases

| Phase | Scope | Status |
|---|---|---|
| P7.1 | Source & module architecture audit | Static audit complete with findings; remediation and hardware verification remain |
| P7.2 | USB CDC & protocol session security | Source implementation and P6/P7 builds pass; hardware verification pending |
| P7.3 | Enrollment state & recovery audit | Static audit complete; one HIGH finding corrected; P6/P7 builds pass; hardware verification pending |
| P7.4 | R503, OLED & error recovery audit | R503 bounded recovery and LED diagnostics implemented; OLED boot-only limitation documented; user-supplied P6/P7 builds PASS; hardware verification pending |
| P7.5 | Production configuration & device identity | Static audit complete; documentation refreshed and versions pinned; clean-build verification and identity/version decisions pending |
| P7.6 | Release build verification | Planned |
| P7.7 | Hardware regression test | Planned |

## Safety rules

- Do not upload firmware without explicit user authorization.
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
