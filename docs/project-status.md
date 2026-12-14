# Project Status — 14 December 2026

## Current milestone

**P6 protocol/host integration validation complete. P7 stabilization hardware regression passed for the executed test scope. P8.2 firmware export and P8.3 HTML Host Test Client transfer validation passed for R503 slots 1 and 2. P8.4 React front-end source is committed; local build and browser/hardware validation are pending.**

Latest firmware identity: `1.0.0-dev` (development, not production). `device_id: null` remains valid for local operation.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant.
- 0.96-inch I²C OLED.
- GROW R503 fingerprint sensor with WAKEUP.
- USB CDC at 115200 baud; R503 UART at 57600 baud.
- Host Test Client: `tests/host-client/`.

## Latest observed fingerprint database state

P7.7 read-only verification:

| Check | Result |
|---|---|
| Template count | 2 |
| Slot 1 | Occupied |
| Slot 2 | Occupied |
| Slot 3 | Empty |
| Next available slot | 3 |

Slots 1 and 2 remain intact; slot 3 remains available.

## P6 validation summary

| Stage | Scope | Result |
|---|---|---|
| P6.1 | JSON Lines, handshake/status, events | Passed in supplied tests |
| P6.2 | Template count, slot status, allocation | Passed in supplied tests |
| P6.3 | Enrollment preparation, capture/conversion, enrollment capability | Passed in supplied tests |
| P6.4 | Lifecycle/recovery, R503 LED feedback, protocol robustness | Passed with documented coverage caveat |
| P6.5 | Browser Web Serial, host commands/events, prepare/capture/cancel, USB recovery | Full pass for exercised matrix |

P6.5 used COM7 at 115200 baud. HELLO returned device type `ATOMIC_ENROLLMENT_DEVICE`, hardware `ESP32-C3`, protocol `1.0`, state `ready`. The user verified count 2, slots 1 and 2 occupied, slot 3 empty, next slot 3. ROM boot text may appear as invalid JSON before HELLO; it is not a JSON Lines message.

## P7 stabilization and build status

P7 is stabilization of the P6 firmware, not a feature-development release. See [P7 status](../tests/P7-Firmware-Stabilization/README.md) and [P7.7 hardware regression](../tests/P7-Firmware-Stabilization/P7.7-hardware-regression/README.md).

- P7.1–P7.5 audits are documented.
- P7.2 USB host-absence detection uses a 1,000 ms debounce.
- After commit `70d7cb1bc037cd75195897d999a836d4a1917dd2`, user build results:
  - P6 SUCCESS, 3.462 s; RAM 15,884 B (4.8%); flash 389,595 B (29.7%).
  - P7 SUCCESS, 9.749 s; RAM 15,892 B (4.8%); flash 390,479 B (29.8%).
- P7.6 release build verification: PASS for compile/image generation.
- P7.7 hardware regression: PASS for executed scope: HELLO/DEVICE_READY, PING, GET_INFO, GET_STATUS, GET_CAPABILITIES, approximately 9 minutes idle, USB loss/reconnect/new HELLO, and read-only template integrity.
- P7.7 did not test browser-only logical port close while physical USB host remains attached.
- P7.3 hardware fault injection remains unverified.
- PlatformIO default remains `p6`.

## P8 — Data Communication

**Status:** P8 initial firmware build/upload and read-only tests completed. The first export attempts failed because the implementation assumed 512 bytes. The GROW R503 manual specifies a 1536-byte template; revised 1536-byte parser and chunked USB transfer source is committed. Build and hardware verification of this revision are pending.

### Agreed objective

`R503 → ESP32-C3 export → USB CDC → React Front-End → local Node.js API → PostgreSQL (Laragon) → retrieve and verify integrity`.

### Agreed architecture

- All Enrollment Device and planned Fleet Device sensors use GROW R503.
- P8 is limited to template export, React receipt, local PostgreSQL persistence, and retrieval/integrity validation.
- Front-End: React + Vite + TypeScript using Web Serial.
- Backend: local Node.js + TypeScript REST API. React must not connect directly to PostgreSQL.
- Database: PostgreSQL running locally under Laragon.
- Firmware communicates over USB only; it does not connect directly to PostgreSQL, Supabase, or internet.
- Backend registration is not required for local device operation; `device_id: null` is valid.
- Fleet Device hardware is not available and is not a P8 dependency.
- Fleet import, MQTT, whitelist assignment, Supabase production, Edge Functions, Tauri packaging, SQLite offline queue, and Vercel deployment are outside P8.

### P8.1 initial source finding

