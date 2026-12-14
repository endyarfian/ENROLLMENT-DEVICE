# Enrolment Device 1.0

USB-connected biometric enrollment terminal for the A.T.O.M. fleet platform.

The device uses an ESP32-C3 SuperMini, an OLED status display, and a GROW R503 fingerprint sensor. A computer connects over native USB CDC; the browser-based Host Test Client uses Web Serial and the device's JSON Lines protocol.

## Current project status

- **Active firmware:** P6 protocol firmware in `src/protocol/`.
- **Latest reported firmware identity:** `1.0.0-dev`.
- **Latest completed validation:** P6.1 through P6.5, based on the hardware logs recorded in [project status](docs/project-status.md) and [test history](docs/test-history.md).
- **Production release:** Not yet declared. P7 stabilization, source audit, release build, and regression checks remain pending.
- **Production enrollment write:** Supported by the firmware command set, but intentionally excluded from the Host Test Client's safe integration workflow.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant (PlatformIO target: `esp32-c3-devkitm-1`; verify exact clone/revision).
- 0.96-inch 128×64 I²C OLED (SSD1306 assumed; address configured as `0x3C`).
- GROW R503 fingerprint sensor, standard 3.3 V variant, WAKEUP enabled.
- USB-C native USB CDC connection to a computer.
- VS Code + PlatformIO, Arduino framework.

See [hardware baseline](docs/hardware-baseline.md) for pinout and electrical cautions.

## Repository layout

```text
include/                 Shared hardware configuration
src/protocol/            Active P6 protocol firmware
src/tests/P0-P5/         Historical, stage-specific test firmware
src/emoji/               Bitmap assets in header files; retained for future UI work
tests/P0-P5/             P0-P5 test plans
tests/P6-protocol/          P6 protocol test vectors and procedures
tests/host-client/       Browser Web Serial Host Test Client
docs/                   Hardware, development, status, and test documentation
memory.md               Extended project handoff notes
platformio.ini           PlatformIO environments p0 through p6
```

Do not move or remove historical test firmware or emoji assets without checking their references and build filters first.

## PlatformIO environments

The repository currently defines:

| Environment | Source selection | Purpose |
|---|---|---|
| `p0`–`p5` | Matching `src/tests/Px/` folder | Historical hardware/test stages |
| `p6` | `src/protocol/` | Active JSON Lines protocol firmware |

Build the active P6 firmware:

```powershell
pio run -e p6
```

Upload P6 only when explicitly intended and after confirming the connected board/port:

```powershell
pio run -e p6 -t upload
```

Build an individual historical test environment with `pio run -e p0` through `pio run -e p5`. P2 performs a persistent fingerprint-template write; do not run its enrollment procedure casually. See [development workflow](docs/development.md).

**Current configuration note:** `platformio.ini` still defaults to `p0`. This is intentionally documented as a cleanup item; do not assume a bare `pio run` builds the active P6 firmware. Use the explicit `-e p6` command until the default is changed and verified.

## Host Test Client

The browser client is located at `tests/host-client/`.

From the repository root in PowerShell:

```powershell
py -m http.server 8000
```

Open:

```text
http://localhost:8000/tests/host-client/
```

Select the ESP32-C3 serial port and connect at 115200 baud. Close PlatformIO Serial Monitor first if it is holding the same COM port.

The client supports protocol handshake, read-only status/template inspection, event observation, and a non-committing enrollment preparation/capture/cancel flow. It must not send `ENROLL_COMMIT` during routine integration testing. Do not add commit/delete/database-clear controls to the safe test client without a separately reviewed requirement and explicit authorization.

## Safety rules

- Preserve existing fingerprint templates. The latest recorded state after P6.5 was count **2**, slot 1 occupied, slot 2 occupied, and slot 3 empty.
- Never use `ENROLL_COMMIT`, template deletion, or database-clear commands during read-only validation.
- `ENROLL_CAPTURE_FIRST` and `ENROLL_CAPTURE_SECOND` use volatile sensor buffers; they are not a substitute for a verified commit flow.
- Do not infer an empty slot from an unsupported sensor error. Use the implemented slot-status/allocation read commands and verify the result.
- Keep the Enrolment Device ESP32-C3 pin mapping separate from the Fleet Device ESP32-S3 schematic.

## Not yet a production release

The current P6 validation demonstrates the tested protocol and host integration paths; it does not by itself constitute a production release. Random idle character animation, love/angry animation behavior, authenticated server transfer, encrypted template packages, final production identity/configuration, and release hardening remain future work. See [project status](docs/project-status.md).
