# Test History

This file is a concise index of recorded outcomes. Detailed procedures and evidence remain in the matching folders under `tests/`.

## Historical P0–P5 tests

| Stage | Scope | Recorded result | Notes |
|---|---|---|---|
| P0 | OLED, R503 UART, WAKEUP, sleep/wake | PASS | User confirmed repeated sleep/wake cycles; test-only timeout |
| P1 | Read-only fingerprint image capture and feature conversion | PASS with coverage limits | Same-finger captures/conversions succeeded; different-finger case not recorded |
| P2 | Local test enrollment and persistence | FULL PASS | Historical persistent write; do not rerun casually |
| P3 | Fingerprint search/verification | FULL PASS | Registered/unregistered finger outcomes documented |
| P4 | Serial protocol smoke test | PASS with caveat | USB reconnect boot-banner visibility caveat |
| P5 | Enrollment prompt/display simulation, touch and sleep/wake | PASS for tested scope | Not full dashboard/server integration; test-only timeout |

Historical firmware remains under `src/tests/P0/` through `src/tests/P5/`; procedures remain under `tests/P0/` through `tests/P5/`.

## P6 — Protocol baseline

P6 validated JSON Lines framing, HELLO/DEVICE_READY handshake, status/events, read-only template metadata, enrollment preparation/capture/cancel and recovery behavior for the documented matrix. The root PlatformIO default remains `p6`.

## P7 — Firmware stabilization

P7 is a stabilization milestone, not the current feature release.

- P7.1–P7.5 audits and procedures are documented under `tests/P7-Firmware-Stabilization/`.
- USB host-absence detection uses a 1,000 ms debounce.
- User-supplied P7.6 builds passed for P6 and P7.
- P7.7 hardware regression passed for its executed handshake, command, idle, USB disconnect/reconnect and read-only integrity scope.
- Browser-only logical port close while the physical USB host remains attached was not tested.
- P7.3 hardware fault injection remains unverified.
- These historical coverage caveats remain; they do not invalidate the later P8.8 workflow.

## P8 — Data communication

Validated data path:

`GROW R503 → ESP32-C3 → USB CDC → React/Web Serial → local Node.js API → XAMPP MySQL/MariaDB → read-back/integrity`.

| Stage | Test scope | Recorded result |
|---|---|---|
| P8.1 | R503 export feasibility/manual/library audit | PASS |
| P8.2 | Read-only 1536-byte export, bounded cache and chunked USB transfer | HARDWARE PASS for slots 1 and 2 |
| P8.3 | Host Web Serial reassembly and CRC32 | PASS for slots 1 and 2 |
| P8.4 | React Web Serial export and integrity calculation | PASS for exercised core workflow |
| P8.5 | React → local API → XAMPP MySQL persistence | User-confirmed PASS |
| P8.6 | Database read-back, integrity and SQL metadata/audit checks | User-confirmed PASS |
| P8.7 | Two-finger sequential-save enrollment | User-confirmed PASS; historical workflow |
| P8.8 | Two-finger batch enrollment, single SQL transaction and two-slot cleanup | User-confirmed stable/PASS |

### P8.8 current accepted behavior

- One Start Enrollment action.
- Capture RIGHT_THUMB, then LEFT_THUMB.
- Both exports are staged and integrity-checked before database submission.
- One Save Enrollment action sends one batch request.
- API stores one operator, two finger templates and one audit event in a single SQL transaction.
- Both temporary R503 slots are deleted and verified empty after database commit.
- Retry after partial cleanup does not repeat database persistence.
- Fingerprint mismatch aborts the entire session and invokes tracked cleanup.
- Slots 1 and 2 remain protected.

The user confirmed the P8.8 workflow behaves as expected. The release workspace now exposes `1_0_0` as its PlatformIO environment name for release version `1.0.0`, with `p8` retained as a development/regression alias. This naming change does not itself constitute a new hardware test. Automated CI run [#63](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49549790721) passed all jobs for main commit `12d3e79001752ec29952e669d51f4fe8d73e06b8`: PlatformIO P8 firmware build, React production build, and Node API typecheck/build.

### Separate Sensor #1 diagnostic

Sensor #1's database was cleared and verified empty. Raw protocol diagnostics later returned valid ACKs for GET_PARAMETERS, GET_TEMPLATE_COUNT (zero) and VERIFY_PASSWORD. However, normal P8.8 firmware integration still reported `SENSOR_UNAVAILABLE` after USB handshake, while Sensor #2 worked on the same ESP32-C3/circuit. This remains a separate unresolved sensor-specific integration issue; do not claim Sensor #1 is repaired based only on raw diagnostics.

## Test safety

- Preserve slots 1 and 2 during routine testing.
- Do not run historical P2 persistent-write tests without explicit authorization.
- Do not run R503 erase/recovery firmware again; the recovery utility erases the sensor database on boot.
- Never expose template bytes, Base64 payloads or SQL `template_data`.
- Do not upload firmware without fresh explicit authorization.
- Distinguish build/CI evidence, database evidence and physical hardware evidence; they are separate verification categories.
