# Enrolment Device 1.0

USB-connected biometric enrollment terminal for the A.T.O.M. fleet platform.

The device uses an ESP32-C3 SuperMini, an OLED status display, and a GROW R503 fingerprint sensor. A computer connects over native USB CDC; the Front-End communicates through Web Serial and the device's JSON Lines protocol.

## Current project status

- **Stable baseline:** A.T.O.M. Enrollment Device 1.0.0, P8.8. The user-confirmed workflow includes two-finger enrollment, batch persistence, and verified temporary-template cleanup. See the release workspace for the maintained application and firmware sources.
- **P6/P7:** retained as historical protocol and firmware-stabilization milestones.
- **PlatformIO root default:** `p6`; do not change without explicit release approval.
- **Release build:** GitHub Actions verifies the P8 firmware build and the release dashboard/API builds from `release/src/1.0.0/`.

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
src/firmware-stabilization/      P7 stabilization firmware
src/data-communication/          P8 data-communication firmware modules
src/tests/P0-P5/                 Historical test firmware
tests/                           Test plans, validation reports and host test client
release/src/1.0.0/               Maintained 1.0.0 firmware, dashboard and API
docs/                            Hardware, development, status and test history
memory.md                        Durable project handoff/context
platformio.ini                   Root P0–P8 development environments
```

## PlatformIO environments

| Environment | Source selection | Purpose |
|---|---|---|
| `p0`–`p5` | Matching `src/tests/Px/` folder | Historical test firmware |
| `p6` | `src/protocol/` | Validated protocol baseline |
| `p7` | `src/firmware-stabilization/` | Stabilization firmware |
| `p8` | P7 stabilization modules + `src/data-communication/` | Data-communication firmware |

Build explicitly from the repository root:

```powershell
pio run -e p6
pio run -e p7
pio run -e p8
```

The release firmware has its own PlatformIO configuration. Build it from the release workspace:

```powershell
cd release/src/1.0.0
pio run -e p8
```

Do not upload changed firmware without explicit authorization. Do not run persistent fingerprint operations during routine validation.

## Host Test Client

From the repository root:

```powershell
py -m http.server 8000
```

Open `http://localhost:8000/tests/host-client/` in a Web Serial-capable browser. Close PlatformIO Serial Monitor first if it holds the same COM port.

## Fingerprint data safety

Never share raw template bytes or Base64. Preserve existing fingerprint records during routine validation. Do not run sensor erase/recovery utilities unless explicitly authorized for a specific sensor.

## Development boundaries

- Enrollment Device works over local USB without backend registration.
- The dashboard sends exported template data to the local Node.js API; it does not connect directly to MySQL/MariaDB.
- MySQL/MariaDB from XAMPP is the local development database (`atomic_enrollment`).
- Supabase production integration and Fleet Device distribution are later work, outside the current 1.0.0 baseline.

## Release applications

The maintained React dashboard and Node.js API are located under [release/src/1.0.0/apps](release/src/1.0.0/apps/). Their package manifests, lockfiles and build instructions are maintained together in that release workspace.