The GROW R503/R503-M22 manual v1.4 distinguishes a 512-byte characteristic value from a **1536-byte template**. It documents UpChar (0x08), packet payload sizes 32/64/128/256, DATA (0x02) continuation packets, and END_DATA (0x08) for the final packet. The user's hardware log showed a fifth 128-byte DATA packet after the old parser had accumulated 512 bytes, consistent with the 1536-byte template specification. The pinned Adafruit library provides `loadModel(slot)` + `getModel()`; P8 uses a dedicated bounded UART parser. See [P8.1 audit report](../tests/P8-Data-Communication/P8.1-template-export-feasibility/AUDIT-REPORT.md).

### P8.2 initial firmware implementation

An isolated P8 firmware source set has been added under `src/data-communication/`, with a dedicated `[env:p8]` in `platformio.ini`. It reuses P7 stabilization modules but excludes the P7 entry point and P7 protocol handler, leaving P7 source unchanged. P6 remains the default environment.

Historical initial implementation: `EXPORT_TEMPLATE` used `loadModel(slot)` + `getModel()` but incorrectly validated a two-packet 512-byte transfer. The user-reported build/upload succeeded; initial hardware checks passed, but exports failed. This 512-byte implementation is superseded by the 1536-byte R503 template implementation documented below.

A diagnostic parser revision now reports failure stage, packet index/type/length, header scan count, body byte count, and checksum values without exposing biometric payload. It adds bounded `EF01` marker scanning. The actual failure cause is not yet known. Rebuild and hardware re-test are pending; no claim of successful template export is made.

### P8 stages

1. **P8.1 — R503 Template Export Feasibility:** audit the exact pinned library and firmware; establish a read-only export method and transfer constraints.
2. **P8.2 — Firmware Template Export:** implement a session-protected, bounded export protocol after feasibility is established.
3. **P8.3 — React Front-End:** Web Serial, template reception/reassembly, integrity verification, operator metadata.
4. **P8.4 — Local API + PostgreSQL:** Node.js API stores template bytes as BYTEA plus metadata/audit.
5. **P8.5 — End-to-End Test:** export → USB → React → API → PostgreSQL → retrieve → compare bytes/checksum.

### Safety

- Preserve slots 1 and 2; slot 3 remains empty.
- P8.1 is read-only. No `ENROLL_COMMIT`, `storeModel`, overwrite, delete, `deleteModel()`, or `emptyDatabase()`.
- Do not upload changed firmware without explicit authorization.
- Treat templates as sensitive biometric data. Do not expose raw bytes in normal list responses or browser logs.
- Confirm template format/length from actual library/protocol evidence; sensor model alone does not prove compatibility.

See [P8 plan](../tests/P8-Data-Communication/README.md).

## P7.5 identity policy clarification

The earlier backend-provisioned device-ID workflow was a proposal, not an implemented requirement. The user's later decision is that local USB operation and enrollment/export must not require backend registration. Keep `device_id: null` valid. Optional inventory registration is separate. Supabase authentication belongs to the Front-End/backend layer, not ESP32 firmware.

## Release gates

- Keep `default_envs = p6` until explicit release approval.
- Preserve slots 1 and 2.
- No persistent fingerprint operation or firmware upload without explicit user authorization.
- A build pass is not a hardware pass; template export is proven only with actual bytes and integrity evidence.


### P8 build verification update

User-reported `pio run -e p8` completed successfully: ESP32-C3 image created, 1 environment succeeded, duration 92.69 seconds. This confirms compilation/image generation only; no upload or R503 export hardware test is confirmed. P8 hardware verification remains pending.


### P8 packet-size diagnosis update

The diagnostic hardware log showed the first DATA packet with `packet_type=2` and `packet_length=130`. The earlier parser incorrectly required 258. R503 manual documentation states the packet payload size is configurable and 128 bytes by default; packet length is payload size + 2 checksum bytes. Thus 130 indicates 128 payload bytes. The Adafruit template-extractor example's two 256-byte payload packets applies to a different packet-size configuration.

Historical intermediate parser (superseded): commit `f353d3d` accepted variable packet sizes but still accumulated only 512 bytes. The fifth DATA packet observed on hardware and the R503 manual's 1536-byte specification showed that the template-length assumption remained wrong.


### P8.3 — configuration-aware template export update (15 December 2026)

Historical intermediate parser (superseded): commit `02453f3` read R503 packet-size parameters correctly but still calculated packet count for a 512-byte payload. The current implementation retains the read-only packet-size handling while using the correct 1536-byte template length and receive-until-END_DATA framing.


### P8 corrected template-size finding and chunked transfer implementation — 15 December 2026

