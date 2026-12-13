# P4 — USB ENROLL/1 protocol

**Firmware:** `src/tests/P4/main.cpp` · **Build:** `pio run -e p4`

Send newline-terminated commands from a serial terminal:

- `ENROLL/1 PING` → `ENROLL/1 PONG`
- `ENROLL/1 INFO` → sensor readiness
- `ENROLL/1 COUNT` → template count
- `ENROLL/1 CAPTURE` → capture + temporary feature conversion
- Unknown command → protocol error

1. Test each command at 115200 baud.
2. Send commands repeatedly and verify one response per request.
3. Send malformed/unknown command and a long line; ensure firmware remains responsive.
4. Disconnect/reconnect USB and verify the device boots and announces READY.
5. Confirm template count is unchanged before/after CAPTURE.

**PASS:** stable USB CDC, correct command/reply framing, no lockup, and no persistent template mutation.

This is a serial protocol smoke test, not yet a production dashboard security/authentication protocol.
