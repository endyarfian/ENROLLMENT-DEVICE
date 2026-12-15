# P8 — Data Communication

**Current status (15 December 2026):** P8.1–P8.6 PASS for their documented/exercised scopes. P8.6 read-back script returned `P8_6_RESULT: PASS` for length/CRC32/SHA-256 versus API metadata; SQL metadata query confirmed operator/template linkage, 1536-byte format, matching slot-1 CRC32, source slot and `ENROLLMENT_STORED` audit event. phpMyAdmin truncated the displayed SHA-256 HEX value.

**Repository:** `endyarfian/ENROLLMENT-DEVICE` · **Branch:** `main`

## Objective

Validate the data path:

`GROW R503 → ESP32-C3 → USB CDC → React Front-End → local Node.js API → MySQL/MariaDB (XAMPP) → retrieve and verify integrity`.

P8 covers read-only template export, host receipt, local database persistence and retrieval. Fleet Device hardware and assignment are outside this milestone.

P8.7 verified the earlier sequential-save two-finger workflow. P8.8 changes the operator experience to a single batch save; it is a separate regression gate and does not inherit P8.7 PASS status.

## Agreed architecture

- Enrollment Device: ESP32-C3 + GROW R503; USB CDC 115200 baud; sensor UART 57600 baud.
- Front-end: React + Vite + TypeScript using Web Serial.
- Backend: local Node.js + TypeScript REST API.
- Database: MySQL/MariaDB under XAMPP; database name `atomic_enrollment`.
- React communicates with SQL only through the local API; it never connects directly to MySQL.
- Firmware communicates over USB only.
- Local USB operation does not require backend registration; `device_id: null` is valid.
- API remains bound to localhost for this development milestone; it is not authenticated and must not be exposed to LAN/public networks.
- CORS `WEB_ORIGIN` must allow both `http://127.0.0.1:5173` and `http://localhost:5173` when either Vite origin is used.

## Work breakdown and current status

| Stage | Scope | Status |
|---|---|---|
| P8.1 | R503 template export feasibility, manual/library audit | PASS |
| P8.2 | ESP32-C3 read-only 1536-byte export, bounded cache and chunked USB protocol | HARDWARE PASS for slots 1 and 2 |
| P8.3 | Host Web Serial harness, four-chunk reassembly and CRC32 validation | PASS for slots 1 and 2 |
| P8.4 | React + Vite + TypeScript front-end, Web Serial export and integrity calculation | PASS for tested core workflow |
| P8.5 | Local Node.js API, XAMPP MySQL schema and React database save | PASS — user confirmed enrollment data/template saved in database |
| P8.6 | Database template retrieval and integrity | PASS — read-back script and SQL metadata/audit checks confirmed |
| P8.7 | Two-finger sequential enrollment (right save, then left save) | PASS — user confirmed both fingers linked to one operator and both temporary slots cleaned |
| P8.8 | Two-finger batch enrollment (one Start, one Save, one SQL transaction) | SOURCE IMPLEMENTED; automated component builds PASS — XAMPP transaction and hardware regression pending |

## Stage records

- [P8.1 — Template Export Feasibility](./P8.1-template-export-feasibility/README.md)
- [P8.2 — Firmware Template Export](./P8.2-firmware-template-export/README.md)
- [P8.3 — Host Client Transfer](./P8.3-host-client-transfer/README.md)
- [P8.4 — React Front-End](./P8.4-react-frontend/README.md)
- [P8.5 — Local API and MySQL Persistence](./P8.5-local-api-mysql/README.md)
- [P8.6 — End-to-End Retrieval and Integrity](./P8.6-end-to-end-persistence/README.md)
- [P8.7 — Two-Finger Sequential Enrollment](./P8.7-two-finger-enrollment/README.md)
- [P8.8 — Two-Finger Batch Enrollment](./P8.8-two-finger-batch-enrollment/README.md)
- [P8 Release Verification](./P8-release-verification.md)

### P8.2 — Firmware Template Export

Firmware source: `src/data-communication/`; PlatformIO environment: `[env:p8]`.

Read-only protocol:
1. `EXPORT_TEMPLATE {slot}` reads an existing R503 template and returns metadata.
2. `READ_TEMPLATE_CHUNK {transfer_id, chunk_index}` returns one 384-byte chunk as Base64.
3. `END_TEMPLATE_EXPORT {transfer_id}` releases the temporary RAM cache.

The firmware receives exactly 1536 bytes and waits for END_DATA. It validates sensor packet address, packet type, packet length and checksum; reads packet-size configuration without changing it; supports payload sizes 32/64/128/256; and has a 52-packet parser bound. Cache clears on END, timeout, new export or USB session deactivation.

