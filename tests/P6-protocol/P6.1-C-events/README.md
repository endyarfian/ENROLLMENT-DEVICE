# P6.1-C — Asynchronous Device Events

## Purpose

Verify event delivery after a successful HELLO handshake and ensure finger events are edge-triggered rather than repeatedly emitted while a finger is held or absent.

## Setup

Use the physical R503 sensor. Keep the sensor and OLED connected.

## Procedure

1. Start a fresh serial session.
2. Send the HELLO request from `requests.jsonl`.
3. Verify the successful HELLO response is followed by one `DEVICE_READY` event.
4. Place a finger on the sensor and hold it for at least 5 seconds.
5. Verify exactly one `FINGER_DETECTED` event for that transition.
6. Keep the finger in place for another 5 seconds. No duplicate event should appear.
7. Remove the finger and wait for `FINGER_REMOVED`.
8. Keep the sensor clear for at least 5 seconds. No duplicate event should appear.
9. Repeat the place/remove cycle once.

## Pass criteria

- HELLO response succeeds.
- One DEVICE_READY event is emitted after handshake.
- Each physical transition emits one corresponding finger event.
- No repeated finger event occurs while the physical state remains unchanged.

## Reported hardware status

P6.1-C was previously reported PASS by the project owner. The reported log showed DEVICE_READY and two detected/removed cycles. The five-second no-repeat hold check was also reported as successful.
