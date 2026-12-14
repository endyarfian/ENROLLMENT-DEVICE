# Development Workflow

## Local workspace

Windows PowerShell workspace:

```powershell
cd "D:\DIY PROJECT\A.T.O.M\Enrolment Device\ENROLLMENT-DEVICE"
```

Repository branch: `main`.

## Toolchain

- VS Code + PlatformIO
- ESP32 Arduino framework
- ESP32-C3 SuperMini target: `esp32-c3-devkitm-1`
- USB CDC monitor: 115200 baud
- Upload speed: 460800 baud

Platform and library versions are pinned in `platformio.ini`. Do not update them casually; verify both P6 and P7 builds after any dependency change.

## Build environments

| Environment | Source filter | Role |
|---|---|---|
| p0–p5 | `src/tests/Px/` | Historical test firmware |
| p6 | `src/protocol/` | Validated protocol baseline |
| p7 | `src/firmware-stabilization/` | P7 stabilization firmware |

`default_envs = p6`. Use explicit environment selection:

```powershell
pio run -e p6
pio run -e p7
```

Upload only when specifically authorized:

```powershell
pio run -e p7 -t upload
```

Never upload merely because a build succeeds.

## Host Test Client

Start a local static server from the repository root:

```powershell
py -m http.server 8000
```

Open `http://localhost:8000/tests/host-client/` in a Web Serial-capable browser. Close PlatformIO Serial Monitor before opening the same COM port in the browser.

If the client was updated on GitHub, update the local checkout before refreshing the browser:

```powershell
git pull --ff-only origin main
```

## Safe test workflow

- Follow the matching test procedure under `tests/`.
- Run commands sequentially unless the test explicitly requires otherwise.
- Preserve the full TX/RX/event log for each test.
- Distinguish protocol responses from boot-ROM text; boot-ROM text is not JSON.
- Do not claim build/upload success without the corresponding PlatformIO output.
- Do not claim hardware success without supplied hardware results/logs.

## Fingerprint data safety

- Existing templates are persistent biometric data. Preserve slots 1 and 2.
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
5. After source/build-filter/dependency changes, build every affected environment before declaring the change verified.

## Source-layout note

The root-level `src/main.cpp` is legacy diagnostic source and is excluded by current explicit source filters. It is retained pending a deliberate archival decision. Do not delete or relocate it without reviewing its history and references.
