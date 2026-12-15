# A.T.O.M. Enrollment Device 1.0.0

USB-connected biometric enrollment terminal for the A.T.O.M. fleet platform.

The device uses an ESP32-C3 SuperMini, an OLED status display and a GROW R503 fingerprint sensor. A computer connects over native USB CDC; the React dashboard communicates with the device through Web Serial and a JSON Lines protocol.

## Current baseline

- **Stable workflow:** P8.8 — two-finger batch enrollment. The user has confirmed that the complete workflow behaves as expected.
- **Enrollment sequence:** one Start Enrollment → capture RIGHT_THUMB → capture LEFT_THUMB → one Save Enrollment → one database transaction → verify cleanup of both temporary R503 slots.
- **Automated verification:** latest GitHub Actions run [#64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344) passed the P8 firmware build, React production build and API typecheck/build after the versioned release documentation refresh. The underlying P8.8 source baseline is commit `12d3e79001752ec29952e669d51f4fe8d73e06b8` (also verified by run [#63](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49549790721)).
- **PlatformIO root default:** `p6`. Keep unchanged unless explicitly approved.
- **Release workspace:** maintained source is under `release/src/1.0.0/`; build records and CI artifact information are under `release/build/1.0.0/`.
- **Open hardware investigation:** Sensor #1 responds correctly to isolated raw R503 protocol diagnostics, but its integration through the normal P8.8 firmware has still reported `SENSOR_UNAVAILABLE`. Do not confuse this sensor-specific investigation with the user-confirmed P8.8 baseline.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant; PlatformIO target `esp32-c3-devkitm-1`.
- 128×64 I²C OLED, SSD1306, address `0x3C`.
- GROW R503 fingerprint sensor with WAKEUP.
- USB-C native USB CDC.

| Connection | ESP32-C3 |
|---|---:|
| OLED SDA | GPIO0 |
| OLED SCL | GPIO1 |
| R503 TXD → MCU RX | GPIO4 |
| R503 RXD ← MCU TX | GPIO5 |
| R503 WAKEUP (active LOW) | GPIO6 |

R503 UART is 57600 baud; USB CDC is 115200 baud; PlatformIO upload speed is 460800 baud. See [hardware baseline](docs/hardware-baseline.md).

## Repository layout

```text
.github/workflows/              Release build verification workflow
include/                         Shared hardware configuration
src/tests/P0-P5/                 Historical test firmware
src/protocol/                    P6 protocol firmware
src/firmware-stabilization/      P7 stabilization firmware
src/data-communication/          P8 data-communication firmware modules
tests/                           Test procedures, reports and host client
release/src/1.0.0/               Versioned firmware, React dashboard and Node API
release/build/1.0.0/             Release notes and CI build/artifact record
docs/                            Hardware, development, status and test history
memory.md                        Durable project handoff and decision history
platformio.ini                   Root P0–P8 environments (default p6)
```

The obsolete root-level `apps/` directory is intentionally absent. The maintained applications exist only under `release/src/1.0.0/apps/`.

## PlatformIO environments

| Environment | Source | Purpose |
|---|---|---|
| `p0`–`p5` | `src/tests/Px/` | Historical hardware/test firmware |
| `p6` | `src/protocol/` | Protocol baseline |
| `p7` | `src/firmware-stabilization/` | Stabilization firmware |
| `p8` | P7 support modules + `src/data-communication/` | Enrollment data communication |

From repository root:

```powershell
pio run -e p6
pio run -e p7
pio run -e p8
```

The versioned release workspace has its own PlatformIO configuration. The named release build environment is `1_0_0` (release version 1.0.0); `p8` remains available as the development/regression alias. Build the release candidate explicitly:

```powershell
cd release/src/1.0.0
pio run -e 1_0_0
```

To build the P8 development/regression alias instead, run `pio run -e p8`. The root PlatformIO default remains `p6`.

Do not upload firmware without fresh, explicit authorization. A successful build is not permission to upload.

## Applications

- React + Vite + TypeScript dashboard: `release/src/1.0.0/apps/enrollment-web/`
- Node.js + TypeScript API: `release/src/1.0.0/apps/enrollment-api/`
- XAMPP MySQL/MariaDB database: `atomic_enrollment`

The dashboard communicates with the ESP32-C3 over Web Serial and sends enrollment data to the local API. It never connects directly to MySQL. The unauthenticated API must remain loopback-only and must not be exposed to LAN/public networks.

## Test documentation

- [Project status](docs/project-status.md)
- [Development workflow](docs/development.md)
- [Hardware baseline](docs/hardware-baseline.md)
- [Test history](docs/test-history.md)
- [P8 test index](tests/P8-Data-Communication/README.md)
- [P8.8 two-finger batch test](tests/P8-Data-Communication/P8.8-two-finger-batch-enrollment/README.md)

## Biometric data safety

- Never paste raw fingerprint template bytes, Base64 payloads or SQL `template_data` into chat, logs or screenshots.
- Preserve protected sensor slots 1 and 2 during routine tests.
- Do not run erase/recovery utilities or persistent sensor operations without explicit authorization for the specific operation and sensor.
- Do not expose the local unauthenticated API to the network.
- Do not upload firmware without explicit authorization.

## Development boundaries

This repository milestone covers the Enrollment Device hardware-to-database communication and enrollment workflow. Fleet Device distribution, fleet assignment, SIM expiry enforcement and broader fleet business workflows are outside the current device scope.
