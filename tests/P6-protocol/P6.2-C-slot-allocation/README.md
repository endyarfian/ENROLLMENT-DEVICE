# P6.2-C — Read-Only Next Available Slot Discovery

## Purpose

Find the first empty fingerprint slot without writing, deleting, loading, or
transferring any fingerprint template.

The command reads the sensor system parameters to obtain its reported capacity,
then reads the R503 index-table pages (instruction 0x1F) and returns the first
empty protocol slot. Slot 0 is reserved by this protocol.

## Safety boundary

- This stage is read-only.
- It does not reserve a slot.
- It does not enroll or store a fingerprint.
- It does not read template contents.
- It does not delete or overwrite templates.
- A returned slot is only a candidate. Before a future STORE operation, the
  device must re-read that slot and verify it is still empty.
- The implementation uses sensor-reported capacity and scans slots 1 through
  capacity - 1. Confirm this address convention against the connected module.

## Procedure

1. Preserve the existing template in slot 1.
2. Build and upload the P6 environment.
3. Open USB CDC serial at 115200 baud, 8N1.
4. Send a fresh HELLO command.
5. Send GET_NEXT_AVAILABLE_SLOT.
6. On the current development sensor, confirm slot 1 remains occupied and the
   first free slot is expected to be slot 2.
7. Query GET_TEMPLATE_COUNT and confirm it remains 1.
8. Repeat GET_TEMPLATE_INFO for slot 1 and confirm occupied=true.

## Request

```json
{"type":"command","protocol":"1.0","id":"p62c-001","command":"GET_NEXT_AVAILABLE_SLOT","data":{}}
```

## Expected response on the current test sensor

```json
{"type":"response","protocol":"1.0","id":"p62c-001","status":"ok","data":{"available":true,"slot":2}}
```

If the database is full, the valid response is available=false and slot=null.
If parameter or index-table reading fails, the command must return
SENSOR_READ_FAILED.

## Pass criteria

- The reported candidate is not occupied according to the index table.
- Slot 1 remains occupied.
- GET_TEMPLATE_COUNT remains 1.
- No template write/read/delete capability is enabled.
- No enrollment/store/delete instruction is sent.
