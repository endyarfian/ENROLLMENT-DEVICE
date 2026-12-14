# P8 — Data Communication

**Status:** Revised P8.2 implementation for the R503's 1536-byte template and chunked USB transfer is committed to `main`; build and hardware validation are pending.  
**Repository:** `endyarfian/ENROLLMENT-DEVICE` · **Branch:** `main`

## Objective

Prove the first centralized biometric data path:

`GROW R503 → ESP32-C3 template export → USB CDC → React Front-End → local Node.js API → PostgreSQL (Laragon) → retrieve and verify integrity`.

The current scope is only template export, transfer, local database storage, and retrieval. Fleet Device hardware is not available and is not required for P8.

## Agreed architecture

- Enrollment Device: ESP32-C3 + GROW R503; USB CDC at 115200 baud; sensor UART at 57600 baud.
- Host: React + Vite + TypeScript using Web Serial.
- Backend: local Node.js + TypeScript REST API.
- Database: PostgreSQL running under Laragon.
- React must not connect directly to PostgreSQL; all database access goes through the local API.
- Firmware does not connect directly to PostgreSQL, Supabase, or the internet.
- Local USB operation does not require backend registration. `device_id: null` remains valid.
- Supabase production, Tauri, SQLite offline cache, Vercel, MQTT, Fleet Device import, whitelist assignment, and vehicle tests are outside P8.

## Work breakdown

### P8.1 — R503 Template Export Feasibility
Audit the exact pinned Adafruit Fingerprint library and current P6/P7 services. Establish the real read-only export API/command sequence, payload length, packet framing, transfer limits, timeout behavior, and integrity checks. Distinguish source-level evidence from hardware proof.

**Corrected source finding:** GROW R503 manual v1.4 specifies 1536-byte templates and distinguishes them from 512-byte characteristic values. The previous audit conflated those sizes. The manual specifies packet identifiers DATA (0x02) and END_DATA (0x08), with configurable 32/64/128/256-byte payloads. See [P8.1 audit report](./P8.1-template-export-feasibility/AUDIT-REPORT.md).

### P8.2 — Firmware Template Export
After P8.1, implement a dedicated read-only export command in the P7 stabilization codebase. Use bounded transfer framing; include transfer identity, slot, length/chunk metadata, and integrity validation as justified by the audit. Enforce an active USB session and reject invalid slots or incomplete requests.

Export must not create, overwrite, commit, or delete a sensor template. Preserve P6 and `default_envs = p6`. Build and hardware-test separately; firmware upload requires explicit user authorization.

**Exit gate:** actual template bytes exported with matching length/checksum, while template count and occupied slots remain unchanged.

### P8.3 — React Front-End
Build the React + Vite + TypeScript test UI. Connect through Web Serial, perform HELLO/session handling, initiate export, reassemble the transfer, validate integrity, and collect operator metadata.

### P8.4 — Local API and PostgreSQL
Build a Node.js + TypeScript REST API connected to Laragon PostgreSQL. Store template binary as `BYTEA`, with operator/template metadata and an enrollment/export audit record. Use parameterized SQL, validation, transactions, and backend-only environment credentials. Ordinary list responses must not expose template bytes.

### P8.5 — End-to-End Test
Test export → USB → React → API → PostgreSQL → retrieval. Compare exact byte length and SHA-256; verify the R503 template count and occupied slots remain unchanged.

## Data and security rules

- Fingerprint templates are sensitive biometric data. Do not treat them as ordinary operator profile fields.
- Do not store fingerprint images; P8 concerns R503 template data only.
- Do not expose raw template bytes in normal list/detail responses or browser logs.
- Keep PostgreSQL credentials on the backend, never in React or firmware.
- Use a template format/version identifier; do not assume format details without library/protocol evidence.
- SHA-256 verifies transfer integrity, not authenticity or confidentiality. Production encryption, key management, authorization, retention, and audit policy must be designed before Supabase deployment.

## Hardware safety and constraints

- Latest confirmed sensor state: count 2; slot 1 occupied; slot 2 occupied; slot 3 empty; next available slot 3.
- Preserve slots 1 and 2.
- P8.1 must be read-only. No `ENROLL_COMMIT`, `storeModel`, overwrite, delete, `deleteModel()`, or `emptyDatabase()` during export validation.
- Slot count/info is not template export. Export is proven only after actual bytes are received and integrity-checked.
- No firmware upload without explicit authorization.
- P7.7 passed only for its documented executed scope; P8 is new feature work.

## Non-goals

Fleet Device template import, MQTT, whitelist assignment, Supabase production integration, Edge Functions, Tauri packaging, SQLite offline queue, Vercel deployment, and vehicle testing.

## Current baseline

- P6: validated protocol baseline in `src/protocol/`.
- P7: stabilization firmware in `src/firmware-stabilization/`, entry `p7_main.cpp`.
- Protocol version 1.0; firmware identity `1.0.0-dev`; `device_id: null`.
- PlatformIO default remains `p6`.
- Existing R503 slots 1 and 2 must remain intact.

Existing build commands:

```powershell
pio run -e p6
pio run -e p7
```


### P8.3 — R503 Template Transfer Diagnostics

The first P8 hardware run confirmed USB CDC, HELLO, PING, GET_INFO, GET_STATUS, GET_CAPABILITIES, and read-only slot inspection. Both `EXPORT_TEMPLATE` slot 1 and slot 2 returned `TEMPLATE_TRANSFER_INVALID`. Before and after checks reported count 2, slots 1/2 occupied, slot 3 empty.