**User-supplied hardware evidence — HARDWARE PASS for slots 1 and 2:**
- Both templates: 1536 bytes; sensor payload 128 bytes; 12 sensor packets.
- Four USB chunks per template, 384 bytes each.
- Slot 1 CRC32: `0xFDF00704`.
- Slot 2 CRC32: `0x565EAE98`.
- Both END commands returned `released=true`.
- No persistent sensor write, overwrite, commit or delete occurred.

### P8.3 — Host Web Serial Transfer

The existing `tests/host-client/index.html` harness passed handshake, metadata validation, four-chunk Base64 decoding/reassembly, 1536-byte length validation and CRC32 comparison for slots 1 and 2. Base64 payload is redacted from logs and the assembled browser buffer is cleared after validation.

This is the HTML host harness result; React production workflow is separately recorded under P8.4.

### P8.4 — React Front-End

Application: [`apps/enrollment-web/`](../../apps/enrollment-web/). See [P8.4 validation record](./P8.4-react-frontend/README.md).

User-supplied browser logs confirmed Web Serial HELLO, read-only slot inspection and export of slots 1 and 2. Each export was 1536 bytes, four 384-byte chunks, matching CRC32 and successful SHA-256 calculation. Actual SHA-256 strings were not present in the supplied logs. P8.4 is PASS for the tested core workflow, not a cross-browser compatibility claim.

### P8.5 — Local API and MySQL Persistence

Implementation:
- API: `apps/enrollment-api/`, Express 5 + TypeScript + mysql2.
- Database schema: `apps/enrollment-api/database/schema.sql`.
- Database: `atomic_enrollment`, MySQL/MariaDB from XAMPP.
- Template bytes are stored as `VARBINARY(1536)`; SHA-256, CRC32, source slot/device and operator metadata are stored separately.
- POST inserts operator, template and audit record in one SQL transaction.
- List/detail endpoints return metadata only; template bytes are returned only by the explicit P8.6 retrieval endpoint.
- API validates canonical Base64, exact 1536-byte length, CRC32 and SHA-256 before insert.
- The API does not log request bodies or biometric bytes.

**User-confirmed results:**
- Backend TypeScript typecheck and build passed.
- `GET /health` returned `status=ok` and `database=connected`.
- CORS was corrected by setting `WEB_ORIGIN=http://127.0.0.1:5173,http://localhost:5173` in local `.env`; backend was restarted.
- User confirmed React successfully saved an enrollment into the MySQL database.

P8.5 is PASS for the exercised save workflow. The exact stored bytes have not yet been retrieved and independently compared; that is P8.6.

### P8.6 — End-to-End Retrieval and Integrity

**Observed user results:**
- PowerShell read-back script returned `P8_6_RESULT: 'PASS'` after checking retrieved byte length, CRC32 and SHA-256 against API-returned metadata.
- SQL metadata query for operator ID 1 returned operator `paijo`, template ID 1, length 1536, format `r503-template-1536-byte-v1`, CRC32 `FDF00704`, source slot 1, audit event `ENROLLMENT_STORED` and a populated request UUID.
- The stored CRC32 matches the known R503 slot-1 export CRC32 `0xFDF00704`.
- SHA-256 is populated in MySQL. phpMyAdmin truncated the displayed HEX value, so the full digest cannot be visually checked from the pasted result.

**Result: P8.6 PASS for the exercised database retrieval/integrity and SQL metadata/audit checks.** The script verifies the retrieved bytes against the API-returned metadata, while the SQL query verifies the corresponding operator/template/audit row. Do not claim that the complete SHA-256 string was visually reviewed from phpMyAdmin output.

Never select, export, screenshot or paste `template_data`. Do not paste Base64 or raw biometric bytes.

The retrieval procedure and PowerShell script above remain the reproducible test record. No additional POST save or sensor operation is needed just to complete this documentation gate.
## Data safety and constraints

- Fingerprint templates are sensitive biometric data.
- Never paste Base64/template bytes into chat, logs or screenshots.
- Do not expose template bytes in ordinary list/detail endpoints, browser localStorage/IndexedDB or diagnostics.
- Preserve R503 slots 1 and 2. No `ENROLL_COMMIT`, `storeModel`, overwrite, `deleteModel()`, or `emptyDatabase()` during P8 export tests.
- Browser buffer zeroing is best-effort and cannot guarantee removal of runtime-managed copies.
- SHA-256 verifies byte integrity, not authenticity or confidentiality.
- Do not upload firmware without explicit approval.
- Keep `default_envs = p6`; do not change the PlatformIO default.
- Production authorization, encryption at rest, key management, retention and deployment hardening are future gates.

## Current baseline

- P6: validated protocol baseline in `src/protocol/`.
- P7: stabilization firmware in `src/firmware-stabilization/`.
- P8: isolated firmware in `src/data-communication/`; PlatformIO `[env:p8]`.
- Firmware identity: `1.0.0-dev`; `device_id: null` is valid.
- PlatformIO default remains `p6`.
