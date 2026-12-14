# P7.7 — Hardware Regression Test

## Objective
Validate the P7 stabilization firmware on the ESP32-C3 SuperMini with SSD1306 OLED and R503 fingerprint sensor, including USB session stability, reconnect behavior, read-only protocol commands, and fingerprint-template integrity.

## Test environment
- Board: ESP32-C3 SuperMini (16-pin)
- Host: Windows Host Test Client using Web Serial
- Port: COM7
- Baud rate: 115200
- Firmware: P7 stabilization image with 1,000 ms USB host-absence debounce
- Report date: 2026-12-14 (local test timestamps, UTC+7)

## Build evidence
After pulling the USB debounce correction at commit `70d7cb1bc037cd75195897d999a836d4a1917dd2`, the user ran both builds successfully:
- `pio run -e p6`: SUCCESS, 3.462 s; RAM 15,884 B (4.8%); flash 389,595 B (29.7%).
- `pio run -e p7`: SUCCESS, 9.749 s; RAM 15,892 B (4.8%); flash 390,479 B (29.8%).

The corrected P7 image was subsequently uploaded to COM7. The upload log from the preceding test session recorded successful firmware write and hash verification. The test logs below identify the running firmware as `1.0.0-dev`, protocol `1.0`, hardware `ESP32-C3`, with `device_id: null`.

## Results

### A. Boot and handshake — PASS
- USB port opened at 115200 baud.
- Host Test Client automatically sent HELLO.
- HELLO response returned `status: ok`, `state: ready`, `device_type: ATOMIC_ENROLLMENT_DEVICE`, `hardware: ESP32-C3`, `protocol_version: 1.0`.
- DEVICE_READY event received.
- ROM boot banner `ESP-ROM:esp32c3-api1-20210207` appeared as non-JSON boot text before the valid HELLO response; this was not a protocol failure.

### B. Protocol session and idle stability — PASS
Initial session:
- PING at 22:03:07 — PONG.
- GET_INFO at 22:03:09 — OK.
- GET_STATUS at 22:03:13 — OK; reported `oled: ok`, `r503: ok`, `r503_led: ok`, `display: awake`, `finger_present: false`, `wakeup_gpio6: high`.
- GET_CAPABILITIES at 22:03:14 — OK.
- PING at 22:05:12 — PONG.
- After approximately 9 minutes without protocol commands, PING at 22:14:12 — PONG.

No `SESSION_REQUIRED` response occurred during this session after the debounce correction.

### C. USB disconnect and reconnect — PASS
- At 22:14:24 the Host Test Client reported device lost, serial stream closed, and USB disconnect event.
- Port reopened at 22:14:32.
- Automatic HELLO succeeded at 22:14:33 and DEVICE_READY was received.
- New-session PING at 22:14:37 — PONG.
- GET_INFO at 22:14:40 — OK.
- GET_STATUS at 22:14:43 — OK; OLED/R503/R503 LED reported `ok`.
- GET_CAPABILITIES at 22:14:44 — OK.

### D. Fingerprint template integrity — FULL PASS
Read-only inspection after reconnect:
- GET_TEMPLATE_COUNT: `template_count: 2`.
- GET_NEXT_AVAILABLE_SLOT: `available: true`, `slot: 3`.
- GET_TEMPLATE_INFO slot 1: `occupied: true`.
- GET_TEMPLATE_INFO slot 2: `occupied: true`.
- GET_TEMPLATE_INFO slot 3: `occupied: false`.

This matches the preserved baseline. Slots 1 and 2 remain occupied, slot 3 remains empty, and the next available slot remains 3.

## Overall result
**P7.7 HARDWARE REGRESSION: PASS for the executed test scope.**

Verified in this run:
- HELLO/DEVICE_READY handshake.
- PING and read-only information/status/capability commands.
- Session persistence through approximately 9 minutes of idle time.
- USB device-loss detection and successful reconnect/new handshake.
- Read-only template count, slot occupancy, and next-slot allocation.
- Firmware-reported OLED, R503, and R503 LED readiness.

Scope notes:
- Finger-detect/remove event behavior was validated in the earlier P6.5-C hardware test, but was not repeated in the supplied P7.7 log.
- The observed disconnect was reported by the Host Test Client as a device-lost/USB-disconnect event; this report does not claim that a browser-only logical port close while the physical USB host remains attached was tested.
- OLED status is the firmware-reported status; no separate visual inspection evidence was included in this log.
- Production identity/version policy remains open under P7.5. The current development identity (`1.0.0-dev`, `device_id: null`) is intentionally not treated as production provisioning.

## Safety and data integrity
- Only read-only template inspection commands were used in this regression.
- No ENROLL_COMMIT, template overwrite, delete, or database-clear command was issued.
- Fingerprint slots 1 and 2 were preserved.
