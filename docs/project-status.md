# Project Status — 14 December 2026

## Current milestone

**P6 protocol and host integration validation: completed for the test matrix recorded below.**

The firmware identity returned by the device during the latest host tests was `1.0.0-dev`. This is a development build identity, not a production release designation.

## Hardware baseline

- ESP32-C3 SuperMini, 16-pin variant.
- 0.96-inch I²C OLED.
- GROW R503 fingerprint sensor with WAKEUP.
- USB CDC host connection at 115200 baud.
- Host Test Client at `tests/host-client/`.

## Latest observed fingerprint database state

After the P6.5 enrollment cancellation and connection-recovery tests, the user supplied read-only results:

| Check | Observed result |
|---|---|
| Template count | 2 |
| Slot 1 | Occupied |
| Slot 2 | Occupied |
| Slot 3 | Empty |
| Next available slot | 3 |

This is the latest known snapshot from supplied test logs, not a claim that the sensor has been re-read during P7. Preserve slots 1 and 2; do not commit a new enrollment or erase data during regression.

## P6 validation summary

| Stage | Scope | Recorded result |
|---|---|---|
| P6.1 | JSON Lines, handshake/status, events | Passed in supplied tests |
| P6.2 | Template count, slot status, slot allocation | Passed in supplied tests |
| P6.3 | Enrollment preparation, image capture/conversion, template enrollment capability | Passed in supplied tests |
| P6.4 | Lifecycle/recovery, R503 LED feedback, protocol robustness | Passed in supplied tests, with the documented coverage caveat |
| P6.5 | Browser Web Serial, host commands, events, enrollment prepare/capture/cancel, USB recovery | Full pass for the exercised matrix |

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

P7 is a stabilization track for the existing P6 firmware, not a feature-development release. See [P7 stabilization status](../tests/P7-Firmware-Stabilization/README.md) and the individual phase reports.

- P7.1–P7.5 static source/configuration audits have been performed; see the individual phase reports.
- P7.4 R503 recovery/LED diagnostic changes and the P7.5 pinned PlatformIO configuration are in `main`.
- On 2026-12-14, the user pulled commit `3f42065` and successfully built both environments with the pinned dependencies:
  - P6: SUCCESS, 70.224 s; RAM 15,884 B (4.8%); flash 389,595 B (29.7%).
  - P7: SUCCESS, 72.977 s; RAM 15,884 B (4.8%); flash 390,419 B (29.8%).
- Build logs show P6 compiling `src/protocol/` and P7 compiling `src/firmware-stabilization/`.
- P7.5 pinned-configuration build verification: PASS.
- P7.6 release build verification: PASS for compile/image generation only.
- No P7 firmware upload or P7 hardware regression is recorded. P7.7 remains pending explicit upload authorization and hardware test.
- Production firmware identity remains `1.0.0-dev` and `device_id: null` pending an approved device-ID provisioning and release-version policy.
- PlatformIO remains `default_envs = p6`.

## Release gates

1. Complete P7.7 hardware regression after explicit user authorization to upload P7 firmware.
2. Verify USB CDC/HELLO/session lifecycle, read-only template inspection, finger events, OLED/R503 readiness and recovery.
3. Recheck template count and slots 1–2 after testing; no persistent enrollment, overwrite, delete, or database clear.
4. Approve production device-ID provisioning and firmware version/build metadata policy before production release.

Successful compilation is not hardware validation or production release approval.
