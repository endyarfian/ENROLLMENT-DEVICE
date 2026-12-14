# P8.3 — Host Web Serial Transfer Validation

**Result: PASS for R503 slots 1 and 2.**

## Test client

`tests/host-client/index.html` — existing HTML/JavaScript Web Serial host harness. This is distinct from the production React application tested in P8.4.

## Test coverage

- USB Web Serial connection and protocol handshake.
- `EXPORT_TEMPLATE` metadata validation.
- Four `READ_TEMPLATE_CHUNK` responses per template.
- Base64 decoding and chunk reassembly.
- Exact 1536-byte total-length validation.
- CRC32 comparison with firmware metadata.
- `END_TEMPLATE_EXPORT` cache release.
- Redaction of Base64 biometric payloads in diagnostics.
- Clearing the assembled browser buffer after validation.

## User-supplied results

| Check | Slot 1 | Slot 2 |
|---|---:|---:|
| Reassembled length | 1536 bytes | 1536 bytes |
| Chunk count | 4 | 4 |
| CRC32 | `0xFDF00704` | `0x565EAE98` |
| CRC32 validation | PASS | PASS |
| Firmware cache released | PASS | PASS |

## Safety

No persistent fingerprint sensor write, overwrite, commit or delete operation occurred. Raw Base64/template bytes must not be copied into test reports or chat.
