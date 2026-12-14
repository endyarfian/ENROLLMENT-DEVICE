# P6.3-A — Enrollment Preparation (Read-only)

## Purpose

Prepare an in-RAM enrollment session and select the first currently empty
R503 slot. This stage does not capture a finger image or write any template.

## Commands

### Prepare

```json
{"type":"command","protocol":"1.0","id":"p63a-001","command":"ENROLL_PREPARE","data":{}}
```

Expected on the current sensor:

```json
{"type":"response","protocol":"1.0","id":"p63a-001","status":"ok","data":{"prepared":true,"slot":2,"persistent":false}}
```

### Cancel

```json
{"type":"command","protocol":"1.0","id":"p63a-002","command":"ENROLL_CANCEL","data":{}}
```

Expected:

```json
{"type":"response","protocol":"1.0","id":"p63a-002","status":"ok","data":{"cancelled":true}}
```

## Procedure

1. Keep the existing fingerprint template in slot 1.
2. Build and upload P6.
3. Open USB CDC at 115200 baud, 8N1.
4. Send HELLO and wait for a successful response.
5. Send ENROLL_PREPARE; expect the first empty slot (slot 2 on the current device).
6. Send ENROLL_CANCEL; expect cancelled=true.
7. Repeat GET_TEMPLATE_INFO for slot 1 and GET_TEMPLATE_COUNT.
8. Confirm slot 1 remains occupied and count remains 1.

## Safety boundary

- The selected slot is held only in volatile RAM.
- No R503 reservation, image capture, template creation, template load, store,
  search, or delete instruction is issued.
- A reset clears the preparation state.
- A future enrollment-store stage must re-read the selected slot's occupancy
  immediately before writing and reject if it is no longer empty.
- This stage does not enable fingerprint template read/write/delete capability.

## Pass criteria

- ENROLL_PREPARE returns slot 2 on the current test device.
- A second prepare while prepared is rejected.
- ENROLL_CANCEL clears the in-RAM preparation.
- Slot 1 remains occupied; template count remains 1.
