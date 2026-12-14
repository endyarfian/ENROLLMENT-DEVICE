# Development Workflow

## Local workspace

Windows PowerShell workspace:

```powershell
cd "D:\DIY PROJECT\A.T.O.M\Enrolment Device\enrolment-device-1.0.0"
```

Repository branch: `main`.

## Toolchain

- VS Code
- PlatformIO
- ESP32 Arduino framework
- ESP32-C3 SuperMini target (`esp32-c3-devkitm-1`)
- USB CDC monitor: 115200 baud
- Upload speed: 460800 baud

## Build environments

`platformio.ini` defines environments `p0` through `p6`.

| Environment | Source filter | Role |
|---|---|---|
| p0–p5 | `src/tests/Px/` | Historical stage-specific test firmware |
| p6 | `src/protocol/` | Active protocol firmware |

Use explicit environment selection:

```powershell
pio run -e p6
```

Upload only when specifically required:

```powershell
pio run -e p6 -t upload
```

Important: `default_envs` is currently `p0`. A bare `pio run` therefore does not select P6. The default environment should only be changed in a separate, reviewed cleanup step after confirming the build configuration.

## Host Test Client

Start a local static server from the repository root:

```powershell
py -m http.server 8000
```

Open `http://localhost:8000/tests/host-client/` in a Web Serial-capable browser. Close PlatformIO Serial Monitor before opening the same COM port in the browser.

If the client was updated on GitHub, update the local checkout before refreshing the browser:

```powershell
git pull origin main
```

## Safe test workflow

- Follow the matching test procedure under `tests/`.
- Run commands sequentially unless the test explicitly requires otherwise.
- Preserve the full TX/RX/event log for each test.
- Distinguish protocol responses from boot-ROM text; boot-ROM text is not JSON.
- Do not claim build/upload success without the corresponding PlatformIO output.
- Do not claim hardware success without the supplied hardware result/log.

## Fingerprint data safety

- Existing templates are persistent biometric data.
- Read-only commands such as `GET_TEMPLATE_COUNT`, `GET_TEMPLATE_INFO`, and `GET_NEXT_AVAILABLE_SLOT` are preferred for validation.
- `ENROLL_CAPTURE_FIRST` and `ENROLL_CAPTURE_SECOND` populate temporary sensor buffers.
- `ENROLL_COMMIT` is a persistent write. Do not issue it without explicit user authorization and a separately verified target slot.
- Never use database-clear or template-delete commands during routine testing.
- The P2 historical test environment performs a persistent write and must not be run as a casual smoke test.

## Change discipline

1. Inspect current source and configuration before editing.
2. Fetch the latest file/blob SHA before updating an existing GitHub file.
3. Keep documentation/configuration changes separate from firmware behavior changes.
4. Use focused commits with descriptive messages.
5. After source/build-filter changes, build every affected environment before declaring the cleanup complete.

## Source-layout audit note

The repository also contains a root-level `src/main.cpp`. The current PlatformIO source filters for `p0`–`p6` select only their explicit subdirectories, so this root-level file is not selected by any current environment. It is retained for now as legacy diagnostic source; do not delete or relocate it until its history and intended archival role have been reviewed.
