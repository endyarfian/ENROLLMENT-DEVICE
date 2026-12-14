# Project Status — 15 December 2026

## Current milestone

**P8 — Data Communication is PASS for the exercised end-to-end scope.** P8.2 firmware export passed on hardware for R503 slots 1 and 2; P8.3 host transfer, P8.4 React core export, P8.5 React-to-XAMPP-MySQL save, and P8.6 database read-back/integrity passed for their documented test scopes. The P8.6 script returned PASS against API-returned metadata; the user's SQL query independently confirmed the operator/template relation, 1536-byte template, slot-1 CRC32, source slot and `ENROLLMENT_STORED` audit row. The full SHA-256 HEX display was truncated by phpMyAdmin, although the field is populated and the read-back script verified SHA-256 against API metadata.

The user's project responsibility is the hardware-to-database communication path. Operator lifecycle, SIM policy enforcement, dashboard business workflows and fleet assignment are outside this device communication milestone.

Latest firmware identity: `1.0.0-dev` (development, not production). `device_id: null` remains valid for local USB operation.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant.
- 0.96-inch I²C OLED.
- GROW R503 fingerprint sensor with WAKEUP.
- USB CDC at 115200 baud; R503 UART at 57600 baud.
- Host Test Client: `tests/host-client/`.

## Latest observed fingerprint database state

Read-only sensor checks supplied during P7/P8 validation:

| Check | Result |
|---|---|
| Template count | 2 |
| Slot 1 | Occupied |
| Slot 2 | Occupied |
| Slot 3 | Empty |
| Next available slot | 3 (pre-export observation) |

Preserve slots 1 and 2. No persistent sensor write/delete operation is part of P8.

## P6 validation summary

| Stage | Scope | Result |
|---|---|---|
| P6.1 | JSON Lines, handshake/status, events | Passed in supplied tests |
| P6.2 | Template count, slot status, allocation | Passed in supplied tests |
| P6.3 | Enrollment preparation, capture/conversion, enrollment capability | Passed in supplied tests |
| P6.4 | Lifecycle/recovery, R503 LED feedback, protocol robustness | Passed with documented coverage caveat |
| P6.5 | Browser Web Serial, host commands/events, prepare/capture/cancel, USB recovery | Full pass for exercised matrix |

## P7 stabilization and build status

P7 is stabilization of the P6 firmware, not a feature-development release. See [P7 status](../tests/P7-Firmware-Stabilization/README.md) and [P7.7 hardware regression](../tests/P7-Firmware-Stabilization/P7.7-hardware-regression/README.md).

- P7.1–P7.5 audits are documented.
- P7.2 USB host-absence detection uses a 1,000 ms debounce.
- User-supplied P7.6 build results: P6 SUCCESS (RAM 15,884 B; flash 389,595 B); P7 SUCCESS (RAM 15,892 B; flash 390,479 B).
- P7.7 hardware regression: PASS for executed scope: HELLO/DEVICE_READY, PING, GET_INFO, GET_STATUS, GET_CAPABILITIES, idle observation, USB loss/reconnect/new HELLO, and read-only template integrity.
- P7.7 did not test browser-only logical port close while physical USB host remains attached.
- P7.3 hardware fault injection remains unverified.
- PlatformIO default remains `p6`.

## P8 — Data Communication

**Objective:** validate the communication path:

`GROW R503 → ESP32-C3 → USB CDC → React Front-End → local Node.js API → XAMPP MySQL/MariaDB → read-back/integrity`.

| Stage | Scope | Result |
|---|---|---|
| P8.1 | R503 export feasibility/manual/library audit | PASS |
| P8.2 | ESP32-C3 read-only 1536-byte export, bounded cache, chunked USB protocol | HARDWARE PASS for slots 1 and 2 |
| P8.3 | HTML Host Test Client, four-chunk reassembly and CRC32 | PASS for slots 1 and 2 |
| P8.4 | React + Vite + TypeScript Web Serial export and integrity calculation | PASS for tested core workflow |
| P8.5 | Node.js API + XAMPP MySQL save from React | USER-CONFIRMED PASS for exercised save workflow |
| P8.6 | Database retrieval and end-to-end integrity | PASS for exercised read-back and SQL metadata/audit checks |

