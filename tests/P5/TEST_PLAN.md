# P5 — Enrollment UI and host-command integration smoke test

**Firmware:** `src/tests/P5/main.cpp` · **Build:** `pio run -e p5`

P5 tests the device-side command/display flow using a serial terminal as a dashboard simulator. It does **not** perform a real enrollment or server upload.

1. Confirm boot banner `ENROLL/1 READY` and OLED ready state.
2. Send `ENROLL/1 PING` and `ENROLL/1 INFO`.
3. Send `ENROLL/1 START_ENROLLMENT`; verify acknowledgment.
4. Send each prompt and verify OLED text: `PROMPT PLACE_FINGER`, `PROMPT PLACE_AGAIN`, `PROMPT SUCCESS`, `PROMPT FAILED`.
5. Send `END_ENROLLMENT`; verify idle/waiting display.
6. Touch R503; verify `EVENT touch_detected` and display response.
7. Leave idle for 2 minutes (P5 test-only timeout); verify display sleep, then touch sensor to wake.
8. Confirm USB commands continue to work after display sleep/wake.

**PASS:** all host commands receive acknowledgments, display follows prompt sequence, touch event is reported, display sleep/wake works, and USB remains responsive.

The 2-minute sleep timeout is specific to P5 testing; the shared production baseline remains 10 minutes in `HardwareConfig::DISPLAY_SLEEP_MS`. The random idle character animation, love/angry animation assets, real dashboard Web Serial integration, biometric upload/download, encryption, and server-side enrollment remain later implementation work. They are not claimed as complete by this P5 test firmware.
