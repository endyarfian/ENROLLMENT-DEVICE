# P3 — Fingerprint verification/search (read-only)

**Firmware:** `src/tests/P3/main.cpp`  
**Build:** `pio run -e p3`  
**Upload:** `pio run -e p3 -t upload`  
**Serial monitor:** `pio device monitor -b 115200`

## Safety and preconditions

- P2 stored the enrolled test fingerprint in **R503 slot 1**. Preserve this template.
- This test is read-only. It must not call enrollment, createModel, storeModel, deleteModel, or emptyDatabase.
- Do not run P2 enrollment again and do not delete any template.
- Expected template count before P3: **1**.

## Search command compatibility

- P3 uses the R503 standard Search instruction (`0x04`) through `fingerSearch(1)`. Do not substitute `fingerFastSearch()` / High Speed Search (`0x1B`): this R503 firmware reports `0xFC` (unsupported command) for that instruction.

## Procedure

1. Build and upload P3. Open the serial monitor at 115200 baud.
2. Confirm boot reports `R503: OK`, `EXPECTED_REGISTERED_SLOT: 1`, and `TEMPLATE_COUNT: 1`.
3. Send `COUNT`; record the result. It must be 1.
4. Send `VERIFY`, then present the same finger enrolled during P2. Lift the finger fully after each attempt. Repeat for **5 attempts**.
5. For every enrolled-finger attempt, expect:
   - `MATCH: slot=1 confidence=...`
   - `EXPECTED_SLOT_CHECK: PASS`
   - `TEMPLATE_COUNT_CHECK: PASS`
   - `P3_RESULT: MATCH_PASS`
6. Send `VERIFY` and present a finger that was not enrolled in slot 1 or elsewhere in the sensor database. Expect `MATCH: NOT_FOUND` and `P3_RESULT: NO_MATCH`. A no-match result is the expected outcome for an unregistered finger, not a sensor communication fault.
7. Send `COUNT` again. It must still report 1. Confirm the count-before/count-after checks in the verification output also remain unchanged.

## PASS criteria

- R503 initializes successfully.
- The P2-registered finger matches **slot 1** consistently for all 5 attempts.
- The unregistered finger returns `NOT_FOUND`.
- Template count remains exactly 1 before and after all searches.
- No template is created, deleted, overwritten, or otherwise modified.

A capture/conversion/search communication error is a test failure requiring diagnosis; do not interpret it as a valid no-match.
