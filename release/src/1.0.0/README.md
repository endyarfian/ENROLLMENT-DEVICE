# Firmware Source Snapshot — 1.0.0

This directory is the versioned software snapshot used for A.T.O.M. Enrolment Device 1.0.0 tuning. It contains the ESP32-C3 firmware, React dashboard, and Node.js API.

## Two-Finger Batch Enrollment

The current 1.0.0 workflow is **one Start Enrollment → capture RIGHT_THUMB → capture LEFT_THUMB → one Save Enrollment**. Both verified template exports are held temporarily in browser memory; no database write occurs after the right-thumb capture alone.

Firmware allocates and tracks two distinct temporary R503 slots (starting at slot 3) and persists up to two temporary slot markers in ESP32 NVS for recovery. After both captures and integrity checks pass, the dashboard calls `POST /api/v1/enrollments/batch` once. The API validates both templates and stores one operator plus both finger records and one batch audit event in a single SQL transaction. `enrollment_status` becomes `complete` only when that transaction commits.

After database confirmation, the dashboard deletes both temporary R503 slots and verifies each empty. Final success is withheld until both cleanups pass. A cleanup retry never repeats the database POST. The batch request UUID is stable across retries and can return the already committed result if the API response was lost.

`Cancel Enrollment` clears the active preparation and deletes all committed temporary batch slots, verifying each empty. Cancellation before Save creates no database record. Slots 1 and 2 remain protected. The original single-template API endpoint remains for P8.7 compatibility; the current dashboard uses the batch endpoint.

Recovery uses `GET_TEMPORARY_STATE` to retrieve the NVS-backed list of temporary slots after reconnect/reboot. The dashboard can re-export the stored right/left templates and continue the batch workflow without prematurely saving one finger.

## Included project files

- `platformio.ini` — PlatformIO environments, pinned platform and library dependencies, and source filters.
- `.gitignore` — project ignore rules.
- `include/` — shared firmware headers.
- `src/` — complete firmware source tree, including P6, P7, and P8 implementation sources.
- `apps/enrollment-web/` — React + Vite + TypeScript dashboard snapshot.
- `apps/enrollment-api/` — Node.js + TypeScript API and SQL schema snapshot.

The snapshot preserves the existing PlatformIO configuration, including `default_envs = p6`. Dependencies remain pinned in `platformio.ini`; generated dependency caches and build output are not copied. Dashboard and API dependencies remain described by their respective `package.json` files; `node_modules`, `.env`, and generated `dist` directories are not copied.

## Baseline

- Repository: `endyarfian/ENROLLMENT-DEVICE`
- Branch: `main`
- Source revision: `96a22af7d817ffbbc64d9faa30dff559e01f2e34`
- Firmware identity in source: `1.0.0-dev`
- Version directory: `1.0.0`

## Enrollment tuning target

The guided batch workflow for every new operator:

1. Start Enrollment once and enter operator metadata once.
2. Capture RIGHT_THUMB twice (place, lift, place same finger, remove); wait for finger removal before commit.
3. Export and verify RIGHT_THUMB into a temporary R503 slot; do not write to the database.
4. Prepare a second free temporary R503 slot and capture LEFT_THUMB twice with the same place/lift/place/remove sequence.
5. Export and verify LEFT_THUMB; retain both verified exports temporarily in browser memory.
6. Enable one Save Enrollment action only after both templates are ready.
7. Send both templates in one batch request. API creates one operator, both finger rows and the batch audit event in one SQL transaction.
8. After SQL commit, delete both temporary R503 slots and verify each empty. Show final success only after both cleanups pass.

Both fingerprints have equal authentication authority. RIGHT_THUMB is only the required registration order; it is not a preferred or higher-privilege credential.

Database rules:
- `biometric_templates` stores one record per `operator_id + finger_position`.
- Allowed positions are `RIGHT_THUMB` and `LEFT_THUMB`.
- The batch API requires exactly RIGHT_THUMB followed by LEFT_THUMB, rejects duplicate/invalid source slots, and stores both records atomically. The legacy single-template API continues to enforce right-first order.
- `enrollment_operators.enrollment_status` becomes `complete` only when the batch transaction commits both templates.
- Existing one-template records migrate as RIGHT_THUMB and remain incomplete until a left thumb is added.
- Read-back selects each finger explicitly with the `finger_position` query parameter.

The firmware sends the selected finger position with OLED prompt-state commands. The existing 32x32 artwork region remains a rectangle placeholder until the user's bitmap assets are ready.

## Tuning policy

Make firmware tuning and fixes inside this versioned source snapshot first. Keep the root development source unchanged unless a deliberate synchronization is requested. After review and verification, build the selected PlatformIO environment and place the actual resulting `.bin` artifact in `release/build/1.0.0/`.

Do not change `default_envs`, sensor persistence behavior, or tested P8 communication behavior without an explicit requirement and regression verification.


## Idle interaction and power-management tuning

- After the second capture, both dashboard and OLED request finger removal; matching/commit/export wait until the R503 reports no finger.
- After database persistence and verified temporary-slot deletion, the success screen is shown for 5 seconds and then returns to the idle status screen.
- Idle OLED status: `A.T.O.M`, `ENROLLMENT DEVICE`, `USB connected` or `waiting for USB`, and `sensor : ready` (or `sensor : error`).
- After 30 seconds without dashboard commands or touch activity, the OLED plays happy once, then randomly cycles the existing `src/emoji` animations at 10 FPS.
- Idle touch triggers random love/adore/happy animations. Five or more touch edges within 10 seconds trigger angry/furious/irritated animations for a short reaction window.
- After 2 minutes without dashboard commands or touches, while no finger is held on the sensor, the OLED and R503 aura LED turn off. A dashboard command or a new touch wakes the device; a touch wake restores the idle status screen.
- Emoji bitmaps are stored in flash (PROGMEM). No biometric data is stored in the emoji or UI subsystem.

This is source-level tuning only. Run PlatformIO `p8`, React production build, and hardware regression before treating the tuning pass as verified. Do not overwrite or delete fingerprint slots 1 or 2.
