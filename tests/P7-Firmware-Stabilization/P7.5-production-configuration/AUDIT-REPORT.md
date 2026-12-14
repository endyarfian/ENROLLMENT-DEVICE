# P7.5 — Production Configuration & Device Identity Audit

**Status:** Static audit complete; pinned-configuration build verification PASS (2026-12-14).
**Scope:** P7 firmware, shared hardware configuration, PlatformIO environments, and project documentation.
**Method:** Static inspection of GitHub `main`, followed by user-run P6/P7 builds after pulling commit `3f42065`. No firmware upload or hardware test was performed.

## Executive summary

The firmware correctly identifies itself as a development build (`1.0.0-dev`) and reports `device_id: null`. This avoids inventing a production identity. A production device-ID provisioning lifecycle and release-version policy remain undecided. PlatformIO versions are pinned, documentation was refreshed, and both build environments succeeded after the pinned configuration was pulled.

## Findings

### F01 — HIGH: Production identity is not provisioned

Current protocol identity in `protocol_handler.cpp`:
- device type: `ATOMIC_ENROLLMENT_DEVICE`
- firmware version: `1.0.0-dev`
- device ID: `null`
- hardware: `ESP32-C3`
- protocol: `1.0`

A deployed device needs a stable unique ID. No approved provisioning source or lifecycle is defined. Do not substitute a fabricated ID, MAC address, or serial number without an architecture decision.

**Required decision:** Define whether device identity is provisioned by setup/manufacturing tooling, assigned by the fleet dashboard during registration, or supplied through another workflow. Define immutability and replacement/re-provisioning behavior.

### F02 — HIGH: Release version policy is not defined

The firmware version remains the compile-time constant `1.0.0-dev`. No release version/build metadata policy is defined.

**Required decision:** Approve a version scheme and distinguish development, release-candidate, and production builds. Keep the development marker until release approval.

### F03 — MEDIUM: Dependency reproducibility

**Remediated and verified:** `platformio.ini` pins:
- ESP32 platform `espressif32@9.0.0` (Arduino framework resolves as 4.0.0)
- Adafruit GFX `2.0.1`
- Adafruit SSD1306 `2.5.18`
- Adafruit BusIO `1.17.4`
- Adafruit Fingerprint `2.1.4`
- ArduinoJson `7.4.3`

On 2026-12-14, the user pulled commit `3f42065` and successfully built both environments using these versions:
- P6: SUCCESS, 70.224 s; RAM 15,884 B (4.8%); flash 389,595 B (29.7%).
- P7: SUCCESS, 72.977 s; RAM 15,884 B (4.8%); flash 390,419 B (29.8%).

The logs show P6 compiling only `src/protocol/` and P7 compiling only `src/firmware-stabilization/`. Both generated ESP32-C3 firmware images. This verifies the pinned build configuration on the user's current PlatformIO installation; it is not an independent clean-machine reproducibility test.

### F04 — MEDIUM: Stale project documentation

**Remediated:** Root README, `docs/development.md`, `docs/project-status.md`, and P7 source README describe P6 as the baseline, P7 as the stabilization environment, `default_envs = p6`, current repository path, and available build evidence. Hardware verification remains pending.

### F05 — LOW: Hardware configuration assumptions

`include/pin_config.h` centralizes the expected ESP32-C3 pin map, OLED dimensions/address, R503 UART speed, and USB baud. The OLED address and exact board/sensor revisions still require physical confirmation.

No hardware setting was changed. Physical verification belongs in P7.7.

### F06 — LOW: USB startup has a bounded wait

`setup()` starts USB CDC and waits up to 8 seconds for the serial host before initializing hardware. If no host appears, initialization proceeds after timeout. Confirm startup timing and HELLO behavior during authorized hardware regression; no timing change is justified by static inspection alone.

## Security and secret review

- No Wi-Fi credentials, API tokens, passwords, or server secrets were found in the inspected P7 source/configuration files.
- R503 password verification is a sensor communication check, not host authentication.
- Host authorization remains physical USB connection plus successful HELLO.
- `device_id: null` is intentionally retained pending a provisioning decision.

## Remaining release blockers

1. Approve device-ID provisioning and registration lifecycle.
2. Approve firmware version/build metadata policy.
3. Complete P7.7 hardware regression after explicit upload authorization.
4. Keep P6 as default until P7 is explicitly approved for release.

## Verification limits

- P6 and P7 compilation passed with the pinned versions on 2026-12-14.
- No firmware was uploaded.
- No fingerprint template was written, overwritten, deleted, or cleared.
- Successful compilation does not establish USB session, R503 recovery, OLED, or enrollment behavior on hardware.
