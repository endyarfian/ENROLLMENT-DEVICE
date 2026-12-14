# P7.7 — Hardware Regression Test

## Objective
Run controlled regression checks on ESP32-C3 SuperMini, SSD1306 OLED, and R503 after P7 build verification.

## Preconditions
- P7.6 build verification completed.
- User explicitly authorizes any firmware upload.
- Existing R503 template state is documented before and after testing.
- Templates in slots 1 and 2 must remain intact.

## Checklist
- [ ] Boot and USB CDC connection.
- [ ] Automatic HELLO handshake and identity response.
- [ ] PING, GET_INFO, GET_STATUS, GET_CAPABILITIES.
- [ ] Read-only template count and slot checks.
- [ ] Finger presence/removal events.
- [ ] USB disconnect/reconnect and session lifecycle.
- [ ] OLED and R503 readiness behavior.
- [ ] Verify template count and slots 1–2 remain unchanged.

## Result
Status: NOT RUN.

Do not run persistent enrollment, overwrite, delete, or database-clear commands as part of routine regression.
