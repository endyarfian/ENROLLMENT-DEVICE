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
4. Disconnect/reconnect USB; verify the serial command channel recovers. Record whether the boot banner is captured separately, because native USB CDC reconnect may reopen the COM port after setup output.
5. Confirm template count is unchanged before/after CAPTURE.

**PASS:** command channel recovers and remains responsive, command/reply framing is correct, no lockup occurs, and no persistent template mutation occurs. A missing boot banner after reconnect must be recorded as a USB CDC diagnostic caveat, not mistaken for an R503 failure when INFO/COUNT/PING still work.

This is a serial protocol smoke test, not yet a production dashboard security/authentication protocol.
