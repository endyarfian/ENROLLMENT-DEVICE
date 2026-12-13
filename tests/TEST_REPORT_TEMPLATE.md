# P0–P5 Test Report

Copy this file and fill it in. Attach the complete PlatformIO Build output and Serial Monitor log for each stage.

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
| P0 | PASS/FAIL | PASS/FAIL | PASS/FAIL | PASS/FAIL |
| P1 | PASS/FAIL | PASS/FAIL | PASS/FAIL | PASS/FAIL |
| P2 | PASS/FAIL | PASS/FAIL | PASS/FAIL | PASS/FAIL / NOT RUN |
| P3 | PASS/FAIL | PASS/FAIL | PASS/FAIL | PASS/FAIL / NOT RUN |
| P4 | PASS/FAIL | PASS/FAIL | PASS/FAIL | PASS/FAIL / NOT RUN |
| P5 | PASS/FAIL | PASS/FAIL | PASS/FAIL | PASS/FAIL / NOT RUN |

## P0
- OLED initializes:
- R503 handshake:
- WAKEUP event:
- 10-minute sleep:
- Touch wakes OLED:
- USB serial remains responsive:
- Notes/log:

## P1
- Template count before:
- Same finger capture 1:
- Same finger capture 2:
- Same finger capture 3:
- Different finger capture:
- Template count after:
- Notes/log:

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
Paste full error output here. Do not send only the last error line; include the first compiler error and surrounding context.
