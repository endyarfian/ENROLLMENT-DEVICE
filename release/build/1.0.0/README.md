# Firmware Build Record — A.T.O.M. Enrollment Device 1.0.0

## Current status

- Release directory: `1.0.0`.
- Firmware release build environment: `1.0.0` (P8.8 source).
- Source workspace: [`release/src/1.0.0/`](../../src/1.0.0/).
- Accepted functional baseline: P8.8 two-finger batch enrollment, user-confirmed stable.
- P8.8 source baseline commit: `12d3e79001752ec29952e669d51f4fe8d73e06b8`.
- Latest previously recorded CI: [run #64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344), SUCCESS for its then-configured P8 build. A fresh CI run using the named `1.0.0` environment is required before marking this release build verified.
- Firmware binary is available as a GitHub Actions artifact; it has not been copied into this directory and has not been uploaded to physical hardware.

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

The workflow artifact is named `ATOMIC-ENROLLMENT-DEVICE-1.0.0` and is retained by GitHub Actions according to the workflow's 30-day retention policy. Retrieve it from the run's Artifacts section if needed.

## Build locally

From repository root:

```powershell
cd release/src/1.0.0
pio run -e 1_0_0
```

The build output is generated under `release/src/1.0.0/.pio/build/1_0_0/`. Copy a binary into this directory only after verifying the exact source revision and successful build output. Record its SHA-256 and the source commit.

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
