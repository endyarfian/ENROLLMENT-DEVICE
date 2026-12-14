# P7.1 — Source & Module Architecture Audit Report

## Audit scope

Static inspection of the P7 source tree and PlatformIO configuration on `main`. No firmware upload, hardware operation, or persistent fingerprint command was performed.

## Architecture inventory

- PlatformIO default environment remains `p6`.
- Environment `p6` compiles only `src/protocol/`.
- Environment `p7` compiles only `src/firmware-stabilization/`.
- Shared hardware pin configuration is in `include/pin_config.h`.
- P7 source contains one firmware entry point with one `setup()` and one `loop()`.
- The P7 source tree contains the protocol transport, session manager, event manager, template read services, enrollment preparation/capture/commit services, and R503 LED feedback service.
- Historical P0–P5 source filters remain separate.
- P6 baseline files inspected for comparison remain separate from P7.

## Findings

### P7.1-F01 — Protocol commands are not globally gated by session state

**Severity: HIGH**

In `p6_main.cpp` under the P7 source tree, the template read refresh functions are called before session authorization is considered. If a line requests `GET_TEMPLATE_COUNT`, `GET_TEMPLATE_INFO`, or `GET_NEXT_AVAILABLE_SLOT`, those functions can communicate with the R503 before the protocol handler responds.

The general `handleLine()` path also processes commands such as `PING`, `GET_INFO`, `GET_STATUS`, and `GET_CAPABILITIES` without checking `session.isActive()`.

This conflicts with the selected Option A policy: a physical USB connection plus successful HELLO is required before the host session is authorized.

**Required action:** P7.2-B must implement a central command authorization gate. Only a valid HELLO may be processed while the session is inactive. All other commands must be rejected before any sensor service or command handler is invoked. Revalidate the active session after disconnect.

### P7.1-F02 — Pending fingerprint events are not cleared on disconnect

**Severity: HIGH**

The P7 disconnect handler deactivates `SessionManager` and resets enrollment preparation and capture state. It does not reset `DeviceEventManager`.

`DeviceEventManager::serviceFingerEvents(false)` returns without clearing `fingerEventPending`. If a finger transition was pending when USB disconnect occurred, that old event may remain queued and be emitted after a later HELLO reactivates the session.

**Required action:** Add an explicit event-session reset or clear-pending operation and invoke it when the USB session is deactivated. Ensure reconnect cannot deliver stale events from the previous session.

### P7.1-F03 — R503 slot-capacity boundary is inconsistent

**Severity: HIGH — correctness and data-integrity risk**

The inspected code uses different upper bounds:
- `slot_allocation_service.cpp`: scans up to `capacity - 1`.
- `enrollment_preparation_service.cpp`: scans up to `capacity`.
- `template_enrollment_service.cpp`: rejects only when `slot > capacity`.

The protocol read handler also uses a fixed maximum slot of 1023.

The correct relationship between R503's reported capacity and valid template IDs must be confirmed against the installed Adafruit library and R503 protocol documentation before changing these checks.

**Required action:** Establish one documented valid-slot rule and use it consistently in read validation, allocation, preparation, and commit. Do not test this by writing templates.

### P7.1-F04 — P7 entry-point filename retains P6 name

**Severity: LOW**

The P7 build entry point is named `src/firmware-stabilization/p6_main.cpp`, while its displayed firmware identity says Protocol P7.

**Required action:** Rename to a P7-specific filename in a later source cleanup. This is a maintainability issue, not by itself a runtime defect.

### P7.1-F05 — USB CDC disconnect semantics still require target verification

**Severity: MEDIUM**

The disconnect handler uses `if (Serial) return;` to infer that the host is still connected. Static inspection cannot prove that this expression reliably represents the required USB CDC disconnect condition on the selected ESP32-C3 Arduino core and board configuration.

**Required action:** Confirm by compiling P7 and, after explicit upload authorization, run a controlled USB disconnect/reconnect test. Verify firmware-side session reset, not only browser-side port closure.

## Safety review

- The disconnect handler does not call R503 template store, delete, or database-clear APIs.
- Enrollment preparation and capture reset functions clear volatile RAM flags only.
- The persistent `ENROLL_COMMIT` path remains present and must never be invoked during read-only audit.
- Existing templates in slots 1 and 2 must be preserved.
- No hardware upload was performed as part of this audit.

## Result

**Static architecture review: COMPLETE WITH FINDINGS.**

**P7.1 acceptance: NOT PASS — remediation required.**

P7.2-B should address F01 and F02. F03 needs a focused capacity/slot semantics investigation before any boundary fix. F04 is a naming cleanup. F05 requires build and controlled hardware evidence.

No claim is made that the P7 environment has been built or that P7 firmware has been tested on hardware.
