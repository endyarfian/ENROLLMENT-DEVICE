# P6.2-A — Read-Only Template Count

## Purpose

Verify the R503 template count query without reading, writing, searching, or deleting fingerprint templates.

## Safety precondition

The current development sensor is expected to contain one existing template in slot 1. Preserve it. Do not run enrollment or delete commands during this test.

## Procedure

1. Start a fresh serial session.
2. Send the requests from `requests.jsonl` in order.
3. Confirm GET_TEMPLATE_COUNT returns `template_count: 1`.
4. Confirm GET_CAPABILITIES advertises `template_count_read`.
5. Confirm `fingerprint_template_read`, `fingerprint_template_write`, and `fingerprint_template_delete` remain false.
6. Query GET_TEMPLATE_COUNT again. It must still return 1.

## Pass criteria

- GET_TEMPLATE_COUNT returns status `ok` and count 1.
- Capabilities identify the count query as read-only.
- Read/write/delete template capabilities remain false.
- The existing template count remains unchanged.

## Reported hardware status

P6.2-A was reported PASS by the project owner. The supplied serial log returned `template_count: 1` and showed all three template-content capabilities as false. Repeat after sensor inventory changes.
