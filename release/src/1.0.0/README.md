# Firmware Source Snapshot — 1.0.0

This directory is the versioned software snapshot used for A.T.O.M. Enrolment Device 1.0.0 tuning. It contains the ESP32-C3 firmware, React dashboard, and Node.js API.

## Guided enrollment recovery and cancellation

The 1.0.0 guided enrollment frontend queries `GET_TEMPORARY_STATE` after connecting. If firmware reports a pending temporary template restored from NVS, the dashboard restores the temporary slot and reopens the enrollment metadata/recovery controls instead of attempting a second `ENROLL_PREPARE`.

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

The requested guided workflow has an initial implementation in the versioned source. Hardware and end-to-end verification are still pending:

1. Start Enrollment: prepare a temporary enrollment session; R503 LED breathing blue; OLED centered `ENROLLMENT STARTED` with a 32×32 star placeholder.
2. Enable metadata entry after Start Enrollment; enable Fingerprint Capture only when operator name and SIM validity are present.
3. First capture: dashboard prompt `Place your right thumb on the sensor.`; OLED `PLACE YOUR RIGHT THUMB` with a 32×32 fingerprint placeholder; touch feedback purple.
4. Lift transition: dashboard `Lift your right thumb from the sensor.`; OLED `Remove your right thumb.` with fingerprint placeholder.
5. Second capture: dashboard `Place your right thumb again on the sensor.`; OLED `PLACE SAME FINGER` with fingerprint placeholder; touch feedback purple.
6. Persist the matched template to SQL, then delete only the enrollment's temporary R503 slot and verify that it is empty.
7. Show `Enrollment success.` / OLED `ENROLLMENT SUCCESS` with a 32×32 success placeholder and hold the blue success blink only after database persistence and sensor deletion are both confirmed.

Icon placeholders are reserved 32×32 pixel regions; currently rendered as outlined rectangles for later replacement with user artwork.

Current implementation details:

- The React flow prepares a temporary slot, waits for finger-present / finger-removed sensor status, captures the same finger twice, commits the matched model to a temporary sensor slot, exports and verifies it, saves it to SQL, then requests guarded deletion.
- Temporary allocation begins at slot 3; slots 1 and 2 are excluded from allocation and the delete command refuses slots 1 and 2.
- `ENROLL_DELETE_TEMPORARY` requires the active prepared slot and a committed temporary model; firmware verifies the index table is empty after `deleteModel()`.
- USB detach/session reconnect preserves the prepared slot state in RAM to allow a cleanup retry while the ESP32 remains powered.
- The ESP32 stores only the temporary slot number in NVS before writing the temporary sensor model. The biometric template itself is not copied into ESP32 NVS. On reboot, firmware restores the pending slot marker so a database-confirmed cleanup can be retried.
- The dashboard retains the database-confirmed cleanup marker during a USB disconnect while the page remains open. A full browser-page reload recovery UI for a pending marker is not yet implemented.
- A real build, OLED visual inspection, LED timing verification, and full hardware/database regression are still required.

## Tuning policy

Make firmware tuning and fixes inside this versioned source snapshot first. Keep the root development source unchanged unless a deliberate synchronization is requested. After review and verification, build the selected PlatformIO environment and place the actual resulting `.bin` artifact in `release/build/1.0.0/`.

Do not change `default_envs`, sensor persistence behavior, or tested P8 communication behavior without an explicit requirement and regression verification.
