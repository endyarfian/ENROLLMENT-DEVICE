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


## 2026-12-15 — Idle animation and power-management tuning

| Date | Type | Description | Verification |
| --- | --- | --- | --- |
| 2026-12-15 | Guided enrollment refinement | After the second capture, dashboard and OLED request finger removal; commit/export wait until the finger is lifted. | React production build passed in CI run #11; hardware regression pending |
| 2026-12-15 | Idle UI and emoji | Added A.T.O.M. idle status, 10 FPS PROGMEM emoji animations, touch reactions, 30-second idle animation start, and 2-minute OLED/R503 LED sleep with USB/GPIO6 wake. | PlatformIO P8 build and artifact upload passed in CI run #11 for commit `0c014ede`; hardware verification pending |
| 2026-12-15 | Success screen hold | Success state returns to idle after 5 seconds; Start Enrollment is blocked during the same cooldown. | Latest commit `c58ca7b544520bf7d1acf49e07dbf2d75ab9976a`; CI run #12 in progress at last check |

### CI artifact

- Workflow run #11: https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49496843904
- Artifact: `ATOMIC-ENROLLMENT-DEVICE-1.0.0` (287,902 bytes; expires 2027-01-14).
- The artifact is from commit `0c014ede3303d77227602ed71181aade58cb00d0`, not the later success-cooldown commit. It is available for reference, but the exact latest-source artifact should come from CI run #12.
- No firmware binary has been copied into this directory or uploaded to hardware.


### Latest source CI result — PASS

- Source commit: `c58ca7b544520bf7d1acf49e07dbf2d75ab9976a`
- Workflow run #12: https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49497346205
- Result: **SUCCESS** — ESP32-C3 P8 PlatformIO build, firmware artifact staging/upload, React production build, and API typecheck/build all passed.
- Artifact: `ATOMIC-ENROLLMENT-DEVICE-1.0.0`
- Size: 287,919 bytes
- Artifact ID: `16857044471`
- Expiration: 2027-01-14
- The binary is available as a GitHub Actions artifact; it has not been copied into this directory and has not been uploaded to physical hardware.
- Hardware animation, touch reaction, GPIO6 wake, sleep/wake, and enrollment regression remain to be verified by the user.


### 2026-12-15 — USB handshake, touch-duration and idle emoji refinement

| Date | Type | Description | Verification |
| --- | --- | --- | --- |
| 2026-12-15 | USB connection state | OLED stays at waiting for USB until HELLO handshake succeeds; USB connected reflects the active protocol session. | Source committed; CI and hardware verification pending |
| 2026-12-15 | Touch duration | Short tap <500 ms triggers affection; 500–999 ms is neutral; hold ≥1,000 ms returns to idle status. Five short taps/10 s trigger angry/furious/irritated for 3.5 s. | Source committed; hardware verification pending |
| 2026-12-15 | Idle emoji sequence | Happy is the first animation after 30 s idle, followed by random evil, giggle, laughing, scared, sick, sleepy, smile, sneeze, squint and weeping at 10 FPS. Added runtime PROGMEM headers. | Source committed; PlatformIO CI pending |

No firmware has been uploaded to the ESP32-C3. No persistent R503 template operation was performed. Root default environment remains p6.


## 2026-12-15 — Idle emoji and fingerprint mismatch tuning
- Removed touch-driven emoji reactions. All 16 runtime emoji assets are selected randomly during idle; one touch immediately restores the idle status screen. Sleep/wake behavior is retained.
- Added dedicated FINGERPRINTS_DO_NOT_MATCH handling: “FINGER NOT MATCH” for 2 seconds, “ENROLLMENT FAILED” for 1 second, and R503 red flashing for 3 seconds.
- On this pre-store mismatch, firmware resets volatile capture/preparation state; dashboard clears operator metadata and requires a fresh enrollment start. No sensor template deletion is attempted because createModel() failed before a temporary model was written.
- Build and hardware verification are pending.


## 2026-12-15 — Dashboard auto-cancel correction
- Fixed the mismatch recovery path. The serial protocol client throws on every non-`ok` response, so the previous inline status-check for `FINGERPRINTS_DO_NOT_MATCH` could never execute. The guided-capture catch now recognizes the thrown error code, waits for the firmware failure indication to finish, refreshes device state, and clears dashboard enrollment/preparation/metadata state.
- Expected UI after mismatch: `SESSION READY` clears; Start Enrollment is enabled; Fingerprint Capture is disabled until a fresh Start Enrollment and metadata entry.
- No sensor delete/cancel command is issued for this pre-storage mismatch. Slots 1 and 2 remain protected; no hardware operation or firmware upload was performed.
- Verification: source change only; CI and hardware regression pending.


## 2026-12-15 — Two-finger enrollment implementation

| Area | Change | Verification |
| --- | --- | --- |
| Firmware | OLED guided prompts now identify RIGHT_THUMB or LEFT_THUMB; dashboard passes the selected finger position with prompt states. | Source committed; PlatformIO P8 build pending |
| Dashboard | Capture flow records right thumb first, then asks for a second enrollment start for left thumb. The same operator metadata/ID is reused. Fingerprint mismatch resets only the active finger stage. | Source committed; React typecheck/build pending |
| API | First POST creates an incomplete operator with RIGHT_THUMB; second POST attaches LEFT_THUMB to the same operator. API enforces order, rejects duplicate positions and metadata changes, and exposes per-position read-back. | Source committed; API typecheck/build and database integration pending |
| Database | Added finger_position, unique operator/position constraint, enrollment_status and a one-time migration for existing P8 databases. | SQL source committed; migration not yet executed against user's XAMPP database |
| Test plan | Added P8.7 two-finger enrollment and negative-test procedure. | Test procedure committed; physical/database test pending |

Design decision: both thumbs have equal authentication authority. RIGHT_THUMB is only the enrollment order. Final dashboard success is shown only after both templates are stored and the second temporary R503 slot is verified empty.

No firmware has been uploaded to hardware. No persistent fingerprint sensor operation was performed by this source change. Slots 1 and 2 remain protected by the existing firmware cleanup guard. Do not mark P8.7 PASS until CI, SQL migration, and physical R503 regression are complete.

| 2026-12-15 | Two-Finger Batch Enrollment | Changed the guided flow to one Start, sequential right/left capture, one batch API save/SQL transaction, and post-commit cleanup of both temporary R503 slots. Firmware tracks two NVS temporary-slot markers; batch retries use a stable request UUID. | Source committed; fresh CI, XAMPP transaction test and physical R503 regression pending |

| 2026-12-15 | P8.8 CI component verification | PlatformIO ESP32-C3 P8 build passed for the two-slot firmware source in run [49521754692](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49521754692). React production build and API typecheck/build passed for the current dashboard/API source in run [49522572082](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49522572082). | Automated component builds PASS; XAMPP batch transaction and physical R503 regression pending |

### P8.8 full CI verification — PASS
- Source commit tested: `6771c0d9d4df0494e62ebb381d1d27c40773dc99`.
- Workflow run [49522572082](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49522572082) completed successfully.
- All jobs passed: ESP32-C3 P8 PlatformIO build, React dashboard production build, and Node.js API typecheck + production build.
- The workflow artifact is available in GitHub Actions. No binary was copied into this directory or uploaded to the physical ESP32-C3.
- XAMPP batch transaction, R503 two-slot enrollment, cleanup recovery and negative hardware/database tests remain pending user verification.