A diagnostic parser revision now reports non-biometric transfer metadata on failure: failure stage, packet index/type/length, header scan count, received body byte count, and checksum values when available. It also scans for the `EF01` packet marker within a small bounded noise window. No template bytes are logged in diagnostics.

Possible failure stages include `HEADER_TIMEOUT`, `PACKET_LENGTH`, `PACKET_TYPE`, `ADDRESS_MISMATCH`, `BODY_TIMEOUT`, and `CHECKSUM_MISMATCH`. These are diagnostic classifications, not yet evidence of the actual hardware cause. The next test must capture the returned failure stage before changing expected packet framing.

**Safety:** this remains read-only (`loadModel` + `getModel`). No commit/store/delete/empty operation is added. Preserve slots 1 and 2. Build the updated P8 environment before upload; upload requires explicit authorization.

### Current P8.2 source files

- `src/data-communication/p8_main.cpp`
- `src/data-communication/protocol_handler.cpp` / `.h`
- `src/data-communication/template_export_service.cpp` / `.h`
- `platformio.ini` — isolated `[env:p8]`; `default_envs = p6` is unchanged.

Build command to run locally after pulling:

```powershell
pio run -e p8
```

Do not upload yet. First inspect the build output and correct any compile issues; hardware upload requires explicit authorization.


## P8 build verification — user-reported result

- Command: `pio run -e p8`
- Result: **SUCCESS** — `Successfully created ESP32-C3 image`; 1 succeeded, 0 failed.
- Duration: 92.69 seconds.
- This confirms the isolated P8 environment compiles and produces an ESP32-C3 firmware image.
- This is build evidence only. No P8 firmware upload or R503 template-export hardware test is confirmed by this result. P8.1 hardware verification and P8.2 hardware verification remain pending.


### P8.3 packet-size diagnosis update

The first diagnostic run showed `packet_type=2` and `packet_length=130` for the first R503 DATA packet. This is consistent with a 128-byte payload plus 2 checksum bytes. The R503 manual states 128-byte packet payload is the default and packet length is N+2; the Adafruit extractor example uses 256-byte payload packets and therefore does not describe this device's current packet configuration.

The parser now reads bounded variable packet sizes, validates address/checksum per packet, accumulates exactly 512 bytes, and requires the final END_DATA packet. Commit `f353d3deb5f899d17c1ab489042064372f50735a`. Build/hardware verification is pending. Export remains unproven until the actual template bytes pass host-side validation.


## P8.3 configuration-aware R503 packet transfer — 15 December 2026

- Updated `src/data-communication/template_export_service.cpp` to call `finger.getParameters()` before export. In the pinned Adafruit Fingerprint Sensor Library 2.1.4, this method maps the sensor packet-size register codes to actual payload byte sizes (32, 64, 128, or 256) in the public `finger.packet_len` field. The export path uses that mapped byte size; it does not call `setPacketSize()` or alter sensor configuration.
- The receiver calculates the expected packet count as `512 / packetPayloadSize`, rejects unsupported/non-dividing sizes, validates the exact per-packet payload length and packet sequence (DATA for preceding packets, END_DATA for the final packet), verifies each checksum, and captures the address from the first packet before requiring all subsequent packet addresses to match.
- Successful metadata now includes the sensor packet payload size and packet count. The Host Test Client preserves the structured firmware error and prints `failure_stage`, packet index/type/length, header bytes scanned, and body bytes received without logging biometric payload.
- Firmware source commit: `02453f30d77ea22fe1e083a37038c73f2d668327`. Host Test Client commit: `5168d1a147c3784ecdd2005e3c38bfc359370e87`.
- Source implementation is committed but **build and hardware verification are pending**. The user-described mock parser tests are treated as simulation-only evidence; they have not been independently reproduced in this session. Do not upload this changed firmware until the P8 build passes and the user explicitly authorizes the upload.
- Preserve fingerprint slots 1 and 2. No template write, overwrite, enrollment commit, or deletion is part of this export path.


## P8.2 revised implementation — 15 December 2026

The previous 512-byte assumption was incorrect for the GROW R503 template. The R503 manual specifies **1536 bytes per template** and separately lists a 512-byte characteristic value. The user's hardware log showed a fifth 128-byte DATA packet after the previous parser had already accumulated 512 bytes, consistent with the 1536-byte specification.

The revised firmware implementation now:
- Receives the full 1536-byte sensor stream until END_DATA (0x08), with bounded packet count and per-packet checksum/address validation.
- Uses the sensor's read-only packet-size parameter (32/64/128/256 bytes).
- Caches the complete export temporarily in RAM.
- Exposes `EXPORT_TEMPLATE`, `READ_TEMPLATE_CHUNK`, and `END_TEMPLATE_EXPORT`.
- Transfers four 384-byte chunks, each Base64 encoded, keeping each JSON response within the 1024-byte line limit.
- Clears the firmware cache on END, 60-second timeout, new export, or USB session deactivation.
- Reassembles and validates 1536 bytes + CRC32 in the Host Test Client; biometric Base64 data is redacted from logs and the host buffer is zeroed after validation.

**Current gate:** source commits are present on `main`; user must pull and run `pio run -e p8`. This source revision has not yet been build-verified or uploaded. Do not upload without explicit authorization. First hardware export test must be slot 1 only, followed by read-only slot/count verification.
