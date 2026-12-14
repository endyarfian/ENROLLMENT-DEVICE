# P8 — Data Communication

**Current milestone:** P8.1–P8.3 passed for R503 slots 1 and 2. P8.4 React front-end core workflow also passed: user-supplied browser logs confirm USB handshake and successful 1536-byte exports of slots 1 and 2 with matching CRC32 and SHA-256 calculation. P8.5 local API with XAMPP MySQL/MariaDB and React API integration is in progress.

**Repository:** \`endyarfian/ENROLLMENT-DEVICE\` · **Branch:** \`main\`

## Objective

Validate the first centralized biometric data path:

\`GROW R503 → ESP32-C3 → USB CDC → React Front-End → local Node.js API → MySQL/MariaDB (XAMPP) → retrieve and verify integrity\`.

The current P8 scope is template export, host receipt, local database persistence, and retrieval. Fleet Device hardware is not available and is not a P8 dependency.

## Agreed architecture

- Enrollment Device: ESP32-C3 + GROW R503; USB CDC at 115200 baud; sensor UART at 57600 baud.
- Front-End: React + Vite + TypeScript using Web Serial.
- Backend: local Node.js + TypeScript REST API.
- Database: MySQL/MariaDB running under XAMPP.
- React must not connect directly to MySQL/MariaDB; all database access goes through the local API.
- Firmware communicates over USB only; it does not connect directly to MySQL/MariaDB, Supabase, or the internet.
- Local USB operation does not require backend registration. \`device_id: null\` is valid.
- Supabase production, Tauri, SQLite offline cache, Vercel, MQTT, Fleet Device import, whitelist assignment, and vehicle tests are outside P8.

## Work breakdown and current status

| Stage | Scope | Status |
|---|---|---|
| P8.1 | R503 template export feasibility, manual/library audit | PASS |
| P8.2 | ESP32-C3 read-only 1536-byte export and chunked USB protocol | HARDWARE PASS for slots 1 and 2 |
| P8.3 | Existing HTML Host Test Client: chunk reassembly and CRC32 | PASS for slots 1 and 2 |
| P8.4 | React + Vite + TypeScript front-end | PASS for tested core workflow; slots 1 and 2 exported from React with CRC32 and SHA-256 calculation |
| P8.5 | Local Node.js + TypeScript API, XAMPP SQL schema and React API integration | IN PROGRESS — backend local checks PASS; React integration awaits browser validation |
| P8.6 | End-to-end persistence, retrieval and integrity test | NOT STARTED |

### P8.1 — R503 Template Export Feasibility

GROW R503/R503-M22 User Manual v1.4 distinguishes **Characteristic value size = 512 bytes** from **Template size = 1536 bytes**. The pinned Adafruit Fingerprint Sensor Library 2.1.4 provides the read-only \`loadModel(slot)\` + \`getModel()\` sequence. The manual describes UpChar (0x08), DATA (0x02), END_DATA (0x08), and packet payload sizes 32/64/128/256 bytes.

The initial 512-byte assumption was incorrect and is superseded. See [P8.1 audit report](./P8.1-template-export-feasibility/AUDIT-REPORT.md).

### P8.2 — Firmware Template Export

The isolated firmware source is under \`src/data-communication/\`, using the dedicated PlatformIO \`[env:p8]\`. \`default_envs = p6\` remains unchanged.

The read-only export protocol:
1. \`EXPORT_TEMPLATE {slot}\` reads the selected R503 template and returns metadata only.
2. \`READ_TEMPLATE_CHUNK {transfer_id, chunk_index}\` returns one 384-byte chunk as Base64.
3. \`END_TEMPLATE_EXPORT {transfer_id}\` releases the temporary firmware RAM cache.

The receiver validates sensor packet address, packet type, packet length and checksum; reads the sensor's packet-size parameter without changing it; and requires exactly 1536 bytes through END_DATA. The firmware cache expires after 60 seconds and clears on END, new export, or USB session deactivation.

**User-supplied hardware evidence — PASS for slots 1 and 2:**
- Both exports returned 1536 bytes, sensor packet payload size 128, and 12 sensor packets.
- Each export transferred as four chunks of 384 bytes.
- Slot 1 CRC32: \`0xFDF00704\`.
- Slot 2 CRC32: \`0x565EAE98\`.
- Both \`END_TEMPLATE_EXPORT\` responses returned \`released=true\`.
- No persistent sensor write, overwrite, commit, or delete operation was performed.

### P8.3 — Host Test Client Transfer Validation

The existing \`tests/host-client/index.html\` harness successfully performed Web Serial handshake, export metadata validation, four-chunk Base64 decoding/reassembly, 1536-byte length validation and CRC32 comparison for slots 1 and 2. It redacts Base64 payload from logs and clears its assembled buffer after validation.

This PASS applies to the existing HTML/JavaScript host-test harness. It is not evidence that the production React application has passed; that is P8.4.

### P8.4 — React Front-End

Application source: [\`apps/enrollment-web/\`](../../apps/enrollment-web/). Validation plan: [\`P8.4 React Front-End\`](./P8.4-react-frontend/README.md).

Current source includes:
- Vite + React + TypeScript application scaffold.
- Web Serial connection at 115200 baud and protocol 1.0 HELLO.
- Device identity, template count, next available slot and read-only slot inspection.
- Read-only template export through the three P8 commands.
- Strict transfer metadata, transfer ID, chunk index, offset, length and Base64 checks.
- 1536-byte reassembly, CRC32 verification and SHA-256 calculation.
- Operator name and SIM-valid-until fields.
- In-memory template buffer with clear/disconnect/unmount cleanup.
- Redacted serial diagnostics; no localStorage/IndexedDB persistence or biometric payload logging.

**Not yet verified:** \`npm install\`, \`npm run build\`, browser connection, and hardware export using this React application. Operator metadata is currently local UI state and is not sent to a backend.

### P8.5 — Local API and MySQL/MariaDB

Planned local Node.js + TypeScript REST API connected to MySQL/MariaDB under XAMPP. Store template binary as \`BYTEA\`, with operator/template metadata and an enrollment/export audit record. Use parameterized SQL, input validation, transactions and backend-only environment credentials. Ordinary list/detail responses must not expose template bytes.

### P8.6 — End-to-End Test

Validate React export → API submission → MySQL/MariaDB storage → retrieval. Compare byte length, CRC32 and SHA-256; verify R503 count and occupied slots remain unchanged.

## Data and security rules

- Fingerprint templates are sensitive biometric data; do not treat them as ordinary operator profile fields.
- Do not store fingerprint images; P8 concerns R503 template data only.
- Do not expose raw template bytes in normal list/detail responses, logs, localStorage or IndexedDB.
- Keep MySQL/MariaDB credentials on the backend, never in React or firmware.
- SHA-256 verifies byte integrity, not authenticity or confidentiality.
- Production encryption, key management, authorization, retention and audit policy must be designed before production/Supabase deployment.
- Browser buffer zeroing is best-effort and cannot guarantee removal of runtime-managed copies.

## Hardware safety and constraints

- Latest post-export read-only checks: template count 2; slot 1 occupied; slot 2 occupied; slot 3 empty.
- Preserve slots 1 and 2 during remaining P8 tests.
- No \`ENROLL_COMMIT\`, \`storeModel\`, overwrite, delete, \`deleteModel()\`, or \`emptyDatabase()\` during export validation.
- Do not upload changed firmware without explicit authorization.
- A source commit or successful build is not a hardware pass.

## Non-goals

Fleet Device template import, MQTT, whitelist assignment, Supabase production integration, Edge Functions, Tauri packaging, SQLite offline queue, Vercel deployment and vehicle testing.

## Current baseline

- P6: validated protocol baseline in \`src/protocol/\`.
- P7: stabilization firmware in \`src/firmware-stabilization/\`.
- P8: isolated firmware in \`src/data-communication/\`; \`[env:p8]\`.
- Protocol version 1.0; firmware identity \`1.0.0-dev\`; \`device_id: null\`.
- PlatformIO default remains \`p6\`.
