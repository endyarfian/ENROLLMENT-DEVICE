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

This state is a snapshot from the supplied test logs. Preserve slots 1 and 2; do not commit a new enrollment or erase data during cleanup.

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

## Release readiness

**Not yet a production release.** The next planned milestone is P7 firmware stabilization and release preparation:
- source and module audit;
- protocol and enrollment-state safety review;
- error handling and recovery review;
- production configuration/identity review;
- release build and regression test evidence.

No P7 firmware changes, release build, or upload are recorded here.

## Repository cleanup checkpoint

- R1 repository structure audit: completed; existing source/test separation retained.
- R2 README and hardware/development documentation: completed.
- R3 project status and test history documentation: completed; legacy handoff notes preserved with a current-state addendum.
- R4 source directory cleanup: reviewed, but no source files moved or deleted. Root-level `src/main.cpp` is excluded by all current PlatformIO source filters and is retained pending a deliberate legacy-source decision.
- R5 repository hygiene/configuration: `.gitignore` added and PlatformIO default environment changed to `p6`; P0–P5 environments remain selectable.
- R6 build verification: pending local PlatformIO output. No build or upload was run as part of these GitHub documentation/configuration commits.


## P7 stabilization update — 14 December 2026

The earlier release-readiness section above records the state before P7 work began. Current P7 progress is tracked in [P7 stabilization status](../tests/P7-Firmware-Stabilization/README.md).

- P7.1–P7.5 static source/configuration audits have been performed; see the individual phase reports.
- P7.4 R503 recovery/LED diagnostic changes and the P7.5 pinned PlatformIO configuration are in `main`.
- User-supplied builds for the P7.4 source passed for both `p7` and `p6`. The newer P7.5 dependency-pinned configuration still requires fresh P6/P7 builds.
- No P7 firmware upload or P7 hardware regression is recorded.
- P7.5 leaves firmware identity at `1.0.0-dev` and `device_id: null` pending an approved device-ID provisioning and release-version policy.
- PlatformIO remains `default_envs = p6`.

The latest known fingerprint database snapshot remains the P6.5 read-only result above: count 2, slots 1 and 2 occupied, slot 3 empty. Preserve slots 1 and 2.
