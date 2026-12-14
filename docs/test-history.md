# Test History

This document summarizes recorded test outcomes. The detailed procedures and request/response vectors remain in the corresponding folders under `tests/`.

## P0–P5 historical firmware tests

| Stage | Scope | Result | Notes |
|---|---|---|---|
| P0 | OLED, R503 UART, WAKEUP, sleep/wake | PASS | User confirmed repeated sleep/wake cycles; P0 used a test-only timeout |
| P1 | Read-only fingerprint image capture and temporary feature conversion | PASS with coverage limits | Same-finger captures/conversions succeeded; different-finger capture not recorded |
| P2 | Local test enrollment and persistence | FULL PASS | One template stored in slot 1 and persisted across power cycle; persistent write |
| P3 | Fingerprint search/verification | FULL PASS | Registered finger 6/6 matches; unregistered finger 1/1 NOT_FOUND; count unchanged |
| P4 | Serial protocol smoke test | PASS with caveat | Commands and parser checks worked; USB reconnect boot-banner visibility caveat |
| P5 | Enrollment prompt/display simulation, touch, sleep/wake | PASS for tested scope | Not real dashboard/server integration; 2-minute test-only sleep timeout |

Historical source is retained under `src/tests/P0/` through `src/tests/P5/`. Historical test plans are retained under `tests/P0/` through `tests/P5/`.

## P6 protocol tests

| Stage | Scope | Result |
|---|---|---|
| P6.1-A | JSON Lines parser/framing | PASS |
| P6.1-B | HELLO handshake and status | PASS |
| P6.1-C | Device/finger presence events | PASS |
| P6.2-A | Template count read | PASS |
| P6.2-B | Template slot occupancy read | PASS |
| P6.2-C | Next available slot read | PASS |
| P6.3-A | Enrollment preparation | PASS |
| P6.3-B | Fingerprint image capture and conversion | FULL PASS |
| P6.3-C | Template enrollment capability | FULL PASS in the dedicated earlier test |
| P6.4-A | Enrollment lifecycle/cancellation and recovery | Functional pass; hardware failure-injection coverage was not completed |
| P6.4-B | R503 LED feedback | FULL PASS |
| P6.4-C | Protocol handling / USB reconnect behavior | Functional pass with reconnect invalid-message caveat |
| P6.4-D | Invalid messages, slot validation, JSON boundary, state recovery | FULL PASS |
| P6.5-A | Browser Web Serial connection and HELLO | FULL PASS |
| P6.5-B | Host command integration and read-only slot inspection | FULL PASS |
| P6.5-C | DEVICE_READY, FINGER_DETECTED, FINGER_REMOVED | FULL PASS |
| P6.5-D | Prepare, two capture steps, cancel | FULL PASS; no commit sent |
| P6.5-E | USB disconnect/reconnect and host recovery | FULL PASS |

## Final P6.5 template integrity check

After P6.5-D cancellation and P6.5-E reconnect, read-only checks reported:

- `GET_TEMPLATE_COUNT`: 2
- `GET_TEMPLATE_INFO` slot 1: occupied
- `GET_TEMPLATE_INFO` slot 2: occupied
- `GET_TEMPLATE_INFO` slot 3: empty
- `GET_NEXT_AVAILABLE_SLOT`: 3

No `ENROLL_COMMIT` was sent during P6.5-D. No template deletion/database-clear operation was used in the recorded tests.

## Evidence limitations

- This history is based on user-supplied logs and confirmations.
- Do not infer build/upload success for a stage where a separate PlatformIO result was not supplied.
- P6.5 is host integration validation, not authenticated server integration.
- P6.3-C confirms the firmware enrollment capability was tested in its dedicated earlier phase; P6.5-D deliberately stopped before persistent commit.
