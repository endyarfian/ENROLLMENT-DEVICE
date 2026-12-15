# Firmware Build Record — A.T.O.M. Enrollment Device 1.0.0

## Current status

- Release directory: `1.0.0`.
- Product/release version: `1.0.0`.
- PlatformIO environment name: `1_0_0` (P8.8 source).
- Source workspace: [`release/src/1.0.0/`](../../src/1.0.0/).
- Accepted functional baseline: P8.8 two-finger batch enrollment, user-confirmed stable.
- P8.8 source baseline commit: `12d3e79001752ec29952e669d51f4fe8d73e06b8`.
- Latest previously recorded CI: [run #64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344), SUCCESS for its then-configured P8 build. A fresh CI run using the named `1.0.0` environment is required before marking this release build verified.
- The CI workflow stages the `.bin`, SHA-256 checksum, and build metadata under `release/build/1.0.0/` on the runner, then publishes them together as a GitHub Actions artifact. CI artifacts are downloadable packages; they are not automatically committed to the Git repository. The local build output is under `release/src/1.0.0/.pio/build/1_0_0/`.

This directory stores release notes/build records and, when intentionally staged, distributable firmware binaries. Never create a placeholder or claim a binary exists locally when it does not.

## Latest previously verified automated build record

| Item | Value |
|---|---|
| Workflow | Release 1.0.0 Build Verification |
| Run | [#63](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49549790721) |
| Source commit | `12d3e79001752ec29952e669d51f4fe8d73e06b8` |
| Trigger | Push to `main` |
| Result | SUCCESS |
| Firmware | ESP32-C3 PlatformIO `p8` build — PASS for the previous configuration; new `1_0_0` release environment verification pending |
| Dashboard | React TypeScript/production build — PASS |
| API | Node.js typecheck/production build — PASS |
| Physical upload | Not performed by CI; no upload claim |

The workflow artifact is named `ATOMIC-ENROLLMENT-DEVICE-1.0.0` and contains the firmware `.bin`, `.sha256` checksum, and `BUILD-METADATA.txt`. It is retained by GitHub Actions according to the workflow's 30-day retention policy. Retrieve it from the run's Artifacts section if needed.

## Build locally

From repository root:

```powershell
cd release/src/1.0.0
pio run -e 1_0_0
```

The build output is generated under `release/src/1.0.0/.pio/build/1_0_0/`. To archive it locally in this directory after a successful build:

```powershell
$source = ".\release\src\1.0.0\.pio\build\1_0_0\firmware.bin"
$destination = ".\release\build\1.0.0\ATOMIC-ENROLLMENT-DEVICE-1.0.0.bin"
Copy-Item $source $destination
Get-FileHash $destination -Algorithm SHA256
```

Run these commands from the repository root. Record the source Git commit alongside the checksum. The workflow automatically includes the binary and metadata in its downloadable CI artifact; it does not commit generated binaries to `main`.

## Release change history

| Date | Change | Verification |
|---|---|---|
| 2026-12-15 | Created versioned 1.0.0 source/build workspace | Repository structure committed |
| 2026-12-15 | Added guided enrollment, temporary-slot cleanup and recovery behavior | Source committed; verification recorded in project history |
| 2026-12-15 | Added two-finger RIGHT_THUMB/LEFT_THUMB workflow | P8.7 sequential workflow user-confirmed PASS |
| 2026-12-15 | Replaced sequential save with P8.8 one-request/two-template batch transaction and cleanup | User-confirmed stable/PASS |
| 2026-12-15 | Added mismatch cancellation, idempotent batch retry and cleanup recovery | Included in accepted P8.8 baseline |
| 2026-12-15 | Removed unused source emoji headers; retained 16 runtime assets | Latest CI run #63 successful |

## Release gates

- CI build success does not mean firmware was uploaded.
- CI build success does not independently prove physical sensor behavior.
- Keep root and release `default_envs = p6` unchanged.
- Do not upload without fresh explicit authorization.
- Preserve R503 slots 1 and 2.
- Never include raw biometric template data or Base64 in this build record.
