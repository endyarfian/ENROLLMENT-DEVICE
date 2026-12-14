# P7.5 — Production Configuration & Device Identity Audit

**Status:** Static audit complete. No firmware identity or production configuration was changed. Remediation and release decisions remain pending.
**Scope:** P7 stabilization firmware, shared hardware configuration, PlatformIO environments, and project documentation.
**Method:** Static inspection of GitHub `main`. No build, upload, or hardware test was performed as part of this audit.

## Executive summary

The firmware correctly identifies itself as a development build (`1.0.0-dev`) and reports `device_id: null`. This is safer than inventing a production identity, but the production ID provisioning mechanism and release version policy remain undecided. Several project documents are stale and contradict the actual PlatformIO configuration and current P7 work. Dependency and platform versions are not pinned, so clean installations may resolve different library versions over time.

## Findings

### F01 — HIGH: Production identity is not provisioned

Current protocol identity in `protocol_handler.cpp`:
- device type: `ATOMIC_ENROLLMENT_DEVICE`
- firmware version: `1.0.0-dev`
- device ID: `null`
- hardware: `ESP32-C3`
- protocol: `1.0`

**Assessment:** Development identity is explicit and not represented as production-ready. However, a deployed device needs a stable unique ID. No approved provisioning source or lifecycle is defined in the current source. Do not substitute a fabricated ID, MAC address, or serial number without an architecture decision.

**Required decision:** Define whether device identity is provisioned by manufacturing/setup tooling, assigned by the fleet dashboard during registration, or supplied through another explicit workflow. Define whether it is immutable and how replacement/reprovisioning works.

### F02 — HIGH: Release version policy is not defined

The firmware version is a private compile-time constant `1.0.0-dev` in `protocol_handler.cpp`. No release version or build metadata policy is defined.

**Required decision:** Adopt a release scheme (for example, semantic versioning) and decide how development, release-candidate, and production builds are distinguished. Keep the current development marker until a release is explicitly approved.

### F03 — MEDIUM: PlatformIO dependencies are not pinned

`platformio.ini` uses unversioned library declarations for Adafruit GFX, SSD1306, BusIO, and Fingerprint. ArduinoJson uses a compatible range (`^7.4.2`). The ESP32 platform is also unpinned (`espressif32`).

The supplied recent P6/P7 build logs resolved:
- ESP32 platform 9.0.0 / Arduino framework 4.0.0
- Adafruit GFX 2.0.1
- Adafruit SSD1306 2.5.18
- Adafruit BusIO 1.17.4
- Adafruit Fingerprint 2.1.4
- ArduinoJson 7.4.3

**Risk:** A future clean build may resolve newer compatible releases. Pin exact versions after confirming the intended release baseline and retain the resulting build evidence. Do not blindly downgrade to historical versions.

### F04 — MEDIUM: Project documentation contradicts current configuration

Static inspection found stale statements:
- Root README still describes `default_envs` as `p0`, while `platformio.ini` currently sets `p6`.
- Root README describes environments only through P6 and omits the P7 stabilization environment.
- `docs/development.md` references an old local folder name and says environments stop at P6.
- `docs/development.md` says the default environment is P0.
- `docs/project-status.md` says no P7 changes/builds are recorded, which is no longer accurate.
- `src/firmware-stabilization/README.md` still describes the P7 source as if it were only a P6 copy and does not describe the newer recovery and authorization changes.

**Remediation:** Update the documents to reflect P6 baseline, P7 stabilization source, `default_envs = p6`, and the actual verification evidence. Do not describe hardware tests as passed.

### F05 — LOW: Hardware configuration contains assumptions that require board confirmation

`include/pin_config.h` centralizes the expected ESP32-C3 pin map, OLED dimensions/address, R503 UART speed, and USB baud. The OLED address is explicitly marked for verification. Hardware baseline documentation also warns to verify the exact board clone and R503 variant.

**Disposition:** No pin or peripheral setting changed. Keep these values as the current tested baseline; physical revision verification belongs in hardware regression.

### F06 — LOW: USB startup has a bounded wait, then initializes hardware

`setup()` starts USB CDC and waits up to 8 seconds for the serial host before initializing hardware. If no host appears, initialization proceeds after the timeout.

**Assessment:** This avoids an indefinite boot wait. The host must still perform HELLO after hardware initialization. Timing and startup behavior should be confirmed during the authorized hardware regression; no timing change is justified by static inspection alone.

## Security and secret review

- No Wi-Fi credentials, API tokens, passwords, or server secrets were found in the inspected P7 source/configuration files.
- R503 password verification is a sensor communication check, not a host authentication credential.
- The selected host authorization model remains physical USB connection plus successful HELLO; no password, pairing token, or host credential is introduced by this phase.
- `device_id: null` is intentionally retained pending a provisioning decision.

## Release blockers

1. Approve a device ID provisioning and registration lifecycle.
2. Approve firmware version/build metadata policy.
3. Pin the ESP32 platform and library dependencies to a reviewed, reproducible baseline.
4. Correct stale documentation.
5. Complete P7.6 release build verification and P7.7 hardware regression.
6. Keep P6 as the default until P7 is explicitly approved for release.

## Verification limits

- Static audit only; no firmware build was run by the audit.
- User subsequently supplied P7 and P6 build logs for the current P7.4 source; both succeeded. These are build results, not hardware verification.
- No firmware was uploaded.
- No fingerprint template was written, overwritten, deleted, or cleared.
