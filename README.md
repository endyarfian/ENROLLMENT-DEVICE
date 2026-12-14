# Enrolment Device 1.0

USB-connected biometric enrollment terminal for the A.T.O.M. fleet platform.

The device uses an ESP32-C3 SuperMini, an OLED status display, and a GROW R503 fingerprint sensor. A computer connects over native USB CDC; the browser-based Host Test Client uses Web Serial and the device's JSON Lines protocol.

## Current project status

- **P6:** validated protocol baseline in `src/protocol/`.
- **P7:** stabilization source in `src/firmware-stabilization/`; entry point is `p7_main.cpp`; USB session correction awaits rebuild and hardware verification.
- **Firmware identity:** `1.0.0-dev`; device ID remains `null` pending an approved provisioning workflow.
- **Production release:** not declared. P7.5 identity decisions remain open; P7.6 must be rerun after source correction and P7.7 hardware regression remains.
- **PlatformIO default:** `p6`. A bare `pio run` selects the P6 baseline.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant (PlatformIO target: `esp32-c3-devkitm-1`; verify exact clone/revision).
- 0.96-inch 128×64 I²C OLED (SSD1306 assumed; address configured as `0x3C`).
- GROW R503 fingerprint sensor, standard 3.3 V variant, WAKEUP enabled.
- USB-C native USB CDC connection to a computer.

See [hardware baseline](docs/hardware-baseline.md).

## Repository layout

```text
include/                         Shared hardware configuration
src/protocol/                    P6 baseline firmware
src/firmware-stabilization/      P7 stabilization firmware (entry: p7_main.cpp)
src/tests/P0-P5/                 Historical stage-specific test firmware
src/emoji/                       Bitmap assets
tests/P0-P5/                     Historical test plans
tests/P6-protocol/               P6 protocol tests
tests/P7-Firmware-Stabilization/ P7 audit and verification records
tests/host-client/               Browser Web Serial Host Test Client
docs/                            Hardware, development, status, test history
platformio.ini                   P0–P7 PlatformIO environments
```

Do not move or remove historical test firmware or emoji assets without checking their references and build filters first.

## PlatformIO environments

| Environment | Source selection | Purpose |
|---|---|---|
| `p0`–`p5` | Matching `src/tests/Px/` folder | Historical test firmware |
| `p6` | `src/protocol/` | Validated protocol baseline |
| `p7` | `src/firmware-stabilization/` | Stabilization and release preparation |

Build explicitly:

```powershell
pio run -e p6
pio run -e p7
```

The ESP32 platform and library versions are pinned in `platformio.ini` to the versions resolved by the recent supplied P6/P7 build logs. Re-run both builds after pulling configuration changes.

Do not upload changed firmware without explicit authorization. Do not run persistent fingerprint operations during routine validation.

## Host Test Client

From the repository root:

```powershell
py -m http.server 8000
```

Open `http://localhost:8000/tests/host-client/` in a Web Serial-capable browser. Close PlatformIO Serial Monitor first if it is holding the same COM port.

The safe client supports handshake, read-only inspection, events, and a non-committing enrollment prepare/capture/cancel flow. Do not send `ENROLL_COMMIT` during routine integration tests.

## Fingerprint data safety

The latest recorded read-only state after P6.5 was count **2**, slot 1 occupied, slot 2 occupied, and slot 3 empty. Preserve slots 1 and 2. Never use template deletion or database-clear commands during routine validation.

## Not yet a production release

P7 stabilization is not complete. Device ID provisioning and release version policy remain undecided. Release build verification and hardware regression must be completed and recorded before production release approval.
