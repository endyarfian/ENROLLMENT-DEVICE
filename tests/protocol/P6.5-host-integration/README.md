# P6.5 — Host Communication & Integration Test

## Purpose

Validate the browser host's USB Web Serial connection, JSON Lines command/response handling, asynchronous event handling, non-committing enrollment flow, and reconnect recovery against the P6 firmware.

This is a manual hardware/browser test. It does not prove authenticated server integration or production deployment readiness.

## Setup

- ESP32-C3 SuperMini with OLED and R503 connected.
- P6 firmware built for the `p6` PlatformIO environment.
- Browser with Web Serial support.
- Host Test Client: `tests/host-client/`.
- Serial baud rate: 115200.
- Close PlatformIO Serial Monitor before opening the same COM port in the browser.

Start the local web server from the repository root:

```powershell
py -m http.server 8000
```

Open `http://localhost:8000/tests/host-client/`, select the device port, and connect.

## Test matrix

| ID | Group | Procedure | Expected result |
|---|---|---|---|
| A1 | Web Serial | Select the ESP32-C3 port | Port opens |
| A2 | Web Serial | Open at 115200 baud | PORT OPEN |
| A3 | Handshake | Send HELLO | Successful response; device type, hardware, protocol and ready state are correct |
| B1 | Commands | Send PING | PONG |
| B2 | Commands | Send GET_INFO, GET_STATUS, GET_CAPABILITIES | Valid expected responses |
| B3 | Commands | Send GET_TEMPLATE_COUNT, GET_TEMPLATE_INFO for slots 1–3, GET_NEXT_AVAILABLE_SLOT | Read-only data matches current sensor state |
| C1 | Events | Complete HELLO handshake | DEVICE_READY event |
| C2 | Events | Place finger on R503 | FINGER_DETECTED with finger_present=true |
| C3 | Events | Remove finger | FINGER_REMOVED with finger_present=false |
| D1 | Enrollment | Send ENROLL_PREPARE | prepared=true, candidate slot 3, persistent=false |
| D2 | Enrollment | Place finger and send ENROLL_CAPTURE_FIRST | captured=true, step=first, persistent=false |
| D3 | Enrollment | Lift and place the same finger; send ENROLL_CAPTURE_SECOND | captured=true, step=second, persistent=false |
| D4 | Enrollment | Send ENROLL_CANCEL | cancelled=true |
| E1 | Recovery | Disconnect USB | Browser reports device lost/disconnect and closes stream |
| E2 | Recovery | Reconnect USB and reopen port | Port opens at 115200 baud |
| E3 | Recovery | Complete HELLO again | Successful handshake and DEVICE_READY |
| E4 | Recovery | Send PING and GET_INFO | Commands succeed after reconnect |
| SAFE-01 | Integrity | Read count, slots 1–3, and next available slot after D4/E4 | Count=2; slots 1 and 2 occupied; slot 3 empty; next slot=3 |

## Strict safety rules

- **Do not send ENROLL_COMMIT.** P6.5-D is intentionally non-persistent.
- Do not call deleteModel(), emptyDatabase(), or any template/database erase operation.
- Do not enroll over slots 1 or 2.
- Do not treat capture success as a stored template.
- If the slot state differs from the expected state, stop and investigate; do not attempt to repair it by writing or deleting templates.

## Recorded result

The user supplied hardware/browser logs on 14 December 2026:

- A — Web Serial and HELLO: FULL PASS.
- B — Host commands and read-only slot inspection: FULL PASS.
- C — DEVICE_READY, FINGER_DETECTED, FINGER_REMOVED: FULL PASS.
- D — PREPARE, first capture, second capture, CANCEL: FULL PASS. No ENROLL_COMMIT was sent.
- E — USB disconnect/reconnect, HELLO, DEVICE_READY, PING, GET_INFO: FULL PASS.
- Final integrity check: template count 2; slot 1 occupied; slot 2 occupied; slot 3 empty; next available slot 3.

At initial connection, the ESP32-C3 ROM banner may be logged as INVALID JSON by the browser client. The subsequent valid HELLO response is the handshake result; the ROM banner is boot text, not a protocol JSON message.

These results are user-supplied hardware evidence, not an automated CI result.
