# P6.3-C — Template Enrollment (First Persistent Write)

## Purpose

Create a fingerprint model from the two converted character buffers and store
it only in the empty slot selected by ENROLL_PREPARE.

## Safety rules

- Requires HELLO, ENROLL_PREPARE, ENROLL_CAPTURE_FIRST and ENROLL_CAPTURE_SECOND.
- Requires both capture buffers to be complete.
- Reads sensor capacity and re-reads the selected slot occupancy before model
  creation.
- Re-reads the selected slot occupancy again immediately before storeModel().
- Rejects an occupied target slot; it must never overwrite an existing template.
- Uses createModel() and storeModel(prepared_slot) only.
- Does not call deleteModel(), emptyDatabase(), loadModel(), getModel(), or
  fingerSearch().
- A successful commit clears the volatile enrollment preparation/capture state.
- The existing slot 1 template must remain occupied throughout this test.

## Command

After both capture steps have returned status=ok and the same finger has been
captured twice, send:

```json
{"type":"command","protocol":"1.0","id":"p63c-commit-001","command":"ENROLL_COMMIT","data":{}}
```

Expected successful response when slot 2 is still empty:

```json
{"type":"response","protocol":"1.0","id":"p63c-commit-001","status":"ok","data":{"stored":true,"slot":2,"persistent":true}}
```

## Procedure

1. Confirm the existing database contains exactly one template in slot 1.
2. Send HELLO and wait for DEVICE_READY.
3. Send ENROLL_PREPARE; verify it selects slot 2.
4. Capture the same finger into buffer 1 and buffer 2, waiting for finger
   removal between captures.
5. Send ENROLL_COMMIT exactly once with a unique command ID.
6. Query GET_TEMPLATE_INFO for slots 1 and 2.
7. Query GET_TEMPLATE_COUNT.

## Expected final sensor state

- Slot 1: occupied=true.
- Slot 2: occupied=true.
- Template count: 2.

## Negative checks

- Commit before both captures: FINGERPRINT_CAPTURE_INCOMPLETE.
- Commit without preparation: ENROLLMENT_NOT_PREPARED.
- If the two captures do not match: FINGERPRINTS_DO_NOT_MATCH and no store.
- If the target slot becomes occupied before commit: TARGET_SLOT_OCCUPIED and
  no overwrite.
- If the index table cannot be read or its checksum is invalid: SENSOR_READ_FAILED
  and no store.
- If storeModel fails: TEMPLATE_STORE_FAILED with sensor_code.

## Important

This is the first P6 milestone that writes persistent biometric data. Only
proceed after verifying the selected target is slot 2. Never run this test
against a device whose slot 2 contains a template that must be retained.
