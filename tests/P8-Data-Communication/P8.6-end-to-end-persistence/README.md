# P8.6 — End-to-End Database Retrieval and Integrity

**Status: PENDING.** P8.5 has saved an enrollment in XAMPP MySQL; read-back equivalence has not yet been demonstrated.

## Objective

Retrieve the exact R503 template saved by P8.5 and prove that the database round-trip preserved all bytes.

## Test procedure

1. Use the operator ID returned by the successful React save.
2. Request `GET http://127.0.0.1:3001/api/v1/enrollments/:id/template`.
3. Decode the response Base64 in a local test script or controlled utility. Never print or paste template bytes.
4. Confirm decoded length is exactly 1536 bytes.
5. Compute CRC32 independently and compare with the pre-save React CRC32.
6. Compute SHA-256 independently and compare with the pre-save React SHA-256.
7. Confirm operator, template and `ENROLLMENT_STORED` audit metadata.
8. Perform read-only R503 checks: count 2; slot 1 occupied; slot 2 occupied; slot 3 empty.

## Expected result

| Check | Expected |
|---|---|
| Retrieved template length | 1536 bytes |
| CRC32 | Exact match with pre-save React value |
| SHA-256 | Exact match with pre-save React value |
| Operator/template/audit metadata | Present and correctly related |
| R503 template count | 2 |
| R503 slots 1 and 2 | Occupied |
| R503 slot 3 | Empty |

## Pass criteria

P8.6 is PASS only when retrieved byte length, CRC32 and SHA-256 all match the original verified export. Database presence alone is not sufficient.

## Safety

Do not repeat POST save unless necessary. Do not expose Base64/template bytes. Do not modify R503 templates; all sensor checks remain read-only.
