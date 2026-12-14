# P6 Protocol Test Suite

Each milestone folder contains a README, serial request fixtures, and
representative expected responses. Physical-interaction and malformed-framing
tests are described in the relevant README.

## Protocol baseline

- USB CDC, 115200 baud, 8N1, UTF-8
- One JSON object per line; LF delimiter, CRLF accepted
- Maximum line length: 1024 bytes
- Protocol version: 1.0
- Use a unique command ID for each command in a session

## Milestones

- P6.1-A — JSON Lines parser and transport
- P6.1-B — handshake and device status
- P6.1-C — edge-triggered device events
- P6.2-A — read-only template count
- P6.2-B — read-only template slot occupancy
- P6.2-C — read-only next available slot discovery
- P6.3-A — read-only enrollment preparation and cancellation
- P6.3-B — two-image fingerprint capture and feature conversion (volatile buffers only)
- P6.3-C — create a model and store it in the re-verified prepared empty slot (first persistent write)
- P6.4-A — enrollment cancellation and volatile state reset lifecycle
- P6.4-B — R503 bi-color Aura LED feedback

The JSONL fixtures are manual serial test vectors, not an automated test runner.


## P6.4-B — R503 Aura LED hardware test

This is a manual visual/hardware test, not an automated PlatformIO unit test.

### Build and upload

```powershell
git pull origin main
pio run -e p6
pio run -e p6 -t upload
pio device monitor -p COM7 -b 115200
```

Send HELLO first and wait for a successful response plus DEVICE_READY:

```json
{"type":"command","protocol":"1.0","id":"p64b-hello-001","command":"HELLO","data":{}}
```

### Safety constraints

- Do not send ENROLL_COMMIT during this test.
- Do not run deleteModel(), emptyDatabase(), or any template erase operation.
- Preserve existing templates in slots 1 and 2.
- ENROLL_PREPARE and capture commands do not persist a template; finish with ENROLL_CANCEL.
- At the end, verify GET_TEMPLATE_COUNT=2, slot 1 occupied=true, and slot 2 occupied=true.

### Test sequence

| ID | Action | Expected result |
|---|---|---|
| LED-01 | Leave sensor untouched for at least two cycles | BLUE -> PURPLE -> RED -> PURPLE -> BLUE, each color GRADUAL_ON then GRADUAL_OFF, followed by 500 ms fully off |
| LED-02 | Touch sensor during idle | Idle animation is overridden by solid BLUE |
| LED-03 | Remove finger | Idle animation restarts from BLUE |
| LED-04 | Send ENROLL_PREPARE | Successful response gives two BLUE flashes |
| LED-05 | After prepare, send ENROLL_CAPTURE_SECOND before first capture | Error response gives two RED flashes |
| LED-06 | Send ENROLL_CANCEL | Cancellation gives two RED flashes and clears volatile enrollment state |
| LED-07 | Prepare, capture same finger twice with removal between captures; do not commit | Successful capture commands give BLUE feedback; no persistent write |
| LED-08 | Touch during any idle color or 500 ms dark interval, then remove | Touch overrides idle with solid BLUE; removal restarts sequence from BLUE |
| SAFE-01 | Query count and slot info after all tests | Count=2; slots 1 and 2 remain occupied |

### Example commands

Prepare:

```json
{"type":"command","protocol":"1.0","id":"p64b-prepare-001","command":"ENROLL_PREPARE","data":{}}
```

Deliberately invalid capture order (failure feedback):

```json
{"type":"command","protocol":"1.0","id":"p64b-fail-001","command":"ENROLL_CAPTURE_SECOND","data":{}}
```

Cancel:

```json
{"type":"command","protocol":"1.0","id":"p64b-cancel-001","command":"ENROLL_CANCEL","data":{}}
```

Use a new unique ID for every command. Do not send ENROLL_COMMIT.

### Result log

Record each case as PASS / FAIL / NOT TESTED and add notes about visual timing. The configured off interval is 500 ms; actual fade duration and appearance must be confirmed on the physical R503 module.
