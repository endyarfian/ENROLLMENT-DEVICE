# P6.4-A — Enrollment Lifecycle & Recovery

## Hardware baseline

- ESP32-C3 SuperMini, firmware 1.0.0-dev, protocol 1.0
- R503 template count: 2
- Slot 1: occupied
- Slot 2: occupied
- Slot 3: empty and selected as the temporary enrollment target

## Verified hardware scenarios

The following scenarios were observed on the physical device:

- Cancel while idle returns cancelled=false.
- Cancel while prepared returns cancelled=true.
- Capture after cancellation is rejected with ENROLLMENT_NOT_PREPARED.
- Cancel after first capture clears the capture state.
- A new session rejects second capture with FIRST_IMAGE_REQUIRED.
- Second capture is rejected with FINGER_NOT_REMOVED until finger removal.
- Duplicate first capture is rejected with FIRST_IMAGE_ALREADY_CAPTURED.
- Duplicate second capture is rejected with SECOND_IMAGE_ALREADY_CAPTURED.
- Cancel after both captures clears both capture flags.
- A new preparation does not reuse the previous session's capture buffers.
- HELLO during an enrollment resets preparation and capture state.
- Template integrity check after lifecycle tests: count=2, slot1 occupied,
  slot2 occupied, slot3 empty.

## Safety

No ENROLL_COMMIT, storeModel, deleteModel, or emptyDatabase operation was
performed during these lifecycle tests. Slots 1 and 2 remain preserved.
Slot 3 remains empty.
