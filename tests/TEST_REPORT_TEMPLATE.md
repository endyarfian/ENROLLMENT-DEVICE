# P0–P5 Test Report

Copy this file and fill it in. Attach the complete PlatformIO Build output and Serial Monitor log for each stage. Use **NOT RECORDED** when a build/upload result or test was not explicitly captured; do not infer it from a successful hardware log.

## Test environment
- Date/time:
- ESP32-C3 SuperMini board marking/revision:
- R503 exact model/label:
- OLED controller and I2C address (if known):
- PlatformIO version:
- ESP32 Arduino platform version:
- USB cable/COM port:
- Supply voltage measured at board/R503 (if measured):

## Results

| Stage | Build | Upload | Hardware test | Result |
|---|---|---|---|---|
| P0 | NOT RECORDED | NOT RECORDED | PASS | PASS |
| P1 | NOT RECORDED | NOT RECORDED | PASS | PASS |
| P2 | NOT RECORDED | NOT RECORDED | PASS | PASS |
| P3 | SUCCESS (user supplied PlatformIO build output for corrected P3) | SUCCESS (user supplied upload completion earlier) | PASS | PASS FULL |
| P4 | NOT RECORDED | NOT RECORDED | PASS (USB CDC reconnect boot-log caveat) | PASS with caveat |
| P5 | NOT RECORDED | NOT RECORDED | PASS (host-command simulation, touch, sleep/wake, template preservation) | PASS |

## P0 — OLED, R503 UART, WAKEUP and sleep/wake
- OLED initializes: PASS (oled=ok)
- R503 handshake: PASS (r503=ok)
- WAKEUP event: PASS (WAKEUP_TOUCH: PASS)
- OLED sleep timeout: PASS (2 minutes; P0-specific test setting)
- Touch wakes OLED: PASS (OLED: WAKE)
- USB serial remains responsive: PASS (periodic status continued)
- System stability: PASS (three wake cycles reported by user; no reset observed in supplied log)
- Notes/log:
  - Observed uptime advanced continuously from approximately 575117 ms to 635122 ms in the supplied excerpt.
  - R503 onboard LED diagnostic behavior: NOT TESTED.

## P1 — Read-only fingerprint image capture
- Template count before: 0
- Same finger capture 1: PASS (after two initial FINGERPRINT_NOFINGER / code 2 attempts)
- Same finger capture 2: PASS
- Same finger capture 3: PASS
- Different finger capture: NOT TESTED / NOT RECORDED
- Feature conversion (image2Tz(1)): PASS on all three successful captures
- Template count after: 0
- Template integrity: PASS (0 before, 0 after)
- Notes/log:
  - Three successful results: IMAGE_CAPTURE: OK, FEATURE_CONVERSION: OK, P1_RESULT: PASS (temporary buffer only).
  - Two earlier attempts returned IMAGE_CAPTURE: FAIL code=2; consistent with no finger detected at capture time.
  - ERROR: unknown_command appeared once in the monitor; it did not affect subsequent successful captures or final count.
  - P1 performs read-only capture/conversion; no template was stored.

## P2 — Local enrollment and persistence
- Sensor initialization: PASS (`R503: OK`)
- Parameters: PASS (`status=0x0004`, `system_id=0x0000`, `capacity=200`, `security=3`, `packet_len=128`, `baud=57600`)
- Template count before enrollment: 0
- Test slot: 1 (within reported capacity; database count was 0)
- Database-empty precondition: PASS (`DATABASE_EMPTY: confirmed; target_slot=1`)
- First image capture and conversion: PASS (`CONVERT_1: OK`)
- Second same-finger capture and conversion: PASS (`CONVERT_2: OK`)
- Model creation: PASS (`CREATE_MODEL: OK`)
- Store result: PASS (`P2_RESULT: PASS stored_slot=1`)
- Template count immediately after enrollment: 1
- Power-cycle persistence: PASS (after full power-off/on, boot and `COUNT` both reported `TEMPLATE_COUNT: 1`)
- Template deletion: NOT PERFORMED; slot 1 is retained for P3 verification.
- Build/upload: NOT RECORDED in the supplied evidence; do not infer from hardware log.
- Notes/log:
  - Earlier P2 implementation used `loadModel(slot)` as an occupancy probe; R503 returned code 12 (`FINGERPRINT_DBRANGEFAIL`) and firmware correctly aborted before any write. This was removed from the safety check.
  - Updated P2 logic permits enrollment only when the reported total template count is zero; this is a conservative whole-database-empty guard, not a general per-slot occupancy map.
  - P2 boot output confirmed capacity 200, security level 3, packet length 128, baud 57600.
  - After restart, count remained 1; this verifies persistence for this sensor/template.

