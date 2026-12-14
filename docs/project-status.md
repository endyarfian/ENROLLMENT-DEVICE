# Project Status — 14 December 2026

## Current milestone

**P6 protocol/host integration validation complete. P7 stabilization hardware regression passed for the executed test scope.**

The firmware identity returned by the latest P7 host tests was `1.0.0-dev`. This is a development build identity, not a production release designation.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant.
- 0.96-inch I²C OLED.
- GROW R503 fingerprint sensor with WAKEUP.
- USB CDC host connection at 115200 baud.
- Host Test Client at `tests/host-client/`.

## Latest observed fingerprint database state

P7.7 read-only verification after USB reconnect returned:

| Check | Observed result |
|---|---|
| Template count | 2 |
| Slot 1 | Occupied |
| Slot 2 | Occupied |
| Slot 3 | Empty |
| Next available slot | 3 |

This matches the preserved P6.5 baseline. Slots 1 and 2 remain intact; slot 3 remains available. No persistent fingerprint operation was used in P7.7.

## P6 validation summary

| Stage | Scope | Recorded result |
|---|---|---|
| P6.1 | JSON Lines, handshake/status, events | Passed in supplied tests |
| P6.2 | Template count, slot status, slot allocation | Passed in supplied tests |
| P6.3 | Enrollment preparation, image capture/conversion, template enrollment capability | Passed in supplied tests |
| P6.4 | Lifecycle/recovery, R503 LED feedback, protocol robustness | Passed in supplied tests, with documented coverage caveat |
| P6.5 | Browser Web Serial, host commands, events, enrollment prepare/capture/cancel, USB recovery | Full pass for exercised matrix |

### P6.5 details

- Web Serial opened COM7 at 115200 baud.
- HELLO returned device type `ATOMIC_ENROLLMENT_DEVICE`, hardware `ESP32-C3`, protocol `1.0`, state `ready`.
- PING, GET_INFO, GET_STATUS, GET_CAPABILITIES, template count, slot inspection, and next-slot discovery returned expected responses.
- DEVICE_READY, FINGER_DETECTED, and FINGER_REMOVED events were observed.
- ENROLL_PREPARE selected slot 3 with `persistent:false`; both capture steps succeeded with `persistent:false`; ENROLL_CANCEL returned `cancelled:true`.
- USB disconnect was detected; reconnect, HELLO, DEVICE_READY, PING, and GET_INFO succeeded.
- Final read-only verification confirmed count 2, slots 1 and 2 occupied, slot 3 empty, next slot 3.

### Known log behavior

At initial USB connection, the ESP32-C3 ROM banner `ESP-ROM:esp32c3-api1-20210207` was sometimes classified by the browser client as invalid JSON. The subsequent HELLO response and protocol session succeeded. Treat the ROM banner as boot text, not a protocol JSON message.

## P7 stabilization and build status

P7 is a stabilization track for the existing P6 firmware, not a feature-development release. See [P7 stabilization status](../tests/P7-Firmware-Stabilization/README.md) and the [P7.7 hardware regression report](../tests/P7-Firmware-Stabilization/P7.7-hardware-regression/README.md).

- P7.1–P7.5 source/configuration audits are documented in their phase reports.
- P7.2 USB host-absence detection uses a 1,000 ms debounce to prevent transient SOF-presence gaps from prematurely deactivating a session.
- After pulling commit `70d7cb1bc037cd75195897d999a836d4a1917dd2`, the user successfully built both environments:
  - P6: SUCCESS, 3.462 s; RAM 15,884 B (4.8%); flash 389,595 B (29.7%).
  - P7: SUCCESS, 9.749 s; RAM 15,892 B (4.8%); flash 390,479 B (29.8%).
- P7.6 release build verification: PASS for compile/image generation.
- P7.7 hardware regression: PASS for the executed scope:
  - HELLO/DEVICE_READY, PING, GET_INFO, GET_STATUS, GET_CAPABILITIES.
  - Session remained active through approximately 9 minutes of idle time.
  - USB device loss was detected; reconnect and a new HELLO/session succeeded.
  - Read-only template count and slot checks matched the baseline.
  - Firmware-reported OLED, R503, and R503 LED readiness were `ok`.
- The earlier P6.5-C hardware test observed FINGER_DETECTED and FINGER_REMOVED; these events were not repeated in the supplied P7.7 log.
- P7.7 did not verify browser-only logical port close while the physical USB host remains attached.
- Production firmware identity remains `1.0.0-dev` and `device_id: null` pending approved provisioning and release-version policy.
- PlatformIO remains `default_envs = p6`.

## Release gates

1. Approve production device-ID provisioning and firmware version/build metadata policy.
2. Resolve the P7.5 production identity/version findings before production release.
3. Keep `default_envs = p6` until P7 release approval.
4. Preserve fingerprint slots 1 and 2. No persistent enrollment, overwrite, delete, or database clear without explicit authorization.

Successful compilation and the executed P7.7 hardware regression do not by themselves constitute production release approval.
