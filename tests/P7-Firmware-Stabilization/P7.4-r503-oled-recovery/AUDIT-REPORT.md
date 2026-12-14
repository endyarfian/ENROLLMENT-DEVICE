# P7.4 — R503, OLED & Error Recovery Audit

**Status:** Static audit complete; recovery remediation required.  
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

### F04 — HIGH / unresolved: Slot capacity boundary remains inconsistent

**Evidence:** Enrollment preparation scans candidate slots through `capacity`; allocation scans only through `capacity - 1`; commit validation rejects only values greater than `capacity`. The Adafruit library describes `capacity` as fingerprint capacity and populates it via `getParameters()`, but that alone does not prove the R503's exact valid template-ID range or whether slot zero is reserved.

**External reference:** Adafruit library API documents `capacity` as the fingerprint capacity and `getParameters()` as the source of that value: https://adafruit.github.io/Adafruit-Fingerprint-Sensor-Library/html/class_adafruit___fingerprint.html

**Risk:** The final physical template slot may be incorrectly skipped or a boundary slot may be accepted incorrectly. No boundary slot was written or tested during this audit.

**Required remediation:** Confirm the R503-specific addressable template ID range from the exact R503 manual/firmware variant and the sensor's reported parameters. Then use one shared, documented slot-range helper for preparation, allocation, read validation, and commit validation. Preserve slots 1 and 2; do not use persistent writes as a boundary test.

## Safety and verification limits

- No call to `storeModel()`, `deleteModel()`, or `emptyDatabase()` was made.
- No firmware was uploaded.
- No hardware fault injection was performed.
- Existing templates in slots 1 and 2 remain outside the scope of changes.
- This is a static audit, not a hardware pass.

## Recommended next actions

1. Resolve F04 using the exact R503 documentation and read-only parameter/index inspection.
2. Implement bounded R503 health recovery and OLED recovery policy.
3. Add LED diagnostic reporting without making LED availability a prerequisite for enrollment.
4. Build both `p7` and `p6`, then perform controlled hardware regression only after explicit upload authorization.