## P3 — Fingerprint verification/search (read-only) — FULL PASS
- Boot: PASS (USB_SERIAL READY, R503 OK, TEMPLATE_COUNT 1).
- Search instruction: standard Search (0x04), implemented with Adafruit `fingerSearch(1)`; the earlier High Speed Search method `fingerFastSearch()` returned sensor error 252 (0xFC) on this R503.
- Registered finger: **6/6 MATCH_PASS**, all returned expected slot 1.
- Confidence values observed in order: 294, 59, 224, 238, 252, 66. These are raw sensor confidence values, not percentages.
- Unregistered finger: **1/1 NOT_FOUND**, as expected.
- Template count: 1 before and after every search; all `TEMPLATE_COUNT_CHECK: PASS`.
- Template integrity: PASS; no enroll, delete, overwrite, or other persistent write operation was performed during P3.
- One `ERROR: unknown_command` appeared amid otherwise successful test output; it did not prevent subsequent successful verification and did not change template count. Likely extraneous serial input; investigate parser/monitor input separately if it recurs.
- Final P3 result: **PASS FULL** for registered-finger recognition, unregistered-finger rejection, repeatability sample, and read-only template preservation.
- Build/upload: user supplied successful PlatformIO P3 build and upload output before final test run; final corrected source was then used for the supplied successful verification logs.
- Notes: the 6 registered-finger attempts exceed the test plan minimum of 5.

## P4 — USB ENROLL/1 protocol — PASS with USB CDC boot-log caveat
- Boot/USB CDC and R503 initialization: PASS on initial boot (`USB_SERIAL: READY`, `R503: OK`).
- PING/PONG: PASS.
- INFO: PASS (`r503=ready protocol=1`).
- COUNT: PASS (`value=1`).
- CAPTURE: PASS (`EVENT place_finger`, `CAPTURE_OK temporary=true`); read-only temporary feature conversion.
- Unknown command handling: PASS (`ERROR unknown_command`).
- Repeated PING: PASS (3/3 responses).
- Long input: PASS; 121-character test returned `ENROLL/1 ERROR line_too_long`.
- USB disconnect/reconnect: command channel recovered and remained responsive. A transient Windows/PlatformIO `ClearCommError` occurred and boot banner/`R503: OK` was not consistently captured after reconnect/reset; subsequent INFO, COUNT, and PING all worked. Record this as a boot-log visibility caveat, not a confirmed R503 failure.
- Template count before/after CAPTURE and parser tests: **1**; database integrity PASS.
- Build/upload: NOT RECORDED as separate PlatformIO output.
- Final P4 hardware result: **PASS with USB CDC reconnect/boot-log caveat**.

## P5 — Enrollment UI / host-command simulation — PASS (hardware test)
- Boot/USB CDC: PASS (`USB_SERIAL: READY`).
- OLED initialization: PASS (`OLED: OK`).
- R503 initialization: PASS (`R503: OK`).
- READY banner: PASS (`ENROLL/1 READY version=1.0 stage=P5`).
- Host-command enrollment flow: PASS; user confirmed the following dashboard-simulator prompts appeared as expected:
  - `ENROLL/1 START_ENROLLMENT`: enrollment starts and follows dashboard.
  - `ENROLL/1 PROMPT PLACE_FINGER`: OLED says to place finger.
  - `ENROLL/1 PROMPT PLACE_AGAIN`: OLED says lift finger, then place again.
  - `ENROLL/1 PROMPT SUCCESS`: OLED reports enrollment successful.
  - `ENROLL/1 PROMPT FAILED`: OLED reports enrollment failed / try again.
  - `ENROLL/1 END_ENROLLMENT`: OLED returns to ready / waiting for dashboard.
- R503 touch event: PASS (`ENROLL/1 EVENT touch_detected`); OLED displayed `Finger detected`.
- P5 display sleep: PASS (`ENROLL/1 EVENT display_sleep`) after 2-minute P5-only idle timeout.
- Display wake: PASS (`ENROLL/1 EVENT display_wake`) after R503 touch.
- USB command channel after sleep/wake: PASS; subsequent COUNT command responded.
- Template count after all P5 tests: **1** (`ENROLL/1 COUNT value=1`); database integrity PASS, no template write/delete.
- Build/upload: NOT RECORDED as separate PlatformIO output; do not infer from hardware log.
- Scope limitation: P5 is a serial-terminal/dashboard simulation, not actual browser Web Serial integration or server enrollment. Random idle/love/angry character animations and biometric upload/download remain future work.
- Final P5 hardware result: **PASS** for the tested host prompt flow, touch, sleep/wake, USB responsiveness, and template preservation.

## Errors and attachments
Paste full error output here. Do not send only the last compiler error line; include the first compiler error and surrounding context.