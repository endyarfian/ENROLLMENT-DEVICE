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
| P2 | NOT RUN | NOT RUN | NOT RUN | NOT RUN |
| P3 | NOT RUN | NOT RUN | NOT RUN | NOT RUN |
| P4 | NOT RUN | NOT RUN | NOT RUN | NOT RUN |
| P5 | NOT RUN | NOT RUN | NOT RUN | NOT RUN |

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

## P2 (only if a dedicated empty slot is available)
- Test slot:
- Slot confirmed empty:
- Two captures successful:
- Store result:
- Template count before/after:
- Persists after power cycle:
- Notes/log:

## P3
- Expected enrolled slot:
- Same finger matches expected slot (number of attempts):
- Unregistered finger returns NOT_FOUND:
- Template count unchanged:
- Notes/log:

## P4
- PING/PONG:
- INFO:
- COUNT:
- CAPTURE:
- Unknown command handling:
- USB reconnect:
- Template count unchanged:
- Notes/log:

## P5
- READY banner:
- START_ENROLLMENT acknowledgment:
- PLACE_FINGER prompt:
- PLACE_AGAIN prompt:
- SUCCESS prompt:
- FAILED prompt:
- END_ENROLLMENT acknowledgment:
- Touch event:
- Display sleep/wake:
- USB remains responsive:
- Notes/log:

## Errors and attachments
Paste full error output here. Do not send only the last compiler error line; include the first compiler error and surrounding context.