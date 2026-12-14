# P6 Protocol Test Suite

Each milestone folder contains a README, serial request fixtures, and representative expected responses. Physical-interaction, malformed-framing, and host-integration tests are manual unless explicitly stated otherwise.

## Protocol baseline

- USB CDC, 115200 baud, 8N1, UTF-8
- One JSON object per line; LF delimiter, CRLF accepted
- Maximum line length: 1024 bytes
- Protocol version: 1.0
- Use a unique command ID for each command in a session
- Host must send HELLO successfully before expecting session-scoped events

## Firmware milestones

- P6.1-A — JSON Lines parser and transport
- P6.1-B — handshake and device status
- P6.1-C — edge-triggered device events
- P6.2-A — read-only template count
- P6.2-B — read-only template slot occupancy
- P6.2-C — read-only next available slot discovery
- P6.3-A — enrollment preparation and cancellation
- P6.3-B — two-image fingerprint capture and feature conversion (volatile buffers)
- P6.3-C — create a model and store it in the re-verified prepared empty slot (persistent write)
- P6.4-A — enrollment cancellation and volatile state lifecycle
- P6.4-B — R503 bi-color Aura LED feedback

The JSONL fixtures are manual serial test vectors, not an automated test runner. The browser host integration matrix is documented in [P6.5 host integration](P6.5-host-integration/README.md).

## Safety boundaries

- P6.2-A through P6.2-C are read-only.
- P6.3-A selects a candidate empty slot in volatile state.
- P6.3-B captures images and converts them into volatile sensor buffers.
- P6.3-C is the persistent template enrollment operation. It must re-verify the prepared target slot before writing.
- ENROLL_CANCEL clears volatile enrollment state; it is not a template deletion command.
- Never issue ENROLL_COMMIT, delete, or database-clear operations as part of read-only validation.
- The latest recorded sensor state is count 2, slots 1 and 2 occupied, slot 3 empty. Preserve those templates.

## Build

```powershell
pio run -e p6
```

Upload only when required:

```powershell
pio run -e p6 -t upload
```
