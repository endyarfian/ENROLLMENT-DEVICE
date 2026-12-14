# P6.1-B — Handshake and Device Status

## Purpose

Verify host/device handshake and read-only device information/status queries.

## Test procedure

1. Start a fresh serial session.
2. Send the requests from `requests.jsonl` in order.
3. Confirm HELLO returns the device identity and protocol version.
4. Confirm GET_INFO returns the same identity fields.
5. Confirm GET_STATUS reports OLED, R503, display, finger-presence state, and WAKEUP GPIO state.
6. Confirm GET_CAPABILITIES lists only implemented commands and features.

## Pass criteria

- Each response has the same ID as its request.
- Device type is `ATOMIC_ENROLLMENT_DEVICE`, hardware is `ESP32-C3`, and protocol version is `1.0`.
- OLED and R503 report `ok` when the hardware is functioning.
- No template read, write, or delete capability is advertised.

## Notes

The exact `device_id` may be null until provisioning is implemented. Firmware version may change between releases. Do not treat those example values as fixed constants.

## Reported hardware status

P6.1-B was previously reported PASS by the project owner. Repeat after handshake/status changes.
