# P7.5 — Production Configuration & Device Identity Audit

**Status:** Static audit complete. Documentation refreshed and exact PlatformIO platform/library versions pinned. Production identity and release-version decisions remain open; clean-build verification is pending.
**Scope:** P7 firmware, shared hardware configuration, PlatformIO environments, and project documentation.
**Method:** Static inspection of GitHub `main`. No build, upload, or hardware test was performed during the audit.

## Executive summary

The firmware correctly identifies itself as a development build (`1.0.0-dev`) and reports `device_id: null`. This avoids inventing a production identity. A production device-ID provisioning lifecycle and release-version policy are still undecided. PlatformIO versions have now been pinned to the versions resolved by the recent supplied P6/P7 builds. Root README, development workflow, and P7 source documentation have been refreshed.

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

**Remediated in source configuration:** `platformio.ini` now pins:
- ESP32 platform `espressif32@9.0.0` (Arduino framework resolves as 4.0.0)
- Adafruit GFX `2.0.1`
- Adafruit SSD1306 `2.5.18`
- Adafruit BusIO `1.17.4`
- Adafruit Fingerprint `2.1.4`
- ArduinoJson `7.4.3`

These are the versions shown in the recent supplied successful P6/P7 build logs. A fresh build after pulling the pinned configuration is still required to verify reproducibility.

### F04 — MEDIUM: Stale project documentation

**Remediated:** Root README and `docs/development.md` now describe P6 as the baseline, P7 as the stabilization environment, `default_envs = p6`, and the current repository path. P7 source README now documents the current authorization and recovery architecture.

**Remaining:** `docs/project-status.md` still needs its P7 milestone and current build evidence updated.

### F05 — LOW: Hardware configuration assumptions

`include/pin_config.h` centralizes the expected ESP32-C3 pin map, OLED dimensions/address, R503 UART speed, and USB baud. The OLED address and exact board/sensor revisions still require physical confirmation.

No hardware setting was changed. Physical verification belongs in P7.7.

### F06 — LOW: USB startup has a bounded wait

`setup()` starts USB CDC and waits up to 8 seconds for the serial host before initializing hardware. If no host appears, initialization proceeds after timeout. This avoids an indefinite boot wait. Confirm startup timing and HELLO behavior during authorized hardware regression; no timing change is justified by static inspection alone.

## Security and secret review

- No Wi-Fi credentials, API tokens, passwords, or server secrets were found in the inspected P7 source/configuration files.
- R503 password verification is a sensor communication check, not host authentication.
- Host authorization remains physical USB connection plus successful HELLO.
- `device_id: null` is intentionally retained pending a provisioning decision.

## Release blockers

1. Approve device-ID provisioning and registration lifecycle.
2. Approve firmware version/build metadata policy.
3. Run clean P6/P7 builds with the pinned configuration.
4. Update the project-status document with current P7 evidence.
5. Complete P7.6 release build verification and P7.7 hardware regression.
6. Keep P6 as default until P7 is explicitly approved for release.

## Verification limits

- Static audit only; no build was run during the audit.
- User-supplied P6/P7 builds for the preceding P7.4 source succeeded. The new pinned configuration has not yet been rebuilt.
- No firmware was uploaded.
- No fingerprint template was written, overwritten, deleted, or cleared.
