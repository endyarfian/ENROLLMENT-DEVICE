# P7.4 — R503, OLED & Error Recovery Audit

**Status:** Static audit complete; F04 source remediation committed; P7.4 recovery findings F01–F03 remain open pending implementation.  
**Scope:** P7 stabilization source under `src/firmware-stabilization/`.  
**Method:** Source inspection only. No firmware upload, hardware fault injection, or persistent fingerprint operation was performed.

## Summary

The current firmware initializes the OLED and R503 once during boot. It has no runtime recovery state machine for either peripheral. Transient R503 image-read errors are treated as an unknown finger-presence sample, but the device remains marked sensor-ready and does not attempt to re-verify or reinitialize the sensor. OLED readiness is similarly latched from boot initialization.

## Findings

### F01 — HIGH: R503 communication loss has no recovery path

**Evidence:** `initializeHardware()` calls `finger.begin()` and `finger.verifyPassword()` once. `pollFingerPresence()` returns early when `deviceStatus.sensorReady` is false. On `getImage()` errors, it marks finger state unknown and updates the event manager, but it does not retry `verifyPassword()`, refresh sensor parameters, or transition through a bounded recovery state.

**Risk:** A disconnected, brown-out, or temporarily unresponsive R503 can remain unavailable until the ESP32 restarts, even if the sensor becomes responsive again. Conversely, a stale `sensorReady=true` can persist after communication is lost.

**Required remediation:** Add a non-blocking, rate-limited sensor health/recovery state machine. Distinguish expected `NOFINGER` from communication and sensor errors; avoid repeated UART command storms; only restore `sensorReady` after a successful verification. Keep all recovery operations read-only.

### F02 — MEDIUM: OLED readiness is only established at boot

**Evidence:** OLED `begin()` is called once in `initializeHardware()`. The display is drawn once during setup. No runtime display reinitialization or health check is present.

**Risk:** A transient I2C/display failure is not recovered, and `deviceStatus.oledReady` may no longer reflect the actual peripheral state.

**Required remediation:** Add bounded I2C/OLED recovery or explicitly document OLED as boot-only status output. Recovery must not block USB protocol servicing for long intervals.

### F03 — MEDIUM: R503 Aura LED command failures are ignored

**Evidence:** `setAura()` returns a boolean based on `LEDcontrol()`, but callers such as `startIdleColor()`, `setTouchBlue()`, and `showR503LedResult()` ignore the result. The logical feedback lock proceeds even when the sensor rejects the LED command.

**Risk:** The host and operator may assume LED feedback was shown when it was not. This does not directly affect template integrity, but reduces diagnostic accuracy.

**Required remediation:** Track the last LED command result and expose a non-fatal diagnostic state. LED failure must not block enrollment or alter fingerprint template state.

### F04 — HIGH: Slot capacity boundary inconsistency (source remediation committed; verification pending)

**Evidence:** GROW R503 User Manual V1.2.1 states that the fingerprint library's template serial numbers run from `0` through `N`, where `N` is the reported fingerprint capacity. The application intentionally reserves slot `0`; therefore the application range is `1..capacity` inclusive. The manual also lists nominal storage capacity as 200, while the actual capacity parameter is read from the connected sensor at runtime. Reference: https://staging.uelectronics.com/wp-content/uploads/2022/06/R503-fingerprint-module-user-manual-V1.2.1.pdf (System Resources, printed page 5). The Adafruit API confirms `getParameters()` populates `finger.capacity`: https://adafruit.github.io/Adafruit-Fingerprint-Sensor-Library/html/class_adafruit___fingerprint.html

**Risk:** The previous allocation scan stopped at `capacity - 1`, potentially skipping the final addressable slot. Preparation and commit already treated capacity as inclusive.

**Remediation committed:** P7 now defines `isValidTemplateSlot(slot, capacity)` in `protocol_types.h` and applies it to preparation scanning, next-slot allocation, requested slot inspection, and commit validation. Scans cover `1..min(capacity, 1023)`. A zero capacity correctly yields no valid application slot. No persistent boundary write was performed.

**Verification still required:** Build both environments and perform read-only inspection of the reported capacity and relevant index page on the actual installed R503. The manual version is V1.2.1; if the physical module uses a different firmware/manual variant, confirm compatibility before production release.

## Safety and verification limits

- No call to `storeModel()`, `deleteModel()`, or `emptyDatabase()` was made.
- No firmware was uploaded.
- No hardware fault injection was performed.
- Existing templates in slots 1 and 2 remain outside the scope of changes.
- This is a static audit, not a hardware pass.

## Recommended next actions

1. Build both `p7` and `p6` to verify the F04 source remediation.
2. Perform read-only capacity/index inspection on the actual R503 when hardware verification is authorized.
3. Implement bounded R503 health recovery and OLED recovery policy.
4. Add LED diagnostic reporting without making LED availability a prerequisite for enrollment.
5. Perform controlled hardware regression only after explicit upload authorization.
