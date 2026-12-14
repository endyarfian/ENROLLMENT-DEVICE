# P6.1-A — JSON Lines Parser

## Purpose

Verify JSON Lines framing, command validation, error reporting, maximum line handling, and recovery after malformed input.

## Setup

Upload the P6 firmware and open USB CDC serial at 115200 baud.

## Test cases

1. Send the valid PING request from `requests.jsonl`. Expect `pong: true`.
2. Send an unknown command. Expect `UNKNOWN_COMMAND`.
3. Send a JSON object with protocol version other than `1.0`. Expect `INVALID_PROTOCOL`.
4. Send a command with an invalid or missing ID. Expect `INVALID_ID`.
5. Send malformed JSON. Expect `INVALID_MESSAGE`; the response ID may be null.
6. Send a line longer than 1024 bytes, terminated by LF. Expect `INVALID_MESSAGE`.
7. After the overlong line error, send the valid PING request again. It must succeed, proving the parser recovered.
8. Send a valid request using CRLF. It must be accepted.
9. Send an incomplete JSON fragment without LF. It must not be processed until LF arrives.

## Pass criteria

Every case produces the documented result, and a valid command after malformed/overlong input is processed normally.

## Reported hardware status

P6.1-A was previously reported PASS by the project owner. Repeat this suite after protocol parser changes.