### P8.2 / P8.3 evidence

- R503 template length: 1536 bytes.
- Sensor payload: 128 bytes; 12 packets per template.
- USB transfer: four 384-byte chunks.
- CRC32 slot 1: `0xFDF00704`.
- CRC32 slot 2: `0x565EAE98`.
- Firmware cache released after each transfer.
- Host harness reassembled both templates and validated CRC32.
- No sensor write, overwrite, commit or delete operation occurred.

### P8.4 evidence

User-supplied React browser logs confirmed USB HELLO, read-only slot inspection, export of slots 1 and 2, four chunks per template, 1536-byte length, matching CRC32 and successful SHA-256 calculation. Actual SHA-256 digest strings were not included in the supplied logs. This is a PASS for the tested core workflow, not a cross-browser compatibility claim.

### P8.5 evidence

- Backend: `apps/enrollment-api/`, Node.js + TypeScript + Express + mysql2.
- Frontend: `apps/enrollment-web/`, React + Vite + TypeScript.
- Database: XAMPP MySQL/MariaDB, `atomic_enrollment`.
- Template binary column: `VARBINARY(1536)`.
- User supplied successful backend typecheck/build and `GET /health` response with `status=ok`, `database=connected`.
- CORS was corrected in local `.env` to allow both `http://127.0.0.1:5173` and `http://localhost:5173`.
- User confirmed React successfully saved an enrollment/template into MySQL.
- API is unauthenticated and must remain bound to localhost; do not expose it to LAN/public networks.

### P8.6 evidence and remaining closure

The user ran the PowerShell read-back verification script and supplied `P8_6_RESULT: 'PASS'`. The script computes returned byte length, CRC32 and SHA-256 and compares them with metadata returned by the API. This proves the retrieved bytes are internally consistent with the API-returned stored metadata for the script's checks; it does **not alone** prove equality with the original pre-save React digest values.

User-supplied SQL metadata query for operator ID 1 confirms:
- operator ID 1, operator name `paijo`;
- template ID 1 linked by `t.operator_id = o.id`;
- template length 1536 and format `r503-template-1536-byte-v1`;
- stored CRC32 `FDF00704`, matching the known P8 export CRC32 for R503 slot 1 (`0xFDF00704`);
- source slot 1;
- matching audit event `ENROLLMENT_STORED` with a populated request UUID;
- SHA-256 is populated in the database. phpMyAdmin truncated the displayed HEX value, so the full 64-character digest was not independently inspected in the pasted output.

The pasted phpMyAdmin result truncates the SHA-256 HEX display, so its complete 64-character value is not visible in the evidence. The P8.6 retrieval script's SHA-256 PASS against API-returned metadata remains the integrity evidence for the retrieved bytes.

Never select, screenshot, export or paste `template_data`. Do not paste Base64 or raw biometric bytes.

See [P8 test index](../tests/P8-Data-Communication/README.md), [P8 release verification report](../tests/P8-Data-Communication/P8-release-verification.md), and [P8.6 verification procedure](../tests/P8-Data-Communication/P8.6-end-to-end-persistence/README.md).

## Responsibility boundary

This milestone ends when the hardware-to-database communication and persistence path is verified. Operator lifecycle, SIM expiry business rules, duplicate-enrollment policy, operator status management, dashboard business workflows and Fleet Device assignment are outside this user's device-communication scope and are not a P9 continuation requirement.

## Release and safety gates

- Keep `default_envs = p6` until explicit release approval.
- Preserve R503 slots 1 and 2.
- No persistent fingerprint operation or firmware upload without explicit user authorization.
- A build pass is not a hardware pass; a database insert is not a read-back integrity pass.
- API remains localhost-only and unauthenticated for this development milestone.
