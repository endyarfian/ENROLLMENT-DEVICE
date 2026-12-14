# A.T.O.M. Enrollment Device Tests

This directory contains repeatable test procedures and serial-protocol fixtures.

## Test organization

- `protocol/P6.1-A-json-lines/` — JSON Lines framing, parsing, validation, and recovery.
- `protocol/P6.1-B-handshake-status/` — handshake and device status commands.
- `protocol/P6.1-C-events/` — device-ready and finger-presence events.
- `protocol/P6.2-A-template-count/` — read-only fingerprint template count.

Firmware implementation remains under `src/protocol/`. These test folders do not replace or move the existing firmware stages in `src/tests/P0` through `src/tests/P5`.

## Running protocol tests

1. Read the stage-specific README.
2. Build and upload the P6 firmware using the instructions in the repository's PlatformIO configuration.
3. Open the serial monitor at 115200 baud.
4. Send each line in `requests.jsonl` as an individual UTF-8 line ending in LF.
5. Compare the device output with `expected-responses.jsonl`. Event tests also require the manual hardware steps in their README.

Use a new, unique command ID for every command in one serial session. Do not reuse IDs.

## Hardware safety

The current P6.2-A test is read-only. Do not add enrollment, overwrite, or delete operations to these fixtures. The development sensor contains an existing template in slot 1; preserve it during all tests.

## Test status

Status records reflect tests actually performed on hardware. A fixture or README alone does not mean a test has passed.
