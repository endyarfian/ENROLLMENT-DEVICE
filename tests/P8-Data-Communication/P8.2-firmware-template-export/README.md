# P8.2 — ESP32-C3 Firmware Template Export

**Result: HARDWARE PASS for R503 slots 1 and 2.**

## Scope

Validate read-only R503 UpChar transfer into ESP32-C3 RAM, bounded 1536-byte template cache, and chunked USB JSON Lines transport.

## Protocol

- `EXPORT_TEMPLATE {slot}`: reads template and returns transfer metadata only.
- `READ_TEMPLATE_CHUNK {transfer_id, chunk_index}`: returns one 384-byte Base64 chunk.
- `END_TEMPLATE_EXPORT {transfer_id}`: releases temporary cache.

The firmware validates sensor packet address, packet type, length and checksum; supports sensor payload sizes 32/64/128/256; waits for END_DATA; and enforces 1536-byte total length with a bounded parser. It does not change the sensor's packet-size setting.

## User-supplied hardware results

| Check | Slot 1 | Slot 2 |
|---|---:|---:|
| Template length | 1536 bytes | 1536 bytes |
| Sensor payload size | 128 bytes | 128 bytes |
| Sensor packet count | 12 | 12 |
| USB chunks | 4 × 384 bytes | 4 × 384 bytes |
| CRC32 | `0xFDF00704` | `0x565EAE98` |
| END cache release | `released=true` | `released=true` |

## Safety result

Export was read-only. No enrollment commit, sensor store, overwrite, delete or database-clear operation was performed. Preserve slots 1 and 2.

## Evidence boundary

This is a hardware PASS based on user-supplied logs. It does not by itself certify a fresh build of every later repository revision. PlatformIO default remains `p6`.
