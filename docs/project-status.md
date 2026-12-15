# Project Status — 15 December 2026

## Current project baseline

**A.T.O.M. Enrollment Device 1.0.0 — P8.8 Two-Finger Batch Enrollment is the accepted stable baseline.** The user has physically exercised the revised workflow and confirmed that it behaves as expected.

The required flow is:

`One Start → RIGHT_THUMB capture → LEFT_THUMB capture → one Save → one SQL transaction → verify cleanup of both temporary R503 slots`.

Both thumbs have equal authentication authority. RIGHT_THUMB is the required enrollment order, not a primary credential.

## Repository and release state

- Repository: `endyarfian/ENROLLMENT-DEVICE`.
- Active branch: `main`.
- Maintained source: `release/src/1.0.0/` (ESP32-C3 firmware, React dashboard, Node API).
- Build record: `release/build/1.0.0/README.md`.
- Root development environments P0–P8 remain in place; root `default_envs = p6`.
- Release PlatformIO environment `1_0_0` is the PlatformIO name for the P8.8 release version 1.0.0; `p8` remains as a development/regression alias. Release command: `cd release/src/1.0.0; pio run -e 1_0_0`.
- Obsolete root `apps/` has been removed. Release applications remain under `release/src/1.0.0/apps/`.
- Sixteen runtime emoji headers are retained; unused source/legacy emoji headers were removed.
- P8.8 functional baseline commit: `12d3e79001752ec29952e669d51f4fe8d73e06b8`. OLED bitmap integration and the named release build environment are subsequent source changes; their build/hardware validation must be recorded separately.
- Latest completed workflow [#64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344) passed all three jobs after a documentation-only update in the versioned release workspace. Run #63 also passed all three jobs for the P8.8 source baseline commit.
- CI artifact is stored in GitHub Actions; no firmware binary is committed to `release/build/1.0.0/` and no firmware upload is implied by CI.

## Hardware baseline

- ESP32-C3 SuperMini 16-pin; OLED SSD1306 128×64 I²C at 0x3C.
- R503 UART 57600 baud; USB CDC 115200 baud.
- GPIO mapping: OLED SDA 0, SCL 1; R503 TXD→GPIO4, RXD←GPIO5; active-low WAKEUP→GPIO6.
- Full pinout and current idle/sleep behavior: [hardware baseline](hardware-baseline.md).

## Test status

| Stage | Scope | Current result |
|---|---|---|
| P0–P5 | Hardware bring-up and historical feature tests | Historical documented results; see [test history](test-history.md) |
| P6 | JSON Lines protocol baseline | PASS for documented test matrix |
| P7 | Firmware stabilization | PASS for exercised P7.7 scope; documented coverage caveats remain |
| P8.1 | R503 export feasibility | PASS |
| P8.2 | ESP32-C3 read-only 1536-byte template export | HARDWARE PASS for slots 1 and 2 |
| P8.3 | Host Web Serial transfer/reassembly/CRC32 | PASS for tested slots 1 and 2 |
| P8.4 | React Web Serial export and integrity | PASS for exercised core workflow |
| P8.5 | React → local Node API → XAMPP MySQL save | User-confirmed PASS |
| P8.6 | Database retrieval/integrity and SQL metadata/audit checks | User-confirmed PASS |
| P8.7 | Two-finger sequential-save workflow | User-confirmed PASS (historical workflow) |
| P8.8 | Two-finger batch workflow, one SQL transaction and cleanup | User-confirmed stable/PASS; latest CI also PASS |

See [P8 test index](../tests/P8-Data-Communication/README.md) and [P8.8 procedure](../tests/P8-Data-Communication/P8.8-two-finger-batch-enrollment/README.md).

## P8.8 behavior contract

- One enrollment session captures RIGHT_THUMB first, then LEFT_THUMB.
- Both captures are matched and exported to two distinct temporary R503 slots (allocation starts at slot 3).
- Dashboard holds both verified exports temporarily; it does not write to the database after the right thumb alone.
- One batch API request stores one operator, two finger rows and one audit event in a single SQL transaction.
- The request UUID is random, per-session and retained in session storage for idempotent retry; it contains no biometric data.
- After database confirmation, both authorized temporary sensor slots are deleted and independently verified empty.
- A partial cleanup retry does not repeat the database POST.
- Full success is shown only after database persistence and cleanup are confirmed.
- On mismatch, the whole session is aborted and tracked temporary templates are cleaned; do not continue only the current finger.
- Slots 1 and 2 remain protected.

## Sensor #1 investigation — unresolved

Sensor #1 was explicitly cleared and its template count was verified as zero. Subsequent raw R503 diagnostics consistently received valid responses for GET_PARAMETERS, GET_TEMPLATE_COUNT (zero) and VERIFY_PASSWORD. Nevertheless, normal P8.8 integration after USB handshake has reported `SENSOR_UNAVAILABLE`. Sensor #2 works in the same ESP32-C3/circuit setup.

This is a sensor-specific integration issue still under investigation. Raw command ACKs are not proof of successful P8.8 initialization or enrollment. Do not run the erase/recovery utility again.

## Architecture and scope

Data path:

`R503 → ESP32-C3 → USB CDC → React/Web Serial → local Node.js API → XAMPP MySQL/MariaDB → metadata/read-back verification`.

- Dashboard does not connect directly to MySQL.
- API is unauthenticated for local development and must remain bound to loopback only.
- Fleet Device assignment, SIM expiry enforcement and broader fleet business workflows are outside the current Enrollment Device scope.

## Safety and release gates

- Keep root and release `default_envs = p6` unless explicitly approved.
- Do not upload firmware without fresh explicit authorization.
- Do not perform persistent sensor operations without explicit authorization.
- Do not rerun sensor erase/recovery firmware.
- Never share raw template bytes, Base64 or SQL `template_data`.
- A successful CI build does not prove hardware behavior; preserve the user-confirmed P8.8 baseline and require targeted regression for future changes.
