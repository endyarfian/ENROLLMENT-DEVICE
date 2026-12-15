# A.T.O.M. Enrollment Device — Source Snapshot 1.0.0

This is the versioned software workspace for A.T.O.M. Enrollment Device 1.0.0. It contains the ESP32-C3 firmware, React dashboard and Node.js API.

## Accepted workflow — P8.8 Two-Finger Batch Enrollment

One Start Enrollment → capture RIGHT_THUMB → capture LEFT_THUMB → one Save Enrollment.

- Operator metadata is entered once.
- Each finger is captured twice and matched; finger removal is detected before proceeding.
- Two distinct temporary R503 slots are tracked (allocation starts at slot 3).
- Both template exports are staged and integrity-checked before the dashboard sends one batch request.
- API stores one operator, two finger records and one batch audit event in one SQL transaction.
- After database confirmation, both temporary sensor slots are deleted and independently verified empty.
- Final success appears only after database persistence and both cleanup checks pass.
- A cleanup retry does not repeat the batch database POST.
- A random per-session UUID supports idempotent retry and contains no biometric data.
- Mismatch aborts the entire session; the flow does not preserve one finger as a partial enrollment.
- Slots 1 and 2 remain protected.

Both thumbs have equal authentication authority. RIGHT_THUMB is the required enrollment order, not a primary/backup distinction.

## Included project files

- `platformio.ini` — pinned PlatformIO platform/libraries, environments and source filters.
- `.gitignore` — generated/local file exclusions.
- `include/` — shared firmware configuration.
- `src/` — firmware sources, including P6/P7 support and P8 data communication.
- `src/emoji/runtime_*.h` — the 16 runtime OLED animation assets used by the current firmware.
- `apps/enrollment-web/` — React + Vite + TypeScript dashboard.
- `apps/enrollment-api/` — Node.js + TypeScript API and SQL schema.

Generated dependency caches, `node_modules`, `.env` and `dist/` output are not source-controlled.

## Build

From this directory:

```powershell
pio run -e 1_0_0
```

The root development workspace retains its own P0–P8 environments. Both root and release PlatformIO configurations keep `default_envs = p6`; always select the release build environment explicitly. The release configuration exposes `1_0_0` as the PlatformIO environment for release version `1.0.0` and retains `p8` as a development/regression alias.

Dashboard and API build commands are documented in each application's README and package scripts. The GitHub Actions release workflow runs `pio run -e 1_0_0`, React production build and API typecheck/build.

## Baseline and verification

- Repository: `endyarfian/ENROLLMENT-DEVICE`.
- Branch: `main`.
- Firmware release build environment: `1.0.0` (P8.8 source baseline).
- Release workspace directory: `1.0.0`.
- Accepted behavior baseline: P8.8, user-confirmed stable.
- P8.8 source baseline commit: `12d3e79001752ec29952e669d51f4fe8d73e06b8`.
- Latest CI run: [#64](https://github.com/endyarfian/ENROLLMENT-DEVICE/actions/runs/49551680344), successful for firmware, dashboard and API after this release documentation update.

## Idle display and power behavior

- Idle OLED shows A.T.O.M. Enrollment Device, USB session state and sensor ready/error.
- After 30 seconds without dashboard commands or touch, the happy animation plays first, followed by random selection from all 16 runtime emoji assets.
- Any touch while an idle emoji is displayed returns the OLED to the idle status screen.
- After 2 minutes without commands or touch, if no finger is held on the sensor, the OLED and R503 aura LED turn off.
- Dashboard command or active-low R503 WAKEUP touch wakes the display. Touch wake remains suppressed until the finger is released.
- After successful database persistence and confirmed temporary-template cleanup, the success message is held for 5 seconds before returning to idle.

These are source-level behavior descriptions. Hardware-specific visual/timing validation remains distinct from CI build results.

## Tuning and safety policy

- Make 1.0.0 source changes inside this directory; do not silently modify the root development source.
- Keep `default_envs = p6` unchanged.
- Preserve slots 1 and 2.
- Do not perform persistent sensor operations without explicit authorization.
- Do not run the historical R503 erase/recovery utility again.
- Never expose template bytes, Base64 or SQL `template_data`.
- Keep the unauthenticated development API loopback-only.
- Do not upload firmware without fresh explicit approval.

