# P6.3-B — Fingerprint Capture (Volatile Buffers Only)

## Purpose

Capture two fingerprint images and convert them into the R503 character
buffers 1 and 2. This validates image capture and feature extraction before
any model creation or template storage.

## Safety boundary

- Requires a successful HELLO and an active P6.3-A enrollment preparation.
- Uses getImage() and image2Tz(1/2) only.
- Does not call createModel(), storeModel(), loadModel(), fingerSearch(),
  getModel(), or deleteModel().
- Does not write or delete any stored fingerprint template.
- The converted data remains in volatile sensor RAM and is not persistent.
- Slot 1 must remain occupied and template count must remain 1 throughout.

## Commands

First capture:

```json
{"type":"command","protocol":"1.0","id":"p63b-001","command":"ENROLL_CAPTURE_FIRST","data":{}}
```

Expected on successful first capture:

```json
{"type":"response","protocol":"1.0","id":"p63b-001","status":"ok","data":{"captured":true,"step":"first","buffer":1,"prepared_slot":2,"persistent":false}}
```

Second capture:

```json
{"type":"command","protocol":"1.0","id":"p63b-002","command":"ENROLL_CAPTURE_SECOND","data":{}}
```

Expected on successful second capture:

```json
{"type":"response","protocol":"1.0","id":"p63b-002","status":"ok","data":{"captured":true,"step":"second","buffer":2,"prepared_slot":2,"persistent":false}}
```

## Procedure

1. Keep the existing fingerprint template in slot 1.
2. Build and upload the P6 firmware.
3. Open USB CDC at 115200 baud, 8N1.
4. Send HELLO and wait for a successful response and DEVICE_READY.
5. Send ENROLL_PREPARE; verify slot 2 is selected.
6. Place the finger and send ENROLL_CAPTURE_FIRST.
7. Wait for the successful first-capture response.
8. Remove the finger. Wait until the device reports FINGER_REMOVED.
9. Place the same finger again and send ENROLL_CAPTURE_SECOND.
10. Verify both capture responses report persistent=false.
11. Query GET_TEMPLATE_INFO for slot 1 and GET_TEMPLATE_COUNT.

## Negative checks

- ENROLL_CAPTURE_FIRST before preparation must return ENROLLMENT_NOT_PREPARED.
- ENROLL_CAPTURE_SECOND before first capture must return FIRST_IMAGE_REQUIRED.
- ENROLL_CAPTURE_SECOND before finger removal must return FINGER_NOT_REMOVED.
- Capture with no finger must return FINGER_NOT_DETECTED.
- A repeated first or second capture must be rejected.

## Pass criteria

- Both image captures and image2Tz conversions succeed.
- Second capture is accepted only after finger removal was observed.
- Slot 1 remains occupied and template count remains 1.
- No persistent template write occurs.
