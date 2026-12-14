# P6.2-B — Read-Only Template Slot Inspection

## Purpose

Check whether a specific R503 template slot is occupied by reading the sensor's
template index table (ReadIndexTable instruction 0x1F).

This reads slot occupancy metadata only. It does not upload or download
fingerprint template contents and does not modify the sensor database.

## Safety precondition

The development sensor is expected to contain one existing template in slot 1.
Preserve it. Do not run enrollment, store, delete, or empty-database commands
during this test.

## Hardware / protocol notes

The R503 manual describes ReadIndexTable (0x1F) as a read-only operation. Each
page returns a 32-byte bitmap for 256 slots. Page 0 covers slots 0–255; page 1
covers 256–511; page 2 covers 512–767; page 3 covers 768–1023.

The firmware validates the acknowledgement packet type, response length,
confirmation code, and checksum before interpreting the bitmap. Slot IDs exposed
by this command are 1–1023.

## Procedure

1. Build and upload the P6 environment.
2. Open USB CDC serial at 115200 baud, 8N1.
3. Complete a fresh HELLO handshake.
4. Send the requests in requests.jsonl one at a time.
5. Confirm slot 1 is reported occupied=true.
6. Confirm the selected empty slot is reported occupied=false.
7. Query GET_TEMPLATE_COUNT and confirm it remains 1.
8. Repeat GET_TEMPLATE_INFO for slot 1 to confirm the result is stable.

## Example request

```json
{"type":"command","protocol":"1.0","id":"p62b-slot1-001","command":"GET_TEMPLATE_INFO","data":{"slot":1}}
```

## Pass criteria

- Slot 1 returns occupied=true.
- A known empty slot returns occupied=false.
- Invalid slot values are rejected with INVALID_DATA.
- Sensor communication or index-table errors return SENSOR_READ_FAILED.
- GET_TEMPLATE_COUNT remains 1.
- No fingerprint template read/write/delete capability is enabled.

## Important limitation

A successful index-table query confirms slot metadata only, not the integrity or
identity of the stored fingerprint template. Do not interpret occupied=true as
permission to overwrite that slot.