The previous P8 implementation incorrectly treated the R503's 512-byte characteristic value as the full template size. GROW's R503/R503-M22 manual v1.4 explicitly lists **Characteristic value size = 512 bytes** and **Template size = 1536 bytes**. It also describes the UpChar multi-packet transfer and DATA/END_DATA identifiers. The user's fifth-DATA-packet diagnostic is consistent with the parser stopping too early at 512 bytes.

Revised source committed on `main`:
- Firmware receiver accumulates exactly 1536 bytes and waits for END_DATA, validating packet address, payload size and checksum.
- Supports packet payload sizes 32, 64, 128 and 256 bytes, with a 52-packet hard bound.
- Adds `READ_TEMPLATE_CHUNK` and `END_TEMPLATE_EXPORT` to the existing `EXPORT_TEMPLATE` flow.
- Sends four 384-byte chunks encoded as Base64, below the 1024-byte JSON Lines response bound.
- Holds the template only in a bounded RAM cache; clears it after END, after 60 seconds, on a new export, and when the USB session deactivates.
- Host Test Client reassembles chunks, validates transfer metadata, 1536-byte total length and CRC32, redacts chunk payloads in logs, and zeroes its assembled buffer after validation.

This revision is source-committed but **not yet build-verified or hardware-tested**. Next gate: user pulls latest `main`, runs `pio run -e p8`, and shares the full build output. If it passes, request explicit authorization before uploading the changed firmware. First hardware export test: slot 1 only, then re-check count/slots. Preserve slots 1 and 2; no commit/store/delete/clear operations.


## P8 latest milestone update — 15 December 2026

- P8.1: R503 1536-byte template size and read-only UpChar path established from the GROW manual and library audit.
- P8.2: User hardware logs confirm successful 1536-byte exports for slots 1 and 2, four 384-byte chunks per template, and successful firmware cache release.
- P8.3: Existing HTML Host Test Client successfully reassembled both templates and validated CRC32 (\`0xFDF00704\` for slot 1; \`0x565EAE98\` for slot 2).
- Post-export read-only integrity: count 2; slot 1 occupied; slot 2 occupied; slot 3 empty. No persistent sensor write/delete operation was performed.
- P8.4: React + Vite + TypeScript application scaffold and first functional Web Serial flow committed under \`apps/enrollment-web/\`. It includes HELLO, read-only slot inspection, 1536-byte chunked export, CRC32 and SHA-256, operator name/SIM-valid-until fields, and in-memory biometric buffer cleanup.
- P8.4 validation is pending: user must run \`npm install\` and \`npm run build\`, then test browser connection and export both existing slots. Do not call P8.4 passed until logs are supplied.
- P8.5 local Node.js API/PostgreSQL and P8.6 end-to-end persistence/retrieval remain not started.
- \`default_envs = p6\` remains unchanged. Preserve R503 slots 1 and 2. No \`ENROLL_COMMIT\`, store, overwrite, delete or database-clear operations during P8 export tests.


## P8 status correction — 15 December 2026

The earlier P8 section above contains superseded PostgreSQL/Laragon planning and pending-stage statements. The current agreed implementation is **MySQL/MariaDB from XAMPP**, not PostgreSQL.

| Stage | Scope | Current result |
|---|---|---|
| P8.1 | R503 export feasibility | PASS |
| P8.2 | ESP32-C3 read-only 1536-byte export and chunked USB protocol | HARDWARE PASS for slots 1 and 2 |
| P8.3 | HTML Host Test Client four-chunk reassembly and CRC32 | PASS for slots 1 and 2 |
| P8.4 | React + Vite + TypeScript front-end | PASS for tested core workflow |
| P8.5 | Node.js API + XAMPP MySQL save | PASS — user confirmed enrollment/template saved in database |
| P8.6 | Database read-back and byte-length/CRC32/SHA-256 comparison | PENDING |

### Current P8 implementation

- Frontend: `apps/enrollment-web/`.
- Backend: `apps/enrollment-api/`, Node.js + TypeScript + Express.
- Database: XAMPP MySQL/MariaDB, `atomic_enrollment`; schema in `apps/enrollment-api/database/schema.sql`.
- Binary template storage: `VARBINARY(1536)`.
- API health/typecheck/build were confirmed by user. React save succeeded after CORS `WEB_ORIGIN` allowed both `http://127.0.0.1:5173` and `http://localhost:5173`.
- API remains localhost-only and unauthenticated for development; do not expose to LAN/public.
- P8.6 must retrieve the saved template and independently compare 1536-byte length, CRC32 and SHA-256 to pre-save values before PASS.

P8 validation records are under `tests/P8-Data-Communication/`: P8.1 through P8.6 each have a dedicated README/report. Preserve R503 slots 1 and 2; all sensor checks remain read-only. Keep `default_envs = p6`.
