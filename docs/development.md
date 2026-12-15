# Development Workflow

## Repository and working directory

Canonical repository: [endyarfian/ENROLLMENT-DEVICE](https://github.com/endyarfian/ENROLLMENT-DEVICE)

- Work directly on `main`; do not create branches unless explicitly requested.
- Windows workspace: `D:\DIY PROJECT\A.T.O.M\Enrolment Device\ENROLLMENT-DEVICE`.
- The maintained 1.0.0 workspace is `release/src/1.0.0/`.
- Root `platformio.ini` and root development sources remain the P0–P8 reference. Root default environment is `p6`.
- The obsolete root `apps/` directory was removed. Do not recreate it; the maintained dashboard/API are under `release/src/1.0.0/apps/`.

## Toolchain and hardware

- VS Code + PlatformIO.
- ESP32-C3 SuperMini, target `esp32-c3-devkitm-1`.
- Arduino framework, PlatformIO platform `espressif32@9.0.0`.
- USB CDC monitor: 115200 baud; upload speed: 460800 baud.
- OLED: SSD1306 128×64 I²C, address 0x3C.
- R503 UART: 57600 baud; WAKEUP active LOW on GPIO6.
- Pinned libraries and USB CDC build flags are recorded in each PlatformIO configuration. Do not change them casually.

## Build environments

| Environment | Source filter | Purpose |
|---|---|---|
| p0–p5 | `src/tests/Px/` | Historical tests |
| p6 | `src/protocol/` | Protocol baseline |
| p7 | `src/firmware-stabilization/` | Stabilization |
| p8 | P7 support modules + `src/data-communication/` | P8 development/regression alias |

The root default is `default_envs = p6`. Build explicitly from the repository root:

```powershell
pio run -e p6
pio run -e p7
pio run -e p8
```

For the versioned release source, use the named release environment from its directory:

```powershell
cd release/src/1.0.0
pio run -e 1_0_0
```

The release `1_0_0` environment uses the same P8.8 source filter and dependencies as `p8`. The `p8` environment remains available as a development/regression alias. Root `default_envs = p6` is unchanged.

Do not upload merely because a build succeeds. Firmware upload always requires fresh, explicit user authorization.

## Applications

The maintained application source is inside the release workspace:

- Dashboard: `release/src/1.0.0/apps/enrollment-web/`
- API: `release/src/1.0.0/apps/enrollment-api/`

Run each application from its own directory using its package scripts. The API uses local XAMPP MySQL/MariaDB (`atomic_enrollment`). Keep the unauthenticated development API bound to loopback; do not expose it to LAN/public networks.

GitHub Actions workflow `.github/workflows/release-1.0.0-build.yml` verifies:
1. PlatformIO ESP32-C3 environment `p8`.
2. React TypeScript check and production build.
3. Node API typecheck and production build.

Latest completed workflow: [#64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344), successful for the release workspace documentation refresh and all three build jobs. P8.8 code baseline commit `12d3e79001752ec29952e669d51f4fe8d73e06b8` was also verified by run #63.

## Host Test Client

From repository root:

```powershell
py -m http.server 8000
```

Open `http://localhost:8000/tests/host-client/` in a Web Serial-capable browser. Close PlatformIO Serial Monitor before connecting the browser to the same COM port.

## Safe test workflow

- Follow the exact test procedure under `tests/`.
- Run commands sequentially unless a procedure explicitly requires otherwise.
- Preserve TX/RX/event logs, but redact all template bytes and Base64.
- Distinguish a successful isolated protocol diagnostic from a successful full firmware integration test.
- A build pass is not a hardware pass; do not claim physical behavior without user-supplied test evidence.
- P8.8 is the user-confirmed stable two-finger batch workflow. Treat it as the regression baseline; unrelated behavior changes require explicit scope and regression checks.

## Fingerprint data safety

- Slots 1 and 2 are protected in routine tests. Temporary allocations begin at slot 3.
- Prefer read-only operations such as template count, slot info and next available slot.
- `ENROLL_COMMIT`, template deletion and database writes are persistent operations. Do not initiate sensor-persistent operations without explicit user authorization.
- Never run the R503 erase/recovery firmware as part of ordinary validation. The historical recovery utility calls `emptyDatabase()` on boot.
- Never expose raw templates, Base64 or SQL `template_data` in output.

## Local repository cleanup

After `git pull --ff-only origin main`, check the workspace:

```powershell
git status --short --untracked-files=all
Test-Path .\apps
Test-Path .\release\src\1.0.0\apps
```

Expected: root `apps` is absent; release `apps` remains present. Do not use `git clean -fd` blindly. Inspect untracked files first; old root app lockfiles and the temporary `src/recovery/` erase utility are local leftovers, not maintained source. Do not delete release application files.

## Change discipline

1. Inspect the current GitHub file and source before editing.
2. Keep versioned 1.0.0 tuning inside `release/src/1.0.0/`.
3. Preserve root `default_envs = p6`.
4. Fetch the current file SHA before updating a GitHub file.
5. Keep documentation-only changes separate from firmware behavior changes.
6. Run the relevant build/CI checks and report their exact commit/run.
7. Do not claim firmware upload or hardware validation unless it actually occurred.

