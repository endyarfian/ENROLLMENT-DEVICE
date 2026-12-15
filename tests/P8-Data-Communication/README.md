# P8 — Data Communication

**Current status (15 December 2026): P8.1–P8.8 PASS for their documented and user-confirmed scopes.** P8.8 is the accepted stable two-finger batch enrollment baseline. See the stage reports for test details and limitations.

**Repository:** `endyarfian/ENROLLMENT-DEVICE` · **Branch:** `main`

## Objective

Validate the data path:

`GROW R503 → ESP32-C3 → USB CDC → React Front-End → local Node.js API → MySQL/MariaDB (XAMPP) → retrieve and verify integrity`.

P8 covers read-only template export, host receipt, local database persistence and retrieval. Fleet Device hardware and assignment are outside this milestone.

## Agreed architecture

- Enrollment Device: ESP32-C3 + GROW R503; USB CDC 115200 baud; sensor UART 57600 baud.
- Front-end: React + Vite + TypeScript using Web Serial.
- Backend: local Node.js + TypeScript REST API.
- Database: XAMPP MySQL/MariaDB, database `atomic_enrollment`.
- React communicates with SQL only through the local API; it never connects directly to MySQL.
- Local USB operation does not require backend registration; `device_id: null` is valid.
- The unauthenticated development API must remain bound to loopback; do not expose it to LAN/public networks.

## Work breakdown and current status

| Stage | Scope | Status |
|---|---|---|
| P8.1 | R503 template export feasibility, manual/library audit | PASS |
| P8.2 | ESP32-C3 read-only 1536-byte export, bounded cache and chunked USB protocol | HARDWARE PASS for slots 1 and 2 |
| P8.3 | Host Web Serial harness, four-chunk reassembly and CRC32 validation | PASS for slots 1 and 2 |
| P8.4 | React + Vite + TypeScript front-end, Web Serial export and integrity calculation | PASS for tested core workflow |
| P8.5 | Local Node.js API, XAMPP MySQL schema and React database save | User-confirmed PASS |
| P8.6 | Database template retrieval and integrity | User-confirmed PASS |
| P8.7 | Two-finger sequential-save enrollment | User-confirmed PASS (historical workflow) |
| P8.8 | Two-finger batch enrollment, one Start/Save, one SQL transaction, two-slot cleanup | **User-confirmed stable/PASS** |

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

## P8.8 — Accepted batch workflow

1. Start Enrollment once and enter operator metadata once.
2. Capture RIGHT_THUMB twice, wait for finger removal, match and store it in a temporary R503 slot.
3. Export and integrity-check the right-thumb template; do not save to the database yet.
4. Capture LEFT_THUMB with the same capture/match/removal process in a second distinct temporary slot.
5. Export and integrity-check the left-thumb template.
6. Enable one Save Enrollment action only after both verified templates are ready.
7. Submit one `POST /api/v1/enrollments/batch`. The API validates both templates and persists one operator, two finger rows and one batch audit event in one SQL transaction.
8. After API/database confirmation, delete both authorized temporary R503 slots and verify each empty.
9. Show final success only after persistence and both cleanup checks pass.
10. A retry after partial cleanup retries only remaining cleanup; it must not submit another batch POST.
11. A random per-session UUID provides idempotent retry and contains no biometric data.
12. A mismatch aborts the entire session; do not preserve one finger and retry only the other.

Both fingers have equal authentication authority. RIGHT_THUMB is only the required enrollment order.

## P8.2 export evidence

- Template length: 1536 bytes.
- Sensor packet payload: 128 bytes; 12 packets per template.
- USB transfer: four 384-byte chunks per template.
- Slot 1 CRC32: `0xFDF00704`.
- Slot 2 CRC32: `0x565EAE98`.
- Firmware cache is released after each transfer.
- No sensor write/overwrite/delete occurred during the P8.2 export test.

## P8.5 / P8.6 database notes

- API: `release/src/1.0.0/apps/enrollment-api/`.
- Dashboard: `release/src/1.0.0/apps/enrollment-web/`.
- Database: `atomic_enrollment`.
- Template storage: `VARBINARY(1536)`.
- Dashboard never connects directly to MySQL.
- Read-back and SQL verification are metadata/integrity-only. Never select, screenshot or paste `template_data`.
- Keep the unauthenticated API loopback-only.

## Current CI evidence

P8.8 source baseline commit: `12d3e79001752ec29952e669d51f4fe8d73e06b8`.

Latest completed GitHub Actions [run #64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344) completed successfully after a documentation-only release workspace update. Run #63 also passed for the source baseline. The verified jobs are:
- ESP32-C3 P8 PlatformIO build.
- React dashboard production build.
- Node.js API typecheck and production build.

CI verifies builds, not physical sensor behavior. The user separately confirmed the P8.8 workflow is stable.

## Separate Sensor #1 issue

Sensor #1's isolated raw protocol diagnostics repeatedly returned valid responses, including template count zero. However, the normal P8.8 firmware path has still reported `SENSOR_UNAVAILABLE` after USB handshake, while Sensor #2 worked on the same ESP32-C3/circuit. This is an open Sensor #1 integration diagnosis and does not change the accepted P8.8 workflow baseline. Do not rerun the erase utility.

## Data safety and constraints

- Preserve R503 slots 1 and 2; temporary allocation begins at slot 3.
- No persistent sensor operation without explicit authorization.
- Never paste raw templates, Base64 or SQL `template_data`.
- Do not expose the unauthenticated API to LAN/public networks.
- Do not upload firmware without explicit authorization.
- Root and release `default_envs = p6` remain unchanged.
