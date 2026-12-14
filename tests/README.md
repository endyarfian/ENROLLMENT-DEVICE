# Enrolment Device Test Suite

This directory contains repeatable hardware procedures, protocol test vectors, and the browser-based Host Test Client.

## Test organization

- `P0/`–`P5/` — historical hardware test plans for the stage-specific firmware in `src/tests/P0/`–`src/tests/P5/`.
- `P6-protocol/` — P6 JSON Lines protocol procedures and request/response fixtures.
- `P6-protocol/P6.5-host-integration/` — browser Web Serial integration and connection-recovery matrix.
- `host-client/` — browser Web Serial Host Test Client.

Firmware implementation remains under `src/`. Test documentation does not replace or relocate firmware source.

## Running P6 protocol tests

1. Read the stage-specific README or test plan.
2. Build the active firmware explicitly: `pio run -e p6`.
3. Upload only when required and authorized: `pio run -e p6 -t upload`.
4. Open the host connection at 115200 baud.
5. Send each JSON Lines request as one UTF-8 line terminated by LF.
6. Use a unique command ID for every command in a serial session.
7. Record responses and asynchronous events separately.

For browser integration, run the static server from the repository root:

```powershell
py -m http.server 8000
```

Then open `http://localhost:8000/tests/host-client/`. Close PlatformIO Serial Monitor before connecting to the same COM port through Web Serial.

## Fingerprint data safety

The latest recorded post-P6.5 sensor state is:

- Template count: 2
- Slot 1: occupied
- Slot 2: occupied
- Slot 3: empty
- Next available slot: 3

Preserve slots 1 and 2. P6.5-D intentionally stopped after two captures and ENROLL_CANCEL. Do not send ENROLL_COMMIT, template-delete, or database-clear commands during routine validation.

P2 historical firmware performs a persistent template write. Do not run its enrollment procedure casually.

## Test status

A fixture or README does not mean a test has passed. See [project status](../docs/project-status.md) and [test history](../docs/test-history.md) for the recorded results and evidence limitations.
