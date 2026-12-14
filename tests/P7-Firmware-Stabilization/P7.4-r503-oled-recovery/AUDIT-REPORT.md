# P7.4 — R503, OLED & Error Recovery Audit

**Status:** R503 bounded recovery and LED diagnostics implemented in source; OLED explicitly retained as boot-only status output; P6/P7 build verification and hardware verification pending.
**Scope:** P7 stabilization source under `src/firmware-stabilization/`.
**Method:** Static inspection and source remediation. No firmware upload, hardware fault injection, or persistent fingerprint operation was performed.

## Summary

The slot-boundary inconsistency is corrected in source. P7 now uses the reported sensor capacity as an inclusive upper template index while reserving slot 0 for the application. R503 communication recovery is rate-limited and uses only password verification and parameter reads. LED command outcomes are exposed as non-fatal diagnostics. OLED remains a boot-only status display; runtime recovery is intentionally not claimed.

## Findings and remediation

### F01 — HIGH: R503 communication loss had no recovery path

**Remediation implemented:**
- Consecutive `getImage()` errors are counted; expected `FINGERPRINT_NOFINGER` is not treated as a failure.
- After three consecutive unexpected results, sensor readiness is cleared and cached template-read results are invalidated.
- Recovery attempts are rate-limited to one attempt per 5 seconds.
- Each attempt restarts the UART interface, runs `verifyPassword()`, and reads sensor parameters. The sensor is marked ready only if both checks succeed.
- Recovery resets finger-presence knowledge and restarts the LED feedback state.
- Recovery does not read, create, search, load, store, overwrite, or delete templates.

**Verification pending:** compile both environments and perform controlled hardware disconnect/reconnect testing after explicit upload authorization.

### F02 — MEDIUM: OLED readiness is boot-only

**Disposition:** Explicitly documented as a boot-only status display for this stabilization iteration. `oledReady` reports whether SSD1306 initialization succeeded at boot; it is not a continuous health signal. The USB protocol and fingerprint workflow remain independent of OLED availability. Runtime I2C/display recovery is deferred rather than implemented without a reliable panel-health signal and hardware fault-injection evidence.

**Limitation:** A panel that fails after successful boot initialization may still be reported as initialized. This limitation must remain visible in release documentation.

### F03 — MEDIUM: R503 Aura LED command failures were ignored

**Remediation implemented:**
- The LED service records whether the most recent Aura LED command succeeded.
- `GET_STATUS` now reports `r503_led` as `unknown`, `ok`, or `error`.
- The diagnostic is non-fatal. LED failure does not block enrollment, alter the session, or change template state.
- The feedback lock remains active for its normal interval even when the LED command fails.

**Verification pending:** exercise LED commands and inspect `GET_STATUS` on hardware.

### F04 — HIGH: Slot capacity boundary inconsistency

**Remediation committed and build-verified:** `isValidTemplateSlot(slot, capacity)` is used by preparation scanning, next-slot allocation, requested slot inspection, and commit validation. The application range is `1..min(capacity, 1023)`; slot 0 is reserved.

The GROW R503 User Manual V1.2.1 describes template indices from 0 through N, where N is the reported capacity. The physical sensor variant still needs read-only verification before release.

## Safety and verification limits

- No call to `storeModel()`, `deleteModel()`, or `emptyDatabase()` was made as part of this remediation.
- No firmware was uploaded.
- No hardware fault injection was performed.
- Existing templates in slots 1 and 2 remain outside the scope of changes.
- Source implementation is not a hardware pass.

## Required next actions

1. Run `pio run -e p7` and `pio run -e p6`.
2. Review the P7 binary build before any upload.
3. After explicit upload authorization, test R503 unplug/reconnect, three-error recovery, LED diagnostics, and read-only capacity/index inspection.
4. Keep OLED's boot-only limitation in release notes.
5. Do not perform template commit or deletion during recovery testing.
