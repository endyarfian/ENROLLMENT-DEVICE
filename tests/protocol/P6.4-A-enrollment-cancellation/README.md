# P6.4-A — Enrollment Cancellation & State Reset

## Purpose

Verify that ENROLL_CANCEL clears all volatile enrollment state at each lifecycle
stage without changing any persistent R503 template.

## Current device baseline

The current test device has:
- Slot 1: occupied
- Slot 2: occupied
- Template count: 2
- Expected next available slot: 3

Do not delete, overwrite, or re-enroll slots 1 or 2 during this test.

## Firmware changes under test

- ENROLL_CANCEL is allowed when the protocol session is active even if the
  fingerprint sensor is not ready, because cancellation only clears RAM state.
- A successful ENROLL_CANCEL clears preparation state and capture state.
- An invalid or unsuccessful ENROLL_CANCEL must not clear capture state in
  p6_main.cpp.
- ENROLL_PREPARE clears stale capture state only after a successful response.
- Cancellation never calls createModel(), storeModel(), deleteModel(), or
  emptyDatabase().

## Build and upload

```powershell
pio run -e p6
pio run -e p6 -t upload
pio device monitor -p COM7 -b 115200
```

## Test procedure

1. Send HELLO and wait for DEVICE_READY.
2. Send ENROLL_CANCEL before any preparation. Expect cancelled=false.
3. Send ENROLL_PREPARE. Expect slot 3.
4. Send ENROLL_CANCEL. Expect cancelled=true.
5. Try ENROLL_CAPTURE_FIRST. Expect ENROLLMENT_NOT_PREPARED.
6. Prepare again and capture the first image. Send ENROLL_CANCEL before the
   second capture. Expect cancelled=true.
7. Try ENROLL_CAPTURE_SECOND. Expect ENROLLMENT_NOT_PREPARED.
8. Prepare again. Capture the first image, remove the finger until
   FINGER_REMOVED, then capture the same finger a second time.
9. Send ENROLL_CANCEL after both captures. Expect cancelled=true.
10. Try ENROLL_COMMIT. Expect ENROLLMENT_NOT_PREPARED.
11. Verify slots 1 and 2 remain occupied, slot 3 remains empty, and count stays 2.

Use a unique command ID for every request. Send commands sequentially and wait
for each response before sending the next command. Finger placement/removal
events may appear between responses.

## Expected persistent state

| Check | Expected |
|---|---|
| Slot 1 | occupied=true |
| Slot 2 | occupied=true |
| Slot 3 | occupied=false |
| Template count | 2 |

## Pass criteria

- Idle cancellation returns status=ok and cancelled=false.
- Cancellation after preparation returns cancelled=true.
- Cancellation after first capture returns cancelled=true.
- Cancellation after both captures returns cancelled=true.
- Capture/commit after cancellation is rejected with ENROLLMENT_NOT_PREPARED.
- Persistent slots and template count are unchanged.

## Safety

This test is RAM-state-only. Do not issue ENROLL_COMMIT except for the
intentional negative check after cancellation. That command must return
ENROLLMENT_NOT_PREPARED and must not write a template.
