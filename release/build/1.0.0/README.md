# Firmware Build — 1.0.0

## Status

- Release directory: `1.0.0`
- Firmware identity in the current source: `1.0.0-dev`
- Build artifact: **not generated yet**
- Binary file: `firmware.bin` (to be added only after an actual, verified build)
- Source snapshot: `../../src/1.0.0/`

This directory is reserved for distributable firmware binaries and the release history for this version. No placeholder or fabricated `.bin` file is included.

## Update and bug-fix log

| 2026-12-15 | Tuning workspace | Copied the React dashboard and Node.js API into `release/src/1.0.0/apps/` so the versioned workspace contains the complete software stack. | GitHub tree snapshot committed |
| 2026-12-15 | Guided enrollment workflow | Added React start/metadata/capture/save flow, firmware OLED prompt states, blue breathing and purple touch feedback, temporary slot allocation from slot 3, and guarded post-database sensor deletion with empty-slot verification. | Source changes committed; build, hardware and database regression pending |
| 2026-12-15 | Recovery safety | Persist only the temporary slot marker in ESP32 NVS before sensor storage; restore the marker after reboot; preserve slot state across USB reconnect; block cancel while cleanup is pending; preserve database-confirmed cleanup retry in dashboard state while app remains open. | Source changes committed; build and power-cycle hardware test pending |

| Date | Type | Description | Verification |
| --- | --- | --- | --- |
| 2026-12-15 | Initial release workspace | Created versioned build directory. No firmware changes or build performed as part of this setup. | Documentation only |

| 2026-12-15 | Recovery and cancellation fix | Added `GET_TEMPORARY_STATE` so the dashboard restores an NVS-backed temporary slot after USB reconnect/reload; added Cancel Enrollment to clear uncommitted preparation or delete and verify only the authorized temporary slot. Slots 1 and 2 remain protected; any previously committed database row is retained. | Source committed; PlatformIO, React, hardware and database regression pending |

## Build record

No firmware binary has been built from this tuning snapshot yet. Fill this section after building the release candidate:

- Build date:
- PlatformIO environment:
- Platform / board:
- Source revision:
- Build result:
- Artifact filename:
- SHA-256:
- Hardware verification:

## Change log

Add each accepted tuning, improvement, and bug fix here. Keep entries specific and link them to the source revision and test evidence where possible.

| 2026-12-15 | Build verification pipeline | Added `.github/workflows/release-1.0.0-build.yml` to build PlatformIO environment `p8`, run the React production build, run API typecheck/build, and publish the firmware binary as a GitHub Actions artifact. | Workflow committed; GitHub currently reports zero workflow runs for the commit, so no build result or binary is available yet |
