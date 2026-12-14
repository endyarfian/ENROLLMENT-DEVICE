# P6 Protocol Test Suite

The P6 protocol tests are organized by protocol milestone. Each folder contains:

- README.md: purpose, setup, steps, and pass criteria.
- requests.jsonl: serial commands to send, one JSON object per line.
- expected-responses.jsonl: representative responses expected from the current firmware.

Some tests produce asynchronous events or require invalid/framing input that is not conveniently represented as ordinary JSONL. Those steps are documented in the stage README.

## Protocol baseline

- Transport: USB CDC serial
- Baud: 115200
- Format: 8 data bits, no parity, 1 stop bit (8N1)
- Encoding: UTF-8
- Framing: one JSON object per line, LF delimiter; CRLF accepted
- Maximum line length: 1024 bytes
- Protocol version: 1.0

Always compare response id values with the command sent. Device events do not carry command IDs.

## Milestone order

- P6.1-A — JSON Lines parser and transport
- P6.1-B — handshake and device status
- P6.1-C — edge-triggered device events
- P6.2-A — read-only template count
- P6.2-B — read-only template slot occupancy
- P6.2-C — read-only next available slot discovery
