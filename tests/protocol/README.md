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
