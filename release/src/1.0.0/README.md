# Firmware Source Snapshot — 1.0.0

This directory is the versioned software snapshot used for A.T.O.M. Enrolment Device 1.0.0 tuning. It contains the ESP32-C3 firmware, React dashboard, and Node.js API.

## Guided enrollment recovery and cancellation

The 1.0.0 guided enrollment frontend queries `GET_TEMPORARY_STATE` after connecting. If firmware reports a pending temporary template restored from NVS, the dashboard restores the temporary slot and reopens the enrollment metadata/recovery controls instead of attempting a second `ENROLL_PREPARE`. The two-finger workflow records RIGHT_THUMB first and LEFT_THUMB second under one operator ID; each template is independently persisted, integrity-verified and cleaned from the temporary R503 slot.

`Cancel Enrollment` clears an uncommitted preparation with `ENROLL_CANCEL`, or deletes only the firmware-authorized temporary slot through `ENROLL_DELETE_TEMPORARY` and requires an empty-slot verification. Slots 1 and 2 remain protected. Cancellation does not delete any database record that may already have been committed; the dashboard warns about this case.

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

The guided workflow now requires two independent fingerprints for every new operator:

1. Start Enrollment and enter operator metadata.
2. Capture RIGHT_THUMB twice (place, lift, place same finger, remove); wait for finger removal before commit.
3. Export and verify the temporary R503 template; save it as `RIGHT_THUMB` under a new operator record.
4. Delete the temporary R503 slot and verify that it is empty. Do not report operator enrollment complete yet.
5. Start the second enrollment stage for LEFT_THUMB. Reuse the same operator ID and locked metadata.
6. Capture LEFT_THUMB twice, export and verify it, then save as `LEFT_THUMB` under the existing operator ID.
7. Delete the temporary R503 slot and verify empty. Only after both templates are stored and the second cleanup is confirmed may the dashboard show final enrollment success.

Both fingerprints have equal authentication authority. RIGHT_THUMB is only the required registration order; it is not a preferred or higher-privilege credential.

Database rules:
- `biometric_templates` stores one record per `operator_id + finger_position`.
- Allowed positions are `RIGHT_THUMB` and `LEFT_THUMB`.
- The API rejects LEFT_THUMB as the first record, duplicate positions, and operator metadata changes between stages.
- `enrollment_operators.enrollment_status` remains `incomplete` after the right thumb and becomes `complete` after both templates are saved.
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
