# Enrolment Device 1.0

USB-connected biometric enrollment terminal for the A.T.O.M. fleet platform.

The device uses an ESP32-C3 SuperMini, an OLED status display, and a GROW R503 fingerprint sensor. A computer connects over native USB CDC; the Front-End communicates through Web Serial and the device's JSON Lines protocol.

## Current project status

- **P6:** validated protocol baseline in `src/protocol/`.
- **P7:** stabilization firmware in `src/firmware-stabilization/`; P7.7 hardware regression passed for the executed scope, with documented caveats.
- **P8 — Data Communication:** P8.1–P8.5 passed for their documented scopes. P8.2 firmware export is HARDWARE PASS for R503 slots 1 and 2; P8.3 host harness, P8.4 React export workflow, and P8.5 React-to-XAMPP-MySQL save are PASS. P8.6 read-back script returned `P8_6_RESULT: PASS`; the subsequent SQL query confirmed operator/template linkage, 1536-byte format, matching slot-1 CRC32, source slot and `ENROLLMENT_STORED` audit event. The full SHA-256 hex was truncated in phpMyAdmin output, but its database field is populated.
- **Firmware identity:** `1.0.0-dev`; `device_id: null` is valid for local USB operation. Backend registration is not required.
- **PlatformIO default:** `p6`; do not change without explicit release approval.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant (PlatformIO target: `esp32-c3-devkitm-1`; verify exact clone/revision).
- 0.96-inch 128×64 I²C OLED (SSD1306 assumed; address configured as `0x3C`).
- GROW R503 fingerprint sensor, standard 3.3 V variant, WAKEUP enabled.
- USB-C native USB CDC connection.

See [hardware baseline](docs/hardware-baseline.md).

## Repository layout

```text
include/                         Shared hardware configuration
src/protocol/                    P6 baseline firmware
src/firmware-stabilization/      P7 stabilization firmware (entry: p7_main.cpp)
src/tests/P0-P5/                 Historical test firmware
tests/P0-P5/                     Historical test plans
tests/P6-protocol/               P6 protocol tests
tests/P7-Firmware-Stabilization/ P7 audit and verification records
tests/P8-Data-Communication/     P8.1–P8.6 test plans and validation reports
tests/host-client/               Browser Web Serial Host Test Client
apps/enrollment-web/             P8.4 React + Vite + TypeScript front-end
docs/                            Hardware, development, status, test history
memory.md                        Durable project handoff/context
platformio.ini                   P0–P8 PlatformIO environments
```

## PlatformIO environments

| Environment | Source selection | Purpose |
|---|---|---|
| `p0`–`p5` | Matching `src/tests/Px/` folder | Historical test firmware |
| `p6` | `src/protocol/` | Validated protocol baseline |
| `p7` | `src/firmware-stabilization/` | Stabilization/release preparation |
| `p8` | P7 stabilization modules + `src/data-communication/` | R503 template export development |

Build explicitly:

```powershell
pio run -e p6
pio run -e p7
pio run -e p8
```

Do not upload changed firmware without explicit authorization. Do not run persistent fingerprint operations during routine validation.

## Host Test Client

From the repository root:

```powershell
py -m http.server 8000
```

Open `http://localhost:8000/tests/host-client/` in a Web Serial-capable browser. Close PlatformIO Serial Monitor first if it holds the same COM port.

The existing safe client supports handshake, read-only inspection, events, and a non-committing enrollment prepare/capture/cancel flow. Do not send `ENROLL_COMMIT` during routine integration tests.

## Fingerprint data safety

Latest confirmed sensor baseline: template count **2**, slot 1 occupied, slot 2 occupied, slot 3 empty (read-only checks before/around P8 export). P8.2/P8.3 exported and verified both occupied templates at 1536 bytes; React P8.4 repeated the core export workflow. P8.5 save to XAMPP MySQL was confirmed by the user. P8.6 retrieval script returned PASS against API-returned metadata; SQL query also confirmed operator/template linkage, 1536-byte length, slot-1 CRC32, source slot and `ENROLLMENT_STORED` audit event. Full SHA-256 hex was truncated in the displayed SQL output.

Never share raw template bytes or Base64. Preserve slots 1 and 2; do not perform sensor writes/deletes during this validation.

## Development boundaries

- Enrollment Device works over local USB without backend registration.
- React sends exported template data to a local Node.js API; React does not connect directly to MySQL/MariaDB.
- MySQL/MariaDB from XAMPP is the local development database (`atomic_enrollment`).
- Supabase production integration and Fleet Device distribution are later work, not part of P8.


## P8.4 React front-end

The React + Vite + TypeScript application is in \`apps/enrollment-web/\`. See its [README](apps/enrollment-web/README.md) and the [P8.4 validation plan](tests/P8-Data-Communication/P8.4-react-frontend/README.md).

